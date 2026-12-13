#include <x86intrin.h>
#include <stdio.h>

static void print_bytes(const char *name, __m128i v) {
  unsigned char bytes[16];
  _mm_storeu_si128((__m128i *)bytes, v);
  printf("%s", name);
  for (int i = 0; i < 16; i++)
    printf(" %02x", bytes[i]);
  printf("\n");
}

__attribute__((target("xop"), noinline)) static void xop_rotate(void) {
  __m128i v = _mm_set_epi32(0x80010203, 0x01020304, 0xfedcba98, 0x7f00ff01);
  print_bytes("roti8", _mm_roti_epi8(v, 3));
  print_bytes("roti16", _mm_roti_epi16(v, -5));
  print_bytes("roti32", _mm_roti_epi32(v, 8));
  print_bytes("roti64", _mm_roti_epi64(v, 63));
  print_bytes("roti32_wide", _mm_roti_epi32(v, 100));
}

__attribute__((target("xop"), noinline)) static void xop_compare(void) {
  __m128i a = _mm_set_epi16(1, 2, 3, 4, 5, 6, 7, -8);
  __m128i b = _mm_set1_epi16(4);
  print_bytes("comlt_epu16", _mm_comlt_epu16(a, b));
  print_bytes("comlt_epi16", _mm_comlt_epi16(a, b));
  print_bytes("com_epi32_0", _mm_com_epi32(a, b, 0));
  print_bytes("comle_epi8", _mm_comle_epi8(a, b));
  print_bytes("comgt_epu8", _mm_comgt_epu8(a, b));
  print_bytes("comge_epi32", _mm_comge_epi32(a, b));
  print_bytes("comge_epu32", _mm_comge_epu32(a, b));
  print_bytes("comeq_epi64", _mm_comeq_epi64(a, a));
  print_bytes("comneq_epu64", _mm_comneq_epu64(a, b));
  print_bytes("comfalse_epi16", _mm_comfalse_epi16(a, b));
  print_bytes("comtrue_epu16", _mm_comtrue_epu16(a, b));
}

__attribute__((target("avx512f,avx512vl"), noinline)) static void avx512_rotate(void) {
  __m128i v = _mm_set_epi32(0x80010203, 0x01020304, 0xfedcba98, 0x7f00ff01);
  print_bytes("rol_epi32", _mm_rol_epi32(v, 7));
  print_bytes("ror_epi32", _mm_ror_epi32(v, 7));
  print_bytes("rol_epi64", _mm_rol_epi64(v, 33));
  print_bytes("ror_epi64", _mm_ror_epi64(v, 70));
  __m256i w = _mm256_set_epi64x(1, -2, 0x0123456789abcdefLL, 0x8000000000000001LL);
  __m256i r = _mm256_ror_epi32(_mm256_rol_epi64(w, 12), 31);
  print_bytes("ymm_lo", _mm256_castsi256_si128(r));
  print_bytes("ymm_hi", _mm256_extracti128_si256(r, 1));
  __m512i z = _mm512_set1_epi64(0x0123456789abcdefLL);
  __m512i s = _mm512_ror_epi64(_mm512_rol_epi32(z, 1), 4);
  print_bytes("zmm", _mm512_castsi512_si128(s));
}

