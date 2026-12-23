use super::evaluation_order::{EvaluationOrder, Operator};
use super::footprint::{Footprint, Footprints};
use super::numeric::{ResolveError, conversion, integer_fits};
use crate::ast::{Sequencing, Span};
use crate::ir::*;
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use std::sync::Arc;

pub(super) fn has_effects(value: &Value) -> bool {
    Hoister::new(0, 0, HashMap::new(), HashSet::new()).effects(value)
}

pub(super) fn droppable(value: &Value, effect_free: HashSet<BindingId>) -> bool {
    struct Plain(bool);
    impl ReadVisitor for Plain {
        fn place(&mut self, place: &Place) {
            self.0 &= !place.access.volatile && !place.access.atomic;
        }
    }
    let mut plain = Plain(!Hoister::new(0, 0, HashMap::new(), effect_free).effects(value));
    walk_value_ref(value, &mut plain);
    plain.0
}

pub(super) fn place_has_effects(place: &Place) -> bool {
    Hoister::new(0, 0, HashMap::new(), HashSet::new()).place_effects(place)
}

fn is_constant(value: &Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } | ValueKind::Null => true,
        ValueKind::Convert { operand, .. } => is_constant(operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "a non-constant result only costs a temporary; the listed kinds are the leaf constants and their conversions"
        )]
        _ => false,
    }
}

fn is_null_constant(value: &Value) -> bool {
    match &value.node.value {
        ValueKind::Null => true,
        ValueKind::Convert { operand, .. } => is_null_constant(operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only Null is a null pointer constant; conversions of it are listed"
        )]
        _ => false,
    }
}

fn null_comparison_outcome(condition: &Value) -> Option<bool> {
    match &condition.node.value {
        ValueKind::Compare {
            op: op @ (CompareOp::Eq | CompareOp::Ne),
            left,
            right,
            ..
        } if is_null_constant(left) && is_null_constant(right) => Some(matches!(op, CompareOp::Eq)),
        _ => None,
    }
}

fn volatile_address(place: &Place) -> bool {
    match &place.kind {
        PlaceKind::Binding(_) => false,
        PlaceKind::CompoundLiteral {
            storage: StorageDuration::Automatic,
            ..
        } => true,
        PlaceKind::Deref(value)
        | PlaceKind::CompoundLiteral {
            initializer: value, ..
        }
        | PlaceKind::Temporary {
            initializer: value, ..
        } => !repeatable(value),
        PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Field { base, .. }
        | PlaceKind::Swizzle { base, .. } => volatile_address(base),
        PlaceKind::Index { base, index } => !repeatable(base) || !repeatable(index),
        PlaceKind::Lane { base, index } => volatile_address(base) || !repeatable(index),
    }
}

pub(super) fn repeatable(value: &Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } | ValueKind::Null => true,
        ValueKind::Read {
            place,
            ordering: None,
        } => !place.access.volatile && !place.access.atomic && !volatile_address(place),
        ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
            !volatile_address(place)
        }
        ValueKind::Copy { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::Convert { operand, .. } => repeatable(operand),
        ValueKind::Arith { left, right, .. }
        | ValueKind::PointerOffset {
            pointer: left,
            amount: right,
            ..
        } => repeatable(left) && repeatable(right),
        #[expect(
            slate::sensitive_wildcard,
            reason = "any other address is saved in a temporary, which only costs the temporary"
        )]
        _ => false,
    }
}

fn captures_update(value: &Value) -> bool {
    matches!(
        &value.node.value,
        ValueKind::Capture { value, .. }
            if matches!(value.node.value, ValueKind::Update { ordering: None, .. })
    )
}

fn promoted_assignment(value: Value) -> Value {
    let mut inner = &value;
    while let ValueKind::Convert {
        operand,
        reason: ConversionReason::Promotion,
        ..
    } = &inner.node.value
    {
        inner = operand;
    }
    match inner.node.value {
        ValueKind::Store { .. } | ValueKind::Update { ordering: None, .. } => inner.clone(),
        _ if captures_update(inner) => inner.clone(),
        _ => value,
    }
}

fn assigned_value(place: &Place, value: Value) -> Value {
    let (
        PlaceKind::Field {
            bits: Some(bits), ..
        },
        Type::Numeric(NumericType::Integer { width, signed, .. }),
    ) = (&place.kind, &place.ty)
    else {
        return value;
    };
    if bits.width >= *width {
        return value;
    }
    let field = Type::Numeric(NumericType::Integer {
        width: bits.width,
        signed: *signed,
        bit_precise: true,
    });
    let fits = ConversionSema::Fits(integer_fits(&value, bits.width, *signed));
    let truncated = conversion(
        value,
        field,
        ConversionKind::Truncate,
        ConversionReason::Assign,
        fits,
    );
    conversion(
        truncated,
        place.ty.clone(),
        ConversionKind::Widen,
        ConversionReason::Assign,
        ConversionSema::Exact,
    )
}

pub(super) struct Hoister {
    pub(super) next_id: u32,
    old: Vec<Value>,
    unsequenced: bool,
    next_operand_group: u32,
    open_assignments: Vec<u32>,
    captured_assignment: Option<u32>,
    residual_writes: usize,
    pub(super) evaluation_order: EvaluationOrder,
    pub(super) source_ordered_builtins: HashSet<BindingId>,
    pub(super) access: HashMap<BindingId, Access>,
    pub(super) shared: HashSet<BindingId>,
    effect_free: HashSet<BindingId>,
    calls_without_effects: bool,
    inlined: HashMap<BindingId, Value>,
    pub(super) c_nodes: HashMap<crate::ast::NodeId, super::ctype::QualType>,
    pub(super) c_bindings: HashMap<BindingId, super::ctype::QualType>,
    pub(super) macro_roots: HashMap<crate::ast::NodeId, Vec<crate::ast::MacroExpansionId>>,
    pub(super) split_expansions: HashSet<crate::ast::MacroExpansionId>,
    pub(super) hoisted_runs: HashMap<crate::ast::NodeId, HoistedRun>,
}

impl Hoister {
    pub(super) fn new(
        next_id: u32,
        _pointer_width: u32,
        access: HashMap<BindingId, Access>,
        effect_free: HashSet<BindingId>,
    ) -> Self {
        Self {
            next_id,
            old: Vec::new(),
            unsequenced: false,
            next_operand_group: 0,
            open_assignments: Vec::new(),
            captured_assignment: None,
            residual_writes: 0,
            evaluation_order: EvaluationOrder::default(),
            source_ordered_builtins: HashSet::new(),
            access,
            shared: HashSet::new(),
            effect_free,
            calls_without_effects: false,
            inlined: HashMap::new(),
            c_nodes: HashMap::new(),
            c_bindings: HashMap::new(),
            macro_roots: HashMap::new(),
            split_expansions: HashSet::new(),
            hoisted_runs: HashMap::new(),
        }
    }

    /// C11 6.5p2 leaves the relative order of these operands unspecified, so the
    /// order hoisting commits to is arbitrary. Slate follows Clang; see
    /// `wiki/concepts/ir/control-flow.md`.
    fn grouped<T>(&mut self, unsequenced: bool, hoist: impl FnOnce(&mut Self) -> T) -> T {
        let outer = self.unsequenced;
        self.unsequenced = outer || unsequenced;
        let result = hoist(self);
        self.unsequenced = outer;
        result
    }

