use crate::backend::rust_ast::Expr;

fn is_pure_primitive_bit_method(method: &str) -> bool {
    matches!(
        method,
        "reverse_bits"
            | "swap_bytes"
            | "leading_zeros"
            | "trailing_zeros"
            | "count_ones"
            | "rotate_left"
            | "rotate_right"
            | "offset"
            | "wrapping_offset"
            | "add"
            | "sub"
            | "cast"
            | "wrapping_add"
            | "wrapping_sub"
            | "wrapping_mul"
            | "wrapping_neg"
            | "wrapping_shl"
            | "wrapping_shr"
    )
}

fn is_pure_static_ptr_method(method: &str, recv: &Expr) -> bool {
    matches!(method, "as_ptr" | "as_mut_ptr")
        && matches!(recv, Expr::ByteStr(_) | Expr::Str(_) | Expr::CStr(_))
}

#[derive(Default, Clone, Copy)]
pub(super) struct Effects {
    unknown_call: bool,
    method_call: bool,
    macro_expansion: bool,
    volatile_read: bool,
    volatile_write: bool,
    atomic_write: bool,
    memory_write: bool,
}

impl Effects {
    fn union(self, other: Effects) -> Effects {
        Effects {
            unknown_call: self.unknown_call || other.unknown_call,
            method_call: self.method_call || other.method_call,
            macro_expansion: self.macro_expansion || other.macro_expansion,
            volatile_read: self.volatile_read || other.volatile_read,
            volatile_write: self.volatile_write || other.volatile_write,
            atomic_write: self.atomic_write || other.atomic_write,
            memory_write: self.memory_write || other.memory_write,
        }
    }

    pub(super) fn is_side_effect(self) -> bool {
        self.unknown_call
            || self.method_call
            || self.macro_expansion
            || self.volatile_write
            || self.atomic_write
            || self.memory_write
    }

    pub(super) fn is_effectful(self) -> bool {
        self.is_side_effect() || self.volatile_read
    }
}

fn call_effects(expr: &Expr) -> Effects {
    let Expr::Call { func, .. } = expr else {
        return Effects {
            unknown_call: true,
            ..Default::default()
        };
    };
    let Expr::Var { name, .. } = &**func else {
        return Effects {
            unknown_call: true,
            ..Default::default()
        };
    };
    match name.as_str() {
        "core::ptr::read_volatile" => Effects {
            volatile_read: true,
            ..Default::default()
        },
        "core::ptr::write_volatile" => Effects {
            volatile_write: true,
            ..Default::default()
        },
        _ => Effects {
            unknown_call: true,
            ..Default::default()
        },
    }
}