int main(void) {
  if (__builtin_cpu_supports("xop")) {
    xop_rotate();
    xop_compare();
  } else {
    printf("xop unavailable\n");
  }
  if (__builtin_cpu_supports("avx512vl"))
    avx512_rotate();
  else
    printf("avx512vl unavailable\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(xop_target_feature)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.fshl.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_1bc8d9aa837844dc(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.fshl.v16i32"]
// CHECK-NEXT:     fn __slate_intrinsic_2eaf736fdbedec4a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.fshl.v4i64"]
// CHECK-NEXT:     fn __slate_intrinsic_724b6fbb73377204(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.fshr.v2i64"]
// CHECK-NEXT:     fn __slate_intrinsic_83899232c928831(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.fshl.v2i64"]
// CHECK-NEXT:     fn __slate_intrinsic_85151c380726746d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.fshr.v8i64"]
// CHECK-NEXT:     fn __slate_intrinsic_87f4037334ff8a2c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.fshl.v8i16"]
// CHECK-NEXT:     fn __slate_intrinsic_a62c5e0d07cdf470(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.fshr.v8i32"]
// CHECK-NEXT:     fn __slate_intrinsic_b6c8977ff897c321(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.fshr.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_d90acc28a18f4792(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.fshl.v16i8"]
// CHECK-NEXT:     fn __slate_intrinsic_f347c2b5d64af931(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_si128 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 2>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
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
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 8> = unsafe {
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
// CHECK-NEXT: unsafe fn _mm_set1_epi16(__w: i16) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi16(__w, __w, __w, __w, __w, __w, __w, __w) };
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
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_epi64x(
// CHECK-NEXT:     __a: i64,
// CHECK-NEXT:     __b: i64,
// CHECK-NEXT:     __c: i64,
// CHECK-NEXT:     __d: i64,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__d, __c, __b, __a]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_castsi256_si128(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__a, __a, [0, 1]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_epi64(__d: i64) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__d, __d, __d, __d, __d, __d, __d, __d],
// CHECK-NEXT:             );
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
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comgt_epu8(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<u8, 16> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comlt_epu16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<u16, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comtrue_epu16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             !core::simd::Simd::splat(0i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comge_epu32(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<u32, 4> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comneq_epu64(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         <core::simd::Simd<u64, 2> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                     __B,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comle_epi8(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<i8, 16> as core::simd::cmp::SimdPartialOrd>::simd_le(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comlt_epi16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<i16, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comfalse_epi16(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Simd::splat(0i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comge_epi32(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_comeq_epi64(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return <core::simd::Simd<i64, 2> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __B,
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn print_bytes(name: *const i8, v: core::simd::Simd<i64, 2>) {
// CHECK-NEXT:     let mut bytes: __SlateAlign16<[u8; 16]> = __SlateAlign16([0u8; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_si128(bytes.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>, v)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %02x".as_ptr(), bytes.0[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn xop_rotate() {
// CHECK-NEXT:     let v: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_set_epi32(-2147417597i32, 0x01020304i32, -19088744i32, 0x7f00ff01i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"roti8".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_f347c2b5d64af931(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     core::simd::Simd::splat(3i8),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"roti16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_a62c5e0d07cdf470(
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                     core::simd::Simd::splat(251i16),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"roti32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_1bc8d9aa837844dc(
// CHECK-NEXT:                     [[V_2]],
// CHECK-NEXT:                     [[V_2]],
// CHECK-NEXT:                     core::simd::Simd::splat(8i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"roti64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             __slate_intrinsic_85151c380726746d(v, v, core::simd::Simd::splat(63i64))
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"roti32_wide".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_1bc8d9aa837844dc(
// CHECK-NEXT:                     [[V_3]],
// CHECK-NEXT:                     [[V_3]],
// CHECK-NEXT:                     core::simd::Simd::splat(100i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn xop_compare() {
// CHECK-NEXT:     let a: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_set_epi16(1i16, 2i16, 3i16, 4i16, 5i16, 6i16, 7i16, -8i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 2> = unsafe { _mm_set1_epi16(4i16) };
// CHECK-NEXT:     print_bytes(c"comlt_epu16".as_ptr(), unsafe { _mm_comlt_epu16(a, b) });
// CHECK-NEXT:     print_bytes(c"comlt_epi16".as_ptr(), unsafe { _mm_comlt_epi16(a, b) });
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"com_epi32_0".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     print_bytes(c"comle_epi8".as_ptr(), unsafe { _mm_comle_epi8(a, b) });
// CHECK-NEXT:     print_bytes(c"comgt_epu8".as_ptr(), unsafe { _mm_comgt_epu8(a, b) });
// CHECK-NEXT:     print_bytes(c"comge_epi32".as_ptr(), unsafe { _mm_comge_epi32(a, b) });
// CHECK-NEXT:     print_bytes(c"comge_epu32".as_ptr(), unsafe { _mm_comge_epu32(a, b) });
// CHECK-NEXT:     print_bytes(c"comeq_epi64".as_ptr(), unsafe { _mm_comeq_epi64(a, a) });
// CHECK-NEXT:     print_bytes(c"comneq_epu64".as_ptr(), unsafe { _mm_comneq_epu64(a, b) });
// CHECK-NEXT:     print_bytes(c"comfalse_epi16".as_ptr(), unsafe { _mm_comfalse_epi16(a, b) });
// CHECK-NEXT:     print_bytes(c"comtrue_epu16".as_ptr(), unsafe { _mm_comtrue_epu16(a, b) });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512_rotate() {
// CHECK-NEXT:     let v: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_set_epi32(-2147417597i32, 0x01020304i32, -19088744i32, 0x7f00ff01i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"rol_epi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_1bc8d9aa837844dc(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     core::simd::Simd::splat(7i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(v)
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"ror_epi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_d90acc28a18f4792(
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                     core::simd::Simd::splat(7i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"rol_epi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             __slate_intrinsic_85151c380726746d(v, v, core::simd::Simd::splat(33i64))
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     print_bytes(
// CHECK-NEXT:         c"ror_epi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             __slate_intrinsic_83899232c928831(v, v, core::simd::Simd::splat(70i64))
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let w: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         _mm256_set_epi64x(1i64, -2i64, 0x0123456789abcdefi64, -9223372036854775807i64)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_2]]: core::simd::Simd<i32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:             __slate_intrinsic_724b6fbb73377204(w, w, core::simd::Simd::splat(12i64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_b6c8977ff897c321(
// CHECK-NEXT:                 [[V_2]],
// CHECK-NEXT:                 [[V_2]],
// CHECK-NEXT:                 core::simd::Simd::splat(31i32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"ymm_lo".as_ptr(), unsafe { _mm256_castsi256_si128(r) });
// CHECK-NEXT:     print_bytes(c"ymm_hi".as_ptr(), core::simd::simd_swizzle!(r, [2, 3]));
// CHECK-NEXT:     let z: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         _mm512_set1_epi64(0x0123456789abcdefi64)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_3]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(z)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_2eaf736fdbedec4a([[V_3]], [[V_3]], core::simd::Simd::splat(1i32)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         __slate_intrinsic_87f4037334ff8a2c([[V_4]], [[V_4]], core::simd::Simd::splat(4i64))
// CHECK-NEXT:     };
// CHECK-NEXT:     print_bytes(c"zmm".as_ptr(), unsafe { _mm512_castsi512_si128(s) });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("xop") {
// CHECK-NEXT:         unsafe { xop_rotate() };
// CHECK-NEXT:         unsafe { xop_compare() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("xop unavailable");
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         unsafe { avx512_rotate() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("avx512vl unavailable");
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
