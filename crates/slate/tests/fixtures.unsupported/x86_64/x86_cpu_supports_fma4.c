#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("fma4"), noinline)) static float fma4_macc(void) {
  __m128 a = _mm_set1_ps(2.0f);
  __m128 b = _mm_set1_ps(3.0f);
  __m128 c = _mm_set1_ps(4.0f);
  return _mm_cvtss_f32(_mm_macc_ps(a, b, c));
}

int main(void) {
  printf("fma4 %.1f\n", __builtin_cpu_supports("fma4") ? fma4_macc() : 10.0f);
  return 0;
}
