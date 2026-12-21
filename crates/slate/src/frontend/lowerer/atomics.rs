use super::*;

fn ordering(order: &ir::MemoryOrder) -> Expr {
    let name = match order {
        ir::MemoryOrder::Relaxed => "Relaxed",
        ir::MemoryOrder::Consume | ir::MemoryOrder::Acquire => "Acquire",
        ir::MemoryOrder::Release => "Release",
        ir::MemoryOrder::AcqRel => "AcqRel",
        ir::MemoryOrder::SeqCst | ir::MemoryOrder::Dynamic(_) => "SeqCst",
    };
    Expr::var(format!("core::sync::atomic::Ordering::{name}").into())
}

fn dynamic_order(order: &ir::MemoryOrder) -> Option<&ir::Value> {
    match order {
        ir::MemoryOrder::Dynamic(value) => Some(value),
        _ => None,
    }
}

fn load_ordering(order: &ir::MemoryOrder) -> Expr {
    match order {
        ir::MemoryOrder::Release => ordering(&ir::MemoryOrder::Relaxed),
        ir::MemoryOrder::AcqRel => ordering(&ir::MemoryOrder::Acquire),
        order => ordering(order),
    }
}

fn call(name: &str, args: Vec<Expr>) -> Expr {
    let takes_raw_pointer = [
        "from_ptr",
        "from_ptr_raw",
        "load_volatile",
        "store_volatile",
    ]
    .iter()
    .any(|suffix| name.ends_with(&format!("::{suffix}")));
    Expr::Call {
        func: Box::new(Expr::var(name.into())),
        args,
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(takes_raw_pointer),
    }
}

fn method(recv: Expr, method: &str, args: Vec<Expr>) -> Expr {
    Expr::MethodCall {
        recv: Box::new(recv),
        method: method.into(),
        args,
        unsafe_: rust::Unsafe(false),
    }
}

fn var(name: &str) -> Expr {
    Expr::var(name.into())
}

fn let_stmt(name: &str, init: Expr) -> Stmt {
    Stmt::local(rust::LocalOrigin::Synthetic, name, false, None, Some(init))
}

fn identity_closure(name: &str) -> Expr {
    Expr::Closure {
        params: vec![name.into()],
        body: Box::new(var(name)),
    }
}

fn literal(expr: &Expr) -> bool {
    match expr {
        Expr::Value(_) | Expr::HexFloat(_) => true,
        Expr::Cast { expr, .. } | Expr::Unary { expr, .. } => literal(expr),
        _ => false,
    }
}

fn block_expr(stmts: Vec<Stmt>, tail: Expr) -> Expr {
    if stmts.is_empty() {
        return tail;
    }
    Expr::Block(Box::new(rust::Block {
        stmts,
        tail: Some(Box::new(tail)),
    }))
}

fn atomic_wrapper(ty: &rust::Type) -> Option<&'static str> {
    Some(match ty {
        rust::Type::Prim(Prim::Bool) => "AtomicBool",
        rust::Type::Prim(Prim::I8) => "AtomicI8",
        rust::Type::Prim(Prim::U8) => "AtomicU8",
        rust::Type::Prim(Prim::I16) => "AtomicI16",
        rust::Type::Prim(Prim::U16) => "AtomicU16",
        rust::Type::Prim(Prim::I32) => "AtomicI32",
        rust::Type::Prim(Prim::U32) => "AtomicU32",
        rust::Type::Prim(Prim::I64) => "AtomicI64",
        rust::Type::Prim(Prim::U64) => "AtomicU64",
        rust::Type::Ptr { .. } => "AtomicPtr",
        _ => return None,
    })
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum AtomicRepr {
    Value,
    Pointer,
    Bits(&'static str),
}

struct AtomicTarget {
    ty: rust::Type,
    atomic_ty: rust::Type,
    repr: AtomicRepr,
    wrapper: String,
}

impl AtomicTarget {
    fn to_atomic(&self, value: Expr) -> Expr {
        match self.repr {
            AtomicRepr::Value => value,
            AtomicRepr::Pointer => Expr::cast(value, self.atomic_ty.clone()),
            AtomicRepr::Bits(_) => method(value, "to_bits", Vec::new()),
        }
    }

    fn to_c(&self, value: Expr) -> Expr {
        match self.repr {
            AtomicRepr::Value => value,
            AtomicRepr::Pointer => Expr::cast(value, self.ty.clone()),
            AtomicRepr::Bits(float) => call(&format!("{float}::from_bits"), vec![value]),
        }
    }
}

struct Exchange<'a> {
    method: &'static str,
    orderings: [Expr; 2],
    dynamic: Vec<&'a ir::Value>,
}

