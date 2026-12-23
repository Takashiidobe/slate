use crate::edges::edges;
use crate::interp::IntType;
use crate::program::Program;
use num_bigint::BigInt;
use slate_ir::ast::{Loc, NodeId, Span};
use slate_ir::{
    Access, AggregateMember, AggregateTarget, ArithOp, ArithSema, Atomicity, BindingId, Callee,
    CompareOp, ConversionReason, ConversionSema, Evaluation, FenceScope, Fits, Global, Linkage,
    LogicalOp, MemoryOrder, Module, Number, NumericType, Overflow, Place, PlaceKind, PointerSpace,
    ReadVisitor, SehHandler, ShiftFill, Statement, StorageDuration, SymbolAttributes, SyncScope,
    Type, UbPolicy, UnaryArithOp, Value, ValueKind, Variable, walk_module_ref, walk_value_ref,
};
use std::collections::HashSet;
use std::path::Path;

#[derive(Debug, Default, Clone, Copy)]
pub struct MutateStats {
    pub attempts: usize,
    pub applied: usize,
    pub rejected: usize,
}

struct Rng(u64);

impl Rng {
    fn next(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        z ^ (z >> 31)
    }

    fn below(&mut self, bound: usize) -> usize {
        if bound <= 1 {
            0
        } else {
            (self.next() % bound as u64) as usize
        }
    }

    fn bool(&mut self) -> bool {
        (self.next() & 1) == 1
    }

    fn pick<'a, T>(&mut self, slice: &'a [T]) -> &'a T {
        &slice[self.below(slice.len())]
    }
}

fn fresh_span<T>(value: T) -> Span<T> {
    let loc = Loc::new(Default::default(), 0, 0);
    Span::new(value, loc, loc)
}

fn max_binding_in(module: &Module) -> u32 {
    struct MaxBinding(u32);
    impl ReadVisitor for MaxBinding {
        fn binding(&mut self, id: BindingId) {
            self.0 = self.0.max(id.0);
        }
        fn statement(&mut self, stmt: &Statement) {
            match stmt {
                Statement::Let(var) => self.0 = self.0.max(var.id.0),
                Statement::Temporary { id, .. }
                | Statement::LabeledBlock { id, .. }
                | Statement::While { id, .. }
                | Statement::DoWhile { id, .. }
                | Statement::For { id, .. }
                | Statement::Switch { id, .. }
                | Statement::Label { id, .. }
                | Statement::SehTry { id, .. } => self.0 = self.0.max(id.0),
                _ => {}
            }
        }
    }
    let mut visitor = MaxBinding(module.next_binding);
    walk_module_ref(module, &mut visitor);
    for g in &module.globals {
        visitor.0 = visitor.0.max(g.variable.id.0);
    }
    for f in &module.functions {
        visitor.0 = visitor.0.max(f.value.id.0);
    }
    visitor.0
}

fn alloc_binding(next_binding: &mut u32) -> BindingId {
    let id = BindingId(*next_binding);
    *next_binding = next_binding.saturating_add(1);
    id
}

fn int_type_of(ty: &Type) -> Option<IntType> {
    match ty {
        Type::Numeric(NumericType::Integer {
            width,
            signed,
            bit_precise,
        }) => Some(IntType {
            width: *width,
            signed: *signed,
            boolean: false,
            bit_precise: *bit_precise,
        }),
        _ => None,
    }
}

fn bigint_to_number(n: BigInt, signed: bool) -> Number {
    if signed {
        Number::SignedInteger(n)
    } else {
        Number::Integer(n.into_parts().1)
    }
}

fn number_to_bigint(n: &Number) -> Option<BigInt> {
    match n {
        Number::Integer(u) => Some(BigInt::from(u.clone())),
        Number::SignedInteger(i) => Some(i.clone()),
        _ => None,
    }
}

fn edge_constant(rng: &mut Rng, ty: &Type) -> Option<Value> {
    match ty {
        Type::Bool => Some(Value {
            ty: Type::Bool,
            node: fresh_span(ValueKind::Constant(Number::Bool(rng.bool()))),
        }),
        Type::Numeric(NumericType::Integer {
            width,
            signed,
            bit_precise,
        }) => {
            let it = IntType {
                width: *width,
                signed: *signed,
                boolean: false,
                bit_precise: *bit_precise,
            };
            let candidates = edges(it);
            let picked = rng.pick(&candidates).clone();
            Some(Value {
                ty: ty.clone(),
                node: fresh_span(ValueKind::Constant(bigint_to_number(picked, *signed))),
            })
        }
        _ => None,
    }
}

fn mutate_number(rng: &mut Rng, ty: &Type, current: &Number) -> Option<Number> {
    match (ty, current) {
        (Type::Bool, Number::Bool(b)) => Some(Number::Bool(!*b)),
        (
            Type::Numeric(NumericType::Integer {
                width,
                signed,
                bit_precise,
            }),
            n,
        ) => {
            let it = IntType {
                width: *width,
                signed: *signed,
                boolean: false,
                bit_precise: *bit_precise,
            };
            if rng.below(3) == 0
                && let Some(val) = number_to_bigint(n)
            {
                let delta = match rng.below(4) {
                    0 => BigInt::from(1),
                    1 => BigInt::from(-1),
                    2 => BigInt::from(2),
                    _ => -BigInt::from(2),
                };
                let next = it.wrap(&(&val + delta));
                if next != val {
                    return Some(bigint_to_number(next, *signed));
                }
            }
            let candidates = edges(it);
            let picked = rng.pick(&candidates).clone();
            Some(bigint_to_number(picked, *signed))
        }
        _ => None,
    }
}

fn default_arith_sema(rng: &mut Rng, op: ArithOp, signed: bool) -> ArithSema {
    match op {
        ArithOp::Div | ArithOp::Rem => ArithSema::Division {
            by_zero: UbPolicy::Undefined,
            min_by_neg_one: (signed && rng.bool()).then_some(UbPolicy::Undefined),
        },
        ArithOp::Shl => ArithSema::ShiftLeft {
            overflow: *rng.pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap]),
            amount_out_of_range: UbPolicy::Undefined,
            negative_left: (signed && rng.bool()).then_some(UbPolicy::Undefined),
        },
        ArithOp::Shr => ArithSema::ShiftRight {
            fill: if signed {
                if rng.below(4) == 0 {
                    ShiftFill::ZeroExtend
                } else {
                    ShiftFill::SignExtend
                }
            } else {
                ShiftFill::ZeroExtend
            },
            amount_out_of_range: UbPolicy::Undefined,
        },
        _ => ArithSema::Integer {
            overflow: *rng.pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap]),
        },
    }
}

fn default_unary_sema(rng: &mut Rng, op: UnaryArithOp) -> ArithSema {
    match op {
        UnaryArithOp::Neg => ArithSema::Integer {
            overflow: *rng.pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap]),
        },
        UnaryArithOp::Not | UnaryArithOp::ByteSwap => ArithSema::Exact,
    }
}

fn flip_overflow(rng: &mut Rng, current: Overflow) -> Overflow {
    let options: &[Overflow] = match current {
        Overflow::Undefined => &[Overflow::Wrap, Overflow::Trap],
        Overflow::Wrap => &[Overflow::Undefined, Overflow::Trap],
        Overflow::Trap => &[Overflow::Undefined, Overflow::Wrap],
    };
    *rng.pick(options)
}

fn make_read(id: BindingId, ty: Type) -> Value {
    Value {
        ty: ty.clone(),
        node: fresh_span(ValueKind::Read {
            place: Place::new(ty, PlaceKind::Binding(id), Access::default()),
            ordering: None,
        }),
    }
}

fn make_atomicity(order: MemoryOrder) -> Atomicity {
    Atomicity {
        order,
        scope: SyncScope::System,
    }
}

fn pick_load_ordering(rng: &mut Rng) -> Option<Atomicity> {
    match rng.below(4) {
        0 => None,
        1 => Some(make_atomicity(MemoryOrder::Relaxed)),
        2 => Some(make_atomicity(MemoryOrder::Acquire)),
        _ => Some(make_atomicity(MemoryOrder::SeqCst)),
    }
}

