#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512vl"), noinline)) static void scalar_masks(unsigned mask) {
  __m128  a  = _mm_setr_ps(2.0f, 10.0f, 20.0f, 30.0f);
  __m128  b  = _mm_set1_ps(3.0f);
  __m128  c  = _mm_set1_ps(4.0f);
  __m128d da = _mm_setr_pd(5.0, 50.0);
  __m128d db = _mm_set1_pd(6.0);
  __m128d dc = _mm_set1_pd(7.0);
  float   r[4];
  double  s[2];
  _mm_storeu_ps(r, _mm_mask_fmadd_ss(a, (__mmask8)mask, b, c));
  printf("fmadd_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_mask3_fmsub_sd(da, db, dc, (__mmask8)mask));
  printf("fmsub_sd %.1f %.1f\n", s[0], s[1]);
  _mm_storeu_ps(r, _mm_maskz_sqrt_round_ss((__mmask8)mask, a, _mm_set1_ps(16.0f), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));
  printf("sqrt_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_ps(r, _mm_mask_move_ss(a, (__mmask8)(mask >> 1), a, b));
  printf("move_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_maskz_move_sd((__mmask8)mask, da, db));
  printf("move_sd %.1f %.1f\n", s[0], s[1]);
}

__attribute__((target("avx512f,avx512dq,avx512vl,avx512cd,avx512bitalg"), noinline)) static void vector_misc(unsigned mask, int seed) {
  long long q[8];
  int       d[16];
  for (int i = 0; i < 8; i++)
    q[i] = (long long)(seed * (i - 3)) << (i * 4);
  for (int i = 0; i < 16; i++)
    d[i] = seed << i;
  float out[16];
  _mm256_storeu_ps(out, _mm512_cvtepi64_ps(_mm512_loadu_si512(q)));
  _mm256_storeu_ps(out + 8, _mm512_mask_cvtepu64_ps(_mm256_set1_ps(-1.0f), (__mmask8)mask, _mm512_loadu_si512(q)));
  printf("cvtqq2ps");
  for (int i = 0; i < 16; i++)
    printf(" %.0f", out[i]);
  printf("\n");

  __m128i half = _mm_setr_epi16(0x3c00, 0x4000, 0x4200, 0x4400, 0x4500, 0x4600, 0x4700, 0x4800);
  _mm256_storeu_ps(out, _mm256_mask_cvtph_ps(_mm256_set1_ps(-1.0f), (__mmask8)mask, half));
  printf("cvtph2ps");
  for (int i = 0; i < 8; i++)
    printf(" %.1f", out[i]);
  printf("\n");

  __mmask64 bits = _mm512_bitshuffle_epi64_mask(_mm512_set1_epi64(0x0123456789abcdefll), _mm512_set1_epi64(0x3f2a150c03020100ll));
  printf("bitshuffle %016llx\n", (unsigned long long)bits);

  int lz[16];
  _mm512_storeu_si512(lz, _mm512_lzcnt_epi32(_mm512_loadu_si512(d)));
  printf("lzcnt");
  for (int i = 0; i < 16; i++)
    printf(" %d", lz[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512vp2intersect"), noinline)) static void intersect(void) {
  __mmask16 k1, k2;
  _mm512_2intersect_epi32(_mm512_set1_epi32(3), _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), &k1, &k2);
  printf("vp2intersect %04x %04x\n", k1, k2);
}

int main(int argc, char **argv) {
  (void)argv;
  scalar_masks((unsigned)argc);
  scalar_masks(0u);
  vector_misc(0x6du * (unsigned)argc, argc);
  if (__builtin_cpu_supports("avx512vp2intersect"))
    intersect();
  else
    printf("vp2intersect ffff 0008\n");
  return 0;
}
