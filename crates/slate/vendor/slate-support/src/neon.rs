use crate::bf16;
use core::arch::aarch64::{float32x4_t, uint16x4_t, uint16x8_t};
use core::simd::{Simd, simd_swizzle};

#[inline]
pub fn vcvt_bf16_f32(a: float32x4_t) -> uint16x4_t {
    bf16::lanes_from_f32(Simd::<f32, 4>::from(a)).into()
}

#[inline]
pub fn vcvtq_low_bf16_f32(a: float32x4_t) -> uint16x8_t {
    let low = bf16::lanes_from_f32(Simd::<f32, 4>::from(a));
    simd_swizzle!(low, Simd::splat(0), [0, 1, 2, 3, 4, 5, 6, 7]).into()
}

#[inline]
pub fn vcvtq_high_bf16_f32(inactive: uint16x8_t, a: float32x4_t) -> uint16x8_t {
    let high = bf16::lanes_from_f32(Simd::<f32, 4>::from(a));
    let high = simd_swizzle!(high, Simd::splat(0), [0, 1, 2, 3, 4, 5, 6, 7]);
    simd_swizzle!(Simd::<u16, 8>::from(inactive), high, [0, 1, 2, 3, 8, 9, 10, 11]).into()
}

#[inline]
pub fn vcvth_bf16_f32(a: f32) -> u16 {
    bf16::from_f32(a).to_bits()
}

#[inline]
pub fn vcvt_f32_bf16(a: uint16x4_t) -> float32x4_t {
    bf16::lanes_to_f32(Simd::<u16, 4>::from(a)).into()
}

#[inline]
pub fn vcvtd_s32_f64(a: f64) -> i32 {
    a as i32
}

#[inline]
pub fn vcvtd_u32_f64(a: f64) -> u32 {
    a as u32
}

#[inline]
pub fn vcvts_s64_f32(a: f32) -> i64 {
    a as i64
}

#[inline]
pub fn vcvts_u64_f32(a: f32) -> u64 {
    a as u64
}