fn pick_store_ordering(rng: &mut Rng) -> Option<Atomicity> {
    match rng.below(4) {
        0 => None,
        1 => Some(make_atomicity(MemoryOrder::Relaxed)),
        2 => Some(make_atomicity(MemoryOrder::Release)),
        _ => Some(make_atomicity(MemoryOrder::SeqCst)),
    }
}

fn pick_fence_ordering(rng: &mut Rng) -> (Atomicity, FenceScope) {
    let order = match rng.below(4) {
        0 => MemoryOrder::Acquire,
        1 => MemoryOrder::Release,
        2 => MemoryOrder::AcqRel,
        _ => MemoryOrder::SeqCst,
    };
    let scope = if rng.bool() {
        FenceScope::Thread
    } else {
        FenceScope::Signal
    };
    (make_atomicity(order), scope)
}

fn pick_int_type_from_scope(rng: &mut Rng, scope: &[(BindingId, Type)]) -> Type {
    let ints: Vec<_> = scope
        .iter()
        .filter(|(_, ty)| int_type_of(ty).is_some())
        .collect();
    if !ints.is_empty() {
        return rng.pick(&ints).1.clone();
    }
    match rng.below(4) {
        0 => Type::integer(8, rng.bool()),
        1 => Type::integer(16, rng.bool()),
        2 => Type::integer(32, rng.bool()),
        _ => Type::integer(64, rng.bool()),
    }
}

fn ptr_type(pointee: Type) -> Type {
    Type::Pointer {
        pointee: Box::new(pointee),
        space: PointerSpace::Default,
        is_const: false,
        access: Access::default(),
    }
}

fn make_scalar_global(
    module: &mut Module,
    rng: &mut Rng,
    next_binding: &mut u32,
    scope: &[(BindingId, Type)],
) -> Option<(BindingId, Type)> {
    let ty = pick_int_type_from_scope(rng, scope);
    let init = edge_constant(rng, &ty)?;
    let id = alloc_binding(next_binding);
    let global = Global {
        variable: Variable {
            id,
            name: format!("mut_g_{}", id.0),
            ty: ty.clone(),
            storage: StorageDuration::Static,
            restrict: false,
            is_const: false,
            access: Access::default(),
            constexpr: false,
            alignment: None,
            cleanup: None,
            register: None,
            initializer: Some(init),
            auto_init: None,
            byref: false,
        },
        linkage: Linkage::External,
        symbol: SymbolAttributes::default(),
        definition: true,
        common: false,
    };
    module.globals.push(fresh_span(global));
    Some((id, ty))
}

fn build_memory_or_atomic_stmts(
    rng: &mut Rng,
    scope: &[(BindingId, Type)],
    globals: &[(BindingId, Type)],
    next_binding: &mut u32,
) -> Option<Vec<Span<Statement>>> {
    let choice = if globals.is_empty() {
        3 + rng.below(3)
    } else {
        rng.below(6)
    };
    match choice {
        // Global write (plain / volatile / atomic).
        0 => {
            let (gid, gty) = rng.pick(globals).clone();
            let mut val = edge_constant(rng, &gty)?;
            if rng.bool() {
                let _ = wrap_value(rng, &mut val, scope);
            }
            let ordering = pick_store_ordering(rng);
            let mut access = Access::default();
            if rng.bool() {
                access.volatile = true;
            }
            if ordering.is_some() {
                access.atomic = true;
            }
            Some(vec![fresh_span(Statement::Write {
                place: Place::new(gty, PlaceKind::Binding(gid), access),
                value: val,
                ordering,
                unsequenced: false,
            })])
        }
        // Global read (plain / volatile / atomic).
        1 => {
            let (gid, gty) = rng.pick(globals).clone();
            let ordering = pick_load_ordering(rng);
            let mut access = Access::default();
            if rng.bool() {
                access.volatile = true;
            }
            if ordering.is_some() {
                access.atomic = true;
            }
            Some(vec![fresh_span(Statement::Expression(Value {
                ty: gty.clone(),
                node: fresh_span(ValueKind::Read {
                    place: Place::new(gty, PlaceKind::Binding(gid), access),
                    ordering,
                }),
            }))])
        }
        // Global update (plain / atomic RMW).
        2 => {
            let (gid, gty) = rng.pick(globals).clone();
            let it = int_type_of(&gty)?;
            let rhs = edge_constant(rng, &gty)?;
            let op = if rng.bool() {
                ArithOp::Xor
            } else {
                ArithOp::Add
            };
            let sema = ArithSema::Integer {
                overflow: Overflow::Wrap,
            };
            let _ = it;
            let ordering = pick_store_ordering(rng);
            let mut access = Access::default();
            if ordering.is_some() {
                access.atomic = true;
            }
            let computation = Value {
                ty: gty.clone(),
                node: fresh_span(ValueKind::Arith {
                    op,
                    left: Box::new(Value {
                        ty: gty.clone(),
                        node: fresh_span(ValueKind::OldValue),
                    }),
                    right: Box::new(rhs),
                    semantics: sema,
                }),
            };
            Some(vec![fresh_span(Statement::Expression(Value {
                ty: gty.clone(),
                node: fresh_span(ValueKind::Update {
                    place: Place::new(gty, PlaceKind::Binding(gid), access),
                    computation: Box::new(computation),
                    postfix: rng.bool(),
                    ordering,
                }),
            }))])
        }
        // Fence.
        3 => {
            let (ordering, scope) = pick_fence_ordering(rng);
            Some(vec![fresh_span(Statement::Fence { ordering, scope })])
        }
        // Local [T; 4] array with ArrayDecay + PointerOffset + Deref/Index round-trip.
        4 => {
            let elem_ty = pick_int_type_from_scope(rng, scope);
            let arr_ty = Type::Array {
                element: Box::new(elem_ty.clone()),
                length: Some(4),
            };
            let arr_id = alloc_binding(next_binding);
            let idx_val = Value {
                ty: Type::integer(32, true),
                node: fresh_span(ValueKind::Constant(Number::SignedInteger(BigInt::from(
                    rng.below(4) as i64,
                )))),
            };
            let elem_val = edge_constant(rng, &elem_ty)?;
            let ptr_ty = ptr_type(elem_ty.clone());
            let arr_decay = Value {
                ty: ptr_ty.clone(),
                node: fresh_span(ValueKind::ArrayDecay {
                    place: Place::new(
                        arr_ty.clone(),
                        PlaceKind::Binding(arr_id),
                        Access::default(),
                    ),
                    length: Some(4),
                }),
            };
            let offset_ptr = Value {
                ty: ptr_ty.clone(),
                node: fresh_span(ValueKind::PointerOffset {
                    pointer: Box::new(clone_value_fresh(&arr_decay)),
                    amount: Box::new(clone_value_fresh(&idx_val)),
                    subtract: false,
                    element: elem_ty.clone(),
                    overflow: Overflow::Undefined,
                }),
            };
            let write_place = Place::new(
                elem_ty.clone(),
                PlaceKind::Index {
                    base: Box::new(arr_decay),
                    index: Box::new(idx_val),
                },
                Access::default(),
            );
            let read_access = if rng.bool() {
                Access {
                    volatile: true,
                    ..Access::default()
                }
            } else {
                Access::default()
            };
            let read_place = Place::new(
                elem_ty.clone(),
                PlaceKind::Deref(Box::new(offset_ptr)),
                read_access,
            );
            let arr_var = Variable {
                id: arr_id,
                name: format!("mut_arr_{}", arr_id.0),
                ty: arr_ty.clone(),
                storage: StorageDuration::Automatic,
                restrict: false,
                is_const: false,
                access: Access::default(),
                constexpr: false,
                alignment: None,
                cleanup: None,
                register: None,
                initializer: Some(Value {
                    ty: arr_ty,
                    node: fresh_span(ValueKind::Aggregate {
                        members: vec![AggregateMember {
                            target: AggregateTarget::Index(0),
                            value: clone_value_fresh(&elem_val),
                        }],
                        zero_fill: true,
                    }),
                }),
                auto_init: None,
                byref: false,
            };
            let out_tmp = alloc_binding(next_binding);
            Some(vec![
                fresh_span(Statement::Let(arr_var)),
                fresh_span(Statement::Write {
                    place: write_place,
                    value: elem_val,
                    ordering: None,
                    unsequenced: false,
                }),
                fresh_span(Statement::Temporary {
                    id: out_tmp,
                    ty: elem_ty.clone(),
                    initializer: Some(Value {
                        ty: elem_ty,
                        node: fresh_span(ValueKind::Read {
                            place: read_place,
                            ordering: None,
                        }),
                    }),
                    unsequenced: false,
                }),
            ])
        }
        // Escaping scalar local via AddressOf + Deref write.
        _ => {
            let local_ty = pick_int_type_from_scope(rng, scope);
            let init = edge_constant(rng, &local_ty)?;
            let next_val = edge_constant(rng, &local_ty)?;
            let local_id = alloc_binding(next_binding);
            let var = Variable {
                id: local_id,
                name: format!("mut_esc_{}", local_id.0),
                ty: local_ty.clone(),
                storage: StorageDuration::Automatic,
                restrict: false,
                is_const: false,
                access: Access::default(),
                constexpr: false,
                alignment: None,
                cleanup: None,
                register: None,
                initializer: Some(init),
                auto_init: None,
                byref: false,
            };
            let addr = Value {
                ty: ptr_type(local_ty.clone()),
                node: fresh_span(ValueKind::AddressOf(Place::new(
                    local_ty.clone(),
                    PlaceKind::Binding(local_id),
                    Access::default(),
                ))),
            };
            let access = if rng.bool() {
                Access {
                    volatile: true,
                    ..Access::default()
                }
            } else {
                Access::default()
            };
            Some(vec![
                fresh_span(Statement::Let(var)),
                fresh_span(Statement::Write {
                    place: Place::new(local_ty, PlaceKind::Deref(Box::new(addr)), access),
                    value: next_val,
                    ordering: None,
                    unsequenced: false,
                }),
            ])
        }
    }
}

