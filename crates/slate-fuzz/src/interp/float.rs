use super::decimal;
use super::memory::{Byte, resolve_type};
use super::{Int, IntType, Site, Stop, UbKind, unsupported};
use num_bigint::BigInt;
use rustc_apfloat::ieee::{
    BFloatS, DoubleS, HalfS, IeeeFloat, QuadS, Semantics, SingleS, X87DoubleExtendedS,
};
use rustc_apfloat::{Float, FloatConvert, Round, Status};
use slate_ir::target_info::Endian;
use slate_ir::{
    ArithOp, CompareOp, ComplexRange, FloatClassTest, FloatType, Module, NumericType, Type,
};
use std::cmp::Ordering;
use std::fmt;

macro_rules! dispatch_format_bool {
    ($val:expr, $f:ident => $body:expr) => {
        match $val.format {
            FloatType::BF16 => {
                let $f = IeeeFloat::<BFloatS>::from_bits($val.bits);
                $body
            }
            FloatType::F16 => {
                let $f = IeeeFloat::<HalfS>::from_bits($val.bits);
                $body
            }
            FloatType::F32 => {
                let $f = IeeeFloat::<SingleS>::from_bits($val.bits);
                $body
            }
            FloatType::F64 => {
                let $f = IeeeFloat::<DoubleS>::from_bits($val.bits);
                $body
            }
            FloatType::F80 => {
                let $f = IeeeFloat::<X87DoubleExtendedS>::from_bits($val.bits);
                $body
            }
            FloatType::F128 => {
                let $f = IeeeFloat::<QuadS>::from_bits($val.bits);
                $body
            }
            FloatType::D32 | FloatType::D64 | FloatType::D128 => false,
        }
    };
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FloatVal {
    pub format: FloatType,
    pub bits: u128,
}

impl FloatVal {
    pub fn new(format: FloatType, bits: u128) -> Self {
        let width = bit_width(format);
        let mask = if width >= 128 {
            u128::MAX
        } else {
            (1u128 << width) - 1
        };
        Self {
            format,
            bits: bits & mask,
        }
    }

    pub fn zero(format: FloatType) -> Self {
        Self { format, bits: 0 }
    }

    pub fn is_nan(self) -> bool {
        if self.format.is_decimal() {
            return decimal::classify(FloatClassTest::Nan, self);
        }
        dispatch_format_bool!(self, f => f.is_nan())
    }

    pub fn is_zero(self) -> bool {
        if self.format.is_decimal() {
            return decimal::classify(FloatClassTest::Zero, self);
        }
        dispatch_format_bool!(self, f => f.is_zero())
    }

    pub fn is_true(self) -> bool {
        !self.is_zero()
    }

    pub fn same_for_refinement(self, other: Self) -> bool {
        if self.format != other.format {
            return false;
        }
        if self.is_nan() && other.is_nan() {
            return true;
        }
        self.bits == other.bits
    }
}

impl fmt::Display for FloatVal {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        if self.format.is_decimal() {
            return write!(f, "{} {}", self.format, decimal::literal(*self));
        }
        if self.is_nan() {
            return write!(f, "{} nan", self.format);
        }
        let hex_digits = (bit_width(self.format) / 4) as usize;
        write!(f, "{} 0x{:0hex_digits$x}", self.format, self.bits)
    }
}

pub fn bit_width(format: FloatType) -> u32 {
    match format {
        FloatType::BF16 | FloatType::F16 => 16,
        FloatType::F32 | FloatType::D32 => 32,
        FloatType::F64 | FloatType::D64 => 64,
        FloatType::F80 => 80,
        FloatType::F128 | FloatType::D128 => 128,
    }
}

pub fn value_bytes(format: FloatType) -> usize {
    (bit_width(format) as usize).div_ceil(8)
}

pub fn float_type(module: &Module, ty: &Type) -> Result<FloatType, Stop> {
    match resolve_type(module, ty)? {
        Type::Numeric(NumericType::Float(format)) | Type::Imaginary(format) => Ok(*format),
        other => unsupported(format!("non-float type {other}")),
    }
}

