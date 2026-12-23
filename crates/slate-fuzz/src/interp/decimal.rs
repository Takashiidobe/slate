//! Decimal floats in the binary integer (BID) encoding, which gcc uses on every
//! target that slate supports.
use super::{ArithOp, BigInt, CompareOp, FloatVal, Stop, unsupported};
use num_bigint::Sign;
use slate_ir::{FloatClassTest, FloatType};
use std::cmp::Ordering;

struct Format {
    width: u32,
    digits: u32,
    exponent_bits: u32,
    bias: i32,
}

impl Format {
    fn of(format: FloatType) -> Self {
        let (width, digits, exponent_bits, bias) = match format {
            FloatType::D32 => (32, 7, 8, 101),
            FloatType::D64 => (64, 16, 10, 398),
            _ => (128, 34, 14, 6176),
        };
        Self {
            width,
            digits,
            exponent_bits,
            bias,
        }
    }

    fn coefficient_bits(&self) -> u32 {
        self.width - 1 - self.exponent_bits
    }

    fn smallest_exponent(&self) -> i32 {
        -self.bias
    }

    fn largest_exponent(&self) -> i32 {
        3 * (1 << (self.exponent_bits - 2)) - 1 - self.bias
    }

    fn payload_digits(&self) -> u32 {
        self.digits - 1
    }
}

#[derive(Clone)]
enum Decimal {
    Nan {
        negative: bool,
        signaling: bool,
        payload: u128,
    },
    Infinite {
        negative: bool,
    },
    Finite {
        negative: bool,
        coefficient: BigInt,
        exponent: i32,
    },
}

const DEFAULT_NAN: Decimal = Decimal::Nan {
    negative: false,
    signaling: false,
    payload: 0,
};

fn power(exponent: u32) -> BigInt {
    BigInt::from(10).pow(exponent)
}

fn is_zero(value: &BigInt) -> bool {
    value.sign() == Sign::NoSign
}

fn digit_count(value: &BigInt) -> i32 {
    if is_zero(value) {
        return 0;
    }
    value.magnitude().to_string().len() as i32
}

fn decode(value: FloatVal) -> Decimal {
    let format = Format::of(value.format);
    let negative = value.bits >> (format.width - 1) != 0;
    let below_sign = |bits: u32| (value.bits >> (format.width - 1 - bits)) & ((1 << bits) - 1);
    match below_sign(5) {
        0b11110 => return Decimal::Infinite { negative },
        0b11111 => {
            let payload = value.bits & ((1 << (format.coefficient_bits() - 3)) - 1);
            let canonical = BigInt::from(payload) < power(format.payload_digits());
            return Decimal::Nan {
                negative,
                signaling: below_sign(6) & 1 != 0,
                payload: if canonical { payload } else { 0 },
            };
        }
        _ => {}
    }
    let bits = format.coefficient_bits();
    let (exponent, coefficient) = if below_sign(2) == 0b11 {
        let low = value.bits & ((1 << (bits - 2)) - 1);
        let exponent = below_sign(format.exponent_bits + 2) & ((1 << format.exponent_bits) - 1);
        (exponent, (0b100 << (bits - 2)) | low)
    } else {
        let low = value.bits & ((1 << bits) - 1);
        (below_sign(format.exponent_bits), low)
    };
    let coefficient = BigInt::from(coefficient);
    Decimal::Finite {
        negative,
        coefficient: if coefficient < power(format.digits) {
            coefficient
        } else {
            BigInt::from(0)
        },
        exponent: exponent as i32 - format.bias,
    }
}

