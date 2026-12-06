use crate::counted_loops::{for_each_let, plain_access, plain_local};
use crate::identity::{FunctionIdentity, Known};
use crate::program::{FunctionId, Program, ProgramBinding, UnitId};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use slate_parser::ast::NodeId;
use slate_parser::ir::*;

pub(crate) fn unobserved_objects(
    program: &Program<'_>,
    identities: &HashMap<ProgramBinding, FunctionIdentity>,
) -> HashSet<ProgramBinding> {
    let mut graph = Graph::default();
    let mut statics: HashMap<UnitId, HashSet<BindingId>> = HashMap::new();
    for (unit, program_unit) in program.units() {
        let mut candidates = HashSet::new();
        for global in &program_unit.module.globals {
            let global = &global.value;
            let symbol = &global.symbol;
            if matches!(global.linkage, Linkage::Internal)
                && global.definition
                && global.variable.storage == StorageDuration::Static
                && plain_access(&global.variable.access)
                && symbol.section.is_none()
                && !symbol.used
                && !symbol.retain
                && symbol.alias.is_none()
                && symbol.asm_name.is_none()
                && padded_object(program, unit, &global.variable.ty)
            {
                candidates.insert(global.variable.id);
                graph.object(ProgramBinding {
                    unit,
                    binding: global.variable.id,
                });
            }
        }
        if candidates.is_empty() {
            continue;
        }
        let mut scan = Scan::new(program, unit, identities, &candidates);
        for global in &program_unit.module.globals {
            if let Some(initializer) = &global.value.variable.initializer {
                walk_value_ref(initializer, &mut scan);
            }
        }
        graph.absorb(program, unit, scan);
        statics.insert(unit, candidates);
    }
    let none = HashSet::new();
    for (_, entry) in program.functions() {
        let unit = entry.unit;
        let function = &entry.function.value;
        let Some(body) = &function.body else {
            continue;
        };
        let globals = statics.get(&unit).unwrap_or(&none);
        let mut scan = Scan::new(program, unit, identities, globals);
        if let Parameters::Prototype { fixed, .. } = &function.parameters {
            for parameter in fixed {
                if let Type::Pointer { pointee, .. } = &parameter.value.ty
                    && padded_object(program, unit, pointee)
                {
                    scan.parameters.insert(parameter.value.id);
                }
            }
        }
        for_each_let(body, &mut |variable| {
            let storage = plain_local(variable)
                || variable.storage == StorageDuration::Static
                    && plain_access(&variable.access)
                    && variable.cleanup.is_none();
            if storage && padded_object(program, unit, &variable.ty) {
                scan.locals.insert(variable.id);
            }
        });
        if scan.locals.is_empty() && scan.parameters.is_empty() && globals.is_empty() {
            continue;
        }
        for binding in &scan.locals {
            graph.object(ProgramBinding {
                unit,
                binding: *binding,
            });
        }
        for binding in &scan.parameters {
            graph.parameter(ProgramBinding {
                unit,
                binding: *binding,
            });
        }
        walk_statements_ref(body, &mut scan);
        graph.absorb(program, unit, scan);
    }
    graph.solve()
}

fn padded_object(program: &Program<'_>, unit: UnitId, ty: &Type) -> bool {
    !program.never_padded(unit, ty) && program.size_of(unit, ty).is_some()
}

#[derive(Default)]
struct Graph {
    nodes: HashMap<ProgramBinding, usize>,
    objects: Vec<ProgramBinding>,
    observed: Vec<bool>,
    parameters: HashSet<usize>,
    edges: Vec<(usize, ProgramBinding)>,
}

impl Graph {
    fn object(&mut self, key: ProgramBinding) -> usize {
        *self.nodes.entry(key).or_insert_with(|| {
            self.objects.push(key);
            self.observed.push(false);
            self.objects.len() - 1
        })
    }

    fn parameter(&mut self, key: ProgramBinding) {
        let node = self.object(key);
        self.parameters.insert(node);
    }

    fn absorb(&mut self, program: &Program<'_>, unit: UnitId, scan: Scan<'_, '_>) {
        let Scan {
            locals,
            observed: mut seen,
            edges,
            reads,
            allowed,
            nested,
            mentioned,
            ..
        } = scan;
        for (parameter, count) in reads {
            if allowed.get(&parameter) != Some(&count) {
                seen.insert(parameter);
            }
        }
        if nested {
            seen.extend(locals.iter().copied().chain(mentioned));
        }
        for binding in seen {
            if let Some(&node) = self.nodes.get(&ProgramBinding { unit, binding }) {
                self.observed[node] = true;
            }
        }
        for (binding, callee, index) in edges {
            let Some(&node) = self.nodes.get(&ProgramBinding { unit, binding }) else {
                continue;
            };
            match parameters_of(program, callee, index) {
                Some(parameter) => self.edges.push((node, parameter)),
                None => self.observed[node] = true,
            }
        }
    }

    fn solve(mut self) -> HashSet<ProgramBinding> {
        let mut dependents: Vec<Vec<usize>> = vec![Vec::new(); self.objects.len()];
        for (node, parameter) in std::mem::take(&mut self.edges) {
            match self.nodes.get(&parameter) {
                Some(&target) => dependents[target].push(node),
                None => self.observed[node] = true,
            }
        }
        let Self {
            objects,
            mut observed,
            parameters,
            ..
        } = self;
        let mut pending: Vec<usize> = (0..observed.len()).filter(|node| observed[*node]).collect();
        while let Some(node) = pending.pop() {
            for &dependent in &dependents[node] {
                if !observed[dependent] {
                    observed[dependent] = true;
                    pending.push(dependent);
                }
            }
        }
        objects
            .into_iter()
            .zip(observed)
            .enumerate()
            .filter_map(|(node, (key, observed))| {
                (!observed && !parameters.contains(&node)).then_some(key)
            })
            .collect()
    }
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
    globals: &'a HashSet<BindingId>,
    locals: HashSet<BindingId>,
    parameters: HashSet<BindingId>,
    handled: HashSet<NodeId>,
    observed: HashSet<BindingId>,
    edges: Vec<(BindingId, FunctionId, usize)>,
    reads: HashMap<BindingId, usize>,
    allowed: HashMap<BindingId, usize>,
    mentioned: HashSet<BindingId>,
    nested: bool,
}

impl<'a, 'm> Scan<'a, 'm> {
    fn new(
        program: &'a Program<'m>,
        unit: UnitId,
        identities: &'a HashMap<ProgramBinding, FunctionIdentity>,
        globals: &'a HashSet<BindingId>,
    ) -> Self {
        Self {
            program,
            unit,
            identities,
            globals,
            locals: HashSet::new(),
            parameters: HashSet::new(),
            handled: HashSet::new(),
            observed: HashSet::new(),
            edges: Vec::new(),
            reads: HashMap::new(),
            allowed: HashMap::new(),
            mentioned: HashSet::new(),
            nested: false,
        }
    }
}

impl Scan<'_, '_> {
    fn padded(&self, ty: &Type) -> bool {
        !self.program.never_padded(self.unit, ty)
    }

    fn root(&mut self, place: &Place) -> Option<BindingId> {
        match &place.kind {
            PlaceKind::Binding(id) if self.locals.contains(id) || self.globals.contains(id) => {
                Some(*id)
            }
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

    fn place(&mut self, place: &Place) {
        if let PlaceKind::Binding(id) = &place.kind
            && self.globals.contains(id)
        {
            self.mentioned.insert(*id);
        }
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
