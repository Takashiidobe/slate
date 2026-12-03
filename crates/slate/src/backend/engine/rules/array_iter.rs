use super::mutation::invariant_within;
use super::walk::subtree_ids;
use crate::backend::engine::NodeRule;
use crate::backend::engine::arena::{Arena, FunctionOptimizer, NodeId, NodeKind, NodeKindTag};
use crate::backend::rust_ast::{Expr, Ident, RustValue, Type, UnaryOp, Unsafe};

fn int_value(expr: &Expr) -> Option<i128> {
    match expr {
        Expr::Value(RustValue::I64(n)) => Some(*n as i128),
        Expr::Value(RustValue::I128(n)) => Some(*n),
        Expr::Value(RustValue::TypedInt(n, _)) => Some(*n),
        Expr::Value(RustValue::Usize(n)) => i128::try_from(*n).ok(),
        Expr::Value(RustValue::U128(n) | RustValue::Radix(n, _) | RustValue::TypedUInt(n, _)) => {
            i128::try_from(*n).ok()
        }
        Expr::Value(RustValue::Byte(byte)) => Some(i128::from(*byte)),
        Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => match **expr {
            Expr::Value(RustValue::Radix(n, _)) => i128::try_from(n).ok().map(|n| -n),
            _ => None,
        },
        Expr::Cast { expr, .. } => int_value(expr),
        _ => None,
    }
}

fn is_var(expr: &Expr, name: Ident) -> bool {
    matches!(expr, Expr::Var { name: v, .. } if *v == name)
}

fn is_ind_var_chain(expr: &Expr, ind_var: Ident) -> bool {
    match expr {
        Expr::Cast { expr, .. } => is_ind_var_chain(expr, ind_var),
        other => is_var(other, ind_var),
    }
}

fn array_var(base: &Expr) -> Option<Ident> {
    match base {
        Expr::Var { name: arr, .. } => Some(*arr),
        Expr::TupleField { base, index: 0 } => match base.as_ref() {
            Expr::Var { name: arr, .. } => Some(*arr),
            _ => None,
        },
        _ => None,
    }
}

fn slate_aligned(ty: &Type) -> Option<&Type> {
    match ty {
        Type::Generic { name, args } if crate::backend::rust_ast::is_storage_wrapper(name) => {
            match &args[..] {
                [inner] => Some(inner),
                _ => None,
            }
        }
        _ => None,
    }
}

fn array_base(arena: &FunctionOptimizer, arr: Ident) -> Expr {
    if arena.var_type(arr).and_then(slate_aligned).is_some() {
        Expr::TupleField {
            base: Box::new(Expr::var(arr)),
            index: 0,
        }
    } else {
        Expr::var(arr)
    }
}

fn direct_index_match(expr: &Expr, ind_var: Ident) -> Option<Ident> {
    match expr {
        Expr::Index { base, index } if is_ind_var_chain(index, ind_var) => array_var(base),
        _ => None,
    }
}

fn index_search_children(expr: &Expr) -> Vec<&Expr> {
    match expr {
        Expr::Binary { lhs, rhs, .. } => vec![lhs, rhs],
        Expr::Unary { expr, .. } | Expr::Cast { expr, .. } | Expr::Transmute { expr, .. } => {
            vec![expr]
        }
        Expr::Call { func, args, .. } => {
            let mut out = vec![func.as_ref()];
            out.extend(args.iter());
            out
        }
        Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
            let mut out = vec![recv.as_ref()];
            out.extend(args.iter());
            out
        }
        Expr::Field { base, .. } | Expr::TupleField { base, .. } => vec![base],
        Expr::Index { base, index } => vec![base, index],
        _ => Vec::new(),
    }
}

fn index_search_children_mut(expr: &mut Expr) -> Vec<&mut Expr> {
    match expr {
        Expr::Binary { lhs, rhs, .. } => vec![lhs, rhs],
        Expr::Unary { expr, .. } | Expr::Cast { expr, .. } | Expr::Transmute { expr, .. } => {
            vec![expr]
        }
        Expr::Call { func, args, .. } => {
            let mut out = vec![func.as_mut()];
            out.extend(args.iter_mut());
            out
        }
        Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
            let mut out = vec![recv.as_mut()];
            out.extend(args.iter_mut());
            out
        }
        Expr::Field { base, .. } | Expr::TupleField { base, .. } => vec![base],
        Expr::Index { base, index } => vec![base, index],
        _ => Vec::new(),
    }
}

fn array_index_target(expr: &Expr, ind_var: Ident) -> Option<Ident> {
    direct_index_match(expr, ind_var).or_else(|| {
        index_search_children(expr)
            .into_iter()
            .find_map(|child| array_index_target(child, ind_var))
    })
}

fn count_var(arena: &Arena, id: NodeId, name: Ident) -> usize {
    let own = arena.reads(id).iter().filter(|&&v| v == name).count();
    let Some(kind) = arena.get(id) else {
        return own;
    };
    own + kind
        .child_lists()
        .into_iter()
        .flatten()
        .map(|&child| count_var(arena, child, name))
        .sum::<usize>()
}

fn array_len(arena: &FunctionOptimizer, name: Ident) -> Option<u64> {
    let ty = arena.var_type(name)?;
    match slate_aligned(ty).unwrap_or(ty).peel_aligned() {
        Type::Array { elem, len } if matches!(elem.as_ref(), Type::Prim(_)) => Some(*len),
        _ => None,
    }
}