fn encode(value: &Decimal, to: FloatType) -> FloatVal {
    let format = Format::of(to);
    let sign = |negative: bool| u128::from(negative) << (format.width - 1);
    let top = |pattern: u128, bits: u32| pattern << (format.width - 1 - bits);
    let bits = match value {
        Decimal::Infinite { negative } => sign(*negative) | top(0b11110, 5),
        Decimal::Nan {
            negative,
            signaling,
            payload,
        } => sign(*negative) | top(0b11_1110 | u128::from(*signaling), 6) | payload,
        Decimal::Finite {
            negative,
            coefficient,
            exponent,
        } => {
            let coefficient = u128::try_from(coefficient).unwrap_or(0);
            let exponent = (exponent + format.bias) as u128;
            let width = format.coefficient_bits();
            let rest = if coefficient >> width == 0 {
                (exponent << width) | coefficient
            } else {
                let low = coefficient & ((1 << (width - 2)) - 1);
                top(0b11, 2) | (exponent << (width - 2)) | low
            };
            sign(*negative) | rest
        }
    };
    FloatVal::new(to, bits)
}

/// Rounds `coefficient * 10^exponent` to the nearest value of the format, ties
/// to even. `sticky` says that the exact value is slightly larger.
fn rounded(
    negative: bool,
    mut coefficient: BigInt,
    mut exponent: i32,
    sticky: bool,
    to: FloatType,
) -> FloatVal {
    let format = Format::of(to);
    let digits = format.digits as i32;
    let excess = digit_count(&coefficient) - digits;
    let dropped = excess.max(format.smallest_exponent() - exponent).max(0);
    if dropped > 0 {
        let unit = power(dropped as u32);
        let doubled: BigInt = (&coefficient % &unit) * 2;
        coefficient /= &unit;
        exponent += dropped;
        let up = match doubled.cmp(&unit) {
            Ordering::Less => false,
            Ordering::Equal => sticky || coefficient.bit(0),
            Ordering::Greater => true,
        };
        if up {
            coefficient += 1;
            if coefficient == power(format.digits) {
                coefficient /= 10;
                exponent += 1;
            }
        }
    }
    let largest = format.largest_exponent();
    if exponent > largest {
        let padding = exponent - largest;
        if is_zero(&coefficient) {
            exponent = largest;
        } else if digit_count(&coefficient) + padding <= digits {
            coefficient *= power(padding as u32);
            exponent = largest;
        } else {
            return encode(&Decimal::Infinite { negative }, to);
        }
    }
    let value = Decimal::Finite {
        negative,
        coefficient,
        exponent,
    };
    encode(&value, to)
}

fn quieted(value: Decimal) -> Decimal {
    match value {
        Decimal::Nan {
            negative, payload, ..
        } => Decimal::Nan {
            negative,
            signaling: false,
            payload,
        },
        other => other,
    }
}

fn signed(negative: bool, value: BigInt) -> BigInt {
    if negative { -value } else { value }
}

/// Both values as integers in units of the smaller exponent.
fn aligned(left: (BigInt, i32), right: (BigInt, i32)) -> (BigInt, BigInt, i32) {
    let exponent = left.1.min(right.1);
    let scale = |(value, own): (BigInt, i32)| value * power((own - exponent) as u32);
    (scale(left), scale(right), exponent)
}

fn add(left: Decimal, right: Decimal, to: FloatType) -> FloatVal {
    match (left, right) {
        (Decimal::Infinite { negative }, Decimal::Infinite { negative: other })
            if negative != other =>
        {
            encode(&DEFAULT_NAN, to)
        }
        (infinite @ Decimal::Infinite { .. }, _) | (_, infinite @ Decimal::Infinite { .. }) => {
            encode(&infinite, to)
        }
        (
            Decimal::Finite {
                negative: left_negative,
                coefficient: left,
                exponent: left_exponent,
            },
            Decimal::Finite {
                negative: right_negative,
                coefficient: right,
                exponent: right_exponent,
            },
        ) => {
            let (left, right, exponent) = aligned(
                (signed(left_negative, left), left_exponent),
                (signed(right_negative, right), right_exponent),
            );
            let sum = left + right;
            let negative = match sum.sign() {
                Sign::Minus => true,
                Sign::NoSign => left_negative && right_negative,
                Sign::Plus => false,
            };
            let magnitude = BigInt::from(sum.magnitude().clone());
            rounded(negative, magnitude, exponent, false, to)
        }
        _ => encode(&DEFAULT_NAN, to),
    }
}

