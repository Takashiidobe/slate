use crate::ast::Span;
use crate::ir::*;
use foldhash::HashSet;

#[derive(Default)]
pub(super) struct Footprint {
    reads: HashSet<BindingId>,
    writes: HashSet<BindingId>,
    reads_shared: bool,
    writes_shared: bool,
    reads_memory: bool,
    writes_memory: bool,
    ordered: bool,
}

impl Footprint {
    pub(super) fn clobbers(&self, other: &Self) -> bool {
        !self.writes.is_disjoint(&other.reads)
            || (self.writes_memory && (other.reads_memory || other.reads_shared))
            || (self.writes_shared && other.reads_memory)
    }

    pub(super) fn conflicts(&self, other: &Self) -> bool {
        (self.ordered && other.ordered)
            || !self.writes.is_disjoint(&other.writes)
            || self.clobbers(other)
            || other.clobbers(self)
    }
}

pub(super) fn accessed_binding(place: &Place) -> Option<BindingId> {
    match &place.kind {
        PlaceKind::Binding(id) => Some(*id),
        PlaceKind::Field { base, .. }
        | PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Lane { base, .. }
        | PlaceKind::Swizzle { base, .. } => accessed_binding(base),
        PlaceKind::Deref(_)
        | PlaceKind::Index { .. }
        | PlaceKind::CompoundLiteral { .. }
        | PlaceKind::Temporary { .. } => None,
    }
}

pub(super) fn shared_bindings(module: &Module) -> HashSet<BindingId> {
    let mut shared = Shared(
        module
            .globals
            .iter()
            .map(|global| global.variable.id)
            .collect(),
    );
    walk_module_ref(module, &mut shared);
    shared.0
}

struct Shared(HashSet<BindingId>);

impl ReadVisitor for Shared {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Let(variable)
                if variable.byref || variable.storage != StorageDuration::Automatic =>
            {
                self.0.insert(variable.id);
            }
            Statement::NestedFunction(nested) => {
                self.0
                    .extend(nested.captures.iter().map(|capture| capture.id));
            }
            Statement::OmpParallel(region) => {
                self.0
                    .extend(region.shared.iter().map(|shared| shared.binding));
            }
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                self.0.extend(accessed_binding(place));
            }
            ValueKind::Block(block) => {
                self.0.extend(
                    block
                        .captures
                        .iter()
                        .filter(|capture| capture.by_reference)
                        .map(|capture| capture.id),
                );
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "no other value lets a pointer or an inner function reach a local"
            )]
            _ => {}
        }
    }
}

pub(super) struct Footprints<'a> {
    pub(super) shared: &'a HashSet<BindingId>,
    pub(super) effect_free: &'a HashSet<BindingId>,
}

impl Footprints<'_> {
    pub(super) fn of_value(&self, value: &Value) -> Footprint {
        let mut collector = self.collector();
        walk_value_ref(value, &mut collector);
        collector.found
    }

    pub(super) fn of_address(&self, place: &Place) -> Footprint {
        let mut collector = self.collector();
        walk_place_ref(place, &mut collector);
        collector.found
    }

    pub(super) fn of_statements(&self, body: &[Span<Statement>]) -> Footprint {
        let mut collector = self.collector();
        walk_statements_ref(body, &mut collector);
        collector.found
    }

    fn collector(&self) -> Collector<'_> {
        Collector {
            context: self,
            found: Footprint::default(),
        }
    }
}

struct Collector<'a> {
    context: &'a Footprints<'a>,
    found: Footprint,
}

impl Collector<'_> {
    fn read(&mut self, place: &Place) {
        self.found.ordered |= place.access.volatile || place.access.atomic;
        match accessed_binding(place) {
            Some(id) => {
                self.found.reads.insert(id);
                self.found.reads_shared |= self.context.shared.contains(&id);
            }
            None => self.found.reads_memory = true,
        }
    }

    fn write(&mut self, place: &Place) {
        self.found.ordered |= place.access.volatile || place.access.atomic;
        match accessed_binding(place) {
            Some(id) => {
                let shared = self.context.shared.contains(&id);
                self.found.writes.insert(id);
                self.found.writes_shared |= shared;
                self.found.ordered |= shared;
            }
            None => {
                self.found.writes_memory = true;
                self.found.ordered = true;
            }
        }
    }

    fn opaque(&mut self) {
        self.found.ordered = true;
        self.found.reads_memory = true;
        self.found.writes_memory = true;
    }
}

impl ReadVisitor for Collector<'_> {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Write { place, .. } => self.write(place),
            Statement::Fence { .. } | Statement::Assert { .. } => self.opaque(),
            Statement::Asm(asm) => {
                self.opaque();
                for operand in &asm.operands {
                    match &operand.kind {
                        AsmOperandKind::Out { place, .. }
                        | AsmOperandKind::InOut { place, .. }
                        | AsmOperandKind::Memory { place, .. }
                        | AsmOperandKind::InPlace(place) => {
                            self.read(place);
                            self.write(place);
                        }
                        AsmOperandKind::In(_) | AsmOperandKind::Symbol(_) => {}
                    }
                }
            }
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::Read { place, .. } => self.read(place),
            ValueKind::Store { place, .. } => self.write(place),
            ValueKind::Update { place, .. } => {
                self.read(place);
                self.write(place);
            }
            ValueKind::Overflow {
                result: OverflowResult::Store(place),
                ..
            } => self.write(place),
            ValueKind::VaArg { list, .. }
            | ValueKind::VaStart { list, .. }
            | ValueKind::VaEnd { list, .. } => {
                self.read(list);
                self.write(list);
                self.opaque();
            }
            ValueKind::VaCopy {
                destination,
                source,
                ..
            } => {
                self.read(source);
                self.write(destination);
            }
            ValueKind::CompareExchange { place, .. } => {
                self.read(place);
                self.write(place);
                self.opaque();
            }
            ValueKind::Call {
                callee: Callee::Direct(id),
                ..
            } if self.context.effect_free.contains(id) => {
                self.found.reads_memory = true;
            }
            ValueKind::Call { .. }
            | ValueKind::Intrinsic { .. }
            | ValueKind::Fence { .. }
            | ValueKind::Assert { .. } => {
                self.opaque();
            }
            ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::Copy { .. }
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::Seh(_)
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
            | ValueKind::Block(_)
            | ValueKind::Capture { .. }
            | ValueKind::Convert { .. }
            | ValueKind::Arith { .. }
            | ValueKind::Overflow {
                result: OverflowResult::Discard(_),
                ..
            }
            | ValueKind::Unary { .. }
            | ValueKind::Compare { .. }
            | ValueKind::Logical { .. }
            | ValueKind::FloatClass { .. }
            | ValueKind::Lane { .. }
            | ValueKind::Shuffle { .. } => {}
        }
    }
}