enum Combine {
    Operand,
    Wrapping(&'static str),
    Binary(BinOp),
    Nand,
}

fn update_children(value: &ir::Value) -> Option<Vec<&ir::Value>> {
    Some(match &value.node.value {
        ValueKind::Constant(_)
        | ValueKind::LayoutQuery { .. }
        | ValueKind::OldValue
        | ValueKind::Null => Vec::new(),
        ValueKind::Read {
            place,
            ordering: None,
        } if !place.access.volatile => Vec::new(),
        ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::Copy { operand, .. } => vec![operand],
        ValueKind::Arith { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Logical { left, right, .. } => {
            vec![left, right]
        }
        ValueKind::PointerOffset {
            pointer, amount, ..
        } => vec![pointer, amount],
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => vec![condition, then_value, else_value],
        _ => return None,
    })
}

fn is_old(value: &ir::Value) -> bool {
    matches!(value.node.value, ValueKind::OldValue)
}

fn contains_old(value: &ir::Value) -> bool {
    is_old(value)
        || update_children(value)
            .unwrap_or_default()
            .into_iter()
            .any(contains_old)
}

fn pure_update(value: &ir::Value) -> bool {
    update_children(value).is_some_and(|children| children.into_iter().all(pure_update))
}

fn native_rmw(
    computation: &ir::Value,
    repr: AtomicRepr,
    is_bool: bool,
) -> Option<(&'static str, &ir::Value, Combine)> {
    if !contains_old(computation) {
        return Some(("swap", computation, Combine::Operand));
    }
    if repr != AtomicRepr::Value {
        return None;
    }
    match &computation.node.value {
        ValueKind::Arith {
            op,
            left,
            right,
            semantics,
        } => {
            let commutative = matches!(
                op,
                ir::ArithOp::Add | ir::ArithOp::And | ir::ArithOp::Or | ir::ArithOp::Xor
            );
            let operand = match (is_old(left), is_old(right)) {
                (true, false) if !contains_old(right) => right,
                (false, true) if commutative && !contains_old(left) => left,
                _ => return None,
            };
            let wraps = matches!(
                semantics,
                ir::ArithSema::Integer {
                    overflow: ir::Overflow::Wrap | ir::Overflow::Undefined
                }
            );
            Some(match op {
                ir::ArithOp::Add if wraps && !is_bool => {
                    ("fetch_add", operand, Combine::Wrapping("wrapping_add"))
                }
                ir::ArithOp::Sub if wraps && !is_bool => {
                    ("fetch_sub", operand, Combine::Wrapping("wrapping_sub"))
                }
                ir::ArithOp::And => ("fetch_and", operand, Combine::Binary(BinOp::BitAnd)),
                ir::ArithOp::Or => ("fetch_or", operand, Combine::Binary(BinOp::BitOr)),
                ir::ArithOp::Xor => ("fetch_xor", operand, Combine::Binary(BinOp::BitXor)),
                _ => return None,
            })
        }
        ValueKind::Unary {
            op: ir::UnaryArithOp::Not,
            operand,
            ..
        } => match &operand.node.value {
            ValueKind::Arith {
                op: ir::ArithOp::And,
                left,
                right,
                ..
            } if is_old(left) && !contains_old(right) => Some(("fetch_nand", right, Combine::Nand)),
            _ => None,
        },
        _ => None,
    }
}

impl Tables<'_> {
    #[expect(
        slate::sensitive_wildcard,
        reason = "the types with a native Rust atomic are listed; every other type takes the lock-based path"
    )]
    pub(super) fn atomic_scalar(&self, ty: &ir::Type) -> bool {
        matches!(
            self.resolve_type(ty),
            ir::Type::Bool
                | ir::Type::Pointer { .. }
                | ir::Type::Numeric(ir::NumericType::Integer {
                    width: 8 | 16 | 32 | 64 | 128,
                    ..
                })
        )
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "native atomics and real or complex floats are the atomic globals supported off Linux; any other type stays a barrier there"
    )]
    pub(super) fn atomic_unpadded(&self, ty: &ir::Type) -> bool {
        self.atomic_scalar(ty)
            || matches!(
                self.resolve_type(ty),
                ir::Type::Numeric(ir::NumericType::Float(_)) | ir::Type::Complex(_)
            )
    }

    pub(super) fn atomic_padded_align(&self, ty: &ir::Type) -> Option<u64> {
        if self.module.atomic_layout != ir::options::AtomicLayout::Promote {
            return None;
        }
        let (size, natural) = self.storage_of(ty)?;
        let atomic = self
            .target
            .atomic_storage(slate_ir::target_info::StorageLayout {
                size_bytes: size,
                alignment_bytes: u32::try_from(natural).ok()?,
            });
        let align = u64::from(atomic.alignment_bytes);
        (align > natural && atomic.size_bytes == size.max(1).next_multiple_of(align))
            .then_some(align)
    }

    pub(super) fn atomic_field_align(&self, ty: &ir::Type) -> Option<u64> {
        let mut inner = self.resolve_type(ty);
        while let ir::Type::Array { element, .. } = inner {
            inner = self.resolve_type(element);
        }
        let (size, natural) = self.storage_of(inner)?;
        let layout = slate_ir::target_info::StorageLayout {
            size_bytes: size,
            alignment_bytes: u32::try_from(natural).ok()?,
        };
        let atomic = match self.module.atomic_layout {
            ir::options::AtomicLayout::Promote => self.target.atomic_storage(layout),
            ir::options::AtomicLayout::Unchanged => self.target.gcc_atomic_storage(layout),
            ir::options::AtomicLayout::LockPrefix => return None,
        };
        let align = u64::from(atomic.alignment_bytes);
        (align > natural).then_some(align)
    }

    pub(super) fn atomic_element_stride(&self, ty: &ir::Type) -> Option<u64> {
        let align = self.atomic_padded_align(ty)?;
        let (size, _) = self.storage_of(ty)?;
        Some(size.max(1).next_multiple_of(align))
    }

    pub(super) fn atomic_array_align(&self, ty: &ir::Type, atomic: bool) -> Option<u64> {
        if !atomic {
            return None;
        }
        let ir::Type::Array { element, .. } = self.resolve_type(ty) else {
            return None;
        };
        let mut inner = self.resolve_type(element);
        while let ir::Type::Array { element, .. } = inner {
            inner = self.resolve_type(element);
        }
        self.atomic_padded_align(inner)
    }

    pub(super) fn atomic_array_storage(&self, ty: &ir::Type, atomic: bool) -> Option<(u64, u64)> {
        if !atomic {
            return None;
        }
        let ir::Type::Array { element, length } = self.resolve_type(ty) else {
            return None;
        };
        let (elem_size, elem_align) = match self.resolve_type(element) {
            inner @ ir::Type::Array { .. } => self.atomic_array_storage(inner, true)?,
            elem => {
                let (size, _) = self.storage_of(elem)?;
                let align = self.atomic_padded_align(elem)?;
                (size.max(1).next_multiple_of(align), align)
            }
        };
        let stride = elem_size.max(1).next_multiple_of(elem_align);
        Some((stride.checked_mul(length.unwrap_or(0))?, elem_align))
    }
}