fn divide(
    negative: bool,
    (dividend, dividend_exponent): (BigInt, i32),
    (divisor, divisor_exponent): (BigInt, i32),
    to: FloatType,
) -> FloatVal {
    let preferred = dividend_exponent - divisor_exponent;
    match (is_zero(&dividend), is_zero(&divisor)) {
        (true, true) => return encode(&DEFAULT_NAN, to),
        (false, true) => return encode(&Decimal::Infinite { negative }, to),
        (true, false) => return rounded(negative, dividend, preferred, false, to),
        (false, false) => {}
    }
    let digits = Format::of(to).digits as i32;
    let extra = (digits + 1 + digit_count(&divisor) - digit_count(&dividend)).max(0);
    let dividend = dividend * power(extra as u32);
    let mut quotient = &dividend / &divisor;
    let mut exponent = preferred - extra;
    let inexact = &quotient * &divisor != dividend;
    while !inexact && exponent < preferred && is_zero(&(&quotient % 10)) {
        quotient /= 10;
        exponent += 1;
    }
    rounded(negative, quotient, exponent, inexact, to)
}

pub(super) fn arith(op: ArithOp, left: FloatVal, right: FloatVal) -> Result<FloatVal, Stop> {
    let to = left.format;
    if to != right.format {
        return unsupported("mismatched decimal operands");
    }
    let (a, b) = (decode(left), decode(right));
    if let ArithOp::MinNum | ArithOp::MaxNum = op {
        return Ok(match compare_values(&a, &b) {
            None if matches!(a, Decimal::Nan { .. }) => right,
            None => left,
            Some(Ordering::Greater) if op == ArithOp::MinNum => right,
            Some(Ordering::Less) if op == ArithOp::MaxNum => right,
            Some(_) => left,
        });
    }
    let nan = [&a, &b]
        .into_iter()
        .find(|value| matches!(value, Decimal::Nan { .. }));
    if let Some(nan) = nan {
        return Ok(encode(&quieted(nan.clone()), to));
    }
    let negative = is_negative(left) != is_negative(right);
    Ok(match op {
        ArithOp::Add => add(a, b, to),
        ArithOp::Sub => add(a, decode(neg(right)), to),
        ArithOp::Mul | ArithOp::Div => match (a, b) {
            (
                Decimal::Finite {
                    coefficient: left,
                    exponent: left_exponent,
                    ..
                },
                Decimal::Finite {
                    coefficient: right,
                    exponent: right_exponent,
                    ..
                },
            ) => {
                if op == ArithOp::Mul {
                    let exponent = left_exponent + right_exponent;
                    rounded(negative, left * right, exponent, false, to)
                } else {
                    let divisor = (right, right_exponent);
                    divide(negative, (left, left_exponent), divisor, to)
                }
            }
            (Decimal::Finite { coefficient, .. }, _) | (_, Decimal::Finite { coefficient, .. })
                if op == ArithOp::Mul && is_zero(&coefficient) =>
            {
                encode(&DEFAULT_NAN, to)
            }
            (Decimal::Finite { .. }, _) if op == ArithOp::Div => {
                let zero = BigInt::from(0);
                rounded(
                    negative,
                    zero,
                    Format::of(to).smallest_exponent(),
                    false,
                    to,
                )
            }
            (Decimal::Infinite { .. }, Decimal::Infinite { .. }) if op == ArithOp::Div => {
                encode(&DEFAULT_NAN, to)
            }
            _ => encode(&Decimal::Infinite { negative }, to),
        },
        _ => return unsupported(format!("decimal {op}")),
    })
}

fn is_negative(value: FloatVal) -> bool {
    value.bits >> (Format::of(value.format).width - 1) != 0
}