fn is_scalar_int_or_bool(ty: &Type) -> bool {
    matches!(ty, Type::Bool | Type::Numeric(NumericType::Integer { .. }))
}

fn is_binding_free_stmt(stmt: &Statement) -> bool {
    matches!(
        stmt,
        Statement::Write { .. }
            | Statement::Expression(_)
            | Statement::Fence { .. }
            | Statement::Assert { .. }
            | Statement::Null
    )
}

fn stmt_has_label_or_goto(stmt: &Statement) -> bool {
    match stmt {
        Statement::Goto(_) | Statement::ComputedGoto(_) | Statement::Label { .. } => true,
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::Default { body, .. }
        | Statement::Defer(body)
        | Statement::MacroExpansion { body, .. } => {
            body.iter().any(|s| stmt_has_label_or_goto(&s.value))
        }
        Statement::If {
            init,
            then_body,
            else_body,
            ..
        } => init
            .iter()
            .chain(then_body)
            .chain(else_body.iter().flatten())
            .any(|s| stmt_has_label_or_goto(&s.value)),
        Statement::While { body, .. } | Statement::DoWhile { body, .. } => {
            body.iter().any(|s| stmt_has_label_or_goto(&s.value))
        }
        Statement::For { init, body, .. } => init
            .iter()
            .chain(body)
            .any(|s| stmt_has_label_or_goto(&s.value)),
        Statement::Switch { init, body, .. } => init
            .iter()
            .chain(body)
            .any(|s| stmt_has_label_or_goto(&s.value)),
        Statement::Case { body, .. } => body.iter().any(|s| stmt_has_label_or_goto(&s.value)),
        _ => false,
    }
}

fn collect_cond_bindings(eval: &Evaluation, out: &mut HashSet<BindingId>) {
    struct Collect<'a>(&'a mut HashSet<BindingId>);
    impl ReadVisitor for Collect<'_> {
        fn binding(&mut self, id: BindingId) {
            self.0.insert(id);
        }
    }
    let mut visitor = Collect(out);
    walk_value_ref(&eval.value, &mut visitor);
}

fn collect_all_loop_cond_bindings(stmts: &[Span<Statement>], out: &mut HashSet<BindingId>) {
    for stmt in stmts {
        match &stmt.value {
            Statement::While {
                condition, body, ..
            }
            | Statement::DoWhile {
                body, condition, ..
            } => {
                collect_cond_bindings(condition, out);
                collect_all_loop_cond_bindings(body, out);
            }
            Statement::For {
                init,
                condition,
                body,
                ..
            } => {
                if let Some(cond) = condition {
                    collect_cond_bindings(cond, out);
                }
                collect_all_loop_cond_bindings(init, out);
                collect_all_loop_cond_bindings(body, out);
            }
            Statement::Block(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::Label { body, .. }
            | Statement::Default { body, .. }
            | Statement::Defer(body)
            | Statement::MacroExpansion { body, .. } => {
                collect_all_loop_cond_bindings(body, out);
            }
            Statement::If {
                init,
                condition,
                then_body,
                else_body,
                ..
            } => {
                if then_body
                    .iter()
                    .chain(else_body.iter().flatten())
                    .any(|s| stmt_has_label_or_goto(&s.value))
                {
                    struct Collect<'a>(&'a mut HashSet<BindingId>);
                    impl ReadVisitor for Collect<'_> {
                        fn binding(&mut self, id: BindingId) {
                            self.0.insert(id);
                        }
                    }
                    let mut visitor = Collect(out);
                    walk_value_ref(condition, &mut visitor);
                }
                collect_all_loop_cond_bindings(init, out);
                collect_all_loop_cond_bindings(then_body, out);
                if let Some(else_body) = else_body {
                    collect_all_loop_cond_bindings(else_body, out);
                }
            }
            Statement::Switch { init, body, .. } => {
                collect_all_loop_cond_bindings(init, out);
                collect_all_loop_cond_bindings(body, out);
            }
            Statement::Case { body, .. } => collect_all_loop_cond_bindings(body, out),
            _ => {}
        }
    }
}

// Reassign fresh NodeIds throughout a cloned IR subtree so validation never
// rejects duplicate NodeIds.
fn refresh_place_ids(place: &mut Place) {
    place.id = NodeId::next();
    match &mut place.kind {
        PlaceKind::Binding(_) => {}
        PlaceKind::Deref(v) => refresh_value_ids(v),
        PlaceKind::CompoundLiteral { initializer, .. }
        | PlaceKind::Temporary { initializer, .. } => refresh_value_ids(initializer),
        PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Field { base, .. }
        | PlaceKind::Swizzle { base, .. } => refresh_place_ids(base),
        PlaceKind::Index { base, index } => {
            refresh_value_ids(base);
            refresh_value_ids(index);
        }
        PlaceKind::Lane { base, index } => {
            refresh_place_ids(base);
            refresh_value_ids(index);
        }
    }
}

fn refresh_evaluation_ids(eval: &mut Evaluation) {
    for stmt in &mut eval.statements {
        refresh_statement_ids(stmt);
    }
    refresh_value_ids(&mut eval.value);
}