// Generic dispatch helper for all supported IEEE binary float formats.
macro_rules! dispatch_format {
    ($format:expr, $S:ident => $body:expr) => {
        match $format {
            FloatType::BF16 => {
                type $S = BFloatS;
                $body
            }
            FloatType::F16 => {
                type $S = HalfS;
                $body
            }
            FloatType::F32 => {
                type $S = SingleS;
                $body
            }
            FloatType::F64 => {
                type $S = DoubleS;
                $body
            }
            FloatType::F80 => {
                type $S = X87DoubleExtendedS;
                $body
            }
            FloatType::F128 => {
                type $S = QuadS;
                $body
            }
            FloatType::D32 | FloatType::D64 | FloatType::D128 => {
                return unsupported(format!("decimal float type {}", $format));
            }
        }
    };
}

fn minimum<S: Semantics>(a: IeeeFloat<S>, b: IeeeFloat<S>, propagate_nan: bool) -> IeeeFloat<S> {
    if a.is_nan() || b.is_nan() {
        if propagate_nan {
            return if a.is_nan() { a } else { b };
        }
        return if a.is_nan() { b } else { a };
    }
    if a.is_zero() && b.is_zero() {
        return if a.is_negative() { a } else { b };
    }
    if a.partial_cmp(&b) == Some(Ordering::Less) {
        a
    } else {
        b
    }
}

fn maximum<S: Semantics>(a: IeeeFloat<S>, b: IeeeFloat<S>, propagate_nan: bool) -> IeeeFloat<S> {
    if a.is_nan() || b.is_nan() {
        if propagate_nan {
            return if a.is_nan() { a } else { b };
        }
        return if a.is_nan() { b } else { a };
    }
    if a.is_zero() && b.is_zero() {
        return if a.is_negative() { b } else { a };
    }
    if a.partial_cmp(&b) == Some(Ordering::Greater) {
        a
    } else {
        b
    }
}

pub fn arith(op: ArithOp, left: FloatVal, right: FloatVal, round: Round) -> Result<FloatVal, Stop> {
    if left.format != right.format {
        return unsupported(format!(
            "mismatched float operands {} and {}",
            left.format, right.format
        ));
    }
    let format = left.format;
    if format.is_decimal() {
        return decimal::arith(op, left, right);
    }
    dispatch_format!(format, S => {
        let a = IeeeFloat::<S>::from_bits(left.bits);
        let b = IeeeFloat::<S>::from_bits(right.bits);
        let result = match op {
            ArithOp::Add => a.add_r(b, round).value,
            ArithOp::Sub => a.sub_r(b, round).value,
            ArithOp::Mul => a.mul_r(b, round).value,
            ArithOp::Div => a.div_r(b, round).value,
            ArithOp::MinNum => a.min(b),
            ArithOp::MaxNum => a.max(b),
            ArithOp::Minimum => minimum(a, b, true),
            ArithOp::Maximum => maximum(a, b, true),
            ArithOp::MinimumNum => minimum(a, b, false),
            ArithOp::MaximumNum => maximum(a, b, false),
            other => return unsupported(format!("float op {other}")),
        };
        Ok(FloatVal::new(format, result.to_bits()))
    })
}

pub(super) fn complex_mul_div(
    op: ArithOp,
    left: [FloatVal; 2],
    right: [FloatVal; 2],
    range: ComplexRange,
    round: Round,
) -> Result<[FloatVal; 2], Stop> {
    let format = left[0].format;
    if left.iter().chain(&right).any(|v| v.format != format) {
        return unsupported("mismatched complex float formats");
    }
    dispatch_format!(format, S => {
        let [a, b] = left.map(|v| IeeeFloat::<S>::from_bits(v.bits));
        let [c, d] = right.map(|v| IeeeFloat::<S>::from_bits(v.bits));
        let result = match op {
            ArithOp::Mul => complex_mul([a, b], [c, d], range == ComplexRange::Full, round),
            ArithOp::Div => complex_div([a, b], [c, d], range, round),
            _ => return unsupported(format!("complex float op {op}")),
        };
        Ok(result.map(|v| FloatVal::new(format, v.to_bits())))
    })
}