pub(super) fn expr_effects(expr: &Expr) -> Effects {
    match expr {
        Expr::Value(_)
        | Expr::Str(_)
        | Expr::MacroName(_)
        | Expr::MacroType(_)
        | Expr::HexFloat(_)
        | Expr::ByteStr(_)
        | Expr::ConstBlock(_)
        | Expr::CStr(_)
        | Expr::Var { .. }
        | Expr::Path(_)
        | Expr::LayoutQuery { .. }
        | Expr::GenericPath { .. }
        | Expr::Todo(_) => Effects::default(),
        Expr::Unary { expr, .. }
        | Expr::Cast { expr, .. }
        | Expr::Ref { expr, .. }
        | Expr::AddrOf { expr, .. }
        | Expr::Let { expr, .. }
        | Expr::Transmute { expr, .. } => expr_effects(expr),
        Expr::Binary { lhs, rhs, .. }
        | Expr::Range {
            start: lhs,
            end: rhs,
        } => expr_effects(lhs).union(expr_effects(rhs)),
        Expr::Call { func, args, .. } => {
            let mut effects = call_effects(expr).union(expr_effects(func));
            for arg in args {
                effects = effects.union(expr_effects(arg));
            }
            effects
        }
        Expr::MethodCall {
            recv, method, args, ..
        } => {
            let mut effects = expr_effects(recv);
            for arg in args {
                effects = effects.union(expr_effects(arg));
            }
            if !is_pure_primitive_bit_method(method) && !is_pure_static_ptr_method(method, recv) {
                effects.method_call = true;
            }
            effects
        }
        Expr::MethodCallGeneric { recv, args, .. } => {
            let mut effects = expr_effects(recv);
            for arg in args {
                effects = effects.union(expr_effects(arg));
            }
            effects.method_call = true;
            effects
        }
        Expr::Field { base, .. }
        | Expr::TupleField { base, .. }
        | Expr::ArrayPtr { array: base, .. } => expr_effects(base),
        Expr::Index { base, index } => expr_effects(base).union(expr_effects(index)),
        Expr::StructLit { fields, base, .. } => fields
            .iter()
            .map(|(_, value)| value)
            .chain(base.as_deref())
            .fold(Effects::default(), |acc, value| {
                acc.union(expr_effects(value))
            }),
        Expr::TupleStructLit { fields, .. } => {
            fields.iter().fold(Effects::default(), |acc, value| {
                acc.union(expr_effects(value))
            })
        }
        Expr::ArrayLit(elems) | Expr::VecLit(elems) => {
            elems.iter().fold(Effects::default(), |acc, elem| {
                acc.union(expr_effects(elem))
            })
        }
        Expr::ArrayRepeat { elem, .. } | Expr::Closure { body: elem, .. } => expr_effects(elem),
        Expr::VecRepeat { elem, len } => expr_effects(elem).union(expr_effects(len)),
        Expr::Macro { args, .. } => {
            let mut effects = Effects {
                macro_expansion: true,
                ..Default::default()
            };
            for arg in args {
                effects = effects.union(expr_effects(arg));
            }
            effects
        }
        Expr::Match { expr, arms } => arms.iter().fold(expr_effects(expr), |acc, arm| {
            acc.union(expr_effects(&arm.value))
        }),
        Expr::If {
            cond,
            then_expr,
            else_expr,
        } => expr_effects(cond)
            .union(expr_effects(then_expr))
            .union(expr_effects(else_expr)),
        Expr::Block(block) | Expr::Unsafe(block) => {
            if block.stmts.is_empty() {
                block
                    .tail
                    .as_deref()
                    .map_or(Effects::default(), expr_effects)
            } else {
                Effects {
                    unknown_call: true,
                    ..Default::default()
                }
            }
        }
        Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => {
            place.ptr_expr().map_or(Effects::default(), expr_effects)
        }
        Expr::AtomicStore { place, value, .. }
        | Expr::AtomicFetch { place, value, .. }
        | Expr::AtomicSwap { place, value, .. } => {
            let mut effects = Effects {
                atomic_write: true,
                memory_write: true,
                ..Default::default()
            };
            if let Some(ptr) = place.ptr_expr() {
                effects = effects.union(expr_effects(ptr));
            }
            effects.union(expr_effects(value))
        }
        Expr::AtomicNew { value, .. } => expr_effects(value),
        Expr::AtomicCompareExchange {
            place,
            expected,
            desired,
            ..
        } => {
            let mut effects = Effects {
                atomic_write: true,
                memory_write: true,
                ..Default::default()
            };
            if let Some(ptr) = place.ptr_expr() {
                effects = effects.union(expr_effects(ptr));
            }
            effects
                .union(expr_effects(expected))
                .union(expr_effects(desired))
        }
        Expr::AtomicFence { .. } => Effects {
            atomic_write: true,
            ..Default::default()
        },
        Expr::CopyNonoverlapping { src, dst, .. } => Effects {
            memory_write: true,
            ..Default::default()
        }
        .union(expr_effects(src))
        .union(expr_effects(dst)),
        Expr::PtrCopy {
            src, dst, count, ..
        } => Effects {
            memory_write: true,
            ..Default::default()
        }
        .union(expr_effects(src))
        .union(expr_effects(dst))
        .union(expr_effects(count)),
        Expr::WriteBytes { dst, val, count } => Effects {
            memory_write: true,
            ..Default::default()
        }
        .union(expr_effects(dst))
        .union(expr_effects(val))
        .union(expr_effects(count)),
    }
}
