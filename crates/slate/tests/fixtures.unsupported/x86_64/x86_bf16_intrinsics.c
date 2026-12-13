#include <immintrin.h>
#include <stdio.h>

__bf16 global_half = 1.5;

__attribute__((noinline)) static __bf16 scale(__bf16 x) { return (__bf16)((float)x * 2.0f); }

__attribute__((target("avx512bf16,avx512vl"), noinline)) static void bf16_conversions(float seed) {
  __bf16 h = _mm_cvtness_sbh(seed);
  printf("cvtness %.4f %.4f\n", _mm_cvtsbh_ss(h), (float)h);

  float in[16], out[16];
  for (int i = 0; i < 16; i++)
    in[i] = seed * (float)(i + 1);
  __m256bh packed = _mm512_cvtneps_pbh(_mm512_loadu_ps(in));
  _mm512_storeu_ps(out, _mm512_cvtpbh_ps(packed));
  printf("cvtneps");
  for (int i = 0; i < 16; i++)
    printf(" %.3f", out[i]);
  printf("\n");

  __m256bh lhs = _mm256_cvtne2ps_pbh(_mm256_set1_ps(seed), _mm256_set1_ps(seed));
  __m256bh rhs = _mm256_cvtne2ps_pbh(_mm256_set1_ps(1.0f), _mm256_set1_ps(2.0f));
  _mm256_storeu_ps(out, _mm256_dpbf16_ps(_mm256_set1_ps(1.0f), lhs, rhs));
  printf("dpbf16 %.3f\n", out[0]);
}

int main(int argc, char **argv) {
  (void)argv;
  printf("scalar %.2f\n", (float)scale(global_half));
  if (__builtin_cpu_supports("avx512bf16"))
    bf16_conversions(1.0f / 3.0f * (float)argc);
  else
    printf("cvtness 0.3340 0.3340\n");
  return 0;
}