    fn temporary(&mut self, value: Value, out: &mut Vec<Span<Statement>>) -> Value {
        let place = self.declare(&value, Some(value.clone()), out);
        let read = value.node.derive(ValueKind::Read {
            place,
            ordering: None,
        });
        self.inherit_c_type(value.node.id, read.id);
        Value {
            ty: value.ty,
            node: read,
        }
    }

    fn operand_group<'a>(
        &mut self,
        mut operands: impl ExactSizeIterator<Item = &'a Value>,
    ) -> Option<u32> {
        (operands.len() > 1 && operands.any(|value| self.effects(value))).then(|| self.new_group())
    }

    fn new_group(&mut self) -> u32 {
        let group = self.next_operand_group;
        self.next_operand_group += 1;
        group
    }

    fn progress(&self, out: &[Span<Statement>]) -> Progress {
        Progress {
            statements: out.len(),
            residual_writes: self.residual_writes,
        }
    }

    fn complete_before_result(
        &self,
        start: Progress,
        value: Option<&mut Value>,
        out: &mut [Span<Statement>],
    ) {
        if self.progress(out) == start {
            return;
        }
        let mut value = value;
        for &group in &self.open_assignments {
            let marker = Sequencing::CompletedBeforeResult(group);
            for statement in &mut out[start.statements..] {
                mark_once(statement, marker);
            }
            if let Some(value) = &mut value {
                mark_once(&mut value.node, marker);
            }
        }
    }

    fn open_assignment(
        &mut self,
        source: &Span<()>,
        effects: bool,
        out: &[Span<Statement>],
    ) -> Assignment {
        let captured = self.captured_assignment.take();
        let group =
            captured.or_else(|| (effects && !is_builtin_call(source)).then(|| self.new_group()));
        self.open_assignments.extend(group);
        Assignment {
            group,
            captured: captured.is_some(),
            start: self.progress(out),
        }
    }

    fn close_operands(&mut self, assignment: &mut Assignment, out: &[Span<Statement>]) {
        if assignment.group.is_some() {
            self.open_assignments.pop();
        }
        if !assignment.captured && self.progress(out) == assignment.start {
            assignment.group = None;
        }
    }

    fn sequenced(
        &mut self,
        operands: Vec<Value>,
        group: Option<u32>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Vec<Value>, ResolveError> {
        let mut lowered: Vec<Value> = Vec::with_capacity(operands.len());
        for (index, operand) in operands.into_iter().enumerate() {
            let mut hoisted = Vec::new();
            let mut value = self.value(operand, &mut hoisted)?;
            if let Some(group) = group {
                mark_operand(group, index, &mut value, &mut hoisted);
            }
            if !hoisted.is_empty() {
                let later = self.footprints().of_statements(&hoisted);
                let pending: Vec<_> = lowered
                    .iter()
                    .map(|earlier| self.footprints().of_value(earlier))
                    .collect();
                let mut spilled = vec![false; lowered.len()];
                for index in (0..lowered.len()).rev() {
                    spilled[index] = self.effects(&lowered[index])
                        || pending[index].conflicts(&later)
                        || (index + 1..lowered.len()).any(|after| {
                            spilled[after] && pending[index].conflicts(&pending[after])
                        });
                }
                self.spill(&mut lowered, &spilled, out);
            }
            out.append(&mut hoisted);
            lowered.push(value);
        }
        Ok(lowered)
    }

    fn footprints(&self) -> Footprints<'_> {
        Footprints {
            shared: &self.shared,
            effect_free: &self.effect_free,
        }
    }

    fn spill(&mut self, operands: &mut [Value], spilled: &[bool], out: &mut Vec<Span<Statement>>) {
        for (operand, spilled) in operands.iter_mut().zip(spilled) {
            if *spilled {
                *operand = self.temporary(operand.clone(), out);
            }
        }
    }

    fn evaluated_in(
        &mut self,
        operands: Vec<Value>,
        order: &[usize],
        group: Option<u32>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Vec<Value>, ResolveError> {
        const LOST: ResolveError = ResolveError::Internal("evaluation order lost an operand");
        let mut slots: Vec<Option<Value>> = operands.into_iter().map(Some).collect();
        let operands = order
            .iter()
            .map(|index| slots.get_mut(*index).and_then(Option::take).ok_or(LOST))
            .collect::<Result<Vec<_>, _>>()?;
        let mut lowered = self.sequenced(operands, group, out)?;
        let footprints: Vec<_> = lowered
            .iter()
            .map(|operand| self.footprints().of_value(operand))
            .collect();
        let mut spilled = vec![false; lowered.len()];
        for index in (0..lowered.len()).rev() {
            spilled[index] = (index + 1..lowered.len()).any(|after| {
                (spilled[after] || order[after] < order[index])
                    && footprints[index].conflicts(&footprints[after])
            });
        }
        self.spill(&mut lowered, &spilled, out);
        for (index, operand) in order.iter().zip(lowered) {
            *slots.get_mut(*index).ok_or(LOST)? = Some(operand);
        }
        slots.into_iter().map(|slot| slot.ok_or(LOST)).collect()
    }

    fn sequenced_pair(
        &mut self,
        left: Value,
        right: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(Value, Value), ResolveError> {
        let group = self.operand_group([&left, &right].into_iter());
        let operands = vec![left, right];
        let before = out.len();
        let mut lowered = self.sequenced(operands, group, out)?.into_iter();
        match (lowered.next(), lowered.next()) {
            (Some(mut left), Some(right)) => {
                begin_group(group, &mut out[before..], Some(&mut left));
                Ok((left, right))
            }
            _ => Err(ResolveError::Internal("sequenced pair lost an operand")),
        }
    }

    fn operator_pair(
        &mut self,
        operator: Operator,
        left: Value,
        right: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(Value, Value), ResolveError> {
        if !self.evaluation_order.right_first(operator, &left, &right) {
            return self.sequenced_pair(left, right, out);
        }
        let before = out.len();
        let group = self.operand_group([&left, &right].into_iter());
        let later = self.footprints().of_value(&right);
        let left = self.settled_operands(left, &later, out)?;
        if let Some(group) = group {
            for statement in &mut out[before..] {
                mark_sequencing(statement, Sequencing::Operand { group, index: 1 });
            }
        }
        let mut lowered = self
            .evaluated_in(vec![left, right], &[1, 0], group, out)?
            .into_iter();
        match (lowered.next(), lowered.next()) {
            (Some(mut left), Some(right)) => {
                begin_group(group, &mut out[before..], Some(&mut left));
                Ok((left, right))
            }
            _ => Err(ResolveError::Internal("operator pair lost an operand")),
        }
    }

    fn settled_operands(
        &mut self,
        value: Value,
        later: &Footprint,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let ty = value.ty;
        let source = value.node.erased();
        let kind = match value.node.value {
            ValueKind::Copy { operand, reason } => ValueKind::Copy {
                operand: Box::new(self.settled_operands(*operand, later, out)?),
                reason,
            },
            ValueKind::Convert {
                kind,
                operand,
                reason,
                semantics,
            } => ValueKind::Convert {
                kind,
                operand: Box::new(self.settled_operands(*operand, later, out)?),
                reason,
                semantics,
            },
            ValueKind::Read { place, ordering }
                if self.footprints().of_address(&place).conflicts(later) =>
            {
                ValueKind::Read {
                    place: self.stable_place(place, out)?,
                    ordering,
                }
            }
            kind @ ValueKind::Call { .. } => {
                let call = self.value(
                    Value {
                        ty: ty.clone(),
                        node: source.with_value(kind),
                    },
                    out,
                )?;
                return Ok(self.settled_arguments(call, later, out));
            }
            kind => kind,
        };
        Ok(Value {
            ty,
            node: source.with_value(kind),
        })
    }

    fn settled_arguments(
        &mut self,
        mut call: Value,
        later: &Footprint,
        out: &mut Vec<Span<Statement>>,
    ) -> Value {
        if let ValueKind::Call {
            callee, arguments, ..
        } = &mut call.node.value
        {
            let mut operands: Vec<&mut Value> = match callee {
                Callee::Indirect(callee) => vec![callee],
                Callee::Direct(_) => Vec::new(),
            };
            operands.extend(arguments);
            let footprints: Vec<_> = operands
                .iter()
                .map(|operand| self.footprints().of_value(operand))
                .collect();
            let mut spilled = vec![false; operands.len()];
            for index in (0..operands.len()).rev() {
                spilled[index] = footprints[index].conflicts(later)
                    || (index + 1..operands.len()).any(|after| {
                        spilled[after] && footprints[index].conflicts(&footprints[after])
                    });
            }
            for (operand, spilled) in operands.into_iter().zip(spilled) {
                if spilled {
                    *operand = self.temporary(operand.clone(), out);
                }
            }
        }
        call
    }

    fn inherit_c_type(&mut self, from: crate::ast::NodeId, to: crate::ast::NodeId) {
        if let Some(c) = self.c_nodes.get(&from).copied() {
            self.c_nodes.insert(to, c);
        }
    }

    fn fresh_place(&mut self, place: &Place) -> Place {
        let mut copy = place.clone();
        walk_place(
            &mut copy,
            &mut Rekey {
                c_nodes: &mut self.c_nodes,
            },
        );
        copy
    }

    fn fresh_value(&mut self, value: &Value) -> Value {
        let mut copy = value.clone();
        walk_value(
            &mut copy,
            &mut Rekey {
                c_nodes: &mut self.c_nodes,
            },
        );
        copy
    }

    fn declare(
        &mut self,
        source: &Value,
        initializer: Option<Value>,
        out: &mut Vec<Span<Statement>>,
    ) -> Place {
        let id = BindingId(self.next_id);
        self.next_id += 1;
        let temporary = source.node.derive(Statement::Temporary {
            id,
            ty: source.ty.clone(),
            initializer,
            unsequenced: self.unsequenced,
        });
        self.inherit_c_type(source.node.id, temporary.id);
        if let Some(c) = self.c_nodes.get(&source.node.id).copied() {
            self.c_bindings.insert(id, c);
        }
        out.push(temporary);
        Place::new(source.ty.clone(), PlaceKind::Binding(id), Access::default())
    }

    pub(super) fn discard(
        &mut self,
        value: Value,
        span: Option<Span<()>>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let root = value.node.id;
        let expansions = self.macro_roots.get(&root).cloned();
        let before = out.len();
        self.discard_value(value, span, out)?;
        if let Some(expansions) = expansions {
            let intact = out.len() == before + 1
                && matches!(
                    &out[before].value,
                    Statement::Expression(value)
                        if value.node.id == root
                            && !matches!(value.node.value, ValueKind::Update { .. })
                );
            if !intact {
                self.split_expansions.extend(expansions);
            }
        }
        Ok(())
    }

    fn discard_value(
        &mut self,
        value: Value,
        span: Option<Span<()>>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let value = promoted_assignment(value);
        let source = value.node.derive(());
        let node = value.node.erased();
        let ty = value.ty;
        let value = match value.node.value {
            ValueKind::Void if !self.macro_roots.contains_key(&node.id) => return Ok(()),
            ValueKind::Store {
                place,
                value: stored,
                ordering,
            } => {
                let mut source = source;
                source.sequencing = node.sequencing;
                self.store(source, place, *stored, ordering, false, out)?;
                return Ok(());
            }
            ValueKind::Capture {
                id,
                extent,
                value: update,
            } if matches!(update.node.value, ValueKind::Update { ordering: None, .. }) => {
                let update = self.capture_operand(&source, id, *extent, *update, out)?;
                return self.discard_value(update, span, out);
            }
            ValueKind::Update {
                place,
                computation,
                ordering: None,
                ..
            } if !self.unsequenced
                && !self.effects(&computation)
                && !super::sequencing::assignment(&place, &computation) =>
            {
                let mut assignment = self.open_assignment(&node, self.place_effects(&place), out);
                let mut place = if self.place_effects(&place) || volatile_address(&place) {
                    self.stable_place(place, out)?
                } else {
                    self.place(place, out)?
                };
                let after_place = out.len();
                let old = source.derive(ValueKind::OldValue);
                self.inherit_c_type(node.id, old.id);
                self.old.push(Value {
                    ty: place.ty.clone(),
                    node: old,
                });
                let computation = self.value(*computation, out);
                self.old.pop();
                let mut computation = computation?;
                self.close_operands(&mut assignment, out);
                assignment.mark_operands(&mut place, &mut computation, after_place, out);
                let update = Value {
                    ty,
                    node: node.with_value(ValueKind::Update {
                        place,
                        computation: Box::new(computation),
                        postfix: false,
                        ordering: None,
                    }),
                };
                let span = span.unwrap_or(source);
                out.push(span.with_value(Statement::Expression(update)));
                assignment.mark_store(out);
                return Ok(());
            }
            ValueKind::Sequence { left, right } if !self.macro_roots.contains_key(&node.id) => {
                self.discard(*left, None, out)?;
                if matches!(right.node.value, ValueKind::Void) || repeatable(&right) {
                    return Ok(());
                }
                return self.discard(*right, span, out);
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } if self.effects(&then_value) || self.effects(&else_value) => {
                let condition = self.value(*condition, out)?;
                let discarded = Value {
                    ty: Type::Void,
                    node: source.with_value(ValueKind::Void),
                };
                self.branch(&discarded, condition, *then_value, *else_value, out)?;
                return Ok(());
            }
            kind => Value {
                ty,
                node: node.with_value(kind),
            },
        };
        let had_effects = self.effects(&value);
        let first_group = self.next_operand_group;
        let before = out.len();
        let value = self.value(value, out)?;
        let reads_may_conflict = self.next_operand_group != first_group
            && residual_operand_reads(self.footprints(), &value, &out[before..]);
        if reads_may_conflict || !(had_effects && !self.effects(&value)) {
            let span = span.unwrap_or_else(|| value.node.derive(()));
            out.push(span.with_value(Statement::Expression(value)));
        }
        Ok(())
    }

    fn capture_operand(
        &mut self,
        source: &Span<()>,
        id: BindingId,
        operand: Value,
        update: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let effects = self.effects(&operand);
        let mut captured = effects;
        let place_effects = matches!(
            &update.node.value,
            ValueKind::Update { place, .. } if self.place_effects(place)
        );
        if let ValueKind::Update {
            place,
            ordering: None,
            ..
        } = &update.node.value
            && self
                .footprints()
                .of_address(place)
                .conflicts(&self.footprints().of_value(&operand))
        {
            captured |= self.evaluation_order.compound_reads_operand_first();
        }
        if !captured {
            self.inlined.insert(id, operand);
            return Ok(update);
        }
        let start = self.progress(out);
        let group = self.new_group();
        self.open_assignments.push(group);
        let operand = self.value(operand, out)?;
        self.open_assignments.pop();
        let conflict_possible = place_effects || self.progress(out) != start;
        out.push(source.derive(Statement::Temporary {
            id,
            ty: operand.ty.clone(),
            initializer: Some(operand),
            unsequenced: false,
        }));
        if conflict_possible {
            let statements = &mut out[start.statements..];
            mark_statements(group, 1, statements);
            begin_group(Some(group), statements, None);
            self.captured_assignment = Some(group);
        }
        Ok(update)
    }

    pub(super) fn place(
        &mut self,
        place: Place,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Place, ResolveError> {
        let kind = match place.kind {
            PlaceKind::Binding(id) => PlaceKind::Binding(id),
            PlaceKind::Deref(value) => PlaceKind::Deref(Box::new(self.value(*value, out)?)),
            PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer,
            } => PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer: Box::new(self.value(*initializer, out)?),
            },
            PlaceKind::Temporary {
                object,
                initializer,
            } => PlaceKind::Temporary {
                object,
                initializer: Box::new(self.value(*initializer, out)?),
            },
            PlaceKind::ComplexPart { base, imaginary } => PlaceKind::ComplexPart {
                base: Box::new(self.place(*base, out)?),
                imaginary,
            },
            PlaceKind::Field { base, index, bits } => PlaceKind::Field {
                base: Box::new(self.place(*base, out)?),
                index,
                bits,
            },
            PlaceKind::Index { base, index } => {
                let group = self.operand_group([base.as_ref(), index.as_ref()].into_iter());
                let before = out.len();
                let base = self.value(*base, out)?;
                let after_base = out.len();
                let index = self.value(*index, out)?;
                let (mut base, index) =
                    mark_pair(group, base, index, &mut out[before..], after_base - before);
                begin_group(group, &mut out[before..], Some(&mut base));
                PlaceKind::Index {
                    base: Box::new(base),
                    index: Box::new(index),
                }
            }
            PlaceKind::Lane { base, index } => PlaceKind::Lane {
                base: Box::new(self.place(*base, out)?),
                index: Box::new(self.value(*index, out)?),
            },
            PlaceKind::Swizzle { base, lanes } => PlaceKind::Swizzle {
                base: Box::new(self.place(*base, out)?),
                lanes,
            },
        };
        Ok(Place { kind, ..place })
    }

    fn stable_place(
        &mut self,
        place: Place,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Place, ResolveError> {
        let kind = match place.kind {
            PlaceKind::Binding(id) => PlaceKind::Binding(id),
            PlaceKind::Deref(value) => {
                let value = self.value(*value, out)?;
                PlaceKind::Deref(Box::new(self.temporary(value, out)))
            }
            PlaceKind::CompoundLiteral {
                object,
                storage: storage @ StorageDuration::Automatic,
                alignment,
                initializer,
            } => {
                let initializer = self.value(*initializer, out)?;
                let source = initializer.node.derive(());
                let literal = Place::new(
                    place.ty.clone(),
                    PlaceKind::CompoundLiteral {
                        object,
                        storage,
                        alignment,
                        initializer: Box::new(initializer),
                    },
                    place.access,
                );
                self.inherit_c_type(place.id, literal.id);
                let address = Value {
                    ty: Type::Pointer {
                        pointee: Box::new(place.ty.clone()),
                        is_const: false,
                        access: place.access,
                        space: PointerSpace::Default,
                    },
                    node: source.with_value(ValueKind::AddressOf(literal)),
                };
                PlaceKind::Deref(Box::new(self.temporary(address, out)))
            }
            PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer,
            } => PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer: Box::new(self.value(*initializer, out)?),
            },
            PlaceKind::Temporary {
                object,
                initializer,
            } => PlaceKind::Temporary {
                object,
                initializer: Box::new(self.value(*initializer, out)?),
            },
            PlaceKind::ComplexPart { base, imaginary } => PlaceKind::ComplexPart {
                base: Box::new(self.stable_place(*base, out)?),
                imaginary,
            },
            PlaceKind::Field { base, index, bits } => PlaceKind::Field {
                base: Box::new(self.stable_place(*base, out)?),
                index,
                bits,
            },
            PlaceKind::Index { base, index } => {
                let group = self.operand_group([base.as_ref(), index.as_ref()].into_iter());
                let before = out.len();
                let base = self.value(*base, out)?;
                let base = self.temporary(base, out);
                let after_base = out.len();
                let index = self.value(*index, out)?;
                let index = self.temporary(index, out);
                let (base, index) =
                    mark_pair(group, base, index, &mut out[before..], after_base - before);
                begin_group(group, &mut out[before..], None);
                PlaceKind::Index {
                    base: Box::new(base),
                    index: Box::new(index),
                }
            }
            PlaceKind::Swizzle { base, lanes } => PlaceKind::Swizzle {
                base: Box::new(self.stable_place(*base, out)?),
                lanes,
            },
            PlaceKind::Lane { base, index } => {
                let base = self.stable_place(*base, out)?;
                let index = self.value(*index, out)?;
                let index = self.temporary(index, out);
                PlaceKind::Lane {
                    base: Box::new(base),
                    index: Box::new(index),
                }
            }
        };
        Ok(Place { kind, ..place })
    }

    fn memory_order(
        &mut self,
        order: MemoryOrder,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<MemoryOrder, ResolveError> {
        Ok(match order {
            MemoryOrder::Dynamic(value) => MemoryOrder::Dynamic(Box::new(self.value(*value, out)?)),
            fixed => fixed,
        })
    }

    fn sync_scope(
        &mut self,
        scope: SyncScope,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<SyncScope, ResolveError> {
        Ok(match scope {
            SyncScope::Dynamic(value) => SyncScope::Dynamic(Box::new(self.value(*value, out)?)),
            fixed => fixed,
        })
    }

    fn order(
        &mut self,
        ordering: Atomicity,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Atomicity, ResolveError> {
        Ok(Atomicity {
            order: self.memory_order(ordering.order, out)?,
            scope: self.sync_scope(ordering.scope, out)?,
        })
    }

    fn ordering(
        &mut self,
        ordering: Option<Atomicity>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Option<Atomicity>, ResolveError> {
        ordering
            .map(|ordering| self.order(ordering, out))
            .transpose()
    }

    fn branch(
        &mut self,
        source: &Value,
        condition: Value,
        left: Value,
        right: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let result = if source.ty == Type::Void {
            None
        } else {
            Some(self.declare(source, None, out))
        };
        let taken = null_comparison_outcome(&condition);
        let mut branches = Vec::new();
        for (index, value) in [left, right].into_iter().enumerate() {
            if taken.is_some_and(|taken| taken != (index == 0)) {
                continue;
            }
            let mut body = Vec::new();
            if let Some(place) = &result {
                let value = self.value(value, &mut body)?;
                body.push(value.node.derive(()).with_value(Statement::Write {
                    place: self.fresh_place(place),
                    value,
                    ordering: None,
                    unsequenced: false,
                }));
            } else if !repeatable(&value) {
                self.discard(value, None, &mut body)?;
            }
            branches.push(body);
        }
        if taken.is_some() {
            out.extend(branches.pop().unwrap_or_default());
        } else {
            let else_body = branches.pop();
            let then_body = branches.pop().unwrap_or_default();
            out.push(source.node.derive(Statement::If {
                init: Vec::new(),
                condition,
                then_body,
                else_body,
                folded: None,
            }));
        }
        Ok(Value {
            ty: source.ty.clone(),
            node: source.node.clone().with_value(match result {
                Some(place) => ValueKind::Read {
                    place,
                    ordering: None,
                },
                None => ValueKind::Void,
            }),
        })
    }

    pub(super) fn value(
        &mut self,
        value: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let root = value.node.id;
        let expansions = self.macro_roots.get(&root).cloned();
        let before = out.len();
        let start = self.progress(out);
        let is_call =
            matches!(value.node.value, ValueKind::Call { .. }) || is_builtin_call(&value.node);
        let mut hoisted = super::deep(|| self.hoist_value(value, out))?;
        if is_call {
            self.complete_before_result(start, Some(&mut hoisted), out);
        }
        if let Some(expansions) = expansions
            && (out.len() > before || !self.macro_roots.contains_key(&hoisted.node.id))
        {
            self.split_expansions.extend(expansions);
            self.hoisted_runs.insert(
                root,
                HoistedRun {
                    statements: out[before..].iter().map(|statement| statement.id).collect(),
                    value: hoisted.node.id,
                },
            );
        }
        Ok(hoisted)
    }

    fn hoist_value(
        &mut self,
        value: Value,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let source = value.node.erased();
        let ty = value.ty.clone();
        let template = Value {
            ty: ty.clone(),
            node: source.derive(ValueKind::Void),
        };
        self.inherit_c_type(source.id, template.node.id);
        let kind = match value.node.value {
            ValueKind::Store {
                place,
                value,
                ordering,
            } => return self.store(source, place, *value, ordering, true, out),
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: Some(ordering),
            } => {
                let effects = self.place_effects(&place) || self.effects(&computation);
                let mut assignment = self.open_assignment(&source, effects, out);
                let mut place = self.place(place, out)?;
                let after_place = out.len();
                let old = source.derive(ValueKind::OldValue);
                self.inherit_c_type(source.id, old.id);
                self.old.push(Value {
                    ty: place.ty.clone(),
                    node: old,
                });
                let computation = self.value(*computation, out);
                self.old.pop();
                let mut computation = computation?;
                self.close_operands(&mut assignment, out);
                assignment.mark_operands(&mut place, &mut computation, after_place, out);
                let ordering = self.order(ordering, out)?;
                let update = Value {
                    ty,
                    node: source.with_value(ValueKind::Update {
                        place,
                        computation: Box::new(computation),
                        postfix,
                        ordering: Some(ordering),
                    }),
                };
                let updated = self.temporary(update, out);
                assignment.mark_store(out);
                return Ok(updated);
            }
            ValueKind::CompareExchange {
                place,
                expected,
                desired,
                success,
                failure,
                sync_scope,
                weak,
                form,
            } => {
                let place = self.place(place, out)?;
                let expected = self.value(*expected, out)?;
                let desired = self.value(*desired, out)?;
                let success = self.memory_order(success, out)?;
                let failure = self.memory_order(failure, out)?;
                let sync_scope = self.sync_scope(sync_scope, out)?;
                let weak = match weak {
                    Weakness::Dynamic(value) => {
                        Weakness::Dynamic(Box::new(self.value(*value, out)?))
                    }
                    fixed => fixed,
                };
                let exchange = Value {
                    ty,
                    node: source.with_value(ValueKind::CompareExchange {
                        place,
                        expected: Box::new(expected),
                        desired: Box::new(desired),
                        success,
                        failure,
                        sync_scope,
                        weak,
                        form,
                    }),
                };
                return Ok(self.temporary(exchange, out));
            }
            ValueKind::Fence { ordering, scope } => {
                let ordering = self.order(ordering, out)?;
                out.push(
                    source
                        .clone()
                        .with_value(Statement::Fence { ordering, scope }),
                );
                return Ok(Value {
                    ty,
                    node: source.derive(ValueKind::Void),
                });
            }
            ValueKind::Assert {
                condition,
                message,
                debug_only,
            } => {
                self.assert(&source, condition, message, debug_only, out)?;
                return Ok(Value {
                    ty,
                    node: source.derive(ValueKind::Void),
                });
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: None,
            } => {
                let conflict = super::sequencing::assignment(&place, &computation);
                let effects = self.place_effects(&place) || self.effects(&computation);
                let mut assignment = self.open_assignment(&source, effects, out);
                let mut place = self.stable_place(place, out)?;
                let old = source.derive(ValueKind::Read {
                    place: self.fresh_place(&place),
                    ordering: None,
                });
                self.inherit_c_type(source.id, old.id);
                let old = Value {
                    ty: place.ty.clone(),
                    node: old,
                };
                let (old, result) = self.grouped(conflict, |this| {
                    let old = this.temporary(old, out);
                    let after_place = out.len();
                    this.old.push(old.clone());
                    let result = this.value(*computation, out);
                    this.old.pop();
                    let mut result = result?;
                    this.close_operands(&mut assignment, out);
                    assignment.mark_operands(&mut place, &mut result, after_place, out);
                    Ok::<_, ResolveError>((old, this.temporary(result, out)))
                })?;
                let assigned = assigned_value(&place, self.fresh_value(&result));
                out.push(source.with_value(Statement::Write {
                    place,
                    value: result,
                    ordering: None,
                    unsequenced: conflict || self.unsequenced,
                }));
                assignment.mark_store(out);
                return Ok(if postfix { old } else { assigned });
            }
            ValueKind::StatementExpression(evaluation) => {
                let start = self.progress(out);
                let mut body = self.statements(evaluation.statements)?;
                hoist_escaping_extents(&ty, &mut body, out);
                let result = (ty != Type::Void).then(|| self.declare(&template, None, out));
                match &result {
                    Some(place) => {
                        let value = self.value(evaluation.value, &mut body)?;
                        body.push(value.node.derive(()).with_value(Statement::Write {
                            place: self.fresh_place(place),
                            value,
                            ordering: None,
                            unsequenced: false,
                        }));
                    }
                    None if matches!(evaluation.value.node.value, ValueKind::Void) => {}
                    None => self.discard(evaluation.value, None, &mut body)?,
                }
                out.push(source.derive(Statement::Block(body)));
                self.complete_before_result(start, None, out);
                return Ok(Value {
                    ty,
                    node: source.with_value(match result {
                        Some(place) => ValueKind::Read {
                            place,
                            ordering: None,
                        },
                        None => ValueKind::Void,
                    }),
                });
            }
            ValueKind::OldValue => {
                let old = self
                    .old
                    .last()
                    .ok_or(ResolveError::Internal("old value outside update"))?
                    .clone();
                return Ok(self.fresh_value(&old));
            }
            ValueKind::Sequence { left, right } => {
                let start = self.progress(out);
                self.discard(*left, None, out)?;
                self.complete_before_result(start, None, out);
                return self.value(*right, out);
            }
            ValueKind::Capture { id, extent, value }
                if matches!(value.node.value, ValueKind::Update { .. }) =>
            {
                let update = self.capture_operand(&source, id, *extent, *value, out)?;
                return self.value(update, out);
            }
            ValueKind::Capture { id, extent, value } => {
                let extent = self.value(*extent, out)?;
                out.push(source.derive(Statement::Temporary {
                    id,
                    ty: extent.ty.clone(),
                    initializer: Some(extent),
                    unsequenced: false,
                }));
                return self.value(*value, out);
            }
            ValueKind::Logical { op, left, right } => {
                let start = self.progress(out);
                let mut left = self.value(*left, out)?;
                self.complete_before_result(start, Some(&mut left), out);
                if self.effects(&right) {
                    let constant = Value {
                        ty: Type::Bool,
                        node: source.derive(ValueKind::Constant(Number::Bool(matches!(
                            op,
                            LogicalOp::Or
                        )))),
                    };
                    return match op {
                        LogicalOp::And => self.branch(&template, left, *right, constant, out),
                        LogicalOp::Or => self.branch(&template, left, constant, *right, out),
                    };
                }
                ValueKind::Logical {
                    op,
                    left: Box::new(left),
                    right: Box::new(self.value(*right, out)?),
                }
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let start = self.progress(out);
                let mut condition = self.value(*condition, out)?;
                self.complete_before_result(start, Some(&mut condition), out);
                if self.effects(&then_value) || self.effects(&else_value) {
                    return self.branch(&template, condition, *then_value, *else_value, out);
                }
                ValueKind::Conditional {
                    condition: Box::new(condition),
                    then_value: Box::new(self.value(*then_value, out)?),
                    else_value: Box::new(self.value(*else_value, out)?),
                }
            }
            ValueKind::Call {
                callee,
                signature,
                abi,
                arguments,
            } => {
                let mut group: Vec<&Value> = Vec::new();
                if let Callee::Indirect(value) = &callee {
                    group.push(value);
                }
                group.extend(arguments.iter());
                let conflict = super::sequencing::unsequenced(&group);
                drop(group);
                let reversed = self.evaluation_order.arguments_reversed()
                    && !matches!(&callee, Callee::Direct(id) if self.source_ordered_builtins.contains(id));
                let (callee, lowered) = self.grouped(conflict, |this| {
                    let mut operands = Vec::with_capacity(arguments.len() + 1);
                    let indirect = match callee {
                        Callee::Direct(id) => Err(id),
                        Callee::Indirect(value) => {
                            operands.push(*value);
                            Ok(())
                        }
                    };
                    let first = operands.len();
                    operands.extend(arguments);
                    let mut order: Vec<_> = (0..operands.len()).collect();
                    if reversed {
                        order[first..].reverse();
                    }
                    let group = this.operand_group(operands.iter());
                    let before = out.len();
                    let mut lowered = this.evaluated_in(operands, &order, group, out)?;
                    begin_group(group, &mut out[before..], lowered.first_mut());
                    let callee = match indirect {
                        Err(id) => Callee::Direct(id),
                        Ok(()) => Callee::Indirect(Box::new(lowered.remove(0))),
                    };
                    Ok::<_, ResolveError>((callee, lowered))
                })?;
                ValueKind::Call {
                    callee,
                    signature,
                    abi,
                    arguments: lowered,
                }
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => {
                let conflict = super::sequencing::unsequenced(&[&left, &right]);
                let (left, right) = self.grouped(conflict, |this| {
                    this.operator_pair(Operator::Arith(op), *left, *right, out)
                })?;
                ValueKind::Arith {
                    op,
                    left: Box::new(left),
                    right: Box::new(right),
                    semantics,
                }
            }
            ValueKind::Overflow {
                op,
                left,
                right,
                result,
            } => ValueKind::Overflow {
                op,
                left: Box::new(self.value(*left, out)?),
                right: Box::new(self.value(*right, out)?),
                result: match result {
                    OverflowResult::Store(place) => {
                        self.residual_writes += 1;
                        OverflowResult::Store(self.place(place, out)?)
                    }
                    OverflowResult::Discard(ty) => OverflowResult::Discard(ty),
                },
            },
            ValueKind::Compare {
                op,
                left,
                right,
                exceptions,
                reason,
            } => {
                let conflict = super::sequencing::unsequenced(&[&left, &right]);
                let (left, right) = self.grouped(conflict, |this| {
                    this.operator_pair(Operator::Compare, *left, *right, out)
                })?;
                ValueKind::Compare {
                    op,
                    left: Box::new(left),
                    right: Box::new(right),
                    exceptions,
                    reason,
                }
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => {
                let (pointer, amount) = self.sequenced_pair(*pointer, *amount, out)?;
                ValueKind::PointerOffset {
                    pointer: Box::new(pointer),
                    amount: Box::new(amount),
                    subtract,
                    element,
                    overflow,
                }
            }
            ValueKind::PointerDifference {
                left,
                right,
                element,
            } => {
                let (left, right) = self.sequenced_pair(*left, *right, out)?;
                ValueKind::PointerDifference {
                    left: Box::new(left),
                    right: Box::new(right),
                    element,
                }
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => ValueKind::Unary {
                op,
                operand: Box::new(self.value(*operand, out)?),
                semantics,
            },
            ValueKind::FloatClass { test, operand } => ValueKind::FloatClass {
                test,
                operand: Box::new(self.value(*operand, out)?),
            },
            ValueKind::Lane { vector, index } => ValueKind::Lane {
                vector: Box::new(self.value(*vector, out)?),
                index: Box::new(self.value(*index, out)?),
            },
            ValueKind::Shuffle { left, right, mask } => ValueKind::Shuffle {
                left: Box::new(self.value(*left, out)?),
                right: match right {
                    Some(right) => Some(Box::new(self.value(*right, out)?)),
                    None => None,
                },
                mask: match mask {
                    ShuffleMask::Dynamic(mask) => {
                        ShuffleMask::Dynamic(Box::new(self.value(*mask, out)?))
                    }
                    lanes => lanes,
                },
            },
            ValueKind::Intrinsic { name, arguments } => {
                let group = self.operand_group(arguments.iter());
                let before = out.len();
                let mut arguments = self.sequenced(arguments, group, out)?;
                begin_group(group, &mut out[before..], arguments.first_mut());
                ValueKind::Intrinsic { name, arguments }
            }
            ValueKind::Convert {
                kind,
                operand,
                reason,
                semantics,
            } => ValueKind::Convert {
                kind,
                operand: Box::new(self.value(*operand, out)?),
                reason,
                semantics,
            },
            ValueKind::Copy { operand, reason } => ValueKind::Copy {
                operand: Box::new(self.value(*operand, out)?),
                reason,
            },
            ValueKind::Aggregate { members, zero_fill } => {
                let (targets, values): (Vec<_>, Vec<_>) = members
                    .into_iter()
                    .map(|member| (member.target, member.value))
                    .unzip();
                let members = targets
                    .into_iter()
                    .zip(self.sequenced(values, None, out)?)
                    .map(|(target, value)| AggregateMember { target, value })
                    .collect();
                ValueKind::Aggregate { members, zero_fill }
            }
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.inlined.contains_key(&id) => {
                let inlined = self
                    .inlined
                    .remove(&id)
                    .ok_or(ResolveError::Internal("inlined capture read twice"))?;
                return self.value(inlined, out);
            }
            ValueKind::Read { place, ordering } => ValueKind::Read {
                place: self.place(place, out)?,
                ordering: self.ordering(ordering, out)?,
            },
            ValueKind::AddressOf(place) => ValueKind::AddressOf(self.place(place, out)?),
            ValueKind::VaArg {
                list,
                convention,
                passing,
            } => ValueKind::VaArg {
                list: self.place(list, out)?,
                convention,
                passing,
            },
            ValueKind::VaStart { list, convention } => ValueKind::VaStart {
                list: self.place(list, out)?,
                convention,
            },
            ValueKind::VaEnd { list, convention } => ValueKind::VaEnd {
                list: self.place(list, out)?,
                convention,
            },
            ValueKind::VaCopy {
                destination,
                source,
                convention,
            } => ValueKind::VaCopy {
                destination: self.place(destination, out)?,
                source: self.place(source, out)?,
                convention,
            },
            ValueKind::ArrayDecay { place, length } => ValueKind::ArrayDecay {
                place: self.place(place, out)?,
                length,
            },
            ValueKind::FunctionDecay { place } => ValueKind::FunctionDecay {
                place: self.place(place, out)?,
            },
            ValueKind::Block(mut block) => {
                if let Some(body) = block.function.body.take() {
                    block.function.body = Some(self.statements(body)?);
                }
                ValueKind::Block(block)
            }
            leaf @ (ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::Seh(_)
            | ValueKind::Void
            | ValueKind::CodeUnits(_)) => leaf,
        };
        Ok(Value {
            ty,
            node: source.with_value(kind),
        })
    }

    pub(super) fn assert(
        &mut self,
        source: &Span<()>,
        condition: Option<Box<Value>>,
        message: Option<String>,
        debug_only: bool,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let mut hoisted = Vec::new();
        let outer = std::mem::replace(&mut self.calls_without_effects, debug_only);
        let condition = condition
            .map(|condition| self.value(*condition, &mut hoisted))
            .transpose();
        self.calls_without_effects = outer;
        let condition = condition?;
        if debug_only && !hoisted.is_empty() {
            return Ok(());
        }
        out.append(&mut hoisted);
        out.push(source.clone().with_value(Statement::Assert {
            condition,
            message,
            debug_only,
        }));
        Ok(())
    }

    fn store(
        &mut self,
        source: Span<()>,
        place: Place,
        value: Value,
        ordering: Option<Atomicity>,
        keep_result: bool,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<Value, ResolveError> {
        let conflict = super::sequencing::assignment(&place, &value);
        let effects = self.place_effects(&place) || self.effects(&value);
        let mut assignment = self.open_assignment(&source, effects, out);
        let (value, place, ordering) = self.grouped(conflict, |this| {
            let (value, place) = this.assignment_operands(value, place, &mut assignment, out)?;
            Ok::<_, ResolveError>((value, place, this.ordering(ordering, out)?))
        })?;
        let value = if keep_result && !is_constant(&value) {
            self.temporary(value, out)
        } else {
            value
        };
        let result = if keep_result {
            let copy = self.fresh_value(&value);
            assigned_value(&place, copy)
        } else {
            Value {
                ty: Type::Void,
                node: source.derive(ValueKind::Void),
            }
        };
        out.push(source.with_value(Statement::Write {
            place,
            value,
            ordering,
            unsequenced: conflict || self.unsequenced,
        }));
        assignment.mark_store(out);
        Ok(result)
    }

    fn assignment_operands(
        &mut self,
        value: Value,
        place: Place,
        assignment: &mut Assignment,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(Value, Place), ResolveError> {
        let address = self.footprints().of_address(&place);
        if self.evaluation_order.assigned_after_place(&value)
            && address.conflicts(&self.footprints().of_value(&value))
        {
            let value = self.settled_operands(value, &address, out)?;
            let before_place = out.len();
            let mut place = self.stable_place(place, out)?;
            let after_place = out.len();
            let mut value = self.value(value, out)?;
            self.close_operands(assignment, out);
            if let Some(group) = assignment.group {
                let (operands, value_statements) = out.split_at_mut(after_place);
                let (settled, place_statements) = operands.split_at_mut(before_place);
                mark_statements(group, 1, &mut settled[assignment.start.statements..]);
                mark_place_operand(group, 0, &mut place, place_statements);
                mark_operand(group, 1, &mut value, value_statements);
            }
            return Ok((value, place));
        }
        let mut value = self.value(value, out)?;
        let after_value = out.len();
        let mut hoisted = Vec::new();
        let mut place = self.place(place, &mut hoisted)?;
        let spilled = self
            .footprints()
            .of_statements(&hoisted)
            .conflicts(&self.footprints().of_value(&value));
        out.append(&mut hoisted);
        self.close_operands(assignment, out);
        if let Some(group) = assignment.group {
            let (value_statements, place_statements) = out.split_at_mut(after_value);
            let value_statements = &mut value_statements[assignment.start.statements..];
            mark_operand(group, 1, &mut value, value_statements);
            mark_place_operand(group, 0, &mut place, place_statements);
        }
        if spilled {
            let mut place_statements = out.split_off(after_value);
            value = self.temporary(value, out);
            out.append(&mut place_statements);
        }
        Ok((value, place))
    }

    fn place_effects(&self, place: &Place) -> bool {
        match &place.kind {
            PlaceKind::Binding(_) => false,
            PlaceKind::Deref(value) => self.effects(value),
            PlaceKind::CompoundLiteral { initializer, .. } => self.effects(initializer),
            PlaceKind::Temporary { initializer, .. } => self.effects(initializer),
            PlaceKind::ComplexPart { base, .. } => self.place_effects(base),
            PlaceKind::Field { base, .. } => self.place_effects(base),
            PlaceKind::Index { base, index } => self.effects(base) || self.effects(index),
            PlaceKind::Lane { base, index } => self.place_effects(base) || self.effects(index),
            PlaceKind::Swizzle { base, .. } => self.place_effects(base),
        }
    }

    fn atomicity_effects(&self, ordering: &Atomicity) -> bool {
        matches!(&ordering.order, MemoryOrder::Dynamic(value) if self.effects(value))
            || matches!(&ordering.scope, SyncScope::Dynamic(value) if self.effects(value))
    }

    fn effects(&self, value: &Value) -> bool {
        match &value.node.value {
            ValueKind::Call {
                callee: Callee::Direct(id),
                arguments,
                ..
            } if self.calls_without_effects || self.effect_free.contains(id) => {
                arguments.iter().any(|argument| self.effects(argument))
            }
            ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Overflow { .. }
            | ValueKind::Fence { .. }
            | ValueKind::Assert { .. }
            | ValueKind::Call { .. }
            | ValueKind::VaArg { .. }
            | ValueKind::StatementExpression(_)
            | ValueKind::Capture { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. }
            | ValueKind::Sequence { .. } => true,
            ValueKind::Arith { left, right, .. }
            | ValueKind::Compare { left, right, .. }
            | ValueKind::Logical { left, right, .. }
            | ValueKind::PointerDifference { left, right, .. } => {
                self.effects(left) || self.effects(right)
            }
            ValueKind::PointerOffset {
                pointer, amount, ..
            } => self.effects(pointer) || self.effects(amount),
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => self.effects(condition) || self.effects(then_value) || self.effects(else_value),
            ValueKind::Aggregate { members, .. } => {
                members.iter().any(|member| self.effects(&member.value))
            }
            ValueKind::Lane { vector, index } => self.effects(vector) || self.effects(index),
            ValueKind::Shuffle { left, right, mask } => {
                self.effects(left)
                    || right.as_deref().is_some_and(|right| self.effects(right))
                    || match mask {
                        ShuffleMask::Lanes(_) => false,
                        ShuffleMask::Dynamic(mask) => self.effects(mask),
                    }
            }
            ValueKind::Intrinsic { arguments, .. } => {
                arguments.iter().any(|argument| self.effects(argument))
            }
            ValueKind::Copy { operand, .. }
            | ValueKind::Unary { operand, .. }
            | ValueKind::FloatClass { operand, .. }
            | ValueKind::Convert { operand, .. } => self.effects(operand),
            ValueKind::Read {
                place,
                ordering: Some(ordering),
            } => self.place_effects(place) || self.atomicity_effects(ordering),
            ValueKind::Read { place, .. }
            | ValueKind::AddressOf(place)
            | ValueKind::ArrayDecay { place, .. }
            | ValueKind::FunctionDecay { place } => self.place_effects(place),
            ValueKind::OldValue
            | ValueKind::Block(_)
            | ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::Seh(_)
            | ValueKind::Void
            | ValueKind::CodeUnits(_) => false,
        }
    }
}

struct Rekey<'a> {
    c_nodes: &'a mut HashMap<crate::ast::NodeId, super::ctype::QualType>,
}

impl Rekey<'_> {
    fn id(&mut self, id: &mut crate::ast::NodeId) {
        let old = *id;
        let fresh = crate::ast::NodeId::next();
        if let Some(c) = self.c_nodes.get(&old).copied() {
            self.c_nodes.insert(fresh, c);
        }
        *id = fresh;
    }
}

impl Visitor for Rekey<'_> {
    fn rewrite_place(&mut self, place: &mut Place) {
        self.id(&mut place.id);
    }

    fn rewrite_value(&mut self, value: &mut Value) {
        self.id(&mut value.node.id);
    }

    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        for statement in body {
            self.id(&mut statement.id);
        }
    }
}

fn hoist_escaping_extents(ty: &Type, body: &mut [Span<Statement>], out: &mut Vec<Span<Statement>>) {
    let mut escaping = Vec::new();
    ty.captured_extents(&mut escaping);
    for statement in body {
        let Statement::Temporary {
            id,
            ty,
            initializer: initializer @ Some(_),
            unsequenced,
        } = &mut statement.value
        else {
            continue;
        };
        if !escaping.contains(id) {
            continue;
        }
        let (id, ty, unsequenced, value) = (*id, ty.clone(), *unsequenced, initializer.take());
        let Some(value) = value else {
            continue;
        };
        let mut declaration = statement.derive(Statement::Temporary {
            id,
            ty: ty.clone(),
            initializer: None,
            unsequenced,
        });
        std::mem::swap(&mut declaration.id, &mut statement.id);
        statement.value = Statement::Write {
            place: Place::new(ty, PlaceKind::Binding(id), Access::default()),
            value,
            ordering: None,
            unsequenced,
        };
        out.push(declaration);
    }
}

fn mark_sequencing<T>(span: &mut Span<T>, marker: Sequencing) {
    Arc::make_mut(span.sequencing.get_or_insert_with(Arc::default)).push(marker);
}

fn begin_group(group: Option<u32>, statements: &mut [Span<Statement>], first: Option<&mut Value>) {
    if let Some(group) = group {
        if let Some(statement) = statements.first_mut() {
            mark_sequencing(statement, Sequencing::Begin(group));
        } else if let Some(value) = first {
            mark_sequencing(&mut value.node, Sequencing::Begin(group));
        }
    }
}

fn mark_operand(group: u32, index: usize, value: &mut Value, statements: &mut [Span<Statement>]) {
    mark_statements(group, index, statements);
    mark_sequencing(&mut value.node, Sequencing::Operand { group, index });
}

fn mark_statements(group: u32, index: usize, statements: &mut [Span<Statement>]) {
    for statement in statements {
        mark_sequencing(statement, Sequencing::Operand { group, index });
    }
}

fn mark_place_operand(
    group: u32,
    index: usize,
    place: &mut Place,
    statements: &mut [Span<Statement>],
) {
    mark_statements(group, index, statements);
    match &mut place.kind {
        PlaceKind::Binding(_) => {}
        PlaceKind::Deref(value)
        | PlaceKind::CompoundLiteral {
            initializer: value, ..
        }
        | PlaceKind::Temporary {
            initializer: value, ..
        } => mark_operand(group, index, value, &mut []),
        PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Field { base, .. }
        | PlaceKind::Swizzle { base, .. } => mark_place_operand(group, index, base, &mut []),
        PlaceKind::Index { base, index: at } => {
            mark_operand(group, index, base, &mut []);
            mark_operand(group, index, at, &mut []);
        }
        PlaceKind::Lane { base, index: at } => {
            mark_place_operand(group, index, base, &mut []);
            mark_operand(group, index, at, &mut []);
        }
    }
}

fn mark_once<T>(span: &mut Span<T>, marker: Sequencing) {
    let marked = span
        .sequencing
        .as_ref()
        .is_some_and(|markers| markers.contains(&marker));
    if !marked {
        mark_sequencing(span, marker);
    }
}

pub(super) fn mark_builtin_call(value: &mut Value) {
    mark_once(&mut value.node, Sequencing::BuiltinCall);
}

fn is_builtin_call<T>(span: &Span<T>) -> bool {
    span.sequencing
        .as_ref()
        .is_some_and(|markers| markers.contains(&Sequencing::BuiltinCall))
}

#[derive(Clone, Copy, PartialEq)]
struct Progress {
    statements: usize,
    residual_writes: usize,
}

struct Assignment {
    group: Option<u32>,
    captured: bool,
    start: Progress,
}

impl Assignment {
    fn mark_operands(
        &self,
        place: &mut Place,
        value: &mut Value,
        after_place: usize,
        out: &mut [Span<Statement>],
    ) {
        if let Some(group) = self.group {
            let (place_statements, value_statements) = out.split_at_mut(after_place);
            let place_statements = &mut place_statements[self.start.statements..];
            mark_place_operand(group, 0, place, place_statements);
            mark_operand(group, 1, value, value_statements);
        }
    }

    fn mark_store(&self, out: &mut [Span<Statement>]) {
        let Some(group) = self.group else {
            return;
        };
        if let Some(store) = out.last_mut() {
            mark_sequencing(store, Sequencing::AssignmentStore(group));
        }
        if !self.captured {
            begin_group(Some(group), &mut out[self.start.statements..], None);
        }
    }
}

fn mark_pair(
    group: Option<u32>,
    mut left: Value,
    mut right: Value,
    statements: &mut [Span<Statement>],
    split: usize,
) -> (Value, Value) {
    if let Some(group) = group {
        let (left_statements, right_statements) = statements.split_at_mut(split);
        mark_operand(group, 0, &mut left, left_statements);
        mark_operand(group, 1, &mut right, right_statements);
    }
    (left, right)
}

fn residual_operand_reads(
    footprints: Footprints<'_>,
    value: &Value,
    hoisted: &[Span<Statement>],
) -> bool {
    struct Residual<'a> {
        footprints: Footprints<'a>,
        hoisted: &'a [Span<Statement>],
        needed: bool,
    }

    impl ReadVisitor for Residual<'_> {
        fn value(&mut self, value: &Value) {
            let Some(markers) = &value.node.sequencing else {
                return;
            };
            if self.needed {
                return;
            }
            for marker in markers.iter() {
                let Sequencing::Operand { group, index } = *marker else {
                    continue;
                };
                let reads = self.footprints.of_value(value);
                self.needed = self.hoisted.iter().any(|statement| {
                    statement.sequencing.as_ref().is_some_and(|markers| {
                        markers.iter().any(|marker| {
                            matches!(
                                *marker,
                                Sequencing::Operand { group: other, index: sibling }
                                    if other == group && sibling != index
                            )
                        })
                    }) && self
                        .footprints
                        .of_statements(std::slice::from_ref(statement))
                        .clobbers(&reads)
                });
                if self.needed {
                    return;
                }
            }
        }
    }

    let mut residual = Residual {
        footprints,
        hoisted,
        needed: false,
    };
    walk_value_ref(value, &mut residual);
    residual.needed
}