fn complex_mul<S: Semantics>(
    [mut a, mut b]: [IeeeFloat<S>; 2],
    [mut c, mut d]: [IeeeFloat<S>; 2],
    full: bool,
    round: Round,
) -> [IeeeFloat<S>; 2] {
    let (ac, bd, ad, bc) = (
        a.mul_r(c, round).value,
        b.mul_r(d, round).value,
        a.mul_r(d, round).value,
        b.mul_r(c, round).value,
    );
    let (re, im) = (ac.sub_r(bd, round).value, ad.add_r(bc, round).value);
    if !full || !(re.is_nan() && im.is_nan()) {
        return [re, im];
    }
    let unit = |v: IeeeFloat<S>| {
        let magnitude = if v.is_infinite() {
            IeeeFloat::<S>::from_u128(1).value
        } else {
            IeeeFloat::<S>::ZERO
        };
        magnitude.copy_sign(v)
    };
    let zero_nan = |v: IeeeFloat<S>| {
        if v.is_nan() {
            IeeeFloat::<S>::ZERO.copy_sign(v)
        } else {
            v
        }
    };
    let mut recalc = false;
    if a.is_infinite() || b.is_infinite() {
        a = unit(a);
        b = unit(b);
        c = zero_nan(c);
        d = zero_nan(d);
        recalc = true;
    }
    if c.is_infinite() || d.is_infinite() {
        c = unit(c);
        d = unit(d);
        a = zero_nan(a);
        b = zero_nan(b);
        recalc = true;
    }
    if !recalc && [ac, bd, ad, bc].iter().any(|v| v.is_infinite()) {
        a = zero_nan(a);
        b = zero_nan(b);
        c = zero_nan(c);
        d = zero_nan(d);
        recalc = true;
    }
    if !recalc {
        return [re, im];
    }
    let inf = IeeeFloat::<S>::INFINITY;
    [
        inf.mul_r(
            a.mul_r(c, round)
                .value
                .sub_r(b.mul_r(d, round).value, round)
                .value,
            round,
        )
        .value,
        inf.mul_r(
            a.mul_r(d, round)
                .value
                .add_r(b.mul_r(c, round).value, round)
                .value,
            round,
        )
        .value,
    ]
}

fn complex_div<S: Semantics>(
    [a, b]: [IeeeFloat<S>; 2],
    [mut c, mut d]: [IeeeFloat<S>; 2],
    range: ComplexRange,
    round: Round,
) -> [IeeeFloat<S>; 2] {
    let add = |x: IeeeFloat<S>, y| x.add_r(y, round).value;
    let sub = |x: IeeeFloat<S>, y| x.sub_r(y, round).value;
    let mul = |x: IeeeFloat<S>, y| x.mul_r(y, round).value;
    let div = |x: IeeeFloat<S>, y| x.div_r(y, round).value;
    if range == ComplexRange::Improved {
        if matches!(
            c.abs().partial_cmp(&d.abs()),
            None | Some(Ordering::Greater)
        ) {
            let r = div(d, c);
            let den = add(c, mul(r, d));
            return [div(add(a, mul(b, r)), den), div(sub(b, mul(a, r)), den)];
        }
        let r = div(c, d);
        let den = add(d, mul(r, c));
        return [div(add(mul(a, r), b), den), div(sub(mul(b, r), a), den)];
    }
    let numerators = |a, b, c, d| [add(mul(a, c), mul(b, d)), sub(mul(b, c), mul(a, d))];
    if range == ComplexRange::Basic {
        let den = add(mul(c, c), mul(d, d));
        return numerators(a, b, c, d).map(|part| div(part, den));
    }
    let max = c.abs().max(d.abs());
    let mut exponent = 0;
    if max.is_finite() && !max.is_zero() {
        exponent = max.ilogb();
        c = c.scalbn_r(-exponent, round);
        d = d.scalbn_r(-exponent, round);
    }
    let den = add(mul(c, c), mul(d, d));
    let [re, im] = numerators(a, b, c, d).map(|part| div(part, den).scalbn_r(-exponent, round));
    if !(re.is_nan() && im.is_nan()) {
        return [re, im];
    }
    let inf = IeeeFloat::<S>::INFINITY;
    let unit = |v: IeeeFloat<S>| {
        let magnitude = if v.is_infinite() {
            IeeeFloat::<S>::from_u128(1).value
        } else {
            IeeeFloat::<S>::ZERO
        };
        magnitude.copy_sign(v)
    };
    if den.is_zero() && (!a.is_nan() || !b.is_nan()) {
        let inf = inf.copy_sign(c);
        return [mul(inf, a), mul(inf, b)];
    }
    if (a.is_infinite() || b.is_infinite()) && c.is_finite() && d.is_finite() {
        return numerators(unit(a), unit(b), c, d).map(|part| mul(inf, part));
    }
    if max.is_infinite() && a.is_finite() && b.is_finite() {
        return numerators(a, b, unit(c), unit(d)).map(|part| mul(IeeeFloat::<S>::ZERO, part));
    }
    [re, im]
}

