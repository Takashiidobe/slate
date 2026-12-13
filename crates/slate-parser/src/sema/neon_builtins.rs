use super::ctype::QualType;
use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::numeric::conversion;
use super::operand::Operand;
use super::vector_builtins::LoweredCall;
use crate::ast::Expr;
use crate::ir::*;
use num_bigint::BigInt;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum NeonOp {
    LaneRead,
    AddAcross { long: bool },
    MaxAcross,
    MinAcross,
    MaxNumAcross,
    MinNumAcross,
    BitSelect,
    Abs,
    Max,
    Min,
    MaxNum,
    MinNum,
    SaturatingAdd,
    SaturatingSub,
    Fma,
    Sqrt,
    AbsGreater,
    Load,
    LoadLane,
    Load2,
    Store,
    StoreLane,
    Store2,
    ShiftLeftImmediate,
    ShiftRightImmediate,
    ShiftLeft,
    Table(u8),
    Round(&'static str),
    ConvertRounding(&'static str),
    Widen,
    Narrow,
    MultiplyLong,
    Direct(&'static str, &'static str),
    Dot,
    Crc(&'static str),
    FloatResize,
    LaneWrite,
    Splat { quad: bool },
    Scalar(&'static str),
    ScalarVector(&'static str),
    Immediate(&'static str),
    HalfAcross(&'static str),
    Extract,
    PolyMultiplyLong64,
    ShiftLeftLong,
    BFloatMultiply(&'static str),
    BFloatNarrow(BFloatHalf),
    BFloatScalar,
    Mapped(&'static NeonMapped),
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(super) enum BFloatHalf {
    Whole,
    Low,
    High,
}

impl NeonOp {
    fn shape(self) -> NeonShape {
        match self {
            Self::AbsGreater | Self::ConvertRounding(_) => NeonShape::Float,
            Self::Widen | Self::MultiplyLong | Self::ShiftLeftLong => NeonShape::Half,
            Self::BFloatMultiply(_) => NeonShape::BFloatProduct,
            Self::Narrow => NeonShape::Double,
            Self::Dot => NeonShape::Quarter,
            Self::FloatResize => NeonShape::FloatResize,
            _ => NeonShape::Same,
        }
    }
}

pub(super) fn neon_op(record: &str) -> Option<NeonOp> {
    if let Some(crc) = crc_intrinsic(record) {
        return Some(NeonOp::Crc(crc));
    }
    let name = record.strip_prefix("__builtin_neon_")?;
    if let Some(op) = direct_op(name) {
        return Some(op);
    }
    if name.starts_with("vgetq_lane_")
        || name.starts_with("vget_lane_")
        || matches!(name, "vduph_lane_bf16" | "vduph_laneq_bf16")
    {
        return Some(NeonOp::LaneRead);
    }
    if name.starts_with("vsetq_lane_") || name.starts_with("vset_lane_") {
        return Some(NeonOp::LaneWrite);
    }
    if let Some(stem) = name.strip_suffix("_f16")
        && let Some(op) = neon_op(&format!("__builtin_neon_{stem}_v")).filter(|op| {
            matches!(
                op,
                NeonOp::Abs
                    | NeonOp::Max
                    | NeonOp::Min
                    | NeonOp::MaxNum
                    | NeonOp::MinNum
                    | NeonOp::Fma
                    | NeonOp::Sqrt
                    | NeonOp::Round(_)
            )
        })
    {
        return Some(op);
    }
    let across = |prefix: &str| {
        name.strip_prefix(prefix).is_some_and(|rest| {
            matches!(
                rest,
                "q_f32"
                    | "q_f64"
                    | "q_s8"
                    | "q_s16"
                    | "q_s32"
                    | "q_u8"
                    | "q_u16"
                    | "q_u32"
                    | "q_s64"
                    | "q_u64"
                    | "_f32"
                    | "_s8"
                    | "_s16"
                    | "_s32"
                    | "_u8"
                    | "_u16"
                    | "_u32"
            )
        })
    };
    Some(match name {
        _ if across("vaddv") => NeonOp::AddAcross { long: false },
        _ if across("vaddlv") => NeonOp::AddAcross { long: true },
        _ if across("vmaxnmv") => NeonOp::MaxNumAcross,
        _ if across("vminnmv") => NeonOp::MinNumAcross,
        _ if across("vmaxv") => NeonOp::MaxAcross,
        _ if across("vminv") => NeonOp::MinAcross,
        "vbsl_v" | "vbslq_v" => NeonOp::BitSelect,
        "vabs_v" | "vabsq_v" => NeonOp::Abs,
        "vmax_v" | "vmaxq_v" => NeonOp::Max,
        "vmin_v" | "vminq_v" => NeonOp::Min,
        "vmaxnm_v" | "vmaxnmq_v" => NeonOp::MaxNum,
        "vminnm_v" | "vminnmq_v" => NeonOp::MinNum,
        "vqadd_v" | "vqaddq_v" => NeonOp::SaturatingAdd,
        "vqsub_v" | "vqsubq_v" => NeonOp::SaturatingSub,
        "vfma_v" | "vfmaq_v" => NeonOp::Fma,
        "vsqrt_v" | "vsqrtq_v" => NeonOp::Sqrt,
        "vcagt_v" | "vcagtq_v" => NeonOp::AbsGreater,
        "vld1_v" | "vld1q_v" => NeonOp::Load,
        "vld1_lane_v" | "vld1q_lane_v" => NeonOp::LoadLane,
        "vld2_v" | "vld2q_v" => NeonOp::Load2,
        "vst1_v" | "vst1q_v" => NeonOp::Store,
        "vst1_lane_v" | "vst1q_lane_v" => NeonOp::StoreLane,
        "vst2_v" | "vst2q_v" => NeonOp::Store2,
        "vshl_n_v" | "vshlq_n_v" => NeonOp::ShiftLeftImmediate,
        "vshr_n_v" | "vshrq_n_v" => NeonOp::ShiftRightImmediate,
        "vshl_v" | "vshlq_v" => NeonOp::ShiftLeft,
        "vqtbl1_v" | "vqtbl1q_v" => NeonOp::Table(1),
        "vqtbl2_v" | "vqtbl2q_v" => NeonOp::Table(2),
        "vqtbl3_v" | "vqtbl3q_v" => NeonOp::Table(3),
        "vqtbl4_v" | "vqtbl4q_v" => NeonOp::Table(4),
        "vrnd_v" | "vrndq_v" => NeonOp::Round("llvm.trunc"),
        "vrndm_v" | "vrndmq_v" => NeonOp::Round("llvm.floor"),
        "vrndn_v" | "vrndnq_v" => NeonOp::Round("llvm.roundeven"),
        "vrndp_v" | "vrndpq_v" => NeonOp::Round("llvm.ceil"),
        "vrnda_v" | "vrndaq_v" => NeonOp::Round("llvm.round"),
        "vrndx_v" | "vrndxq_v" => NeonOp::Round("llvm.rint"),
        "vrndi_v" | "vrndiq_v" => NeonOp::Round("llvm.nearbyint"),
        "vmovl_v" => NeonOp::Widen,
        "vmovn_v" => NeonOp::Narrow,
        "vmull_v" => NeonOp::MultiplyLong,
        "vmul_v" | "vmulq_v" => NeonOp::Direct("llvm.aarch64.neon.pmul", "llvm.aarch64.neon.pmul"),
        "vmull_p64" => NeonOp::PolyMultiplyLong64,
        "vext_v" | "vextq_v" => NeonOp::Extract,
        "vcvt_f32_f16" | "vcvt_f16_f32" => NeonOp::FloatResize,
        "vshll_n_v" => NeonOp::ShiftLeftLong,
        "vbfdot_f32" | "vbfdotq_f32" => NeonOp::BFloatMultiply("llvm.aarch64.neon.bfdot"),
        "vbfmlalbq_f32" => NeonOp::BFloatMultiply("llvm.aarch64.neon.bfmlalb"),
        "vbfmlaltq_f32" => NeonOp::BFloatMultiply("llvm.aarch64.neon.bfmlalt"),
        "vbfmmlaq_f32" => NeonOp::BFloatMultiply("llvm.aarch64.neon.bfmmla"),
        "vcvt_bf16_f32" => NeonOp::BFloatNarrow(BFloatHalf::Whole),
        "vcvtq_low_bf16_f32" => NeonOp::BFloatNarrow(BFloatHalf::Low),
        "vcvtq_high_bf16_f32" => NeonOp::BFloatNarrow(BFloatHalf::High),
        "vcvth_bf16_f32" => NeonOp::BFloatScalar,
        "splat_lane_v" | "splat_laneq_v" => NeonOp::Splat { quad: false },
        "splatq_lane_v" | "splatq_laneq_v" => NeonOp::Splat { quad: true },
        _ if convert_rounding(name).is_some() => NeonOp::ConvertRounding(convert_rounding(name)?),
        _ => return mapped_builtin(name).map(NeonOp::Mapped),
    })
}

fn mapped_builtin(name: &str) -> Option<&'static NeonMapped> {
    NEON_MAPPED_BUILTINS
        .binary_search_by_key(&name, |mapped| mapped.builtin)
        .ok()
        .map(|index| &NEON_MAPPED_BUILTINS[index])
}

fn mapped_intrinsic(name: &str) -> Option<&'static NeonIntrinsic> {
    NEON_MAPPED_INTRINSICS
        .binary_search_by_key(&name, |intrinsic| intrinsic.name)
        .ok()
        .map(|index| &NEON_MAPPED_INTRINSICS[index])
}

impl Lowerer {
    pub(super) fn expand_neon(
        &mut self,
        e: &Expr,
        op: NeonOp,
        signature: QualType,
        (returned, ty, arguments): LoweredCall,
    ) -> Result<Result<Operand, LoweredCall>, ResolveError> {
        let result = self.types.ir_type(returned);
        if let NeonOp::Mapped(mapped) = op {
            let Some((name, call, params)) = self.mapped_signature(mapped, &result, &arguments)
            else {
                return Ok(Err((returned, ty, arguments)));
            };
            let value = self.neon_mapped(e, mapped, name, call, params, result, arguments)?;
            return Ok(Ok(Operand { c: returned, value }));
        }
        let typed = !matches!(
            op,
            NeonOp::LaneRead
                | NeonOp::AddAcross { .. }
                | NeonOp::MaxAcross
                | NeonOp::MinAcross
                | NeonOp::MaxNumAcross
                | NeonOp::MinNumAcross
                | NeonOp::Crc(_)
                | NeonOp::LaneWrite
                | NeonOp::Scalar(_)
                | NeonOp::ScalarVector(_)
                | NeonOp::HalfAcross(_)
                | NeonOp::PolyMultiplyLong64
                | NeonOp::BFloatScalar
        );
        let code = arguments.last().and_then(|code| self.neon_constant(code));
        let poly = code.is_some_and(|code| matches!(code & 0xf, 4..=6));
        let shape = code
            .and_then(|code| neon_vector(code, op.shape()))
            .unwrap_or((Type::Void, Type::Void));
        if typed && shape.1 == Type::Void {
            return Ok(Err((returned, ty, arguments)));
        }
        let value = match op {
            NeonOp::LaneRead => {
                let Some((vector, lanes)) = arguments.first().and_then(|vector| match vector.ty {
                    Type::Vector {
                        element,
                        lanes,
                        scalable: _,
                        ..
                    } => Some((element, lanes)),
                    _ => None,
                }) else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let Some(index) = arguments.get(1).and_then(|index| self.neon_constant(index))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let index = self.neon_index(e, index % lanes);
                let source = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("neon lane operand"))?;
                let lane = self.value(
                    e,
                    Type::Numeric(vector),
                    ValueKind::Lane {
                        vector: Box::new(source),
                        index: Box::new(index),
                    },
                );
                self.context
                    .emit_arithmetic_conversion(lane, result, ConversionReason::Explicit)?
            }
            NeonOp::AddAcross { .. }
            | NeonOp::MaxAcross
            | NeonOp::MinAcross
            | NeonOp::MaxNumAcross
            | NeonOp::MinNumAcross => {
                let [vector]: [Value; 1] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("neon across-vector operand count"))?;
                let reduced = self.neon_across(e, op, vector)?;
                self.context.emit_arithmetic_conversion(
                    reduced,
                    result,
                    ConversionReason::Explicit,
                )?
            }
            NeonOp::Load
            | NeonOp::LoadLane
            | NeonOp::Load2
            | NeonOp::Store
            | NeonOp::StoreLane
            | NeonOp::Store2 => {
                let lane = match op {
                    NeonOp::LoadLane | NeonOp::StoreLane => {
                        let Some(lane) = arguments.get(2).and_then(|lane| self.neon_constant(lane))
                        else {
                            return Ok(Err((returned, ty, arguments)));
                        };
                        lane
                    }
                    _ => 0,
                };
                let mut operands = arguments;
                operands.pop();
                let value = self.neon_memory(e, op, signature, shape.1, lane, operands)?;
                match result {
                    Type::Void => value,
                    _ => self
                        .context
                        .vector_convert(value, result, ConversionReason::Explicit)?,
                }
            }
            NeonOp::ShiftLeftImmediate | NeonOp::ShiftRightImmediate => {
                let Some(amount) = arguments
                    .get(1)
                    .and_then(|amount| self.neon_constant(amount))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let vector = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("neon shift operand"))?;
                let shifted = self.neon_shift_immediate(e, op, shape.1, vector, amount)?;
                self.context
                    .vector_convert(shifted, result, ConversionReason::Explicit)?
            }
            NeonOp::LaneWrite => {
                let Some(index) = arguments.get(2).and_then(|index| self.neon_constant(index))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let [scalar, vector, _]: [Value; 3] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("neon lane write operand count"))?;
                let Type::Vector {
                    element,
                    lanes,
                    scalable: _,
                    ..
                } = vector.ty
                else {
                    return Err(ResolveError::Internal("neon lane write vector"));
                };
                let vector_type = vector.ty.clone();
                let scalar = self.context.emit_arithmetic_conversion(
                    scalar,
                    Type::Numeric(element),
                    ConversionReason::Explicit,
                )?;
                let splat = conversion(
                    scalar,
                    vector_type.clone(),
                    ConversionKind::VectorSplat,
                    ConversionReason::Explicit,
                    ConversionSema::Exact,
                );
                let index = index % lanes;
                let mask = (0..lanes)
                    .map(|each| Some(if each == index { lanes + each } else { each }))
                    .collect();
                let written = self.shuffle(e, vector_type, vector, Some(splat), mask);
                self.context
                    .vector_convert(written, result, ConversionReason::Explicit)?
            }
            NeonOp::Crc(name) => {
                let [checksum, data]: [Value; 2] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("crc32 operand count"))?;
                let wide = name.ends_with('x');
                let convert = |value: Value, width: u32| {
                    self.context.emit_arithmetic_conversion(
                        value,
                        Type::Numeric(NumericType::integer(width, false)),
                        ConversionReason::Explicit,
                    )
                };
                let arguments = vec![
                    convert(checksum, 32)?,
                    convert(data, if wide { 64 } else { 32 })?,
                ];
                let checksum = self.value(
                    e,
                    Type::Numeric(NumericType::integer(32, false)),
                    ValueKind::Intrinsic {
                        name: name.into(),
                        arguments,
                    },
                );
                self.context.emit_arithmetic_conversion(
                    checksum,
                    result,
                    ConversionReason::Explicit,
                )?
            }
            NeonOp::Splat { quad } => {
                let Some(index) = arguments.get(1).and_then(|index| self.neon_constant(index))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let (_, source) = shape;
                let Type::Vector {
                    element,
                    lanes,
                    scalable: _,
                    ..
                } = source
                else {
                    return Err(ResolveError::Internal("neon splat vector"));
                };
                let vector = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("neon splat operand"))?;
                let vector =
                    self.context
                        .vector_convert(vector, source, ConversionReason::Explicit)?;
                let bits = if quad { 128 } else { 64 };
                let splat_lanes = bits / (element_bytes(element) as u32 * 8);
                let splat = self.shuffle(
                    e,
                    Type::vector(element, splat_lanes),
                    vector,
                    None,
                    vec![Some(index % lanes); splat_lanes as usize],
                );
                self.context
                    .vector_convert(splat, result, ConversionReason::Explicit)?
            }
            NeonOp::Scalar(name) => self.value(
                e,
                result,
                ValueKind::Intrinsic {
                    name: name.into(),
                    arguments,
                },
            ),
            NeonOp::ScalarVector(name) => {
                let element = NumericType::integer(16, true);
                let vector = Type::vector(element, 4);
                let arguments = arguments
                    .into_iter()
                    .map(|value| {
                        let scalar = self.context.emit_arithmetic_conversion(
                            value,
                            Type::Numeric(element),
                            ConversionReason::Explicit,
                        )?;
                        Ok(conversion(
                            scalar,
                            vector.clone(),
                            ConversionKind::VectorSplat,
                            ConversionReason::Explicit,
                            ConversionSema::Exact,
                        ))
                    })
                    .collect::<Result<Vec<_>, ResolveError>>()?;
                let computed = self.value(
                    e,
                    vector,
                    ValueKind::Intrinsic {
                        name: name.into(),
                        arguments,
                    },
                );
                let index = self.neon_index(e, 0);
                let lane = self.value(
                    e,
                    Type::Numeric(element),
                    ValueKind::Lane {
                        vector: Box::new(computed),
                        index: Box::new(index),
                    },
                );
                self.context
                    .emit_arithmetic_conversion(lane, result, ConversionReason::Explicit)?
            }
            NeonOp::Immediate(name) => {
                let mut operands = arguments;
                operands.pop();
                let Some(immediate) = operands.pop().and_then(|value| self.neon_constant(&value))
                else {
                    return Err(ResolveError::Internal("neon immediate operand"));
                };
                let (_, vector) = shape;
                let mut operands = operands
                    .into_iter()
                    .map(|value| {
                        self.context.vector_convert(
                            value,
                            vector.clone(),
                            ConversionReason::Explicit,
                        )
                    })
                    .collect::<Result<Vec<_>, _>>()?;
                operands.push(self.value(
                    e,
                    Type::Numeric(NumericType::integer(64, true)),
                    ValueKind::Constant(Number::Integer(immediate.into())),
                ));
                let computed = self.value(
                    e,
                    vector,
                    ValueKind::Intrinsic {
                        name: name.into(),
                        arguments: operands,
                    },
                );
                self.context
                    .vector_convert(computed, result, ConversionReason::Explicit)?
            }
            NeonOp::HalfAcross(name) => {
                let [vector]: [Value; 1] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("neon f16 across operand count"))?;
                let Type::Vector {
                    lanes, scalable: _, ..
                } = vector.ty
                else {
                    return Ok(Err((returned, ty, vec![vector])));
                };
                let element = NumericType::Float(FloatType::F16);
                let vector = self.context.vector_convert(
                    vector,
                    Type::vector(element, lanes / 2),
                    ConversionReason::Explicit,
                )?;
                let reduced = self.value(
                    e,
                    Type::Numeric(element),
                    ValueKind::Intrinsic {
                        name: name.into(),
                        arguments: vec![vector],
                    },
                );
                self.context.emit_arithmetic_conversion(
                    reduced,
                    result,
                    ConversionReason::Explicit,
                )?
            }
            NeonOp::Extract => {
                let Some(start) = arguments.get(2).and_then(|start| self.neon_constant(start))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let (_, vector) = shape;
                let Type::Vector { lanes, .. } = vector else {
                    return Err(ResolveError::Internal("neon extract vector"));
                };
                let [left, right, _, _]: [Value; 4] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("neon extract operand count"))?;
                let left = self.context.vector_convert(
                    left,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?;
                let right = self.context.vector_convert(
                    right,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?;
                let start = start % lanes;
                let mask = (start..start + lanes).map(Some).collect();
                let extracted = self.shuffle(e, vector, left, Some(right), mask);
                self.context
                    .vector_convert(extracted, result, ConversionReason::Explicit)?
            }
            NeonOp::MultiplyLong if poly => {
                let (operand, vector) = shape;
                let mut operands = arguments;
                operands.pop();
                let operands = operands
                    .into_iter()
                    .map(|value| {
                        self.context.vector_convert(
                            value,
                            operand.clone(),
                            ConversionReason::Explicit,
                        )
                    })
                    .collect::<Result<Vec<_>, _>>()?;
                let product = self.value(
                    e,
                    vector,
                    ValueKind::Intrinsic {
                        name: "llvm.aarch64.neon.pmull".into(),
                        arguments: operands,
                    },
                );
                self.context
                    .vector_convert(product, result, ConversionReason::Explicit)?
            }
            NeonOp::PolyMultiplyLong64 => {
                let doubleword = Type::Numeric(NumericType::integer(64, false));
                let arguments = arguments
                    .into_iter()
                    .map(|value| {
                        self.context.emit_arithmetic_conversion(
                            value,
                            doubleword.clone(),
                            ConversionReason::Explicit,
                        )
                    })
                    .collect::<Result<Vec<_>, _>>()?;
                let product = self.value(
                    e,
                    Type::vector(NumericType::integer(8, false), 16),
                    ValueKind::Intrinsic {
                        name: "llvm.aarch64.neon.pmull64".into(),
                        arguments,
                    },
                );
                self.context
                    .vector_convert(product, result, ConversionReason::Explicit)?
            }
            NeonOp::ShiftLeftLong => {
                let Some(amount) = arguments
                    .get(1)
                    .and_then(|amount| self.neon_constant(amount))
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let (narrow, wide) = shape;
                let (
                    Type::Vector { element, .. },
                    Type::Vector {
                        element: wide_element,
                        lanes,
                        ..
                    },
                ) = (&narrow, &wide)
                else {
                    return Err(ResolveError::Internal("neon shift long shape"));
                };
                let (element, wide_element, lanes) = (*element, *wide_element, *lanes);
                let vector = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("neon shift long operand"))?;
                let vector =
                    self.context
                        .vector_convert(vector, narrow, ConversionReason::Explicit)?;
                let widened = self.context.elementwise_conversion(
                    vector,
                    Type::Numeric(element),
                    Type::Numeric(wide_element),
                    lanes,
                    ConversionReason::Explicit,
                )?;
                let shifted = self.neon_shift_immediate(
                    e,
                    NeonOp::ShiftLeftImmediate,
                    wide,
                    widened,
                    amount,
                )?;
                self.context
                    .vector_convert(shifted, result, ConversionReason::Explicit)?
            }
            NeonOp::BFloatMultiply(name) => {
                let (pairs, single) = shape;
                let mut operands = arguments;
                operands.pop();
                let operands = operands
                    .into_iter()
                    .enumerate()
                    .map(|(index, value)| {
                        let ty = if index == 0 { &single } else { &pairs };
                        self.context
                            .vector_convert(value, ty.clone(), ConversionReason::Explicit)
                    })
                    .collect::<Result<Vec<_>, _>>()?;
                let computed = self.value(
                    e,
                    single,
                    ValueKind::Intrinsic {
                        name: name.into(),
                        arguments: operands,
                    },
                );
                self.context
                    .vector_convert(computed, result, ConversionReason::Explicit)?
            }
            NeonOp::BFloatNarrow(half) => {
                let (_, bfloat) = shape;
                let Type::Vector {
                    element: element @ NumericType::Float(FloatType::BF16),
                    ..
                } = bfloat
                else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let single = NumericType::Float(FloatType::F32);
                let mut operands = arguments;
                operands.pop();
                let source = operands
                    .pop()
                    .ok_or(ResolveError::Internal("neon bf16 convert operand"))?;
                let source = self.context.vector_convert(
                    source,
                    Type::vector(single, 4),
                    ConversionReason::Explicit,
                )?;
                let narrowed = self.context.elementwise_conversion(
                    source,
                    Type::Numeric(single),
                    Type::Numeric(element),
                    4,
                    ConversionReason::Explicit,
                )?;
                let combined = match half {
                    BFloatHalf::Whole => narrowed,
                    BFloatHalf::Low => {
                        let zero = self.zero(e, &Type::vector(element, 4))?;
                        self.shuffle(e, bfloat, narrowed, Some(zero), (0..8).map(Some).collect())
                    }
                    BFloatHalf::High => {
                        let low = operands
                            .pop()
                            .ok_or(ResolveError::Internal("neon bf16 convert low half"))?;
                        let low = self.context.vector_convert(
                            low,
                            bfloat.clone(),
                            ConversionReason::Explicit,
                        )?;
                        let mask = (0..4).chain(8..12).map(Some).collect();
                        let widened = self.shuffle(
                            e,
                            bfloat.clone(),
                            narrowed,
                            None,
                            (0..4).map(Some).chain([None; 4]).collect(),
                        );
                        self.shuffle(e, bfloat, low, Some(widened), mask)
                    }
                };
                self.context
                    .vector_convert(combined, result, ConversionReason::Explicit)?
            }
            NeonOp::BFloatScalar => {
                let [source]: [Value; 1] = arguments
                    .try_into()
                    .map_err(|_| ResolveError::Internal("neon bf16 scalar operand count"))?;
                let narrowed = self.context.emit_arithmetic_conversion(
                    source,
                    Type::Numeric(NumericType::Float(FloatType::BF16)),
                    ConversionReason::Explicit,
                )?;
                self.context.emit_arithmetic_conversion(
                    narrowed,
                    result,
                    ConversionReason::Explicit,
                )?
            }
            NeonOp::Table(count) => {
                let mut operands = arguments;
                operands.pop();
                let index = operands
                    .pop()
                    .ok_or(ResolveError::Internal("neon table index"))?;
                if operands.len() != usize::from(count) {
                    return Err(ResolveError::Internal("neon table operand count"));
                }
                let (_, vector) = shape;
                operands.push(self.context.vector_convert(
                    index,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?);
                let looked_up = self.value(
                    e,
                    vector,
                    ValueKind::Intrinsic {
                        name: format!("llvm.aarch64.neon.tbl{count}"),
                        arguments: operands,
                    },
                );
                self.context
                    .vector_convert(looked_up, result, ConversionReason::Explicit)?
            }
            _ => {
                if op == NeonOp::BitSelect && arguments.iter().any(super::effects::has_effects) {
                    return Ok(Err((returned, ty, arguments)));
                }
                let mut operands = arguments;
                operands.pop();
                let lanewise = self.neon_lanewise(e, op, shape, operands)?;
                self.context
                    .vector_convert(lanewise, result, ConversionReason::Explicit)?
            }
        };
        Ok(Ok(Operand { c: returned, value }))
    }

    fn neon_across(&mut self, e: &Expr, op: NeonOp, vector: Value) -> Result<Value, ResolveError> {
        let Type::Vector {
            element,
            lanes,
            scalable: _,
            ..
        } = vector.ty
        else {
            return Err(ResolveError::Internal("neon across-vector operand"));
        };
        let float = matches!(element, NumericType::Float(_));
        let signed = matches!(element, NumericType::Integer { signed: true, .. });
        let (vector, element) = match (op, element) {
            (NeonOp::AddAcross { long: true }, NumericType::Integer { width, signed, .. }) => {
                let wide = NumericType::integer(width * 2, signed);
                let widened = self.context.elementwise_conversion(
                    vector,
                    Type::Numeric(element),
                    Type::Numeric(wide),
                    lanes,
                    ConversionReason::Explicit,
                )?;
                (widened, wide)
            }
            _ => (vector, element),
        };
        let name = match op {
            NeonOp::AddAcross { .. } if float => "llvm.aarch64.neon.faddv",
            NeonOp::AddAcross { .. } => "llvm.vector.reduce.add",
            NeonOp::MaxAcross if float => "llvm.aarch64.neon.fmaxv",
            NeonOp::MaxAcross if signed => "llvm.vector.reduce.smax",
            NeonOp::MaxAcross => "llvm.vector.reduce.umax",
            NeonOp::MinAcross if float => "llvm.aarch64.neon.fminv",
            NeonOp::MinAcross if signed => "llvm.vector.reduce.smin",
            NeonOp::MinAcross => "llvm.vector.reduce.umin",
            NeonOp::MaxNumAcross => "llvm.aarch64.neon.fmaxnmv",
            NeonOp::MinNumAcross => "llvm.aarch64.neon.fminnmv",
            _ => return Err(ResolveError::Internal("neon across-vector operation")),
        };
        Ok(self.value(
            e,
            Type::Numeric(element),
            ValueKind::Intrinsic {
                name: name.into(),
                arguments: vec![vector],
            },
        ))
    }

    fn neon_lanewise(
        &mut self,
        e: &Expr,
        op: NeonOp,
        (operand, result): (Type, Type),
        operands: Vec<Value>,
    ) -> Result<Value, ResolveError> {
        if op == NeonOp::BitSelect {
            let [mask, left, right]: [Value; 3] = operands
                .try_into()
                .map_err(|_| ResolveError::Internal("neon bit select operand count"))?;
            let ty = left.ty.clone();
            let bitwise = |this: &mut Self, op: ArithOp, left: Value, right: Value| {
                this.value(
                    e,
                    ty.clone(),
                    ValueKind::Arith {
                        op,
                        left: Box::new(left),
                        right: Box::new(right),
                        semantics: ArithSema::Exact,
                    },
                )
            };
            let difference = bitwise(self, ArithOp::Xor, left, right.clone());
            let chosen = bitwise(self, ArithOp::And, difference, mask);
            return Ok(bitwise(self, ArithOp::Xor, right, chosen));
        }
        let mut operands = operands
            .into_iter()
            .enumerate()
            .map(|(index, value)| {
                let ty = match (op, index) {
                    (NeonOp::Dot, 0) => result.clone(),
                    _ => operand.clone(),
                };
                self.context
                    .vector_convert(value, ty, ConversionReason::Explicit)
            })
            .collect::<Result<Vec<_>, _>>()?;
        let Type::Vector {
            element,
            scalable: _,
            ..
        } = operand
        else {
            return Err(ResolveError::Internal("neon vector shape"));
        };
        let Type::Vector {
            element: result_element,
            lanes,
            scalable: _,
            ..
        } = result
        else {
            return Err(ResolveError::Internal("neon result shape"));
        };
        if matches!(
            op,
            NeonOp::Widen | NeonOp::Narrow | NeonOp::MultiplyLong | NeonOp::FloatResize
        ) {
            let mut converted = operands.into_iter().map(|value| {
                self.context.elementwise_conversion(
                    value,
                    Type::Numeric(element),
                    Type::Numeric(result_element),
                    lanes,
                    ConversionReason::Explicit,
                )
            });
            let (Some(left), right) = (converted.next(), converted.next()) else {
                return Err(ResolveError::Internal("neon widen operand count"));
            };
            let (left, right) = (left?, right.transpose()?);
            return Ok(match right {
                Some(right) if op == NeonOp::MultiplyLong => self.value(
                    e,
                    result,
                    ValueKind::Arith {
                        op: ArithOp::Mul,
                        left: Box::new(left),
                        right: Box::new(right),
                        semantics: ArithSema::Integer {
                            overflow: Overflow::Wrap,
                        },
                    },
                ),
                _ => left,
            });
        }
        let float = matches!(element, NumericType::Float(_));
        let signed = matches!(element, NumericType::Integer { signed: true, .. });
        let result_signed = matches!(result_element, NumericType::Integer { signed: true, .. });
        let converted;
        let name = match op {
            NeonOp::Round(name) => name,
            NeonOp::ConvertRounding(mode) => {
                converted = format!(
                    "llvm.aarch64.neon.fcvt{mode}{}",
                    if result_signed { 's' } else { 'u' }
                );
                converted.as_str()
            }
            NeonOp::Abs if float => "llvm.fabs",
            NeonOp::Abs => "llvm.aarch64.neon.abs",
            NeonOp::Max if float => "llvm.aarch64.neon.fmax",
            NeonOp::Max if signed => "llvm.aarch64.neon.smax",
            NeonOp::Max => "llvm.aarch64.neon.umax",
            NeonOp::Min if float => "llvm.aarch64.neon.fmin",
            NeonOp::Min if signed => "llvm.aarch64.neon.smin",
            NeonOp::Min => "llvm.aarch64.neon.umin",
            NeonOp::MaxNum => "llvm.aarch64.neon.fmaxnm",
            NeonOp::MinNum => "llvm.aarch64.neon.fminnm",
            NeonOp::SaturatingAdd if signed => "llvm.aarch64.neon.sqadd",
            NeonOp::SaturatingAdd => "llvm.aarch64.neon.uqadd",
            NeonOp::SaturatingSub if signed => "llvm.aarch64.neon.sqsub",
            NeonOp::SaturatingSub => "llvm.aarch64.neon.uqsub",
            NeonOp::Fma => {
                operands.rotate_left(1);
                "llvm.fma"
            }
            NeonOp::Sqrt => "llvm.sqrt",
            NeonOp::AbsGreater => "llvm.aarch64.neon.facgt",
            NeonOp::ShiftLeft if signed => "llvm.aarch64.neon.sshl",
            NeonOp::ShiftLeft => "llvm.aarch64.neon.ushl",
            NeonOp::Direct(_, unsigned) if !float && !signed => unsigned,
            NeonOp::Direct(name, _) => name,
            NeonOp::Dot if signed => "llvm.aarch64.neon.sdot",
            NeonOp::Dot => "llvm.aarch64.neon.udot",
            _ => return Err(ResolveError::Internal("neon lanewise operation")),
        };
        Ok(self.value(
            e,
            result,
            ValueKind::Intrinsic {
                name: name.into(),
                arguments: operands,
            },
        ))
    }

    fn neon_memory(
        &mut self,
        e: &Expr,
        op: NeonOp,
        signature: QualType,
        vector: Type,
        lane: u32,
        operands: Vec<Value>,
    ) -> Result<Value, ResolveError> {
        let Type::Vector {
            element,
            lanes,
            scalable: _,
            ..
        } = vector
        else {
            return Err(ResolveError::Internal("neon memory vector"));
        };
        let scalar = Type::Numeric(element);
        fn count<T>(_: T) -> ResolveError {
            ResolveError::Internal("neon memory operand count")
        }
        match op {
            NeonOp::Load => {
                let [pointer]: [Value; 1] = operands.try_into().map_err(count)?;
                let place = self.neon_place(e, pointer, &vector, None);
                Ok(self.value(
                    e,
                    vector,
                    ValueKind::Read {
                        place,
                        ordering: None,
                    },
                ))
            }
            NeonOp::Store => {
                let [pointer, value]: [Value; 2] = operands.try_into().map_err(count)?;
                let value = self.context.vector_convert(
                    value,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?;
                let place = self.neon_place(e, pointer, &vector, None);
                Ok(self.neon_store(e, place, value))
            }
            NeonOp::LoadLane => {
                let [pointer, source, _]: [Value; 3] = operands.try_into().map_err(count)?;
                let source = self.context.vector_convert(
                    source,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?;
                let place = self.neon_place(e, pointer, &scalar, None);
                let loaded = self.value(
                    e,
                    scalar,
                    ValueKind::Read {
                        place,
                        ordering: None,
                    },
                );
                let splat = conversion(
                    loaded,
                    vector.clone(),
                    ConversionKind::VectorSplat,
                    ConversionReason::Explicit,
                    ConversionSema::Exact,
                );
                let index = lane % lanes;
                let mask = (0..lanes)
                    .map(|each| Some(if each == index { lanes + each } else { each }))
                    .collect();
                Ok(self.shuffle(e, vector, source, Some(splat), mask))
            }
            NeonOp::StoreLane => {
                let [pointer, source, _]: [Value; 3] = operands.try_into().map_err(count)?;
                let source = self.context.vector_convert(
                    source,
                    vector.clone(),
                    ConversionReason::Explicit,
                )?;
                let index = self.neon_index(e, lane % lanes);
                let value = self.value(
                    e,
                    scalar.clone(),
                    ValueKind::Lane {
                        vector: Box::new(source),
                        index: Box::new(index),
                    },
                );
                let place = self.neon_place(e, pointer, &scalar, None);
                Ok(self.neon_store(e, place, value))
            }
            NeonOp::Load2 => {
                let mut captures = Vec::new();
                let [target, source]: [Place; 2] = self
                    .bind_all(signature, operands, &mut captures)?
                    .try_into()
                    .map_err(count)?;
                let mut parts = Vec::new();
                for odd in 0..2 {
                    let mut halves = Vec::new();
                    for half in 0..2 {
                        let pointer = self.read_place(e, &source);
                        let place = self.neon_place(e, pointer, &vector, Some(half));
                        halves.push(self.value(
                            e,
                            vector.clone(),
                            ValueKind::Read {
                                place,
                                ordering: None,
                            },
                        ));
                    }
                    let [low, high]: [Value; 2] = halves.try_into().map_err(count)?;
                    let mask = (0..lanes).map(|each| Some(2 * each + odd)).collect();
                    let part = self.shuffle(e, vector.clone(), low, Some(high), mask);
                    let pointer = self.read_place(e, &target);
                    let place = self.neon_place(e, pointer, &vector, Some(odd));
                    parts.push(self.neon_store(e, place, part));
                }
                let stored = self.neon_sequence(e, parts);
                Ok(self.captured(e, captures, stored))
            }
            NeonOp::Store2 => {
                let mut captures = Vec::new();
                let [target, low, high]: [Place; 3] = self
                    .bind_all(signature, operands, &mut captures)?
                    .try_into()
                    .map_err(count)?;
                let mut parts = Vec::new();
                for half in 0..2 {
                    let mut sources = Vec::new();
                    for place in [&low, &high] {
                        let read = self.read_place(e, place);
                        sources.push(self.context.vector_convert(
                            read,
                            vector.clone(),
                            ConversionReason::Explicit,
                        )?);
                    }
                    let [first, second]: [Value; 2] = sources.try_into().map_err(count)?;
                    let mask = (0..lanes)
                        .map(|each| Some(half * lanes / 2 + each / 2 + each % 2 * lanes))
                        .collect();
                    let part = self.shuffle(e, vector.clone(), first, Some(second), mask);
                    let pointer = self.read_place(e, &target);
                    let place = self.neon_place(e, pointer, &vector, Some(half));
                    parts.push(self.neon_store(e, place, part));
                }
                let stored = self.neon_sequence(e, parts);
                Ok(self.captured(e, captures, stored))
            }
            _ => Err(ResolveError::Internal("neon memory operation")),
        }
    }

    fn neon_place(&mut self, e: &Expr, pointer: Value, ty: &Type, index: Option<u32>) -> Place {
        let (element, bytes) = match ty {
            Type::Vector {
                element,
                lanes,
                scalable: _,
                ..
            } => (*element, element_bytes(*element) * u64::from(*lanes)),
            Type::Numeric(element) => (*element, element_bytes(*element)),
            #[expect(
                slate::sensitive_wildcard,
                reason = "vectors and scalars give the element; any other pointee is addressed as bytes, like clang's void and record pointers"
            )]
            _ => (NumericType::integer(8, false), 1),
        };
        let align = element_bytes(element);
        let mut pointer = neon_pointer(pointer, ty);
        if let Some(index) = index.filter(|index| *index > 0) {
            let amount = self.neon_index(e, index);
            let pointer_type = pointer.ty.clone();
            pointer = self.value(
                e,
                pointer_type,
                ValueKind::PointerOffset {
                    pointer: Box::new(pointer),
                    amount: Box::new(amount),
                    subtract: false,
                    element: ty.clone(),
                    overflow: Overflow::Wrap,
                },
            );
        }
        Place::new(
            ty.clone(),
            PlaceKind::Deref(Box::new(pointer)),
            Access {
                align: (align < bytes).then_some(align),
                ..Access::default()
            },
        )
    }

    fn neon_store(&mut self, e: &Expr, place: Place, value: Value) -> Value {
        let ty = value.ty.clone();
        let store = self.value(
            e,
            ty,
            ValueKind::Store {
                place,
                value: Box::new(value),
                ordering: None,
            },
        );
        self.neon_sequence(e, vec![store])
    }

    fn neon_sequence(&mut self, e: &Expr, effects: Vec<Value>) -> Value {
        let void = self.value(e, Type::Void, ValueKind::Void);
        effects.into_iter().rev().fold(void, |rest, effect| {
            self.value(
                e,
                Type::Void,
                ValueKind::Sequence {
                    left: Box::new(effect),
                    right: Box::new(rest),
                },
            )
        })
    }

    fn neon_shift_immediate(
        &mut self,
        e: &Expr,
        op: NeonOp,
        vector: Type,
        value: Value,
        amount: u32,
    ) -> Result<Value, ResolveError> {
        let Type::Vector {
            element: element @ NumericType::Integer { width, signed, .. },
            scalable: _,
            ..
        } = vector
        else {
            return Err(ResolveError::Internal("neon shift lane type"));
        };
        let value =
            self.context
                .vector_convert(value, vector.clone(), ConversionReason::Explicit)?;
        let right = op == NeonOp::ShiftRightImmediate;
        let amount = match amount >= width {
            true if right && signed => width - 1,
            true if right => {
                let zero = self.zero(e, &vector)?;
                return Ok(if super::effects::has_effects(&value) {
                    self.value(
                        e,
                        vector,
                        ValueKind::Sequence {
                            left: Box::new(value),
                            right: Box::new(zero),
                        },
                    )
                } else {
                    zero
                });
            }
            _ => amount,
        };
        let amount = self.value(
            e,
            Type::Numeric(element),
            ValueKind::Constant(Number::Integer(amount.into())),
        );
        let amount = conversion(
            amount,
            vector.clone(),
            ConversionKind::VectorSplat,
            ConversionReason::Explicit,
            ConversionSema::Exact,
        );
        let (op, semantics) = if right {
            (
                ArithOp::Shr,
                ArithSema::ShiftRight {
                    fill: if signed {
                        ShiftFill::SignExtend
                    } else {
                        ShiftFill::ZeroExtend
                    },
                    amount_out_of_range: UbPolicy::Undefined,
                },
            )
        } else {
            (
                ArithOp::Shl,
                ArithSema::ShiftLeft {
                    overflow: Overflow::Wrap,
                    amount_out_of_range: UbPolicy::Undefined,
                    negative_left: None,
                },
            )
        };
        Ok(self.value(
            e,
            vector,
            ValueKind::Arith {
                op,
                left: Box::new(value),
                right: Box::new(amount),
                semantics,
            },
        ))
    }

    fn neon_constant(&self, value: &Value) -> Option<u32> {
        super::fold::integer_constant(value, self.types.fold_target())
            .and_then(|value| u32::try_from(value & BigInt::from(u32::MAX)).ok())
    }

    fn neon_index(&mut self, e: &Expr, value: u32) -> Value {
        let int = self.types.ctypes.int();
        self.operand(e, int, ValueKind::Constant(Number::Integer(value.into())))
            .value
    }
}

fn crc_intrinsic(record: &str) -> Option<&'static str> {
    Some(match record {
        "crc32b" => "llvm.aarch64.crc32b",
        "crc32h" => "llvm.aarch64.crc32h",
        "crc32w" => "llvm.aarch64.crc32w",
        "crc32d" => "llvm.aarch64.crc32x",
        "crc32cb" => "llvm.aarch64.crc32cb",
        "crc32ch" => "llvm.aarch64.crc32ch",
        "crc32cw" => "llvm.aarch64.crc32cw",
        "crc32cd" => "llvm.aarch64.crc32cx",
        _ => return None,
    })
}

fn direct_op(name: &str) -> Option<NeonOp> {
    let same = |name: &'static str| Some(NeonOp::Direct(name, name));
    let (stem, suffix) = name.rsplit_once('_')?;
    match (stem, suffix) {
        ("vdot" | "vdotq", "s32" | "u32") => return Some(NeonOp::Dot),
        ("vqrdmlah" | "vqrdmlahq", "s16" | "s32") => return same("llvm.aarch64.neon.sqrdmlah"),
        ("vqrdmlsh" | "vqrdmlshq", "s16" | "s32") => return same("llvm.aarch64.neon.sqrdmlsh"),
        ("vqrdmlahs", "s32") => return Some(NeonOp::Scalar("llvm.aarch64.neon.sqrdmlah")),
        ("vqrdmlshs", "s32") => return Some(NeonOp::Scalar("llvm.aarch64.neon.sqrdmlsh")),
        ("vqrdmlahh", "s16") => return Some(NeonOp::ScalarVector("llvm.aarch64.neon.sqrdmlah")),
        ("vqrdmlshh", "s16") => return Some(NeonOp::ScalarVector("llvm.aarch64.neon.sqrdmlsh")),
        ("vsha1cq", "u32") => return Some(NeonOp::Scalar("llvm.aarch64.crypto.sha1c")),
        ("vsha1mq", "u32") => return Some(NeonOp::Scalar("llvm.aarch64.crypto.sha1m")),
        ("vsha1pq", "u32") => return Some(NeonOp::Scalar("llvm.aarch64.crypto.sha1p")),
        ("vsha1h", "u32") => return Some(NeonOp::Scalar("llvm.aarch64.crypto.sha1h")),
        ("vxarq", "u64") => return Some(NeonOp::Immediate("llvm.aarch64.crypto.xar")),
        ("vsm3tt1aq", "u32") => return Some(NeonOp::Immediate("llvm.aarch64.crypto.sm3tt1a")),
        ("vsm3tt1bq", "u32") => return Some(NeonOp::Immediate("llvm.aarch64.crypto.sm3tt1b")),
        ("vsm3tt2aq", "u32") => return Some(NeonOp::Immediate("llvm.aarch64.crypto.sm3tt2a")),
        ("vsm3tt2bq", "u32") => return Some(NeonOp::Immediate("llvm.aarch64.crypto.sm3tt2b")),
        ("vmaxv" | "vmaxvq", "f16") => return Some(NeonOp::HalfAcross("llvm.aarch64.neon.fmaxv")),
        ("vminv" | "vminvq", "f16") => return Some(NeonOp::HalfAcross("llvm.aarch64.neon.fminv")),
        ("vmaxnmv" | "vmaxnmvq", "f16") => {
            return Some(NeonOp::HalfAcross("llvm.aarch64.neon.fmaxnmv"));
        }
        ("vminnmv" | "vminnmvq", "f16") => {
            return Some(NeonOp::HalfAcross("llvm.aarch64.neon.fminnmv"));
        }
        ("veor3q", _) => {
            return Some(NeonOp::Direct(
                "llvm.aarch64.crypto.eor3s",
                "llvm.aarch64.crypto.eor3u",
            ));
        }
        ("vbcaxq", _) => {
            return Some(NeonOp::Direct(
                "llvm.aarch64.crypto.bcaxs",
                "llvm.aarch64.crypto.bcaxu",
            ));
        }
        _ => {}
    }
    let float = matches!(suffix, "f16" | "f32" | "f64");
    match stem {
        "vaeseq" => same("llvm.aarch64.crypto.aese"),
        "vaesdq" => same("llvm.aarch64.crypto.aesd"),
        "vaesmcq" => same("llvm.aarch64.crypto.aesmc"),
        "vaesimcq" => same("llvm.aarch64.crypto.aesimc"),
        "vsha1su0q" => same("llvm.aarch64.crypto.sha1su0"),
        "vsha1su1q" => same("llvm.aarch64.crypto.sha1su1"),
        "vsha256hq" => same("llvm.aarch64.crypto.sha256h"),
        "vsha256h2q" => same("llvm.aarch64.crypto.sha256h2"),
        "vsha256su0q" => same("llvm.aarch64.crypto.sha256su0"),
        "vsha256su1q" => same("llvm.aarch64.crypto.sha256su1"),
        "vsha512hq" => same("llvm.aarch64.crypto.sha512h"),
        "vsha512h2q" => same("llvm.aarch64.crypto.sha512h2"),
        "vsha512su0q" => same("llvm.aarch64.crypto.sha512su0"),
        "vsha512su1q" => same("llvm.aarch64.crypto.sha512su1"),
        "vrax1q" => same("llvm.aarch64.crypto.rax1"),
        "vsm4eq" => same("llvm.aarch64.crypto.sm4e"),
        "vsm4ekeyq" => same("llvm.aarch64.crypto.sm4ekey"),
        "vsm3partw1q" => same("llvm.aarch64.crypto.sm3partw1"),
        "vsm3partw2q" => same("llvm.aarch64.crypto.sm3partw2"),
        "vsm3ss1q" => same("llvm.aarch64.crypto.sm3ss1"),
        "vcmla" | "vcmlaq" if float => same("llvm.aarch64.neon.vcmla.rot0"),
        "vcmla_rot90" | "vcmlaq_rot90" if float => same("llvm.aarch64.neon.vcmla.rot90"),
        "vcmla_rot180" | "vcmlaq_rot180" if float => same("llvm.aarch64.neon.vcmla.rot180"),
        "vcmla_rot270" | "vcmlaq_rot270" if float => same("llvm.aarch64.neon.vcmla.rot270"),
        "vrnd32x" | "vrnd32xq" if float => same("llvm.aarch64.neon.frint32x"),
        "vrnd32z" | "vrnd32zq" if float => same("llvm.aarch64.neon.frint32z"),
        "vrnd64x" | "vrnd64xq" if float => same("llvm.aarch64.neon.frint64x"),
        "vrnd64z" | "vrnd64zq" if float => same("llvm.aarch64.neon.frint64z"),
        _ => None,
    }
}

fn convert_rounding(name: &str) -> Option<&'static str> {
    let rest = name.strip_prefix("vcvt")?;
    let (mode, rest) = rest.split_at_checked(1)?;
    let rest = rest.strip_prefix('q').unwrap_or(rest);
    if !matches!(rest, "_s32_v" | "_s64_v" | "_u32_v" | "_u64_v") {
        return None;
    }
    Some(match mode {
        "n" => "n",
        "m" => "m",
        "p" => "p",
        "a" => "a",
        _ => return None,
    })
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum NeonShape {
    Same,
    Float,
    Half,
    Double,
    Quarter,
    FloatResize,
    BFloatProduct,
}

fn neon_vector(code: u32, shape: NeonShape) -> Option<(Type, Type)> {
    let unsigned = code & 0x10 != 0;
    let bits = if code & 0x20 != 0 { 128 } else { 64 };
    let poly = matches!(code & 0xf, 4..=6);
    let element = match code & 0xf {
        0 => NumericType::integer(8, !unsigned),
        1 => NumericType::integer(16, !unsigned),
        2 => NumericType::integer(32, !unsigned),
        3 => NumericType::integer(64, !unsigned),
        4 => NumericType::integer(8, false),
        5 => NumericType::integer(16, false),
        6 => NumericType::integer(64, false),
        8 => NumericType::Float(FloatType::F16),
        9 => NumericType::Float(FloatType::F32),
        10 => NumericType::Float(FloatType::F64),
        11 => NumericType::Float(FloatType::BF16),
        _ => return None,
    };
    let width = match element {
        NumericType::Integer { width, .. } => width,
        NumericType::Float(FloatType::F16 | FloatType::BF16) => 16,
        NumericType::Float(FloatType::F32) => 32,
        NumericType::Float(_) => 64,
    };
    let lanes = bits / width;
    let result = Type::vector(element, lanes);
    let signed = matches!(element, NumericType::Integer { signed: true, .. });
    let operand = match (shape, element) {
        (NeonShape::Same, _) => element,
        (NeonShape::FloatResize, NumericType::Float(float @ (FloatType::F16 | FloatType::F32))) => {
            let resized = match float {
                FloatType::F16 => FloatType::F32,
                _ => FloatType::F16,
            };
            return Some((result, Type::vector(NumericType::Float(resized), lanes)));
        }
        (NeonShape::Float, _) if width == 16 => NumericType::Float(FloatType::F16),
        (NeonShape::Float, _) if width == 32 => NumericType::Float(FloatType::F32),
        (NeonShape::Float, _) if width == 64 => NumericType::Float(FloatType::F64),
        (NeonShape::Half, NumericType::Integer { .. }) if width == 16 || (!poly && width > 16) => {
            NumericType::integer(width / 2, signed)
        }
        (NeonShape::Double, NumericType::Integer { .. }) if width <= 32 && bits == 64 => {
            NumericType::integer(width * 2, signed)
        }
        (NeonShape::BFloatProduct, NumericType::Float(FloatType::F32)) => {
            return Some((
                Type::vector(NumericType::Float(FloatType::BF16), lanes * 2),
                result,
            ));
        }
        (NeonShape::Quarter, NumericType::Integer { .. }) if width == 32 => {
            return Some((
                Type::vector(NumericType::integer(8, signed), lanes * 4),
                result,
            ));
        }
        _ => return None,
    };
    Some((Type::vector(operand, lanes), result))
}

fn element_bytes(element: NumericType) -> u64 {
    match element {
        NumericType::Integer { width, .. } => u64::from(width / 8),
        NumericType::Float(FloatType::F16 | FloatType::BF16) => 2,
        NumericType::Float(FloatType::F32) => 4,
        NumericType::Float(_) => 8,
    }
}

fn neon_pointer(pointer: Value, pointee: &Type) -> Value {
    conversion(
        pointer,
        Type::Pointer {
            pointee: Box::new(pointee.clone()),
            is_const: false,
            access: Access::default(),
            space: PointerSpace::Default,
        },
        ConversionKind::PointerCast,
        ConversionReason::Explicit,
        ConversionSema::Exact,
    )
}

const ADD_RET_TYPE: u16 = 1 << 0;
const ADD_1_ARG_TYPE: u16 = 1 << 1;
const ADD_2_ARG_TYPES: u16 = 1 << 2;
const VECTORIZE_RET_TYPE: u16 = 1 << 3;
const VECTORIZE_ARG_TYPES: u16 = 1 << 4;
const INVENT_FLOAT_TYPE: u16 = 1 << 5;
const UNSIGNED_ALTS: u16 = 1 << 6;
const USE_64_BIT_VECTORS: u16 = 1 << 7;
const USE_128_BIT_VECTORS: u16 = 1 << 8;

#[derive(Debug, PartialEq, Eq)]
pub(super) struct NeonMapped {
    builtin: &'static str,
    scalar: bool,
    intrinsic: &'static str,
    signed: Option<&'static str>,
    modifiers: u16,
    swap: bool,
}

struct NeonIntrinsic {
    name: &'static str,
    ret: NeonParam,
    params: &'static [NeonParam],
}

#[derive(Clone, Copy)]
enum NeonParam {
    Overload(usize),
    Extend(usize),
    Trunc(usize),
    Element(usize),
    Fixed(NeonLane, u32),
}

#[derive(Clone, Copy)]
enum NeonLane {
    Int(u32),
    BFloat,
    Float,
    Double,
}

include!("neon_intrinsic_map.rs");

fn lane_parts(ty: &Type) -> Option<(NumericType, Option<u32>)> {
    match ty {
        Type::Numeric(element) => Some((*element, None)),
        Type::Vector {
            element,
            lanes,
            scalable: None,
            ..
        } => Some((*element, Some(*lanes))),
        _ => None,
    }
}

fn with_lanes(element: NumericType, lanes: Option<u32>) -> Type {
    match lanes {
        Some(lanes) => Type::vector(element, lanes),
        None => Type::Numeric(element),
    }
}

fn resized(element: NumericType, wider: bool) -> Option<NumericType> {
    Some(match element {
        NumericType::Integer { width, signed, .. } => {
            NumericType::integer(if wider { width * 2 } else { width / 2 }, signed)
        }
        NumericType::Float(FloatType::F16) if wider => NumericType::Float(FloatType::F32),
        NumericType::Float(FloatType::F32) if wider => NumericType::Float(FloatType::F64),
        NumericType::Float(FloatType::F32) => NumericType::Float(FloatType::F16),
        NumericType::Float(FloatType::F64) if !wider => NumericType::Float(FloatType::F32),
        _ => return None,
    })
}

fn type_bits(ty: &Type) -> Option<u64> {
    let (element, lanes) = lane_parts(ty)?;
    Some(element_bytes(element) * 8 * u64::from(lanes.unwrap_or(1)))
}

fn adaptable(from: &Type, to: &Type) -> bool {
    let (Some(from_bits), Some(to_bits)) = (type_bits(from), type_bits(to)) else {
        return false;
    };
    from_bits == to_bits
        || matches!(
            (lane_parts(from), lane_parts(to)),
            (Some((_, None)), Some((_, Some(_)))) | (Some((_, Some(_))), Some((_, None)))
        )
}

impl Lowerer {
    fn mapped_signature(
        &self,
        mapped: &NeonMapped,
        result: &Type,
        arguments: &[Value],
    ) -> Option<(&'static str, Type, Vec<Type>)> {
        let vector_bits = if mapped.modifiers & USE_64_BIT_VECTORS != 0 {
            64
        } else if mapped.modifiers & USE_128_BIT_VECTORS != 0 {
            128
        } else {
            0
        };
        let vectorized = |ty: &Type| {
            let (element, None) = lane_parts(ty)? else {
                return None;
            };
            let bits = element_bytes(element) as u32 * 8;
            Some(Type::vector(
                element,
                if vector_bits == 0 {
                    1
                } else {
                    vector_bits / bits
                },
            ))
        };
        let (argument, operands, code) = if mapped.scalar {
            (arguments.first()?.ty.clone(), arguments.len(), None)
        } else {
            let code = self.neon_constant(arguments.last()?)?;
            (
                neon_vector(code, NeonShape::Same)?.1,
                arguments.len() - 1,
                Some(code),
            )
        };
        let mut overloads = Vec::new();
        if mapped.modifiers & ADD_RET_TYPE != 0 {
            overloads.push(if mapped.modifiers & VECTORIZE_RET_TYPE != 0 {
                vectorized(result)?
            } else {
                result.clone()
            });
        }
        let argument = if mapped.modifiers & VECTORIZE_ARG_TYPES != 0 {
            vectorized(&argument)?
        } else {
            argument
        };
        if mapped.modifiers & (ADD_1_ARG_TYPE | ADD_2_ARG_TYPES) != 0 {
            overloads.push(argument.clone());
        }
        if mapped.modifiers & ADD_2_ARG_TYPES != 0 {
            overloads.push(argument.clone());
        }
        if mapped.modifiers & INVENT_FLOAT_TYPE != 0 {
            overloads.push(Type::Numeric(NumericType::Float(FloatType::F32)));
        }
        let unsigned = code.is_some_and(|code| code & 0x10 != 0);
        let name = match mapped.signed {
            Some(signed) if mapped.modifiers & UNSIGNED_ALTS != 0 && !unsigned => signed,
            _ => mapped.intrinsic,
        };
        let intrinsic = mapped_intrinsic(name)?;
        let signed = !matches!(
            lane_parts(&argument),
            Some((NumericType::Integer { signed: false, .. }, _))
        );
        let resolve = |param: NeonParam| -> Option<Type> {
            Some(match param {
                NeonParam::Overload(index) => overloads.get(index)?.clone(),
                NeonParam::Extend(index) | NeonParam::Trunc(index) => {
                    let (element, lanes) = lane_parts(overloads.get(index)?)?;
                    with_lanes(
                        resized(element, matches!(param, NeonParam::Extend(_)))?,
                        lanes,
                    )
                }
                NeonParam::Element(index) => Type::Numeric(lane_parts(overloads.get(index)?)?.0),
                NeonParam::Fixed(lane, lanes) => {
                    let element = match lane {
                        NeonLane::Int(width) => NumericType::integer(width, signed),
                        NeonLane::BFloat => NumericType::Float(FloatType::BF16),
                        NeonLane::Float => NumericType::Float(FloatType::F32),
                        NeonLane::Double => NumericType::Float(FloatType::F64),
                    };
                    with_lanes(element, (lanes > 0).then_some(lanes))
                }
            })
        };
        let call = resolve(intrinsic.ret)?;
        let params = intrinsic
            .params
            .iter()
            .map(|&param| resolve(param))
            .collect::<Option<Vec<_>>>()?;
        let usable = params.len() == operands
            && params
                .iter()
                .zip(arguments)
                .all(|(param, argument)| adaptable(&argument.ty, param))
            && adaptable(&call, result);
        usable.then_some((name, call, params))
    }

    #[expect(
        clippy::too_many_arguments,
        reason = "the resolved signature travels from mapped_signature, which must not consume the operands"
    )]
    fn neon_mapped(
        &mut self,
        e: &Expr,
        mapped: &NeonMapped,
        name: &'static str,
        call: Type,
        params: Vec<Type>,
        result: Type,
        mut arguments: Vec<Value>,
    ) -> Result<Value, ResolveError> {
        arguments.truncate(params.len());
        if mapped.swap {
            arguments.swap(0, 1);
        }
        let operands = arguments
            .into_iter()
            .zip(params)
            .map(|(value, param)| self.neon_adapted(e, value, param))
            .collect::<Result<Vec<_>, _>>()?;
        let computed = self.value(
            e,
            call,
            ValueKind::Intrinsic {
                name: name.into(),
                arguments: operands,
            },
        );
        self.neon_adapted(e, computed, result)
    }

    fn neon_adapted(&mut self, e: &Expr, value: Value, to: Type) -> Result<Value, ResolveError> {
        if value.ty == to {
            return Ok(value);
        }
        let (
            Some((from_element, from_lanes)),
            Some((to_element, to_lanes)),
            Some(from_bits),
            Some(to_bits),
        ) = (
            lane_parts(&value.ty),
            lane_parts(&to),
            type_bits(&value.ty),
            type_bits(&to),
        )
        else {
            return Err(ResolveError::Internal("neon mapped operand type"));
        };
        if from_bits == to_bits {
            let kind = match (from_lanes, to_lanes) {
                (Some(_), Some(_)) => ConversionKind::VectorBitCast,
                _ => ConversionKind::BitCast,
            };
            return Ok(conversion(
                value,
                to,
                kind,
                ConversionReason::Explicit,
                ConversionSema::Exact,
            ));
        }
        match (from_lanes, to_lanes) {
            (None, Some(_)) => {
                let element = self.neon_adapted(e, value, Type::Numeric(to_element))?;
                Ok(conversion(
                    element,
                    to,
                    ConversionKind::VectorSplat,
                    ConversionReason::Explicit,
                    ConversionSema::Exact,
                ))
            }
            (Some(_), None) => {
                let index = self.neon_index(e, 0);
                let lane = self.value(
                    e,
                    Type::Numeric(from_element),
                    ValueKind::Lane {
                        vector: Box::new(value),
                        index: Box::new(index),
                    },
                );
                self.neon_adapted(e, lane, to)
            }
            (None, None)
                if matches!(
                    (from_element, to_element),
                    (NumericType::Integer { .. }, NumericType::Integer { .. })
                ) =>
            {
                self.context
                    .emit_arithmetic_conversion(value, to, ConversionReason::Explicit)
            }
            _ => Err(ResolveError::Internal("neon mapped operand type")),
        }
    }
}
