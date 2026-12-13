#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512fp16,avx512vl"), noinline)) static void fp16_ops(unsigned mask, int seed) {
  _Float16 in[32];
  for (int i = 0; i < 32; i++)
    in[i] = (_Float16)(seed * (i + 1)) / (_Float16)4;
  __m512h v = _mm512_loadu_ph(in);
  printf("reduce_add %.2f\n", (float)_mm512_reduce_add_ph(v));
  printf("reduce_max %.2f\n", (float)_mm512_reduce_max_ph(v));
  printf("reduce_min %.2f\n", (float)_mm512_reduce_min_ph(v));

  _Float16 out[32];
  _mm512_storeu_ph(out, _mm512_mask_blend_ph((__mmask32)mask, v, _mm512_set1_ph((_Float16)-1)));
  printf("blend %.2f %.2f %.2f\n", (float)out[0], (float)out[1], (float)out[31]);
  _mm512_storeu_ph(out, _mm512_mask_fmadd_ph(v, (__mmask32)mask, v, _mm512_set1_ph((_Float16)2)));
  printf("fmadd %.2f %.2f\n", (float)out[0], (float)out[1]);

  _mm256_storeu_ph(out, _mm512_cvtepi32_ph(_mm512_set1_epi32(seed * 7)));
  printf("cvtdq2ph %.1f\n", (float)out[0]);
  __m128h c = _mm_fmadd_pch(_mm_set1_ph((_Float16)1), _mm_set1_ph((_Float16)2), _mm_set1_ph((_Float16)3));
  _mm_storeu_ph(out, c);
  printf("fmaddc %.1f %.1f\n", (float)out[0], (float)out[1]);
}

int main(int argc, char **argv) {
  (void)argv;
  if (__builtin_cpu_supports("avx512fp16"))
    fp16_ops(0x55555555u * (unsigned)argc, argc);
  else
    printf("skip avx512fp16\n");
  return 0;
}
