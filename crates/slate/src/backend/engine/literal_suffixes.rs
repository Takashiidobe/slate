use super::walk;
use crate::backend::rust_ast::{
    BinOp, Block, CastOrigin, Expr, ImplItem, IntRadix, Item, Prim, RustValue, Stmt, Type, UnaryOp,
};

fn bounds(prim: Prim) -> Option<(i128, i128)> {
    Some(match prim {
        Prim::I8 => (i8::MIN.into(), i8::MAX.into()),
        Prim::I16 => (i16::MIN.into(), i16::MAX.into()),
        Prim::I32 | Prim::Isize => (i32::MIN.into(), i32::MAX.into()),
        Prim::I64 => (i64::MIN.into(), i64::MAX.into()),
        Prim::I128 => (i128::MIN, i128::MAX),
        Prim::U8 => (0, u8::MAX.into()),
        Prim::U16 => (0, u16::MAX.into()),
        Prim::U32 | Prim::Usize => (0, u32::MAX.into()),
        Prim::U64 => (0, u64::MAX.into()),
        Prim::U128 => (0, i128::MAX),
        Prim::Named(_) => return bounds(prim.resolved()),
        _ => return None,
    })
}

fn fits(value: i128, ty: &Type) -> bool {
    matches!(ty, Type::Prim(prim) if bounds(*prim).is_some_and(|(lo, hi)| (lo..=hi).contains(&value)))
}

fn literal_value(expr: &Expr) -> Option<i128> {
    match expr {
        Expr::Value(RustValue::I64(n)) => Some((*n).into()),
        Expr::Value(RustValue::I128(n)) => Some(*n),
        Expr::Value(RustValue::U128(n) | RustValue::Radix(n, _)) => i128::try_from(*n).ok(),
        Expr::Value(RustValue::Usize(n)) => i128::try_from(*n).ok(),
        _ => None,
    }
}

fn radix(expr: &Expr) -> Option<IntRadix> {
    match expr {
        Expr::Cast { expr, .. }
        | Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => radix(expr),
        Expr::Value(RustValue::Radix(_, radix)) => Some(*radix),
        _ => None,
    }
}

fn eval(expr: &Expr) -> Option<i128> {
    match expr {
        Expr::Cast { expr, ty, .. } => eval(expr).filter(|&value| fits(value, ty)),
        Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => eval(expr)?.checked_neg(),
        other => literal_value(other),
    }
}

fn literal_type(expr: &Expr) -> Option<&Type> {
    match expr {
        Expr::Cast { ty, .. } => Some(ty),
        Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => literal_type(expr),
        _ => None,
    }
}

fn typed_literal(expr: &Expr) -> Option<i128> {
    match expr {
        Expr::Cast {
            expr: inner, ty, ..
        } if is_bare(inner) => eval(inner).filter(|&value| fits(value, ty)),
        Expr::Unary {
            op: UnaryOp::Neg,
            expr: inner,
        } => {
            let value = typed_literal(inner)?.checked_neg()?;
            literal_type(inner)
                .is_some_and(|ty| fits(value, ty))
                .then_some(value)
        }
        _ => None,
    }
}

pub(crate) fn untyped_literal(expr: Expr, ty: &Type) -> Expr {
    match typed_literal(&expr) {
        Some(value) if fits(value, ty) => literal(value, &expr),
        _ => expr,
    }
}

pub(crate) fn cast_integer(expr: Expr, ty: Type) -> Expr {
    match Expr::cast(expr, ty) {
        Expr::Cast {
            expr,
            ty,
            origin,
            spelling,
        } => Expr::Cast {
            expr: Box::new(untyped_literal(*expr, &ty)),
            ty,
            origin,
            spelling,
        },
        expr => expr,
    }
}

pub(crate) fn fit_literal(expr: Expr, ty: &Type) -> Expr {
    match eval(&expr) {
        Some(value) if fits(value, ty) => literal(value, &expr),
        _ => expr,
    }
}

fn is_bare(expr: &Expr) -> bool {
    match expr {
        Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => literal_value(expr).is_some(),
        other => literal_value(other).is_some(),
    }
}

fn literal(value: i128, source: &Expr) -> Expr {
    let magnitude = value.unsigned_abs();
    let magnitude = Expr::Value(match (radix(source), i64::try_from(magnitude)) {
        (Some(radix), _) => RustValue::Radix(magnitude, radix),
        (None, Ok(small)) => RustValue::I64(small),
        (None, Err(_)) => RustValue::U128(magnitude),
    });
    if value < 0 {
        Expr::Unary {
            op: UnaryOp::Neg,
            expr: Box::new(magnitude),
        }
    } else {
        magnitude
    }
}

