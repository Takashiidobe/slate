use super::builtins::saturate;
use super::{
    ArithOp, BigInt, FastInt, FloatType, Int, Interpreter, Observer, Round, Site, Stop, Type,
    UbKind, Val, ValOutcome, Value, float, int_type, resolve_type, site, unsupported,
};
use slate_ir::{
    ArithSema, ConversionKind, ConversionSema, FixedOverflow, FixedPointType, FixedRounding,
};

fn discard_bits(value: &BigInt, bits: u32, rounding: FixedRounding) -> BigInt {
    match rounding {
        FixedRounding::Down => value >> bits,
        FixedRounding::TowardZero => value / (BigInt::from(1) << bits),
    }
}

fn divide(dividend: &BigInt, divisor: &BigInt, rounding: FixedRounding) -> BigInt {
    let quotient = dividend / divisor;
    let inexact = &quotient * divisor != *dividend;
    let negative = dividend.sign() != divisor.sign();
    if rounding == FixedRounding::Down && inexact && negative {
        quotient - 1
    } else {
        quotient
    }
}

impl<'m> Interpreter<'m> {
    fn fixed_point(&self, ty: &Type) -> Result<FixedPointType, Stop> {
        match resolve_type(self.module, ty)? {
            Type::FixedPoint(fixed) => Ok(*fixed),
            other => unsupported(format!("fixed-point operand of type {other}")),
        }
    }

    fn fixed_result(
        &self,
        ty: &Type,
        exact: BigInt,
        overflow: FixedOverflow,
        at: Site,
    ) -> ValOutcome {
        let ty = int_type(self.module, ty)?;
        let value = match overflow {
            _ if ty.fits(&exact) => exact,
            FixedOverflow::Saturate => saturate(ty, exact),
            FixedOverflow::Undefined => {
                return Err(Stop::Ub {
                    kind: UbKind::FixedPointOverflow,
                    at,
                });
            }
        };
        Ok(Some(Val::Int(FastInt::from_int(&Int::new(value, ty)))))
    }

    pub(super) fn fixed_arith(
        &mut self,
        value: &'m Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let ArithSema::FixedPoint {
            overflow, rounding, ..
        } = semantics
        else {
            return unsupported(format!("fixed-point {op} with {semantics:?}"));
        };
        let at = site(value, op);
        let fixed = self.fixed_point(&value.ty)?;
        let left = self.int(left, obs)?.to_bigint();
        let right = self.int(right, obs)?.to_bigint();
        let exact = match op {
            ArithOp::Add => left + right,
            ArithOp::Sub => left - right,
            ArithOp::Mul => discard_bits(&(left * right), fixed.scale, rounding),
            ArithOp::Div => {
                if right == BigInt::from(0) {
                    return Err(Stop::Ub {
                        kind: UbKind::DivisionByZero,
                        at,
                    });
                }
                divide(&(left << fixed.scale), &right, rounding)
            }
            ArithOp::Shl | ArithOp::Shr => {
                let amount = match u32::try_from(right) {
                    Ok(amount) if amount < fixed.width => amount,
                    _ => {
                        return Err(Stop::Ub {
                            kind: UbKind::ShiftAmount,
                            at,
                        });
                    }
                };
                if op == ArithOp::Shl {
                    left << amount
                } else {
                    discard_bits(&left, amount, rounding)
                }
            }
            _ => return unsupported(format!("fixed-point {op}")),
        };
        self.fixed_result(&value.ty, exact, overflow, at)
    }

    pub(super) fn fixed_neg(
        &mut self,
        value: &'m Value,
        operand: &'m Value,
        overflow: FixedOverflow,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let operand = self.int(operand, obs)?.to_bigint();
        self.fixed_result(&value.ty, -operand, overflow, site(value, "neg"))
    }

    pub(super) fn fixed_conversion(
        &mut self,
        value: &'m Value,
        kind: ConversionKind,
        operand: &'m Value,
        semantics: ConversionSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, kind);
        let (overflow, rounding) = match semantics {
            ConversionSema::FixedPoint { overflow, rounding } => (overflow, rounding),
            _ => (FixedOverflow::Undefined, FixedRounding::Down),
        };
        let exact = match kind {
            ConversionKind::IntToFixed => {
                let to = self.fixed_point(&value.ty)?;
                self.int(operand, obs)?.to_bigint() << to.scale
            }
            ConversionKind::FixedToInt => {
                let from = self.fixed_point(&operand.ty)?;
                let bits = self.int(operand, obs)?.to_bigint();
                discard_bits(&bits, from.scale, rounding)
            }
            ConversionKind::FixedConvert => {
                let from = self.fixed_point(&operand.ty)?;
                let to = self.fixed_point(&value.ty)?;
                let bits = self.int(operand, obs)?.to_bigint();
                match from.scale.checked_sub(to.scale) {
                    Some(dropped) => discard_bits(&bits, dropped, rounding),
                    None => bits << (to.scale - from.scale),
                }
            }
            ConversionKind::FloatToFixed => {
                let to = self.fixed_point(&value.ty)?;
                let operand = self.float(operand, obs)?;
                let nearest = Round::NearestTiesToEven;
                let wide = float::convert_float(operand, FloatType::F128, nearest)?;
                let scaled = float::scale(wide, to.scale as i32, nearest)?;
                match float::integral_part(scaled)? {
                    Some(exact) => exact,
                    None if overflow == FixedOverflow::Saturate => {
                        let ty = int_type(self.module, &value.ty)?;
                        if operand.is_nan() {
                            BigInt::from(0)
                        } else if float::classify(slate_ir::FloatClassTest::SignBit, operand)? {
                            ty.min()
                        } else {
                            ty.max()
                        }
                    }
                    None => {
                        return Err(Stop::Ub {
                            kind: UbKind::FixedPointOverflow,
                            at,
                        });
                    }
                }
            }
            ConversionKind::FixedToFloat => {
                let from = self.fixed_point(&operand.ty)?;
                let format = self.float_type(&value.ty)?;
                let round = match semantics {
                    ConversionSema::Floating(floating) => self.effective_round(floating.rounding),
                    _ => Round::NearestTiesToEven,
                };
                let bits = self.int(operand, obs)?.to_int();
                let unscaled = float::int_to_float(&bits, format, round)?;
                let scaled = float::scale(unscaled, -(from.scale as i32), round)?;
                return Ok(Some(Val::Float(scaled)));
            }
            _ => return unsupported(format!("conversion {kind}")),
        };
        self.fixed_result(&value.ty, exact, overflow, at)
    }
}
