/* { dg-options "/Zc:preprocessor /O2 /MT /TC" } */
#include <intrin.h>
#include <stdio.h>

static void show(const char *name, __m64 v) {
  printf("%s %08x%08x\n", name, v.m64_u32[1], v.m64_u32[0]);
}

static void show128(const char *name, __m128i v) {
  printf("%s %016llx%016llx\n", name, v.m128i_u64[1], v.m128i_u64[0]);
}

static void showps(const char *name, __m128 v) {
  _mm_empty();
  printf("%s %g %g %g %g\n", name, v.m128_f32[0], v.m128_f32[1], v.m128_f32[2], v.m128_f32[3]);
}

static void showpd(const char *name, __m128d v) {
  _mm_empty();
  printf("%s %g %g\n", name, v.m128d_f64[0], v.m128d_f64[1]);
}

static __declspec(noinline) void arith(int seed) {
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
  show("mul_su32", _mm_mul_su32(_mm_set_pi32(5, -1), _mm_set_pi32(7, -seed)));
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

static __declspec(noinline) void shifts(int seed) {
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

static __declspec(noinline) void shuffles(int seed) {
  __m64 a = _mm_setr_pi8(1, 2, 3, 4, 5, 6, 7, (char)seed);
  __m64 b = _mm_setr_pi8(-1, -2, -3, -4, -5, -6, -7, -8);
  __m64 w = _mm_set_pi16(400, -300, 200, (short)-seed);
  __m64 v = _mm_set_pi32(-70000, 70000);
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
  _mm_empty();
}

static __declspec(noinline) void memory(int seed) {
  __m64 buffer[3] = {0};
  char bytes[8] = {0};
  __m128 x = _mm_setr_ps(1.0f, -2.0f, 3.5f, (float)seed);
  __m64 m = _mm_set_pi8(-1, 0, -1, 0, 0, -1, 0, -1);
  _mm_storel_pi(&buffer[0], x);
  _mm_storeh_pi(&buffer[1], x);
  _mm_stream_pi(&buffer[2], _mm_set_pi32(seed, 9));
  show("storel", buffer[0]);
  show("storeh", buffer[1]);
  show("stream", buffer[2]);
  showps("loadl", _mm_loadl_pi(_mm_set1_ps(8.0f), &buffer[1]));
  showps("loadh", _mm_loadh_pi(_mm_set1_ps(8.0f), &buffer[0]));
  _mm_maskmove_si64(_mm_set_pi8(8, 7, 6, 5, 4, 3, 2, (char)seed), m, bytes);
  printf("maskmovq %d %d %d %d %d %d %d %d\n", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4],
         bytes[5], bytes[6], bytes[7]);
  _mm_empty();
}

static __declspec(noinline) void conversions(int seed) {
  __m128 x = _mm_setr_ps(2.5f, -3.5f, 1e10f, (float)seed);
  __m128d y = _mm_setr_pd(-1.5, 2.5 * seed);
  __m64 i = _mm_set_pi32(-seed, 123456789);
  show("cvtps_pi32", _mm_cvtps_pi32(x));
  show("cvttps_pi32", _mm_cvttps_pi32(_mm_setr_ps(-2.9f, 1e10f, 0, 0)));
  showps("cvtpi32_ps", _mm_cvtpi32_ps(_mm_set1_ps(7.0f), i));
  showps("cvtpi16_ps", _mm_cvtpi16_ps(_mm_set_pi16(-4, 3, -2, (short)seed)));
  showps("cvtpu8_ps", _mm_cvtpu8_ps(_mm_set_pi8(0, 0, 0, 0, -1, 2, 3, (char)seed)));
  showps("cvtpu16_ps", _mm_cvtpu16_ps(_mm_set_pi16(-1, 2, -3, (short)seed)));
  showps("cvtpi8_ps", _mm_cvtpi8_ps(_mm_set_pi8(0, 0, 0, 0, -1, 2, -3, (char)seed)));
  showps("cvtpi32x2_ps", _mm_cvtpi32x2_ps(i, _mm_set_pi32(5, -6)));
  show("cvtps_pi16", _mm_cvtps_pi16(_mm_setr_ps(1e6f, -1e6f, 2.5f, (float)-seed)));
  show("cvtps_pi8", _mm_cvtps_pi8(_mm_setr_ps(300.0f, -300.0f, 3.5f, (float)seed)));
  show("cvtpd_pi32", _mm_cvtpd_pi32(y));
  show("cvttpd_pi32", _mm_cvttpd_pi32(y));
  showpd("cvtpi32_pd", _mm_cvtpi32_pd(i));
  show128("set_epi64", _mm_set_epi64(i, _mm_set_pi32(1, 2)));
  show128("setr_epi64", _mm_setr_epi64(i, _mm_set_pi32(1, 2)));
  show128("set1_epi64", _mm_set1_epi64(i));
  show128("movpi64", _mm_movpi64_epi64(i));
  show("movepi64", _mm_movepi64_pi64(_mm_set_epi32(1, 2, 3, seed)));
  _mm_empty();
}

static __declspec(noinline) void ssse3(int seed) {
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

static __declspec(noinline) void emul(int seed) {
  printf("emul %lld %lld\n", __emul(-0x7fffffff - 1, -0x7fffffff - seed), __emul(0x7fffffff, -seed));
  printf("emulu %llu\n", __emulu(0xffffffffu, 0xffffffffu - seed));
}

int main(int argc, char **argv) {
  (void)argv;
  arith(argc);
  shifts(argc);
  shuffles(argc);
  memory(argc);
  conversions(argc);
  ssse3(argc);
  emul(argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor /O2 /MT /TC" }
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m64 {
// CHECK-NEXT:     m64_u64: u64,
// CHECK-NEXT:     m64_f32: [f32; 2],
// CHECK-NEXT:     m64_i8: [i8; 8],
// CHECK-NEXT:     m64_i16: [i16; 4],
// CHECK-NEXT:     m64_i32: [i32; 2],
// CHECK-NEXT:     m64_i64: i64,
// CHECK-NEXT:     m64_u8: [u8; 8],
// CHECK-NEXT:     m64_u16: [u16; 4],
// CHECK-NEXT:     m64_u32: [u32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m128 {
// CHECK-NEXT:     m128_f32: [f32; 4],
// CHECK-NEXT:     m128_u64: [u64; 2],
// CHECK-NEXT:     m128_i8: [i8; 16],
// CHECK-NEXT:     m128_i16: [i16; 8],
// CHECK-NEXT:     m128_i32: [i32; 4],
// CHECK-NEXT:     m128_i64: [i64; 2],
// CHECK-NEXT:     m128_u8: [u8; 16],
// CHECK-NEXT:     m128_u16: [u16; 8],
// CHECK-NEXT:     m128_u32: [u32; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __m128 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         m128_f32: [0 as f32; 4],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtpi16_ps(_A: __m64) -> __m128 {
// CHECK-NEXT:     let _Ext_val: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_pcmpgtw(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_setzero_si64(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _Tmp: __m128 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_cvt_pi2ps(
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_setzero_ps(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_punpckhwd(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_Ext_val),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_cvt_pi2ps(
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_movelh_ps(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                                 _Tmp,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(_Tmp),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_punpcklwd(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_Ext_val),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtpu16_ps(_A: __m64) -> __m128 {
// CHECK-NEXT:     let _Ext_val: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(_mm_setzero_si64())
// CHECK-NEXT:     };
// CHECK-NEXT:     let _Tmp: __m128 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_cvt_pi2ps(
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_setzero_ps(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_punpckhwd(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_Ext_val),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_cvt_pi2ps(
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_movelh_ps(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                                 _Tmp,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(_Tmp),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_punpcklwd(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_Ext_val),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::_m_empty;
// CHECK-NEXT: use slate_support::_m_from_int;
// CHECK-NEXT: use slate_support::_m_to_int;
// CHECK-NEXT: use slate_support::_m_packsswb;
// CHECK-NEXT: use slate_support::_m_packssdw;
// CHECK-NEXT: use slate_support::_m_packuswb;
// CHECK-NEXT: use slate_support::_m_punpckhbw;
// CHECK-NEXT: use slate_support::_m_punpckhwd;
// CHECK-NEXT: use slate_support::_m_punpckhdq;
// CHECK-NEXT: use slate_support::_m_punpcklbw;
// CHECK-NEXT: use slate_support::_m_punpcklwd;
// CHECK-NEXT: use slate_support::_m_punpckldq;
// CHECK-NEXT: use slate_support::_m_paddb;
// CHECK-NEXT: use slate_support::_m_paddw;
// CHECK-NEXT: use slate_support::_m_paddd;
// CHECK-NEXT: use slate_support::_m_paddsb;
// CHECK-NEXT: use slate_support::_m_paddsw;
// CHECK-NEXT: use slate_support::_m_paddusb;
// CHECK-NEXT: use slate_support::_m_paddusw;
// CHECK-NEXT: use slate_support::_m_psubb;
// CHECK-NEXT: use slate_support::_m_psubw;
// CHECK-NEXT: use slate_support::_m_psubd;
// CHECK-NEXT: use slate_support::_m_psubsb;
// CHECK-NEXT: use slate_support::_m_psubsw;
// CHECK-NEXT: use slate_support::_m_psubusb;
// CHECK-NEXT: use slate_support::_m_psubusw;
// CHECK-NEXT: use slate_support::_m_pmaddwd;
// CHECK-NEXT: use slate_support::_m_pmulhw;
// CHECK-NEXT: use slate_support::_m_pmullw;
// CHECK-NEXT: use slate_support::_m_psllw;
// CHECK-NEXT: use slate_support::_m_psllwi;
// CHECK-NEXT: use slate_support::_m_pslld;
// CHECK-NEXT: use slate_support::_m_pslldi;
// CHECK-NEXT: use slate_support::_m_psllq;
// CHECK-NEXT: use slate_support::_m_psllqi;
// CHECK-NEXT: use slate_support::_m_psraw;
// CHECK-NEXT: use slate_support::_m_psrawi;
// CHECK-NEXT: use slate_support::_m_psrad;
// CHECK-NEXT: use slate_support::_m_psradi;
// CHECK-NEXT: use slate_support::_m_psrlw;
// CHECK-NEXT: use slate_support::_m_psrlwi;
// CHECK-NEXT: use slate_support::_m_psrld;
// CHECK-NEXT: use slate_support::_m_psrldi;
// CHECK-NEXT: use slate_support::_m_psrlq;
// CHECK-NEXT: use slate_support::_m_psrlqi;
// CHECK-NEXT: use slate_support::_m_pand;
// CHECK-NEXT: use slate_support::_m_pandn;
// CHECK-NEXT: use slate_support::_m_por;
// CHECK-NEXT: use slate_support::_m_pxor;
// CHECK-NEXT: use slate_support::_m_pcmpeqb;
// CHECK-NEXT: use slate_support::_m_pcmpeqw;
// CHECK-NEXT: use slate_support::_m_pcmpeqd;
// CHECK-NEXT: use slate_support::_m_pcmpgtb;
// CHECK-NEXT: use slate_support::_m_pcmpgtw;
// CHECK-NEXT: use slate_support::_m_pcmpgtd;
// CHECK-NEXT: use slate_support::_mm_setzero_si64;
// CHECK-NEXT: use slate_support::_mm_set_pi32;
// CHECK-NEXT: use slate_support::_mm_set_pi16;
// CHECK-NEXT: use slate_support::_mm_set_pi8;
// CHECK-NEXT: use slate_support::_mm_set1_pi32;
// CHECK-NEXT: use slate_support::_mm_set1_pi16;
// CHECK-NEXT: use slate_support::_mm_set1_pi8;
// CHECK-NEXT: use slate_support::_mm_setr_pi32;
// CHECK-NEXT: use slate_support::_mm_setr_pi16;
// CHECK-NEXT: use slate_support::_mm_setr_pi8;
// CHECK-NEXT: use slate_support::_mm_cvt_ps2pi;
// CHECK-NEXT: use slate_support::_mm_cvtt_ps2pi;
// CHECK-NEXT: use slate_support::_mm_cvt_pi2ps;
// CHECK-NEXT: use slate_support::_mm_loadh_pi;
// CHECK-NEXT: use core::arch::x86::_mm_movehl_ps;
// CHECK-NEXT: use core::arch::x86::_mm_movelh_ps;
// CHECK-NEXT: use slate_support::_mm_storeh_pi;
// CHECK-NEXT: use slate_support::_mm_loadl_pi;
// CHECK-NEXT: use slate_support::_mm_storel_pi;
// CHECK-NEXT: use slate_support::_m_pextrw;
// CHECK-NEXT: use slate_support::_m_pinsrw;
// CHECK-NEXT: use slate_support::_m_pmaxsw;
// CHECK-NEXT: use slate_support::_m_pmaxub;
// CHECK-NEXT: use slate_support::_m_pminsw;
// CHECK-NEXT: use slate_support::_m_pminub;
// CHECK-NEXT: use slate_support::_m_pmovmskb;
// CHECK-NEXT: use slate_support::_m_pmulhuw;
// CHECK-NEXT: use slate_support::_m_pshufw;
// CHECK-NEXT: use slate_support::_m_maskmovq;
// CHECK-NEXT: use slate_support::_m_pavgb;
// CHECK-NEXT: use slate_support::_m_pavgw;
// CHECK-NEXT: use slate_support::_m_psadbw;
// CHECK-NEXT: use core::arch::x86::_mm_set_ps1;
// CHECK-NEXT: use core::arch::x86::_mm_setr_ps;
// CHECK-NEXT: use core::arch::x86::_mm_setzero_ps;
// CHECK-NEXT: use slate_support::_mm_stream_pi;
// CHECK-NEXT: use slate_support::_mm_cvtpd_pi32;
// CHECK-NEXT: use slate_support::_mm_cvttpd_pi32;
// CHECK-NEXT: use slate_support::_mm_cvtpi32_pd;
// CHECK-NEXT: use core::arch::x86::_mm_setr_pd;
// CHECK-NEXT: use slate_support::_mm_add_si64;
// CHECK-NEXT: use slate_support::_mm_mul_su32;
// CHECK-NEXT: use slate_support::_mm_sub_si64;
// CHECK-NEXT: use slate_support::_mm_set_epi64;
// CHECK-NEXT: use core::arch::x86::_mm_set_epi32;
// CHECK-NEXT: use slate_support::_mm_set1_epi64;
// CHECK-NEXT: use slate_support::_mm_setr_epi64;
// CHECK-NEXT: use slate_support::_mm_movpi64_epi64;
// CHECK-NEXT: use slate_support::_mm_movepi64_pi64;
// CHECK-NEXT: use slate_support::_mm_hadd_pi16;
// CHECK-NEXT: use slate_support::_mm_hadd_pi32;
// CHECK-NEXT: use slate_support::_mm_hadds_pi16;
// CHECK-NEXT: use slate_support::_mm_hsub_pi16;
// CHECK-NEXT: use slate_support::_mm_hsub_pi32;
// CHECK-NEXT: use slate_support::_mm_hsubs_pi16;
// CHECK-NEXT: use slate_support::_mm_maddubs_pi16;
// CHECK-NEXT: use slate_support::_mm_mulhrs_pi16;
// CHECK-NEXT: use slate_support::_mm_shuffle_pi8;
// CHECK-NEXT: use slate_support::_mm_sign_pi8;
// CHECK-NEXT: use slate_support::_mm_sign_pi16;
// CHECK-NEXT: use slate_support::_mm_sign_pi32;
// CHECK-NEXT: use slate_support::_mm_alignr_pi8;
// CHECK-NEXT: use slate_support::_mm_abs_pi8;
// CHECK-NEXT: use slate_support::_mm_abs_pi16;
// CHECK-NEXT: use slate_support::_mm_abs_pi32;
// CHECK-NEXT: use slate_support::__emul;
// CHECK-NEXT: use slate_support::__emulu;
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtps_pi16(_A: __m128) -> __m64 {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_packssdw(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_cvt_ps2pi(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(_A),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_cvt_ps2pi(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                                     _mm_movehl_ps(
// CHECK-NEXT:                                         core::mem::transmute::<__m128, core::arch::x86::__m128>(_A),
// CHECK-NEXT:                                         core::mem::transmute::<__m128, core::arch::x86::__m128>(_A),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtpi8_ps(_A: __m64) -> __m128 {
// CHECK-NEXT:     let _Ext_val: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_pcmpgtb(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_setzero_si64(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return _mm_cvtpi16_ps(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpcklbw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(_Ext_val),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtpu8_ps(_A: __m64) -> __m128 {
// CHECK-NEXT:     return _mm_cvtpu16_ps(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpcklbw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_setzero_si64(),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtps_pi8(_A: __m128) -> __m64 {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_packsswb(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(_mm_cvtps_pi16(_A)),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_setzero_si64(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn _mm_cvtpi32x2_ps(_A: __m64, _B: __m64) -> __m128 {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_movelh_ps(
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_cvt_pi2ps(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                                     _mm_setzero_ps(),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_A),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                         _mm_cvt_pi2ps(
// CHECK-NEXT:                             core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                                     _mm_setzero_ps(),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(_B),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m128i {
// CHECK-NEXT:     m128i_i8: [i8; 16],
// CHECK-NEXT:     m128i_i16: [i16; 8],
// CHECK-NEXT:     m128i_i32: [i32; 4],
// CHECK-NEXT:     m128i_i64: [i64; 2],
// CHECK-NEXT:     m128i_u8: [u8; 16],
// CHECK-NEXT:     m128i_u16: [u16; 8],
// CHECK-NEXT:     m128i_u32: [u32; 4],
// CHECK-NEXT:     m128i_u64: [u64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __m128d {
// CHECK-NEXT:     m128d_f64: [f64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const i8, v: __m64) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %08x%08x\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             v.m64_u32[1],
// CHECK-NEXT:             v.m64_u32[0],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show128(name: *const i8, v: __m128i) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %016llx%016llx\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             v.m128i_u64[1],
// CHECK-NEXT:             v.m128i_u64[0],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn showps(name: *const i8, v: __m128) {
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             v.m128_f32[0] as f64,
// CHECK-NEXT:             v.m128_f32[1] as f64,
// CHECK-NEXT:             v.m128_f32[2] as f64,
// CHECK-NEXT:             v.m128_f32[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn showpd(name: *const i8, v: __m128d) {
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %g %g\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             v.m128d_f64[0],
// CHECK-NEXT:             v.m128d_f64[1],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn arith(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(-32768i16, 32767i16, (seed * 1000) as i16, -2i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi16(-1i16, 300i16, 32767i16, -seed as i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi8(
// CHECK-NEXT:                 -128i8 as core::ffi::c_char,
// CHECK-NEXT:                 127i8 as core::ffi::c_char,
// CHECK-NEXT:                 100i8 as core::ffi::c_char,
// CHECK-NEXT:                 -100i8 as core::ffi::c_char,
// CHECK-NEXT:                 50i8 as core::ffi::c_char,
// CHECK-NEXT:                 (seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi8(
// CHECK-NEXT:                 1i8 as core::ffi::c_char,
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 127i8 as core::ffi::c_char,
// CHECK-NEXT:                 -128i8 as core::ffi::c_char,
// CHECK-NEXT:                 90i8 as core::ffi::c_char,
// CHECK-NEXT:                 -90i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 ((seed * 3) as i8) as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let e: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi32(0x7fffffffi32, -seed),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let f: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi32(-0x7fffffffi32, 3i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"set1".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi8(-3i8 as core::ffi::c_char),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _m_paddw(
// CHECK-NEXT:                                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                                         _mm_set1_pi16(7i16),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                                         _mm_set1_pi32(seed),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddsb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddsb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddsw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddsw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddusb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddusb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"paddusw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_paddusw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubsb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubsb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubsw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubsw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubusb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubusb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psubusw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psubusw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmaddwd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmaddwd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmaddwd_min".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmaddwd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi16(-32768i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi16(-32768i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmulhw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmulhw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmullw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmullw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmulhuw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmulhuw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pand".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pand(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pandn".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pandn(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"por".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_por(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pxor".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pxor(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpeqb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpeqb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi8(
// CHECK-NEXT:                                 -128i8 as core::ffi::c_char,
// CHECK-NEXT:                                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                                 100i8 as core::ffi::c_char,
// CHECK-NEXT:                                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                                 50i8 as core::ffi::c_char,
// CHECK-NEXT:                                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                                 1i8 as core::ffi::c_char,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpeqw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpeqw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi16(-32768i16, 0i16, 0i16, -2i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpeqd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpeqd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(0x7fffffffi32, 0i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpgtb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpgtb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpgtw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpgtw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pcmpgtd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pcmpgtd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"add_si64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_add_si64(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"sub_si64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_sub_si64(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"mul_su32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_mul_su32(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(5i32, -1i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(7i32, -seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmaxsw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmaxsw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pmaxub".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pmaxub(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pminsw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pminsw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pminub".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pminub(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pavgb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pavgb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pavgw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pavgw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psadbw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psadbw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"pmovmskb %x\n".as_ptr(),
// CHECK-NEXT:             _m_pmovmskb(core::mem::transmute::<__m64, slate_support::__m64>(c)) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn shifts(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(-32768i16, 0x1234i16, seed as i16, -7i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let n: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(_m_from_int(seed + 2))
// CHECK-NEXT:     };
// CHECK-NEXT:     let big: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(_m_from_int(70i32))
// CHECK-NEXT:     };
// CHECK-NEXT:     let wide: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(_mm_set_pi32(1i32, 0i32))
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllwi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllwi(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     seed + 3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllw16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _m_from_int(16i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pslld".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pslld(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pslldi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pslldi(core::mem::transmute::<__m64, slate_support::__m64>(a), 31i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllq".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllq(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllqi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllqi(core::mem::transmute::<__m64, slate_support::__m64>(a), 63i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psllq64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psllq(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(big),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrlw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrlw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrlwi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrlwi(core::mem::transmute::<__m64, slate_support::__m64>(a), 15i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrld".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrld(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(wide),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrldi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrldi(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     seed + 7,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrlq".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrlq(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrlqi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrlqi(core::mem::transmute::<__m64, slate_support::__m64>(a), 64i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psraw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psraw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(n),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrawi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrawi(core::mem::transmute::<__m64, slate_support::__m64>(a), 40i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psrad".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psrad(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(big),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"psradi".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_psradi(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     seed + 4,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn shuffles(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi8(
// CHECK-NEXT:                 1i8 as core::ffi::c_char,
// CHECK-NEXT:                 2i8 as core::ffi::c_char,
// CHECK-NEXT:                 3i8 as core::ffi::c_char,
// CHECK-NEXT:                 4i8 as core::ffi::c_char,
// CHECK-NEXT:                 5i8 as core::ffi::c_char,
// CHECK-NEXT:                 6i8 as core::ffi::c_char,
// CHECK-NEXT:                 7i8 as core::ffi::c_char,
// CHECK-NEXT:                 (seed as i8) as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi8(
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 -2i8 as core::ffi::c_char,
// CHECK-NEXT:                 -3i8 as core::ffi::c_char,
// CHECK-NEXT:                 -4i8 as core::ffi::c_char,
// CHECK-NEXT:                 -5i8 as core::ffi::c_char,
// CHECK-NEXT:                 -6i8 as core::ffi::c_char,
// CHECK-NEXT:                 -7i8 as core::ffi::c_char,
// CHECK-NEXT:                 -8i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let w: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(400i16, -300i16, 200i16, -seed as i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let v: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi32(-70000i32, 70000i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"packsswb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_packsswb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(w),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi16(-129i16, 128i16, 127i16, -128i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"packssdw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_packssdw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(v),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(seed, -seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"packuswb".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_packuswb(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(w),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi16(-1i16, 255i16, 256i16, 0i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpckhbw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpckhbw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpckhwd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpckhwd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpckhdq".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpckhdq(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpcklbw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpcklbw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpcklwd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpcklwd(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"punpckldq".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_punpckldq(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pshufw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pshufw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(w),
// CHECK-NEXT:                     0x1bi32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"pinsrw".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _m_pinsrw(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(w),
// CHECK-NEXT:                     0xabcd + seed,
// CHECK-NEXT:                     2i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"pextrw %d %d\n".as_ptr(),
// CHECK-NEXT:             _m_pextrw(core::mem::transmute::<__m64, slate_support::__m64>(w), 0i32)
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:             _m_pextrw(core::mem::transmute::<__m64, slate_support::__m64>(w), 3i32)
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"to_int %d\n".as_ptr(),
// CHECK-NEXT:             _m_to_int(core::mem::transmute::<__m64, slate_support::__m64>(v)) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"from_int".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(_m_from_int(-seed))
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"setzero".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(_mm_setzero_si64())
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"setr_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_setr_pi32(seed, 2i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn memory(seed: i32) {
// CHECK-NEXT:     let mut buffer: [__m64; 3] = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [__m64; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]][0] = __m64 { m64_u64: 0 };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut bytes: [i8; 8] = [0i8; 8];
// CHECK-NEXT:     let x: __m128 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_setr_ps(
// CHECK-NEXT:                 1.0f32 as f32,
// CHECK-NEXT:                 -2.0f32 as f32,
// CHECK-NEXT:                 3.5f32 as f32,
// CHECK-NEXT:                 (seed as f32) as f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let m: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi8(
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storel_pi(
// CHECK-NEXT:             buffer.as_mut_ptr().add(0) as *mut slate_support::__m64,
// CHECK-NEXT:             core::mem::transmute::<__m128, core::arch::x86::__m128>(x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeh_pi(
// CHECK-NEXT:             buffer.as_mut_ptr().add(1) as *mut slate_support::__m64,
// CHECK-NEXT:             core::mem::transmute::<__m128, core::arch::x86::__m128>(x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_stream_pi(
// CHECK-NEXT:             buffer.as_mut_ptr().add(2) as *mut slate_support::__m64,
// CHECK-NEXT:             core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi32(seed, 9i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(c"storel".as_ptr(), buffer[0]);
// CHECK-NEXT:     show(c"storeh".as_ptr(), buffer[1]);
// CHECK-NEXT:     show(c"stream".as_ptr(), buffer[2]);
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"loadl".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                 _mm_loadl_pi(
// CHECK-NEXT:                     core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                             _mm_set_ps1(8.0f32 as f32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     buffer.as_mut_ptr().add(1) as *const slate_support::__m64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"loadh".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                 _mm_loadh_pi(
// CHECK-NEXT:                     core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                             _mm_set_ps1(8.0f32 as f32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     buffer.as_mut_ptr().add(0) as *const slate_support::__m64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _m_maskmovq(
// CHECK-NEXT:             core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi8(
// CHECK-NEXT:                         8i8 as core::ffi::c_char,
// CHECK-NEXT:                         7i8 as core::ffi::c_char,
// CHECK-NEXT:                         6i8 as core::ffi::c_char,
// CHECK-NEXT:                         5i8 as core::ffi::c_char,
// CHECK-NEXT:                         4i8 as core::ffi::c_char,
// CHECK-NEXT:                         3i8 as core::ffi::c_char,
// CHECK-NEXT:                         2i8 as core::ffi::c_char,
// CHECK-NEXT:                         (seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<__m64, slate_support::__m64>(m),
// CHECK-NEXT:             bytes.as_mut_ptr() as *mut core::ffi::c_char,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maskmovq %d %d %d %d %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             bytes[0] as i32,
// CHECK-NEXT:             bytes[1] as i32,
// CHECK-NEXT:             bytes[2] as i32,
// CHECK-NEXT:             bytes[3] as i32,
// CHECK-NEXT:             bytes[4] as i32,
// CHECK-NEXT:             bytes[5] as i32,
// CHECK-NEXT:             bytes[6] as i32,
// CHECK-NEXT:             bytes[7] as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn conversions(seed: i32) {
// CHECK-NEXT:     let x: __m128 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:             _mm_setr_ps(
// CHECK-NEXT:                 2.5f32 as f32,
// CHECK-NEXT:                 -3.5f32 as f32,
// CHECK-NEXT:                 1e10f32 as f32,
// CHECK-NEXT:                 (seed as f32) as f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let y: __m128d = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86::__m128d, __m128d>(
// CHECK-NEXT:             _mm_setr_pd(-1.5f64 as f64, (2.5f64 * (seed as f64)) as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let i: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi32(-seed, 123456789i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvtps_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_cvt_ps2pi(core::mem::transmute::<__m128, core::arch::x86::__m128>(x)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvttps_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_cvtt_ps2pi(
// CHECK-NEXT:                     core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                             _mm_setr_ps(
// CHECK-NEXT:                                 -2.9f32 as f32,
// CHECK-NEXT:                                 1e10f32 as f32,
// CHECK-NEXT:                                 (0i32 as f32) as f32,
// CHECK-NEXT:                                 (0i32 as f32) as f32,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpi32_ps".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                 _mm_cvt_pi2ps(
// CHECK-NEXT:                     core::mem::transmute::<__m128, core::arch::x86::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                             _mm_set_ps1(7.0f32 as f32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(i),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpi16_ps".as_ptr(),
// CHECK-NEXT:         _mm_cvtpi16_ps(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi16(-4i16, 3i16, -2i16, seed as i16),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpu8_ps".as_ptr(),
// CHECK-NEXT:         _mm_cvtpu8_ps(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi8(
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         -1i8 as core::ffi::c_char,
// CHECK-NEXT:                         2i8 as core::ffi::c_char,
// CHECK-NEXT:                         3i8 as core::ffi::c_char,
// CHECK-NEXT:                         (seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpu16_ps".as_ptr(),
// CHECK-NEXT:         _mm_cvtpu16_ps(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi16(-1i16, 2i16, -3i16, seed as i16),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpi8_ps".as_ptr(),
// CHECK-NEXT:         _mm_cvtpi8_ps(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi8(
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         0i8 as core::ffi::c_char,
// CHECK-NEXT:                         -1i8 as core::ffi::c_char,
// CHECK-NEXT:                         2i8 as core::ffi::c_char,
// CHECK-NEXT:                         -3i8 as core::ffi::c_char,
// CHECK-NEXT:                         (seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     showps(
// CHECK-NEXT:         c"cvtpi32x2_ps".as_ptr(),
// CHECK-NEXT:         _mm_cvtpi32x2_ps(
// CHECK-NEXT:             i,
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _mm_set_pi32(5i32, -6i32),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvtps_pi16".as_ptr(),
// CHECK-NEXT:         _mm_cvtps_pi16(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                     _mm_setr_ps(
// CHECK-NEXT:                         1e6f32 as f32,
// CHECK-NEXT:                         -1e6f32 as f32,
// CHECK-NEXT:                         2.5f32 as f32,
// CHECK-NEXT:                         (-seed as f32) as f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvtps_pi8".as_ptr(),
// CHECK-NEXT:         _mm_cvtps_pi8(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86::__m128, __m128>(
// CHECK-NEXT:                     _mm_setr_ps(
// CHECK-NEXT:                         300.0f32 as f32,
// CHECK-NEXT:                         -300.0f32 as f32,
// CHECK-NEXT:                         3.5f32 as f32,
// CHECK-NEXT:                         (seed as f32) as f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvtpd_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_cvtpd_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m128d, core::arch::x86::__m128d>(y),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"cvttpd_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_cvttpd_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m128d, core::arch::x86::__m128d>(y),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     showpd(
// CHECK-NEXT:         c"cvtpi32_pd".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128d, __m128d>(
// CHECK-NEXT:                 _mm_cvtpi32_pd(core::mem::transmute::<__m64, slate_support::__m64>(i)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show128(
// CHECK-NEXT:         c"set_epi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128i, __m128i>(
// CHECK-NEXT:                 _mm_set_epi64(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(i),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(1i32, 2i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show128(
// CHECK-NEXT:         c"setr_epi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128i, __m128i>(
// CHECK-NEXT:                 _mm_setr_epi64(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(i),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(1i32, 2i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show128(
// CHECK-NEXT:         c"set1_epi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128i, __m128i>(
// CHECK-NEXT:                 _mm_set1_epi64(core::mem::transmute::<__m64, slate_support::__m64>(i)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show128(
// CHECK-NEXT:         c"movpi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86::__m128i, __m128i>(
// CHECK-NEXT:                 _mm_movpi64_epi64(core::mem::transmute::<__m64, slate_support::__m64>(i)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"movepi64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_movepi64_pi64(
// CHECK-NEXT:                     core::mem::transmute::<__m128i, core::arch::x86::__m128i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86::__m128i, __m128i>(
// CHECK-NEXT:                             _mm_set_epi32(1i32, 2i32, 3i32, seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn ssse3(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(-32768i16, 32767i16, -3i16, seed as i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(32767i16, 2i16, -32768i16, -5i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi8(
// CHECK-NEXT:                 -128i8 as core::ffi::c_char,
// CHECK-NEXT:                 127i8 as core::ffi::c_char,
// CHECK-NEXT:                 -3i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 5i8 as core::ffi::c_char,
// CHECK-NEXT:                 (-seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                 100i8 as core::ffi::c_char,
// CHECK-NEXT:                 -100i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_setr_pi8(
// CHECK-NEXT:                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                 1i8 as core::ffi::c_char,
// CHECK-NEXT:                 -128i8 as core::ffi::c_char,
// CHECK-NEXT:                 127i8 as core::ffi::c_char,
// CHECK-NEXT:                 2i8 as core::ffi::c_char,
// CHECK-NEXT:                 -2i8 as core::ffi::c_char,
// CHECK-NEXT:                 0i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"abs_pi8".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_abs_pi8(core::mem::transmute::<__m64, slate_support::__m64>(c)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"abs_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_abs_pi16(core::mem::transmute::<__m64, slate_support::__m64>(a)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"abs_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_abs_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(-0x7fffffffi32 - 1i32, -seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr3".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_alignr_pi8(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                     3i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr12".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_alignr_pi8(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                     12i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"alignr16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_alignr_pi8(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                     16i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hadd_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hadd_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hadd_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hadd_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hadds_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hadds_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hsub_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hsub_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hsub_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hsub_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"hsubs_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_hsubs_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"maddubs".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_maddubs_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi8(-1i8 as core::ffi::c_char),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi8(127i8 as core::ffi::c_char),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"maddubs_neg".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_maddubs_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi8(-1i8 as core::ffi::c_char),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set1_pi8(-128i8 as core::ffi::c_char),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"mulhrs".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_mulhrs_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"shuffle_pi8".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_shuffle_pi8(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_setr_pi8(
// CHECK-NEXT:                                 7i8 as core::ffi::c_char,
// CHECK-NEXT:                                 6i8 as core::ffi::c_char,
// CHECK-NEXT:                                 -1i8 as core::ffi::c_char,
// CHECK-NEXT:                                 0i8 as core::ffi::c_char,
// CHECK-NEXT:                                 9i8 as core::ffi::c_char,
// CHECK-NEXT:                                 1i8 as core::ffi::c_char,
// CHECK-NEXT:                                 (0x83i32 as i8) as core::ffi::c_char,
// CHECK-NEXT:                                 2i8 as core::ffi::c_char,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"sign_pi8".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_sign_pi8(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"sign_pi16".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_sign_pi16(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"sign_pi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                 _mm_sign_pi32(
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(-0x7fffffffi32 - 1i32, seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                             _mm_set_pi32(-1i32, 0i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn emul(seed: i32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"emul %lld %lld\n".as_ptr(),
// CHECK-NEXT:             __emul(-0x7fffffffi32 - 1i32, -0x7fffffff - seed) as i64,
// CHECK-NEXT:             __emul(0x7fffffffi32, -seed) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"emulu %llu\n".as_ptr(),
// CHECK-NEXT:             __emulu(0xffffffffu32, 0xffffffffu32.wrapping_sub(seed as u32)) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     arith(argc);
// CHECK-NEXT:     shifts(argc);
// CHECK-NEXT:     shuffles(argc);
// CHECK-NEXT:     memory(argc);
// CHECK-NEXT:     conversions(argc);
// CHECK-NEXT:     ssse3(argc);
// CHECK-NEXT:     emul(argc);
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