fn fixed(expr: &Expr) -> bool {
    match expr {
        Expr::Call { func, .. } => !matches!(func.as_ref(), Expr::Var { name, .. } if matches!(
            name.as_str(),
            "core::mem::zeroed"
                | "core::mem::MaybeUninit::zeroed"
                | "core::mem::MaybeUninit::uninit"
        )),
        Expr::MethodCall { recv, .. } => fixed(recv) || typed_literal(recv).is_some(),
        Expr::Cast { ty, .. } => !matches!(ty, Type::Custom(_)) && typed_literal(expr).is_none(),
        Expr::Binary { op, lhs, rhs } if arithmetic(*op) => fixed(lhs) || fixed(rhs),
        Expr::Binary {
            op: BinOp::Shl | BinOp::Shr,
            lhs,
            ..
        } => fixed(lhs) || typed_literal(lhs).is_some(),
        Expr::Unary {
            op: UnaryOp::Neg | UnaryOp::Not,
            expr,
        } => fixed(expr),
        Expr::If {
            then_expr,
            else_expr,
            ..
        } => fixed(then_expr) || fixed(else_expr),
        Expr::Block(block) | Expr::Unsafe(block) => block.tail.as_deref().is_some_and(fixed),
        Expr::Unary {
            op: UnaryOp::Deref(_),
            ..
        }
        | Expr::Var { .. }
        | Expr::Path(_)
        | Expr::Field { .. }
        | Expr::TupleField { .. }
        | Expr::Index { .. }
        | Expr::MethodCallGeneric { .. }
        | Expr::Macro { .. }
        | Expr::AtomicLoad { .. }
        | Expr::AtomicFetch { .. }
        | Expr::AtomicSwap { .. }
        | Expr::LayoutQuery { .. } => true,
        _ => false,
    }
}

fn arithmetic(op: BinOp) -> bool {
    matches!(
        op,
        BinOp::Add
            | BinOp::Sub
            | BinOp::Mul
            | BinOp::Div
            | BinOp::Rem
            | BinOp::BitAnd
            | BinOp::BitOr
            | BinOp::BitXor
    )
}

fn comparison(op: BinOp) -> bool {
    matches!(
        op,
        BinOp::Eq | BinOp::Ne | BinOp::Lt | BinOp::Le | BinOp::Gt | BinOp::Ge
    )
}

fn self_typed_method(method: &str) -> bool {
    matches!(method, "wrapping_add" | "wrapping_sub" | "wrapping_mul")
}

fn rewrite(expr: &mut Expr, typed: bool) {
    if typed && let Some(value) = typed_literal(expr) {
        *expr = literal(value, expr);
        return;
    }
    match expr {
        Expr::Binary { op, lhs, rhs } if arithmetic(*op) || comparison(*op) => {
            let both = typed && arithmetic(*op);
            let lhs_typed = both || fixed(rhs);
            let rhs_typed = both || fixed(lhs);
            rewrite(lhs, lhs_typed);
            rewrite(rhs, rhs_typed);
        }
        Expr::Range { start, end } => {
            let start_typed = fixed(end);
            let end_typed = fixed(start);
            rewrite(start, start_typed);
            rewrite(end, end_typed);
        }
        Expr::Unary {
            op: UnaryOp::Neg | UnaryOp::Not,
            expr,
        } => rewrite(expr, typed),
        Expr::If {
            cond,
            then_expr,
            else_expr,
        } => {
            rewrite(cond, false);
            rewrite(then_expr, typed);
            rewrite(else_expr, typed);
        }
        Expr::Block(block) if block.stmts.is_empty() => {
            if let Some(tail) = block.tail.as_deref_mut() {
                rewrite(tail, typed);
            }
        }
        Expr::StructLit { fields, base, .. } => {
            for (_, value) in fields {
                rewrite(value, true);
            }
            if let Some(base) = base {
                rewrite(base, false);
            }
        }
        Expr::ArrayLit(elems) => {
            for elem in elems {
                rewrite(elem, typed);
            }
        }
        Expr::MethodCall {
            recv, method, args, ..
        } if self_typed_method(method.as_str()) => {
            let args_typed = fixed(recv);
            rewrite(recv, false);
            for arg in args {
                rewrite(arg, args_typed);
            }
        }
        other => {
            for child in walk::child_exprs_mut(other) {
                rewrite(child, false);
            }
        }
    }
}

