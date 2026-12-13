#include <immintrin.h>
#include <math.h>
#include <stdio.h>

static void show(const char *name, const void *data, int bytes) {
  const unsigned char *p = data;
  unsigned hash = 2166136261u;
  for (int i = 0; i < bytes; i++)
    hash = (hash ^ p[i]) * 16777619u;
  printf("%s %08x\n", name, hash);
}

#define SHOW(name, v) do { __typeof__(v) t_ = (v); show(name, &t_, sizeof t_); } while (0)

__attribute__((target("sse4.1"), noinline)) static void sse(const float *fa, const float *fb, const double *da,
                                                           const double *db, const int *ia) {
  __m128 a = _mm_loadu_ps(fa), b = _mm_loadu_ps(fb);
  __m128d c = _mm_loadu_pd(da), d = _mm_loadu_pd(db);
  __m128i i = _mm_loadu_si128((const __m128i *)ia);
  SHOW("sqrt_ps", _mm_sqrt_ps(a));
  SHOW("sqrt_pd", _mm_sqrt_pd(c));
  SHOW("cmpeq_ps", _mm_cmpeq_ps(a, b));
  SHOW("cmplt_ps", _mm_cmplt_ps(a, b));
  SHOW("cmple_ps", _mm_cmple_ps(a, b));
  SHOW("cmpgt_ps", _mm_cmpgt_ps(a, b));
  SHOW("cmpge_ps", _mm_cmpge_ps(a, b));
  SHOW("cmpneq_ps", _mm_cmpneq_ps(a, b));
  SHOW("cmpnlt_ps", _mm_cmpnlt_ps(a, b));
  SHOW("cmpnle_ps", _mm_cmpnle_ps(a, b));
  SHOW("cmpngt_ps", _mm_cmpngt_ps(a, b));
  SHOW("cmpnge_ps", _mm_cmpnge_ps(a, b));
  SHOW("cmpord_ps", _mm_cmpord_ps(a, b));
  SHOW("cmpunord_ps", _mm_cmpunord_ps(a, b));
  SHOW("cmpeq_ss", _mm_cmpeq_ss(a, b));
  SHOW("cmplt_ss", _mm_cmplt_ss(a, b));
  SHOW("cmple_ss", _mm_cmple_ss(a, b));
  SHOW("cmpgt_ss", _mm_cmpgt_ss(a, b));
  SHOW("cmpneq_ss", _mm_cmpneq_ss(a, b));
  SHOW("cmpnlt_ss", _mm_cmpnlt_ss(a, b));
  SHOW("cmpord_ss", _mm_cmpord_ss(a, b));
  SHOW("cmpunord_ss", _mm_cmpunord_ss(a, b));
  SHOW("cmpeq_pd", _mm_cmpeq_pd(c, d));
  SHOW("cmplt_pd", _mm_cmplt_pd(c, d));
  SHOW("cmpneq_pd", _mm_cmpneq_pd(c, d));
  SHOW("cmpord_pd", _mm_cmpord_pd(c, d));
  SHOW("cmpunord_pd", _mm_cmpunord_pd(c, d));
  SHOW("cmplt_sd", _mm_cmplt_sd(c, d));
  SHOW("cmpord_sd", _mm_cmpord_sd(c, d));
  SHOW("insert_epi32", _mm_insert_epi32(i, 77, 2));
  SHOW("insert_epi16", _mm_insert_epi16(i, -5, 7));
  SHOW("insert_epi8", _mm_insert_epi8(i, 9, 13));
  printf("extract_epi32 %d %d\n", _mm_extract_epi32(i, 1), _mm_extract_epi32(i, 3));
  printf("extract_epi16 %d\n", _mm_extract_epi16(i, 5));
  printf("extract_epi8 %d\n", _mm_extract_epi8(i, 6));
  SHOW("blend_epi16", _mm_blend_epi16(i, _mm_set1_epi16(-1), 0xa5));
  SHOW("blend_ps", _mm_blend_ps(a, b, 0x6));
  SHOW("blend_pd", _mm_blend_pd(c, d, 0x2));
  SHOW("srli0", _mm_srli_si128(i, 0));
  SHOW("srli3", _mm_srli_si128(i, 3));
  SHOW("srli15", _mm_srli_si128(i, 15));
  SHOW("srli16", _mm_srli_si128(i, 16));
  SHOW("slli5", _mm_slli_si128(i, 5));
  SHOW("slli20", _mm_slli_si128(i, 20));
}

