use crate::counted_loops::{for_each_let, plain_local};
use crate::identity::{FunctionIdentity, Known};
use crate::program::{FunctionId, Program, ProgramBinding, UnitId};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use slate_parser::ast::NodeId;
use slate_parser::ir::*;

pub(crate) fn unobserved_locals(
    program: &Program<'_>,
    identities: &HashMap<ProgramBinding, FunctionIdentity>,
) -> HashSet<ProgramBinding> {
    let mut nodes: HashMap<ProgramBinding, usize> = HashMap::new();
    let mut locals = Vec::new();
    let mut observed = Vec::new();
    let mut edges: Vec<(usize, ProgramBinding)> = Vec::new();
    let mut parameters: HashMap<(FunctionId, usize), ProgramBinding> = HashMap::new();
    for (id, entry) in program.functions() {
        let unit = entry.unit;
        let function = &entry.function.value;
        let Some(body) = &function.body else {
            continue;
        };
        let padded = |ty: &Type| !program.padding_free(unit, ty);
        let record = |ty: &Type| padded(ty) && program.size_of(unit, ty).is_some();
        let mut scan = Scan {
            program,
            unit,
            identities,
            locals: HashSet::new(),
            parameters: HashSet::new(),
            handled: HashSet::new(),
            observed: HashSet::new(),
            edges: Vec::new(),
            reads: HashMap::new(),
            allowed: HashMap::new(),
            nested: false,
        };
        if let Parameters::Prototype { fixed, .. } = &function.parameters {
            for (index, parameter) in fixed.iter().enumerate() {
                if let Type::Pointer { pointee, .. } = &parameter.value.ty
                    && record(pointee)
                {
                    scan.parameters.insert(parameter.value.id);
                    parameters.insert(
                        (id, index),
                        ProgramBinding {
                            unit,
                            binding: parameter.value.id,
                        },
                    );
                }
            }
        }
        for_each_let(body, &mut |variable| {
            if plain_local(variable) && record(&variable.ty) {
                scan.locals.insert(variable.id);
            }
        });
        if scan.locals.is_empty() && scan.parameters.is_empty() {
            continue;
        }
        walk_statements_ref(body, &mut scan);
        let Scan {
            locals: candidates,
            parameters: pointers,
            observed: mut seen,
            edges: calls,
            reads,
            allowed,
            nested,
            ..
        } = scan;
        for (parameter, count) in reads {
            if allowed.get(&parameter) != Some(&count) {
                seen.insert(parameter);
            }
        }
        for binding in candidates.iter().chain(&pointers) {
            let key = ProgramBinding {
                unit,
                binding: *binding,
            };
            let node = nodes.len();
            nodes.insert(key, node);
            observed.push(nested || seen.contains(binding));
            if candidates.contains(binding) {
                locals.push(key);
            }
        }
        for (binding, callee, index) in calls {
            let node = nodes[&ProgramBinding { unit, binding }];
            match parameters_of(program, callee, index) {
                Some(parameter) => edges.push((node, parameter)),
                None => observed[node] = true,
            }
        }
    }
    let mut dependents: Vec<Vec<usize>> = vec![Vec::new(); nodes.len()];
    for (node, parameter) in edges {
        match nodes.get(&parameter) {
            Some(&target) => dependents[target].push(node),
            None => observed[node] = true,
        }
    }
    let mut pending: Vec<usize> = (0..observed.len()).filter(|node| observed[*node]).collect();
    while let Some(node) = pending.pop() {
        for &dependent in &dependents[node] {
            if !observed[dependent] {
                observed[dependent] = true;
                pending.push(dependent);
            }
        }
    }
    locals
        .into_iter()
        .filter(|key| !observed[nodes[key]])
        .collect()
}

fn parameters_of(
    program: &Program<'_>,
    callee: FunctionId,
    index: usize,
) -> Option<ProgramBinding> {
    let entry = program.function(callee)?;
    let Parameters::Prototype { fixed, .. } = &entry.function.value.parameters else {
        return None;
    };
    Some(ProgramBinding {
        unit: entry.unit,
        binding: fixed.get(index)?.value.id,
    })
}

struct Scan<'a, 'm> {
    program: &'a Program<'m>,
    unit: UnitId,
    identities: &'a HashMap<ProgramBinding, FunctionIdentity>,
    locals: HashSet<BindingId>,
    parameters: HashSet<BindingId>,
    handled: HashSet<NodeId>,
    observed: HashSet<BindingId>,
    edges: Vec<(BindingId, FunctionId, usize)>,
    reads: HashMap<BindingId, usize>,
    allowed: HashMap<BindingId, usize>,
    nested: bool,
}

impl Scan<'_, '_> {
    fn padded(&self, ty: &Type) -> bool {
        !self.program.padding_free(self.unit, ty)
    }