fn refresh_value_ids(value: &mut Value) {
    value.node.id = NodeId::next();
    match &mut value.node.value {
        ValueKind::Constant(_)
        | ValueKind::LayoutQuery { .. }
        | ValueKind::Null
        | ValueKind::LabelAddress(_)
        | ValueKind::Seh(_)
        | ValueKind::Void
        | ValueKind::CodeUnits(_)
        | ValueKind::OldValue
        | ValueKind::Fence { .. } => {}
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::FloatClass { operand, .. } => refresh_value_ids(operand),
        ValueKind::Aggregate { members, .. } => {
            for member in members {
                refresh_value_ids(&mut member.value);
            }
        }
        ValueKind::ArrayDecay { place, .. }
        | ValueKind::FunctionDecay { place }
        | ValueKind::AddressOf(place)
        | ValueKind::Read { place, .. }
        | ValueKind::VaArg { list: place, .. }
        | ValueKind::VaStart { list: place, .. }
        | ValueKind::VaEnd { list: place, .. } => refresh_place_ids(place),
        ValueKind::VaCopy {
            destination,
            source,
            ..
        } => {
            refresh_place_ids(destination);
            refresh_place_ids(source);
        }
        ValueKind::Store { place, value, .. } => {
            refresh_place_ids(place);
            refresh_value_ids(value);
        }
        ValueKind::Update {
            place, computation, ..
        } => {
            refresh_place_ids(place);
            refresh_value_ids(computation);
        }
        ValueKind::CompareExchange {
            place,
            expected,
            desired,
            ..
        } => {
            refresh_place_ids(place);
            refresh_value_ids(expected);
            refresh_value_ids(desired);
        }
        ValueKind::Assert { condition, .. } => {
            if let Some(cond) = condition {
                refresh_value_ids(cond);
            }
        }
        ValueKind::PointerOffset {
            pointer, amount, ..
        } => {
            refresh_value_ids(pointer);
            refresh_value_ids(amount);
        }
        ValueKind::PointerDifference { left, right, .. }
        | ValueKind::Sequence { left, right }
        | ValueKind::Arith { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Logical { left, right, .. } => {
            refresh_value_ids(left);
            refresh_value_ids(right);
        }
        ValueKind::Overflow {
            left,
            right,
            result,
            ..
        } => {
            refresh_value_ids(left);
            refresh_value_ids(right);
            if let Some(place) = result.place_mut() {
                refresh_place_ids(place);
            }
        }
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            refresh_value_ids(condition);
            refresh_value_ids(then_value);
            refresh_value_ids(else_value);
        }
        ValueKind::Call {
            callee, arguments, ..
        } => {
            if let Callee::Indirect(target) = callee {
                refresh_value_ids(target);
            }
            for arg in arguments {
                refresh_value_ids(arg);
            }
        }
        ValueKind::StatementExpression(eval) => refresh_evaluation_ids(eval),
        ValueKind::Block(block) => {
            if let Some(body) = &mut block.function.body {
                for stmt in body {
                    refresh_statement_ids(stmt);
                }
            }
        }
        ValueKind::Capture { extent, value, .. } => {
            refresh_value_ids(extent);
            refresh_value_ids(value);
        }
        ValueKind::Lane { vector, index } => {
            refresh_value_ids(vector);
            refresh_value_ids(index);
        }
        ValueKind::Shuffle { left, right, mask } => {
            refresh_value_ids(left);
            if let Some(right) = right {
                refresh_value_ids(right);
            }
            if let slate_ir::ShuffleMask::Dynamic(v) = mask {
                refresh_value_ids(v);
            }
        }
        ValueKind::Intrinsic { arguments, .. } => {
            for arg in arguments {
                refresh_value_ids(arg);
            }
        }
    }
}

fn refresh_statement_ids(stmt: &mut Span<Statement>) {
    stmt.id = NodeId::next();
    match &mut stmt.value {
        Statement::Comment(_)
        | Statement::Fence { .. }
        | Statement::Null
        | Statement::Break(_)
        | Statement::Continue(_)
        | Statement::Goto(_)
        | Statement::SehLeave(_) => {}
        Statement::Temporary { initializer, .. } => {
            if let Some(init) = initializer {
                refresh_value_ids(init);
            }
        }
        Statement::Let(var) => {
            if let Some(init) = &mut var.initializer {
                refresh_value_ids(init);
            }
        }
        Statement::Write { place, value, .. } => {
            refresh_place_ids(place);
            refresh_value_ids(value);
        }
        Statement::Assert { condition, .. } => {
            if let Some(cond) = condition {
                refresh_value_ids(cond);
            }
        }
        Statement::Expression(v) | Statement::ComputedGoto(v) => refresh_value_ids(v),
        Statement::Return(v) => {
            if let Some(v) = v {
                refresh_value_ids(v);
            }
        }
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::Label { body, .. }
        | Statement::Default { body, .. }
        | Statement::Defer(body)
        | Statement::MacroExpansion { body, .. } => {
            for s in body {
                refresh_statement_ids(s);
            }
        }
        Statement::If {
            init,
            condition,
            then_body,
            else_body,
            ..
        } => {
            for s in init {
                refresh_statement_ids(s);
            }
            refresh_value_ids(condition);
            for s in then_body {
                refresh_statement_ids(s);
            }
            if let Some(else_body) = else_body {
                for s in else_body {
                    refresh_statement_ids(s);
                }
            }
        }
        Statement::While {
            condition, body, ..
        }
        | Statement::DoWhile {
            body, condition, ..
        } => {
            refresh_evaluation_ids(condition);
            for s in body {
                refresh_statement_ids(s);
            }
        }
        Statement::For {
            init,
            condition,
            increment,
            body,
            ..
        } => {
            for s in init {
                refresh_statement_ids(s);
            }
            if let Some(cond) = condition {
                refresh_evaluation_ids(cond);
            }
            if let Some(inc) = increment {
                refresh_evaluation_ids(inc);
            }
            for s in body {
                refresh_statement_ids(s);
            }
        }
        Statement::Switch {
            init,
            discriminant,
            body,
            ..
        } => {
            for s in init {
                refresh_statement_ids(s);
            }
            refresh_value_ids(discriminant);
            for s in body {
                refresh_statement_ids(s);
            }
        }
        Statement::Case {
            start, end, body, ..
        } => {
            refresh_value_ids(start);
            if let Some(end) = end {
                refresh_value_ids(end);
            }
            for s in body {
                refresh_statement_ids(s);
            }
        }
        Statement::Asm(asm) => {
            for op in &mut asm.operands {
                match &mut op.kind {
                    slate_ir::AsmOperandKind::In(v) => refresh_value_ids(v),
                    slate_ir::AsmOperandKind::InOut { place, input, .. } => {
                        refresh_place_ids(place);
                        if let Some(input) = input {
                            refresh_value_ids(&mut input.value);
                        }
                    }
                    slate_ir::AsmOperandKind::InPlace(p)
                    | slate_ir::AsmOperandKind::Out { place: p, .. }
                    | slate_ir::AsmOperandKind::Memory { place: p, .. } => refresh_place_ids(p),
                    slate_ir::AsmOperandKind::Symbol(_) => {}
                }
            }
        }
        Statement::SehTry { body, handler, .. } => {
            for s in body {
                refresh_statement_ids(s);
            }
            match handler {
                SehHandler::Except { filter, body } => {
                    refresh_evaluation_ids(filter);
                    for s in body {
                        refresh_statement_ids(s);
                    }
                }
                SehHandler::Finally(body) => {
                    for s in body {
                        refresh_statement_ids(s);
                    }
                }
            }
        }
        Statement::OmpParallel(p) => {
            if let Some(v) = &mut p.num_threads {
                refresh_value_ids(v);
            }
            if let Some(v) = &mut p.condition {
                refresh_value_ids(v);
            }
            for s in &mut p.body {
                refresh_statement_ids(s);
            }
        }
        Statement::OmpFor(o) => {
            if let Some(sched) = &mut o.schedule
                && let Some(chunk) = &mut sched.chunk
            {
                refresh_value_ids(chunk);
            }
            for lp in &mut o.loops {
                if let Some(init) = &mut lp.variable.initializer {
                    refresh_value_ids(init);
                }
                refresh_value_ids(&mut lp.lower);
                refresh_value_ids(&mut lp.upper);
                refresh_value_ids(&mut lp.step);
            }
            for s in &mut o.body {
                refresh_statement_ids(s);
            }
        }
        Statement::NestedFunction(nested) => {
            if let Some(body) = &mut nested.function.body {
                for s in body {
                    refresh_statement_ids(s);
                }
            }
        }
    }
}

fn clone_value_fresh(v: &Value) -> Value {
    let mut cloned = v.clone();
    refresh_value_ids(&mut cloned);
    cloned
}

fn clone_stmt_fresh(s: &Span<Statement>) -> Span<Statement> {
    let mut cloned = s.clone();
    refresh_statement_ids(&mut cloned);
    cloned
}

fn make_truth_condition(rng: &mut Rng, scope: &[(BindingId, Type)]) -> Value {
    let bool_or_int: Vec<_> = scope
        .iter()
        .filter(|(_, ty)| is_scalar_int_or_bool(ty))
        .collect();
    if !bool_or_int.is_empty() && rng.below(3) != 0 {
        let (id, ty) = rng.pick(&bool_or_int);
        let read = make_read(*id, ty.clone());
        if *ty == Type::Bool {
            return read;
        }
        if let Some(rhs) = edge_constant(rng, ty) {
            let op = *rng.pick(&[
                CompareOp::Eq,
                CompareOp::Ne,
                CompareOp::Lt,
                CompareOp::Le,
                CompareOp::Gt,
                CompareOp::Ge,
            ]);
            return Value {
                ty: Type::Bool,
                node: fresh_span(ValueKind::Compare {
                    op,
                    left: Box::new(read),
                    right: Box::new(rhs),
                    exceptions: None,
                    reason: None,
                }),
            };
        }
    }
    Value {
        ty: Type::Bool,
        node: fresh_span(ValueKind::Constant(Number::Bool(rng.bool()))),
    }
}