#define CMP256(p) SHOW("cmp_ps_" #p, _mm256_cmp_ps(a, b, p))

__attribute__((target("avx2"), noinline)) static void avx(const float *fa, const float *fb, const double *da,
                                                          const int *ia) {
  __m256 a = _mm256_loadu_ps(fa), b = _mm256_loadu_ps(fb);
  __m256d c = _mm256_loadu_pd(da);
  __m256i i = _mm256_loadu_si256((const __m256i *)ia);
  SHOW("sqrt256_ps", _mm256_sqrt_ps(a));
  SHOW("sqrt256_pd", _mm256_sqrt_pd(c));
  CMP256(0); CMP256(1); CMP256(2); CMP256(3); CMP256(4); CMP256(5); CMP256(6); CMP256(7);
  CMP256(8); CMP256(9); CMP256(10); CMP256(11); CMP256(12); CMP256(13); CMP256(14); CMP256(15);
  CMP256(16); CMP256(17); CMP256(18); CMP256(19); CMP256(20); CMP256(21); CMP256(22); CMP256(23);
  CMP256(24); CMP256(25); CMP256(26); CMP256(27); CMP256(28); CMP256(29); CMP256(30); CMP256(31);
  SHOW("cmp_pd_lt", _mm256_cmp_pd(c, _mm256_set1_pd(2.0), _CMP_LT_OQ));
  SHOW("cmp128_ps_nge", _mm_cmp_ps(_mm256_castps256_ps128(a), _mm256_castps256_ps128(b), _CMP_NGE_UQ));
  SHOW("permute4x64_epi64", _mm256_permute4x64_epi64(i, 0x1b));
  SHOW("permute4x64_pd", _mm256_permute4x64_pd(c, 0x4e));
  SHOW("blend_epi32", _mm256_blend_epi32(i, _mm256_set1_epi32(-1), 0x93));
  SHOW("blend256_epi16", _mm256_blend_epi16(i, _mm256_set1_epi16(7), 0x0f));
  SHOW("blend256_pd", _mm256_blend_pd(c, _mm256_set1_pd(9.0), 0x5));
  SHOW("srli256", _mm256_srli_si256(i, 4));
  SHOW("slli256", _mm256_slli_si256(i, 9));
  printf("extract256_epi32 %d\n", _mm256_extract_epi32(i, 6));
  printf("extract256_epi64 %lld\n", (long long)_mm256_extract_epi64(i, 3));
  SHOW("insert256_epi32", _mm256_insert_epi32(i, 1234, 5));
  __m256i wide = _mm256_inserti128_si256(_mm256_castsi128_si256(_mm256_castsi256_si128(i)),
                                         _mm256_extracti128_si256(i, 1), 1);
  SHOW("cast128_256", wide);
  __m256i undef = _mm256_undefined_si256();
  SHOW("undef_blend", _mm256_blend_epi32(undef, i, 0xff));
}

