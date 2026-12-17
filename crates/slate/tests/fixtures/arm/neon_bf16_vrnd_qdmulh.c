/* { dg-options "-march=armv8.2-a+bf16" } */
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[16];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void test_qdmulh(void) {
  int16_t raw16[8] = {1000, -2000, 3000, -4000, 5000, -6000, 7000, -8000};
  int16x4_t s16a = vld1_s16(raw16);
  int16x4_t s16b = vld1_s16(raw16 + 4);
  int16x8_t s16aq = vld1q_s16(raw16);
  int16x4_t q16 = vqdmulh_lane_s16(s16a, s16b, 2);
  int16x8_t q16q = vqdmulhq_lane_s16(s16aq, s16b, 1);
  dump("vqdmulh_lane_s16", &q16, 8);
  dump("vqdmulhq_lane_s16", &q16q, 16);

  int32_t raw32[4] = {100000000, -200000000, 300000000, -400000000};
  int32x2_t s32a = vld1_s32(raw32);
  int32x2_t s32b = vld1_s32(raw32 + 2);
  int32x4_t s32aq = vld1q_s32(raw32);
  int32x2_t q32 = vqdmulh_lane_s32(s32a, s32b, 1);
  int32x4_t q32q = vqdmulhq_lane_s32(s32aq, s32b, 0);
  dump("vqdmulh_lane_s32", &q32, 8);
  dump("vqdmulhq_lane_s32", &q32q, 16);
}

__attribute__((noinline)) static void test_vrnd(void) {
  float f4[4] = {1.5f, -1.5f, 2.3f, -2.7f};
  float32x2_t d = vld1_f32(f4);
  float32x4_t q = vld1q_f32(f4);
  float32x2_t r_z = vrnd_f32(d);
  float32x4_t rq_z = vrndq_f32(q);
  float32x2_t r_a = vrnda_f32(d);
  float32x4_t rq_a = vrndaq_f32(q);
  float32x2_t r_m = vrndm_f32(d);
  float32x4_t rq_m = vrndmq_f32(q);
  float32x2_t r_p = vrndp_f32(d);
  float32x4_t rq_p = vrndpq_f32(q);
  float32x2_t r_x = vrndx_f32(d);
  float32x4_t rq_x = vrndxq_f32(q);
  dump("vrnd_f32", &r_z, 8);
  dump("vrndq_f32", &rq_z, 16);
  dump("vrnda_f32", &r_a, 8);
  dump("vrndaq_f32", &rq_a, 16);
  dump("vrndm_f32", &r_m, 8);
  dump("vrndmq_f32", &rq_m, 16);
  dump("vrndp_f32", &r_p, 8);
  dump("vrndpq_f32", &rq_p, 16);
  dump("vrndx_f32", &r_x, 8);
  dump("vrndxq_f32", &rq_x, 16);
}

