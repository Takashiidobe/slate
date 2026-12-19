use super::builtins::{Expansion, Reduction};
use super::ctype::QualType;
use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::operand::Operand;
use crate::ast::Span;
use crate::diagnostics::Warning;
use crate::ir::*;

pub(super) type LoweredCall = (QualType, Type, Vec<Value>);

impl Lowerer {
    pub(super) fn expand_builtin(
        &mut self,
        e: &Span<()>,
        expansion: Expansion,
        signature: QualType,
        (returned, ty, arguments): LoweredCall,
    ) -> Result<Result<Operand, LoweredCall>, ResolveError> {
        let result_type = self.types.ir_type(returned);
        let kind = match expansion {
            Expansion::Overflow(op) => {
                let [left, right, pointer]: [Value; 3] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("overflow builtin argument count"))?;
                let Type::Pointer {
                    pointee, space: _, ..
                } = &pointer.ty
                else {
                    return Err(ResolveError::Internal("overflow builtin result pointer"));
                };
                ValueKind::Overflow {
                    op,
                    left: Box::new(left),
                    right: Box::new(right),
                    result: OverflowResult::Store(Place::new(
                        *pointee.clone(),
                        PlaceKind::Deref(Box::new(pointer)),
                        Access::default(),
                    )),
                }
            }
            Expansion::Reduce(reduction) => {
                let element = arguments
                    .first()
                    .and_then(|vector| lanewise_element(&vector.ty))
                    .ok_or(ResolveError::Internal("vector reduction operand"))?;
                intrinsic(reduction_intrinsic(reduction, element), arguments)
            }
            Expansion::Intrinsic(name) => intrinsic(name, arguments),
            Expansion::Identity => {
                let value = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("identity builtin operand"))?;
                return Ok(Ok(Operand { c: returned, value }));
            }
            Expansion::Unhardened => {
                self.warn(
                    Warning::SpeculationBarrier,
                    "speculation barrier is not emitted; __builtin_speculation_safe_value returns its argument unhardened",
                    e,
                );
                let mut arguments = arguments.into_iter();
                let value = arguments
                    .next()
                    .ok_or(ResolveError::Internal("speculation-safe value operand"))?;
                let value = match arguments.next() {
                    Some(failval) if super::effects::has_effects(&failval) => Value {
                        ty: result_type,
                        node: e.derive(ValueKind::Sequence {
                            left: Box::new(failval),
                            right: Box::new(value),
                        }),
                    },
                    _ => value,
                };
                return Ok(Ok(Operand { c: returned, value }));
            }
            Expansion::NeonSplat { quad } => {
                return self.expand_neon_splat(e, quad, (returned, ty, arguments));
            }
            Expansion::NeonBFloatMultiply(name) => {
                return self.expand_neon_bfloat_multiply(e, name, (returned, ty, arguments));
            }
            Expansion::Zero | Expansion::XopRotate | Expansion::XopCompare { .. } => {
                return self.expand_x86_vector(e, expansion, signature, (returned, ty, arguments));
            }
            Expansion::Ms {
                intrinsic,
                ordering,
            } => {
                let parameters = self
                    .types
                    .ctypes
                    .function_parts(signature)
                    .map(|(_, params, _, _)| params.to_vec())
                    .unwrap_or_default();
                let operands = parameters
                    .into_iter()
                    .zip(arguments)
                    .map(|(c, value)| Operand { c, value })
                    .collect();
                let value = self.ms_intrinsic(e, intrinsic, ordering, operands)?;
                return Ok(Ok(Operand {
                    c: returned,
                    value: value.value,
                }));
            }
            Expansion::Popcount => intrinsic("llvm.ctpop", arguments),
            Expansion::Fma => intrinsic("llvm.fma", arguments),
            Expansion::Max | Expansion::Min => {
                let element = lanewise_element(&result_type)
                    .ok_or(ResolveError::Internal("elementwise operand"))?;
                let name = match (expansion == Expansion::Max, element) {
                    (true, NumericType::Integer { signed: true, .. }) => "llvm.smax",
                    (true, NumericType::Integer { signed: false, .. }) => "llvm.umax",
                    (true, NumericType::Float(_)) => "llvm.maxnum",
                    (false, NumericType::Integer { signed: true, .. }) => "llvm.smin",
                    (false, NumericType::Integer { signed: false, .. }) => "llvm.umin",
                    (false, NumericType::Float(_)) => "llvm.minnum",
                };
                intrinsic(name, arguments)
            }
        };
        Ok(Ok(self.operand(e, returned, kind)))
    }

    pub(super) fn bind_once(
        &mut self,
        operand: Operand,
        captures: &mut Vec<(BindingId, Value)>,
    ) -> Place {
        let id = self.fresh();
        self.types.entities.declare(id, operand.c, false);
        let place = Place::new(
            operand.value.ty.clone(),
            PlaceKind::Binding(id),
            self.types.access_of(operand.c),
        );
        captures.push((id, operand.value));
        place
    }
}

fn intrinsic(name: &str, arguments: Vec<Value>) -> ValueKind {
    ValueKind::Intrinsic {
        name: name.into(),
        arguments,
    }
}

fn lanewise_element(ty: &Type) -> Option<NumericType> {
    match ty {
        Type::Vector {
            element,
            scalable: _,
            ..
        }
        | Type::Numeric(element) => Some(*element),
        #[expect(
            slate::sensitive_wildcard,
            reason = "lanewise builtins take vectors and real scalars; every other operand type has no lane element and is rejected by the caller"
        )]
        _ => None,
    }
}

fn reduction_intrinsic(reduction: Reduction, element: NumericType) -> &'static str {
    let float = matches!(element, NumericType::Float(_));
    let signed = matches!(element, NumericType::Integer { signed: true, .. });
    match reduction {
        Reduction::Add => "llvm.vector.reduce.add",
        Reduction::Mul => "llvm.vector.reduce.mul",
        Reduction::And => "llvm.vector.reduce.and",
        Reduction::Or => "llvm.vector.reduce.or",
        Reduction::Xor => "llvm.vector.reduce.xor",
        Reduction::Max if float => "llvm.vector.reduce.fmax",
        Reduction::Max if signed => "llvm.vector.reduce.smax",
        Reduction::Max => "llvm.vector.reduce.umax",
        Reduction::Min if float => "llvm.vector.reduce.fmin",
        Reduction::Min if signed => "llvm.vector.reduce.smin",
        Reduction::Min => "llvm.vector.reduce.umin",
        Reduction::Maximum => "llvm.vector.reduce.fmaximum",
        Reduction::Minimum => "llvm.vector.reduce.fminimum",
    }
}