pub(super) fn neg(value: FloatVal) -> FloatVal {
    let sign = 1 << (Format::of(value.format).width - 1);
    FloatVal::new(value.format, value.bits ^ sign)
}

pub(super) fn copy_sign(magnitude: FloatVal, sign: Option<FloatVal>) -> FloatVal {
    if is_negative(magnitude) == sign.is_some_and(is_negative) {
        magnitude
    } else {
        neg(magnitude)
    }
}

fn compare_values(left: &Decimal, right: &Decimal) -> Option<Ordering> {
    let rank = |value: &Decimal| match value {
        Decimal::Nan { .. } => None,
        Decimal::Infinite { negative: true } => Some(-1),
        Decimal::Infinite { negative: false } => Some(1),
        Decimal::Finite { .. } => Some(0),
    };
    let (ranks, infinite) = (rank(left)?.cmp(&rank(right)?), rank(left)? != 0);
    match (left, right) {
        (
            Decimal::Finite {
                negative: left_negative,
                coefficient: left,
                exponent: left_exponent,
            },
            Decimal::Finite {
                negative: right_negative,
                coefficient: right,
                exponent: right_exponent,
            },
        ) => {
            let (left, right, _) = aligned(
                (signed(*left_negative, left.clone()), *left_exponent),
                (signed(*right_negative, right.clone()), *right_exponent),
            );
            Some(left.cmp(&right))
        }
        _ if infinite || ranks.is_ne() => Some(ranks),
        _ => None,
    }
}

pub(super) fn compare(op: CompareOp, left: FloatVal, right: FloatVal) -> bool {
    let order = compare_values(&decode(left), &decode(right));
    match op {
        CompareOp::Eq => order == Some(Ordering::Equal),
        CompareOp::Ne => order != Some(Ordering::Equal),
        CompareOp::Lt => order == Some(Ordering::Less),
        CompareOp::Le => order.is_some_and(Ordering::is_le),
        CompareOp::Gt => order == Some(Ordering::Greater),
        CompareOp::Ge => order.is_some_and(Ordering::is_ge),
    }
}

pub(super) fn classify(test: FloatClassTest, value: FloatVal) -> bool {
    let format = Format::of(value.format);
    let decimal = decode(value);
    let normal = match &decimal {
        Decimal::Finite {
            coefficient,
            exponent,
            ..
        } => {
            let smallest = format.smallest_exponent() + format.digits as i32 - 1;
            Some(digit_count(coefficient) + exponent > smallest)
        }
        _ => None,
    };
    let zero = matches!(&decimal, Decimal::Finite { coefficient, .. } if is_zero(coefficient));
    match test {
        FloatClassTest::Nan => matches!(decimal, Decimal::Nan { .. }),
        FloatClassTest::Infinite => matches!(decimal, Decimal::Infinite { .. }),
        FloatClassTest::Finite => normal.is_some(),
        FloatClassTest::Normal => normal == Some(true) && !zero,
        FloatClassTest::Subnormal => normal == Some(false) && !zero,
        FloatClassTest::Zero => zero,
        FloatClassTest::Signaling => matches!(
            decimal,
            Decimal::Nan {
                signaling: true,
                ..
            }
        ),
        FloatClassTest::SignBit => is_negative(value),
    }
}

