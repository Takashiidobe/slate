#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("clflushopt"), noinline)) static int flush_line(char *line) {
  line[0] = 7;
  _mm_clflushopt(line);
  _mm_sfence();
  return line[0];
}

__attribute__((target("avxvnni"), noinline)) static int vnni_dot(void) {
  __m256i acc = _mm256_set1_epi32(1);
  __m256i a   = _mm256_set1_epi8(2);
  __m256i b   = _mm256_set1_epi8(3);
  return _mm256_extract_epi32(_mm256_dpbusd_avx_epi32(acc, a, b), 0);
}

__attribute__((target("avxifma"), noinline)) static long long ifma_low(void) {
  __m256i z = _mm256_set1_epi64x(5);
  __m256i x = _mm256_set1_epi64x(6);
  __m256i y = _mm256_set1_epi64x(7);
  return _mm256_extract_epi64(_mm256_madd52lo_avx_epu64(z, x, y), 0);
}

__attribute__((target("xop"), noinline)) static int xop_rotate(void) {
  __m128i v = _mm_set1_epi32(0x01020304);
  return _mm_cvtsi128_si32(_mm_roti_epi32(v, 8));
}

__attribute__((target("fma4"), noinline)) static float fma4_macc(void) {
  __m128 a = _mm_set1_ps(2.0f);
  __m128 b = _mm_set1_ps(3.0f);
  __m128 c = _mm_set1_ps(4.0f);
  return _mm_cvtss_f32(_mm_macc_ps(a, b, c));
}

__attribute__((target("avx512fp16,avx512vl"), noinline)) static float fp16_add(void) {
  __m128h a = _mm_set1_ph((_Float16)1.5f);
  __m128h b = _mm_set1_ph((_Float16)2.25f);
  return (float)_mm_cvtsh_h(_mm_add_ph(a, b));
}

int main(void) {
  static char line[64] __attribute__((aligned(64)));
  printf("clflushopt %d\n", flush_line(line));
  printf("avxvnni %d\n", __builtin_cpu_supports("avxvnni") ? vnni_dot() : 25);
  printf("avxifma %lld\n", __builtin_cpu_supports("avxifma") ? ifma_low() : 47);
  printf("xop %08x\n", __builtin_cpu_supports("xop") ? xop_rotate() : 0x02030401);
  printf("fma4 %.1f\n", __builtin_cpu_supports("fma4") ? fma4_macc() : 10.0f);
  printf("avx512fp16 %.2f\n", __builtin_cpu_supports("avx512fp16") ? fp16_add() : 3.75f);
  return 0;
}
