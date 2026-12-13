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
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.sse42.crc32.32.32"]
// CHECK-NEXT:     fn __slate_intrinsic_bb0fc9957c7d16f([[ARG_0]]: u32, [[ARG_1:arg[0-9]+]]: u32) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_si128 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 2>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_si256 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::__builtin_ia32_pdep_si;
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_crc32_u32(__C: u32, __D: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_bb0fc9957c7d16f(__C, __D) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_add_epi32(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __b: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                 __a,
// CHECK-NEXT:             )
// CHECK-NEXT:                 + core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                     __b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi32(
// CHECK-NEXT:     __i3: i32,
// CHECK-NEXT:     __i2: i32,
// CHECK-NEXT:     __i1: i32,
// CHECK-NEXT:     __i0: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__i0, __i1, __i2, __i3],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_epi32(__i: i32) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi32(__i, __i, __i, __i) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setr_epi32(
// CHECK-NEXT:     __i0: i32,
// CHECK-NEXT:     __i1: i32,
// CHECK-NEXT:     __i2: i32,
// CHECK-NEXT:     __i3: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi32(__i3, __i2, __i1, __i0) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_storeu_si128(
// CHECK-NEXT:     __p: *mut core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __b: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p as *mut __storeu_si128)).__v).write_unaligned(__b)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_abs_epi32(__a: core::simd::Simd<i64, 2>) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Simd::from_array(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         __a,
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_array()
// CHECK-NEXT:                     .map(|__lane| __lane.wrapping_abs()),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_si256(
// CHECK-NEXT:     __p: *mut core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p as *mut __storeu_si256)).__v).write_unaligned(__a)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_epi32(
// CHECK-NEXT:     __i0: i32,
// CHECK-NEXT:     __i1: i32,
// CHECK-NEXT:     __i2: i32,
// CHECK-NEXT:     __i3: i32,
// CHECK-NEXT:     __i4: i32,
// CHECK-NEXT:     __i5: i32,
// CHECK-NEXT:     __i6: i32,
// CHECK-NEXT:     __i7: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__i7, __i6, __i5, __i4, __i3, __i2, __i1, __i0],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set1_epi32(__i: i32) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi32(__i, __i, __i, __i, __i, __i, __i, __i) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mullo_epi32(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __b: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                 __a,
// CHECK-NEXT:             )
// CHECK-NEXT:                 * core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                     __b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _pdep_u32(__X: u32, __Y: u32) -> u32 {
// CHECK-NEXT:     unsafe { __builtin_ia32_pdep_si(__X, __Y) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_sse2_intrinsics() -> i32 {
// CHECK-NEXT:     let left: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_setr_epi32(1i32, 2i32, 3i32, 4i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let right: core::simd::Simd<i64, 2> = unsafe { _mm_set1_epi32(10i32) };
// CHECK-NEXT:     let sum: core::simd::Simd<i64, 2> = unsafe { _mm_add_epi32(left, right) };
// CHECK-NEXT:     let mut values: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_si128(values.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>, sum)
// CHECK-NEXT:     };
// CHECK-NEXT:     values.0[0] + values.0[1] + values.0[2] + values.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: unsafe fn gnu_ssse3_intrinsics() -> i32 {
// CHECK-NEXT:     let values: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_setr_epi32(-1i32, -2i32, -3i32, -4i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let absolute: core::simd::Simd<i64, 2> = unsafe { _mm_abs_epi32(values) };
// CHECK-NEXT:     let mut result: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_si128(
// CHECK-NEXT:             result.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>,
// CHECK-NEXT:             absolute,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     result.0[0] + result.0[1] + result.0[2] + result.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: unsafe fn gnu_avx2_intrinsics() -> i32 {
// CHECK-NEXT:     let left: core::simd::Simd<i64, 4> = unsafe { _mm256_set1_epi32(3i32) };
// CHECK-NEXT:     let right: core::simd::Simd<i64, 4> = unsafe { _mm256_set1_epi32(4i32) };
// CHECK-NEXT:     let product: core::simd::Simd<i64, 4> = unsafe { _mm256_mullo_epi32(left, right) };
// CHECK-NEXT:     let mut values: __SlateAlign16<[i32; 8]> = __SlateAlign16([0i32; 8]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_si256(
// CHECK-NEXT:             values.0.as_mut_ptr() as *mut core::simd::Simd<i64, 4>,
// CHECK-NEXT:             product,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     values.0[0] + values.0[7]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: unsafe fn gnu_bmi2_intrinsics() -> u32 {
// CHECK-NEXT:     unsafe { _pdep_u32(5u32, 0x55u32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: unsafe fn gnu_crc32_intrinsics() -> u32 {
// CHECK-NEXT:     unsafe { _mm_crc32_u32(0u32, 0x12345678u32) }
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
