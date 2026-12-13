#include <immintrin.h>
#include <stdio.h>
#include <string.h>
static unsigned char pool[8192];
static unsigned cursor;
static void take(void *p, unsigned n) {
  cursor = (cursor * 1103515245u + 12345u) % 4096u;
  memcpy(p, pool + cursor, n);
}
static void dump(const char *name, const void *p, unsigned n) {
  const unsigned char *b = p;
  unsigned h = 2166136261u;
  for (unsigned i = 0; i < n; i++)
    h = (h ^ b[i]) * 16777619u;
  printf("%s %08x\n", name, h);
}
__attribute__((target("avx512vl"))) static void t__mm256_alignr_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_alignr_epi32(a0, a1, 1);
  dump("_mm256_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_alignr_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_alignr_epi64(a0, a1, 1);
  dump("_mm256_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_alignr_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_alignr_epi32(a0, a1, a2, a3, 1);
  dump("_mm256_mask_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_alignr_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_alignr_epi64(a0, a1, a2, a3, 1);
  dump("_mm256_mask_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_extractf32x4_ps(void) {
  __m128 a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256 a2; take(&a2, sizeof a2);
  __m128 r = _mm256_mask_extractf32x4_ps(a0, a1, a2, 1);
  dump("_mm256_mask_extractf32x4_ps", &r, sizeof r);
}
__attribute__((target("avx512dq,avx512vl"))) static void t__mm256_mask_extractf64x2_pd(void) {
  __m128d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256d a2; take(&a2, sizeof a2);
  __m128d r = _mm256_mask_extractf64x2_pd(a0, a1, a2, 1);
  dump("_mm256_mask_extractf64x2_pd", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_extracti32x4_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m128i r = _mm256_mask_extracti32x4_epi32(a0, a1, a2, 1);
  dump("_mm256_mask_extracti32x4_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq,avx512vl"))) static void t__mm256_mask_extracti64x2_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m128i r = _mm256_mask_extracti64x2_epi64(a0, a1, a2, 1);
  dump("_mm256_mask_extracti64x2_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm256_mask_shldi_epi16(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shldi_epi16(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_mask_shldi_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shldi_epi32(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_mask_shldi_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shldi_epi64(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm256_mask_shrdi_epi16(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shrdi_epi16(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_mask_shrdi_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shrdi_epi32(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_mask_shrdi_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shrdi_epi64(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_shuffle_f32x4(void) {
  __m256 a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256 a2; take(&a2, sizeof a2);
  __m256 a3; take(&a3, sizeof a3);
  __m256 r = _mm256_mask_shuffle_f32x4(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_shuffle_f64x2(void) {
  __m256d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256d a2; take(&a2, sizeof a2);
  __m256d a3; take(&a3, sizeof a3);
  __m256d r = _mm256_mask_shuffle_f64x2(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_shuffle_i32x4(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shuffle_i32x4(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_shuffle_i64x2(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_shuffle_i64x2(a0, a1, a2, a3, 1);
  dump("_mm256_mask_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_ternarylogic_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm256_mask_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_mask_ternarylogic_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_mask_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm256_mask_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_alignr_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_alignr_epi32(a0, a1, a2, 1);
  dump("_mm256_maskz_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_alignr_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_alignr_epi64(a0, a1, a2, 1);
  dump("_mm256_maskz_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_extractf32x4_ps(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256 a1; take(&a1, sizeof a1);
  __m128 r = _mm256_maskz_extractf32x4_ps(a0, a1, 1);
  dump("_mm256_maskz_extractf32x4_ps", &r, sizeof r);
}
__attribute__((target("avx512dq,avx512vl"))) static void t__mm256_maskz_extractf64x2_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256d a1; take(&a1, sizeof a1);
  __m128d r = _mm256_maskz_extractf64x2_pd(a0, a1, 1);
  dump("_mm256_maskz_extractf64x2_pd", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_extracti32x4_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m128i r = _mm256_maskz_extracti32x4_epi32(a0, a1, 1);
  dump("_mm256_maskz_extracti32x4_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq,avx512vl"))) static void t__mm256_maskz_extracti64x2_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m128i r = _mm256_maskz_extracti64x2_epi64(a0, a1, 1);
  dump("_mm256_maskz_extracti64x2_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shldi_epi16(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shldi_epi16(a0, a1, a2, 1);
  dump("_mm256_maskz_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shldi_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shldi_epi32(a0, a1, a2, 1);
  dump("_mm256_maskz_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shldi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shldi_epi64(a0, a1, a2, 1);
  dump("_mm256_maskz_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shrdi_epi16(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shrdi_epi16(a0, a1, a2, 1);
  dump("_mm256_maskz_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shrdi_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shrdi_epi32(a0, a1, a2, 1);
  dump("_mm256_maskz_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_maskz_shrdi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shrdi_epi64(a0, a1, a2, 1);
  dump("_mm256_maskz_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_shuffle_f32x4(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256 a1; take(&a1, sizeof a1);
  __m256 a2; take(&a2, sizeof a2);
  __m256 r = _mm256_maskz_shuffle_f32x4(a0, a1, a2, 1);
  dump("_mm256_maskz_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_shuffle_f64x2(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256d a1; take(&a1, sizeof a1);
  __m256d a2; take(&a2, sizeof a2);
  __m256d r = _mm256_maskz_shuffle_f64x2(a0, a1, a2, 1);
  dump("_mm256_maskz_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_shuffle_i32x4(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shuffle_i32x4(a0, a1, a2, 1);
  dump("_mm256_maskz_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_shuffle_i64x2(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i r = _mm256_maskz_shuffle_i64x2(a0, a1, a2, 1);
  dump("_mm256_maskz_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_ternarylogic_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_maskz_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm256_maskz_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_maskz_ternarylogic_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i a2; take(&a2, sizeof a2);
  __m256i a3; take(&a3, sizeof a3);
  __m256i r = _mm256_maskz_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm256_maskz_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shldi_epi16(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shldi_epi16(a0, a1, 1);
  dump("_mm256_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shldi_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shldi_epi32(a0, a1, 1);
  dump("_mm256_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shldi_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shldi_epi64(a0, a1, 1);
  dump("_mm256_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shrdi_epi16(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shrdi_epi16(a0, a1, 1);
  dump("_mm256_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shrdi_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shrdi_epi32(a0, a1, 1);
  dump("_mm256_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm256_shrdi_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shrdi_epi64(a0, a1, 1);
  dump("_mm256_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_shuffle_f32x4(void) {
  __m256 a0; take(&a0, sizeof a0);
  __m256 a1; take(&a1, sizeof a1);
  __m256 r = _mm256_shuffle_f32x4(a0, a1, 1);
  dump("_mm256_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_shuffle_f64x2(void) {
  __m256d a0; take(&a0, sizeof a0);
  __m256d a1; take(&a1, sizeof a1);
  __m256d r = _mm256_shuffle_f64x2(a0, a1, 1);
  dump("_mm256_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_shuffle_i32x4(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shuffle_i32x4(a0, a1, 1);
  dump("_mm256_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm256_shuffle_i64x2(void) {
  __m256i a0; take(&a0, sizeof a0);
  __m256i a1; take(&a1, sizeof a1);
  __m256i r = _mm256_shuffle_i64x2(a0, a1, 1);
  dump("_mm256_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_alignr_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_alignr_epi32(a0, a1, 1);
  dump("_mm512_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_alignr_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_alignr_epi64(a0, a1, 1);
  dump("_mm512_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_cvt_roundepi32_ps(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512 r = _mm512_cvt_roundepi32_ps(a0, 4);
  dump("_mm512_cvt_roundepi32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_cvt_roundepi64_pd(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512d r = _mm512_cvt_roundepi64_pd(a0, 4);
  dump("_mm512_cvt_roundepi64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_cvt_roundepu32_ps(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512 r = _mm512_cvt_roundepu32_ps(a0, 4);
  dump("_mm512_cvt_roundepu32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_cvt_roundepu64_pd(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512d r = _mm512_cvt_roundepu64_pd(a0, 4);
  dump("_mm512_cvt_roundepu64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_alignr_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_alignr_epi32(a0, a1, a2, a3, 1);
  dump("_mm512_mask_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_alignr_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_alignr_epi64(a0, a1, a2, a3, 1);
  dump("_mm512_mask_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_cvt_roundepi32_ps(void) {
  __m512 a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512 r = _mm512_mask_cvt_roundepi32_ps(a0, a1, a2, 4);
  dump("_mm512_mask_cvt_roundepi32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_cvt_roundepi64_pd(void) {
  __m512d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512d r = _mm512_mask_cvt_roundepi64_pd(a0, a1, a2, 4);
  dump("_mm512_mask_cvt_roundepi64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_cvt_roundepu32_ps(void) {
  __m512 a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512 r = _mm512_mask_cvt_roundepu32_ps(a0, a1, a2, 4);
  dump("_mm512_mask_cvt_roundepu32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_cvt_roundepu64_pd(void) {
  __m512d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512d r = _mm512_mask_cvt_roundepu64_pd(a0, a1, a2, 4);
  dump("_mm512_mask_cvt_roundepu64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_extractf32x4_ps(void) {
  __m128 a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512 a2; take(&a2, sizeof a2);
  __m128 r = _mm512_mask_extractf32x4_ps(a0, a1, a2, 1);
  dump("_mm512_mask_extractf32x4_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_extractf32x8_ps(void) {
  __m256 a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512 a2; take(&a2, sizeof a2);
  __m256 r = _mm512_mask_extractf32x8_ps(a0, a1, a2, 1);
  dump("_mm512_mask_extractf32x8_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_extractf64x2_pd(void) {
  __m128d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512d a2; take(&a2, sizeof a2);
  __m128d r = _mm512_mask_extractf64x2_pd(a0, a1, a2, 1);
  dump("_mm512_mask_extractf64x2_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_extractf64x4_pd(void) {
  __m256d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512d a2; take(&a2, sizeof a2);
  __m256d r = _mm512_mask_extractf64x4_pd(a0, a1, a2, 1);
  dump("_mm512_mask_extractf64x4_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_extracti32x4_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m128i r = _mm512_mask_extracti32x4_epi32(a0, a1, a2, 1);
  dump("_mm512_mask_extracti32x4_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_extracti32x8_epi32(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m256i r = _mm512_mask_extracti32x8_epi32(a0, a1, a2, 1);
  dump("_mm512_mask_extracti32x8_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_mask_extracti64x2_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m128i r = _mm512_mask_extracti64x2_epi64(a0, a1, a2, 1);
  dump("_mm512_mask_extracti64x2_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_extracti64x4_epi64(void) {
  __m256i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m256i r = _mm512_mask_extracti64x4_epi64(a0, a1, a2, 1);
  dump("_mm512_mask_extracti64x4_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vbmi2"))) static void t__mm512_mask_shldi_epi16(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned int a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shldi_epi16(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_mask_shldi_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shldi_epi32(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_mask_shldi_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shldi_epi64(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vbmi2"))) static void t__mm512_mask_shrdi_epi16(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned int a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shrdi_epi16(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_mask_shrdi_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shrdi_epi32(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_mask_shrdi_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shrdi_epi64(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_shuffle_f32x4(void) {
  __m512 a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512 a2; take(&a2, sizeof a2);
  __m512 a3; take(&a3, sizeof a3);
  __m512 r = _mm512_mask_shuffle_f32x4(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_shuffle_f64x2(void) {
  __m512d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512d a2; take(&a2, sizeof a2);
  __m512d a3; take(&a3, sizeof a3);
  __m512d r = _mm512_mask_shuffle_f64x2(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_shuffle_i32x4(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shuffle_i32x4(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_shuffle_i64x2(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_shuffle_i64x2(a0, a1, a2, a3, 1);
  dump("_mm512_mask_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_sqrt_round_pd(void) {
  __m512d a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512d a2; take(&a2, sizeof a2);
  __m512d r = _mm512_mask_sqrt_round_pd(a0, a1, a2, 4);
  dump("_mm512_mask_sqrt_round_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_sqrt_round_ps(void) {
  __m512 a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512 a2; take(&a2, sizeof a2);
  __m512 r = _mm512_mask_sqrt_round_ps(a0, a1, a2, 4);
  dump("_mm512_mask_sqrt_round_ps", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_ternarylogic_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned short a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm512_mask_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_mask_ternarylogic_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_mask_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm512_mask_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_alignr_epi32(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_alignr_epi32(a0, a1, a2, 1);
  dump("_mm512_maskz_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_alignr_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_alignr_epi64(a0, a1, a2, 1);
  dump("_mm512_maskz_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_cvt_roundepi32_ps(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512 r = _mm512_maskz_cvt_roundepi32_ps(a0, a1, 4);
  dump("_mm512_maskz_cvt_roundepi32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_cvt_roundepi64_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512d r = _mm512_maskz_cvt_roundepi64_pd(a0, a1, 4);
  dump("_mm512_maskz_cvt_roundepi64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_cvt_roundepu32_ps(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512 r = _mm512_maskz_cvt_roundepu32_ps(a0, a1, 4);
  dump("_mm512_maskz_cvt_roundepu32_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_cvt_roundepu64_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512d r = _mm512_maskz_cvt_roundepu64_pd(a0, a1, 4);
  dump("_mm512_maskz_cvt_roundepu64_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_extractf32x4_ps(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512 a1; take(&a1, sizeof a1);
  __m128 r = _mm512_maskz_extractf32x4_ps(a0, a1, 1);
  dump("_mm512_maskz_extractf32x4_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_extractf32x8_ps(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512 a1; take(&a1, sizeof a1);
  __m256 r = _mm512_maskz_extractf32x8_ps(a0, a1, 1);
  dump("_mm512_maskz_extractf32x8_ps", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_extractf64x2_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512d a1; take(&a1, sizeof a1);
  __m128d r = _mm512_maskz_extractf64x2_pd(a0, a1, 1);
  dump("_mm512_maskz_extractf64x2_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_extractf64x4_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512d a1; take(&a1, sizeof a1);
  __m256d r = _mm512_maskz_extractf64x4_pd(a0, a1, 1);
  dump("_mm512_maskz_extractf64x4_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_extracti32x4_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m128i r = _mm512_maskz_extracti32x4_epi32(a0, a1, 1);
  dump("_mm512_maskz_extracti32x4_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_extracti32x8_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m256i r = _mm512_maskz_extracti32x8_epi32(a0, a1, 1);
  dump("_mm512_maskz_extracti32x8_epi32", &r, sizeof r);
}
__attribute__((target("avx512dq"))) static void t__mm512_maskz_extracti64x2_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m128i r = _mm512_maskz_extracti64x2_epi64(a0, a1, 1);
  dump("_mm512_maskz_extracti64x2_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_extracti64x4_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m256i r = _mm512_maskz_extracti64x4_epi64(a0, a1, 1);
  dump("_mm512_maskz_extracti64x4_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vbmi2"))) static void t__mm512_maskz_shldi_epi16(void) {
  unsigned int a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shldi_epi16(a0, a1, a2, 1);
  dump("_mm512_maskz_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_maskz_shldi_epi32(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shldi_epi32(a0, a1, a2, 1);
  dump("_mm512_maskz_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_maskz_shldi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shldi_epi64(a0, a1, a2, 1);
  dump("_mm512_maskz_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vbmi2"))) static void t__mm512_maskz_shrdi_epi16(void) {
  unsigned int a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shrdi_epi16(a0, a1, a2, 1);
  dump("_mm512_maskz_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_maskz_shrdi_epi32(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shrdi_epi32(a0, a1, a2, 1);
  dump("_mm512_maskz_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512f,avx512vbmi2"))) static void t__mm512_maskz_shrdi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shrdi_epi64(a0, a1, a2, 1);
  dump("_mm512_maskz_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_shuffle_f32x4(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512 a1; take(&a1, sizeof a1);
  __m512 a2; take(&a2, sizeof a2);
  __m512 r = _mm512_maskz_shuffle_f32x4(a0, a1, a2, 1);
  dump("_mm512_maskz_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_shuffle_f64x2(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512d a1; take(&a1, sizeof a1);
  __m512d a2; take(&a2, sizeof a2);
  __m512d r = _mm512_maskz_shuffle_f64x2(a0, a1, a2, 1);
  dump("_mm512_maskz_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_shuffle_i32x4(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shuffle_i32x4(a0, a1, a2, 1);
  dump("_mm512_maskz_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_shuffle_i64x2(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i r = _mm512_maskz_shuffle_i64x2(a0, a1, a2, 1);
  dump("_mm512_maskz_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_sqrt_round_pd(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512d a1; take(&a1, sizeof a1);
  __m512d r = _mm512_maskz_sqrt_round_pd(a0, a1, 4);
  dump("_mm512_maskz_sqrt_round_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_sqrt_round_ps(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512 a1; take(&a1, sizeof a1);
  __m512 r = _mm512_maskz_sqrt_round_ps(a0, a1, 4);
  dump("_mm512_maskz_sqrt_round_ps", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_ternarylogic_epi32(void) {
  unsigned short a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_maskz_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm512_maskz_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_maskz_ternarylogic_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i a2; take(&a2, sizeof a2);
  __m512i a3; take(&a3, sizeof a3);
  __m512i r = _mm512_maskz_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm512_maskz_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shldi_epi16(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shldi_epi16(a0, a1, 1);
  dump("_mm512_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shldi_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shldi_epi32(a0, a1, 1);
  dump("_mm512_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shldi_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shldi_epi64(a0, a1, 1);
  dump("_mm512_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shrdi_epi16(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shrdi_epi16(a0, a1, 1);
  dump("_mm512_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shrdi_epi32(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shrdi_epi32(a0, a1, 1);
  dump("_mm512_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vbmi2"))) static void t__mm512_shrdi_epi64(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shrdi_epi64(a0, a1, 1);
  dump("_mm512_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_shuffle_f32x4(void) {
  __m512 a0; take(&a0, sizeof a0);
  __m512 a1; take(&a1, sizeof a1);
  __m512 r = _mm512_shuffle_f32x4(a0, a1, 1);
  dump("_mm512_shuffle_f32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_shuffle_f64x2(void) {
  __m512d a0; take(&a0, sizeof a0);
  __m512d a1; take(&a1, sizeof a1);
  __m512d r = _mm512_shuffle_f64x2(a0, a1, 1);
  dump("_mm512_shuffle_f64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_shuffle_i32x4(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shuffle_i32x4(a0, a1, 1);
  dump("_mm512_shuffle_i32x4", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_shuffle_i64x2(void) {
  __m512i a0; take(&a0, sizeof a0);
  __m512i a1; take(&a1, sizeof a1);
  __m512i r = _mm512_shuffle_i64x2(a0, a1, 1);
  dump("_mm512_shuffle_i64x2", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_sqrt_round_pd(void) {
  __m512d a0; take(&a0, sizeof a0);
  __m512d r = _mm512_sqrt_round_pd(a0, 4);
  dump("_mm512_sqrt_round_pd", &r, sizeof r);
}
__attribute__((target("avx512f"))) static void t__mm512_sqrt_round_ps(void) {
  __m512 a0; take(&a0, sizeof a0);
  __m512 r = _mm512_sqrt_round_ps(a0, 4);
  dump("_mm512_sqrt_round_ps", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_alignr_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_alignr_epi32(a0, a1, 1);
  dump("_mm_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_alignr_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_alignr_epi64(a0, a1, 1);
  dump("_mm_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_mask_alignr_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_alignr_epi32(a0, a1, a2, a3, 1);
  dump("_mm_mask_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_mask_alignr_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_alignr_epi64(a0, a1, a2, a3, 1);
  dump("_mm_mask_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_mask_cvtph_ps(void) {
  __m128 a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128 r = _mm_mask_cvtph_ps(a0, a1, a2);
  dump("_mm_mask_cvtph_ps", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm_mask_shldi_epi16(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shldi_epi16(a0, a1, a2, a3, 1);
  dump("_mm_mask_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_mask_shldi_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shldi_epi32(a0, a1, a2, a3, 1);
  dump("_mm_mask_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_mask_shldi_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shldi_epi64(a0, a1, a2, a3, 1);
  dump("_mm_mask_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm_mask_shrdi_epi16(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shrdi_epi16(a0, a1, a2, a3, 1);
  dump("_mm_mask_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_mask_shrdi_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shrdi_epi32(a0, a1, a2, a3, 1);
  dump("_mm_mask_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_mask_shrdi_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_shrdi_epi64(a0, a1, a2, a3, 1);
  dump("_mm_mask_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_mask_ternarylogic_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm_mask_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_mask_ternarylogic_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  unsigned char a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_mask_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm_mask_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_maskz_alignr_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_alignr_epi32(a0, a1, a2, 1);
  dump("_mm_maskz_alignr_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_maskz_alignr_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_alignr_epi64(a0, a1, a2, 1);
  dump("_mm_maskz_alignr_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_maskz_cvtph_ps(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128 r = _mm_maskz_cvtph_ps(a0, a1);
  dump("_mm_maskz_cvtph_ps", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm_maskz_shldi_epi16(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shldi_epi16(a0, a1, a2, 1);
  dump("_mm_maskz_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_maskz_shldi_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shldi_epi32(a0, a1, a2, 1);
  dump("_mm_maskz_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_maskz_shldi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shldi_epi64(a0, a1, a2, 1);
  dump("_mm_maskz_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512bw,avx512vl,avx512vbmi2"))) static void t__mm_maskz_shrdi_epi16(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shrdi_epi16(a0, a1, a2, 1);
  dump("_mm_maskz_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_maskz_shrdi_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shrdi_epi32(a0, a1, a2, 1);
  dump("_mm_maskz_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_maskz_shrdi_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i r = _mm_maskz_shrdi_epi64(a0, a1, a2, 1);
  dump("_mm_maskz_shrdi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_maskz_ternarylogic_epi32(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_maskz_ternarylogic_epi32(a0, a1, a2, a3, 1);
  dump("_mm_maskz_ternarylogic_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl"))) static void t__mm_maskz_ternarylogic_epi64(void) {
  unsigned char a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i a2; take(&a2, sizeof a2);
  __m128i a3; take(&a3, sizeof a3);
  __m128i r = _mm_maskz_ternarylogic_epi64(a0, a1, a2, a3, 1);
  dump("_mm_maskz_ternarylogic_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shldi_epi16(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shldi_epi16(a0, a1, 1);
  dump("_mm_shldi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shldi_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shldi_epi32(a0, a1, 1);
  dump("_mm_shldi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shldi_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shldi_epi64(a0, a1, 1);
  dump("_mm_shldi_epi64", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shrdi_epi16(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shrdi_epi16(a0, a1, 1);
  dump("_mm_shrdi_epi16", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shrdi_epi32(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shrdi_epi32(a0, a1, 1);
  dump("_mm_shrdi_epi32", &r, sizeof r);
}
__attribute__((target("avx512vl,avx512vbmi2"))) static void t__mm_shrdi_epi64(void) {
  __m128i a0; take(&a0, sizeof a0);
  __m128i a1; take(&a1, sizeof a1);
  __m128i r = _mm_shrdi_epi64(a0, a1, 1);
  dump("_mm_shrdi_epi64", &r, sizeof r);
}
int main(int argc, char **argv) {
  (void)argv;
  unsigned s = (unsigned)argc * 2463534242u;
  for (unsigned i = 0; i < sizeof pool; i++) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    pool[i] = (unsigned char)(s >> 7);
  }
  if (!(__builtin_cpu_supports("avx512bw") && __builtin_cpu_supports("avx512dq") && __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vbmi2") && __builtin_cpu_supports("avx512vl"))) {
    printf("no avx512\n");
    return 0;
  }
  t__mm256_alignr_epi32();
  t__mm256_alignr_epi64();
  t__mm256_mask_alignr_epi32();
  t__mm256_mask_alignr_epi64();
  t__mm256_mask_extractf32x4_ps();
  t__mm256_mask_extractf64x2_pd();
  t__mm256_mask_extracti32x4_epi32();
  t__mm256_mask_extracti64x2_epi64();
  t__mm256_mask_shldi_epi16();
  t__mm256_mask_shldi_epi32();
  t__mm256_mask_shldi_epi64();
  t__mm256_mask_shrdi_epi16();
  t__mm256_mask_shrdi_epi32();
  t__mm256_mask_shrdi_epi64();
  t__mm256_mask_shuffle_f32x4();
  t__mm256_mask_shuffle_f64x2();
  t__mm256_mask_shuffle_i32x4();
  t__mm256_mask_shuffle_i64x2();
  t__mm256_mask_ternarylogic_epi32();
  t__mm256_mask_ternarylogic_epi64();
  t__mm256_maskz_alignr_epi32();
  t__mm256_maskz_alignr_epi64();
  t__mm256_maskz_extractf32x4_ps();
  t__mm256_maskz_extractf64x2_pd();
  t__mm256_maskz_extracti32x4_epi32();
  t__mm256_maskz_extracti64x2_epi64();
  t__mm256_maskz_shldi_epi16();
  t__mm256_maskz_shldi_epi32();
  t__mm256_maskz_shldi_epi64();
  t__mm256_maskz_shrdi_epi16();
  t__mm256_maskz_shrdi_epi32();
  t__mm256_maskz_shrdi_epi64();
  t__mm256_maskz_shuffle_f32x4();
  t__mm256_maskz_shuffle_f64x2();
  t__mm256_maskz_shuffle_i32x4();
  t__mm256_maskz_shuffle_i64x2();
  t__mm256_maskz_ternarylogic_epi32();
  t__mm256_maskz_ternarylogic_epi64();
  t__mm256_shldi_epi16();
  t__mm256_shldi_epi32();
  t__mm256_shldi_epi64();
  t__mm256_shrdi_epi16();
  t__mm256_shrdi_epi32();
  t__mm256_shrdi_epi64();
  t__mm256_shuffle_f32x4();
  t__mm256_shuffle_f64x2();
  t__mm256_shuffle_i32x4();
  t__mm256_shuffle_i64x2();
  t__mm512_alignr_epi32();
  t__mm512_alignr_epi64();
  t__mm512_cvt_roundepi32_ps();
  t__mm512_cvt_roundepi64_pd();
  t__mm512_cvt_roundepu32_ps();
  t__mm512_cvt_roundepu64_pd();
  t__mm512_mask_alignr_epi32();
  t__mm512_mask_alignr_epi64();
  t__mm512_mask_cvt_roundepi32_ps();
  t__mm512_mask_cvt_roundepi64_pd();
  t__mm512_mask_cvt_roundepu32_ps();
  t__mm512_mask_cvt_roundepu64_pd();
  t__mm512_mask_extractf32x4_ps();
  t__mm512_mask_extractf32x8_ps();
  t__mm512_mask_extractf64x2_pd();
  t__mm512_mask_extractf64x4_pd();
  t__mm512_mask_extracti32x4_epi32();
  t__mm512_mask_extracti32x8_epi32();
  t__mm512_mask_extracti64x2_epi64();
  t__mm512_mask_extracti64x4_epi64();
  t__mm512_mask_shldi_epi16();
  t__mm512_mask_shldi_epi32();
  t__mm512_mask_shldi_epi64();
  t__mm512_mask_shrdi_epi16();
  t__mm512_mask_shrdi_epi32();
  t__mm512_mask_shrdi_epi64();
  t__mm512_mask_shuffle_f32x4();
  t__mm512_mask_shuffle_f64x2();
  t__mm512_mask_shuffle_i32x4();
  t__mm512_mask_shuffle_i64x2();
  t__mm512_mask_sqrt_round_pd();
  t__mm512_mask_sqrt_round_ps();
  t__mm512_mask_ternarylogic_epi32();
  t__mm512_mask_ternarylogic_epi64();
  t__mm512_maskz_alignr_epi32();
  t__mm512_maskz_alignr_epi64();
  t__mm512_maskz_cvt_roundepi32_ps();
  t__mm512_maskz_cvt_roundepi64_pd();
  t__mm512_maskz_cvt_roundepu32_ps();
  t__mm512_maskz_cvt_roundepu64_pd();
  t__mm512_maskz_extractf32x4_ps();
  t__mm512_maskz_extractf32x8_ps();
  t__mm512_maskz_extractf64x2_pd();
  t__mm512_maskz_extractf64x4_pd();
  t__mm512_maskz_extracti32x4_epi32();
  t__mm512_maskz_extracti32x8_epi32();
  t__mm512_maskz_extracti64x2_epi64();
  t__mm512_maskz_extracti64x4_epi64();
  t__mm512_maskz_shldi_epi16();
  t__mm512_maskz_shldi_epi32();
  t__mm512_maskz_shldi_epi64();
  t__mm512_maskz_shrdi_epi16();
  t__mm512_maskz_shrdi_epi32();
  t__mm512_maskz_shrdi_epi64();
  t__mm512_maskz_shuffle_f32x4();
  t__mm512_maskz_shuffle_f64x2();
  t__mm512_maskz_shuffle_i32x4();
  t__mm512_maskz_shuffle_i64x2();
  t__mm512_maskz_sqrt_round_pd();
  t__mm512_maskz_sqrt_round_ps();
  t__mm512_maskz_ternarylogic_epi32();
  t__mm512_maskz_ternarylogic_epi64();
  t__mm512_shldi_epi16();
  t__mm512_shldi_epi32();
  t__mm512_shldi_epi64();
  t__mm512_shrdi_epi16();
  t__mm512_shrdi_epi32();
  t__mm512_shrdi_epi64();
  t__mm512_shuffle_f32x4();
  t__mm512_shuffle_f64x2();
  t__mm512_shuffle_i32x4();
  t__mm512_shuffle_i64x2();
  t__mm512_sqrt_round_pd();
  t__mm512_sqrt_round_ps();
  t__mm_alignr_epi32();
  t__mm_alignr_epi64();
  t__mm_mask_alignr_epi32();
  t__mm_mask_alignr_epi64();
  t__mm_mask_cvtph_ps();
  t__mm_mask_shldi_epi16();
  t__mm_mask_shldi_epi32();
  t__mm_mask_shldi_epi64();
  t__mm_mask_shrdi_epi16();
  t__mm_mask_shrdi_epi32();
  t__mm_mask_shrdi_epi64();
  t__mm_mask_ternarylogic_epi32();
  t__mm_mask_ternarylogic_epi64();
  t__mm_maskz_alignr_epi32();
  t__mm_maskz_alignr_epi64();
  t__mm_maskz_cvtph_ps();
  t__mm_maskz_shldi_epi16();
  t__mm_maskz_shldi_epi32();
  t__mm_maskz_shldi_epi64();
  t__mm_maskz_shrdi_epi16();
  t__mm_maskz_shrdi_epi32();
  t__mm_maskz_shrdi_epi64();
  t__mm_maskz_ternarylogic_epi32();
  t__mm_maskz_ternarylogic_epi64();
  t__mm_shldi_epi16();
  t__mm_shldi_epi32();
  t__mm_shldi_epi64();
  t__mm_shrdi_epi16();
  t__mm_shrdi_epi32();
  t__mm_shrdi_epi64();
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
// CHECK-NEXT: static mut pool: __SlateAlign16<[u8; 8192]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut cursor: u32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn take(p: *mut (), n: u32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         cursor = cursor.wrapping_mul(1103515245).wrapping_add(12345) % 4096;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(pool.0) as *mut u8).add(cursor as usize)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             p as *mut u8,
// CHECK-NEXT:             n as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const i8, p: *const (), n: u32) {
// CHECK-NEXT:     let b: *const u8 = p as *const u8;
// CHECK-NEXT:     let mut h: u32 = 2166136261;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         h = (h ^ unsafe { *b.add(i as usize) as u32 }).wrapping_mul(16777619);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x\n".as_ptr(), name, h) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_extractf32x4_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_extractf32x4_ps::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_extractf32x4_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq,avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_extractf64x2_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_extractf64x2_pd::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_extractf64x2_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_extracti32x4_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_extracti32x4_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_extracti32x4_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq,avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_extracti64x2_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_extracti64x2_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_extracti64x2_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_mask_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_mask_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_alignr_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_alignr_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_extractf32x4_ps() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_extractf32x4_ps::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_extractf32x4_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq,avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_extractf64x2_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_extractf64x2_pd::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_extractf64x2_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_extracti32x4_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_extracti32x4_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_extracti32x4_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq,avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_extracti64x2_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_extracti64x2_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_extracti64x2_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shldi_epi16() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shldi_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shldi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_maskz_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 32u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_maskz_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shldi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shldi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shldi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shrdi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shrdi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm256_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm256_shrdi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm256_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm256_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_cvt_roundepi32_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvt_roundepi32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_cvt_roundepi32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_cvt_roundepi64_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvt_roundepi64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_cvt_roundepi64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_cvt_roundepu32_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvt_roundepu32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_cvt_roundepu32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_cvt_roundepu64_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_cvt_roundepu64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_cvt_roundepu64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_cvt_roundepi32_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvt_roundepi32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_cvt_roundepi32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_cvt_roundepi64_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvt_roundepi64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_cvt_roundepi64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_cvt_roundepu32_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvt_roundepu32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_cvt_roundepu32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_cvt_roundepu64_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_cvt_roundepu64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_cvt_roundepu64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extractf32x4_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extractf32x4_ps::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extractf32x4_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extractf32x8_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extractf32x8_ps::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extractf32x8_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extractf64x2_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extractf64x2_pd::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extractf64x2_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extractf64x4_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extractf64x4_pd::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extractf64x4_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extracti32x4_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extracti32x4_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extracti32x4_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extracti32x8_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extracti32x8_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extracti32x8_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extracti64x2_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extracti64x2_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extracti64x2_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_extracti64x4_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_extracti64x4_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_extracti64x4_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_sqrt_round_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_sqrt_round_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_sqrt_round_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_sqrt_round_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_sqrt_round_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_sqrt_round_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_mask_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_mask_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_alignr_epi32() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_alignr_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_cvt_roundepi32_ps() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_cvt_roundepi32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_cvt_roundepi32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_cvt_roundepi64_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_cvt_roundepi64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_cvt_roundepi64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_cvt_roundepu32_ps() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_cvt_roundepu32_ps::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_cvt_roundepu32_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_cvt_roundepu64_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_cvt_roundepu64_pd::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_cvt_roundepu64_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extractf32x4_ps() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extractf32x4_ps::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extractf32x4_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extractf32x8_ps() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extractf32x8_ps::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extractf32x8_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extractf64x2_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extractf64x2_pd::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extractf64x2_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extractf64x4_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extractf64x4_pd::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extractf64x4_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extracti32x4_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extracti32x4_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extracti32x4_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extracti32x8_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extracti32x8_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extracti32x8_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extracti64x2_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extracti64x2_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extracti64x2_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_extracti64x4_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_extracti64x4_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_extracti64x4_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         32u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shldi_epi16() {
// CHECK-NEXT:     let mut a0: u32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u32>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shldi_epi32() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shldi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: u32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u32>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_sqrt_round_pd() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_sqrt_round_pd::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_sqrt_round_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_sqrt_round_ps() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_sqrt_round_ps::<{ 4i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_sqrt_round_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: u16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u16>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_maskz_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 64u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_maskz_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shldi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shldi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shldi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shrdi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shrdi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm512_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm512_shrdi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_shuffle_f32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shuffle_f32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_shuffle_f32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_shuffle_f64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shuffle_f64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_shuffle_f64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_shuffle_i32x4() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shuffle_i32x4::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_shuffle_i32x4".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_shuffle_i64x2() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_shuffle_i64x2::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_shuffle_i64x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_sqrt_round_pd() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_sqrt_round_pd::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_sqrt_round_pd".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: unsafe fn t__mm512_sqrt_round_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_sqrt_round_ps::<{ 4i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm512_sqrt_round_ps".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         64u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_alignr_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_alignr_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_mask_alignr_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_mask_alignr_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_mask_cvtph_ps() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_cvtph_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_mask_cvtph_ps".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_mask_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_mask_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_mask_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_mask_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_maskz_alignr_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_alignr_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_alignr_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_maskz_alignr_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_alignr_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_alignr_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_maskz_cvtph_ps() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_cvtph_ps(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_maskz_cvtph_ps".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shldi_epi16() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shldi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shldi_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shldi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shldi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shldi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw,avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shrdi_epi16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shrdi_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_maskz_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_shrdi_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_maskz_ternarylogic_epi32() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_ternarylogic_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_ternarylogic_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: unsafe fn t__mm_maskz_ternarylogic_epi64() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut a3: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a3) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_ternarylogic_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a3,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"_mm_maskz_ternarylogic_epi64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shldi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shldi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shldi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shldi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shldi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shldi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shldi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shldi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shldi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shrdi_epi16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shrdi_epi16::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shrdi_epi16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shrdi_epi32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shrdi_epi32::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shrdi_epi32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: unsafe fn t__mm_shrdi_epi64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_shrdi_epi64::<{ 1i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"_mm_shrdi_epi64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut s: u32 = (argc as u32).wrapping_mul(2463534242);
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64) < (core::mem::size_of::<[u8; 8192]>() as u64) {
// CHECK-NEXT:         s ^= s << 13i32;
// CHECK-NEXT:         s ^= s >> 17i32;
// CHECK-NEXT:         s ^= s << 5i32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             pool.0[i as usize] = (s >> 7i32) as u8;
// CHECK-NEXT:         }
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     if !(std::arch::is_x86_feature_detected!("avx512bw")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512dq")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vbmi2")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl")) {
// CHECK-NEXT:         println!("no avx512");
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { t__mm256_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_mask_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_mask_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_mask_extractf32x4_ps() };
// CHECK-NEXT:     unsafe { t__mm256_mask_extractf64x2_pd() };
// CHECK-NEXT:     unsafe { t__mm256_mask_extracti32x4_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_mask_extracti64x2_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm256_mask_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm256_mask_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_mask_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_extractf32x4_ps() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_extractf64x2_pd() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_extracti32x4_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_extracti64x2_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_maskz_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm256_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm256_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm256_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm256_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm256_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm256_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm512_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_cvt_roundepi32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_cvt_roundepi64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_cvt_roundepu32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_cvt_roundepu64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_mask_cvt_roundepi32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_mask_cvt_roundepi64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_cvt_roundepu32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_mask_cvt_roundepu64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extractf32x4_ps() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extractf32x8_ps() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extractf64x2_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extractf64x4_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extracti32x4_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extracti32x8_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extracti64x2_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_mask_extracti64x4_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm512_mask_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm512_mask_sqrt_round_pd() };
// CHECK-NEXT:     unsafe { t__mm512_mask_sqrt_round_ps() };
// CHECK-NEXT:     unsafe { t__mm512_mask_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_mask_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_cvt_roundepi32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_cvt_roundepi64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_cvt_roundepu32_ps() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_cvt_roundepu64_pd() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extractf32x4_ps() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extractf32x8_ps() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extractf64x2_pd() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extractf64x4_pd() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extracti32x4_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extracti32x8_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extracti64x2_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_extracti64x4_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_sqrt_round_pd() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_sqrt_round_ps() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_maskz_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm512_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm512_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm512_shuffle_f32x4() };
// CHECK-NEXT:     unsafe { t__mm512_shuffle_f64x2() };
// CHECK-NEXT:     unsafe { t__mm512_shuffle_i32x4() };
// CHECK-NEXT:     unsafe { t__mm512_shuffle_i64x2() };
// CHECK-NEXT:     unsafe { t__mm512_sqrt_round_pd() };
// CHECK-NEXT:     unsafe { t__mm512_sqrt_round_ps() };
// CHECK-NEXT:     unsafe { t__mm_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm_mask_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm_mask_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm_mask_cvtph_ps() };
// CHECK-NEXT:     unsafe { t__mm_mask_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_mask_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_mask_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm_mask_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_mask_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_mask_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm_mask_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm_mask_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm_maskz_alignr_epi32() };
// CHECK-NEXT:     unsafe { t__mm_maskz_alignr_epi64() };
// CHECK-NEXT:     unsafe { t__mm_maskz_cvtph_ps() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_maskz_shrdi_epi64() };
// CHECK-NEXT:     unsafe { t__mm_maskz_ternarylogic_epi32() };
// CHECK-NEXT:     unsafe { t__mm_maskz_ternarylogic_epi64() };
// CHECK-NEXT:     unsafe { t__mm_shldi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_shldi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_shldi_epi64() };
// CHECK-NEXT:     unsafe { t__mm_shrdi_epi16() };
// CHECK-NEXT:     unsafe { t__mm_shrdi_epi32() };
// CHECK-NEXT:     unsafe { t__mm_shrdi_epi64() };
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
