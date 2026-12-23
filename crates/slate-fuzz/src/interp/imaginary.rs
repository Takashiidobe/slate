use super::{
    ArithOp, ArithSema, Byte, CompareOp, ConversionKind, FastInt, FloatVal, Interpreter, Observer,
    Round, Stop, Type, Val, ValOutcome, Value, float, resolve_type, site, unsupported,
};

impl<'m> Interpreter<'m> {
    pub(super) fn is_imaginary(&self, ty: &Type) -> Result<bool, Stop> {
        Ok(matches!(resolve_type(self.module, ty)?, Type::Imaginary(_)))
    }

    /// The real and the imaginary part; a part the domain lacks is `None`.
    fn parts(
        &mut self,
        operand: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<[Option<FloatVal>; 2], Stop> {
        match resolve_type(self.module, &operand.ty)? {
            Type::Complex(_) => {
                let at = site(operand, "read");
                let shape = self.components(&operand.ty)?;
                let bytes = self.component_bytes(operand, obs)?;
                let mut part = |index| match self.forced_component(&shape, &bytes, index, &at)? {
                    Val::Float(part) => Ok(Some(part)),
                    _ => unsupported("imaginary arithmetic with an integer"),
                };
                Ok([part(0)?, part(1)?])
            }
            Type::Imaginary(_) => Ok([None, Some(self.float(operand, obs)?)]),
            _ => Ok([Some(self.float(operand, obs)?), None]),
        }
    }

    /// Arithmetic with an imaginary operand, by the tables of C23 G.5.
    pub(super) fn imaginary_arith(
        &mut self,
        value: &'m Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let (floating, range) = match semantics {
            ArithSema::Floating { floating, .. } => (floating, None),
            ArithSema::ComplexFloating { floating, range } => (floating, Some(range)),
            _ => return unsupported(format!("imaginary {op} with {semantics:?}")),
        };
        let round = self.effective_round(floating.rounding);
        let left = self.parts(left, obs)?;
        let right = self.parts(right, obs)?;
        let calc = |l, r| float::arith(op, l, r, round);
        let result = match (op, left, right) {
            (ArithOp::Add | ArithOp::Sub, _, _) => {
                let mut sum = [None; 2];
                for (sum, sides) in sum.iter_mut().zip(left.into_iter().zip(right)) {
                    *sum = match sides {
                        (Some(l), Some(r)) => Some(calc(l, r)?),
                        (None, Some(r)) if op == ArithOp::Sub => Some(float::neg(r)?),
                        (l, r) => l.or(r),
                    };
                }
                sum
            }
            (ArithOp::Mul, [None, Some(y)], [a, b]) | (ArithOp::Mul, [a, b], [None, Some(y)]) => {
                let real = b.map(|b| float::neg(calc(b, y)?)).transpose()?;
                [real, a.map(|a| calc(a, y)).transpose()?]
            }
            (ArithOp::Div, [a, b], [None, Some(y)]) => {
                let imaginary = a.map(|a| float::neg(calc(a, y)?)).transpose()?;
                [b.map(|b| calc(b, y)).transpose()?, imaginary]
            }
            (ArithOp::Div, [None, Some(y)], [Some(c), None]) => [None, Some(calc(y, c)?)],
            (ArithOp::Div, [None, Some(y)], [Some(c), Some(d)]) => {
                let Some(range) = range else {
                    return unsupported("complex division without a range");
                };
                let zero = FloatVal::zero(y.format);
                float::complex_mul_div(op, [zero, y], [c, d], range, round)?.map(Some)
            }
            _ => return unsupported(format!("imaginary {op}")),
        };
        self.imaginary_value(value, result)
    }

    fn imaginary_value(&mut self, value: &Value, parts: [Option<FloatVal>; 2]) -> ValOutcome {
        if !matches!(resolve_type(self.module, &value.ty)?, Type::Complex(_)) {
            return match parts {
                [Some(part), None] | [None, Some(part)] => Ok(Some(Val::Float(part))),
                _ => unsupported(format!("imaginary result of type {}", value.ty)),
            };
        }
        let at = site(value, "complex");
        let shape = self.components(&value.ty)?;
        let mut bytes = shape.buffer();
        bytes.fill(Byte::zero());
        for (index, part) in parts.into_iter().enumerate() {
            if let Some(part) = part {
                self.put_component(&shape, &mut bytes, index, &Val::Float(part), &at)?;
            }
        }
        Ok(Some(Val::Bytes(bytes)))
    }

    /// Compares operands of which at least one is imaginary. A part that only
    /// one side has is compared with zero.
    pub(super) fn imaginary_compare(
        &mut self,
        value: &'m Value,
        op: CompareOp,
        left: &'m Value,
        right: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let left = self.parts(left, obs)?;
        let right = self.parts(right, obs)?;
        let mut equal = true;
        for sides in left.into_iter().zip(right) {
            let (l, r) = match sides {
                (Some(l), Some(r)) => (l, r),
                (Some(part), None) | (None, Some(part)) => (part, FloatVal::zero(part.format)),
                (None, None) => continue,
            };
            equal &= float::compare(CompareOp::Eq, l, r)?;
        }
        let truth = match op {
            CompareOp::Eq => equal,
            CompareOp::Ne => !equal,
            _ => return unsupported("ordered imaginary comparison"),
        };
        let ty = self.int_type(&value.ty)?;
        Ok(Some(Val::Int(FastInt::truth(truth, ty))))
    }

    pub(super) fn imaginary_conversion(
        &mut self,
        value: &'m Value,
        kind: ConversionKind,
        operand: &'m Value,
        round: Round,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let [_, imaginary] = self.parts(operand, obs)?;
        match (kind, imaginary) {
            (ConversionKind::RealToImaginary | ConversionKind::ImaginaryToReal, _) => {
                let zero = FloatVal::zero(self.float_type(&value.ty)?);
                Ok(Some(Val::Float(zero)))
            }
            (ConversionKind::ImaginaryToComplex, imaginary) => {
                self.imaginary_value(value, [None, imaginary])
            }
            (_, Some(imaginary)) => {
                let to = self.float_type(&value.ty)?;
                float::convert_float(imaginary, to, round).map(|part| Some(Val::Float(part)))
            }
            _ => unsupported(format!("conversion {kind}")),
        }
    }
}