pub fn fma(a: FloatVal, b: FloatVal, c: FloatVal, round: Round) -> Result<FloatVal, Stop> {
    if a.format != b.format || a.format != c.format {
        return unsupported("mismatched fma operand formats");
    }
    let format = a.format;
    dispatch_format!(format, S => {
        let x = IeeeFloat::<S>::from_bits(a.bits);
        let y = IeeeFloat::<S>::from_bits(b.bits);
        let z = IeeeFloat::<S>::from_bits(c.bits);
        let result = x.mul_add_r(y, z, round).value;
        Ok(FloatVal::new(format, result.to_bits()))
    })
}

pub fn neg(operand: FloatVal) -> Result<FloatVal, Stop> {
    let format = operand.format;
    if format.is_decimal() {
        return Ok(decimal::neg(operand));
    }
    dispatch_format!(format, S => {
        let x = IeeeFloat::<S>::from_bits(operand.bits);
        Ok(FloatVal::new(format, (-x).to_bits()))
    })
}

pub fn compare(op: CompareOp, left: FloatVal, right: FloatVal) -> Result<bool, Stop> {
    if left.format != right.format {
        return unsupported(format!(
            "mismatched float comparison {} and {}",
            left.format, right.format
        ));
    }
    if left.format.is_decimal() {
        return Ok(decimal::compare(op, left, right));
    }
    dispatch_format!(left.format, S => {
        let a = IeeeFloat::<S>::from_bits(left.bits);
        let b = IeeeFloat::<S>::from_bits(right.bits);
        let ord = a.partial_cmp(&b);
        Ok(match op {
            CompareOp::Eq => ord == Some(Ordering::Equal),
            CompareOp::Ne => ord != Some(Ordering::Equal),
            CompareOp::Lt => ord == Some(Ordering::Less),
            CompareOp::Le => matches!(ord, Some(Ordering::Less | Ordering::Equal)),
            CompareOp::Gt => ord == Some(Ordering::Greater),
            CompareOp::Ge => matches!(ord, Some(Ordering::Greater | Ordering::Equal)),
        })
    })
}

pub fn classify(test: FloatClassTest, operand: FloatVal) -> Result<bool, Stop> {
    if operand.format.is_decimal() {
        return Ok(decimal::classify(test, operand));
    }
    dispatch_format!(operand.format, S => {
        let x = IeeeFloat::<S>::from_bits(operand.bits);
        Ok(match test {
            FloatClassTest::Nan => x.is_nan(),
            FloatClassTest::Infinite => x.is_infinite(),
            FloatClassTest::Finite => x.is_finite(),
            FloatClassTest::Normal => x.is_normal(),
            FloatClassTest::Subnormal => x.is_denormal(),
            FloatClassTest::Zero => x.is_zero(),
            FloatClassTest::Signaling => x.is_signaling(),
            FloatClassTest::SignBit => x.is_negative(),
        })
    })
}

pub fn convert_float(val: FloatVal, to: FloatType, round: Round) -> Result<FloatVal, Stop> {
    if val.format == to {
        return Ok(val);
    }
    match (val.format.is_decimal(), to.is_decimal()) {
        (true, true) => return Ok(decimal::convert(val, to)),
        (true, false) => return decimal_to_binary(val, to),
        (false, true) => return binary_to_decimal(val, to),
        (false, false) => {}
    }
    fn conv<S: Semantics, T: Semantics>(bits: u128, to: FloatType, round: Round) -> FloatVal
    where
        IeeeFloat<S>: FloatConvert<IeeeFloat<T>>,
    {
        let mut loses_info = false;
        let out: IeeeFloat<T> = IeeeFloat::<S>::from_bits(bits)
            .convert_r(round, &mut loses_info)
            .value;
        FloatVal::new(to, out.to_bits())
    }
    dispatch_format!(val.format, S => {
        dispatch_format!(to, T => {
            Ok(conv::<S, T>(val.bits, to, round))
        })
    })
}

