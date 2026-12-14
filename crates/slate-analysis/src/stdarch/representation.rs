use super::{StdarchFn, StdarchType};
use crate::program::{FunctionId, Program, ProgramBinding, UnitId, has_known_body};
use foldhash::{HashMap, HashMapExt};
use slate_parser::ir::{
    self, BindingId, Callee, Parameters, Place, PlaceKind, ReadVisitor, Statement, StorageDuration,
    Value, ValueKind,
};

#[derive(Clone, Copy)]
enum Sink {
    Node(usize),
    Arch(StdarchType),
}

#[derive(Default)]
struct Class {
    pinned: bool,
    simd: u32,
    arch: Vec<(StdarchType, u32)>,
}

struct Graph {
    nodes: HashMap<ProgramBinding, usize>,
    parent: Vec<usize>,
    pinned: Vec<bool>,
    simd: Vec<u32>,
    arch: Vec<Vec<(StdarchType, u32)>>,
    place_uses: Vec<u32>,
    plain_uses: Vec<u32>,
    handled_reads: Vec<u32>,
    reads: Vec<u32>,
}

impl Graph {
    fn new() -> Self {
        Self {
            nodes: HashMap::new(),
            parent: Vec::new(),
            pinned: Vec::new(),
            simd: Vec::new(),
            arch: Vec::new(),
            place_uses: Vec::new(),
            plain_uses: Vec::new(),
            handled_reads: Vec::new(),
            reads: Vec::new(),
        }
    }

    fn add(&mut self, key: ProgramBinding, pinned: bool) -> usize {
        let index = *self.nodes.entry(key).or_insert(self.parent.len());
        if index == self.parent.len() {
            self.parent.push(index);
            self.pinned.push(false);
            self.simd.push(0);
            self.arch.push(Vec::new());
            self.place_uses.push(0);
            self.plain_uses.push(0);
            self.handled_reads.push(0);
            self.reads.push(0);
        }
        self.pinned[index] |= pinned;
        index
    }

    fn find(&mut self, mut node: usize) -> usize {
        while self.parent[node] != node {
            self.parent[node] = self.parent[self.parent[node]];
            node = self.parent[node];
        }
        node
    }

    fn union(&mut self, left: usize, right: usize) {
        let (left, right) = (self.find(left), self.find(right));
        if left != right {
            self.parent[right] = left;
        }
    }

    fn vote(&mut self, node: usize, ty: StdarchType) {
        let votes = &mut self.arch[node];
        match votes.iter_mut().find(|(seen, _)| *seen == ty) {
            Some((_, count)) => *count += 1,
            None => votes.push((ty, 1)),
        }
    }

    fn classes(mut self) -> HashMap<ProgramBinding, StdarchType> {
        let mut classes: HashMap<usize, Class> = HashMap::new();
        for node in 0..self.parent.len() {
            let root = self.find(node);
            let class = classes.entry(root).or_default();
            class.pinned |= self.pinned[node] || self.place_uses[node] > self.plain_uses[node];
            class.simd +=
                self.simd[node] + self.reads[node].saturating_sub(self.handled_reads[node]);
            for &(ty, count) in &self.arch[node] {
                match class.arch.iter_mut().find(|(seen, _)| *seen == ty) {
                    Some((_, total)) => *total += count,
                    None => class.arch.push((ty, count)),
                }
            }
        }
        let chosen: HashMap<usize, StdarchType> = classes
            .into_iter()
            .filter(|(_, class)| !class.pinned)
            .filter_map(|(root, class)| {
                let arch_total: u32 = class.arch.iter().map(|(_, count)| count).sum();
                let (ty, count) = class.arch.iter().copied().max_by_key(|(_, count)| *count)?;
                let arch_cost = class.simd + arch_total - count;
                (arch_cost <= arch_total).then_some((root, ty))
            })
            .collect();
        let nodes: Vec<(ProgramBinding, usize)> =
            self.nodes.iter().map(|(&k, &v)| (k, v)).collect();
        nodes
            .into_iter()
            .filter_map(|(key, node)| Some((key, *chosen.get(&self.find(node))?)))
            .collect()
    }
}

fn is_vector(ty: &ir::Type) -> bool {
    matches!(ty, ir::Type::Vector { scalable: None, .. })
}

fn represented(program: &Program<'_>, unit: UnitId, ty: &ir::Type) -> bool {
    is_vector(ty) || program.vector_tuple_length(unit, ty).is_some()
}

fn parameters(function: &ir::Function) -> Option<&[slate_parser::ast::Span<ir::Parameter>]> {
    match &function.parameters {
        Parameters::Prototype {
            fixed,
            variadic: false,
        } => Some(fixed),
        _ => None,
    }
}

