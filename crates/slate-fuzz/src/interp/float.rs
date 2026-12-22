use super::memory::{Byte, resolve_type};
use super::{Int, IntType, Site, Stop, UbKind, unsupported};
use num_bigint::BigInt;
use rustc_apfloat::ieee::{
    BFloatS, DoubleS, HalfS, IeeeFloat, QuadS, Semantics, SingleS, X87DoubleExtendedS,
};
use rustc_apfloat::{Float, FloatConvert, Round, Status};
use slate_ir::target_info::Endian;
use slate_ir::{ArithOp, CompareOp, FloatClassTest, FloatType, Module, NumericType, Type};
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
        dispatch_format_bool!(self, f => f.is_nan())
    }

    pub fn is_zero(self) -> bool {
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
        Type::Numeric(NumericType::Float(format)) => {
            if format.is_decimal() {
                unsupported(format!("decimal float type {format}"))
            } else {
                Ok(*format)
            }
        }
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

pub fn int_to_float(int: &Int, to: FloatType, round: Round) -> Result<FloatVal, Stop> {
    if int.ty.width > 128 {
        return unsupported(format!("int_to_float from {}-bit integer", int.ty.width));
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
    if ty.width > 128 {
        return unsupported(format!("float_to_int to {}-bit integer", ty.width));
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
            Byte::Undef => return unsupported("read of an undefined vector lane"),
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
        FloatType::D32 | FloatType::D64 | FloatType::D128 => Vec::new(),
    }
}