__attribute__((target("avx512f,avx512bw,avx512dq,avx512vl"), noinline)) static void avx512(
    const float *fa, const float *fb, const int *ia, const signed char *bytes, int tail) {
  __m512 a = _mm512_loadu_ps(fa), b = _mm512_loadu_ps(fb);
  printf("cmp512_lt %04x\n", (unsigned)_mm512_cmp_ps_mask(a, b, _CMP_LT_OQ));
  printf("cmp512_unord %04x\n", (unsigned)_mm512_cmp_ps_mask(a, b, _CMP_UNORD_Q));
  printf("cmp512_nle %04x\n", (unsigned)_mm512_cmp_ps_mask(a, b, _CMP_NLE_UQ));
  printf("mask_cmp512_eq %04x\n", (unsigned)_mm512_mask_cmp_ps_mask(0x5a5a, a, b, _CMP_EQ_OQ));
  __mmask16 tail_mask = (__mmask16)((1u << tail) - 1);
  SHOW("maskz_loadu_epi32", _mm512_maskz_loadu_epi32(tail_mask, ia));
  SHOW("mask_loadu_epi32", _mm512_mask_loadu_epi32(_mm512_set1_epi32(-3), tail_mask, ia));
  SHOW("maskz_loadu256_epi32", _mm256_maskz_loadu_epi32((__mmask8)tail_mask, ia));
  SHOW("maskz_loadu_epi8", _mm512_maskz_loadu_epi8(0x00ff00ff00ff00ffull, bytes));
  __m512i v = _mm512_loadu_si512(bytes);
  printf("movepi8_mask %016llx\n", (unsigned long long)_mm512_movepi8_mask(v));
  printf("movepi32_mask %02x\n", (unsigned)_mm_movepi32_mask(_mm512_castsi512_si128(v)));
  SHOW("movm_epi8", _mm512_movm_epi8(0x8000000100000003ull));
  SHOW("movm256_epi16", _mm256_movm_epi16(0x8421));
  __m512i undef = _mm512_undefined_epi32();
  SHOW("undef512_mov", _mm512_mask_mov_epi32(undef, 0xffff, v));
  SHOW("cast256_512", _mm512_inserti64x4(_mm512_castsi256_si512(_mm512_castsi512_si256(v)),
                                         _mm512_extracti64x4_epi64(v, 1), 1));
}