    fn root(&mut self, place: &Place) -> Option<BindingId> {
        match &place.kind {
            PlaceKind::Binding(id) if self.locals.contains(id) => Some(*id),
            PlaceKind::Field { base, .. }
            | PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.root(base),
            PlaceKind::Deref(pointer) | PlaceKind::Index { base: pointer, .. } => {
                self.pointer_root(pointer)
            }
            PlaceKind::Binding(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. } => None,
        }
    }

    fn pointer_root(&mut self, pointer: &Value) -> Option<BindingId> {
        match &pointer.node.value {
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.handled.insert(pointer.node.id);
                self.root(place)
            }
            ValueKind::PointerOffset { pointer, .. }
            | ValueKind::Copy {
                operand: pointer, ..
            } => self.pointer_root(pointer),
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.parameters.contains(id) => {
                *self.allowed.entry(*id).or_default() += 1;
                Some(*id)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only decays, address-of, offsets and candidate parameter reads lead back to a candidate object"
            )]
            _ => None,
        }
    }

    fn object_pointer(&mut self, value: &Value) -> Option<(BindingId, bool)> {
        let found = match &value.node.value {
            ValueKind::Copy { operand, .. } => self.object_pointer(operand),
            ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand,
                ..
            } => self
                .object_pointer(operand)
                .map(|(binding, _)| (binding, true)),
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. }
                if self.padded(&place.ty) =>
            {
                self.root(place).map(|binding| (binding, false))
            }
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.parameters.contains(id) => {
                *self.allowed.entry(*id).or_default() += 1;
                Some((*id, false))
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only casts of a candidate's address or of a candidate parameter pass the object on"
            )]
            _ => None,
        };
        if found.is_some() {
            self.handled.insert(value.node.id);
        }
        found
    }

    fn written(&self, callee: &Callee, arguments: usize) -> bool {
        let Callee::Direct(binding) = callee else {
            return false;
        };
        matches!(
            self.identities.get(&ProgramBinding {
                unit: self.unit,
                binding: *binding,
            }),
            Some(FunctionIdentity::Known(
                Known::MemSet | Known::MemCpy | Known::MemMove
            ))
        ) && arguments >= 2
    }

    fn call(&mut self, callee: &Callee, arguments: &[Value]) {
        let target = self.program.callee(self.unit, callee);
        let written = self.written(callee, arguments.len());
        for (index, argument) in arguments.iter().enumerate() {
            let Some((binding, cast)) = self.object_pointer(argument) else {
                continue;
            };
            if index == 0 && written {
                continue;
            }
            match target {
                Some(callee) if !cast => self.edges.push((binding, callee, index)),
                _ => {
                    self.observed.insert(binding);
                }
            }
        }
    }

    fn compared(&mut self, operand: &Value) -> bool {
        let found = match &operand.node.value {
            ValueKind::Copy { operand: inner, .. }
            | ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand: inner,
                ..
            } => self.compared(inner),
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.parameters.contains(id) => {
                *self.allowed.entry(*id).or_default() += 1;
                true
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a candidate parameter compared as a pointer is allowed here"
            )]
            _ => false,
        };
        if found {
            self.handled.insert(operand.node.id);
        }
        found
    }
}

impl ReadVisitor for Scan<'_, '_> {
    fn function(&mut self, _function: &Function, _captures: &[BlockCapture]) {
        self.nested = true;
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Asm(_) => self.nested = true,
            Statement::Write { place, .. } => {
                self.root(place);
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only writes name a place outside a value, and asm can read any object"
            )]
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::Call {
                callee, arguments, ..
            } => self.call(callee, arguments),
            ValueKind::Compare { left, right, .. } => {
                self.compared(left);
                self.compared(right);
            }
            ValueKind::Read { place, .. } => {
                if let PlaceKind::Binding(id) = &place.kind
                    && self.parameters.contains(id)
                {
                    *self.reads.entry(*id).or_default() += 1;
                } else if !self.handled.contains(&value.node.id)
                    && let Some(root) = self.root(place)
                    && self.padded(&place.ty)
                {
                    self.observed.insert(root);
                }
            }
            ValueKind::CompareExchange { place, .. } => {
                if let Some(root) = self.root(place)
                    && self.padded(&place.ty)
                {
                    self.observed.insert(root);
                }
            }
            ValueKind::Store { place, .. } | ValueKind::Update { place, .. } => {
                self.root(place);
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                if let PlaceKind::Binding(id) = &place.kind
                    && self.parameters.contains(id)
                {
                    self.observed.insert(*id);
                }
                if !self.handled.contains(&value.node.id)
                    && let Some(root) = self.root(place)
                    && self.padded(&place.ty)
                {
                    self.observed.insert(root);
                }
            }
            ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand,
                ..
            } if !self.handled.contains(&value.node.id) => {
                if let Some((binding, _)) = self.object_pointer(operand) {
                    self.observed.insert(binding);
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only calls, comparisons, place accesses and pointer casts can reach a candidate object"
            )]
            _ => {}
        }
    }
}