pub(super) fn atomic_wrapper_name(alignment: u64) -> String {
    format!("__SlateAtomic{alignment}")
}

pub(super) fn atomic_wrap(alignment: u64, value: Expr) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var(atomic_wrapper_name(alignment).into())),
        args: vec![value],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_atomic_access(
        &mut self,
        place: &ir::Place,
        atomic: &ir::Atomicity,
        value: Option<Expr>,
    ) -> Result<Expr> {
        let barrier = || {
            Failure::from(Construct::Place {
                ir: place.to_string(),
            })
        };
        if !matches!(atomic.scope, ir::SyncScope::System) {
            return Err(barrier());
        }
        let order = ordering(&atomic.order);
        let mut stmts = Vec::new();
        let value = match dynamic_order(&atomic.order) {
            Some(dynamic) => {
                let value = value.map(|value| self.bind_operand(&mut stmts, value));
                self.evaluate_orders(&mut stmts, &[dynamic])?;
                value
            }
            None => value,
        };
        if matches!(atomic.order, ir::MemoryOrder::AcqRel)
            || (value.is_none() && matches!(atomic.order, ir::MemoryOrder::Release))
            || (value.is_some()
                && matches!(
                    atomic.order,
                    ir::MemoryOrder::Acquire | ir::MemoryOrder::Consume
                ))
        {
            return Err(barrier());
        }
        if !self.tables.atomic_scalar(&place.ty) {
            let target = self.atomic_target(&place.ty)?.ok_or_else(barrier)?;
            let is_store = value.is_some();
            let value = value.map(|value| target.to_atomic(value));
            let access = if place.access.volatile && matches!(target.repr, AtomicRepr::Bits(_)) {
                self.dependencies.atomic_volatile = true;
                let address = Expr::cast(
                    self.lower_address(place, value.is_some())?,
                    rust::Type::Ptr {
                        mutable: true,
                        inner: Box::new(target.atomic_ty.clone()),
                    },
                );
                let ptr = call(&format!("{}::from_ptr_raw", target.wrapper), vec![address]);
                let (method, args) = match value {
                    Some(value) => ("store_volatile", vec![ptr, value, order]),
                    None => ("load_volatile", vec![ptr, order]),
                };
                call(&format!("{}::{method}", target.wrapper), args)
            } else {
                let recv = self.atomic_receiver(place, &target, value.is_some())?;
                match value {
                    Some(value) => method(recv, "store", vec![value, order]),
                    None => method(recv, "load", vec![order]),
                }
            };
            return Ok(block_expr(
                stmts,
                if is_store {
                    access
                } else {
                    target.to_c(access)
                },
            ));
        }
        let ty = self.lower_type(&place.ty)?;
        let atomic_ty = match &ty {
            rust::Type::Ptr { inner, .. } => rust::Type::Ptr {
                mutable: true,
                inner: inner.clone(),
            },
            rust::Type::FnPtr { .. } => rust::Type::Ptr {
                mutable: true,
                inner: Box::new(rust::Type::Prim(Prim::U8)),
            },
            _ => ty.clone(),
        };
        let function_pointer = matches!(ty, rust::Type::FnPtr { .. });
        let is_store = value.is_some();
        let value = value.map(|value| {
            if function_pointer {
                Expr::Transmute {
                    from: ty.clone(),
                    to: atomic_ty.clone(),
                    expr: Box::new(value),
                }
            } else if matches!(ty, rust::Type::Ptr { .. }) {
                Expr::cast(value, atomic_ty.clone())
            } else {
                value
            }
        });
        let address = Expr::cast(
            self.lower_address(place, value.is_some())?,
            rust::Type::Ptr {
                mutable: true,
                inner: Box::new(atomic_ty.clone()),
            },
        );
        let lowered = if matches!(ty, rust::Type::Prim(Prim::I128 | Prim::U128)) {
            if !self.tables.target.triple.contains("linux") {
                return Err(barrier());
            }
            self.dependencies.libatomic = true;
            let address = Expr::cast(
                address,
                rust::Type::Ptr {
                    mutable: true,
                    inner: Box::new(rust::Type::Prim(Prim::U128)),
                },
            );
            let order = Expr::Value(rust::RustValue::I64(match atomic.order {
                ir::MemoryOrder::Relaxed => 0,
                ir::MemoryOrder::Consume | ir::MemoryOrder::Acquire => 2,
                ir::MemoryOrder::Release => 3,
                ir::MemoryOrder::SeqCst | ir::MemoryOrder::Dynamic(_) => 5,
                ir::MemoryOrder::AcqRel => return Err(barrier()),
            }));
            match value {
                Some(value) => call(
                    "__slate_libatomic::__atomic_store_16",
                    vec![
                        address,
                        Expr::cast(value, rust::Type::Prim(Prim::U128)),
                        order,
                    ],
                ),
                None => Expr::cast(
                    call("__slate_libatomic::__atomic_load_16", vec![address, order]),
                    ty.clone(),
                ),
            }
        } else {
            let wrapper = atomic_wrapper(&atomic_ty).ok_or_else(barrier)?;

            if place.access.volatile {
                self.dependencies.atomic_volatile = true;
                let ptr = call(
                    &format!("core::sync::atomic::{wrapper}::from_ptr_raw"),
                    vec![address],
                );
                let (method, args) = match value {
                    Some(value) => ("store_volatile", vec![ptr, value, order]),
                    None => ("load_volatile", vec![ptr, order]),
                };
                call(&format!("core::sync::atomic::{wrapper}::{method}"), args)
            } else {
                let recv = call(
                    &format!("core::sync::atomic::{wrapper}::from_ptr"),
                    vec![address],
                );
                let (method, args) = match value {
                    Some(value) => ("store", vec![value, order]),
                    None => ("load", vec![order]),
                };
                Expr::MethodCall {
                    recv: Box::new(recv),
                    method: method.into(),
                    args,
                    unsafe_: rust::Unsafe(false),
                }
            }
        };
        let lowered = if is_store {
            lowered
        } else if function_pointer {
            Expr::Transmute {
                from: atomic_ty,
                to: ty,
                expr: Box::new(lowered),
            }
        } else if matches!(ty, rust::Type::Ptr { .. }) {
            Expr::cast(lowered, ty)
        } else {
            lowered
        };
        Ok(block_expr(stmts, unsafe_op(lowered)))
    }

    fn atomic_target(&mut self, ty: &ir::Type) -> Result<Option<AtomicTarget>> {
        let lowered = self.lower_type(ty)?;
        let (atomic_ty, repr) = match &lowered {
            rust::Type::Ptr { inner, .. } => (
                rust::Type::Ptr {
                    mutable: true,
                    inner: inner.clone(),
                },
                AtomicRepr::Pointer,
            ),
            rust::Type::Prim(Prim::F32) => (rust::Type::Prim(Prim::U32), AtomicRepr::Bits("f32")),
            rust::Type::Prim(Prim::F64) => (rust::Type::Prim(Prim::U64), AtomicRepr::Bits("f64")),
            _ => (lowered.clone(), AtomicRepr::Value),
        };
        let wrapper = match atomic_wrapper(&atomic_ty) {
            Some(wrapper) => format!("core::sync::atomic::{wrapper}"),
            None if !self.tables.target.triple.contains("linux") => return Ok(None),
            None => {
                self.dependencies.libatomic = true;
                let wrapper = match atomic_ty {
                    rust::Type::Prim(Prim::I128) => "AtomicI128",
                    rust::Type::Prim(Prim::U128) => "AtomicU128",
                    _ => "AtomicGeneric",
                };
                format!("__slate_libatomic::{wrapper}")
            }
        };
        Ok(Some(AtomicTarget {
            ty: lowered,
            atomic_ty,
            repr,
            wrapper,
        }))
    }

    fn atomic_receiver(
        &mut self,
        place: &ir::Place,
        target: &AtomicTarget,
        write: bool,
    ) -> Result<Expr> {
        let address = Expr::cast(
            self.lower_address(place, write)?,
            rust::Type::Ptr {
                mutable: true,
                inner: Box::new(target.atomic_ty.clone()),
            },
        );
        Ok(call(
            &format!("{}::from_ptr", target.wrapper),
            vec![address],
        ))
    }

    fn bind_operand(&mut self, stmts: &mut Vec<Stmt>, expr: Expr) -> Expr {
        if literal(&expr) {
            return expr;
        }
        let name = self.next_temp();
        stmts.push(let_stmt(&name, expr));
        var(&name)
    }

    fn evaluate_orders(&mut self, stmts: &mut Vec<Stmt>, orders: &[&ir::Value]) -> Result<()> {
        for order in orders {
            let lowered = self.lower_value(order)?;
            stmts.push(Stmt::Expr(lowered));
        }
        Ok(())
    }

    fn lower_with_old(&mut self, computation: &ir::Value, old: Expr) -> Result<Expr> {
        let saved = self.old_value.replace(old);
        let lowered = self.lower_value(computation);
        self.old_value = saved;
        lowered
    }

    pub(super) fn lower_atomic_rmw(&mut self, value: &ir::Value) -> Result<Option<Expr>> {
        match &value.node.value {
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: Some(atomic),
            } => self.lower_atomic_update(place, computation, *postfix, atomic),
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
                let mut orders = Vec::new();
                let method = match weak {
                    ir::Weakness::Strong => "compare_exchange",
                    ir::Weakness::Weak => "compare_exchange_weak",
                    ir::Weakness::Dynamic(weak) => {
                        orders.push(&**weak);
                        "compare_exchange"
                    }
                };
                orders.extend(dynamic_order(success));
                orders.extend(dynamic_order(failure));
                if !matches!(sync_scope, ir::SyncScope::System)
                    || matches!(failure, ir::MemoryOrder::Release | ir::MemoryOrder::AcqRel)
                    || (*form != ir::CompareExchangeForm::Old
                        && !matches!(self.tables.resolve_type(&value.ty), ir::Type::Bool))
                {
                    return Ok(None);
                }
                self.lower_compare_exchange(
                    place,
                    expected,
                    desired,
                    Exchange {
                        method,
                        orderings: [ordering(success), ordering(failure)],
                        dynamic: orders,
                    },
                    *form,
                )
            }
            _ => Ok(None),
        }
    }

    fn lower_atomic_update(
        &mut self,
        place: &ir::Place,
        computation: &ir::Value,
        postfix: bool,
        atomic: &ir::Atomicity,
    ) -> Result<Option<Expr>> {
        if !matches!(atomic.scope, ir::SyncScope::System) {
            return Ok(None);
        }
        let order = ordering(&atomic.order);
        let fetch_order = load_ordering(&atomic.order);
        let dynamic = dynamic_order(&atomic.order);
        let Some(target) = self.atomic_target(&place.ty)? else {
            return Ok(None);
        };
        let is_bool = matches!(target.ty, rust::Type::Prim(Prim::Bool));
        let old = self.next_temp();
        if let Some((rmw, operand, combine)) = native_rmw(computation, target.repr, is_bool) {
            let lowered_operand = self.lower_value(operand)?;
            let mut stmts = Vec::new();
            let operand_value = if postfix && dynamic.is_none() {
                lowered_operand
            } else {
                self.bind_operand(&mut stmts, lowered_operand)
            };
            self.evaluate_orders(&mut stmts, dynamic.as_slice())?;
            let recv = self.atomic_receiver(place, &target, true)?;
            let previous = method(
                recv,
                rmw,
                vec![target.to_atomic(operand_value.clone()), order],
            );
            let result = if postfix {
                target.to_c(previous)
            } else {
                match combine {
                    Combine::Operand => {
                        stmts.push(let_stmt(&old, previous));
                        operand_value
                    }
                    Combine::Wrapping(name) => method(previous, name, vec![operand_value]),
                    Combine::Binary(op) => Expr::Binary {
                        op,
                        lhs: Box::new(previous),
                        rhs: Box::new(operand_value),
                    },
                    Combine::Nand => Expr::Unary {
                        op: rust::UnaryOp::Not,
                        expr: Box::new(Expr::Binary {
                            op: BinOp::BitAnd,
                            lhs: Box::new(previous),
                            rhs: Box::new(operand_value),
                        }),
                    },
                }
            };
            return Ok(Some(block_expr(stmts, result)));
        }
        if !pure_update(computation) {
            return Ok(None);
        }
        let mut stmts = Vec::new();
        self.evaluate_orders(&mut stmts, dynamic.as_slice())?;
        let current = self.next_temp();
        let next = self.lower_with_old(computation, target.to_c(var(&current)))?;
        let closure = Expr::Closure {
            params: vec![current.as_str().into()],
            body: Box::new(call("Some", vec![target.to_atomic(next)])),
        };
        let recv = self.atomic_receiver(place, &target, true)?;
        let previous = method(
            method(recv, "fetch_update", vec![order, fetch_order, closure]),
            "unwrap_or_else",
            vec![identity_closure(&current)],
        );
        if postfix {
            return Ok(Some(block_expr(stmts, target.to_c(previous))));
        }
        let result = self.lower_with_old(computation, target.to_c(var(&old)))?;
        stmts.push(let_stmt(&old, previous));
        Ok(Some(block_expr(stmts, result)))
    }

    fn lower_compare_exchange(
        &mut self,
        place: &ir::Place,
        expected: &ir::Value,
        desired: &ir::Value,
        Exchange {
            method: exchange,
            orderings: [success, failure],
            dynamic: orders,
        }: Exchange<'_>,
        form: ir::CompareExchangeForm,
    ) -> Result<Option<Expr>> {
        let Some(target) = self.atomic_target(&place.ty)? else {
            return Ok(None);
        };
        let write_back = form == ir::CompareExchangeForm::WriteBack;
        let bind = write_back || !orders.is_empty();
        let mut stmts = Vec::new();
        let expected = self.lower_value(expected)?;
        let expected = if bind {
            self.bind_operand(&mut stmts, expected)
        } else {
            expected
        };
        let desired = self.lower_value(desired)?;
        let desired = if bind {
            self.bind_operand(&mut stmts, desired)
        } else {
            desired
        };
        self.evaluate_orders(&mut stmts, &orders)?;
        let expected_value = if write_back {
            Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(expected),
            }
        } else {
            expected
        };
        let recv = self.atomic_receiver(place, &target, true)?;
        let exchanged = method(
            recv,
            exchange,
            vec![
                target.to_atomic(expected_value.clone()),
                target.to_atomic(desired),
                success,
                failure,
            ],
        );
        let observed = self.next_temp();
        let tail = match form {
            ir::CompareExchangeForm::Old => target.to_c(method(
                exchanged,
                "unwrap_or_else",
                vec![identity_closure(&observed)],
            )),
            ir::CompareExchangeForm::Success => method(exchanged, "is_ok", Vec::new()),
            ir::CompareExchangeForm::WriteBack => Expr::Match {
                expr: Box::new(exchanged),
                arms: vec![
                    rust::ExprMatchArm {
                        pattern: rust::Pattern::TupleStruct {
                            name: "Ok".into(),
                            fields: vec![rust::Pattern::Wildcard],
                        },
                        value: Expr::Value(rust::RustValue::Bool(true)),
                    },
                    rust::ExprMatchArm {
                        pattern: rust::Pattern::TupleStruct {
                            name: "Err".into(),
                            fields: vec![rust::Pattern::Binding(observed.as_str().into())],
                        },
                        value: Expr::Block(Box::new(rust::Block {
                            stmts: vec![Stmt::Assign {
                                target: expected_value,
                                value: target.to_c(var(&observed)),
                            }],
                            tail: Some(Box::new(Expr::Value(rust::RustValue::Bool(false)))),
                        })),
                    },
                ],
            },
        };
        Ok(Some(block_expr(stmts, tail)))
    }

    pub(super) fn lower_fence(
        &mut self,
        scope: ir::FenceScope,
        atomic: &ir::Atomicity,
    ) -> Result<Option<Expr>> {
        if !matches!(atomic.scope, ir::SyncScope::System) {
            return Ok(None);
        }
        if matches!(atomic.order, ir::MemoryOrder::Relaxed) {
            return Ok(Some(Expr::Block(Box::default())));
        }
        let mut stmts = Vec::new();
        self.evaluate_orders(&mut stmts, dynamic_order(&atomic.order).as_slice())?;
        let fence = call(
            match scope {
                ir::FenceScope::Thread => "core::sync::atomic::fence",
                ir::FenceScope::Signal => "core::sync::atomic::compiler_fence",
            },
            vec![ordering(&atomic.order)],
        );
        Ok(Some(block_expr(stmts, fence)))
    }
}
