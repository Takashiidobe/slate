#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512vl,avx512bw"), noinline)) static void selects(
    unsigned mask, const long long *a, const long long *b, long long *q512, int *d256, short *w128, char *b128) {
  __m512i qa = _mm512_loadu_si512(a);
  __m512i qb = _mm512_loadu_si512(b);
  _mm512_storeu_si512(q512, _mm512_mask_sub_epi64(qa, (__mmask8)mask, qa, qb));
  __m256i da = _mm256_loadu_si256((const __m256i *)a);
  __m256i db = _mm256_loadu_si256((const __m256i *)b);
  _mm256_storeu_si256((__m256i *)d256, _mm256_mask_add_epi32(da, (__mmask8)mask, da, db));
  __m128i wa = _mm_loadu_si128((const __m128i *)a);
  __m128i wb = _mm_loadu_si128((const __m128i *)b);
  _mm_storeu_si128((__m128i *)w128, _mm_mask_add_epi16(wa, (__mmask8)mask, wa, wb));
  _mm_storeu_si128((__m128i *)b128, _mm_maskz_add_epi8(mask, wa, wb));
}

int main(void) {
  long long a[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  long long b[8] = {100, 200, 300, 400, 500, 600, 700, 800};
  long long q[8];
  int d[8];
  short w[8];
  char c[16];
  if (!__builtin_cpu_supports("avx512vl") || !__builtin_cpu_supports("avx512bw")) {
    printf("skip\n");
    return 0;
  }
  for (unsigned mask = 0; mask < 256; mask += 37) {
    selects(mask, a, b, q, d, w, c);
    printf("%u:", mask);
    for (int i = 0; i < 8; i++)
      printf(" %lld %d %d", q[i], d[i], w[i]);
    for (int i = 0; i < 16; i++)
      printf(" %d", c[i]);
    printf("\n");
  }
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
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512bw")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn selects(
// CHECK-NEXT:     mask: u32,
// CHECK-NEXT:     a: &[i64],
// CHECK-NEXT:     b: &[i64],
// CHECK-NEXT:     q512: &mut [i64],
// CHECK-NEXT:     d256: &mut [i32],
// CHECK-NEXT:     w128: &mut [i16],
// CHECK-NEXT:     b128: &mut [i8],
// CHECK-NEXT: ) {
// CHECK-NEXT:     let qa: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 a.as_ptr() as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let qb: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 b.as_ptr() as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_si512(
// CHECK-NEXT:             q512.as_mut_ptr() as *mut core::arch::x86_64::__m512i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_sub_epi64(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             qa,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             qa,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             qb,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let da: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (a.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let db: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (b.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (d256.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_mask_add_epi32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             da,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             da,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             db,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let wa: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_si128(
// CHECK-NEXT:                 (a.as_ptr() as *const core::simd::Simd<i64, 2>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m128i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let wb: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_si128(
// CHECK-NEXT:                 (b.as_ptr() as *const core::simd::Simd<i64, 2>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m128i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (w128.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_add_epi16(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                             wa,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                             wa,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                             wb,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (b128.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_maskz_add_epi8(
// CHECK-NEXT:                         mask as u16,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                             wa,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                             wb,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: __SlateAlign16<[i64; 8]> = __SlateAlign16(
// CHECK-NEXT:         [1i64, 2i64, 3i64, 4i64, 5i64, 6i64, 7i64, 8i64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: __SlateAlign16<[i64; 8]> = __SlateAlign16(
// CHECK-NEXT:         [100i64, 200i64, 300i64, 400i64, 500i64, 600i64, 700i64, 800i64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut q: __SlateAlign16<[i64; 8]> = __SlateAlign16([0i64; 8]);
// CHECK-NEXT:     let mut d: __SlateAlign16<[i32; 8]> = __SlateAlign16([0i32; 8]);
// CHECK-NEXT:     let mut w: __SlateAlign16<[i16; 8]> = __SlateAlign16([0i16; 8]);
// CHECK-NEXT:     let mut c: __SlateAlign16<[i8; 16]> = __SlateAlign16([0i8; 16]);
// CHECK-NEXT:     if !std::arch::is_x86_feature_detected!("avx512vl")
// CHECK-NEXT:         || !std::arch::is_x86_feature_detected!("avx512bw") {
// CHECK-NEXT:         println!("skip");
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut mask: u32 = 0;
// CHECK-NEXT:     while mask < 256 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             selects(
// CHECK-NEXT:                 mask,
// CHECK-NEXT:                 a.0.as_slice(),
// CHECK-NEXT:                 b.0.as_slice(),
// CHECK-NEXT:                 q.0.as_mut_slice(),
// CHECK-NEXT:                 d.0.as_mut_slice(),
// CHECK-NEXT:                 w.0.as_mut_slice(),
// CHECK-NEXT:                 c.0.as_mut_slice(),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%u:".as_ptr(), mask) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         for i in 0i32..8i32 {
// CHECK-NEXT:             let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 slate_support::printf(
// CHECK-NEXT:                     c" %lld %d %d".as_ptr(),
// CHECK-NEXT:                     q.0[i as usize],
// CHECK-NEXT:                     d.0[i as usize],
// CHECK-NEXT:                     w.0[i as usize] as i32,
// CHECK-NEXT:                 )
// CHECK-NEXT:             };
// CHECK-NEXT:             slate_support::__slate_flush_stdout();
// CHECK-NEXT:         }
// CHECK-NEXT:         for i in 0i32..16i32 {
// CHECK-NEXT:             print!(" {}", c.0[i as usize] as i32);
// CHECK-NEXT:             let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         }
// CHECK-NEXT:         println!("");
// CHECK-NEXT:         mask = mask.wrapping_add(37);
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
