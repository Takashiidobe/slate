use super::*;
use rustc_apfloat::{Float, ieee::BFloatS};

const SINGLE: ir::NumericType = ir::NumericType::Float(ir::FloatType::F32);

fn support_call(name: &str, args: Vec<Expr>) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var(format!("slate_support::bf16::{name}").into())),
        args,
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}

pub(super) fn bf16_from_bits(bits: u16) -> Expr {
    support_call(
        "from_bits",
        vec![Expr::Value(rust::RustValue::TypedUInt(
            bits.into(),
            Prim::U16,
        ))],
    )
}

pub(super) fn bf16_from_bits_expr(bits: Expr) -> Expr {
    support_call("from_bits", vec![bits])
}

pub(super) fn bf16_to_bits(value: Expr) -> Expr {
    support_call("to_bits", vec![value])
}

const BITS: ir::NumericType = ir::NumericType::Integer {
    signed: false,
    width: 16,
    bit_precise: false,
};

fn converted(value: &ir::Value, kind: ir::ConversionKind, ty: ir::Type) -> ir::Value {
    ir::Value {
        ty,
        node: value.node.derive(ValueKind::Convert {
            kind,
            operand: Box::new(value.clone()),
            reason: ir::ConversionReason::Explicit,
            semantics: ir::ConversionSema::Exact,
        }),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn is_bf16(&self, ty: &ir::Type) -> bool {
        matches!(
            self.tables.resolve_type(ty),
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::BF16))
        )
    }

    pub(super) fn bf16_lanes(&self, ty: &ir::Type) -> Option<u32> {
        match self.tables.resolve_type(ty) {
            ir::Type::Vector {
                element: ir::NumericType::Float(ir::FloatType::BF16),
                lanes,
                ..
            } => Some(*lanes),
            _ => None,
        }
    }

    pub(super) fn bf16_lane_bits(&self, place: &ir::Place) -> Option<ir::Place> {
        (matches!(
            place.kind,
            PlaceKind::Lane { .. } | PlaceKind::Swizzle { .. }
        ) && (self.is_bf16(&place.ty) || self.bf16_lanes(&place.ty).is_some()))
        .then(|| ir::Place {
            ty: match self.bf16_lanes(&place.ty) {
                Some(lanes) => ir::Type::vector(BITS, lanes),
                None => ir::Type::Numeric(BITS),
            },
            ..place.clone()
        })
    }

    fn widened(&self, value: &ir::Value) -> ir::Value {
        let ty = match self.bf16_lanes(&value.ty) {
            Some(lanes) => ir::Type::vector(SINGLE, lanes),
            None => ir::Type::Numeric(SINGLE),
        };
        converted(value, ir::ConversionKind::FloatWiden, ty)
    }

    pub(super) fn lower_bf16_value(&mut self, value: &ir::Value) -> Result<Option<Expr>> {
        let derived = |kind| ir::Value {
            ty: value.ty.clone(),
            node: value.node.derive(kind),
        };
        Ok(Some(match &value.node.value {
            ValueKind::Constant(Number::FloatBits(bits)) if self.is_bf16(&value.ty) => {
                bf16_from_bits(*bits as u16)
            }
            ValueKind::Read {
                place,
                ordering: None,
            } if self.is_bf16(&value.ty)
                && let Some(bits) = self.bf16_lane_bits(place) =>
            {
                let read = ir::Value {
                    ty: bits.ty.clone(),
                    node: value.node.derive(ValueKind::Read {
                        place: bits,
                        ordering: None,
                    }),
                };
                support_call("from_bits", vec![self.lower_value(&read)?])
            }
            ValueKind::Lane { vector, index } if self.is_bf16(&value.ty) => support_call(
                "from_bits",
                vec![Expr::Index {
                    base: Box::new(self.lower_value(vector)?),
                    index: Box::new(self.lower_index(index)?),
                }],
            ),
            ValueKind::Aggregate { members, zero_fill }
                if let Some(lanes) = self.bf16_lanes(&value.ty) =>
            {
                let members = members
                    .iter()
                    .map(|member| ir::AggregateMember {
                        target: member.target,
                        value: converted(
                            &member.value,
                            ir::ConversionKind::BitCast,
                            ir::Type::Numeric(BITS),
                        ),
                    })
                    .collect();
                self.lower_value(&ir::Value {
                    ty: ir::Type::vector(BITS, lanes),
                    node: value.node.derive(ValueKind::Aggregate {
                        members,
                        zero_fill: *zero_fill,
                    }),
                })?
            }
            ValueKind::Convert { kind, operand, .. }
                if self.bf16_lanes(&value.ty).is_some()
                    || self.bf16_lanes(&operand.ty).is_some() =>
            {
                return self.lower_bf16_lane_conversion(value, *kind, operand);
            }
            ValueKind::Convert { kind, operand, .. }
                if self.is_bf16(&value.ty) || self.is_bf16(&operand.ty) =>
            {
                self.lower_bf16_conversion(value, *kind, operand)?
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } if self.bf16_lanes(&value.ty).is_some() => {
                let wide = ir::Value {
                    ty: self.widened(value).ty,
                    node: value.node.derive(ValueKind::Arith {
                        op: *op,
                        left: Box::new(self.widened(left)),
                        right: Box::new(self.widened(right)),
                        semantics: *semantics,
                    }),
                };
                self.lower_value(&converted(
                    &wide,
                    ir::ConversionKind::FloatNarrow,
                    value.ty.clone(),
                ))?
            }
            ValueKind::Unary {
                op: ir::UnaryArithOp::Neg,
                operand,
                ..
            } if self.is_bf16(&value.ty) => Expr::Unary {
                op: rust::UnaryOp::Neg,
                expr: Box::new(self.lower_value(operand)?),
            },
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } if self.bf16_lanes(&value.ty).is_some() => {
                let wide = ir::Value {
                    ty: self.widened(value).ty,
                    node: value.node.derive(ValueKind::Unary {
                        op: *op,
                        operand: Box::new(self.widened(operand)),
                        semantics: *semantics,
                    }),
                };
                self.lower_value(&converted(
                    &wide,
                    ir::ConversionKind::FloatNarrow,
                    value.ty.clone(),
                ))?
            }
            ValueKind::Compare {
                op,
                left,
                right,
                exceptions,
                reason,
            } if self.is_bf16(&left.ty) || self.bf16_lanes(&left.ty).is_some() => self
                .lower_value(&derived(ValueKind::Compare {
                    op: *op,
                    left: Box::new(self.widened(left)),
                    right: Box::new(self.widened(right)),
                    exceptions: *exceptions,
                    reason: *reason,
                }))?,
            ValueKind::FloatClass { operand, test } if self.is_bf16(&operand.ty) => self
                .lower_value(&derived(ValueKind::FloatClass {
                    operand: Box::new(self.widened(operand)),
                    test: *test,
                }))?,
            _ => return Ok(None),
        }))
    }

    fn lower_bf16_conversion(
        &mut self,
        value: &ir::Value,
        kind: ir::ConversionKind,
        operand: &ir::Value,
    ) -> Result<Expr> {
        let (from, to) = (
            self.tables.resolve_type(&operand.ty).clone(),
            self.tables.resolve_type(&value.ty).clone(),
        );
        if from == to {
            return self.lower_value(operand);
        }
        if kind == ir::ConversionKind::BitCast {
            let lowered = self.lower_value(operand)?;
            return Ok(if self.is_bf16(&to) {
                support_call(
                    "from_bits",
                    vec![Expr::cast(lowered, rust::Type::Prim(Prim::U16))],
                )
            } else {
                Expr::cast(bf16_to_bits(lowered), self.lower_type(&to)?)
            });
        }
        if self.is_bf16(&to) {
            if kind != ir::ConversionKind::BitCast
                && let Some(folded) = self.tables.fold_float::<BFloatS>(value)
            {
                return Ok(bf16_from_bits(folded.to_bits() as u16));
            }
            let lowered = self.lower_value(operand)?;
            return Ok(match from {
                ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => {
                    support_call("from_f32", vec![lowered])
                }
                ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => {
                    support_call("from_f64", vec![lowered])
                }
                ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F16)) => support_call(
                    "from_f32",
                    vec![Expr::cast(lowered, rust::Type::Prim(Prim::F32))],
                ),
                ir::Type::Numeric(ir::NumericType::Integer { signed: true, .. }) => support_call(
                    "from_i128",
                    vec![Expr::cast(lowered, rust::Type::Prim(Prim::I128))],
                ),
                ir::Type::Numeric(ir::NumericType::Integer { signed: false, .. })
                | ir::Type::Bool => support_call(
                    "from_u128",
                    vec![Expr::cast(lowered, rust::Type::Prim(Prim::U128))],
                ),
                _ => return Err(unsupported_value(value)),
            });
        }
        let lowered = self.lower_value(operand)?;
        let single = support_call("to_f32", vec![lowered]);
        Ok(match to {
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => single,
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => {
                Expr::cast(single, rust::Type::Prim(Prim::F64))
            }
            ir::Type::Numeric(
                ir::NumericType::Float(ir::FloatType::F16 | ir::FloatType::F128)
                | ir::NumericType::Integer { .. },
            ) => Expr::cast(single, self.lower_type(&to)?),
            _ => return Err(unsupported_value(value)),
        })
    }

    fn lower_bf16_lane_conversion(
        &mut self,
        value: &ir::Value,
        kind: ir::ConversionKind,
        operand: &ir::Value,
    ) -> Result<Option<Expr>> {
        let target = self.tables.resolve_type(&value.ty).clone();
        let source = self.tables.resolve_type(&operand.ty).clone();
        let element = |ty: &ir::Type| match ty {
            ir::Type::Vector { element, .. } => Some(*element),
            _ => None,
        };
        Ok(Some(match kind {
            ir::ConversionKind::VectorSplat if self.is_bf16(&source) => {
                let bits = support_call("to_bits", vec![self.lower_value(operand)?]);
                Expr::Call {
                    func: Box::new(Expr::var("core::simd::Simd::splat".into())),
                    args: vec![bits],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }
            }
            ir::ConversionKind::FloatWiden | ir::ConversionKind::FloatToInt
                if self.bf16_lanes(&source).is_some() =>
            {
                if element(&target) == Some(SINGLE) && kind == ir::ConversionKind::FloatWiden {
                    support_call("lanes_to_f32", vec![self.lower_value(operand)?])
                } else {
                    self.lower_value(&converted(&self.widened(operand), kind, value.ty.clone()))?
                }
            }
            ir::ConversionKind::FloatNarrow | ir::ConversionKind::IntToFloat
                if self.bf16_lanes(&target).is_some() =>
            {
                let lanes = self.bf16_lanes(&target).unwrap_or_default();
                let (helper, wide) = match element(&source) {
                    Some(ir::NumericType::Float(ir::FloatType::F32)) => ("lanes_from_f32", None),
                    Some(ir::NumericType::Float(ir::FloatType::F64)) => ("lanes_from_f64", None),
                    Some(ir::NumericType::Float(ir::FloatType::F16))
                    | Some(ir::NumericType::Integer { width: ..=16, .. }) => {
                        ("lanes_from_f32", Some(SINGLE))
                    }
                    Some(ir::NumericType::Integer { width: ..=32, .. }) => (
                        "lanes_from_f64",
                        Some(ir::NumericType::Float(ir::FloatType::F64)),
                    ),
                    _ => return Err(unsupported_value(value)),
                };
                let source = match wide {
                    Some(wide) => {
                        let kind = match element(&source) {
                            Some(ir::NumericType::Integer { .. }) => ir::ConversionKind::IntToFloat,
                            _ => ir::ConversionKind::FloatWiden,
                        };
                        self.lower_value(&converted(operand, kind, ir::Type::vector(wide, lanes)))?
                    }
                    None => self.lower_value(operand)?,
                };
                support_call(helper, vec![source])
            }
            _ => return Ok(None),
        }))
    }
}