__attribute__((noinline)) static void test_bf16(void) {
  float f4[4] = {1.5f, -2.25f, 3.75f, -0.5f};
  float f4b[4] = {2.0f, 4.0f, -1.0f, 0.25f};
  float32x4_t fa = vld1q_f32(f4);
  float32x4_t fb = vld1q_f32(f4b);

  bfloat16x4_t bf_lo = vcvt_bf16_f32(fa);
  bfloat16x4_t bf_hi = vcvt_bf16_f32(fb);
  bfloat16x8_t bf_q = vcombine_bf16(bf_lo, bf_hi);
  bfloat16x4_t got_lo = vget_low_bf16(bf_q);
  bfloat16x4_t got_hi = vget_high_bf16(bf_q);
  bfloat16x4_t dup_d = vdup_lane_bf16(bf_lo, 2);
  bfloat16x8_t dup_q = vdupq_lane_bf16(bf_hi, 1);

  bfloat16_t buf[8];
  vst1q_bf16(buf, bf_q);
  vst1_bf16(buf, got_lo);
  vst1_lane_bf16(buf + 1, got_hi, 2);
  vst1q_lane_bf16(buf + 4, dup_q, 3);
  bfloat16x4_t ld_d = vld1_bf16(buf);
  bfloat16x8_t ld_q = vld1q_bf16(buf);
  ld_d = vld1_lane_bf16(buf + 2, ld_d, 1);
  ld_q = vld1q_lane_bf16(buf + 5, ld_q, 6);
  dump("bf16_mem", &ld_q, 16);
  dump("bf16_dup", &dup_d, 8);

  float32x4_t back_d = vcvt_f32_bf16(ld_d);
  float32x4_t back_lo = vcvtq_low_f32_bf16(bf_q);
  float32x4_t back_hi = vcvtq_high_f32_bf16(bf_q);
  bfloat16_t scalar_bf = vcvth_bf16_f32(1.5f);
  float scalar_f = vcvtah_f32_bf16(scalar_bf);
  dump("vcvt_f32_bf16", &back_d, 16);
  dump("vcvtq_low_f32_bf16", &back_lo, 16);
  dump("vcvtq_high_f32_bf16", &back_hi, 16);
  dump("vcvtah_f32_bf16", &scalar_f, 4);

  float32x2_t acc2 = vdup_n_f32(1.0f);
  float32x4_t acc4 = vdupq_n_f32(0.5f);
  float32x2_t d1 = vbfdot_f32(acc2, bf_lo, bf_hi);
  float32x2_t d2 = vbfdot_lane_f32(acc2, bf_lo, bf_hi, 1);
  float32x2_t d3 = vbfdot_laneq_f32(acc2, bf_lo, bf_q, 2);
  float32x4_t d4 = vbfdotq_f32(acc4, bf_q, ld_q);
  float32x4_t d5 = vbfdotq_lane_f32(acc4, bf_q, bf_hi, 0);
  float32x4_t d6 = vbfdotq_laneq_f32(acc4, bf_q, ld_q, 3);
  dump("vbfdot_f32", &d1, 8);
  dump("vbfdot_lane_f32", &d2, 8);
  dump("vbfdot_laneq_f32", &d3, 8);
  dump("vbfdotq_f32", &d4, 16);
  dump("vbfdotq_lane_f32", &d5, 16);
  dump("vbfdotq_laneq_f32", &d6, 16);

  float32x4_t mb1 = vbfmlalbq_f32(acc4, bf_q, ld_q);
  float32x4_t mb2 = vbfmlalbq_lane_f32(acc4, bf_q, bf_hi, 2);
  float32x4_t mb3 = vbfmlalbq_laneq_f32(acc4, bf_q, ld_q, 5);
  float32x4_t mt1 = vbfmlaltq_f32(acc4, bf_q, ld_q);
  float32x4_t mt2 = vbfmlaltq_lane_f32(acc4, bf_q, bf_hi, 3);
  float32x4_t mt3 = vbfmlaltq_laneq_f32(acc4, bf_q, ld_q, 6);
  float32x4_t mm = vbfmmlaq_f32(acc4, bf_q, ld_q);
  dump("vbfmlalbq_f32", &mb1, 16);
  dump("vbfmlalbq_lane_f32", &mb2, 16);
  dump("vbfmlalbq_laneq_f32", &mb3, 16);
  dump("vbfmlaltq_f32", &mt1, 16);
  dump("vbfmlaltq_lane_f32", &mt2, 16);
  dump("vbfmlaltq_laneq_f32", &mt3, 16);
  dump("vbfmmlaq_f32", &mm, 16);
}