fn return_slot(program: &Program<'_>, unit: UnitId, function: &ir::Function) -> bool {
    function
        .return_type
        .as_ref()
        .is_some_and(|ty| represented(program, unit, ty))
}

struct Context<'p, 'm> {
    program: &'p Program<'m>,
    stdarch: &'p HashMap<ProgramBinding, &'static StdarchFn>,
    participating: &'p [bool],
}

impl Context<'_, '_> {
    fn stdarch(&self, unit: UnitId, callee: &Callee) -> Option<&'static StdarchFn> {
        let Callee::Direct(binding) = callee else {
            return None;
        };
        self.stdarch
            .get(&ProgramBinding {
                unit,
                binding: *binding,
            })
            .copied()
    }

    fn participating(&self, unit: UnitId, callee: &Callee) -> Option<FunctionId> {
        let id = self.program.callee(unit, callee)?;
        self.participating[id.0 as usize].then_some(id)
    }
}

struct Walker<'c, 'p, 'm> {
    context: &'c Context<'p, 'm>,
    graph: &'c mut Graph,
    unit: UnitId,
    returns: Option<usize>,
    inner_functions: bool,
    macro_values: &'c ir::MacroValues,
}

impl Walker<'_, '_, '_> {
    fn node(&self, binding: BindingId) -> Option<usize> {
        self.graph
            .nodes
            .get(&ProgramBinding {
                unit: self.unit,
                binding,
            })
            .copied()
    }

    fn represented(&self, ty: &ir::Type) -> bool {
        represented(self.context.program, self.unit, ty)
    }

    fn element(&self, place: &Place) -> Option<(usize, u32)> {
        let (binding, _, length) = super::tuple_element_place(place, |value| {
            self.macro_values.contains_key(&value.node.id)
        })?;
        Some((self.node(binding)?, length))
    }

    fn declare(&mut self, variable: &ir::Variable) {
        if !self.represented(&variable.ty) {
            return;
        }
        let pinned = variable.storage != StorageDuration::Automatic
            || variable.byref
            || variable.register.is_some()
            || variable.cleanup.is_some();
        let node = self.graph.add(
            ProgramBinding {
                unit: self.unit,
                binding: variable.id,
            },
            pinned,
        );
        if let Some(initializer) = &variable.initializer {
            self.flow(initializer, Sink::Node(node));
        }
    }

    fn pin(&mut self, binding: BindingId) {
        if let Some(node) = self.node(binding) {
            self.graph.pinned[node] = true;
        }
    }

    fn written(&mut self, place: &Place, value: &Value, ordering_free: bool) {
        if !ordering_free {
            return;
        }
        if let PlaceKind::Binding(binding) = place.kind
            && let Some(node) = self.node(binding)
        {
            self.graph.plain_uses[node] += 1;
            self.flow(value, Sink::Node(node));
        } else if let Some((tuple, length)) = self.element(place) {
            self.graph.plain_uses[tuple] += 1;
            self.flow_element(value, tuple, length);
        }
    }

    fn flow_element(&mut self, value: &Value, tuple: usize, length: u32) {
        match &value.node.value {
            ValueKind::Copy { operand, .. } => self.flow_element(operand, tuple, length),
            ValueKind::Read {
                place,
                ordering: None,
            } if let Some((source, source_length)) = self.element(place)
                && source_length == length =>
            {
                self.graph.handled_reads[source] += 1;
                self.graph.union(source, tuple);
            }
            ValueKind::Call { callee, .. }
                if let Some(intrinsic) = self.context.stdarch(self.unit, callee)
                    && let Some(ty) = super::tuple_of(intrinsic.ret, length) =>
            {
                self.graph.vote(tuple, ty);
            }
            _ => self.graph.simd[tuple] += 1,
        }
    }

    fn flow(&mut self, value: &Value, sink: Sink) {
        match &value.node.value {
            ValueKind::Copy { operand, .. } => self.flow(operand, sink),
            ValueKind::Aggregate { .. }
                if let Sink::Node(tuple) = sink
                    && let Some(length) = self
                        .context
                        .program
                        .vector_tuple_length(self.unit, &value.ty)
                    && let Some(elements) = super::tuple_aggregate(value) =>
            {
                for element in elements {
                    self.flow_element(element, tuple, length);
                }
            }
            ValueKind::Read {
                place,
                ordering: None,
            } if let Some((tuple, length)) = self.element(place) => {
                if let Sink::Arch(ty) = sink
                    && let Some(ty) = super::tuple_of(ty, length)
                {
                    self.graph.handled_reads[tuple] += 1;
                    self.graph.vote(tuple, ty);
                }
            }
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(binding),
                        ..
                    },
                ordering: None,
            } if let Some(node) = self.node(*binding) => {
                self.graph.handled_reads[node] += 1;
                match sink {
                    Sink::Node(target) => self.graph.union(node, target),
                    Sink::Arch(ty) => self.graph.vote(node, ty),
                }
            }
            ValueKind::Call { callee, .. }
                if let Some(intrinsic) = self.context.stdarch(self.unit, callee) =>
            {
                if let (Sink::Node(target), StdarchType::Vector { .. }) = (sink, intrinsic.ret) {
                    self.graph.vote(target, intrinsic.ret);
                }
            }
            ValueKind::Call { callee, .. }
                if let Some(function) = self.context.participating(self.unit, callee)
                    && let Some(entry) = self.context.program.function(function)
                    && return_slot(self.context.program, entry.unit, &entry.function.value) =>
            {
                let returned = self.graph.add(
                    ProgramBinding {
                        unit: entry.unit,
                        binding: entry.function.value.id,
                    },
                    false,
                );
                match sink {
                    Sink::Node(target) => self.graph.union(returned, target),
                    Sink::Arch(ty) => self.graph.vote(returned, ty),
                }
            }
            _ if self.represented(&value.ty) => {
                if let Sink::Node(target) = sink {
                    self.graph.simd[target] += 1;
                }
            }
            _ => {}
        }
    }

    fn call(&mut self, callee: &Callee, arguments: &[Value]) {
        if let Some(intrinsic) = self.context.stdarch(self.unit, callee) {
            let mut params = intrinsic.params.iter();
            for (index, argument) in arguments.iter().enumerate() {
                if intrinsic.immediate(index).is_some() {
                    continue;
                }
                if let Some(&param @ StdarchType::Vector { .. }) = params.next() {
                    self.flow(argument, Sink::Arch(param));
                }
            }
            return;
        }
        let Some(function) = self.context.participating(self.unit, callee) else {
            return;
        };
        let Some(entry) = self.context.program.function(function) else {
            return;
        };
        let Some(fixed) = parameters(&entry.function.value) else {
            return;
        };
        for (parameter, argument) in fixed.iter().zip(arguments) {
            if represented(self.context.program, entry.unit, &parameter.value.ty) {
                let node = self.graph.add(
                    ProgramBinding {
                        unit: entry.unit,
                        binding: parameter.value.id,
                    },
                    false,
                );
                self.flow(argument, Sink::Node(node));
            }
        }
    }
}