fn replace_index_use(expr: &mut Expr, arr: Ident, ind_var: Ident) -> bool {
    if direct_index_match(expr, ind_var) == Some(arr) {
        *expr = Expr::var(ind_var);
        return true;
    }
    index_search_children_mut(expr)
        .into_iter()
        .any(|child| replace_index_use(child, arr, ind_var))
}

fn replace_index_use_stmt(arena: &mut Arena, id: NodeId, arr: Ident, ind_var: Ident) -> bool {
    let Some(kind) = arena.get_mut(id) else {
        return false;
    };
    let replaced = match kind {
        NodeKind::Let { init: Some(e), .. } => replace_index_use(e, arr, ind_var),
        NodeKind::Assign { target, value } | NodeKind::CompoundAssign { target, value, .. } => {
            replace_index_use(target, arr, ind_var) || replace_index_use(value, arr, ind_var)
        }
        NodeKind::Expr(e) => replace_index_use(e, arr, ind_var),
        NodeKind::Return(Some(e)) => replace_index_use(e, arr, ind_var),
        NodeKind::If { cond, .. } => replace_index_use(cond, arr, ind_var),
        NodeKind::Match { expr, .. } => replace_index_use(expr, arr, ind_var),
        NodeKind::For { iter, .. } => replace_index_use(iter, arr, ind_var),
        _ => false,
    };
    if replaced {
        arena.touch(id);
        return true;
    }
    let children: Vec<NodeId> = arena
        .get(id)
        .map(|kind| kind.child_lists().into_iter().flatten().copied().collect())
        .unwrap_or_default();
    children
        .into_iter()
        .any(|child| replace_index_use_stmt(arena, child, arr, ind_var))
}

fn find_target(
    arena: &FunctionOptimizer,
    ind_var: Ident,
    start: &Expr,
    end: &Expr,
    body: &[NodeId],
) -> Option<Ident> {
    if int_value(start) != Some(0) {
        return None;
    }
    let end_value = int_value(end)?;

    let mut arr = None;
    for &id in body {
        let Some(kind) = arena.get(id) else { continue };
        let found = match kind {
            NodeKind::Let { init: Some(e), .. } => array_index_target(e, ind_var),
            NodeKind::Assign { target, value } | NodeKind::CompoundAssign { target, value, .. } => {
                if array_index_target(target, ind_var).is_some() {
                    return None;
                }
                array_index_target(value, ind_var)
            }
            NodeKind::Expr(e) => array_index_target(e, ind_var),
            NodeKind::Return(Some(e)) => array_index_target(e, ind_var),
            NodeKind::If { cond, .. } => array_index_target(cond, ind_var),
            NodeKind::Match { expr, .. } => array_index_target(expr, ind_var),
            _ => None,
        };
        if let Some(found) = found {
            if arr.is_some() && arr != Some(found) {
                return None;
            }
            arr = Some(found);
        }
    }
    let arr = arr?;
    if array_len(arena, arr)? != end_value as u64 {
        return None;
    }

    let ind_var_uses: usize = body.iter().map(|&id| count_var(arena, id, ind_var)).sum();
    if ind_var_uses != 1 {
        return None;
    }
    let arr_uses: usize = body.iter().map(|&id| count_var(arena, id, arr)).sum();
    if arr_uses != 1 {
        return None;
    }
    let mut region = Vec::new();
    for &id in body {
        subtree_ids(arena, id, &mut region);
    }
    if !invariant_within(arena, arr, &region) {
        return None;
    }

    Some(arr)
}

pub(in crate::backend::engine) struct ForArrayIterRecover;

impl NodeRule for ForArrayIterRecover {
    fn name(&self) -> &'static str {
        "array_iter::recover"
    }

    fn priority(&self) -> u32 {
        14
    }

    fn kinds(&self) -> &'static [NodeKindTag] {
        &[NodeKindTag::For]
    }

    fn matches(&self, arena: &FunctionOptimizer, id: NodeId) -> bool {
        let Some(NodeKind::For {
            pat, iter, body, ..
        }) = arena.get(id)
        else {
            return false;
        };
        let Expr::Range { start, end } = iter else {
            return false;
        };
        find_target(arena, *pat, start, end, body).is_some()
    }

    fn apply(&self, arena: &mut FunctionOptimizer, id: NodeId) -> bool {
        let Some(NodeKind::For {
            pat, iter, body, ..
        }) = arena.get(id)
        else {
            return false;
        };
        let Expr::Range { start, end } = iter else {
            return false;
        };
        let ind_var = *pat;
        let Some(arr) = find_target(arena, ind_var, start, end, body) else {
            return false;
        };
        let body = body.clone();
        let base = array_base(arena, arr);

        if !body
            .iter()
            .any(|&stmt| replace_index_use_stmt(arena, stmt, arr, ind_var))
        {
            return false;
        }

        let Some(NodeKind::For { iter, .. }) = arena.get_mut(id) else {
            return false;
        };
        *iter = Expr::MethodCall {
            recv: Box::new(Expr::MethodCall {
                recv: Box::new(base),
                method: "iter".to_string(),
                args: Vec::new(),
                unsafe_: Unsafe(false),
            }),
            method: "copied".to_string(),
            args: Vec::new(),
            unsafe_: Unsafe(false),
        };
        arena.touch(id);
        true
    }
}
