/* { dg-options "-march=armv8.2-a+fp16" } */
#include <arm_neon.h>
#include <stdio.h>

static float16x8_t add(float16x8_t a, float16x8_t b) { return vaddq_f16(a, b); }
static float16x8_t mul(float16x8_t a, float16x8_t b) { return vmulq_f16(a, b); }
static float16x8_t fma_(float16x8_t a, float16x8_t b, float16x8_t c) { return vfmaq_f16(a, b, c); }
static float16x8_t mx(float16x8_t a, float16x8_t b) { return vmaxq_f16(a, b); }
static float16x8_t mnm(float16x8_t a, float16x8_t b) { return vminnmq_f16(a, b); }
static float16x8_t ab(float16x8_t a) { return vabsq_f16(a); }
static float16x8_t rn(float16x8_t a) { return vrndnq_f16(a); }
static float16x4_t sq(float16x4_t a) { return vsqrt_f16(a); }
static uint16x8_t gt(float16x8_t a, float16x8_t b) { return vcgtq_f16(a, b); }

static void show(const char *name, float16x8_t v) {
  float16_t out[8];
  vst1q_f16(out, v);
  printf("%s", name);
  for (int i = 0; i < 8; i++)
    printf(" %g", (double)out[i]);
  printf("\n");
}

int main(void) {
  float16_t in[8] = {1.5, -2.25, 0.0, -0.0, 65504.0, 6.0e-8, 2.5, -3.5};
  float16x8_t a = vld1q_f16(in);
  float16x8_t b = vdupq_n_f16(2.0);
  float16x8_t n = vsetq_lane_f16(__builtin_nanf16(""), b, 5);
  show("add", add(a, b));
  show("mul", mul(a, b));
  show("fma", fma_(a, a, b));
  show("max", mx(a, n));
  show("minnm", mnm(a, n));
  show("abs", ab(a));
  show("rndn", rn(a));
  float16x4_t s = sq(vget_low_f16(a));
  printf("sqrt %g %g\n", (double)vget_lane_f16(s, 0), (double)vget_lane_f16(s, 2));
  uint16x8_t g = gt(a, b);
  printf("gt %x %x %x\n", vgetq_lane_u16(g, 0), vgetq_lane_u16(g, 4), vgetq_lane_u16(g, 6));
  float32x4_t w = vcvt_f32_f16(vget_high_f16(a));
  printf("wide %g %g %g %g\n", vgetq_lane_f32(w, 0), vgetq_lane_f32(w, 1), vgetq_lane_f32(w, 2), vgetq_lane_f32(w, 3));
  float16x4_t h = vcvt_f16_f32((float32x4_t){1.0f / 3.0f, 70000.0f, -1e-9f, 2049.0f});
  printf("narrow %g %g %g %g\n", (double)vget_lane_f16(h, 0), (double)vget_lane_f16(h, 1), (double)vget_lane_f16(h, 2), (double)vget_lane_f16(h, 3));
  int32x4_t lanes = vsetq_lane_s32(-7, vdupq_n_s32(1), 3);
  printf("set %d %d\n", vgetq_lane_s32(lanes, 0), vgetq_lane_s32(lanes, 3));
  printf("bits %04x\n", vgetq_lane_u16(vreinterpretq_u16_f16(add(a, b)), 0));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(stdarch_neon_f16)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.2-a+fp16" }
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn add(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vaddq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn mul(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vmulq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn fma_(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     c: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vfmaq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn mx(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vmaxq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn mnm(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vminnmq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn ab(a: core::simd::Simd<f16, 8>) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vabsq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn rn(a: core::simd::Simd<f16, 8>) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrndnq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn sq(a: core::simd::Simd<f16, 4>) -> core::simd::Simd<f16, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsqrt_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn gt(
// CHECK-NEXT:     a: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     b: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcgtq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn show(name: *const u8, v: core::simd::Simd<f16, 8>) {
// CHECK-NEXT:     let mut out: [f16; 8] = [0 as f16; 8];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_f16(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 v,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), out[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r#in: [f16; 8] = [
// CHECK-NEXT:         1.5f64 as f16,
// CHECK-NEXT:         -2.25f64 as f16,
// CHECK-NEXT:         0.0f64 as f16,
// CHECK-NEXT:         -0.0f64 as f16,
// CHECK-NEXT:         65504.0f64 as f16,
// CHECK-NEXT:         6.0e-8f64 as f16,
// CHECK-NEXT:         2.5f64 as f16,
// CHECK-NEXT:         -3.5f64 as f16,
// CHECK-NEXT:     ];
// CHECK-NEXT:     let a: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f16(r#in.as_mut_ptr() as *const f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f16(2.0f64 as f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let n: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vsetq_lane_f16::<{ (5i32) as i32 }>(
// CHECK-NEXT:                 f16::from_bits(0x7e00),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { show(c"add".as_ptr(), add(a, b)) };
// CHECK-NEXT:     unsafe { show(c"mul".as_ptr(), mul(a, b)) };
// CHECK-NEXT:     unsafe { show(c"fma".as_ptr(), fma_(a, a, b)) };
// CHECK-NEXT:     unsafe { show(c"max".as_ptr(), mx(a, n)) };
// CHECK-NEXT:     unsafe { show(c"minnm".as_ptr(), mnm(a, n)) };
// CHECK-NEXT:     unsafe { show(c"abs".as_ptr(), ab(a)) };
// CHECK-NEXT:     unsafe { show(c"rndn".as_ptr(), rn(a)) };
// CHECK-NEXT:     let s: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         sq(
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vget_low_f16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"sqrt %g %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let g: core::simd::Simd<u16, 8> = unsafe { gt(a, b) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"gt %x %x %x\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ (6i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let w: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f32_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_f16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"wide %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let h: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f16_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [1.0f32 / 3.0f32, 70000.0f32, -1e-9f32, 2049.0f32],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"narrow %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     h,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     h,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     h,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     h,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let lanes: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsetq_lane_s32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 -7i32,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s32(1i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "set {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     lanes,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     lanes,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"bits %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u16_f16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                                 add(a, b),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