fn mutate_value_once(
    rng: &mut Rng,
    value: &mut Value,
    scope: &[(BindingId, Type)],
    allow_wrap: bool,
) -> bool {
    let ty = value.ty.clone();
    let is_scalar = is_scalar_int_or_bool(&ty);
    // Descend first some of the time so deeper expressions get mutated too.
    if rng.below(3) != 0 && mutate_value_child(rng, value, scope, allow_wrap) {
        return true;
    }
    if allow_wrap && is_scalar && rng.below(4) == 0 {
        return wrap_value(rng, value, scope);
    }
    match &mut value.node.value {
        ValueKind::Constant(n) => {
            if let Some(next) = mutate_number(rng, &ty, n) {
                *n = next;
                return true;
            }
            false
        }
        ValueKind::Arith {
            op,
            left,
            right,
            semantics,
        } => {
            let Some(it) = int_type_of(&ty) else {
                return mutate_value_child(rng, value, scope, allow_wrap);
            };
            match rng.below(4) {
                0 => {
                    std::mem::swap(left, right);
                    true
                }
                1 => match semantics {
                    ArithSema::Integer { overflow } => {
                        *overflow = flip_overflow(rng, *overflow);
                        true
                    }
                    ArithSema::ShiftLeft {
                        overflow,
                        negative_left,
                        ..
                    } => {
                        if rng.bool() {
                            *overflow = flip_overflow(rng, *overflow);
                        } else if it.signed {
                            *negative_left = if negative_left.is_some() {
                                None
                            } else {
                                Some(UbPolicy::Undefined)
                            };
                        } else {
                            *overflow = flip_overflow(rng, *overflow);
                        }
                        true
                    }
                    ArithSema::ShiftRight { fill, .. } => {
                        *fill = match *fill {
                            ShiftFill::SignExtend => ShiftFill::ZeroExtend,
                            ShiftFill::ZeroExtend => ShiftFill::SignExtend,
                        };
                        true
                    }
                    ArithSema::Division { min_by_neg_one, .. } if it.signed => {
                        *min_by_neg_one = if min_by_neg_one.is_some() {
                            None
                        } else {
                            Some(UbPolicy::Undefined)
                        };
                        true
                    }
                    _ => false,
                },
                2 => {
                    let next_op = match *op {
                        ArithOp::Add
                        | ArithOp::Sub
                        | ArithOp::Mul
                        | ArithOp::And
                        | ArithOp::Or
                        | ArithOp::Xor => *rng.pick(&[
                            ArithOp::Add,
                            ArithOp::Sub,
                            ArithOp::Mul,
                            ArithOp::And,
                            ArithOp::Or,
                            ArithOp::Xor,
                        ]),
                        ArithOp::Div => ArithOp::Rem,
                        ArithOp::Rem => ArithOp::Div,
                        _ => *op,
                    };
                    if next_op != *op {
                        *op = next_op;
                        true
                    } else {
                        false
                    }
                }
                _ => {
                    let side = if rng.bool() {
                        left.clone()
                    } else {
                        right.clone()
                    };
                    *value = *side;
                    true
                }
            }
        }
        ValueKind::Unary {
            op,
            operand,
            semantics,
        } => {
            if int_type_of(&ty).is_none() {
                return mutate_value_child(rng, value, scope, allow_wrap);
            }
            match rng.below(3) {
                0 => {
                    *op = match *op {
                        UnaryArithOp::Neg => UnaryArithOp::Not,
                        UnaryArithOp::Not | UnaryArithOp::ByteSwap => UnaryArithOp::Neg,
                    };
                    *semantics = default_unary_sema(rng, *op);
                    true
                }
                1 => {
                    if let ArithSema::Integer { overflow } = semantics {
                        *overflow = flip_overflow(rng, *overflow);
                        true
                    } else {
                        false
                    }
                }
                _ => {
                    *value = (**operand).clone();
                    true
                }
            }
        }
        ValueKind::Compare {
            op, left, right, ..
        } => match rng.below(2) {
            0 => {
                let choices = [
                    CompareOp::Eq,
                    CompareOp::Ne,
                    CompareOp::Lt,
                    CompareOp::Le,
                    CompareOp::Gt,
                    CompareOp::Ge,
                ];
                let next = *rng.pick(&choices);
                *op = next;
                true
            }
            _ => {
                std::mem::swap(left, right);
                true
            }
        },
        ValueKind::Logical { op, left, right } => match rng.below(3) {
            0 => {
                *op = match *op {
                    LogicalOp::And => LogicalOp::Or,
                    LogicalOp::Or => LogicalOp::And,
                };
                true
            }
            1 => {
                std::mem::swap(left, right);
                true
            }
            _ => {
                let side = if rng.bool() {
                    left.clone()
                } else {
                    right.clone()
                };
                *value = *side;
                true
            }
        },
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => match rng.below(3) {
            0 => {
                *value = (**then_value).clone();
                true
            }
            1 => {
                *value = (**else_value).clone();
                true
            }
            _ => {
                let inner = clone_value_fresh(condition);
                **condition = Value {
                    ty: Type::Bool,
                    node: fresh_span(ValueKind::Unary {
                        op: UnaryArithOp::Not,
                        operand: Box::new(inner),
                        semantics: ArithSema::Exact,
                    }),
                };
                true
            }
        },
        ValueKind::Sequence { right, .. } => {
            *value = (**right).clone();
            true
        }
        ValueKind::Convert {
            semantics, reason, ..
        } => match rng.below(2) {
            0 => {
                if let ConversionSema::Fits(Fits::Always) = semantics {
                    // Only weaken Always -> Unknown so source facts remain sound.
                    *semantics = ConversionSema::Fits(Fits::Unknown);
                    true
                } else {
                    mutate_value_child(rng, value, scope, allow_wrap)
                }
            }
            _ => {
                *reason = *rng.pick(&[
                    ConversionReason::Explicit,
                    ConversionReason::Assign,
                    ConversionReason::Promotion,
                    ConversionReason::UsualArith,
                ]);
                true
            }
        },
        ValueKind::Read { place, ordering } if is_scalar => {
            if rng.bool() {
                place.access.volatile = !place.access.volatile;
                true
            } else if ordering.is_some() {
                *ordering = None;
                place.access.atomic = false;
                true
            } else {
                *ordering = Some(make_atomicity(MemoryOrder::SeqCst));
                place.access.atomic = true;
                true
            }
        }
        _ => mutate_value_child(rng, value, scope, allow_wrap),
    }
}

