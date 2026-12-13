#include <mmintrin.h>
#include <xmmintrin.h>
#include <tmmintrin.h>
#include <stdio.h>
#include <string.h>

static void show(const char *name, __m64 v) {
  unsigned int w[2];
  memcpy(w, &v, 8);
  printf("%s %08x%08x\n", name, w[1], w[0]);
}

static void showps(const char *name, __m128 v) {
  float f[4];
  memcpy(f, &v, 16);
  printf("%s %g %g %g %g\n", name, f[0], f[1], f[2], f[3]);
}

__attribute__((noinline)) static void arith(int seed) {
  __m64 a = _mm_set_pi16(-32768, 32767, (short)(seed * 1000), -2);
  __m64 b = _mm_setr_pi16(-1, 300, 32767, (short)-seed);
  __m64 c = _mm_set_pi8(-128, 127, 100, -100, 50, (char)seed, -1, 0);
  __m64 d = _mm_setr_pi8(1, -1, 127, -128, 90, -90, 0, (char)(seed * 3));
  __m64 e = _mm_set_pi32(0x7fffffff, -seed);
  __m64 f = _mm_setr_pi32(-0x7fffffff, 3);
  show("set1", _mm_add_pi8(_mm_set1_pi8(-3), _mm_add_pi16(_mm_set1_pi16(7), _mm_set1_pi32(seed))));
  show("paddb", _mm_add_pi8(c, d));
  show("paddw", _mm_add_pi16(a, b));
  show("paddd", _mm_add_pi32(e, f));
  show("paddsb", _mm_adds_pi8(c, d));
  show("paddsw", _mm_adds_pi16(a, b));
  show("paddusb", _mm_adds_pu8(c, d));
  show("paddusw", _mm_adds_pu16(a, b));
  show("psubb", _mm_sub_pi8(c, d));
  show("psubw", _mm_sub_pi16(a, b));
  show("psubd", _mm_sub_pi32(e, f));
  show("psubsb", _mm_subs_pi8(c, d));
  show("psubsw", _mm_subs_pi16(a, b));
  show("psubusb", _mm_subs_pu8(c, d));
  show("psubusw", _mm_subs_pu16(a, b));
  show("pmaddwd", _mm_madd_pi16(a, b));
  show("pmaddwd_min", _mm_madd_pi16(_mm_set1_pi16(-32768), _mm_set1_pi16(-32768)));
  show("pmulhw", _mm_mulhi_pi16(a, b));
  show("pmullw", _mm_mullo_pi16(a, b));
  show("pmulhuw", _mm_mulhi_pu16(a, b));
  show("pand", _mm_and_si64(a, c));
  show("pandn", _mm_andnot_si64(a, c));
  show("por", _mm_or_si64(a, c));
  show("pxor", _mm_xor_si64(a, c));
  show("pcmpeqb", _mm_cmpeq_pi8(c, _mm_set_pi8(-128, 0, 100, 0, 50, 0, -1, 1)));
  show("pcmpeqw", _mm_cmpeq_pi16(a, _mm_set_pi16(-32768, 0, 0, -2)));
  show("pcmpeqd", _mm_cmpeq_pi32(e, _mm_set_pi32(0x7fffffff, 0)));
  show("pcmpgtb", _mm_cmpgt_pi8(c, d));
  show("pcmpgtw", _mm_cmpgt_pi16(a, b));
  show("pcmpgtd", _mm_cmpgt_pi32(e, f));
  show("add_si64", _mm_add_si64(e, f));
  show("sub_si64", _mm_sub_si64(f, e));
  show("pmaxsw", _mm_max_pi16(a, b));
  show("pmaxub", _mm_max_pu8(c, d));
  show("pminsw", _mm_min_pi16(a, b));
  show("pminub", _mm_min_pu8(c, d));
  show("pavgb", _mm_avg_pu8(c, d));
  show("pavgw", _mm_avg_pu16(a, b));
  show("psadbw", _mm_sad_pu8(c, d));
  printf("pmovmskb %x\n", _mm_movemask_pi8(c));
  _mm_empty();
}

__attribute__((noinline)) static void shifts(int seed) {
  __m64 a = _mm_set_pi16(-32768, 0x1234, (short)seed, -7);
  __m64 n = _mm_cvtsi32_si64(seed + 2), big = _mm_cvtsi32_si64(70), wide = _mm_set_pi32(1, 0);
  show("psllw", _mm_sll_pi16(a, n));
  show("psllwi", _mm_slli_pi16(a, seed + 3));
  show("psllw16", _mm_sll_pi16(a, _mm_cvtsi32_si64(16)));
  show("pslld", _mm_sll_pi32(a, n));
  show("pslldi", _mm_slli_pi32(a, 31));
  show("psllq", _mm_sll_si64(a, n));
  show("psllqi", _mm_slli_si64(a, 63));
  show("psllq64", _mm_sll_si64(a, big));
  show("psrlw", _mm_srl_pi16(a, n));
  show("psrlwi", _mm_srli_pi16(a, 15));
  show("psrld", _mm_srl_pi32(a, wide));
  show("psrldi", _mm_srli_pi32(a, seed + 7));
  show("psrlq", _mm_srl_si64(a, n));
  show("psrlqi", _mm_srli_si64(a, 64));
  show("psraw", _mm_sra_pi16(a, n));
  show("psrawi", _mm_srai_pi16(a, 40));
  show("psrad", _mm_sra_pi32(a, big));
  show("psradi", _mm_srai_pi32(a, seed + 4));
  _mm_empty();
}

