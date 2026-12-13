#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("xop"), noinline)) static int xop_rotate(void) {
  __m128i v = _mm_set1_epi32(0x01020304);
  return _mm_cvtsi128_si32(_mm_roti_epi32(v, 8));
}

__attribute__((target("xop"), noinline)) static int xop_compare(void) {
  __m128i a = _mm_set_epi16(1, 2, 3, 4, 5, 6, 7, -8);
  __m128i b = _mm_set1_epi16(4);
  return _mm_movemask_epi8(_mm_comlt_epu16(a, b)) ^ _mm_movemask_epi8(_mm_com_epi32(a, b, 0));
}

int main(void) {
  int xop = __builtin_cpu_supports("xop");
  printf("rotate %08x\n", xop ? xop_rotate() : 0x02030401);
  printf("compare %04x\n", xop ? xop_compare() : 0x0300);
  return 0;
}