fn wrap_value(rng: &mut Rng, value: &mut Value, scope: &[(BindingId, Type)]) -> bool {
    let ty = value.ty.clone();
    if ty == Type::Bool {
        let orig = std::mem::replace(
            value,
            Value {
                ty: Type::Bool,
                node: fresh_span(ValueKind::Constant(Number::Bool(false))),
            },
        );
        *value = match rng.below(3) {
            0 => Value {
                ty: Type::Bool,
                node: fresh_span(ValueKind::Unary {
                    op: UnaryArithOp::Not,
                    operand: Box::new(orig),
                    semantics: ArithSema::Exact,
                }),
            },
            1 => {
                let rhs = make_truth_condition(rng, scope);
                let op = *rng.pick(&[LogicalOp::And, LogicalOp::Or]);
                Value {
                    ty: Type::Bool,
                    node: fresh_span(ValueKind::Logical {
                        op,
                        left: Box::new(orig),
                        right: Box::new(rhs),
                    }),
                }
            }
            _ => {
                let cond = make_truth_condition(rng, scope);
                let alt = Value {
                    ty: Type::Bool,
                    node: fresh_span(ValueKind::Constant(Number::Bool(rng.bool()))),
                };
                Value {
                    ty: Type::Bool,
                    node: fresh_span(ValueKind::Conditional {
                        condition: Box::new(cond),
                        then_value: Box::new(orig),
                        else_value: Box::new(alt),
                    }),
                }
            }
        };
        return true;
    }
    let Some(it) = int_type_of(&ty) else {
        return false;
    };
    let same_scope: Vec<_> = scope.iter().filter(|(_, t)| *t == ty).collect();
    let pick_rhs = |rng: &mut Rng, orig: &Value| -> Option<Value> {
        if !same_scope.is_empty() && rng.below(3) == 0 {
            let (id, _) = rng.pick(&same_scope);
            Some(make_read(*id, ty.clone()))
        } else if rng.below(4) == 0 {
            Some(clone_value_fresh(orig))
        } else {
            edge_constant(rng, &ty)
        }
    };
    let orig = std::mem::replace(
        value,
        Value {
            ty: ty.clone(),
            node: fresh_span(ValueKind::Constant(bigint_to_number(
                BigInt::from(0),
                it.signed,
            ))),
        },
    );
    *value = match rng.below(4) {
        0 => {
            let op = *rng.pick(&[UnaryArithOp::Neg, UnaryArithOp::Not]);
            Value {
                ty,
                node: fresh_span(ValueKind::Unary {
                    op,
                    operand: Box::new(orig),
                    semantics: default_unary_sema(rng, op),
                }),
            }
        }
        1 => {
            let Some(rhs) = pick_rhs(rng, &orig) else {
                *value = orig;
                return false;
            };
            let op = *rng.pick(&[
                ArithOp::Add,
                ArithOp::Sub,
                ArithOp::Mul,
                ArithOp::Div,
                ArithOp::Rem,
                ArithOp::And,
                ArithOp::Or,
                ArithOp::Xor,
                ArithOp::Shl,
                ArithOp::Shr,
            ]);
            let sema = default_arith_sema(rng, op, it.signed);
            Value {
                ty,
                node: fresh_span(ValueKind::Arith {
                    op,
                    left: Box::new(orig),
                    right: Box::new(rhs),
                    semantics: sema,
                }),
            }
        }
        2 => {
            let cond = make_truth_condition(rng, scope);
            let Some(alt) = pick_rhs(rng, &orig) else {
                *value = orig;
                return false;
            };
            let (then_value, else_value) = if rng.bool() {
                (Box::new(orig), Box::new(alt))
            } else {
                (Box::new(alt), Box::new(orig))
            };
            Value {
                ty,
                node: fresh_span(ValueKind::Conditional {
                    condition: Box::new(cond),
                    then_value,
                    else_value,
                }),
            }
        }
        _ => {
            if !same_scope.is_empty() {
                let (id, _) = rng.pick(&same_scope);
                make_read(*id, ty)
            } else {
                edge_constant(rng, &ty).unwrap_or(orig)
            }
        }
    };
    true
}

fn mutate_value_child(
    rng: &mut Rng,
    value: &mut Value,
    scope: &[(BindingId, Type)],
    allow_wrap: bool,
) -> bool {
    match &mut value.node.value {
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::FloatClass { operand, .. } => {
            mutate_value_once(rng, operand, scope, allow_wrap)
        }
        ValueKind::Arith { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Logical { left, right, .. }
        | ValueKind::Sequence { left, right }
        | ValueKind::Overflow { left, right, .. } => {
            if rng.bool() {
                mutate_value_once(rng, left, scope, allow_wrap)
            } else {
                mutate_value_once(rng, right, scope, allow_wrap)
            }
        }
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => match rng.below(3) {
            0 => mutate_value_once(rng, condition, scope, allow_wrap),
            1 => mutate_value_once(rng, then_value, scope, allow_wrap),
            _ => mutate_value_once(rng, else_value, scope, allow_wrap),
        },
        ValueKind::Store { value: v, .. } => mutate_value_once(rng, v, scope, allow_wrap),
        ValueKind::Update { computation, .. } => {
            mutate_value_once(rng, computation, scope, allow_wrap)
        }
        ValueKind::Call { arguments, .. } | ValueKind::Intrinsic { arguments, .. } => {
            if arguments.is_empty() {
                false
            } else {
                let idx = rng.below(arguments.len());
                mutate_value_once(rng, &mut arguments[idx], scope, allow_wrap)
            }
        }
        ValueKind::Aggregate { members, .. } => {
            if members.is_empty() {
                false
            } else {
                let idx = rng.below(members.len());
                mutate_value_once(rng, &mut members[idx].value, scope, allow_wrap)
            }
        }
        ValueKind::StatementExpression(eval) => {
            mutate_value_once(rng, &mut eval.value, scope, allow_wrap)
        }
        ValueKind::Assert {
            condition: Some(c), ..
        } => mutate_value_once(rng, c, scope, allow_wrap),
        _ => false,
    }
}

fn value_writes_any(value: &Value, frozen: &HashSet<BindingId>) -> bool {
    match &value.node.value {
        ValueKind::Store { place, value, .. } => {
            matches!(place.kind, PlaceKind::Binding(id) if frozen.contains(&id))
                || value_writes_any(value, frozen)
        }
        ValueKind::Update {
            place, computation, ..
        } => {
            matches!(place.kind, PlaceKind::Binding(id) if frozen.contains(&id))
                || value_writes_any(computation, frozen)
        }
        ValueKind::CompareExchange {
            place,
            expected,
            desired,
            ..
        } => {
            matches!(place.kind, PlaceKind::Binding(id) if frozen.contains(&id))
                || value_writes_any(expected, frozen)
                || value_writes_any(desired, frozen)
        }
        _ => false,
    }
}

fn stmt_writes_any(stmt: &Statement, frozen: &HashSet<BindingId>) -> bool {
    match stmt {
        Statement::Write { place, value, .. } => {
            matches!(place.kind, PlaceKind::Binding(id) if frozen.contains(&id))
                || value_writes_any(value, frozen)
        }
        Statement::Expression(v) => value_writes_any(v, frozen),
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::Label { body, .. }
        | Statement::Default { body, .. }
        | Statement::Defer(body)
        | Statement::MacroExpansion { body, .. } => {
            body.iter().any(|s| stmt_writes_any(&s.value, frozen))
        }
        Statement::If {
            init,
            then_body,
            else_body,
            ..
        } => init
            .iter()
            .chain(then_body)
            .chain(else_body.iter().flatten())
            .any(|s| stmt_writes_any(&s.value, frozen)),
        Statement::While { body, .. } | Statement::DoWhile { body, .. } => {
            body.iter().any(|s| stmt_writes_any(&s.value, frozen))
        }
        Statement::For { init, body, .. } => init
            .iter()
            .chain(body)
            .any(|s| stmt_writes_any(&s.value, frozen)),
        Statement::Switch { init, body, .. } => init
            .iter()
            .chain(body)
            .any(|s| stmt_writes_any(&s.value, frozen)),
        Statement::Case { body, .. } => body.iter().any(|s| stmt_writes_any(&s.value, frozen)),
        _ => false,
    }
}

fn mutate_stmt_list(
    rng: &mut Rng,
    stmts: &mut Vec<Span<Statement>>,
    scope: &mut Vec<(BindingId, Type)>,
    globals: &[(BindingId, Type)],
    next_binding: &mut u32,
    frozen_bindings: &mut HashSet<BindingId>,
    in_loop: bool,
) -> bool {
    if stmts.is_empty() {
        return false;
    }
    let idx = rng.below(stmts.len());
    // Collect bindings declared before `idx` so mutations stay in scope.
    let saved_len = scope.len();
    for s in &stmts[..idx] {
        match &s.value {
            Statement::Let(var) if is_scalar_int_or_bool(&var.ty) => {
                scope.push((var.id, var.ty.clone()));
            }
            Statement::Temporary { id, ty, .. } if is_scalar_int_or_bool(ty) => {
                scope.push((*id, ty.clone()));
            }
            _ => {}
        }
    }
    let changed = match rng.below(12) {
        // Recurse into a statement (value mutation or nested block).
        0..=4 => mutate_stmt_once(
            rng,
            &mut stmts[idx],
            scope,
            globals,
            next_binding,
            frozen_bindings,
            in_loop,
        ),
        // Wrap statement in a Block (triggers block-flatten).
        5 => {
            let inner = stmts[idx].clone();
            stmts[idx] = fresh_span(Statement::Block(vec![inner]));
            true
        }
        // Wrap statement in a LabeledBlock or do { ... } while (0).
        6 => {
            let inner = stmts[idx].clone();
            let id = alloc_binding(next_binding);
            stmts[idx] = if rng.bool() {
                fresh_span(Statement::LabeledBlock {
                    id,
                    body: vec![inner],
                })
            } else {
                fresh_span(Statement::DoWhile {
                    id,
                    body: vec![inner],
                    condition: Evaluation {
                        statements: Vec::new(),
                        value: Value {
                            ty: Type::Bool,
                            node: fresh_span(ValueKind::Constant(Number::Bool(false))),
                        },
                    },
                })
            };
            true
        }
        // Insert a dead/live Temporary or Let (triggers inline-temps, dead-temporaries, decl-init, unused-extents).
        7 => {
            let init_ty = scope
                .iter()
                .rfind(|(_, ty)| is_scalar_int_or_bool(ty))
                .map(|(_, ty)| ty.clone())
                .unwrap_or(Type::Numeric(NumericType::Integer {
                    width: 32,
                    signed: true,
                    bit_precise: false,
                }));
            let Some(mut init) = edge_constant(rng, &init_ty) else {
                scope.truncate(saved_len);
                return false;
            };
            let _ = wrap_value(rng, &mut init, scope);
            let id = alloc_binding(next_binding);
            if rng.bool() {
                stmts.insert(
                    idx,
                    fresh_span(Statement::Temporary {
                        id,
                        ty: init_ty,
                        initializer: Some(init),
                        unsequenced: false,
                    }),
                );
            } else {
                let var = Variable {
                    id,
                    name: format!("mut_{}", id.0),
                    ty: init_ty,
                    storage: slate_ir::StorageDuration::Automatic,
                    restrict: false,
                    is_const: false,
                    access: Access::default(),
                    constexpr: false,
                    alignment: None,
                    cleanup: None,
                    register: None,
                    initializer: Some(init),
                    auto_init: None,
                    byref: false,
                };
                stmts.insert(idx, fresh_span(Statement::Let(var)));
            }
            true
        }
        // Structural tweaks: delete, swap, duplicate, or wrap in if / goto+label.
        8 => match rng.below(4) {
            0 if !in_loop
                && stmts.len() >= 2
                && !stmt_has_label_or_goto(&stmts[idx].value)
                && !stmt_writes_any(&stmts[idx].value, frozen_bindings) =>
            {
                stmts.remove(idx);
                true
            }
            1 if idx + 1 < stmts.len()
                && !stmt_has_label_or_goto(&stmts[idx].value)
                && !stmt_has_label_or_goto(&stmts[idx + 1].value) =>
            {
                stmts.swap(idx, idx + 1);
                true
            }
            2 if is_binding_free_stmt(&stmts[idx].value)
                && !matches!(stmts[idx].value, Statement::Write { .. } if in_loop) =>
            {
                let dup = clone_stmt_fresh(&stmts[idx]);
                stmts.insert(idx + 1, dup);
                true
            }
            _ if !stmt_writes_any(&stmts[idx].value, frozen_bindings) => {
                let cond = make_truth_condition(rng, scope);
                let inner = stmts[idx].clone();
                let else_body = rng.bool().then(Vec::new);
                stmts[idx] = fresh_span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![inner],
                    else_body,
                    folded: None,
                });
                true
            }
            _ => false,
        },
        9 if !stmt_writes_any(&stmts[idx].value, frozen_bindings) => {
            // Forward goto + label (triggers structure-goto).
            let inner = stmts[idx].clone();
            let label_id = alloc_binding(next_binding);
            let cond = make_truth_condition(rng, scope);
            stmts[idx] = fresh_span(Statement::Block(vec![
                fresh_span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![fresh_span(Statement::Goto(label_id))],
                    else_body: None,
                    folded: None,
                }),
                inner,
                fresh_span(Statement::Label {
                    id: label_id,
                    name: format!("mut_lbl_{}", label_id.0),
                    body: Vec::new(),
                }),
            ]));
            true
        }
        10..=11 => {
            if let Some(inserted) = build_memory_or_atomic_stmts(rng, scope, globals, next_binding)
            {
                for (offset, stmt) in inserted.into_iter().enumerate() {
                    stmts.insert(idx + offset, stmt);
                }
                true
            } else {
                false
            }
        }
        _ => false,
    };
    scope.truncate(saved_len);
    changed
}

