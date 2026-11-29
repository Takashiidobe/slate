use super::fold::integer;
use super::footprint::accessed_binding;
use crate::ir::*;

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub(super) enum EvaluationOrder {
    #[default]
    Clang,
    Gcc {
        arguments_reversed: bool,
    },
    Msvc {
        pointer_width: u32,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Operator {
    Arith(ArithOp),
    Compare,
}

impl EvaluationOrder {
    pub(super) fn arguments_reversed(self) -> bool {
        matches!(
            self,
            Self::Gcc {
                arguments_reversed: true
            }
        )
    }

    pub(super) fn right_first(self, operator: Operator, left: &Value, right: &Value) -> bool {
        match self {
            Self::Clang => false,
            Self::Gcc { .. } => gcc_right_first(operator, left, right),
            Self::Msvc { pointer_width } => {
                is_load(same_mode_operand(left))
                    || operator == Operator::Arith(ArithOp::Add)
                        && matches!(
                            left.ty,
                            Type::Numeric(NumericType::Integer { width, .. })
                                if width == 32 || width == pointer_width
                        )
                        && address_scale(left, pointer_width).is_some()
            }
        }
    }

    pub(super) fn assigned_after_place(self, value: &Value) -> bool {
        let value = same_mode_operand(value);
        match self {
            Self::Clang => false,
            Self::Gcc { .. } => {
                is_load(value) || matches!(value.node.value, ValueKind::Call { .. })
            }
            Self::Msvc { .. } => is_load(value),
        }
    }

    pub(super) fn compound_reads_operand_first(self) -> bool {
        matches!(self, Self::Clang)
    }

    pub(super) fn compound_place_first(self) -> bool {
        matches!(self, Self::Msvc { .. })
    }
}

fn address_scale(value: &Value, pointer_width: u32) -> Option<u32> {
    let value = same_mode_operand(value);
    match &value.node.value {
        ValueKind::Read {
            place,
            ordering: None,
        } if !place.access.volatile && accessed_binding(place).is_some() => Some(1),
        ValueKind::Arith {
            op: ArithOp::Add,
            left,
            right,
            ..
        } if is_constant(left) => address_scale(right, pointer_width),
        ValueKind::Arith {
            op: ArithOp::Add | ArithOp::Sub,
            left,
            right,
            ..
        } if is_constant(right) => address_scale(left, pointer_width),
        ValueKind::Arith {
            op: op @ (ArithOp::Mul | ArithOp::Shl),
            left,
            right,
            ..
        } => {
            let (base, amount) = match integer(right) {
                Some(amount) => (left, amount),
                None if *op == ArithOp::Mul => (right, integer(left)?),
                None => return None,
            };
            let amount = u32::try_from(amount).ok()?;
            let factor = match op {
                ArithOp::Shl => 1_u32.checked_shl(amount)?,
                _ => amount,
            };
            let inner = address_scale(base, pointer_width)?;
            let scale = inner.checked_mul(factor)?;
            let chained = inner > 1 && factor > 1;
            (matches!(scale, 1 | 2 | 4 | 8) && !(chained && pointer_width == 32)).then_some(scale)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "an x86 address holds only a named variable, a scale and a constant"
        )]
        _ => None,
    }
}

fn same_mode(left: &Type, right: &Type) -> bool {
    match (left, right) {
        (
            Type::Numeric(NumericType::Integer { width: left, .. }),
            Type::Numeric(NumericType::Integer { width: right, .. }),
        ) => left == right,
        (Type::Pointer { .. }, Type::Pointer { .. }) => true,
        _ => left == right,
    }
}

pub(super) fn same_mode_operand(value: &Value) -> &Value {
    match &value.node.value {
        ValueKind::Copy { operand, .. } => same_mode_operand(operand),
        ValueKind::Convert { operand, .. } if same_mode(&value.ty, &operand.ty) => {
            same_mode_operand(operand)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only copies and conversions wrap an operand without changing its mode"
        )]
        _ => value,
    }
}

fn is_load(value: &Value) -> bool {
    matches!(value.node.value, ValueKind::Read { ordering: None, .. })
}

fn is_constant(value: &Value) -> bool {
    integer(value).is_some()
        || matches!(
            same_mode_operand(value).node.value,
            ValueKind::Constant(_) | ValueKind::Null
        )
}

fn gcc_right_first(operator: Operator, left: &Value, right: &Value) -> bool {
    match operator {
        Operator::Compare => match (widened(left), widened(right)) {
            (Some(left), Some(right)) if same_mode(&left.ty, &right.ty) => gcc_swaps(left, right),
            _ => gcc_swaps(left, right),
        },
        Operator::Arith(ArithOp::Add) if negated(left) && !negated(right) => true,
        Operator::Arith(op @ (ArithOp::Add | ArithOp::Mul)) => {
            gcc_swaps(without_constant(op, left), without_constant(op, right))
        }
        Operator::Arith(ArithOp::And | ArithOp::Or | ArithOp::Xor) => gcc_swaps(left, right),
        Operator::Arith(_) => false,
    }
}

fn gcc_swaps(left: &Value, right: &Value) -> bool {
    let rank = |value: &Value| {
        let value = same_mode_operand(value);
        match &value.node.value {
            ValueKind::AddressOf(_) | ValueKind::ArrayDecay { .. } => 2,
            ValueKind::Read { place, .. } if matches!(place.kind, PlaceKind::Binding(_)) => 1,
            _ => 0,
        }
    };
    !is_constant(right) && rank(left) > rank(right)
}

fn negated(value: &Value) -> bool {
    matches!(
        same_mode_operand(value).node.value,
        ValueKind::Unary {
            op: UnaryArithOp::Neg,
            ..
        }
    )
}

fn widened(value: &Value) -> Option<&Value> {
    match &value.node.value {
        ValueKind::Convert {
            kind: ConversionKind::Widen,
            operand,
            ..
        } => Some(operand),
        _ => None,
    }
}

fn without_constant(operator: ArithOp, value: &Value) -> &Value {
    let ValueKind::Arith {
        op,
        left,
        right,
        semantics,
    } = &value.node.value
    else {
        return value;
    };
    let regroups = match operator {
        ArithOp::Mul => {
            *op == ArithOp::Mul && matches!(value.ty, Type::Numeric(NumericType::Integer { .. }))
        }
        _ => {
            *op == operator
                && matches!(
                    semantics,
                    ArithSema::Integer {
                        overflow: Overflow::Wrap
                    }
                )
        }
    };
    match (regroups, is_constant(left), is_constant(right)) {
        (true, true, false) => without_constant(operator, right),
        (true, false, true) => without_constant(operator, left),
        _ => value,
    }
}
