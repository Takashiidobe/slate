#include <immintrin.h>
#include <stdio.h>

static int gnu_sse2_intrinsics(void) {
  __m128i left  = _mm_setr_epi32(1, 2, 3, 4);
  __m128i right = _mm_set1_epi32(10);
  __m128i sum   = _mm_add_epi32(left, right);
  int     values[4];
  _mm_storeu_si128((__m128i *)values, sum);
  return values[0] + values[1] + values[2] + values[3];
}

__attribute__((target("ssse3"))) static int gnu_ssse3_intrinsics(void) {
  __m128i values   = _mm_setr_epi32(-1, -2, -3, -4);
  __m128i absolute = _mm_abs_epi32(values);
  int     result[4];
  _mm_storeu_si128((__m128i *)result, absolute);
  return result[0] + result[1] + result[2] + result[3];
}

__attribute__((target("avx2"))) static int gnu_avx2_intrinsics(void) {
  __m256i left    = _mm256_set1_epi32(3);
  __m256i right   = _mm256_set1_epi32(4);
  __m256i product = _mm256_mullo_epi32(left, right);
  int     values[8];
  _mm256_storeu_si256((__m256i *)values, product);
  return values[0] + values[7];
}

__attribute__((target("bmi2"))) static unsigned int gnu_bmi2_intrinsics(void) {
  return _pdep_u32(5u, 0x55u);
}

__attribute__((target("sse4.2"))) static unsigned int
gnu_crc32_intrinsics(void) {
  return _mm_crc32_u32(0u, 0x12345678u);
}

int main(void) {
  int ssse3 = __builtin_cpu_supports("ssse3") ? gnu_ssse3_intrinsics() : -1;
  int avx2  = __builtin_cpu_supports("avx2") ? gnu_avx2_intrinsics() : -1;
  unsigned int bmi2 =
      __builtin_cpu_supports("bmi2") ? gnu_bmi2_intrinsics() : 0;
  unsigned int crc =
      __builtin_cpu_supports("sse4.2") ? gnu_crc32_intrinsics() : 0;
  printf("%d %d %d %u %u\n", gnu_sse2_intrinsics(), ssse3, avx2, bmi2, crc);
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
// CHECK-NEXT: fn gnu_sse2_intrinsics() -> i32 {
// CHECK-NEXT:     let left: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_epi32(1i32, 2i32, 3i32, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let right: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set1_epi32(10i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let sum: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_add_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     left,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     right,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut values: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (values.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 sum,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     values.0[0] + values.0[1] + values.0[2] + values.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: unsafe fn gnu_ssse3_intrinsics() -> i32 {
// CHECK-NEXT:     let values: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_epi32(-1i32, -2i32, -3i32, -4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let absolute: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_abs_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     values,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut result: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (result.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 absolute,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     result.0[0] + result.0[1] + result.0[2] + result.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: unsafe fn gnu_avx2_intrinsics() -> i32 {
// CHECK-NEXT:     let left: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi32(3i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let right: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi32(4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let product: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mullo_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     left,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     right,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut values: __SlateAlign16<[i32; 8]> = __SlateAlign16([0i32; 8]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (values.0.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 product,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     values.0[0] + values.0[7]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: unsafe fn gnu_bmi2_intrinsics() -> u32 {
// CHECK-NEXT:     unsafe { core::arch::x86_64::_pdep_u32(5u32, 0x55u32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: unsafe fn gnu_crc32_intrinsics() -> u32 {
// CHECK-NEXT:     unsafe { core::arch::x86_64::_mm_crc32_u32(0u32, 0x12345678u32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let ssse3: i32 = if std::arch::is_x86_feature_detected!("ssse3") {
// CHECK-NEXT:         unsafe { gnu_ssse3_intrinsics() }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     };
// CHECK-NEXT:     let avx2: i32 = if std::arch::is_x86_feature_detected!("avx2") {
// CHECK-NEXT:         unsafe { gnu_avx2_intrinsics() }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     };
// CHECK-NEXT:     let bmi2: u32 = if std::arch::is_x86_feature_detected!("bmi2") {
// CHECK-NEXT:         unsafe { gnu_bmi2_intrinsics() }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     let crc: u32 = if std::arch::is_x86_feature_detected!("sse4.2") {
// CHECK-NEXT:         unsafe { gnu_crc32_intrinsics() }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %u %u\n".as_ptr(),
// CHECK-NEXT:             gnu_sse2_intrinsics(),
// CHECK-NEXT:             ssse3,
// CHECK-NEXT:             avx2,
// CHECK-NEXT:             bmi2,
// CHECK-NEXT:             crc,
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
