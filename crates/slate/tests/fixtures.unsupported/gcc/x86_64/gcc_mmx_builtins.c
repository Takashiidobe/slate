#include <mmintrin.h>
#include <tmmintrin.h>
#include <stdio.h>
#include <string.h>

static void print_m64(const char *name, __m64 v) {
  unsigned char b[8];
  memcpy(b, &v, 8);
  printf("%s", name);
  for (int i = 0; i < 8; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((target("ssse3"), noinline)) static void mmx_ops(int seed) {
  __m64 a = _mm_set_pi16((short)(300 * seed), (short)(-200 * seed), 100, -50);
  __m64 b = _mm_set_pi16(10, 20, 30, (short)(40 * seed));
  print_m64("packs", _mm_packs_pi16(a, b));
  print_m64("slli", _mm_slli_pi16(a, 3));
  print_m64("add", _mm_add_pi32(a, b));
  print_m64("abs", _mm_abs_pi8(_mm_set1_pi8((char)(-5 * seed))));
  print_m64("shuffle", _mm_shuffle_pi8(a, _mm_set_pi8(0, 1, 2, 3, 4, 5, 6, 7)));
  _mm_empty();
}

int main(int argc, char **argv) {
  (void)argv;
  mmx_ops(argc);
  return 0;
}
