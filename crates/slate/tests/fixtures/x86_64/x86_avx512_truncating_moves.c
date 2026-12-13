#include <immintrin.h>
#include <stdio.h>

static void print_bytes(const char *name, const void *p, int n) {
  const unsigned char *b = p;
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512vl,avx512bw"), noinline)) static void truncations(unsigned mask, int seed) {
  int       d[16];
  long long q[8];
  short     w[32];
  for (int i = 0; i < 16; i++)
    d[i] = seed * 0x01010101 * (i + 1);
  for (int i = 0; i < 8; i++)
    q[i] = (long long)seed * 0x0102030405060708ll * (i + 1);
  for (int i = 0; i < 32; i++)
    w[i] = (short)(seed * 0x0123 * (i + 1));
  __m512i vd = _mm512_loadu_si512(d);
  __m512i vq = _mm512_loadu_si512(q);
  __m512i vw = _mm512_loadu_si512(w);

  __m256i dw = _mm512_cvtepi32_epi16(vd);
  print_bytes("pmovdw", &dw, 32);
  __m128i db = _mm512_mask_cvtepi32_epi8(_mm_set1_epi8(0x55), (__mmask16)mask, vd);
  print_bytes("pmovdb", &db, 16);
  __m256i qd = _mm512_maskz_cvtepi64_epi32((__mmask8)mask, vq);
  print_bytes("pmovqd", &qd, 32);
  __m128i qw = _mm512_cvtepi64_epi16(vq);
  print_bytes("pmovqw", &qw, 16);
  __m128i qb = _mm512_mask_cvtepi64_epi8(_mm_set1_epi8(0x33), (__mmask8)mask, vq);
  print_bytes("pmovqb", &qb, 16);
  __m256i wb = _mm512_cvtepi16_epi8(vw);
  print_bytes("pmovwb", &wb, 32);
  __m128i dw256 = _mm256_mask_cvtepi32_epi16(_mm_set1_epi16(-1), (__mmask8)mask, _mm512_castsi512_si256(vd));
  print_bytes("pmovdw256", &dw256, 16);

  __m128i xd = _mm512_castsi512_si128(vd), xq = _mm512_castsi512_si128(vq), xw = _mm512_castsi512_si128(vw);
  __m256i yd = _mm512_castsi512_si256(vd), yq = _mm512_castsi512_si256(vq);
  __m128i fill = _mm_set1_epi8(0x77);
  __m128i r;
  r = _mm_mask_cvtepi32_epi8(fill, (__mmask8)mask, xd);
  print_bytes("pmovdb128", &r, 16);
  r = _mm256_mask_cvtepi32_epi8(fill, (__mmask8)mask, yd);
  print_bytes("pmovdb256", &r, 16);
  r = _mm_mask_cvtepi32_epi16(fill, (__mmask8)mask, xd);
  print_bytes("pmovdw128", &r, 16);
  r = _mm_cvtepi64_epi8(xq);
  print_bytes("pmovqb128", &r, 16);
  r = _mm256_maskz_cvtepi64_epi8((__mmask8)mask, yq);
  print_bytes("pmovqb256", &r, 16);
  r = _mm_mask_cvtepi64_epi32(fill, (__mmask8)mask, xq);
  print_bytes("pmovqd128", &r, 16);
  r = _mm_cvtepi64_epi16(xq);
  print_bytes("pmovqw128", &r, 16);
  r = _mm256_mask_cvtepi64_epi16(fill, (__mmask8)mask, yq);
  print_bytes("pmovqw256", &r, 16);
  r = _mm_mask_cvtepi16_epi8(fill, (__mmask8)mask, xw);
  print_bytes("pmovwb128", &r, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  truncations(0xb6u * (unsigned)argc, argc);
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
// CHECK-NEXT: fn print_bytes(name: *const i8, p: *const (), n: i32) {
// CHECK-NEXT:     let b: *const u8 = p as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *b.offset(i as isize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512bw")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn truncations(mask: u32, seed: i32) {
// CHECK-NEXT:     let mut d: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     let mut q: __SlateAlign16<[i64; 8]> = __SlateAlign16([0i64; 8]);
// CHECK-NEXT:     let mut w: __SlateAlign16<[i16; 32]> = __SlateAlign16([0i16; 32]);
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         d.0[i as usize] = seed * 0x01010101 * (i + 1);
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         q.0[i as usize] = (seed as i64) * 0x0102030405060708 * ((i + 1) as i64);
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         w.0[i as usize] = (seed * 0x0123 * (i + 1)) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     let vd: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 d.0.as_mut_ptr() as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let vq: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 q.0.as_mut_ptr() as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let vw: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 w.0.as_mut_ptr() as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut dw: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvtepi32_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdw".as_ptr(), core::ptr::addr_of_mut!(dw) as *const (), 32i32);
// CHECK-NEXT:     let mut db: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvtepi32_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi8(0x55i8),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdb".as_ptr(), core::ptr::addr_of_mut!(db) as *const (), 16i32);
// CHECK-NEXT:     let mut qd: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_cvtepi64_epi32(
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqd".as_ptr(), core::ptr::addr_of_mut!(qd) as *const (), 32i32);
// CHECK-NEXT:     let mut qw: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvtepi64_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqw".as_ptr(), core::ptr::addr_of_mut!(qw) as *const (), 16i32);
// CHECK-NEXT:     let mut qb: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvtepi64_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi8(0x33i8),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqb".as_ptr(), core::ptr::addr_of_mut!(qb) as *const (), 16i32);
// CHECK-NEXT:     let mut wb: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvtepi16_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vw,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovwb".as_ptr(), core::ptr::addr_of_mut!(wb) as *const (), 32i32);
// CHECK-NEXT:     let mut dw256: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_cvtepi32_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi16(-1i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castsi512_si256(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                                 vd,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"pmovdw256".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(dw256) as *const (),
// CHECK-NEXT:         16i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let xd: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castsi512_si128(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let xq: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castsi512_si128(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let xw: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castsi512_si128(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vw,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let yd: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castsi512_si256(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let yq: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castsi512_si256(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     vq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let fill: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set1_epi8(0x77i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_cvtepi32_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdb128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_cvtepi32_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     yd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdb256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_cvtepi32_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xd,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdw128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_cvtepi64_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqb128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_cvtepi64_epi8(
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     yq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqb256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_cvtepi64_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqd128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_cvtepi64_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqw128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_cvtepi64_epi16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     yq,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqw256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_cvtepi16_epi8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     fill,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     xw,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovwb128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe { truncations(0xb6u32.wrapping_mul(argc as u32), argc) };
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