__attribute__((noinline)) static void shuffles(int seed) {
  __m64 a = _mm_setr_pi8(1, 2, 3, 4, 5, 6, 7, (char)seed);
  __m64 b = _mm_setr_pi8(-1, -2, -3, -4, -5, -6, -7, -8);
  __m64 w = _mm_set_pi16(400, -300, 200, (short)-seed);
  __m64 v = _mm_set_pi32(-70000, 70000);
  __m64 stream = _mm_setzero_si64();
  show("packsswb", _mm_packs_pi16(w, _mm_set_pi16(-129, 128, 127, -128)));
  show("packssdw", _mm_packs_pi32(v, _mm_set_pi32(seed, -seed)));
  show("packuswb", _mm_packs_pu16(w, _mm_set_pi16(-1, 255, 256, 0)));
  show("punpckhbw", _mm_unpackhi_pi8(a, b));
  show("punpckhwd", _mm_unpackhi_pi16(a, b));
  show("punpckhdq", _mm_unpackhi_pi32(a, b));
  show("punpcklbw", _mm_unpacklo_pi8(a, b));
  show("punpcklwd", _mm_unpacklo_pi16(a, b));
  show("punpckldq", _mm_unpacklo_pi32(a, b));
  show("pshufw", _mm_shuffle_pi16(w, 0x1b));
  show("pinsrw", _mm_insert_pi16(w, 0xabcd + seed, 2));
  printf("pextrw %d %d\n", _mm_extract_pi16(w, 0), _mm_extract_pi16(w, 3));
  printf("to_int %d\n", _mm_cvtsi64_si32(v));
  show("from_int", _mm_cvtsi32_si64(-seed));
  show("setzero", _mm_setzero_si64());
  show("setr_pi32", _mm_setr_pi32(seed, 2));
  _mm_stream_pi(&stream, _mm_set_pi32(seed, 9));
  show("stream", stream);
  _mm_empty();
}

__attribute__((noinline)) static void conversions(int seed) {
  __m128 x = _mm_setr_ps(2.5f, -3.5f, 1e10f, (float)seed);
  __m64 i = _mm_set_pi32(-seed, 123456789);
  show("cvtps_pi32", _mm_cvtps_pi32(x));
  show("cvttps_pi32", _mm_cvttps_pi32(_mm_setr_ps(-2.9f, 1e10f, 0, 0)));
  __m128 y = _mm_cvtpi32_ps(_mm_setr_ps(7.0f, 7.0f, 7.0f, 7.0f), i);
  _mm_empty();
  showps("cvtpi32_ps", y);
}

__attribute__((target("ssse3"), noinline)) static void ssse3(int seed) {
  __m64 a = _mm_set_pi16(-32768, 32767, -3, (short)seed);
  __m64 b = _mm_set_pi16(32767, 2, -32768, -5);
  __m64 c = _mm_setr_pi8(-128, 127, -3, 0, 5, (char)-seed, 100, -100);
  __m64 d = _mm_setr_pi8(-1, 0, 1, -128, 127, 2, -2, 0);
  show("abs_pi8", _mm_abs_pi8(c));
  show("abs_pi16", _mm_abs_pi16(a));
  show("abs_pi32", _mm_abs_pi32(_mm_set_pi32(-0x7fffffff - 1, -seed)));
  show("alignr3", _mm_alignr_pi8(a, b, 3));
  show("alignr12", _mm_alignr_pi8(a, b, 12));
  show("alignr16", _mm_alignr_pi8(a, b, 16));
  show("hadd_pi16", _mm_hadd_pi16(a, b));
  show("hadd_pi32", _mm_hadd_pi32(a, b));
  show("hadds_pi16", _mm_hadds_pi16(a, b));
  show("hsub_pi16", _mm_hsub_pi16(a, b));
  show("hsub_pi32", _mm_hsub_pi32(a, b));
  show("hsubs_pi16", _mm_hsubs_pi16(a, b));
  show("maddubs", _mm_maddubs_pi16(_mm_set1_pi8(-1), _mm_set1_pi8(127)));
  show("maddubs_neg", _mm_maddubs_pi16(_mm_set1_pi8(-1), _mm_set1_pi8(-128)));
  show("mulhrs", _mm_mulhrs_pi16(a, b));
  show("shuffle_pi8", _mm_shuffle_pi8(c, _mm_setr_pi8(7, 6, -1, 0, 9, 1, (char)0x83, 2)));
  show("sign_pi8", _mm_sign_pi8(c, d));
  show("sign_pi16", _mm_sign_pi16(a, b));
  show("sign_pi32", _mm_sign_pi32(_mm_set_pi32(-0x7fffffff - 1, seed), _mm_set_pi32(-1, 0)));
  _mm_empty();
}