fn mutate_stmt_once(
    rng: &mut Rng,
    stmt: &mut Span<Statement>,
    scope: &mut Vec<(BindingId, Type)>,
    globals: &[(BindingId, Type)],
    next_binding: &mut u32,
    frozen_bindings: &mut HashSet<BindingId>,
    in_loop: bool,
) -> bool {
    match &mut stmt.value {
        Statement::Temporary {
            initializer: Some(init),
            ..
        } => mutate_value_once(rng, init, scope, true),
        Statement::Let(var) => {
            if frozen_bindings.contains(&var.id) {
                return false;
            }
            if let Some(init) = &mut var.initializer {
                mutate_value_once(rng, init, scope, true)
            } else {
                false
            }
        }
        Statement::Write {
            place,
            value,
            ordering,
            ..
        } => {
            if matches!(place.kind, PlaceKind::Binding(id) if frozen_bindings.contains(&id)) {
                return false;
            }
            match rng.below(6) {
                0 if ordering.is_some() => {
                    *ordering = None;
                    place.access.atomic = false;
                    true
                }
                1 if ordering.is_none() && is_scalar_int_or_bool(&place.ty) => {
                    *ordering = Some(make_atomicity(MemoryOrder::SeqCst));
                    place.access.atomic = true;
                    true
                }
                2 if is_scalar_int_or_bool(&place.ty) => {
                    place.access.volatile = !place.access.volatile;
                    true
                }
                _ => mutate_value_once(rng, value, scope, true),
            }
        }
        Statement::Expression(v) | Statement::Return(Some(v)) => {
            mutate_value_once(rng, v, scope, true)
        }
        Statement::Assert {
            condition: Some(c), ..
        } => mutate_value_once(rng, c, scope, true),
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::Label { body, .. }
        | Statement::Default { body, .. } => mutate_stmt_list(
            rng,
            body,
            scope,
            globals,
            next_binding,
            frozen_bindings,
            in_loop,
        ),
        Statement::If {
            condition,
            then_body,
            else_body,
            folded,
            ..
        } => {
            let guards_goto = then_body
                .iter()
                .chain(else_body.iter().flatten())
                .any(|s| stmt_has_label_or_goto(&s.value));
            match rng.below(4) {
                0 if !guards_goto => {
                    *folded = None;
                    mutate_value_once(rng, condition, scope, true)
                }
                1 if !guards_goto => {
                    *folded = None;
                    if let Some(else_body) = else_body {
                        std::mem::swap(then_body, else_body);
                        let inner = clone_value_fresh(condition);
                        *condition = Value {
                            ty: Type::Bool,
                            node: fresh_span(ValueKind::Unary {
                                op: UnaryArithOp::Not,
                                operand: Box::new(inner),
                                semantics: ArithSema::Exact,
                            }),
                        };
                        true
                    } else {
                        mutate_stmt_list(
                            rng,
                            then_body,
                            scope,
                            globals,
                            next_binding,
                            frozen_bindings,
                            in_loop,
                        )
                    }
                }
                2 => mutate_stmt_list(
                    rng,
                    then_body,
                    scope,
                    globals,
                    next_binding,
                    frozen_bindings,
                    in_loop,
                ),
                _ => {
                    if let Some(else_body) = else_body {
                        mutate_stmt_list(
                            rng,
                            else_body,
                            scope,
                            globals,
                            next_binding,
                            frozen_bindings,
                            in_loop,
                        )
                    } else {
                        mutate_stmt_list(
                            rng,
                            then_body,
                            scope,
                            globals,
                            next_binding,
                            frozen_bindings,
                            in_loop,
                        )
                    }
                }
            }
        }
        Statement::While { body, .. } | Statement::DoWhile { body, .. } => mutate_stmt_list(
            rng,
            body,
            scope,
            globals,
            next_binding,
            frozen_bindings,
            true,
        ),
        Statement::For { init, body, .. } => {
            if rng.below(4) == 0 {
                mutate_stmt_list(
                    rng,
                    init,
                    scope,
                    globals,
                    next_binding,
                    frozen_bindings,
                    in_loop,
                )
            } else {
                mutate_stmt_list(
                    rng,
                    body,
                    scope,
                    globals,
                    next_binding,
                    frozen_bindings,
                    true,
                )
            }
        }
        Statement::Switch {
            discriminant,
            body,
            folded,
            ..
        } => {
            if rng.below(3) == 0 {
                *folded = None;
                mutate_value_once(rng, discriminant, scope, true)
            } else {
                mutate_stmt_list(
                    rng,
                    body,
                    scope,
                    globals,
                    next_binding,
                    frozen_bindings,
                    in_loop,
                )
            }
        }
        Statement::Case { body, .. } => mutate_stmt_list(
            rng,
            body,
            scope,
            globals,
            next_binding,
            frozen_bindings,
            in_loop,
        ),
        _ => false,
    }
}