fn rewrite_own(stmt: &mut Stmt, returns_typed: bool) {
    match stmt {
        Stmt::Let {
            ty,
            init: Some(init),
            ..
        } => rewrite(init, ty.is_some()),
        Stmt::Assign { target, value } => {
            rewrite(target, false);
            rewrite(value, true);
        }
        Stmt::CompoundAssign { target, op, value } => {
            rewrite(target, false);
            rewrite(value, !matches!(op, BinOp::Shl | BinOp::Shr));
        }
        Stmt::Return(Some(expr)) => rewrite(expr, returns_typed),
        Stmt::LetIf {
            ty,
            cond,
            then_value,
            else_value,
            ..
        } => {
            let typed = ty.is_some();
            rewrite(cond, false);
            rewrite(then_value, typed);
            rewrite(else_value, typed);
        }
        Stmt::While { cond, body, .. } => {
            rewrite(cond, false);
            rewrite_tail(body);
        }
        Stmt::Unsafe { body } | Stmt::Block(body) => rewrite_tail(body),
        Stmt::Expr(expr)
        | Stmt::If { cond: expr, .. }
        | Stmt::For { iter: expr, .. }
        | Stmt::Match { expr, .. } => rewrite(expr, false),
        Stmt::Let { init: None, .. }
        | Stmt::Return(None)
        | Stmt::LetElse { .. }
        | Stmt::InlineAsm(_)
        | Stmt::Comment(_)
        | Stmt::Loop { .. }
        | Stmt::Scope { .. }
        | Stmt::LabeledBlock { .. }
        | Stmt::Break(_)
        | Stmt::Continue(_)
        | Stmt::Cfg { .. } => {}
    }
}

fn rewrite_tail(block: &mut Block) {
    if let Some(tail) = block.tail.as_deref_mut() {
        rewrite(tail, false);
    }
}

fn drop_in_body(body: &mut [Stmt], returns_typed: bool) {
    for stmt in body {
        rewrite_own(stmt, returns_typed);
        for nested in stmt.child_bodies_mut() {
            drop_in_body(nested, returns_typed);
        }
    }
}

fn bare_static(expr: &mut Expr, ty: &Type) {
    match (expr, ty) {
        (Expr::ArrayLit(elems), Type::Array { elem, .. }) => {
            for item in elems {
                bare_static(item, elem);
            }
        }
        (expr, Type::Prim(_)) => {
            if literal_type(expr) == Some(ty)
                && let Some(value) = typed_literal(expr)
            {
                *expr = literal(value, expr);
            }
        }
        _ => {}
    }
}

fn untype_implicit(expr: &mut Expr) {
    for child in walk::child_exprs_mut(expr) {
        untype_implicit(child);
    }
    if let Expr::Cast {
        expr: inner,
        ty,
        origin: CastOrigin::Implicit { .. },
        ..
    } = expr
    {
        let value = std::mem::replace(&mut **inner, Expr::Todo(String::new()));
        **inner = untyped_literal(value, ty);
    }
}

pub(crate) fn untype_implicit_in_stmts(body: &mut [Stmt]) {
    let mut exprs = Vec::new();
    for stmt in body {
        walk::stmt_exprs_mut(stmt, &mut exprs);
    }
    for expr in exprs {
        untype_implicit(expr);
    }
}

pub(super) fn drop_suffixes(items: &mut [Item]) {
    for item in items {
        match item {
            Item::Fn(func) => {
                untype_implicit_in_stmts(&mut func.body);
                drop_in_body(&mut func.body, func.ret.is_some());
            }
            Item::MacroRules { body, .. } => {
                untype_implicit_in_stmts(body);
                drop_in_body(body, false);
            }
            Item::Static { ty, init, .. } | Item::Const { ty, init, .. } => {
                untype_implicit(init);
                bare_static(init, ty);
            }
            Item::InlineMod { items, .. } => drop_suffixes(items),
            Item::Impl(impl_block) => {
                for impl_item in &mut impl_block.items {
                    if let ImplItem::Method(method) = impl_item
                        && let Expr::Block(block) = &mut method.body
                    {
                        untype_implicit_in_stmts(&mut block.stmts);
                        drop_in_body(&mut block.stmts, method.ret.is_some());
                    }
                }
            }
            _ => {}
        }
    }
}