int main(void) {
  test_qdmulh();
  test_vrnd();
  test_bf16();
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(arm_target_feature)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.2-a+bf16" }
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,sha2")]
// CHECK-NEXT: unsafe fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut b: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(v as *const u8, b.as_mut_ptr(), n as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %02x".as_ptr(), b[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn test_qdmulh() {
// CHECK-NEXT:     let mut raw16: [i16; 8] = [1000, -2000, 3000, -4000, 5000, -6000, 7000, -8000];
// CHECK-NEXT:     let s16a: core::arch::arm::int16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_s16(raw16.as_mut_ptr() as *const i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let s16b: core::arch::arm::int16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_s16(raw16.as_mut_ptr().add(4) as *const i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let s16aq: core::arch::arm::int16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_s16(raw16.as_mut_ptr() as *const i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut q16: core::simd::Simd<i16, 4> = <core::simd::Simd<i16, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vqdmulh_lane_s16::<{ 2i32 }>(s16a, s16b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut q16q: core::simd::Simd<i16, 8> = <core::simd::Simd<i16, 8>>::from(
// CHECK-NEXT:         unsafe { slate_support::vqdmulhq_lane_s16::<{ 1i32 }>(s16aq, s16b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vqdmulh_lane_s16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(q16) as *const (),
// CHECK-NEXT:             8i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vqdmulhq_lane_s16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(q16q) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut raw32: [i32; 4] = [100000000, -200000000, 300000000, -400000000];
// CHECK-NEXT:     let s32a: core::arch::arm::int32x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_s32(raw32.as_mut_ptr() as *const i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let s32b: core::arch::arm::int32x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_s32(raw32.as_mut_ptr().add(2) as *const i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let s32aq: core::arch::arm::int32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_s32(raw32.as_mut_ptr() as *const i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut q32: core::simd::Simd<i32, 2> = <core::simd::Simd<i32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vqdmulh_lane_s32::<{ 1i32 }>(s32a, s32b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut q32q: core::simd::Simd<i32, 4> = <core::simd::Simd<i32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vqdmulhq_lane_s32::<{ 0i32 }>(s32aq, s32b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vqdmulh_lane_s32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(q32) as *const (),
// CHECK-NEXT:             8i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vqdmulhq_lane_s32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(q32q) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn test_vrnd() {
// CHECK-NEXT:     let mut f4: [f32; 4] = [1.5f32, -1.5f32, 2.3f32, -2.7f32];
// CHECK-NEXT:     let d: core::arch::arm::float32x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_f32(f4.as_mut_ptr() as *const f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let q: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_f32(f4.as_mut_ptr() as *const f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r_z: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrnd_f32(d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut rq_z: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndq_f32(q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut r_a: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrnda_f32(d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut rq_a: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndaq_f32(q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut r_m: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndm_f32(d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut rq_m: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndmq_f32(q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut r_p: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndp_f32(d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut rq_p: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndpq_f32(q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut r_x: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndx_f32(d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut rq_x: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vrndxq_f32(q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrnd_f32".as_ptr(), core::ptr::addr_of_mut!(r_z) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndq_f32".as_ptr(), core::ptr::addr_of_mut!(rq_z) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrnda_f32".as_ptr(), core::ptr::addr_of_mut!(r_a) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndaq_f32".as_ptr(), core::ptr::addr_of_mut!(rq_a) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndm_f32".as_ptr(), core::ptr::addr_of_mut!(r_m) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndmq_f32".as_ptr(), core::ptr::addr_of_mut!(rq_m) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndp_f32".as_ptr(), core::ptr::addr_of_mut!(r_p) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndpq_f32".as_ptr(), core::ptr::addr_of_mut!(rq_p) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndx_f32".as_ptr(), core::ptr::addr_of_mut!(r_x) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrndxq_f32".as_ptr(), core::ptr::addr_of_mut!(rq_x) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn test_bf16() {
// CHECK-NEXT:     let mut f4: [f32; 4] = [1.5f32, -2.25f32, 3.75f32, -0.5f32];
// CHECK-NEXT:     let mut f4b: [f32; 4] = [2.0f32, 4.0f32, -1.0f32, 0.25f32];
// CHECK-NEXT:     let fa: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_f32(f4.as_mut_ptr() as *const f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let fb: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_f32(f4b.as_mut_ptr() as *const f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let bf_lo: core::arch::arm::uint16x4_t = unsafe { slate_support::vcvt_bf16_f32(fa) };
// CHECK-NEXT:     let bf_hi: core::arch::arm::uint16x4_t = unsafe { slate_support::vcvt_bf16_f32(fb) };
// CHECK-NEXT:     let bf_q: core::arch::arm::uint16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vcombine_u16(bf_lo, bf_hi)
// CHECK-NEXT:     };
// CHECK-NEXT:     let got_lo: core::arch::arm::uint16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vget_low_u16(bf_q)
// CHECK-NEXT:     };
// CHECK-NEXT:     let got_hi: core::arch::arm::uint16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vget_high_u16(bf_q)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut dup_d: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vdup_lane_u16::<{ 2i32 }>(bf_lo) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let dup_q: core::arch::arm::uint16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vdupq_lane_u16::<{ 1i32 }>(bf_hi)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 8] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::arch::arm::vst1q_u16(buf.as_mut_ptr() as *mut u16, bf_q) };
// CHECK-NEXT:     unsafe { core::arch::arm::vst1_u16(buf.as_mut_ptr() as *mut u16, got_lo) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::arm::vst1_lane_u16::<{ 2i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr().add(1) as *mut u16,
// CHECK-NEXT:             got_hi,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::arm::vst1q_lane_u16::<{ 3i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr().add(4) as *mut u16,
// CHECK-NEXT:             dup_q,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut ld_d: core::arch::arm::uint16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_u16(buf.as_mut_ptr() as *const u16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut ld_q: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vld1q_u16(buf.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     ld_d = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr().add(2) as *const u16,
// CHECK-NEXT:             ld_d,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     ld_q = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vld1q_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr().add(5) as *const u16,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"bf16_mem".as_ptr(), core::ptr::addr_of_mut!(ld_q) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"bf16_dup".as_ptr(), core::ptr::addr_of_mut!(dup_d) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut back_d: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vcvt_f32_bf16(ld_d) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut back_lo: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vcvtq_low_f32_bf16(bf_q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut back_hi: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vcvtq_high_f32_bf16(bf_q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let scalar_bf: slate_support::bf16 = slate_support::bf16::from_bits(
// CHECK-NEXT:         unsafe { slate_support::vcvth_bf16_f32(1.5f32) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut scalar_f: f32 = unsafe {
// CHECK-NEXT:         slate_support::vcvtah_f32_bf16(slate_support::bf16::to_bits(scalar_bf))
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvt_f32_bf16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(back_d) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvtq_low_f32_bf16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(back_lo) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvtq_high_f32_bf16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(back_hi) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvtah_f32_bf16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(scalar_f) as *const (),
// CHECK-NEXT:             4i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let acc2: core::arch::arm::float32x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vdup_n_f32(1.0f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let acc4: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vdupq_n_f32(0.5f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut d1: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfdot_f32(acc2, bf_lo, bf_hi) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut d2: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfdot_lane_f32::<{ 1i32 }>(acc2, bf_lo, bf_hi) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut d3: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfdot_laneq_f32::<{ 2i32 }>(acc2, bf_lo, bf_q) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut d4: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfdotq_f32(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut d5: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfdotq_lane_f32::<{ 0i32 }>(acc4, bf_q, bf_hi) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut d6: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfdotq_laneq_f32::<{ 3i32 }>(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfdot_f32".as_ptr(), core::ptr::addr_of_mut!(d1) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfdot_lane_f32".as_ptr(), core::ptr::addr_of_mut!(d2) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfdot_laneq_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(d3) as *const (),
// CHECK-NEXT:             8i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfdotq_f32".as_ptr(), core::ptr::addr_of_mut!(d4) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfdotq_lane_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(d5) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfdotq_laneq_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(d6) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut mb1: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfmlalbq_f32(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mb2: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfmlalbq_lane_f32::<{ 2i32 }>(acc4, bf_q, bf_hi) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mb3: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfmlalbq_laneq_f32::<{ 5i32 }>(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mt1: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfmlaltq_f32(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mt2: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { slate_support::vbfmlaltq_lane_f32::<{ 3i32 }>(acc4, bf_q, bf_hi) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mt3: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfmlaltq_laneq_f32::<{ 6i32 }>(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut mm: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vbfmmlaq_f32(
// CHECK-NEXT:                 acc4,
// CHECK-NEXT:                 bf_q,
// CHECK-NEXT:                 core::arch::arm::uint16x8_t::from(ld_q),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfmlalbq_f32".as_ptr(), core::ptr::addr_of_mut!(mb1) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfmlalbq_lane_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(mb2) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfmlalbq_laneq_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(mb3) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfmlaltq_f32".as_ptr(), core::ptr::addr_of_mut!(mt1) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfmlaltq_lane_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(mt2) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vbfmlaltq_laneq_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(mt3) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbfmmlaq_f32".as_ptr(), core::ptr::addr_of_mut!(mm) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,sha2")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe { test_qdmulh() };
// CHECK-NEXT:     unsafe { test_vrnd() };
// CHECK-NEXT:     unsafe { test_bf16() };
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
