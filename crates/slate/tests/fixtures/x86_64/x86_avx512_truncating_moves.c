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
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.qd.128"]
// CHECK-NEXT:     fn __slate_intrinsic_35d59d9f4ebfc4b(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.db.128"]
// CHECK-NEXT:     fn __slate_intrinsic_3828472ed150f34c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.qb.512"]
// CHECK-NEXT:     fn __slate_intrinsic_56aae8f628a9077f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.qb.256"]
// CHECK-NEXT:     fn __slate_intrinsic_6959a1a033acbf5(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.db.256"]
// CHECK-NEXT:     fn __slate_intrinsic_ab1f6310eea2afba(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.qw.256"]
// CHECK-NEXT:     fn __slate_intrinsic_b2309bee2c8b2e2e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.dw.128"]
// CHECK-NEXT:     fn __slate_intrinsic_cd11b628104d115c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.pmov.wb.128"]
// CHECK-NEXT:     fn __slate_intrinsic_d7e879209ed1cce7(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: i8,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_si512 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_undefined_si128() -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Simd::splat(0.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi16(
// CHECK-NEXT:     __w7: i16,
// CHECK-NEXT:     __w6: i16,
// CHECK-NEXT:     __w5: i16,
// CHECK-NEXT:     __w4: i16,
// CHECK-NEXT:     __w3: i16,
// CHECK-NEXT:     __w2: i16,
// CHECK-NEXT:     __w1: i16,
// CHECK-NEXT:     __w0: i16,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__w0, __w1, __w2, __w3, __w4, __w5, __w6, __w7],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi8(
// CHECK-NEXT:     __b15: i8,
// CHECK-NEXT:     __b14: i8,
// CHECK-NEXT:     __b13: i8,
// CHECK-NEXT:     __b12: i8,
// CHECK-NEXT:     __b11: i8,
// CHECK-NEXT:     __b10: i8,
// CHECK-NEXT:     __b9: i8,
// CHECK-NEXT:     __b8: i8,
// CHECK-NEXT:     __b7: i8,
// CHECK-NEXT:     __b6: i8,
// CHECK-NEXT:     __b5: i8,
// CHECK-NEXT:     __b4: i8,
// CHECK-NEXT:     __b3: i8,
// CHECK-NEXT:     __b2: i8,
// CHECK-NEXT:     __b1: i8,
// CHECK-NEXT:     __b0: i8,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         __b0,
// CHECK-NEXT:                         __b1,
// CHECK-NEXT:                         __b2,
// CHECK-NEXT:                         __b3,
// CHECK-NEXT:                         __b4,
// CHECK-NEXT:                         __b5,
// CHECK-NEXT:                         __b6,
// CHECK-NEXT:                         __b7,
// CHECK-NEXT:                         __b8,
// CHECK-NEXT:                         __b9,
// CHECK-NEXT:                         __b10,
// CHECK-NEXT:                         __b11,
// CHECK-NEXT:                         __b12,
// CHECK-NEXT:                         __b13,
// CHECK-NEXT:                         __b14,
// CHECK-NEXT:                         __b15,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_epi16(__w: i16) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi16(__w, __w, __w, __w, __w, __w, __w, __w) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_epi8(__b: i8) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         _mm_set_epi8(
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:             __b,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_si128() -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i64, 0i64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_undefined_si256() -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f64, 4>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::simd::Simd::splat(0.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setzero_si256() -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i64, 0i64, 0i64, 0i64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castsi512_si128(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__A, __A, [0, 1]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castsi512_si256(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__A, __A, [0, 1, 2, 3]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_loadu_si512(__P: *const ()) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__P as *const __loadu_si512)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_cvtepi32_epi8(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i8, 16>::from_bitmask((__M as u16) as u64),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i8>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi32_epi16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i16, 16>::from_bitmask(
// CHECK-NEXT:                     ((-1i32 as u16) as u16) as u64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i16>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     _mm256_undefined_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_cvtepi64_epi8(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_56aae8f628a9077f(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_cvtepi64_epi32(
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i32, 8>::from_bitmask((__M as u8) as u64),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i32>(__A),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi64_epi16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i16, 8>::from_bitmask(((-1i32 as u8) as u8) as u64),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i16>(__A),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     _mm_undefined_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_cvtepi32_epi8(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_3828472ed150f34c(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_cvtepi32_epi8(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_ab1f6310eea2afba(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_cvtepi32_epi16(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_cd11b628104d115c(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_cvtepi32_epi16(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i16, 8>::from_bitmask((__M as u8) as u64),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i16>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_cvtepi64_epi8(__A: core::simd::Simd<i64, 2>) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i8, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i8>(__A),
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i8, 0i8]);
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 },
// CHECK-NEXT:                 [0, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_cvtepi64_epi8(
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_6959a1a033acbf5(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_cvtepi64_epi32(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_35d59d9f4ebfc4b(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_cvtepi64_epi16(__A: core::simd::Simd<i64, 2>) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i16>(__A),
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i16, 0i16]);
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 },
// CHECK-NEXT:                 [0, 1, 2, 3, 3, 3, 3, 3]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_cvtepi64_epi16(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_b2309bee2c8b2e2e(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi16_epi8(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 32>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i8, 32>::from_bitmask(((-1i32 as u32) as u32) as u64),
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i8>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     _mm256_undefined_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_cvtepi16_epi8(
// CHECK-NEXT:     __O: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __M: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_d7e879209ed1cce7(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __O,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __M as i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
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
// CHECK-NEXT:         _mm512_loadu_si512(d.0.as_mut_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let vq: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         _mm512_loadu_si512(q.0.as_mut_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let vw: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         _mm512_loadu_si512(w.0.as_mut_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut dw: core::simd::Simd<i64, 4> = unsafe { _mm512_cvtepi32_epi16(vd) };
// CHECK-NEXT:     print_bytes(c"pmovdw".as_ptr(), core::ptr::addr_of_mut!(dw) as *const (), 32i32);
// CHECK-NEXT:     let mut db: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm512_mask_cvtepi32_epi8(_mm_set1_epi8(0x55i8), mask as u16, vd)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdb".as_ptr(), core::ptr::addr_of_mut!(db) as *const (), 16i32);
// CHECK-NEXT:     let mut qd: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         _mm512_maskz_cvtepi64_epi32(mask as u8, vq)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqd".as_ptr(), core::ptr::addr_of_mut!(qd) as *const (), 32i32);
// CHECK-NEXT:     let mut qw: core::simd::Simd<i64, 2> = unsafe { _mm512_cvtepi64_epi16(vq) };
// CHECK-NEXT:     print_bytes(c"pmovqw".as_ptr(), core::ptr::addr_of_mut!(qw) as *const (), 16i32);
// CHECK-NEXT:     let mut qb: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm512_mask_cvtepi64_epi8(_mm_set1_epi8(0x33i8), mask as u8, vq)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovqb".as_ptr(), core::ptr::addr_of_mut!(qb) as *const (), 16i32);
// CHECK-NEXT:     let mut wb: core::simd::Simd<i64, 4> = unsafe { _mm512_cvtepi16_epi8(vw) };
// CHECK-NEXT:     print_bytes(c"pmovwb".as_ptr(), core::ptr::addr_of_mut!(wb) as *const (), 32i32);
// CHECK-NEXT:     let mut dw256: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm256_mask_cvtepi32_epi16(
// CHECK-NEXT:             _mm_set1_epi16(-1i16),
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             _mm512_castsi512_si256(vd),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"pmovdw256".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(dw256) as *const (),
// CHECK-NEXT:         16i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let xd: core::simd::Simd<i64, 2> = unsafe { _mm512_castsi512_si128(vd) };
// CHECK-NEXT:     let xq: core::simd::Simd<i64, 2> = unsafe { _mm512_castsi512_si128(vq) };
// CHECK-NEXT:     let xw: core::simd::Simd<i64, 2> = unsafe { _mm512_castsi512_si128(vw) };
// CHECK-NEXT:     let yd: core::simd::Simd<i64, 4> = unsafe { _mm512_castsi512_si256(vd) };
// CHECK-NEXT:     let yq: core::simd::Simd<i64, 4> = unsafe { _mm512_castsi512_si256(vq) };
// CHECK-NEXT:     let fill: core::simd::Simd<i64, 2> = unsafe { _mm_set1_epi8(0x77i8) };
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_mask_cvtepi32_epi8(fill, mask as u8, xd)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"pmovdb128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm256_mask_cvtepi32_epi8(fill, mask as u8, yd) };
// CHECK-NEXT:     print_bytes(c"pmovdb256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm_mask_cvtepi32_epi16(fill, mask as u8, xd) };
// CHECK-NEXT:     print_bytes(c"pmovdw128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm_cvtepi64_epi8(xq) };
// CHECK-NEXT:     print_bytes(c"pmovqb128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm256_maskz_cvtepi64_epi8(mask as u8, yq) };
// CHECK-NEXT:     print_bytes(c"pmovqb256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm_mask_cvtepi64_epi32(fill, mask as u8, xq) };
// CHECK-NEXT:     print_bytes(c"pmovqd128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm_cvtepi64_epi16(xq) };
// CHECK-NEXT:     print_bytes(c"pmovqw128".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm256_mask_cvtepi64_epi16(fill, mask as u8, yq) };
// CHECK-NEXT:     print_bytes(c"pmovqw256".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe { _mm_mask_cvtepi16_epi8(fill, mask as u8, xw) };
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