int main(void) {
  float fa[16] = {1, 2, NAN, 4, -0.0f, 6, 7, 8, 9, NAN, 11, 12, 13, 14, 15, 16};
  float fb[16] = {4, 2, 1, NAN, 0.0f, 6, 1, 9, 9, 10, NAN, 1, 14, 13, 15, -16};
  double da[4] = {1, NAN, 9, 16};
  double db[4] = {1, 3, NAN, 4};
  int ia[16];
  signed char bytes[64];
  for (int i = 0; i < 16; i++)
    ia[i] = i * 0x01020304 - 7;
  for (int i = 0; i < 64; i++)
    bytes[i] = (signed char)(i * 37 + 11);
  sse(fa, fb, da, db, ia);
  if (__builtin_cpu_supports("avx2"))
    avx(fa, fb, da, ia);
  if (__builtin_cpu_supports("avx512bw") && __builtin_cpu_supports("avx512dq") &&
      __builtin_cpu_supports("avx512vl"))
    for (int tail = 0; tail <= 16; tail += 5)
      avx512(fa, fb, ia, bytes, tail);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_6".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__2 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_2".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__3 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_25".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__4 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_26".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__5 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_31".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__6 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_24".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__7 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_1".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__8 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_15".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__9 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_7".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__10 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_20".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__11 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_22".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__12 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_14".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__13 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_4".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__14 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_9".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__15 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_29".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__16 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_19".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__17 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_28".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__18 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_0".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__19 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_13".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__20 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_27".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__21 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_21".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__22 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_12".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__23 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_10".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__24 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_18".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__25 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_30".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__26 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_11".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__27 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_16".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__28 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_23".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__29 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_3".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__30 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_5".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__31 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_17".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CMP256__32 {
// CHECK-NEXT:     ($p:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             SHOW!(
// CHECK-NEXT:                 c"cmp_ps_8".as_ptr() as *mut i8,
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_cmp_ps::<{ ($p)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             $b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__3 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<i64, 4> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 32i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<f32, 4> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 16i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<f32, 8> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 32i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__7 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<f64, 4> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 32i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__4 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<i64, 2> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 16i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__5 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<f64, 2> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 16i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__6 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<i64, 8> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 64i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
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
// CHECK-NEXT: fn show(name: *const i8, data: *const (), bytes: i32) {
// CHECK-NEXT:     let p: *const u8 = data as *const u8;
// CHECK-NEXT:     let mut hash: u32 = 2166136261;
// CHECK-NEXT:     for i in 0..bytes {
// CHECK-NEXT:         hash = (hash ^ unsafe { *p.offset(i as isize) as u32 }).wrapping_mul(16777619);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x\n".as_ptr(), name, hash) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.1")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn sse(fa: &[f32], fb: &[f32], da: &[f64], db: &[f64], ia: *const i32) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_ps(fa.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_ps(fb.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_pd(da.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_pd(db.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let i: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_loadu_si128(
// CHECK-NEXT:                 (ia as *const core::simd::Simd<i64, 2>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m128i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"sqrt_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_sqrt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"sqrt_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_sqrt_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpeq_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpeq_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmplt_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmplt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmple_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmple_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpgt_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpgt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpge_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpge_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpneq_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpneq_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpnlt_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpnlt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpnle_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpnle_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpngt_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpngt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpnge_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpnge_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpord_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpord_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpunord_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpunord_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpeq_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpeq_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmplt_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmplt_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmple_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmple_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpgt_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpgt_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpneq_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpneq_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpnlt_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpnlt_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpord_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpord_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmpunord_ss".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpunord_ss(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmpeq_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpeq_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmplt_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmplt_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmpneq_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpneq_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmpord_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpord_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmpunord_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpunord_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmplt_sd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmplt_sd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"cmpord_sd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmpord_sd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"insert_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_insert_epi32::<{ 2i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     77i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"insert_epi16".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_insert_epi16::<{ 7i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     -5i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"insert_epi8".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_insert_epi8::<{ 13i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     9i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "extract_epi32 {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_extract_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_extract_epi32::<{ 3i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "extract_epi16 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_extract_epi16::<{ 5i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "extract_epi8 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_extract_epi8::<{ 6i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"blend_epi16".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_blend_epi16::<{ 0xa5i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm_set1_epi16(-1 as i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"blend_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_blend_ps::<{ 0x6i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"blend_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_blend_pd::<{ 0x2i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"srli0".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_srli_si128::<{ 0i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"srli3".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_srli_si128::<{ 3i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"srli15".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_srli_si128::<{ 15i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"srli16".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_srli_si128::<{ 16i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"slli5".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_slli_si128::<{ 5i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"slli20".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_slli_si128::<{ 20i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx(fa: &[f32], fb: &[f32], da: &[f64], ia: *const i32) {
// CHECK-NEXT:     let mut a: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_ps(fa.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut b: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_ps(fb.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_pd(da.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let i: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (ia as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"sqrt256_ps".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_sqrt_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"sqrt256_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_sqrt_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     CMP256__18!(0i32, a, b);
// CHECK-NEXT:     CMP256__7!(1i32, a, b);
// CHECK-NEXT:     CMP256__2!(2i32, a, b);
// CHECK-NEXT:     CMP256__29!(3i32, a, b);
// CHECK-NEXT:     CMP256__13!(4i32, a, b);
// CHECK-NEXT:     CMP256__30!(5i32, a, b);
// CHECK-NEXT:     CMP256!(6i32, a, b);
// CHECK-NEXT:     CMP256__9!(7i32, a, b);
// CHECK-NEXT:     CMP256__32!(8i32, a, b);
// CHECK-NEXT:     CMP256__14!(9i32, a, b);
// CHECK-NEXT:     CMP256__23!(10i32, a, b);
// CHECK-NEXT:     CMP256__26!(11i32, a, b);
// CHECK-NEXT:     CMP256__22!(12i32, a, b);
// CHECK-NEXT:     CMP256__19!(13i32, a, b);
// CHECK-NEXT:     CMP256__12!(14i32, a, b);
// CHECK-NEXT:     CMP256__8!(15i32, a, b);
// CHECK-NEXT:     CMP256__27!(16i32, a, b);
// CHECK-NEXT:     CMP256__31!(17i32, a, b);
// CHECK-NEXT:     CMP256__24!(18i32, a, b);
// CHECK-NEXT:     CMP256__16!(19i32, a, b);
// CHECK-NEXT:     CMP256__10!(20i32, a, b);
// CHECK-NEXT:     CMP256__21!(21i32, a, b);
// CHECK-NEXT:     CMP256__11!(22i32, a, b);
// CHECK-NEXT:     CMP256__28!(23i32, a, b);
// CHECK-NEXT:     CMP256__6!(24i32, a, b);
// CHECK-NEXT:     CMP256__3!(25i32, a, b);
// CHECK-NEXT:     CMP256__4!(26i32, a, b);
// CHECK-NEXT:     CMP256__20!(27i32, a, b);
// CHECK-NEXT:     CMP256__17!(28i32, a, b);
// CHECK-NEXT:     CMP256__15!(29i32, a, b);
// CHECK-NEXT:     CMP256__25!(30i32, a, b);
// CHECK-NEXT:     CMP256__5!(31i32, a, b);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"cmp_pd_lt".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_cmp_pd::<{ 0x11i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_pd(2.0f64),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"cmp128_ps_nge".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_cmp_ps::<{ 0x19i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_castps256_ps128(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                                     a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_castps256_ps128(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                                     b,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"permute4x64_epi64".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_permute4x64_epi64::<{ 0x1bi32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"permute4x64_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_permute4x64_pd::<{ 0x4ei32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"blend_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_blend_epi32::<{ 0x93i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_epi32(-1i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"blend256_epi16".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_blend_epi16::<{ 0x0fi32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_epi16(7i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"blend256_pd".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_blend_pd::<{ 0x5i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_pd(9.0f64),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"srli256".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_srli_si256::<{ 4i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"slli256".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_slli_si256::<{ 9i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "extract256_epi32 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_extract_epi32::<{ 6i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"extract256_epi64 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_extract_epi64::<{ 3i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"insert256_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_insert_epi32::<{ 5i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     1234i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let wide: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_inserti128_si256::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_castsi128_si256(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                                     core::arch::x86_64::_mm256_castsi256_si128(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                                             i,
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_extracti128_si256::<{ 1i32 }>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                                 i,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW__3!(c"cast128_256".as_ptr() as *mut i8, wide);
// CHECK-NEXT:     let undef: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_undefined_si256(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"undef_blend".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_blend_epi32::<{ 0xffi32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         undef,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         i,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512bw,avx512dq,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512(fa: &[f32], fb: &[f32], ia: *const i32, bytes: *const i8, tail: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_ps(fa.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_ps(fb.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmp512_lt %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_cmp_ps_mask::<{ 0x11i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmp512_unord %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_cmp_ps_mask::<{ 0x03i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmp512_nle %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_cmp_ps_mask::<{ 0x16i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"mask_cmp512_eq %04x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cmp_ps_mask::<{ 0x00i32 }>(
// CHECK-NEXT:                 0x5a5au16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let tail_mask: u16 = (1u32 << tail).wrapping_sub(1) as u16;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"maskz_loadu_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_loadu_epi32(tail_mask, ia),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"mask_loadu_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_loadu_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm512_set1_epi32(-3i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     tail_mask,
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"maskz_loadu256_epi32".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_loadu_epi32(tail_mask as u8, ia),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"maskz_loadu_epi8".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_loadu_epi8(0x00ff00ff00ff00ffu64, bytes),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let v: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_si512(
// CHECK-NEXT:                 bytes as *const core::arch::x86_64::__m512i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"movepi8_mask %016llx\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_movepi8_mask(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"movepi32_mask %02x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm_movepi32_mask(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castsi512_si128(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                                 v,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"movm_epi8".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_movm_epi8(0x8000000100000003u64),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"movm256_epi16".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_movm_epi16(0x8421u16),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let undef: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_undefined_epi32(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"undef512_mov".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_mov_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         undef,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     0xffffu16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"cast256_512".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_inserti64x4::<{ 1i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm512_castsi256_si512(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                                     core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                                         core::arch::x86_64::_mm512_castsi512_si256(
// CHECK-NEXT:                                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                                                 v,
// CHECK-NEXT:                                             ),
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm512_extracti64x4_epi64::<{ 1i32 }>(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                                     v,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let fa: __SlateAlign16<[f32; 16]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             1i32 as f32,
// CHECK-NEXT:             2i32 as f32,
// CHECK-NEXT:             f32::from_bits(0x7fc00000),
// CHECK-NEXT:             4i32 as f32,
// CHECK-NEXT:             -0.0f32,
// CHECK-NEXT:             6i32 as f32,
// CHECK-NEXT:             7i32 as f32,
// CHECK-NEXT:             8i32 as f32,
// CHECK-NEXT:             9i32 as f32,
// CHECK-NEXT:             f32::from_bits(0x7fc00000),
// CHECK-NEXT:             11i32 as f32,
// CHECK-NEXT:             12i32 as f32,
// CHECK-NEXT:             13i32 as f32,
// CHECK-NEXT:             14i32 as f32,
// CHECK-NEXT:             15i32 as f32,
// CHECK-NEXT:             16i32 as f32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fb: __SlateAlign16<[f32; 16]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             4i32 as f32,
// CHECK-NEXT:             2i32 as f32,
// CHECK-NEXT:             1i32 as f32,
// CHECK-NEXT:             f32::from_bits(0x7fc00000),
// CHECK-NEXT:             0.0f32,
// CHECK-NEXT:             6i32 as f32,
// CHECK-NEXT:             1i32 as f32,
// CHECK-NEXT:             9i32 as f32,
// CHECK-NEXT:             9i32 as f32,
// CHECK-NEXT:             10i32 as f32,
// CHECK-NEXT:             f32::from_bits(0x7fc00000),
// CHECK-NEXT:             1i32 as f32,
// CHECK-NEXT:             14i32 as f32,
// CHECK-NEXT:             13i32 as f32,
// CHECK-NEXT:             15i32 as f32,
// CHECK-NEXT:             -16i32 as f32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let da: __SlateAlign16<[f64; 4]> = __SlateAlign16(
// CHECK-NEXT:         [1i32 as f64, f32::from_bits(0x7fc00000) as f64, 9i32 as f64, 16i32 as f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let db: __SlateAlign16<[f64; 4]> = __SlateAlign16(
// CHECK-NEXT:         [1i32 as f64, 3i32 as f64, f32::from_bits(0x7fc00000) as f64, 4i32 as f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut ia: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     let mut bytes: __SlateAlign16<[i8; 64]> = __SlateAlign16([0i8; 64]);
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         ia.0[i as usize] = i * 0x01020304 - 7;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..64i32 {
// CHECK-NEXT:         bytes.0[i as usize] = (i * 37 + 11) as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = ia.0.as_mut_ptr() as *const i32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             sse(fa.0.as_slice(), fb.0.as_slice(), da.0.as_slice(), db.0.as_slice(), [[T_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx2") {
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_1:__t[0-9]+]] = ia.0.as_mut_ptr() as *const i32;
// CHECK-NEXT:             unsafe { avx(fa.0.as_slice(), fb.0.as_slice(), da.0.as_slice(), [[T_1]]) }
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512bw")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512dq")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         let mut tail: i32 = 0;
// CHECK-NEXT:         while tail <= 16 {
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_2:__t[0-9]+]] = ia.0.as_mut_ptr() as *const i32;
// CHECK-NEXT:                 let [[T_3:__t[0-9]+]] = bytes.0.as_mut_ptr() as *const i8;
// CHECK-NEXT:                 unsafe { avx512(fa.0.as_slice(), fb.0.as_slice(), [[T_2]], [[T_3]], tail) }
// CHECK-NEXT:             };
// CHECK-NEXT:             tail += 5;
// CHECK-NEXT:         }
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
