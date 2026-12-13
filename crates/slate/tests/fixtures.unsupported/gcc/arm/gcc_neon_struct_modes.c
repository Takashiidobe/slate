#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[32];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p) {
  uint8x8x2_t  pair = vld2_u8(p);              dump("vld2_u8", &pair, 16);
  uint8x16x2_t wide = vld2q_u8(p);             dump("vld2q_u8", &wide, 32);
  uint8x8_t    t = vtbl2_u8(pair, vand_u8(vld1_u8(p + 16), vdup_n_u8(15))); dump("vtbl2_u8", &t, 8);
  unsigned char out[32];
  vst2_u8(out, pair);                          dump("vst2_u8", out, 16);
}

#pragma GCC push_options
#pragma GCC target("fpu=crypto-neon-fp-armv8")
__attribute__((noinline)) static void poly128(unsigned seed) {
  poly128_t  r = vmull_p64((poly64_t)seed, (poly64_t)0x87);
  poly8x16_t b = vreinterpretq_p8_p128(r);
  dump("vmull_p64", &b, 16);
}
#pragma GCC pop_options

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  ops(p);
  poly128(0x1234u * (unsigned)argc);
  return 0;
}
