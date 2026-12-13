/* { dg-options "-mavx2 -mfma" } */
#include <immintrin.h>
#include <stdio.h>

static int gather_sum(const int *table, __m256i index) {
    __m256i v = _mm256_i32gather_epi32(table, index, 4);
    __m128i lo = _mm256_castsi256_si128(v);
    __m128i hi = _mm256_extracti128_si256(v, 1);
    __m128i sum = _mm_add_epi32(lo, hi);
    sum = _mm_hadd_epi32(sum, sum);
    sum = _mm_hadd_epi32(sum, sum);
    return _mm_cvtsi128_si32(sum);
}

static float fused(float a, float b, float c) {
    __m256 r = _mm256_fmadd_ps(_mm256_set1_ps(a), _mm256_set1_ps(b), _mm256_set1_ps(c));
    return _mm256_cvtss_f32(r);
}

static int (*pick(void))(const int *, __m256i) { return gather_sum; }

int main(void) {
    int table[16];
    for (int i = 0; i < 16; i++)
        table[i] = i * i;
    __m256i index = _mm256_setr_epi32(1, 3, 5, 7, 9, 11, 13, 15);
    printf("%d\n", gather_sum(table, index));
    printf("%d\n", pick()(table, _mm256_set1_epi32(2)));
    printf("%.1f\n", fused(1.5f, 2.0f, 0.25f));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-mavx2 -mfma" }
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,avx2,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.gather_sum")]
// CHECK-NEXT: unsafe fn gather_sum(table: *const i32, index: core::simd::Simd<i64, 4>) -> i32 {
// CHECK-NEXT:     let v: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_i32gather_epi32::<{ 4i32 }>(
// CHECK-NEXT:                 table,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     index,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let lo: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_castsi256_si128(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let hi: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_extracti128_si256::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut sum: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_add_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     lo,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     hi,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     sum = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_hadd_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     sum,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     sum,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     sum = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_hadd_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     sum,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     sum,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_cvtsi128_si32(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 sum,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,avx2,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn fused(a: f32, b: f32, c: f32) -> f32 {
// CHECK-NEXT:     let r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_fmadd_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_ps(a),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_ps(b),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_ps(c),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_cvtss_f32(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                 r,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,avx2,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn pick() -> Option<unsafe fn(*const i32, core::simd::Simd<i64, 4>) -> i32> {
// CHECK-NEXT:     Some(gather_sum)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,avx2,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut table: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         table.0[i as usize] = i * i;
// CHECK-NEXT:     }
// CHECK-NEXT:     let index: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_epi32(
// CHECK-NEXT:                 1i32, 3i32, 5i32, 7i32, 9i32, 11i32, 13i32, 15i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __slate_printf_arg0 = unsafe {
// CHECK-NEXT:         gather_sum(table.0.as_mut_ptr() as *const i32, index)
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     let __slate_printf_arg0 = unsafe {
// CHECK-NEXT:         pick()
// CHECK-NEXT:             .unwrap()(
// CHECK-NEXT:             table.0.as_mut_ptr() as *const i32,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_set1_epi32(2i32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%.1f\n".as_ptr(), fused(1.5f32, 2.0f32, 0.25f32) as f64)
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
