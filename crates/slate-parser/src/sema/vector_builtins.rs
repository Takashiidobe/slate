use super::builtins::{
    ClangBuiltin, Expansion, GccMaskedBuiltin, MaskPassthrough, MaskRounding, Reduction,
};
use super::ctype::{CTypeKind, QualType};
use super::expression::Lowerer;
use super::numeric::{ResolveError, conversion};
use super::operand::Operand;
use crate::ast::Expr;
use crate::diagnostics::Warning;
use crate::ir::*;
use num_bigint::BigInt;

pub(super) type LoweredCall = (QualType, Type, Vec<Value>);

const ROUND_CURRENT_DIRECTION: u32 = 4;

impl Lowerer {
    pub(super) fn expand_builtin(
        &mut self,
        e: &Expr,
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
            Expansion::Neon(op) => {
                return self.expand_neon(e, op, signature, (returned, ty, arguments));
            }
            Expansion::Zero
            | Expansion::LaneInsert
            | Expansion::LaneExtract
            | Expansion::Blend
            | Expansion::PermuteQuads
            | Expansion::ByteShift { .. }
            | Expansion::Compare { .. }
            | Expansion::CompareMask { .. }
            | Expansion::MaskToVector
            | Expansion::VectorToMask
            | Expansion::MaskedLoad
            | Expansion::InsertSubvector
            | Expansion::ShuffleLanes
            | Expansion::AlignBytes
            | Expansion::PermuteHalves
            | Expansion::MaskedFma { .. }
            | Expansion::ComplexFma { .. }
            | Expansion::ScalarFma { .. }
            | Expansion::ScalarSelect
            | Expansion::MaskedStore
            | Expansion::StoreLowLane
            | Expansion::ConvertSelect(_)
            | Expansion::MaskedIntrinsicMask(_)
            | Expansion::IntrinsicSelect(_)
            | Expansion::Intersect
            | Expansion::ShuffleWords { .. }
            | Expansion::PermutePairs
            | Expansion::MaskLogic(_)
            | Expansion::MaskTest(_)
            | Expansion::FloatClassMask
            | Expansion::RotateImmediate { .. }
            | Expansion::XopCompare { .. } => {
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
            Expansion::Extract => {
                let (Some(source), Some(lanes)) = (
                    arguments
                        .first()
                        .and_then(|vector| vector_lanes(&vector.ty)),
                    vector_lanes(&result_type),
                ) else {
                    return Err(ResolveError::Internal("vector extract operand"));
                };
                let index = arguments.get(1).and_then(|index| self.constant(index));
                let unmasked = arguments
                    .get(3)
                    .is_none_or(|mask| self.all_lanes(mask, lanes));
                let (Some(index), true) = (index, unmasked) else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let subvectors = BigInt::from(source / lanes);
                let first = u32::try_from((index % &subvectors + &subvectors) % &subvectors)
                    .map_err(|_| ResolveError::Internal("vector extract index"))?
                    * lanes;
                let mut arguments = arguments.into_iter();
                let vector = arguments
                    .next()
                    .ok_or(ResolveError::Internal("vector extract operand"))?;
                let extract = ValueKind::Shuffle {
                    left: Box::new(vector),
                    right: None,
                    mask: ShuffleMask::Lanes((first..first + lanes).map(Some).collect()),
                };
                match arguments.nth(1) {
                    Some(passthrough) if super::effects::has_effects(&passthrough) => {
                        ValueKind::Sequence {
                            left: Box::new(passthrough),
                            right: Box::new(self.value(e, result_type.clone(), extract)),
                        }
                    }
                    _ => extract,
                }
            }
            Expansion::TernaryLogic => {
                let shape = arguments.first().and_then(|vector| match &vector.ty {
                    Type::Vector {
                        element: NumericType::Integer { width, .. },
                        lanes,
                        scalable: _,
                        ..
                    } => Some((*width, *lanes)),
                    _ => None,
                });
                let Some((width, lanes)) = shape else {
                    return Err(ResolveError::Internal("ternary logic operand"));
                };
                let immediate = arguments.get(3).and_then(|imm| self.constant(imm));
                let unmasked = arguments
                    .get(4)
                    .is_some_and(|mask| self.all_lanes(mask, lanes));
                let (Some(immediate), true) = (immediate, unmasked) else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let int = self.types.ctypes.int();
                let immediate = self.operand(
                    e,
                    int,
                    ValueKind::Constant(Number::Integer(
                        immediate.to_biguint().unwrap_or_default(),
                    )),
                );
                let mut operands: Vec<Value> = arguments.into_iter().take(3).collect();
                operands.push(immediate.value);
                let suffix = if width == 32 { 'd' } else { 'q' };
                ValueKind::Intrinsic {
                    name: format!("llvm.x86.avx512.pternlog.{suffix}.{}", width * lanes),
                    arguments: operands,
                }
            }
            Expansion::WidenMultiply { signed } => {
                let Type::Vector {
                    element: NumericType::Integer { width: 64, .. },
                    lanes,
                    scalable: _,
                    ..
                } = result_type
                else {
                    return Err(ResolveError::Internal("widening multiply result"));
                };
                let wide = Type::vector(NumericType::integer(64, signed), lanes);
                let [left, right]: [Value; 2] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("widening multiply argument count"))?;
                let left = self.low_half_lanes(e, left, &wide, signed)?;
                let right = self.low_half_lanes(e, right, &wide, signed)?;
                let product = ValueKind::Arith {
                    op: ArithOp::Mul,
                    left: Box::new(left),
                    right: Box::new(right),
                    semantics: ArithSema::Integer {
                        overflow: Overflow::Wrap,
                    },
                };
                if wide == result_type {
                    product
                } else {
                    let product = self.value(e, wide, product);
                    let converted = self.context.vector_convert(
                        product,
                        result_type,
                        ConversionReason::Explicit,
                    )?;
                    return Ok(Ok(Operand {
                        c: returned,
                        value: converted,
                    }));
                }
            }
            Expansion::LaneSelect => intrinsic("slate.vector_select", arguments),
            Expansion::ShuffleDwords => {
                let lanes = vector_lanes(&result_type)
                    .ok_or(ResolveError::Internal("dword shuffle operand"))?;
                let Some(immediate) = arguments
                    .get(1)
                    .and_then(|immediate| self.constant(immediate))
                    .and_then(|immediate| u32::try_from(immediate & BigInt::from(0xff)).ok())
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let vector = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("dword shuffle operand"))?;
                ValueKind::Shuffle {
                    left: Box::new(vector),
                    right: None,
                    mask: ShuffleMask::Lanes(
                        (0..lanes)
                            .map(|lane| Some(lane / 4 * 4 + (immediate >> (2 * (lane % 4)) & 3)))
                            .collect(),
                    ),
                }
            }
            Expansion::FloatReduce(op) => {
                let params = self
                    .types
                    .ctypes
                    .function_parts(signature)
                    .map(|(_, params, _, _)| params.to_vec())
                    .unwrap_or_default();
                let (Some(&vector_c), [start, vector]) = (params.get(1), arguments.as_slice())
                else {
                    return Err(ResolveError::Internal("float reduction operands"));
                };
                let value =
                    self.float_reduce_tree(e, op, start.clone(), vector_c, vector.clone())?;
                return Ok(Ok(Operand { c: returned, value }));
            }
        };
        Ok(Ok(self.operand(e, returned, kind)))
    }

    pub(super) fn gcc_masked_builtin(
        &mut self,
        e: &Expr,
        masked: &GccMaskedBuiltin,
        base: &'static ClangBuiltin,
        signature: QualType,
        arguments: &[Expr],
    ) -> Result<Operand, ResolveError> {
        let (returned, _, values) = self.call_arguments(e, signature, arguments)?;
        let gcc_params = self
            .types
            .ctypes
            .function_parts(signature)
            .map(|(_, params, _, _)| params.to_vec())
            .ok_or(ResolveError::Internal("gcc masked builtin signature"))?;
        let base_signature = self
            .types
            .builtin_signature(base)
            .ok_or(ResolveError::Internal("gcc masked builtin base signature"))?;
        let base_ty = self.types.ir_type(base_signature);
        let Type::Function { parameters, .. } = &base_ty else {
            return Err(ResolveError::Internal("gcc masked builtin base signature"));
        };
        let base_params = parameters.clone();
        let kept = base_params.len() - usize::from(masked.rounding != MaskRounding::None);
        let mut captures = Vec::new();
        let mut values: Vec<Option<Value>> = values.into_iter().map(Some).collect();
        let mut take = |index: usize| {
            values
                .get_mut(index)
                .and_then(Option::take)
                .ok_or(ResolveError::Internal("gcc masked builtin operand"))
        };
        let mut operands = (0..kept).map(&mut take).collect::<Result<Vec<_>, _>>()?;
        let (passthrough, mask) = match masked.passthrough {
            MaskPassthrough::Source => (Some(take(kept)?), take(kept + 1)?),
            MaskPassthrough::Zero => (None, take(kept)?),
            MaskPassthrough::Third => (None, take(kept)?),
        };
        match masked.rounding {
            MaskRounding::None => {}
            MaskRounding::Trailing => {
                let last = arguments.len() - 1;
                operands.push(take(last)?);
            }
            MaskRounding::Current => {
                let int = self.types.ctypes.int();
                let current = self.operand(
                    e,
                    int,
                    ValueKind::Constant(Number::Integer(ROUND_CURRENT_DIRECTION.into())),
                );
                operands.push(current.value);
            }
        }
        let passthrough = match masked.passthrough {
            MaskPassthrough::Source => {
                passthrough.ok_or(ResolveError::Internal("gcc masked builtin source"))?
            }
            MaskPassthrough::Zero => self.zero(e, &self.types.ir_type(returned))?,
            MaskPassthrough::Third => {
                if operands.len() < 3 {
                    return Err(ResolveError::Internal("gcc masked builtin third operand"));
                }
                let value = operands.remove(2);
                let place = self.bind_once(
                    Operand {
                        c: gcc_params[2],
                        value,
                    },
                    &mut captures,
                );
                let read = self.read_place(e, &place);
                operands.insert(2, read);
                self.read_place(e, &place)
            }
        };
        let operands = operands
            .into_iter()
            .zip(&base_params)
            .map(|(value, to)| self.retyped(value, to))
            .collect::<Result<Vec<_>, _>>()?;
        let base_returned = self
            .types
            .ctypes
            .function_parts(base_signature)
            .map(|(returned, _, _, _)| returned)
            .ok_or(ResolveError::Internal("gcc masked builtin base signature"))?;
        let parts = (base_returned, base_ty, operands);
        let computed = match super::builtins::expansion(base) {
            Some(expansion) => self.expand_builtin(e, expansion, base_signature, parts)?,
            None => Err(parts),
        };
        let computed = match computed {
            Ok(value) => value,
            Err(parts) => {
                let id = self.builtin_declaration(e, base, base_signature)?;
                self.lowered_call(e, Callee::Direct(id), base_signature, parts)?
            }
        };
        let result_type = self.types.ir_type(returned);
        let computed = self.retyped(computed.value, &result_type)?;
        let selected = self.value(
            e,
            result_type,
            intrinsic("slate.vector_select", vec![mask, computed, passthrough]),
        );
        Ok(Operand {
            c: returned,
            value: self.captured(e, captures, selected),
        })
    }

    fn retyped(&self, value: Value, to: &Type) -> Result<Value, ResolveError> {
        if &value.ty == to {
            return Ok(value);
        }
        let kind = match (&value.ty, to) {
            (Type::Vector { .. }, Type::Vector { .. }) => ConversionKind::VectorBitCast,
            (Type::Pointer { .. }, Type::Pointer { .. }) => ConversionKind::PointerCast,
            (Type::Numeric(_), Type::Numeric(_)) => {
                return self.context.emit_arithmetic_conversion(
                    value,
                    to.clone(),
                    ConversionReason::Explicit,
                );
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "gcc masked builtin operands are vectors, scalars or pointers; anything else would be an abi_equivalent bug in the generator"
            )]
            _ => return Err(ResolveError::Internal("gcc masked builtin operand type")),
        };
        Ok(conversion(
            value,
            to.clone(),
            kind,
            ConversionReason::Explicit,
            ConversionSema::Exact,
        ))
    }

    fn low_half_lanes(
        &mut self,
        e: &Expr,
        vector: Value,
        wide: &Type,
        signed: bool,
    ) -> Result<Value, ResolveError> {
        let Type::Vector {
            element,
            scalable: _,
            ..
        } = wide
        else {
            return Err(ResolveError::Internal("widening multiply lane type"));
        };
        let wide_vector =
            self.context
                .vector_convert(vector, wide.clone(), ConversionReason::Explicit)?;
        let count = self.value(
            e,
            Type::Numeric(*element),
            ValueKind::Constant(Number::Integer(32u32.into())),
        );
        let count = conversion(
            count,
            wide.clone(),
            ConversionKind::VectorSplat,
            ConversionReason::UsualArith,
            ConversionSema::Exact,
        );
        let shifted = self.value(
            e,
            wide.clone(),
            ValueKind::Arith {
                op: ArithOp::Shl,
                left: Box::new(wide_vector),
                right: Box::new(count.clone()),
                semantics: ArithSema::ShiftLeft {
                    overflow: Overflow::Wrap,
                    amount_out_of_range: UbPolicy::Undefined,
                    negative_left: None,
                },
            },
        );
        Ok(self.value(
            e,
            wide.clone(),
            ValueKind::Arith {
                op: ArithOp::Shr,
                left: Box::new(shifted),
                right: Box::new(count),
                semantics: ArithSema::ShiftRight {
                    fill: if signed {
                        ShiftFill::SignExtend
                    } else {
                        ShiftFill::ZeroExtend
                    },
                    amount_out_of_range: UbPolicy::Undefined,
                },
            },
        ))
    }

    fn float_reduce_tree(
        &mut self,
        e: &Expr,
        op: ArithOp,
        start: Value,
        vector_c: QualType,
        vector: Value,
    ) -> Result<Value, ResolveError> {
        let CTypeKind::Vector {
            element,
            mut lanes,
            mut bytes,
            scalable: _,
            ..
        } = *self.types.ctypes.canonical_kind(vector_c)
        else {
            return Err(ResolveError::Internal("float reduction operand"));
        };
        let semantics = self.context.floating_arith();
        let mut captures = Vec::new();
        let mut current = Operand {
            c: vector_c,
            value: vector,
        };
        while lanes > 1 {
            let bound = self.bind_once(current, &mut captures);
            let half = lanes / 2;
            bytes /= 2;
            let c = self.types.ctypes.qual(CTypeKind::Vector {
                element,
                lanes: half,
                bytes,
                scalable: None,
            });
            let ty = self.types.ir_type(c);
            let part = |range: std::ops::Range<u32>| {
                let read = self.value(
                    e,
                    bound.ty.clone(),
                    ValueKind::Read {
                        place: bound.clone(),
                        ordering: None,
                    },
                );
                self.value(
                    e,
                    ty.clone(),
                    ValueKind::Shuffle {
                        left: Box::new(read),
                        right: None,
                        mask: ShuffleMask::Lanes(range.map(Some).collect()),
                    },
                )
            };
            let low = part(0..half);
            let high = part(half..lanes);
            current = self.operand(
                e,
                c,
                ValueKind::Arith {
                    op,
                    left: Box::new(low),
                    right: Box::new(high),
                    semantics,
                },
            );
            lanes = half;
        }
        let int = self.types.ctypes.int();
        let zero = self.operand(e, int, ValueKind::Constant(Number::Integer(0u32.into())));
        let lane = self.operand(
            e,
            element,
            ValueKind::Lane {
                vector: Box::new(current.value),
                index: Box::new(zero.value),
            },
        );
        let reduced = self.operand(
            e,
            element,
            ValueKind::Arith {
                op,
                left: Box::new(start),
                right: Box::new(lane.value),
                semantics,
            },
        );
        Ok(self.captured(e, captures, reduced.value))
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

    fn constant(&self, value: &Value) -> Option<BigInt> {
        super::fold::integer_constant(value, self.types.fold_target())
    }

    fn all_lanes(&self, mask: &Value, lanes: u32) -> bool {
        let all = (BigInt::from(1) << lanes) - 1;
        self.constant(mask).is_some_and(|mask| mask & &all == all)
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

fn vector_lanes(ty: &Type) -> Option<u32> {
    match ty {
        Type::Vector {
            lanes, scalable: _, ..
        } => Some(*lanes),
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
