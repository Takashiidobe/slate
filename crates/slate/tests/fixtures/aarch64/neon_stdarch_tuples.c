#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void deinterleave_add(const int32_t *p, int32_t *q) {
  int32x4x2_t r = vld2q_s32(p);
  r.val[0] = vaddq_s32(r.val[0], r.val[1]);
  vst2q_s32(q, r);
}

static int32x4x2_t swap(int32x4x2_t t) {
  int32x4x2_t s;
  s.val[0] = t.val[1];
  s.val[1] = t.val[0];
  return s;
}

static uint8x16x3_t widen(const uint8_t *p) {
  uint8x16x3_t v = vld3q_u8(p);
  v.val[2] = vqaddq_u8(v.val[0], v.val[1]);
  return v;
}

static int32_t pick(const int32_t *p, int i) {
  int32x4x2_t r = vld2q_s32(p);
  return vgetq_lane_s32(r.val[i], 1);
}

static float sum_escaped(const float *p) {
  float32x4x2_t r = vld2q_f32(p);
  float lanes[8];
  memcpy(lanes, &r, sizeof r);
  float total = 0;
  for (int i = 0; i < 8; i++) total += lanes[i];
  return total;
}

int main(void) {
  int32_t in[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  int32_t out[8];
  deinterleave_add(in, out);
  for (int i = 0; i < 8; i++) printf("%d ", out[i]);
  printf("\n");

  int32x4x2_t z = vzipq_s32(vld1q_s32(in), vld1q_s32(in + 4));
  int32x4x2_t s = swap(z);
  vst2q_s32(out, s);
  for (int i = 0; i < 8; i++) printf("%d ", out[i]);
  printf("\n");

  int32x4x2_t built = {{vld1q_s32(in + 4), vld1q_s32(in)}};
  vst2q_s32(out, built);
  for (int i = 0; i < 8; i++) printf("%d ", out[i]);
  printf("\n");

  uint8_t bytes[48];
  for (int i = 0; i < 48; i++) bytes[i] = (uint8_t)(i * 7);
  uint8x16x3_t w = widen(bytes);
  uint8_t back[48];
  vst3q_u8(back, w);
  unsigned sum = 0;
  for (int i = 0; i < 48; i++) sum += back[i];
  printf("%u\n", sum);

  printf("%d %d\n", pick(in, 0), pick(in, 1));

  float f[8] = {0.5f, 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f};
  printf("%.1f\n", sum_escaped(f));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int32x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i32, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn deinterleave_add(p: *const i32, q: *mut i32) {
// CHECK-NEXT:     let mut r: core::arch::aarch64::int32x4x2_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld2q_s32(p)
// CHECK-NEXT:     };
// CHECK-NEXT:     r.0 = unsafe { core::arch::aarch64::vaddq_s32(r.0, r.1) };
// CHECK-NEXT:     unsafe { core::arch::aarch64::vst2q_s32(q, r) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn swap(t: core::arch::aarch64::int32x4x2_t) -> core::arch::aarch64::int32x4x2_t {
// CHECK-NEXT:     let mut s: core::arch::aarch64::int32x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     s.0 = t.1;
// CHECK-NEXT:     s.1 = t.0;
// CHECK-NEXT:     return s;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn widen(p: *const u8) -> core::arch::aarch64::uint8x16x3_t {
// CHECK-NEXT:     let mut v: core::arch::aarch64::uint8x16x3_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld3q_u8(p)
// CHECK-NEXT:     };
// CHECK-NEXT:     v.2 = unsafe { core::arch::aarch64::vqaddq_u8(v.0, v.1) };
// CHECK-NEXT:     return v;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(p: *const i32, i: i32) -> i32 {
// CHECK-NEXT:     let r: int32x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4x2_t, int32x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_s32(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vgetq_lane_s32::<{ 1i32 }>(
// CHECK-NEXT:             core::arch::aarch64::int32x4_t::from(r.val[i as usize]),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum_escaped(p: *const f32) -> f32 {
// CHECK-NEXT:     let mut r: float32x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4x2_t, float32x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_f32(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut lanes: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const u8,
// CHECK-NEXT:             lanes.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             32 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut total: f32 = 0i32 as f32;
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         total += lanes[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut r#in: [i32; 8] = [1, 2, 3, 4, 5, 6, 7, 8];
// CHECK-NEXT:     let mut out: [i32; 8] = [0i32; 8];
// CHECK-NEXT:     deinterleave_add(r#in.as_mut_ptr() as *const i32, out.as_mut_ptr());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         print!("{} ", out[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let z: core::arch::aarch64::int32x4x2_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vzipq_s32(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(r#in.as_mut_ptr() as *const i32),
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(r#in.as_mut_ptr().add(4) as *const i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s: core::arch::aarch64::int32x4x2_t = swap(z);
// CHECK-NEXT:     unsafe { core::arch::aarch64::vst2q_s32(out.as_mut_ptr(), s) };
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         print!("{} ", out[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let built: core::arch::aarch64::int32x4x2_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::int32x4x2_t(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(r#in.as_mut_ptr().add(4) as *const i32),
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(r#in.as_mut_ptr() as *const i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { core::arch::aarch64::vst2q_s32(out.as_mut_ptr(), built) };
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         print!("{} ", out[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut bytes: [u8; 48] = [0u8; 48];
// CHECK-NEXT:     for i in 0i32..48i32 {
// CHECK-NEXT:         bytes[i as usize] = (i * 7) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let w: core::arch::aarch64::uint8x16x3_t = widen(bytes.as_mut_ptr() as *const u8);
// CHECK-NEXT:     let mut back: [u8; 48] = [0u8; 48];
// CHECK-NEXT:     unsafe { core::arch::aarch64::vst3q_u8(back.as_mut_ptr(), w) };
// CHECK-NEXT:     let mut sum: u32 = 0;
// CHECK-NEXT:     for i in 0i32..48i32 {
// CHECK-NEXT:         sum = sum.wrapping_add(back[i as usize] as u32);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u\n".as_ptr(), sum) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let __slate_printf_arg0 = pick(r#in.as_mut_ptr() as *const i32, 0i32);
// CHECK-NEXT:     let __slate_printf_arg1 = pick(r#in.as_mut_ptr() as *const i32, 1i32);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
// CHECK-NEXT:     let mut f: [f32; 8] = [
// CHECK-NEXT:         0.5f32, 1.5f32, 2.5f32, 3.5f32, 4.5f32, 5.5f32, 6.5f32, 7.5f32,
// CHECK-NEXT:     ];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%.1f\n".as_ptr(),
// CHECK-NEXT:             sum_escaped(f.as_mut_ptr() as *const f32) as f64,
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