// libgcc converts to the nearest value whatever the binary rounding mode is
fn decimal_to_binary(val: FloatVal, to: FloatType) -> Result<FloatVal, Stop> {
    dispatch_format!(to, S => {
        let negative = classify(FloatClassTest::SignBit, val)?;
        let x = if val.is_nan() {
            IeeeFloat::<S>::qnan(None).copy_sign(if negative {
                -IeeeFloat::<S>::ZERO
            } else {
                IeeeFloat::<S>::ZERO
            })
        } else {
            let round = Round::NearestTiesToEven;
            match IeeeFloat::<S>::from_str_r(&decimal::literal(val), round) {
                Ok(parsed) => parsed.value,
                Err(error) => return unsupported(format!("decimal conversion: {error:?}")),
            }
        };
        Ok(FloatVal::new(to, x.to_bits()))
    })
}

fn binary_to_decimal(val: FloatVal, to: FloatType) -> Result<FloatVal, Stop> {
    let negative = classify(FloatClassTest::SignBit, val)?;
    if val.is_nan() {
        return Ok(decimal::nan(negative, false, to));
    }
    if classify(FloatClassTest::Infinite, val)? {
        return Ok(decimal::infinity(negative, to));
    }
    if val.is_zero() {
        let zero = decimal::from_scaled(&BigInt::from(0), 0, to);
        return Ok(if negative { decimal::neg(zero) } else { zero });
    }
    let exponent = dispatch_format!(val.format, S => {
        IeeeFloat::<S>::from_bits(val.bits).ilogb() - S::PRECISION as i32 + 1
    });
    let scaled = scale(val, -exponent, Round::NearestTiesToEven)?;
    let Some(significand) = integral_part(scaled)? else {
        return unsupported("significand of a non-finite value");
    };
    let zeros = significand.trailing_zeros().unwrap_or(0);
    let significand = significand >> zeros;
    let exponent = exponent + zeros as i32;
    let power = exponent.unsigned_abs();
    Ok(if exponent >= 0 {
        decimal::from_scaled(&(significand << power), 0, to)
    } else {
        decimal::from_scaled(&(significand * BigInt::from(5).pow(power)), exponent, to)
    })
}

pub fn int_to_float(int: &Int, to: FloatType, round: Round) -> Result<FloatVal, Stop> {
    if to.is_decimal() {
        return Ok(decimal::from_scaled(&int.value, 0, to));
    }
    if int.ty.width > 128 {
        return wide_to_float(&int.value, to, round);
    }
    dispatch_format!(to, S => {
        let out = if int.ty.signed {
            let v = i128::try_from(&int.value)
                .map_err(|_| Stop::Unsupported("signed int out of i128 range".to_owned()))?;
            IeeeFloat::<S>::from_i128_r(v, round).value
        } else {
            let v = u128::try_from(&int.value)
                .map_err(|_| Stop::Unsupported("unsigned int out of u128 range".to_owned()))?;
            IeeeFloat::<S>::from_u128_r(v, round).value
        };
        Ok(FloatVal::new(to, out.to_bits()))
    })
}

pub fn float_to_int(val: FloatVal, ty: IntType, at: Site) -> Result<Int, Stop> {
    if ty.boolean {
        return Ok(Int::new(BigInt::from(val.is_true() as u8), ty));
    }
    if ty.width > 128 || val.format.is_decimal() {
        return match integral_part(val)? {
            Some(exact) if ty.fits(&exact) => Ok(Int::new(exact, ty)),
            _ => Err(Stop::Ub {
                kind: UbKind::FloatToIntOverflow,
                at,
            }),
        };
    }
    dispatch_format!(val.format, S => {
        let f = IeeeFloat::<S>::from_bits(val.bits);
        if f.is_nan() || f.is_infinite() {
            return Err(Stop::Ub {
                kind: UbKind::FloatToIntOverflow,
                at,
            });
        }
        let mut is_exact = true;
        let exact = if ty.signed {
            let v = f.to_i128_r(ty.width as usize, Round::TowardZero, &mut is_exact);
            if v.status.contains(Status::INVALID_OP) {
                return Err(Stop::Ub {
                    kind: UbKind::FloatToIntOverflow,
                    at,
                });
            }
            BigInt::from(v.value)
        } else {
            let v = f.to_u128_r(ty.width as usize, Round::TowardZero, &mut is_exact);
            if v.status.contains(Status::INVALID_OP) {
                return Err(Stop::Ub {
                    kind: UbKind::FloatToIntOverflow,
                    at,
                });
            }
            BigInt::from(v.value)
        };
        if !ty.fits(&exact) {
            return Err(Stop::Ub {
                kind: UbKind::FloatToIntOverflow,
                at,
            });
        }
        Ok(Int::new(exact, ty))
    })
}

