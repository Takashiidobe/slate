use crate::bf16;
#[cfg(target_arch = "aarch64")]
use core::arch::aarch64::{float32x4_t, uint16x4_t, uint16x8_t};
#[cfg(target_arch = "arm")]
use core::arch::arm::{
    float32x2_t, float32x4_t, int16x4_t, int16x8_t, int32x2_t, int32x4_t, uint16x4_t, uint16x8_t,
};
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

#[cfg(target_arch = "arm")]
#[inline]
pub fn vcvtah_f32_bf16(a: u16) -> f32 {
    bf16::from_bits(a).to_f32()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vcvtq_low_f32_bf16(a: uint16x8_t) -> float32x4_t {
    let low = simd_swizzle!(Simd::<u16, 8>::from(a), [0, 1, 2, 3]);
    bf16::lanes_to_f32(low).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vcvtq_high_f32_bf16(a: uint16x8_t) -> float32x4_t {
    let high = simd_swizzle!(Simd::<u16, 8>::from(a), [4, 5, 6, 7]);
    bf16::lanes_to_f32(high).into()
}

#[cfg(target_arch = "arm")]
#[inline]
fn bfdot<const N: usize, const M: usize, const K: usize>(
    r: Simd<f32, N>,
    a: Simd<u16, M>,
    b: Simd<u16, K>,
    b_offset: usize,
    paired: bool,
) -> Simd<f32, N> {
    let mut out = r.to_array();
    let a = bf16::lanes_to_f32(a).to_array();
    let b = bf16::lanes_to_f32(b).to_array();
    for (i, acc) in out.iter_mut().enumerate() {
        let j = if paired { 2 * i } else { b_offset };
        *acc += a[2 * i] * b[j] + a[2 * i + 1] * b[j + 1];
    }
    Simd::from_array(out)
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdot_f32(r: float32x2_t, a: uint16x4_t, b: uint16x4_t) -> float32x2_t {
    bfdot(r.into(), a.into(), b.into(), 0, true).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdot_lane_f32<const LANE: i32>(
    r: float32x2_t,
    a: uint16x4_t,
    b: uint16x4_t,
) -> float32x2_t {
    bfdot(r.into(), a.into(), b.into(), LANE as usize * 2, false).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdot_laneq_f32<const LANE: i32>(
    r: float32x2_t,
    a: uint16x4_t,
    b: uint16x8_t,
) -> float32x2_t {
    bfdot(r.into(), a.into(), b.into(), LANE as usize * 2, false).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdotq_f32(r: float32x4_t, a: uint16x8_t, b: uint16x8_t) -> float32x4_t {
    bfdot(r.into(), a.into(), b.into(), 0, true).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdotq_lane_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x4_t,
) -> float32x4_t {
    bfdot(r.into(), a.into(), b.into(), LANE as usize * 2, false).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfdotq_laneq_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x8_t,
) -> float32x4_t {
    bfdot(r.into(), a.into(), b.into(), LANE as usize * 2, false).into()
}

#[cfg(target_arch = "arm")]
#[inline]
fn bfmlal<const K: usize>(
    r: float32x4_t,
    a: uint16x8_t,
    b: Simd<u16, K>,
    odd: usize,
    lane: Option<usize>,
) -> float32x4_t {
    let mut out = Simd::<f32, 4>::from(r).to_array();
    let a = bf16::lanes_to_f32(a.into()).to_array();
    let b = bf16::lanes_to_f32(b).to_array();
    for (i, acc) in out.iter_mut().enumerate() {
        let b_idx = lane.unwrap_or(2 * i + odd);
        *acc += a[2 * i + odd] * b[b_idx];
    }
    Simd::from_array(out).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlalbq_f32(r: float32x4_t, a: uint16x8_t, b: uint16x8_t) -> float32x4_t {
    bfmlal(r, a, b.into(), 0, None)
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlalbq_lane_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x4_t,
) -> float32x4_t {
    bfmlal(r, a, b.into(), 0, Some(LANE as usize))
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlalbq_laneq_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x8_t,
) -> float32x4_t {
    bfmlal(r, a, b.into(), 0, Some(LANE as usize))
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlaltq_f32(r: float32x4_t, a: uint16x8_t, b: uint16x8_t) -> float32x4_t {
    bfmlal(r, a, b.into(), 1, None)
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlaltq_lane_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x4_t,
) -> float32x4_t {
    bfmlal(r, a, b.into(), 1, Some(LANE as usize))
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmlaltq_laneq_f32<const LANE: i32>(
    r: float32x4_t,
    a: uint16x8_t,
    b: uint16x8_t,
) -> float32x4_t {
    bfmlal(r, a, b.into(), 1, Some(LANE as usize))
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vbfmmlaq_f32(r: float32x4_t, a: uint16x8_t, b: uint16x8_t) -> float32x4_t {
    let mut out = Simd::<f32, 4>::from(r).to_array();
    let a = bf16::lanes_to_f32(a.into()).to_array();
    let b = bf16::lanes_to_f32(b.into()).to_array();
    for row in 0..2 {
        for col in 0..2 {
            let mut sum = out[row * 2 + col];
            for k in 0..4 {
                sum += a[row * 4 + k] * b[col * 4 + k];
            }
            out[row * 2 + col] = sum;
        }
    }
    Simd::from_array(out).into()
}

#[cfg(target_arch = "arm")]
#[target_feature(enable = "neon")]
#[inline]
pub unsafe fn vqdmulh_lane_s16<const LANE: i32>(a: int16x4_t, b: int16x4_t) -> int16x4_t {
    unsafe { core::arch::arm::vqdmulh_s16(a, core::arch::arm::vdup_lane_s16::<LANE>(b)) }
}

#[cfg(target_arch = "arm")]
#[target_feature(enable = "neon")]
#[inline]
pub unsafe fn vqdmulh_lane_s32<const LANE: i32>(a: int32x2_t, b: int32x2_t) -> int32x2_t {
    unsafe { core::arch::arm::vqdmulh_s32(a, core::arch::arm::vdup_lane_s32::<LANE>(b)) }
}

#[cfg(target_arch = "arm")]
#[target_feature(enable = "neon")]
#[inline]
pub unsafe fn vqdmulhq_lane_s16<const LANE: i32>(a: int16x8_t, b: int16x4_t) -> int16x8_t {
    unsafe { core::arch::arm::vqdmulhq_s16(a, core::arch::arm::vdupq_lane_s16::<LANE>(b)) }
}

#[cfg(target_arch = "arm")]
#[target_feature(enable = "neon")]
#[inline]
pub unsafe fn vqdmulhq_lane_s32<const LANE: i32>(a: int32x4_t, b: int32x2_t) -> int32x4_t {
    unsafe { core::arch::arm::vqdmulhq_s32(a, core::arch::arm::vdupq_lane_s32::<LANE>(b)) }
}

#[cfg(target_arch = "arm")]
#[inline]
fn round_lanes<const N: usize>(a: Simd<f32, N>, op: impl Fn(f32) -> f32) -> Simd<f32, N> {
    Simd::from_array(a.to_array().map(op))
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrnd_f32(a: float32x2_t) -> float32x2_t {
    round_lanes(a.into(), core::intrinsics::trunc).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndq_f32(a: float32x4_t) -> float32x4_t {
    round_lanes(a.into(), core::intrinsics::trunc).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrnda_f32(a: float32x2_t) -> float32x2_t {
    round_lanes(a.into(), core::intrinsics::round).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndaq_f32(a: float32x4_t) -> float32x4_t {
    round_lanes(a.into(), core::intrinsics::round).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndm_f32(a: float32x2_t) -> float32x2_t {
    round_lanes(a.into(), core::intrinsics::floor).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndmq_f32(a: float32x4_t) -> float32x4_t {
    round_lanes(a.into(), core::intrinsics::floor).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndp_f32(a: float32x2_t) -> float32x2_t {
    round_lanes(a.into(), core::intrinsics::ceil).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndpq_f32(a: float32x4_t) -> float32x4_t {
    round_lanes(a.into(), core::intrinsics::ceil).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndx_f32(a: float32x2_t) -> float32x2_t {
    round_lanes(a.into(), core::intrinsics::round_ties_even).into()
}

#[cfg(target_arch = "arm")]
#[inline]
pub fn vrndxq_f32(a: float32x4_t) -> float32x4_t {
    round_lanes(a.into(), core::intrinsics::round_ties_even).into()
}
