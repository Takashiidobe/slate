use core::simd::{
    Select, Simd,
    num::{SimdFloat, SimdUint},
};

#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct bf16(f16);

const SIGN: u16 = 0x8000;
const INFINITY: u16 = 0x7f80;
const QUIET: u16 = 0x0040;

impl bf16 {
    pub const fn from_bits(bits: u16) -> Self {
        bf16(f16::from_bits(bits))
    }

    pub const fn to_bits(self) -> u16 {
        self.0.to_bits()
    }

    pub fn to_f32(self) -> f32 {
        f32::from_bits((self.to_bits() as u32) << 16)
    }

    pub fn to_f64(self) -> f64 {
        self.to_f32() as f64
    }

    pub fn from_f32(value: f32) -> Self {
        let bits = value.to_bits();
        let sign = ((bits >> 16) as u16) & SIGN;
        let exponent = (bits >> 23) & 0xff;
        let mantissa = bits & 0x7f_ffff;
        if exponent == 0xff {
            return Self::from_bits(sign | special(mantissa != 0, (mantissa >> 16) as u16));
        }
        let (significand, scale) = match exponent {
            0 => (mantissa as u128, -149),
            _ => ((mantissa | 0x80_0000) as u128, exponent as i32 - 150),
        };
        Self::from_bits(sign | round(significand, scale))
    }

    pub fn from_f64(value: f64) -> Self {
        let bits = value.to_bits();
        let sign = ((bits >> 48) as u16) & SIGN;
        let exponent = ((bits >> 52) & 0x7ff) as i32;
        let mantissa = bits & 0xf_ffff_ffff_ffff;
        if exponent == 0x7ff {
            return Self::from_bits(sign | special(mantissa != 0, (mantissa >> 45) as u16));
        }
        let (significand, scale) = match exponent {
            0 => (mantissa as u128, -1074),
            _ => ((mantissa | 0x10_0000_0000_0000) as u128, exponent - 1075),
        };
        Self::from_bits(sign | round(significand, scale))
    }

    pub fn from_u128(value: u128) -> Self {
        Self::from_bits(round(value, 0))
    }

    pub fn from_i128(value: i128) -> Self {
        let sign = if value < 0 { SIGN } else { 0 };
        Self::from_bits(sign | round(value.unsigned_abs(), 0))
    }
}

impl bf16 {
    pub fn lanes_to_f32<const N: usize>(bits: Simd<u16, N>) -> Simd<f32, N> {
        Simd::<f32, N>::from_bits(bits.cast::<u32>() << 16)
    }

    pub fn lanes_from_f32<const N: usize>(value: Simd<f32, N>) -> Simd<u16, N> {
        let bits = value.to_bits();
        let rounded = (bits + Simd::splat(0x7fff) + ((bits >> 16) & Simd::splat(1))) >> 16;
        let quiet = (bits >> 16) | Simd::splat(QUIET as u32);
        Select::select(value.is_nan(), quiet, rounded).cast::<u16>()
    }

    pub fn lanes_from_f64<const N: usize>(value: Simd<f64, N>) -> Simd<u16, N> {
        Simd::from_array(value.to_array().map(|lane| Self::from_f64(lane).to_bits()))
    }
}

fn special(nan: bool, payload: u16) -> u16 {
    if nan {
        INFINITY | QUIET | (payload & 0x7f)
    } else {
        INFINITY
    }
}

fn round(significand: u128, scale: i32) -> u16 {
    if significand == 0 {
        return 0;
    }
    let top = 127 - significand.leading_zeros() as i32;
    let exponent = scale + top;
    if exponent > 127 {
        return INFINITY;
    }
    let unit = exponent.max(-126) - 7;
    let drop = unit - scale;
    let units = if drop <= 0 {
        significand << -drop
    } else if drop >= 128 {
        0
    } else {
        let kept = significand >> drop;
        let rest = significand & ((1u128 << drop) - 1);
        let half = 1u128 << (drop - 1);
        kept + u128::from(rest > half || (rest == half && kept & 1 == 1))
    };
    if exponent < -126 {
        return units as u16;
    }
    let encoded = ((exponent + 126) as u128) * 128 + units;
    encoded.min(INFINITY as u128) as u16
}

impl core::ops::Neg for bf16 {
    type Output = Self;

    fn neg(self) -> Self {
        Self::from_bits(self.to_bits() ^ SIGN)
    }
}

impl Default for bf16 {
    fn default() -> Self {
        Self::from_bits(0)
    }
}

impl PartialEq for bf16 {
    fn eq(&self, other: &Self) -> bool {
        self.to_f32() == other.to_f32()
    }
}

impl PartialOrd for bf16 {
    fn partial_cmp(&self, other: &Self) -> Option<core::cmp::Ordering> {
        self.to_f32().partial_cmp(&other.to_f32())
    }
}

impl core::fmt::Debug for bf16 {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        core::fmt::Debug::fmt(&self.to_f32(), f)
    }
}
