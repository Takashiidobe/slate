use crate::backend::engine::NodeRule;
use crate::backend::engine::arena::{Arena, FunctionOptimizer, NodeId, NodeKind, NodeKindTag};
use crate::backend::rust_ast::Type;

fn position(arena: &Arena, id: NodeId) -> Option<(NodeId, usize, usize)> {
    let parent = arena.parent(id)?;
    arena
        .get(parent)?
        .child_lists()
        .iter()
        .enumerate()
        .find_map(|(list_index, list)| {
            list.iter()
                .position(|&child| child == id)
                .map(|pos| (parent, list_index, pos))
        })
}

fn copy_type(ty: &Type) -> bool {
    match ty {
        Type::Prim(_)
        | Type::LongDouble
        | Type::CLib(_)
        | Type::Ref { .. }
        | Type::Ptr { .. }
        | Type::FnPtr { .. }
        | Type::Unit
        | Type::Never => true,
        Type::Complex(inner) | Type::Array { elem: inner, .. } => copy_type(inner),
        Type::Option(inner) => matches!(**inner, Type::Ref { .. }),
        _ => false,
    }
}

fn final_return(arena: &Arena, id: NodeId) -> bool {
    let Some((parent, list_index, pos)) = position(arena, id) else {
        return false;
    };
    arena.parent(parent).is_none()
        && arena
            .get(parent)
            .and_then(|kind| {
                kind.child_lists()
                    .get(list_index)
                    .map(|list| pos + 1 == list.len())
            })
            .unwrap_or(false)
}

pub(in crate::backend::engine) struct FinalReturnTail;

impl NodeRule for FinalReturnTail {
    fn name(&self) -> &'static str {
        "return_cleanup::tail"
    }

    fn priority(&self) -> u32 {
        90
    }

    fn kinds(&self) -> &'static [NodeKindTag] {
        &[NodeKindTag::Return]
    }

    fn matches(&self, arena: &FunctionOptimizer, id: NodeId) -> bool {
        arena.return_type().is_some_and(copy_type) && final_return(arena, id)
    }

    fn apply(&self, arena: &mut FunctionOptimizer, id: NodeId) -> bool {
        if !self.matches(arena, id) {
            return false;
        }
        let Some(NodeKind::Return(Some(expr))) = arena.get(id) else {
            return false;
        };
        let expr = expr.clone();
        arena.set_kind(id, NodeKind::Expr(expr));
        true
    }
}
