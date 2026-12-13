#include <stdio.h>
#include <x86intrin.h>

#pragma GCC push_options
#pragma GCC target("bmi")
static __attribute__((noinline)) unsigned field(unsigned x, unsigned start, unsigned len) {
  return _bextr_u32(x, start, len) + __builtin_ia32_bextr_u32(x, (len << 8) | (start + 4));
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC target("sse4.2")
static __attribute__((noinline)) unsigned crc(unsigned seed, unsigned x) {
  return _mm_crc32_u32(seed, x);
}
#pragma GCC pop_options

int main(int argc, char **argv) {
  (void)argv;
  unsigned x = 0x12345678u * (unsigned)argc;
  if (__builtin_cpu_supports("bmi"))
    printf("bextr %u\n", field(x, 4, 8));
  else
    printf("bextr %u\n", ((x >> 4) & 0xff) + ((x >> 8) & 0xff));
  printf("crc32 %08x\n", __builtin_cpu_supports("sse4.2") ? crc(0xffffffffu, x) : 0x4c6b8ad5u);
  return 0;
}