impl ReadVisitor for Walker<'_, '_, '_> {
    fn function(&mut self, _: &ir::Function, captures: &[ir::BlockCapture]) {
        self.inner_functions = true;
        for capture in captures {
            self.pin(capture.id);
        }
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Let(variable) => self.declare(variable),
            Statement::Temporary {
                id,
                ty,
                initializer,
                ..
            } if self.represented(ty) => {
                let node = self.graph.add(
                    ProgramBinding {
                        unit: self.unit,
                        binding: *id,
                    },
                    false,
                );
                if let Some(initializer) = initializer {
                    self.flow(initializer, Sink::Node(node));
                }
            }
            Statement::Write {
                place,
                value,
                ordering,
                ..
            } => self.written(place, value, ordering.is_none()),
            Statement::Return(Some(value)) => {
                if let Some(returns) = self.returns {
                    self.flow(value, Sink::Node(returns));
                }
            }
            Statement::NestedFunction(nested) => {
                self.inner_functions = true;
                for capture in &nested.captures {
                    self.pin(capture.id);
                }
            }
            Statement::OmpParallel(parallel) => {
                for shared in &parallel.shared {
                    self.pin(shared.binding);
                }
                for private in &parallel.private {
                    self.pin(private.original);
                    self.pin(private.copy.id);
                }
            }
            Statement::OmpFor(omp) => {
                for private in &omp.private {
                    self.pin(private.original);
                    self.pin(private.copy.id);
                }
            }
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        if self.macro_values.contains_key(&value.node.id)
            && let Some(binding) = read_binding(value)
        {
            self.pin(binding);
        }
        match &value.node.value {
            ValueKind::Read {
                place,
                ordering: None,
            } if let Some((tuple, _)) = self.element(place) => {
                if self.macro_values.contains_key(&value.node.id) {
                    self.graph.pinned[tuple] = true;
                }
                self.graph.reads[tuple] += 1;
                self.graph.plain_uses[tuple] += 1;
            }
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(binding),
                        ..
                    },
                ordering: None,
            } => {
                if let Some(node) = self.node(*binding) {
                    self.graph.reads[node] += 1;
                    self.graph.plain_uses[node] += 1;
                }
            }
            ValueKind::Call {
                callee, arguments, ..
            } => self.call(callee, arguments),
            ValueKind::Block(block) => {
                self.inner_functions = true;
                for capture in &block.captures {
                    self.pin(capture.id);
                }
            }
            _ => {}
        }
    }

    fn place(&mut self, place: &Place) {
        if let PlaceKind::Binding(binding) = place.kind
            && let Some(node) = self.node(binding)
        {
            self.graph.place_uses[node] += 1;
        }
    }
}

