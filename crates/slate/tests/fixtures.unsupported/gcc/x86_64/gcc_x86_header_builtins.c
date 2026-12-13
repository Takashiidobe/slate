#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx2"), noinline)) static void avx2_ops(int seed) {
  double  d[4];
  __m256d a = _mm256_set1_pd(seed * 1.5);
  __m256d b = _mm256_setr_pd(1.0, -2.0, 3.0, -4.0);
  _mm256_storeu_pd(d, _mm256_and_pd(a, b));
  printf("and_pd %.1f %.1f\n", d[0], d[3]);
  _mm256_storeu_pd(d, _mm256_round_pd(_mm256_mul_pd(a, b), _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC));
  printf("round_pd %.1f %.1f\n", d[1], d[2]);
}

__attribute__((target("avx512f,avx512vl,avx512vnni"), noinline)) static void avx512_ops(unsigned mask, int seed) {
  int     out[16];
  double  dd[8];
  __m512i a = _mm512_set1_epi32(seed * 3);
  __m512i b = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  _mm512_storeu_si512(out, _mm512_mullo_epi32(a, b));
  printf("mullo %d %d\n", out[1], out[15]);
  _mm512_storeu_si512(out, _mm512_mask_add_epi32(a, (__mmask16)mask, a, b));
  printf("mask_add %d %d\n", out[0], out[2]);
  _mm512_storeu_pd(dd, _mm512_mask_add_pd(_mm512_set1_pd(-1.0), (__mmask8)mask, _mm512_set1_pd(seed), _mm512_set1_pd(0.5)));
  printf("add_pd %.1f %.1f\n", dd[0], dd[1]);
  printf("test_mask %04x\n", _mm512_test_epi32_mask(a, b));
  printf("cmp_mask %04x\n", _mm512_cmp_epi32_mask(a, b, _MM_CMPINT_LT));
  __m256i acc = _mm256_dpbusd_epi32(_mm256_set1_epi32(1), _mm256_set1_epi8(2), _mm256_set1_epi8((char)seed));
  printf("dpbusd %d\n", _mm256_extract_epi32(acc, 0));
}

int main(int argc, char **argv) {
  (void)argv;
  avx2_ops(argc);
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl") && __builtin_cpu_supports("avx512vnni"))
    avx512_ops(0x5555u * (unsigned)argc, argc);
  else
    printf("skip avx512\n");
  return 0;
}
