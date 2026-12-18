use crate::program::has_known_body;
use foldhash::{HashMap, HashSet};
use slate_parser::ast::{MacroExpansionId, NodeId, Span};
use slate_parser::ir::*;

pub(super) fn transform(module: &mut Module) {
    let mut present = DebugAsserts(false);
    walk_module_ref(module, &mut present);
    if !present.0 {
        return;
    }
    let effect_free = effect_free_functions(module);
    let mut functions = std::mem::take(&mut module.functions);
    let mut discard = Discard {
        effect_free: &effect_free,
        macro_values: &module.macro_values,
        open: Vec::new(),
        nodes: Vec::new(),
        rejected: HashSet::default(),
    };
    for function in &mut functions {
        if let Some(body) = &mut function.value.body {
            walk_body_with_macros(body, &module.macro_values, &mut discard);
        }
    }
    let Discard {
        nodes, rejected, ..
    } = discard;
    module.functions = functions;
    for id in nodes {
        module.c_types.nodes.remove(&id);
        module.metadata.remove(&id);
        module.literal_spellings.remove(&id);
    }
    for expansion in rejected {
        module
            .macro_rejections
            .entry(expansion)
            .or_insert("effectful_debug_assert");
    }
}

struct DebugAsserts(bool);

impl ReadVisitor for DebugAsserts {
    fn statement(&mut self, statement: &Statement) {
        self.0 |= matches!(
            statement,
            Statement::Assert {
                debug_only: true,
                ..
            }
        );
    }
}

fn effect_free_functions(module: &Module) -> HashSet<BindingId> {
    let mut effect_free = HashSet::default();
    let mut callers: HashMap<BindingId, Vec<BindingId>> = HashMap::default();
    let mut effectful = Vec::new();
    let mut analyzed = HashSet::default();
    for function in &module.functions {
        let function = &**function;
        if function.semantics.noreturn {
            continue;
        }
        if function.semantics.memory.is_some() {
            effect_free.insert(function.id);
            continue;
        }
        let Some(body) = function.body.as_ref().filter(|_| has_known_body(function)) else {
            continue;
        };
        analyzed.insert(function.id);
        let mut effects = Effects {
            locals: locals(function, body),
            ..Effects::default()
        };
        walk_statements_ref(body, &mut effects);
        if effects.found {
            effectful.push(function.id);
        }
        for callee in effects.callees {
            callers.entry(callee).or_default().push(function.id);
        }
    }
    let declared = effect_free.clone();
    effect_free.extend(analyzed.iter().copied());
    for callee in callers.keys() {
        if !effect_free.contains(callee) {
            effectful.push(*callee);
        }
    }
    while let Some(function) = effectful.pop() {
        effect_free.remove(&function);
        for caller in callers.remove(&function).unwrap_or_default() {
            if !declared.contains(&caller) {
                effectful.push(caller);
            }
        }
    }
    effect_free
}

fn locals(function: &Function, body: &[Span<Statement>]) -> HashSet<BindingId> {
    let mut locals = Locals::default();
    if let Parameters::Prototype { fixed, .. } = &function.parameters {
        locals
            .0
            .extend(fixed.iter().map(|parameter| parameter.value.id));
    }
    walk_statements_ref(body, &mut locals);
    locals.0
}

#[derive(Default)]
struct Locals(HashSet<BindingId>);

impl ReadVisitor for Locals {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Let(variable) if variable.storage == StorageDuration::Automatic => {
                self.0.insert(variable.id);
            }
            Statement::Temporary { id, .. } => {
                self.0.insert(*id);
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "no other statement declares a local"
            )]
            _ => {}
        }
    }
}

#[derive(Default)]
struct Effects {
    locals: HashSet<BindingId>,
    callees: Vec<BindingId>,
    found: bool,
}

impl Effects {
    fn writes(&mut self, place: &Place) {
        self.found |= !self.local(place);
    }

    fn local(&self, place: &Place) -> bool {
        match &place.kind {
            PlaceKind::Binding(id) => self.locals.contains(id),
            PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Field { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.local(base),
            PlaceKind::Index { base: pointer, .. } | PlaceKind::Deref(pointer) => {
                self.points_to_local(pointer)
            }
            PlaceKind::Temporary { .. } => true,
            PlaceKind::CompoundLiteral { .. } => false,
        }
    }

    fn points_to_local(&self, pointer: &Value) -> bool {
        match &pointer.node.value {
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => self.local(place),
            ValueKind::PointerOffset { pointer, .. } => self.points_to_local(pointer),
            #[expect(
                slate::sensitive_wildcard,
                reason = "any other pointer may reach memory the caller can see"
            )]
            _ => false,
        }
    }
}

