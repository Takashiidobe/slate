#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t bits_f32(float x) {
  uint32_t b;
  memcpy(&b, &x, 4);
  return b;
}

static uint64_t bits_f64(double x) {
  uint64_t b;
  memcpy(&b, &x, 8);
  return b;
}

static float32x4_t vec_mls(float32x4_t a, float32x4_t b, float32x4_t c) {
  return a - b * c;
}

static float32x4_t vec_mla(float32x4_t a, float32x4_t b, float32x4_t c) {
  return b * c + a;
}

static float32x4_t vec_mul_sub(float32x4_t a, float32x4_t b, float32x4_t c) {
  return b * c - a;
}

static float32x4_t vec_off(float32x4_t a, float32x4_t b, float32x4_t c) {
#pragma STDC FP_CONTRACT OFF
  return a - b * c;
}

static float64x2_t vec_mls_f64(float64x2_t a, float64x2_t b, float64x2_t c) {
  return a - b * c;
}

static float scalar_mls(float a, float b, float c) {
  return a - b * c;
}

static double scalar_off(double a, double b, double c) {
#pragma STDC FP_CONTRACT OFF
  return a - b * c;
}

int main(void) {
  volatile float s1 = 1.0f / 3.0f;
  volatile float s2 = 3.0f + 1e-7f;
  volatile float s3 = 1.0f / 9.0f;
  float32x4_t a = vdupq_n_f32(s1);
  float32x4_t b = vdupq_n_f32(s2);
  float32x4_t c = vdupq_n_f32(s3);
  float32x4_t r1 = vec_mls(a, b, c);
  float32x4_t r2 = vec_mla(a, b, c);
  float32x4_t r3 = vec_mul_sub(a, b, c);
  float32x4_t r4 = vec_off(a, b, c);
  volatile double d1 = 0x1.fffffffffffffp+0;
  double d2 = d1;
  double d3 = d1 * d1;
  float64x2_t r5 = vec_mls_f64(vdupq_n_f64(d3), vdupq_n_f64(d1), vdupq_n_f64(d2));
  printf("%08x %08x %08x %08x %08x %016llx %016llx\n",
         bits_f32(vgetq_lane_f32(r1, 0)),
         bits_f32(vgetq_lane_f32(r2, 0)),
         bits_f32(vgetq_lane_f32(r3, 0)),
         bits_f32(vgetq_lane_f32(r4, 0)),
         bits_f32(scalar_mls(s1, s2, s3)),
         (unsigned long long)bits_f64(vgetq_lane_f64(r5, 0)),
         (unsigned long long)bits_f64(scalar_off(d3, d1, d2)));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn bits_f32(mut x: f32) -> u32 {
// CHECK-NEXT:     let mut b: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(x) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             4 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bits_f64(mut x: f64) -> u64 {
// CHECK-NEXT:     let mut b: u64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(x) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vec_mls(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::arch::aarch64::float32x4_t {
// CHECK-NEXT:     return core::arch::aarch64::float32x4_t::from(
// CHECK-NEXT:         std::simd::StdFloat::mul_add(-b, c, a),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vec_mla(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::arch::aarch64::float32x4_t {
// CHECK-NEXT:     return core::arch::aarch64::float32x4_t::from(std::simd::StdFloat::mul_add(b, c, a));
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vec_mul_sub(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::arch::aarch64::float32x4_t {
// CHECK-NEXT:     return core::arch::aarch64::float32x4_t::from(
// CHECK-NEXT:         std::simd::StdFloat::mul_add(b, c, -a),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vec_off(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::arch::aarch64::float32x4_t {
// CHECK-NEXT:     return core::arch::aarch64::float32x4_t::from(a - b * c);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vec_mls_f64(
// CHECK-NEXT:     a: core::arch::aarch64::float64x2_t,
// CHECK-NEXT:     b: core::arch::aarch64::float64x2_t,
// CHECK-NEXT:     c: core::arch::aarch64::float64x2_t,
// CHECK-NEXT: ) -> core::arch::aarch64::float64x2_t {
// CHECK-NEXT:     return core::arch::aarch64::float64x2_t::from(
// CHECK-NEXT:         std::simd::StdFloat::mul_add(
// CHECK-NEXT:             -<core::simd::Simd<f64, 2>>::from(b),
// CHECK-NEXT:             <core::simd::Simd<f64, 2>>::from(c),
// CHECK-NEXT:             <core::simd::Simd<f64, 2>>::from(a),
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scalar_mls(a: f32, b: f32, c: f32) -> f32 {
// CHECK-NEXT:     (-b).mul_add(c, a)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scalar_off(a: f64, b: f64, c: f64) -> f64 {
// CHECK-NEXT:     a - b * c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let s1: f32 = 1.0f32 / 3.0f32;
// CHECK-NEXT:     let s2: f32 = 3.0f32 + 1e-7f32;
// CHECK-NEXT:     let s3: f32 = 1.0f32 / 9.0f32;
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(s1)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(s2)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let c: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(s3)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let r1: core::arch::aarch64::float32x4_t = vec_mls(a, b, c);
// CHECK-NEXT:     let r2: core::arch::aarch64::float32x4_t = vec_mla(a, b, c);
// CHECK-NEXT:     let r3: core::arch::aarch64::float32x4_t = vec_mul_sub(a, b, c);
// CHECK-NEXT:     let r4: core::arch::aarch64::float32x4_t = vec_off(a, b, c);
// CHECK-NEXT:     let d1: f64 = 1.9999999999999998f64;
// CHECK-NEXT:     let d2: f64 = unsafe { core::ptr::read_volatile(core::ptr::addr_of!(d1)) };
// CHECK-NEXT:     let d3: f64 = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(d1))
// CHECK-NEXT:             * core::ptr::read_volatile(core::ptr::addr_of!(d1))
// CHECK-NEXT:     };
// CHECK-NEXT:     let r5: core::arch::aarch64::float64x2_t = unsafe {
// CHECK-NEXT:         vec_mls_f64(
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f64(d3),
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f64(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(d1)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f64(d2),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{:08x} {:08x} {:08x} {:08x} {:08x} {:016x} {:016x}",
// CHECK-NEXT:         bits_f32(unsafe { core::arch::aarch64::vgetq_lane_f32::<{ 0i32 }>(r1) }),
// CHECK-NEXT:         bits_f32(unsafe { core::arch::aarch64::vgetq_lane_f32::<{ 0i32 }>(r2) }),
// CHECK-NEXT:         bits_f32(unsafe { core::arch::aarch64::vgetq_lane_f32::<{ 0i32 }>(r3) }),
// CHECK-NEXT:         bits_f32(unsafe { core::arch::aarch64::vgetq_lane_f32::<{ 0i32 }>(r4) }),
// CHECK-NEXT:         bits_f32(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 scalar_mls(
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(s1)),
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(s2)),
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(s3)),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         bits_f64(unsafe { core::arch::aarch64::vgetq_lane_f64::<{ 0i32 }>(r5) }) as u64,
// CHECK-NEXT:         bits_f64(
// CHECK-NEXT:             scalar_off(
// CHECK-NEXT:                 d3,
// CHECK-NEXT:                 unsafe { core::ptr::read_volatile(core::ptr::addr_of!(d1)) },
// CHECK-NEXT:                 d2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         ) as u64
// CHECK-NEXT:     );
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