pub(super) fn parse(text: &str, to: FloatType) -> Result<FloatVal, Stop> {
    let invalid = || Stop::Unsupported(format!("decimal constant {text}"));
    let (mantissa, exponent) = match text.split_once(['e', 'E']) {
        Some((mantissa, exponent)) => {
            // an exponent that does not fit is far outside every format
            let limit = if exponent.starts_with('-') {
                -1_000_000
            } else {
                1_000_000
            };
            (mantissa, exponent.parse().unwrap_or(limit))
        }
        None => (text, 0),
    };
    let (negative, mantissa) = match mantissa.strip_prefix('-') {
        Some(mantissa) => (true, mantissa),
        None => (false, mantissa),
    };
    let (whole, fraction) = mantissa.split_once('.').unwrap_or((mantissa, ""));
    let digits = format!("{whole}{fraction}");
    let coefficient = BigInt::parse_bytes(digits.as_bytes(), 10).ok_or_else(invalid)?;
    let exponent = i32::clamp(exponent, -1_000_000, 1_000_000) - fraction.len() as i32;
    let format = Format::of(to);
    let leading = digit_count(&coefficient) + exponent;
    if leading < format.smallest_exponent() - 1 {
        let zero = BigInt::from(0);
        return Ok(rounded(
            negative,
            zero,
            format.smallest_exponent(),
            false,
            to,
        ));
    }
    Ok(rounded(negative, coefficient, exponent, false, to))
}

pub(super) fn from_scaled(value: &BigInt, exponent: i32, to: FloatType) -> FloatVal {
    let magnitude = BigInt::from(value.magnitude().clone());
    rounded(value.sign() == Sign::Minus, magnitude, exponent, false, to)
}

pub(super) fn infinity(negative: bool, to: FloatType) -> FloatVal {
    encode(&Decimal::Infinite { negative }, to)
}

pub(super) fn nan(negative: bool, signaling: bool, to: FloatType) -> FloatVal {
    let nan = Decimal::Nan {
        negative,
        signaling,
        payload: 0,
    };
    encode(&nan, to)
}

/// Converts between decimal formats. A NaN payload is aligned at its most
/// significant digit.
pub(super) fn convert(value: FloatVal, to: FloatType) -> FloatVal {
    match decode(value) {
        Decimal::Finite {
            negative,
            coefficient,
            exponent,
        } => rounded(negative, coefficient, exponent, false, to),
        Decimal::Nan {
            negative, payload, ..
        } => {
            let from = Format::of(value.format).payload_digits();
            let digits = Format::of(to).payload_digits();
            let payload = if digits >= from {
                payload * 10u128.pow(digits - from)
            } else {
                payload / 10u128.pow(from - digits)
            };
            let nan = Decimal::Nan {
                negative,
                signaling: false,
                payload,
            };
            encode(&nan, to)
        }
        infinite => encode(&infinite, to),
    }
}

/// The value as a decimal literal, or `inf` or `nan`.
pub(super) fn literal(value: FloatVal) -> String {
    let sign = if is_negative(value) { "-" } else { "" };
    match decode(value) {
        Decimal::Nan { .. } => format!("{sign}nan"),
        Decimal::Infinite { .. } => format!("{sign}inf"),
        Decimal::Finite {
            coefficient,
            exponent,
            ..
        } => format!("{sign}{coefficient}e{exponent}"),
    }
}

/// The integral part, truncated toward zero, or `None` when it is not finite.
pub(super) fn integral_part(value: FloatVal) -> Option<BigInt> {
    let Decimal::Finite {
        negative,
        coefficient,
        exponent,
    } = decode(value)
    else {
        return None;
    };
    let scale = power(exponent.unsigned_abs());
    let magnitude = if exponent >= 0 {
        coefficient * scale
    } else {
        coefficient / scale
    };
    Some(signed(negative, magnitude))
}

pub(super) fn edges(format: FloatType) -> Vec<FloatVal> {
    let limits = Format::of(format);
    let finite =
        |negative, coefficient, exponent| rounded(negative, coefficient, exponent, false, format);
    let one = || BigInt::from(1);
    let zero = || BigInt::from(0);
    vec![
        finite(false, zero(), 0),
        finite(true, zero(), 0),
        finite(false, one(), 0),
        finite(true, one(), 0),
        finite(false, BigInt::from(15), -1),
        finite(false, one(), limits.smallest_exponent()),
        finite(false, power(limits.digits) - 1, limits.largest_exponent()),
        infinity(false, format),
        infinity(true, format),
        nan(false, false, format),
    ]
}