int main(int argc, char **argv) {
  (void)argv;
  arith(argc);
  shifts(argc);
  shuffles(argc);
  conversions(argc);
  ssse3(argc);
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
// CHECK-NEXT:     #[link_name = "llvm.x86.mmx.emms"]
// CHECK-NEXT:     fn __slate_intrinsic_89b011d83671620f();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_init_v2si;
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_ext_v2si;
// CHECK-NEXT: use slate_support::__builtin_ia32_packsswb;
// CHECK-NEXT: use slate_support::__builtin_ia32_packssdw;
// CHECK-NEXT: use slate_support::__builtin_ia32_packuswb;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpckhbw;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpckhwd;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpckhdq;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpcklbw;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpcklwd;
// CHECK-NEXT: use slate_support::__builtin_ia32_punpckldq;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddb;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddw;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddd;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddq;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddsb;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddusb;
// CHECK-NEXT: use slate_support::__builtin_ia32_paddusw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubb;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubd;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubq;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubsb;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubusb;
// CHECK-NEXT: use slate_support::__builtin_ia32_psubusw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmaddwd;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmulhw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmullw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psllw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psllwi;
// CHECK-NEXT: use slate_support::__builtin_ia32_pslld;
// CHECK-NEXT: use slate_support::__builtin_ia32_pslldi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psllq;
// CHECK-NEXT: use slate_support::__builtin_ia32_psllqi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psraw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrawi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrad;
// CHECK-NEXT: use slate_support::__builtin_ia32_psradi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrlw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrlwi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrld;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrldi;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrlq;
// CHECK-NEXT: use slate_support::__builtin_ia32_psrlqi;
// CHECK-NEXT: use slate_support::__builtin_ia32_pand;
// CHECK-NEXT: use slate_support::__builtin_ia32_pandn;
// CHECK-NEXT: use slate_support::__builtin_ia32_por;
// CHECK-NEXT: use slate_support::__builtin_ia32_pxor;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpeqb;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpgtb;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpeqw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpgtw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpeqd;
// CHECK-NEXT: use slate_support::__builtin_ia32_pcmpgtd;
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_init_v4hi;
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_init_v8qi;
// CHECK-NEXT: use slate_support::__builtin_ia32_cvtps2pi;
// CHECK-NEXT: use slate_support::__builtin_ia32_cvttps2pi;
// CHECK-NEXT: use slate_support::__builtin_ia32_cvtpi2ps;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmaxsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmaxub;
// CHECK-NEXT: use slate_support::__builtin_ia32_pminsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pminub;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmovmskb;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmulhuw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pavgb;
// CHECK-NEXT: use slate_support::__builtin_ia32_pavgw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psadbw;
// CHECK-NEXT: use slate_support::__builtin_ia32_movntq;
// CHECK-NEXT: use slate_support::__builtin_ia32_phaddw;
// CHECK-NEXT: use slate_support::__builtin_ia32_phaddd;
// CHECK-NEXT: use slate_support::__builtin_ia32_phaddsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_phsubw;
// CHECK-NEXT: use slate_support::__builtin_ia32_phsubd;
// CHECK-NEXT: use slate_support::__builtin_ia32_phsubsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmaddubsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pmulhrsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pshufb;
// CHECK-NEXT: use slate_support::__builtin_ia32_psignb;
// CHECK-NEXT: use slate_support::__builtin_ia32_psignw;
// CHECK-NEXT: use slate_support::__builtin_ia32_psignd;
// CHECK-NEXT: use slate_support::__builtin_ia32_pabsb;
// CHECK-NEXT: use slate_support::__builtin_ia32_pabsw;
// CHECK-NEXT: use slate_support::__builtin_ia32_pabsd;
// CHECK-NEXT: use slate_support::__builtin_ia32_pshufw;
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_set_v4hi;
// CHECK-NEXT: use slate_support::__builtin_ia32_vec_ext_v4hi;
// CHECK-NEXT: use slate_support::__builtin_ia32_palignr;
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_empty() {
// CHECK-NEXT:     unsafe { __slate_intrinsic_89b011d83671620f() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cvtsi32_si64(__i: i32) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_vec_init_v2si(__i, 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cvtsi64_si32(__i: core::simd::Simd<i32, 2>) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __builtin_ia32_vec_ext_v2si(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(__i),
// CHECK-NEXT:             0i32,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_packs_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_packsswb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_packs_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_packssdw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                         __m1,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                         __m2,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_packs_pu16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_packuswb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpackhi_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_punpckhbw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpackhi_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_punpckhwd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpackhi_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_punpckhdq(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpacklo_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_punpcklbw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpacklo_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_punpcklwd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_unpacklo_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_punpckldq(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_add_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_paddb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_add_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_paddw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_add_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_paddd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_add_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_paddq(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_adds_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_paddsb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_adds_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_paddsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_adds_pu8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_paddusb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_adds_pu16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_paddusw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sub_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_psubb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sub_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psubw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sub_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psubd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sub_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psubq(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_subs_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_psubsb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_subs_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psubsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_subs_pu8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_psubusb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_subs_pu16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psubusw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_madd_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pmaddwd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         __m1,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         __m2,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_mulhi_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmulhw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_mullo_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmullw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sll_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psllw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __count,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_slli_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psllwi(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sll_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pslld(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_slli_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pslldi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __count,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sll_si64(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psllq(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __count,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_slli_si64(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psllqi(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sra_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psraw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __count,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srai_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psrawi(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sra_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psrad(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srai_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psradi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __count,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srl_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psrlw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __count,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srli_pi16(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psrlwi(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srl_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psrld(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srli_pi32(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psrldi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __count,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srl_si64(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psrlq(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __count,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_srli_si64(
// CHECK-NEXT:     __m: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __count: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psrlqi(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                             __m,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     __count,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_and_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pand(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_andnot_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pandn(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_or_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_por(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_xor_si64(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pxor(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpeq_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pcmpeqb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpgt_pi8(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pcmpgtb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpeq_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pcmpeqw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpgt_pi16(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pcmpgtw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __m2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpeq_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pcmpeqd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cmpgt_pi32(
// CHECK-NEXT:     __m1: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __m2: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pcmpgtd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __m2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setzero_si64() -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe { core::mem::transmute::<i64, core::simd::Simd<i32, 2>>(0i64) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set_pi32(__i1: i32, __i0: i32) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_vec_init_v2si(__i0, __i1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set_pi16(__w3: i16, __w2: i16, __w1: i16, __w0: i16) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_vec_init_v4hi(__w0, __w1, __w2, __w3),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set_pi8(
// CHECK-NEXT:     __b7: i8,
// CHECK-NEXT:     __b6: i8,
// CHECK-NEXT:     __b5: i8,
// CHECK-NEXT:     __b4: i8,
// CHECK-NEXT:     __b3: i8,
// CHECK-NEXT:     __b2: i8,
// CHECK-NEXT:     __b1: i8,
// CHECK-NEXT:     __b0: i8,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_vec_init_v8qi(
// CHECK-NEXT:                     __b0,
// CHECK-NEXT:                     __b1,
// CHECK-NEXT:                     __b2,
// CHECK-NEXT:                     __b3,
// CHECK-NEXT:                     __b4,
// CHECK-NEXT:                     __b5,
// CHECK-NEXT:                     __b6,
// CHECK-NEXT:                     __b7,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_pi32(__i0: i32, __i1: i32) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi32(__i1, __i0);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_pi16(
// CHECK-NEXT:     __w0: i16,
// CHECK-NEXT:     __w1: i16,
// CHECK-NEXT:     __w2: i16,
// CHECK-NEXT:     __w3: i16,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi16(__w3, __w2, __w1, __w0);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_pi8(
// CHECK-NEXT:     __b0: i8,
// CHECK-NEXT:     __b1: i8,
// CHECK-NEXT:     __b2: i8,
// CHECK-NEXT:     __b3: i8,
// CHECK-NEXT:     __b4: i8,
// CHECK-NEXT:     __b5: i8,
// CHECK-NEXT:     __b6: i8,
// CHECK-NEXT:     __b7: i8,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi8(__b7, __b6, __b5, __b4, __b3, __b2, __b1, __b0);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set1_pi32(__i: i32) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi32(__i, __i);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set1_pi16(__w: i16) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi16(__w, __w, __w, __w);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set1_pi8(__b: i8) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return _mm_set_pi8(__b, __b, __b, __b, __b, __b, __b, __b);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cvtps_pi32(__A: core::simd::Simd<f32, 4>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_cvtps2pi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cvttps_pi32(__A: core::simd::Simd<f32, 4>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_cvttps2pi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_cvtpi32_ps(
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             __builtin_ia32_cvtpi2ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __B,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_max_pi16(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmaxsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_max_pu8(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pmaxub(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_min_pi16(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pminsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_min_pu8(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pminub(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_movemask_pi8(__A: core::simd::Simd<i32, 2>) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __builtin_ia32_pmovmskb(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_mulhi_pu16(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmulhuw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_avg_pu8(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pavgb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_avg_pu16(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pavgw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_sad_pu8(
// CHECK-NEXT:     __A: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                 __builtin_ia32_psadbw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __A,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __B,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_stream_pi(__P: *mut core::simd::Simd<i32, 2>, __A: core::simd::Simd<i32, 2>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __builtin_ia32_movntq(
// CHECK-NEXT:             __P as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 2>, u64>(__A),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hadd_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_phaddw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hadd_pi32(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_phaddd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __X,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __Y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hadds_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_phaddsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hsub_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_phsubw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hsub_pi32(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_phsubd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __X,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __Y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_hsubs_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_phsubsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maddubs_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmaddubsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mulhrs_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pmulhrsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_shuffle_pi8(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pshufb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_sign_pi8(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_psignb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_sign_pi16(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_psignw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __Y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_sign_pi32(
// CHECK-NEXT:     __X: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_psignd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __X,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __Y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_abs_pi8(__X: core::simd::Simd<i32, 2>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __builtin_ia32_pabsb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_abs_pi16(__X: core::simd::Simd<i32, 2>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 __builtin_ia32_pabsw(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             __X,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_abs_pi32(__X: core::simd::Simd<i32, 2>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             __builtin_ia32_pabsd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, slate_support::__m64>(
// CHECK-NEXT:                     __X,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const i8, mut v: core::simd::Simd<i32, 2>) {
// CHECK-NEXT:     let mut w: [u32; 2] = [0u32; 2];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             w.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x%08x\n".as_ptr(), name, w[1], w[0]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn showps(name: *const i8, mut v: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     let mut f: __SlateAlign16<[f32; 4]> = __SlateAlign16([0 as f32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             f.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             f.0[0] as f64,
// CHECK-NEXT:             f.0[1] as f64,
// CHECK-NEXT:             f.0[2] as f64,
// CHECK-NEXT:             f.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn arith(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 2> = _mm_set_pi16(
// CHECK-NEXT:         -32768i16,
// CHECK-NEXT:         32767i16,
// CHECK-NEXT:         (seed * 1000) as i16,
// CHECK-NEXT:         -2i16,
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 2> = _mm_setr_pi16(
// CHECK-NEXT:         -1i16,
// CHECK-NEXT:         300i16,
// CHECK-NEXT:         32767i16,
// CHECK-NEXT:         -seed as i16,
// CHECK-NEXT:     );
// CHECK-NEXT:     let c: core::simd::Simd<i32, 2> = _mm_set_pi8(
// CHECK-NEXT:         -128i8,
// CHECK-NEXT:         127i8,
// CHECK-NEXT:         100i8,
// CHECK-NEXT:         -100i8,
// CHECK-NEXT:         50i8,
// CHECK-NEXT:         seed as i8,
// CHECK-NEXT:         -1i8,
// CHECK-NEXT:         0i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<i32, 2> = _mm_setr_pi8(
// CHECK-NEXT:         1i8,
// CHECK-NEXT:         -1i8,
// CHECK-NEXT:         127i8,
// CHECK-NEXT:         -128i8,
// CHECK-NEXT:         90i8,
// CHECK-NEXT:         -90i8,
// CHECK-NEXT:         0i8,
// CHECK-NEXT:         (seed * 3) as i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     let e: core::simd::Simd<i32, 2> = _mm_set_pi32(0x7fffffffi32, -seed);
// CHECK-NEXT:     let f: core::simd::Simd<i32, 2> = _mm_setr_pi32(-0x7fffffffi32, 3i32);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<i32, 2> = _mm_set1_pi32(seed);
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: core::simd::Simd<i32, 2> = _mm_add_pi16(_mm_set1_pi16(7i16), [[V_0]]);
// CHECK-NEXT:     show(c"set1".as_ptr(), _mm_add_pi8(_mm_set1_pi8(-3i8), [[V_1]]));
// CHECK-NEXT:     show(c"paddb".as_ptr(), _mm_add_pi8(c, d));
// CHECK-NEXT:     show(c"paddw".as_ptr(), _mm_add_pi16(a, b));
// CHECK-NEXT:     show(c"paddd".as_ptr(), _mm_add_pi32(e, f));
// CHECK-NEXT:     show(c"paddsb".as_ptr(), _mm_adds_pi8(c, d));
// CHECK-NEXT:     show(c"paddsw".as_ptr(), _mm_adds_pi16(a, b));
// CHECK-NEXT:     show(c"paddusb".as_ptr(), _mm_adds_pu8(c, d));
// CHECK-NEXT:     show(c"paddusw".as_ptr(), _mm_adds_pu16(a, b));
// CHECK-NEXT:     show(c"psubb".as_ptr(), _mm_sub_pi8(c, d));
// CHECK-NEXT:     show(c"psubw".as_ptr(), _mm_sub_pi16(a, b));
// CHECK-NEXT:     show(c"psubd".as_ptr(), _mm_sub_pi32(e, f));
// CHECK-NEXT:     show(c"psubsb".as_ptr(), _mm_subs_pi8(c, d));
// CHECK-NEXT:     show(c"psubsw".as_ptr(), _mm_subs_pi16(a, b));
// CHECK-NEXT:     show(c"psubusb".as_ptr(), _mm_subs_pu8(c, d));
// CHECK-NEXT:     show(c"psubusw".as_ptr(), _mm_subs_pu16(a, b));
// CHECK-NEXT:     show(c"pmaddwd".as_ptr(), _mm_madd_pi16(a, b));
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: core::simd::Simd<i32, 2> = _mm_set1_pi16(-32768i16);
// CHECK-NEXT:     show(c"pmaddwd_min".as_ptr(), _mm_madd_pi16(_mm_set1_pi16(-32768i16), [[V_2]]));
// CHECK-NEXT:     show(c"pmulhw".as_ptr(), _mm_mulhi_pi16(a, b));
// CHECK-NEXT:     show(c"pmullw".as_ptr(), _mm_mullo_pi16(a, b));
// CHECK-NEXT:     show(c"pmulhuw".as_ptr(), _mm_mulhi_pu16(a, b));
// CHECK-NEXT:     show(c"pand".as_ptr(), _mm_and_si64(a, c));
// CHECK-NEXT:     show(c"pandn".as_ptr(), _mm_andnot_si64(a, c));
// CHECK-NEXT:     show(c"por".as_ptr(), _mm_or_si64(a, c));
// CHECK-NEXT:     show(c"pxor".as_ptr(), _mm_xor_si64(a, c));
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpeqb".as_ptr(),
// CHECK-NEXT:         _mm_cmpeq_pi8(c, _mm_set_pi8(-128i8, 0i8, 100i8, 0i8, 50i8, 0i8, -1i8, 1i8)),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpeqw".as_ptr(),
// CHECK-NEXT:         _mm_cmpeq_pi16(a, _mm_set_pi16(-32768i16, 0i16, 0i16, -2i16)),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"pcmpeqd".as_ptr(), _mm_cmpeq_pi32(e, _mm_set_pi32(0x7fffffffi32, 0i32)));
// CHECK-NEXT:     show(c"pcmpgtb".as_ptr(), _mm_cmpgt_pi8(c, d));
// CHECK-NEXT:     show(c"pcmpgtw".as_ptr(), _mm_cmpgt_pi16(a, b));
// CHECK-NEXT:     show(c"pcmpgtd".as_ptr(), _mm_cmpgt_pi32(e, f));
// CHECK-NEXT:     show(c"add_si64".as_ptr(), _mm_add_si64(e, f));
// CHECK-NEXT:     show(c"sub_si64".as_ptr(), _mm_sub_si64(f, e));
// CHECK-NEXT:     show(c"pmaxsw".as_ptr(), _mm_max_pi16(a, b));
// CHECK-NEXT:     show(c"pmaxub".as_ptr(), _mm_max_pu8(c, d));
// CHECK-NEXT:     show(c"pminsw".as_ptr(), _mm_min_pi16(a, b));
// CHECK-NEXT:     show(c"pminub".as_ptr(), _mm_min_pu8(c, d));
// CHECK-NEXT:     show(c"pavgb".as_ptr(), _mm_avg_pu8(c, d));
// CHECK-NEXT:     show(c"pavgw".as_ptr(), _mm_avg_pu16(a, b));
// CHECK-NEXT:     show(c"psadbw".as_ptr(), _mm_sad_pu8(c, d));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"pmovmskb %x\n".as_ptr(), _mm_movemask_pi8(c)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     _mm_empty();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn shifts(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 2> = _mm_set_pi16(
// CHECK-NEXT:         -32768i16,
// CHECK-NEXT:         0x1234i16,
// CHECK-NEXT:         seed as i16,
// CHECK-NEXT:         -7i16,
// CHECK-NEXT:     );
// CHECK-NEXT:     let n: core::simd::Simd<i32, 2> = _mm_cvtsi32_si64(seed + 2);
// CHECK-NEXT:     let big: core::simd::Simd<i32, 2> = _mm_cvtsi32_si64(70i32);
// CHECK-NEXT:     let wide: core::simd::Simd<i32, 2> = _mm_set_pi32(1i32, 0i32);
// CHECK-NEXT:     show(c"psllw".as_ptr(), _mm_sll_pi16(a, n));
// CHECK-NEXT:     show(c"psllwi".as_ptr(), _mm_slli_pi16(a, seed + 3));
// CHECK-NEXT:     show(c"psllw16".as_ptr(), _mm_sll_pi16(a, _mm_cvtsi32_si64(16i32)));
// CHECK-NEXT:     show(c"pslld".as_ptr(), _mm_sll_pi32(a, n));
// CHECK-NEXT:     show(c"pslldi".as_ptr(), _mm_slli_pi32(a, 31i32));
// CHECK-NEXT:     show(c"psllq".as_ptr(), _mm_sll_si64(a, n));
// CHECK-NEXT:     show(c"psllqi".as_ptr(), _mm_slli_si64(a, 63i32));
// CHECK-NEXT:     show(c"psllq64".as_ptr(), _mm_sll_si64(a, big));
// CHECK-NEXT:     show(c"psrlw".as_ptr(), _mm_srl_pi16(a, n));
// CHECK-NEXT:     show(c"psrlwi".as_ptr(), _mm_srli_pi16(a, 15i32));
// CHECK-NEXT:     show(c"psrld".as_ptr(), _mm_srl_pi32(a, wide));
// CHECK-NEXT:     show(c"psrldi".as_ptr(), _mm_srli_pi32(a, seed + 7));
// CHECK-NEXT:     show(c"psrlq".as_ptr(), _mm_srl_si64(a, n));
// CHECK-NEXT:     show(c"psrlqi".as_ptr(), _mm_srli_si64(a, 64i32));
// CHECK-NEXT:     show(c"psraw".as_ptr(), _mm_sra_pi16(a, n));
// CHECK-NEXT:     show(c"psrawi".as_ptr(), _mm_srai_pi16(a, 40i32));
// CHECK-NEXT:     show(c"psrad".as_ptr(), _mm_sra_pi32(a, big));
// CHECK-NEXT:     show(c"psradi".as_ptr(), _mm_srai_pi32(a, seed + 4));
// CHECK-NEXT:     _mm_empty();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn shuffles(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 2> = _mm_setr_pi8(
// CHECK-NEXT:         1i8,
// CHECK-NEXT:         2i8,
// CHECK-NEXT:         3i8,
// CHECK-NEXT:         4i8,
// CHECK-NEXT:         5i8,
// CHECK-NEXT:         6i8,
// CHECK-NEXT:         7i8,
// CHECK-NEXT:         seed as i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 2> = _mm_setr_pi8(
// CHECK-NEXT:         -1i8, -2i8, -3i8, -4i8, -5i8, -6i8, -7i8, -8i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     let w: core::simd::Simd<i32, 2> = _mm_set_pi16(
// CHECK-NEXT:         400i16,
// CHECK-NEXT:         -300i16,
// CHECK-NEXT:         200i16,
// CHECK-NEXT:         -seed as i16,
// CHECK-NEXT:     );
// CHECK-NEXT:     let v: core::simd::Simd<i32, 2> = _mm_set_pi32(-70000i32, 70000i32);
// CHECK-NEXT:     let mut stream: core::simd::Simd<i32, 2> = _mm_setzero_si64();
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"packsswb".as_ptr(),
// CHECK-NEXT:         _mm_packs_pi16(w, _mm_set_pi16(-129i16, 128i16, 127i16, -128i16)),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"packssdw".as_ptr(), _mm_packs_pi32(v, _mm_set_pi32(seed, -seed)));
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"packuswb".as_ptr(),
// CHECK-NEXT:         _mm_packs_pu16(w, _mm_set_pi16(-1i16, 255i16, 256i16, 0i16)),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"punpckhbw".as_ptr(), _mm_unpackhi_pi8(a, b));
// CHECK-NEXT:     show(c"punpckhwd".as_ptr(), _mm_unpackhi_pi16(a, b));
// CHECK-NEXT:     show(c"punpckhdq".as_ptr(), _mm_unpackhi_pi32(a, b));
// CHECK-NEXT:     show(c"punpcklbw".as_ptr(), _mm_unpacklo_pi8(a, b));
// CHECK-NEXT:     show(c"punpcklwd".as_ptr(), _mm_unpacklo_pi16(a, b));
// CHECK-NEXT:     show(c"punpckldq".as_ptr(), _mm_unpacklo_pi32(a, b));
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pshufw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                     __builtin_ia32_pshufw(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                                 w,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         0x1bi32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pinsrw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                     __builtin_ia32_vec_set_v4hi(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                                 w,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         (0xabcd + seed) as i16,
// CHECK-NEXT:                         2i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "pextrw {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((__builtin_ia32_vec_ext_v4hi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         w,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 0i32,
// CHECK-NEXT:             ) as i16) as u16) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((__builtin_ia32_vec_ext_v4hi(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         w,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 3i32,
// CHECK-NEXT:             ) as i16) as u16) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("to_int {}", _mm_cvtsi64_si32(v));
// CHECK-NEXT:     show(c"from_int".as_ptr(), _mm_cvtsi32_si64(-seed));
// CHECK-NEXT:     show(c"setzero".as_ptr(), _mm_setzero_si64());
// CHECK-NEXT:     show(c"setr_pi32".as_ptr(), _mm_setr_pi32(seed, 2i32));
// CHECK-NEXT:     _mm_stream_pi(core::ptr::addr_of_mut!(stream), _mm_set_pi32(seed, 9i32));
// CHECK-NEXT:     show(c"stream".as_ptr(), stream);
// CHECK-NEXT:     _mm_empty();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn conversions(seed: i32) {
// CHECK-NEXT:     let x: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_ps(2.5f32, -3.5f32, 1e10f32, seed as f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let i: core::simd::Simd<i32, 2> = _mm_set_pi32(-seed, 123456789i32);
// CHECK-NEXT:     show(c"cvtps_pi32".as_ptr(), _mm_cvtps_pi32(x));
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvttps_pi32".as_ptr(),
// CHECK-NEXT:         _mm_cvttps_pi32(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_setr_ps(
// CHECK-NEXT:                         -2.9f32,
// CHECK-NEXT:                         1e10f32,
// CHECK-NEXT:                         0i32 as f32,
// CHECK-NEXT:                         0i32 as f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     let y: core::simd::Simd<f32, 4> = _mm_cvtpi32_ps(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_setr_ps(7.0f32, 7.0f32, 7.0f32, 7.0f32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         i,
// CHECK-NEXT:     );
// CHECK-NEXT:     _mm_empty();
// CHECK-NEXT:     showps(c"cvtpi32_ps".as_ptr(), y);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "ssse3")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn ssse3(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 2> = _mm_set_pi16(
// CHECK-NEXT:         -32768i16,
// CHECK-NEXT:         32767i16,
// CHECK-NEXT:         -3i16,
// CHECK-NEXT:         seed as i16,
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 2> = _mm_set_pi16(32767i16, 2i16, -32768i16, -5i16);
// CHECK-NEXT:     let c: core::simd::Simd<i32, 2> = _mm_setr_pi8(
// CHECK-NEXT:         -128i8,
// CHECK-NEXT:         127i8,
// CHECK-NEXT:         -3i8,
// CHECK-NEXT:         0i8,
// CHECK-NEXT:         5i8,
// CHECK-NEXT:         -seed as i8,
// CHECK-NEXT:         100i8,
// CHECK-NEXT:         -100i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<i32, 2> = _mm_setr_pi8(
// CHECK-NEXT:         -1i8, 0i8, 1i8, -128i8, 127i8, 2i8, -2i8, 0i8,
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"abs_pi8".as_ptr(), unsafe { _mm_abs_pi8(c) });
// CHECK-NEXT:     show(c"abs_pi16".as_ptr(), unsafe { _mm_abs_pi16(a) });
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"abs_pi32".as_ptr(),
// CHECK-NEXT:         unsafe { _mm_abs_pi32(_mm_set_pi32(-0x7fffffffi32 - 1i32, -seed)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr3".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                     __builtin_ia32_palignr(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         3i32 * 8i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr12".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                     __builtin_ia32_palignr(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         12i32 * 8i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 1>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                     __builtin_ia32_palignr(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 1>, slate_support::__m64>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i64, 1>>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         16i32 * 8i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"hadd_pi16".as_ptr(), unsafe { _mm_hadd_pi16(a, b) });
// CHECK-NEXT:     show(c"hadd_pi32".as_ptr(), unsafe { _mm_hadd_pi32(a, b) });
// CHECK-NEXT:     show(c"hadds_pi16".as_ptr(), unsafe { _mm_hadds_pi16(a, b) });
// CHECK-NEXT:     show(c"hsub_pi16".as_ptr(), unsafe { _mm_hsub_pi16(a, b) });
// CHECK-NEXT:     show(c"hsub_pi32".as_ptr(), unsafe { _mm_hsub_pi32(a, b) });
// CHECK-NEXT:     show(c"hsubs_pi16".as_ptr(), unsafe { _mm_hsubs_pi16(a, b) });
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<i32, 2> = _mm_set1_pi8(127i8);
// CHECK-NEXT:     show(c"maddubs".as_ptr(), unsafe { _mm_maddubs_pi16(_mm_set1_pi8(-1i8), [[V_0]]) });
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<i32, 2> = _mm_set1_pi8(-128i8);
// CHECK-NEXT:     show(c"maddubs_neg".as_ptr(), unsafe { _mm_maddubs_pi16(_mm_set1_pi8(-1i8), [[V_1]]) });
// CHECK-NEXT:     show(c"mulhrs".as_ptr(), unsafe { _mm_mulhrs_pi16(a, b) });
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"shuffle_pi8".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_shuffle_pi8(
// CHECK-NEXT:                 c,
// CHECK-NEXT:                 _mm_setr_pi8(7i8, 6i8, -1i8, 0i8, 9i8, 1i8, 0x83i32 as i8, 2i8),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(c"sign_pi8".as_ptr(), unsafe { _mm_sign_pi8(c, d) });
// CHECK-NEXT:     show(c"sign_pi16".as_ptr(), unsafe { _mm_sign_pi16(a, b) });
// CHECK-NEXT:     let [[V_2]]: core::simd::Simd<i32, 2> = _mm_set_pi32(-1i32, 0i32);
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"sign_pi32".as_ptr(),
// CHECK-NEXT:         unsafe { _mm_sign_pi32(_mm_set_pi32(-0x7fffffffi32 - 1i32, seed), [[V_2]]) },
// CHECK-NEXT:     );
// CHECK-NEXT:     _mm_empty();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     arith(argc);
// CHECK-NEXT:     shifts(argc);
// CHECK-NEXT:     shuffles(argc);
// CHECK-NEXT:     conversions(argc);
// CHECK-NEXT:     unsafe { ssse3(argc) };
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
