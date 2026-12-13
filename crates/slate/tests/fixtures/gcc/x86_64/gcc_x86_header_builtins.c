#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx2"), noinline)) static void avx2_ops(int seed) {
  double  d[4];
  __m256d a = _mm256_set1_pd(seed * 1.5);
  __m256d b = _mm256_setr_pd(1.0, -2.0, 3.0, -4.0);
  _mm256_storeu_pd(d, _mm256_and_pd(a, b));
  printf("and_pd %.1f %.1f\n", d[0], d[3]);
  _mm256_storeu_pd(d, _mm256_round_pd(_mm256_mul_pd(a, b), _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC));
  printf("round_pd %.1f %.1f\n", d[1], d[2]);
}

__attribute__((target("avx512f,avx512vl,avx512vnni"), noinline)) static void avx512_ops(unsigned mask, int seed) {
  int     out[16];
  double  dd[8];
  __m512i a = _mm512_set1_epi32(seed * 3);
  __m512i b = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  _mm512_storeu_si512(out, _mm512_mullo_epi32(a, b));
  printf("mullo %d %d\n", out[1], out[15]);
  _mm512_storeu_si512(out, _mm512_mask_add_epi32(a, (__mmask16)mask, a, b));
  printf("mask_add %d %d\n", out[0], out[2]);
  _mm512_storeu_pd(dd, _mm512_mask_add_pd(_mm512_set1_pd(-1.0), (__mmask8)mask, _mm512_set1_pd(seed), _mm512_set1_pd(0.5)));
  printf("add_pd %.1f %.1f\n", dd[0], dd[1]);
  printf("test_mask %04x\n", _mm512_test_epi32_mask(a, b));
  printf("cmp_mask %04x\n", _mm512_cmp_epi32_mask(a, b, _MM_CMPINT_LT));
  __m256i acc = _mm256_dpbusd_epi32(_mm256_set1_epi32(1), _mm256_set1_epi8(2), _mm256_set1_epi8((char)seed));
  printf("dpbusd %d\n", _mm256_extract_epi32(acc, 0));
}

int main(int argc, char **argv) {
  (void)argv;
  avx2_ops(argc);
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl") && __builtin_cpu_supports("avx512vnni"))
    avx512_ops(0x5555u * (unsigned)argc, argc);
  else
    printf("skip avx512\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx2_ops(seed: i32) {
// CHECK-NEXT:     let mut d: __SlateAlign16<[f64; 4]> = __SlateAlign16([0 as f64; 4]);
// CHECK-NEXT:     let a: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_pd((seed as f64) * 1.5f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_pd(1.0f64, -2.0f64, 3.0f64, -4.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_pd(
// CHECK-NEXT:             d.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_and_pd(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"and_pd %.1f %.1f\n".as_ptr(), d.0[0], d.0[3]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_pd(
// CHECK-NEXT:             d.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_round_pd::<{ (0x01i32 | 0x08i32)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm256_mul_pd(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                                         a,
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                                         b,
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"round_pd %.1f %.1f\n".as_ptr(), d.0[1], d.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512vnni")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512_ops(mask: u32, seed: i32) {
// CHECK-NEXT:     let mut out: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     let mut dd: __SlateAlign16<[f64; 8]> = __SlateAlign16([0 as f64; 8]);
// CHECK-NEXT:     let a: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi32(seed * 3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_epi32(
// CHECK-NEXT:                 0i32, 1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, 8i32, 9i32, 10i32, 11i32,
// CHECK-NEXT:                 12i32, 13i32, 14i32, 15i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_si512(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut core::arch::x86_64::__m512i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mullo_epi32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("mullo {} {}", out.0[1], out.0[15]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_si512(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut core::arch::x86_64::__m512i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_add_epi32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u16,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("mask_add {} {}", out.0[0], out.0[2]);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_pd(0.5f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_pd(seed as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_pd(
// CHECK-NEXT:             dd.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_add_pd(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_pd(-1.0f64),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"add_pd %.1f %.1f\n".as_ptr(), dd.0[0], dd.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"test_mask %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_test_epi32_mask(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmp_mask %04x\n".as_ptr(),
// CHECK-NEXT:             ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                     <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:                     core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi8(seed as i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi8(2i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let acc: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_dpbusd_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_epi32(1i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     [[V_3]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     [[V_2]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "dpbusd {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_extract_epi32::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     acc,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe { avx2_ops(argc) };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vnni") {
// CHECK-NEXT:         unsafe { avx512_ops(0x5555u32.wrapping_mul(argc as u32), argc) };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("skip avx512");
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
