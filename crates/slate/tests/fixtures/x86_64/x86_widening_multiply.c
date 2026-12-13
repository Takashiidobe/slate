#include <immintrin.h>
#include <stdio.h>

__attribute__((noinline)) static __m128i mul_epu32(__m128i a, __m128i b) { return _mm_mul_epu32(a, b); }

__attribute__((target("sse4.1"), noinline)) static __m128i mul_epi32(__m128i a, __m128i b) {
  return _mm_mul_epi32(a, b);
}

__attribute__((target("avx2"), noinline)) static void avx2_products(const int *x, const int *y, unsigned long long *unsigned_out, unsigned long long *signed_out) {
  __m256i a = _mm256_loadu_si256((const __m256i *)x);
  __m256i b = _mm256_loadu_si256((const __m256i *)y);
  _mm256_storeu_si256((__m256i *)unsigned_out, _mm256_mul_epu32(a, b));
  _mm256_storeu_si256((__m256i *)signed_out, _mm256_mul_epi32(a, b));
}

int main(void) {
  unsigned long long out[4], wide_unsigned[4], wide_signed[4];
  __m128i a = _mm_set_epi32(0x7fffffff, (int)0x89abcdef, 7, (int)0xfffffff1);
  __m128i b = _mm_set_epi32(5, (int)0xdeadbeef, 0x12345678, (int)0x80000000);

  _mm_storeu_si128((__m128i *)out, mul_epu32(a, b));
  printf("%llx %llx\n", out[0], out[1]);
  _mm_storeu_si128((__m128i *)out, mul_epi32(a, b));
  printf("%llx %llx\n", out[0], out[1]);

  int x[8] = {(int)0xfffffff1, 7, (int)0x89abcdef, 0x7fffffff, (int)0xffffffff, 3, (int)0xcafebabe, 1};
  int y[8] = {(int)0x80000000, 0x12345678, (int)0xdeadbeef, 5, 0x10000, 9, 0x0badf00d, 2};
  avx2_products(x, y, wide_unsigned, wide_signed);
  printf("%llx %llx %llx %llx\n", wide_unsigned[0], wide_unsigned[1], wide_unsigned[2], wide_unsigned[3]);
  printf("%llx %llx %llx %llx\n", wide_signed[0], wide_signed[1], wide_signed[2], wide_signed[3]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn mul_epu32(
// CHECK-NEXT:     a: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     b: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mul_epu32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.1")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn mul_epi32(
// CHECK-NEXT:     a: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     b: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mul_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx2_products(
// CHECK-NEXT:     x: &[i32],
// CHECK-NEXT:     y: &[i32],
// CHECK-NEXT:     unsigned_out: &mut [u64],
// CHECK-NEXT:     signed_out: &mut [u64],
// CHECK-NEXT: ) {
// CHECK-NEXT:     let a: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (x.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (y.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (unsigned_out.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_mul_epu32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (signed_out.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_mul_epi32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut out: __SlateAlign16<[u64; 4]> = __SlateAlign16([0u64; 4]);
// CHECK-NEXT:     let mut wide_unsigned: __SlateAlign16<[u64; 4]> = __SlateAlign16([0u64; 4]);
// CHECK-NEXT:     let mut wide_signed: __SlateAlign16<[u64; 4]> = __SlateAlign16([0u64; 4]);
// CHECK-NEXT:     let a: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set_epi32(
// CHECK-NEXT:                 0x7fffffffi32,
// CHECK-NEXT:                 0x89abcdefu32 as i32,
// CHECK-NEXT:                 7i32,
// CHECK-NEXT:                 0xfffffff1u32 as i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set_epi32(
// CHECK-NEXT:                 5i32,
// CHECK-NEXT:                 0xdeadbeefu32 as i32,
// CHECK-NEXT:                 0x12345678i32,
// CHECK-NEXT:                 0x80000000u32 as i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 mul_epu32(a, b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%llx %llx\n".as_ptr(), out.0[0], out.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 mul_epi32(a, b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%llx %llx\n".as_ptr(), out.0[0], out.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let x: __SlateAlign16<[i32; 8]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             0xfffffff1u32 as i32,
// CHECK-NEXT:             7i32,
// CHECK-NEXT:             0x89abcdefu32 as i32,
// CHECK-NEXT:             0x7fffffffi32,
// CHECK-NEXT:             0xffffffffu32 as i32,
// CHECK-NEXT:             3i32,
// CHECK-NEXT:             0xcafebabeu32 as i32,
// CHECK-NEXT:             1i32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let y: __SlateAlign16<[i32; 8]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             0x80000000u32 as i32,
// CHECK-NEXT:             0x12345678i32,
// CHECK-NEXT:             0xdeadbeefu32 as i32,
// CHECK-NEXT:             5i32,
// CHECK-NEXT:             0x10000i32,
// CHECK-NEXT:             9i32,
// CHECK-NEXT:             0x0badf00di32,
// CHECK-NEXT:             2i32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         avx2_products(
// CHECK-NEXT:             x.0.as_slice(),
// CHECK-NEXT:             y.0.as_slice(),
// CHECK-NEXT:             wide_unsigned.0.as_mut_slice(),
// CHECK-NEXT:             wide_signed.0.as_mut_slice(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%llx %llx %llx %llx\n".as_ptr(),
// CHECK-NEXT:             wide_unsigned.0[0],
// CHECK-NEXT:             wide_unsigned.0[1],
// CHECK-NEXT:             wide_unsigned.0[2],
// CHECK-NEXT:             wide_unsigned.0[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%llx %llx %llx %llx\n".as_ptr(),
// CHECK-NEXT:             wide_signed.0[0],
// CHECK-NEXT:             wide_signed.0[1],
// CHECK-NEXT:             wide_signed.0[2],
// CHECK-NEXT:             wide_signed.0[3],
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