fn read_binding(value: &Value) -> Option<BindingId> {
    match &value.node.value {
        ValueKind::Copy { operand, .. } => read_binding(operand),
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(binding),
                    ..
                },
            ..
        } => Some(*binding),
        _ => None,
    }
}

fn address_taken(program: &Program<'_>) -> Vec<bool> {
    struct Decays(Vec<BindingId>);
    impl ReadVisitor for Decays {
        fn value(&mut self, value: &Value) {
            if let ValueKind::FunctionDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(binding),
                        ..
                    },
            } = &value.node.value
            {
                self.0.push(*binding);
            }
        }
    }
    let mut taken = vec![false; program.functions().len()];
    for (unit, program_unit) in program.units() {
        let mut decays = Decays(Vec::new());
        ir::walk_module_ref(program_unit.module, &mut decays);
        for binding in decays.0 {
            if let Some(id) = program.callee(unit, &Callee::Direct(binding)) {
                taken[id.0 as usize] = true;
            }
        }
    }
    taken
}

pub(crate) fn analyze(
    program: &Program<'_>,
    stdarch: &HashMap<ProgramBinding, &'static StdarchFn>,
) -> HashMap<ProgramBinding, StdarchType> {
    if stdarch.is_empty() {
        return HashMap::new();
    }
    let taken = address_taken(program);
    let participating: Vec<bool> = program
        .functions()
        .map(|(id, entry)| {
            let function = &entry.function.value;
            has_known_body(function)
                && function.name != "main"
                && parameters(function).is_some()
                && !taken[id.0 as usize]
                && !stdarch.contains_key(&ProgramBinding {
                    unit: entry.unit,
                    binding: function.id,
                })
        })
        .collect();
    let context = Context {
        program,
        stdarch,
        participating: &participating,
    };
    let mut graph = Graph::new();
    for (id, entry) in program.functions() {
        let function = &entry.function.value;
        let Some(body) = &function.body else { continue };
        if stdarch.contains_key(&ProgramBinding {
            unit: entry.unit,
            binding: function.id,
        }) {
            continue;
        }
        let pinned_signature = !participating[id.0 as usize];
        let mut members = Vec::new();
        for parameter in parameters(function).unwrap_or_default() {
            if represented(program, entry.unit, &parameter.value.ty) {
                members.push(graph.add(
                    ProgramBinding {
                        unit: entry.unit,
                        binding: parameter.value.id,
                    },
                    pinned_signature,
                ));
            }
        }
        let returns = return_slot(program, entry.unit, function).then(|| {
            graph.add(
                ProgramBinding {
                    unit: entry.unit,
                    binding: function.id,
                },
                pinned_signature,
            )
        });
        let first = graph.parent.len();
        let mut walker = Walker {
            context: &context,
            graph: &mut graph,
            unit: entry.unit,
            returns,
            inner_functions: false,
            macro_values: &program.unit(entry.unit).module.macro_values,
        };
        ir::walk_statements_ref(body, &mut walker);
        if walker.inner_functions {
            members.extend(returns);
            members.extend(first..graph.parent.len());
            for node in members {
                graph.pinned[node] = true;
            }
        }
    }
    let mut chosen = graph.classes();
    let mut declarations = Vec::new();
    for (unit, program_unit) in program.units() {
        for declaration in program_unit
            .module
            .functions
            .iter()
            .filter(|function| function.body.is_none())
        {
            let Some(id) = program.callee(unit, &Callee::Direct(declaration.value.id)) else {
                continue;
            };
            let Some(entry) = program.function(id) else {
                continue;
            };
            let definition = &entry.function.value;
            let at = |binding| ProgramBinding {
                unit: entry.unit,
                binding,
            };
            if let Some(&ty) = chosen.get(&at(definition.id)) {
                declarations.push((
                    ProgramBinding {
                        unit,
                        binding: declaration.value.id,
                    },
                    ty,
                ));
            }
            for (declared, defined) in parameters(&declaration.value)
                .unwrap_or_default()
                .iter()
                .zip(parameters(definition).unwrap_or_default())
            {
                if let Some(&ty) = chosen.get(&at(defined.value.id)) {
                    declarations.push((
                        ProgramBinding {
                            unit,
                            binding: declared.value.id,
                        },
                        ty,
                    ));
                }
            }
        }
    }
    chosen.extend(declarations);
    chosen
}