const CHUNK_BITS: u64 = 120;

fn wide_to_float(value: &BigInt, to: FloatType, round: Round) -> Result<FloatVal, Stop> {
    let excess = value.bits().saturating_sub(CHUNK_BITS);
    let mut magnitude = value.magnitude() >> excess;
    if (&magnitude << excess) != *value.magnitude() {
        magnitude.set_bit(0, true);
    }
    let leading = BigInt::from_biguint(value.sign(), magnitude);
    let leading = i128::try_from(leading)
        .map_err(|_| Stop::Unsupported("wide integer conversion".to_owned()))?;
    let exponent = i32::try_from(excess)
        .map_err(|_| Stop::Unsupported("wide integer conversion".to_owned()))?;
    dispatch_format!(to, S => {
        let out = IeeeFloat::<S>::from_i128_r(leading, round).value;
        Ok(FloatVal::new(to, out.scalbn_r(exponent, round).to_bits()))
    })
}

/// The value rounded toward zero, or `None` for an infinity or a NaN.
pub fn integral_part(val: FloatVal) -> Result<Option<BigInt>, Stop> {
    if val.format.is_decimal() {
        return Ok(decimal::integral_part(val));
    }
    dispatch_format!(val.format, S => {
        let x = IeeeFloat::<S>::from_bits(val.bits);
        if !x.is_finite() {
            return Ok(None);
        }
        let excess = if x.is_zero() { 0 } else { (x.ilogb() - CHUNK_BITS as i32).max(0) };
        let mut exact = true;
        let scaled = x.scalbn(-excess).to_i128_r(128, Round::TowardZero, &mut exact).value;
        Ok(Some(BigInt::from(scaled) << excess))
    })
}

pub fn sqrt(val: FloatVal, round: Round) -> Result<FloatVal, Stop> {
    dispatch_format!(val.format, S => {
        let x = IeeeFloat::<S>::from_bits(val.bits);
        if x.is_nan() || x.is_zero() || (x.is_infinite() && !x.is_negative()) {
            return Ok(val);
        }
        if x.is_negative() {
            return Ok(FloatVal::new(val.format, IeeeFloat::<S>::NAN.to_bits()));
        }
        let precision = S::PRECISION as i32;
        let mut exponent = x.ilogb() - (precision - 1);
        let mut exact = true;
        let mantissa = x.scalbn(-exponent).to_u128_r(128, Round::TowardZero, &mut exact).value;
        let mut shift = precision + 6;
        if (exponent - shift) % 2 != 0 {
            shift += 1;
        }
        let scaled = num_bigint::BigUint::from(mantissa) << shift;
        exponent -= shift;
        let mut root = scaled.sqrt();
        if &root * &root != scaled {
            root.set_bit(0, true);
        }
        let root = u128::try_from(root)
            .map_err(|_| Stop::Unsupported("square root".to_owned()))?;
        let root = IeeeFloat::<S>::from_u128_r(root, round).value;
        Ok(FloatVal::new(val.format, root.scalbn(exponent / 2).to_bits()))
    })
}

pub fn scale(val: FloatVal, exponent: i32, round: Round) -> Result<FloatVal, Stop> {
    dispatch_format!(val.format, S => {
        let x = IeeeFloat::<S>::from_bits(val.bits);
        Ok(FloatVal::new(val.format, x.scalbn_r(exponent, round).to_bits()))
    })
}

pub fn remainder(x: FloatVal, y: FloatVal, nearest: bool) -> Result<FloatVal, Stop> {
    if x.format != y.format {
        return unsupported("mismatched remainder operand formats");
    }
    dispatch_format!(x.format, S => {
        let (a, b) = (IeeeFloat::<S>::from_bits(x.bits), IeeeFloat::<S>::from_bits(y.bits));
        let result = if nearest { a.ieee_rem(b) } else { a.c_fmod(b) };
        Ok(FloatVal::new(x.format, result.value.to_bits()))
    })
}