impl ReadVisitor for Effects {
    fn function(&mut self, _: &Function, _: &[BlockCapture]) {
        self.found = true;
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Write {
                place, ordering, ..
            } => {
                self.found |= ordering.is_some();
                self.writes(place);
            }
            Statement::Let(variable) => {
                self.found |= variable.cleanup.is_some()
                    || variable.access.volatile
                    || variable.access.atomic;
            }
            Statement::Fence { .. }
            | Statement::Assert {
                debug_only: false, ..
            }
            | Statement::ComputedGoto(_)
            | Statement::Asm(_)
            | Statement::SehTry { .. }
            | Statement::SehLeave(_)
            | Statement::OmpParallel(_)
            | Statement::OmpFor(_)
            | Statement::NestedFunction(_) => self.found = true,
            Statement::Comment(_)
            | Statement::Temporary { .. }
            | Statement::Assert {
                debug_only: true, ..
            }
            | Statement::Expression(_)
            | Statement::Return(_)
            | Statement::Block(_)
            | Statement::Defer(_)
            | Statement::LabeledBlock { .. }
            | Statement::Null
            | Statement::If { .. }
            | Statement::While { .. }
            | Statement::DoWhile { .. }
            | Statement::For { .. }
            | Statement::Switch { .. }
            | Statement::Case { .. }
            | Statement::Default { .. }
            | Statement::Break(_)
            | Statement::Continue(_)
            | Statement::Goto(_)
            | Statement::Label { .. }
            | Statement::MacroExpansion { .. } => {}
        }
    }

    fn place(&mut self, place: &Place) {
        self.found |= place.access.volatile || place.access.atomic;
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::Call {
                callee: Callee::Direct(callee),
                ..
            } => self.callees.push(*callee),
            ValueKind::Read { ordering, .. } => self.found |= ordering.is_some(),
            ValueKind::Store {
                place, ordering, ..
            }
            | ValueKind::Update {
                place, ordering, ..
            } => {
                self.found |= ordering.is_some();
                self.writes(place);
            }
            ValueKind::Overflow { result, .. } => {
                if let Some(place) = result.place() {
                    self.writes(place);
                }
            }
            ValueKind::Call {
                callee: Callee::Indirect(_),
                ..
            }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. }
            | ValueKind::Assert {
                debug_only: false, ..
            }
            | ValueKind::Seh(_)
            | ValueKind::VaArg { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. }
            | ValueKind::Block(_)
            | ValueKind::Intrinsic { .. } => self.found = true,
            ValueKind::Assert {
                debug_only: true, ..
            }
            | ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::Copy { .. }
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::Void
            | ValueKind::CodeUnits(_)
            | ValueKind::Aggregate { .. }
            | ValueKind::ArrayDecay { .. }
            | ValueKind::FunctionDecay { .. }
            | ValueKind::OldValue
            | ValueKind::PointerOffset { .. }
            | ValueKind::PointerDifference { .. }
            | ValueKind::Conditional { .. }
            | ValueKind::Sequence { .. }
            | ValueKind::AddressOf(_)
            | ValueKind::StatementExpression(_)
            | ValueKind::Capture { .. }
            | ValueKind::Convert { .. }
            | ValueKind::Arith { .. }
            | ValueKind::Unary { .. }
            | ValueKind::Compare { .. }
            | ValueKind::Logical { .. }
            | ValueKind::FloatClass { .. }
            | ValueKind::Lane { .. }
            | ValueKind::Shuffle { .. } => {}
        }
    }
}

#[derive(Default)]
struct Nodes(Vec<NodeId>);

impl ReadVisitor for Nodes {
    fn value(&mut self, value: &Value) {
        self.0.push(value.node.id);
    }

    fn place(&mut self, place: &Place) {
        self.0.push(place.id);
    }
}

struct Discard<'a> {
    effect_free: &'a HashSet<BindingId>,
    macro_values: &'a MacroValues,
    open: Vec<MacroExpansionId>,
    nodes: Vec<NodeId>,
    rejected: HashSet<MacroExpansionId>,
}

impl Discard<'_> {
    fn effectful(&self, condition: &Value) -> bool {
        let mut effects = Effects::default();
        walk_value_ref(condition, &mut effects);
        effects.found
            || effects
                .callees
                .iter()
                .any(|callee| !self.effect_free.contains(callee))
    }
}

impl Visitor for Discard<'_> {
    fn enter_expansion(&mut self, expansion: MacroExpansionId) {
        self.open.push(expansion);
    }

    fn leave_expansion(&mut self, _: MacroExpansionId) {
        self.open.pop();
    }

    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        let before = body.len();
        let mut dropped = Nodes::default();
        body.retain(|statement| {
            let Statement::Assert {
                condition: Some(condition),
                debug_only: true,
                ..
            } = &statement.value
            else {
                return true;
            };
            if !self.effectful(condition) {
                return true;
            }
            dropped.0.push(statement.id);
            walk_value_ref(condition, &mut dropped);
            false
        });
        for id in &dropped.0 {
            if let Some(wraps) = self.macro_values.get(id) {
                self.rejected
                    .extend(wraps.iter().map(|wrap| wrap.expansion()));
            }
        }
        if body.is_empty() && before != 0 {
            self.rejected.extend(self.open.last());
        }
        self.nodes.append(&mut dropped.0);
    }
}
