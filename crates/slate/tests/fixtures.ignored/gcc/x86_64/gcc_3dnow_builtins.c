#include <mm3dnow.h>
#include <stdio.h>
#include <string.h>

__attribute__((target("3dnow"), noinline)) static void ops(int seed) {
  __m64 a = _mm_set_pi32(0x40000000, 0x3f800000 + seed);
  __m64 b = _m_pfadd(a, _m_pfmul(a, a));
  float f[2];
  memcpy(f, &b, 8);
  _m_femms();
  printf("%g %g\n", f[0], f[1]);
}

int main(int argc, char **argv) {
  (void)argv;
  ops(argc);
  return 0;
}