pub fn copy_sign(magnitude: FloatVal, sign: Option<FloatVal>) -> Result<FloatVal, Stop> {
    if magnitude.format.is_decimal() {
        return Ok(decimal::copy_sign(magnitude, sign));
    }
    dispatch_format!(magnitude.format, S => {
        let x = IeeeFloat::<S>::from_bits(magnitude.bits).abs();
        let result = match sign {
            Some(sign) => x.copy_sign(IeeeFloat::<S>::from_bits(sign.bits)),
            None => x,
        };
        Ok(FloatVal::new(magnitude.format, result.to_bits()))
    })
}

pub fn round_to_integral(val: FloatVal, round: Round) -> Result<FloatVal, Stop> {
    dispatch_format!(val.format, S => {
        let x = IeeeFloat::<S>::from_bits(val.bits);
        Ok(FloatVal::new(val.format, x.round_to_integral(round).value.to_bits()))
    })
}

/// `sum + left[0] * right[0] + left[1] * right[1]` as `BFDOT` computes it:
/// rounded to odd, with subnormals flushed to zero and the default NaN.
pub fn bfloat_dot(
    sum: FloatVal,
    left: [FloatVal; 2],
    right: [FloatVal; 2],
) -> Result<FloatVal, Stop> {
    type Single = IeeeFloat<SingleS>;
    let flush = |x: Single| {
        if x.is_denormal() {
            Single::ZERO.copy_sign(x)
        } else {
            x
        }
    };
    let single = |val: FloatVal| -> Result<Single, Stop> {
        let val = convert_float(val, FloatType::F32, Round::NearestTiesToEven)?;
        Ok(flush(Single::from_bits(val.bits)))
    };
    let to_odd = |result: rustc_apfloat::StatusAnd<Single>| {
        let value = result.value;
        if value.is_nan() {
            Single::NAN
        } else if result.status.contains(Status::OVERFLOW) {
            Single::INFINITY.copy_sign(value)
        } else if result.status.contains(Status::INEXACT) {
            flush(Single::from_bits(value.to_bits() | 1))
        } else {
            flush(value)
        }
    };
    let product = |index: usize| -> Result<Single, Stop> {
        let (l, r) = (single(left[index])?, single(right[index])?);
        Ok(to_odd(l.mul_r(r, Round::TowardZero)))
    };
    let products = to_odd(product(0)?.add_r(product(1)?, Round::TowardZero));
    let result = to_odd(single(sum)?.add_r(products, Round::TowardZero));
    Ok(FloatVal::new(FloatType::F32, result.to_bits()))
}

pub fn encode_float(val: FloatVal, size: usize, endian: Endian) -> Vec<Byte> {
    let val_len = value_bytes(val.format);
    let mut raw = val.bits.to_le_bytes()[..val_len].to_vec();
    if endian == Endian::Big {
        raw.reverse();
    }
    let mut out: Vec<Byte> = raw.into_iter().map(Byte::bits).collect();
    if out.len() < size {
        if endian == Endian::Little {
            out.resize(size, Byte::UNINIT);
        } else {
            let mut pad = vec![Byte::UNINIT; size - out.len()];
            pad.extend(out);
            out = pad;
        }
    }
    out
}

pub fn decode_float(
    bytes: &[Byte],
    format: FloatType,
    endian: Endian,
    at: Site,
) -> Result<FloatVal, Stop> {
    let val_len = value_bytes(format);
    if bytes.len() < val_len {
        return unsupported(format!("short buffer for {format}"));
    }
    let slice = if endian == Endian::Little {
        &bytes[..val_len]
    } else {
        &bytes[bytes.len() - val_len..]
    };
    let mut raw = [0u8; 16];
    for (i, &byte) in slice.iter().enumerate() {
        match byte {
            Byte::Bits { value, init: 0xFF } => raw[i] = value,
            _ => {
                return Err(Stop::Ub {
                    kind: UbKind::UninitializedRead,
                    at,
                });
            }
        }
    }
    if endian == Endian::Big {
        raw[..val_len].reverse();
    }
    let bits = u128::from_le_bytes(raw);
    Ok(FloatVal::new(format, bits))
}

pub fn float_edges(format: FloatType) -> Vec<FloatVal> {
    dispatch_format_edges(format)
}

