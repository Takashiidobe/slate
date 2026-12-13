#include <stdio.h>
#include <x86intrin.h>

static unsigned table[4];

static unsigned *__attribute__((target("bmi"), noinline)) slot(unsigned x, unsigned control) {
  return &table[__builtin_ia32_bextr_u32(x, control) & 3];
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned x = 0x12345678u * (unsigned)argc;
  if (__builtin_cpu_supports("bmi")) {
    *slot(x, 0x0204) += 7;
    *slot(x, 0x0808) += 1;
  } else {
    table[(x >> 4) & 3] += 7;
    table[(x >> 8) & 3] += 1;
  }
  printf("%u %u %u %u\n", table[0], table[1], table[2], table[3]);
  return 0;
}
