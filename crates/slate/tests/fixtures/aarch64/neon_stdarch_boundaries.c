#include <arm_neon.h>
#include <stdio.h>

static int32x4_t add3(int32x4_t a, int32x4_t b) { return vaddq_s32(vaddq_s32(a, b), b); }

static int32x4_t mix(int32x4_t a, int32x4_t b) { return vaddq_s32(a + b, b) * a; }

static uint8x16_t poly_unsigned(uint8x16_t a, poly8x16_t b) {
  return vaddq_u8(a, vreinterpretq_u8_p8(vmulq_p8(b, b)));
}

static float32x4_t nested_float(float32x4_t a) {
  return vmulq_f32(vaddq_f32(vabsq_f32(a), a), vdupq_n_f32(0.5f));
}

int main(void) {
  int32x4_t a = {1, -2, 3, -4};
  int32x4_t b = {10, 20, 30, 40};
  int32x4_t r = add3(a, b);
  int32x4_t m = mix(a, b);
  printf("%d %d %d %d\n", r[0], r[1], r[2], r[3]);
  printf("%d %d %d %d\n", m[0], m[1], m[2], m[3]);
  uint8x16_t u = vdupq_n_u8(3);
  poly8x16_t p = vdupq_n_p8(5);
  uint8x16_t q = poly_unsigned(u, p);
  printf("%u %u\n", q[0], q[15]);
  float32x4_t f = {-1.5f, 2.0f, -3.0f, 4.5f};
  float32x4_t g = nested_float(f);
  printf("%g %g %g %g\n", g[0], g[1], g[2], g[3]);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn add3(
// CHECK-NEXT:     a: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddq_s32(
// CHECK-NEXT:                 core::arch::aarch64::vaddq_s32(
// CHECK-NEXT:                     core::arch::aarch64::int32x4_t::from(a),
// CHECK-NEXT:                     core::arch::aarch64::int32x4_t::from(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::aarch64::int32x4_t::from(b),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mix(
// CHECK-NEXT:     a: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddq_s32(
// CHECK-NEXT:                 core::arch::aarch64::int32x4_t::from(a + b),
// CHECK-NEXT:                 core::arch::aarch64::int32x4_t::from(b),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     ) * a;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn poly_unsigned(
// CHECK-NEXT:     a: core::simd::Simd<u8, 16>,
// CHECK-NEXT:     b: core::simd::Simd<u8, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 16> {
// CHECK-NEXT:     return <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddq_u8(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a),
// CHECK-NEXT:                 core::arch::aarch64::vreinterpretq_u8_p8(
// CHECK-NEXT:                     core::arch::aarch64::vmulq_p8(
// CHECK-NEXT:                         core::arch::aarch64::poly8x16_t::from(b),
// CHECK-NEXT:                         core::arch::aarch64::poly8x16_t::from(b),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_float(a: core::simd::Simd<f32, 4>) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmulq_f32(
// CHECK-NEXT:                 core::arch::aarch64::vaddq_f32(
// CHECK-NEXT:                     core::arch::aarch64::vabsq_f32(
// CHECK-NEXT:                         core::arch::aarch64::float32x4_t::from(a),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::arch::aarch64::float32x4_t::from(a),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::aarch64::vdupq_n_f32(0.5f32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i32, -2i32, 3i32, -4i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [10i32, 20i32, 30i32, 40i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r: core::simd::Simd<i32, 4> = add3(a, b);
// CHECK-NEXT:     let m: core::simd::Simd<i32, 4> = mix(a, b);
// CHECK-NEXT:     println!("{} {} {} {}", r[0], r[1], r[2], r[3]);
// CHECK-NEXT:     println!("{} {} {} {}", m[0], m[1], m[2], m[3]);
// CHECK-NEXT:     let u: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vdupq_n_u8(3u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let p: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vdupq_n_p8(5u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let q: core::simd::Simd<u8, 16> = poly_unsigned(u, p);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u %u\n".as_ptr(), q[0] as i32, q[15] as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let f: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [-1.5f32, 2.0f32, -3.0f32, 4.5f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let g: core::simd::Simd<f32, 4> = nested_float(f);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             g[0] as f64,
// CHECK-NEXT:             g[1] as f64,
// CHECK-NEXT:             g[2] as f64,
// CHECK-NEXT:             g[3] as f64,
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