/// Apply up to `steps` validated, type-preserving mutations to `source`.
/// Failed mutations roll back only the touched function body and `next_binding`.
pub fn mutate_module(source: &Module, seed: u64, steps: usize) -> (Module, MutateStats) {
    let mut module = source.clone();
    let mut stats = MutateStats::default();
    if steps == 0 {
        return (module, stats);
    }
    let fn_indices: Vec<usize> = module
        .functions
        .iter()
        .enumerate()
        .filter(|(_, f)| f.value.body.as_ref().is_some_and(|b| !b.is_empty()))
        .map(|(i, _)| i)
        .collect();
    if fn_indices.is_empty() {
        return (module, stats);
    }
    let mut rng = Rng(seed ^ 0x517c_c1b7_2722_0a95);
    let mut next_binding = max_binding_in(&module).saturating_add(1);
    let max_attempts = steps.saturating_mul(6).max(steps);
    while stats.applied < steps && stats.attempts < max_attempts {
        stats.attempts += 1;
        let fn_idx = *rng.pick(&fn_indices);
        let saved_body = module.functions[fn_idx].value.body.clone();
        let saved_globals_len = module.globals.len();
        let saved_next = next_binding;
        let mut scope: Vec<(BindingId, Type)> = module
            .globals
            .iter()
            .filter(|g| is_scalar_int_or_bool(&g.variable.ty))
            .map(|g| (g.variable.id, g.variable.ty.clone()))
            .collect();
        if let slate_ir::Parameters::Prototype { fixed, .. } =
            &module.functions[fn_idx].value.parameters
        {
            scope.extend(
                fixed
                    .iter()
                    .filter(|p| is_scalar_int_or_bool(&p.ty))
                    .map(|p| (p.value.id, p.ty.clone())),
            );
        }
        if module.globals.len() < 3
            && rng.below(4) == 0
            && let Some(g) = make_scalar_global(&mut module, &mut rng, &mut next_binding, &scope)
        {
            scope.push(g);
        }
        let globals: Vec<(BindingId, Type)> = module
            .globals
            .iter()
            .filter(|g| is_scalar_int_or_bool(&g.variable.ty))
            .map(|g| (g.variable.id, g.variable.ty.clone()))
            .collect();
        let mut frozen = HashSet::new();
        if let Some(body) = module.functions[fn_idx].value.body.as_deref() {
            collect_all_loop_cond_bindings(body, &mut frozen);
        }
        let changed = match module.functions[fn_idx].value.body.as_mut() {
            Some(body) => mutate_stmt_list(
                &mut rng,
                body,
                &mut scope,
                &globals,
                &mut next_binding,
                &mut frozen,
                false,
            ),
            None => false,
        };
        if changed && slate_fuzz::validate(&module).is_ok() {
            module.next_binding = module.next_binding.max(next_binding);
            stats.applied += 1;
        } else {
            module.functions[fn_idx].value.body = saved_body;
            module.globals.truncate(saved_globals_len);
            next_binding = saved_next;
            stats.rejected += 1;
        }
    }
    (module, stats)
}

pub fn run(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let path = args
        .next()
        .ok_or_else(|| "usage: slate-fuzz mutate FILE.c|FILE.ir [--seed N] [--steps N] [--dump] [COMPILER ARGS..]".to_owned())?;
    let mut seed = 0u64;
    let mut steps = 4usize;
    let mut dump = false;
    let mut compiler_args = Vec::new();
    while let Some(flag) = args.next() {
        match flag.as_str() {
            "--seed" | "--steps" => {
                let raw = args
                    .next()
                    .ok_or_else(|| format!("{flag} requires a value"))?;
                let num = raw
                    .parse::<u64>()
                    .map_err(|_| format!("{flag} requires an unsigned integer"))?;
                if flag == "--seed" {
                    seed = num;
                } else {
                    steps = num as usize;
                }
            }
            "--dump" => dump = true,
            _ => compiler_args.push(flag),
        }
    }
    let path = Path::new(&path);
    let program = if compiler_args.is_empty() {
        crate::passes::load_fixture(path)?
    } else {
        let program = Program::load(path, &compiler_args)?;
        slate_fuzz::validate(&program.module).map_err(|e| format!("invalid source IR: {e}"))?;
        program
    };
    let (mutated, stats) = mutate_module(&program.module, seed, steps);
    slate_fuzz::validate(&mutated).map_err(|e| format!("mutated IR failed validation: {e}"))?;
    println!(
        "mutated seed={seed} steps={steps} applied={} rejected={} attempts={}",
        stats.applied, stats.rejected, stats.attempts
    );
    if dump {
        println!("{}", mutated.display(false));
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::fuzz_ir::{Generator, Mode};

    #[test]
    fn mutate_module_preserves_validity_and_is_deterministic() {
        let generator = Generator::new();
        let mut total_applied = 0usize;
        for seed in 0..40u64 {
            let (base, _) = generator.generate_mode(Mode::ControlFlow, seed, 4);
            slate_fuzz::validate(&base).unwrap();
            let (m1, s1) = mutate_module(&base, seed.wrapping_mul(31) ^ 7, 5);
            let (m2, s2) = mutate_module(&base, seed.wrapping_mul(31) ^ 7, 5);
            slate_fuzz::validate(&m1).unwrap();
            assert_eq!(s1.applied, s2.applied);
            assert_eq!(m1.display(false).to_string(), m2.display(false).to_string());
            total_applied += s1.applied;
        }
        assert!(total_applied > 0, "expected mutations to apply");
    }

    #[test]
    fn mutate_handles_sign_and_overflow_semantics() {
        let generator = Generator::new();
        let (base, _) = generator.generate_mode(Mode::Expressions, 12, 4);
        let mut saw_change = false;
        for seed in 0..20u64 {
            let (mutated, stats) = mutate_module(&base, seed, 6);
            slate_fuzz::validate(&mutated).unwrap();
            if stats.applied > 0
                && mutated.display(false).to_string() != base.display(false).to_string()
            {
                saw_change = true;
            }
        }
        assert!(saw_change);
    }

    #[test]
    fn mutate_zero_steps_is_identity() {
        let generator = Generator::new();
        let (base, _) = generator.generate_mode(Mode::Locals, 3, 3);
        let (mutated, stats) = mutate_module(&base, 99, 0);
        assert_eq!(stats.applied, 0);
        assert_eq!(stats.attempts, 0);
        assert_eq!(
            mutated.display(false).to_string(),
            base.display(false).to_string()
        );
    }

    #[test]
    fn mutate_introduces_globals_volatile_atomics_and_memory() {
        let generator = Generator::new();
        let mut saw_global = false;
        let mut saw_volatile = false;
        let mut saw_fence = false;
        let mut saw_atomic = false;
        let mut saw_array = false;
        let mut saw_addr = false;
        for seed in 0..80u64 {
            let (base, _) = generator.generate_mode(Mode::Locals, seed, 4);
            let (mutated, _) = mutate_module(&base, seed.wrapping_mul(17) ^ 3, 8);
            slate_fuzz::validate(&mutated).unwrap();
            let text = mutated.display(false).to_string();
            saw_global |= !mutated.globals.is_empty();
            saw_volatile |= text.contains("volatile");
            saw_fence |= text.contains("fence<");
            saw_atomic |= text.contains("order=seq_cst") || text.contains("order=relaxed");
            saw_array |= text.contains("array_decay");
            saw_addr |= text.contains("addr_of<");
        }
        assert!(saw_global, "expected mutated IR to include globals");
        assert!(saw_volatile, "expected mutated IR to include volatile");
        assert!(saw_fence, "expected mutated IR to include fence");
        assert!(saw_atomic, "expected mutated IR to include atomics");
        assert!(saw_array, "expected mutated IR to include array_decay");
        assert!(saw_addr, "expected mutated IR to include address_of");
    }
}