fn dispatch_format_edges(format: FloatType) -> Vec<FloatVal> {
    fn build<S: Semantics>(format: FloatType) -> Vec<FloatVal> {
        let one = IeeeFloat::<S>::from_u128(1).value;
        let two = IeeeFloat::<S>::from_u128(2).value;
        let half = (one / two).value;
        let small = IeeeFloat::<S>::from_bits(1);
        let norm = IeeeFloat::<S>::smallest_normalized();
        let largest = IeeeFloat::<S>::largest();
        let vals = [
            IeeeFloat::<S>::ZERO,
            -IeeeFloat::<S>::ZERO,
            small,
            -small,
            norm,
            -norm,
            half,
            -half,
            one,
            -one,
            two,
            -two,
            largest,
            -largest,
            IeeeFloat::<S>::INFINITY,
            -IeeeFloat::<S>::INFINITY,
            IeeeFloat::<S>::qnan(None),
        ];
        let mut out: Vec<FloatVal> = vals
            .into_iter()
            .map(|v| FloatVal::new(format, v.to_bits()))
            .collect();
        out.sort_by_key(|v| v.bits);
        out.dedup();
        out
    }
    match format {
        FloatType::BF16 => build::<BFloatS>(format),
        FloatType::F16 => build::<HalfS>(format),
        FloatType::F32 => build::<SingleS>(format),
        FloatType::F64 => build::<DoubleS>(format),
        FloatType::F80 => build::<X87DoubleExtendedS>(format),
        FloatType::F128 => build::<QuadS>(format),
        FloatType::D32 | FloatType::D64 | FloatType::D128 => decimal::edges(format),
    }
}

#[cfg(test)]
mod complex_tests {
    use super::*;

    #[test]
    fn complex_operations_cover_all_binary_formats() {
        fn check<S: Semantics>(format: FloatType) {
            let f = |n| FloatVal::new(format, IeeeFloat::<S>::from_u128(n).value.to_bits());
            let left = [f(4), f(2)];
            let right = [f(6), f(3)];
            let product = complex_mul_div(
                ArithOp::Mul,
                left,
                right,
                ComplexRange::Full,
                Round::NearestTiesToEven,
            )
            .unwrap();
            assert_eq!(product, [f(18), f(24)]);
            let quotient = complex_mul_div(
                ArithOp::Div,
                product,
                right,
                ComplexRange::Full,
                Round::NearestTiesToEven,
            )
            .unwrap();
            assert_eq!(quotient, left);
        }
        check::<BFloatS>(FloatType::BF16);
        check::<HalfS>(FloatType::F16);
        check::<SingleS>(FloatType::F32);
        check::<DoubleS>(FloatType::F64);
        check::<X87DoubleExtendedS>(FloatType::F80);
        check::<QuadS>(FloatType::F128);
    }

    #[test]
    fn complex_multiply_obeys_rounding() {
        let f = |bits| FloatVal::new(FloatType::F32, bits);
        let left = [f(0x3f800000), f(0x33800000)];
        let right = [f(0x3f800000), f(0x3f800000)];
        for range in [
            ComplexRange::Basic,
            ComplexRange::Improved,
            ComplexRange::Full,
        ] {
            let nearest =
                complex_mul_div(ArithOp::Mul, left, right, range, Round::NearestTiesToEven)
                    .unwrap();
            let up =
                complex_mul_div(ArithOp::Mul, left, right, range, Round::TowardPositive).unwrap();
            assert_eq!(nearest[1].bits, 0x3f800000);
            assert_eq!(up[1].bits, 0x3f800001);
        }
    }

    #[test]
    fn full_division_scales_with_environment_rounding() {
        let f = |bits| FloatVal::new(FloatType::F32, bits);
        let left = [f(1), f(0)];
        let right = [f(0x40000000), f(0)];
        let nearest = complex_mul_div(
            ArithOp::Div,
            left,
            right,
            ComplexRange::Full,
            Round::NearestTiesToEven,
        )
        .unwrap();
        let up = complex_mul_div(
            ArithOp::Div,
            left,
            right,
            ComplexRange::Full,
            Round::TowardPositive,
        )
        .unwrap();
        assert_eq!(nearest[0].bits, 0);
        assert_eq!(up[0].bits, 1);
    }
}
