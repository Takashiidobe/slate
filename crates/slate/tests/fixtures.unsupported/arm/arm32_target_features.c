/* { dg-options "-march=armv8-a" } */
#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[16];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((target("dotprod"), noinline)) static void dot(const unsigned char *p) {
  uint32x4_t r = vdotq_u32(vdupq_n_u32(1), vld1q_u8(p), vld1q_u8(p + 16));
  dump("vdotq_u32", &r, 16);
}

__attribute__((target("v8.1a"), noinline)) static void rdm(const unsigned char *p) {
  int16x8_t a = vreinterpretq_s16_u8(vld1q_u8(p)), b = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  int16x8_t r = vqrdmlahq_s16(a, b, a);
  dump("vqrdmlahq_s16", &r, 16);
}

__attribute__((target("fullfp16"), noinline)) static void half(const float *f) {
  static const unsigned short bits[8] = {0x3c00, 0x4000, 0xbc00, 0x3800, 0x4200, 0x3400, 0xc000, 0x4400};
  float16x4_t a = vreinterpret_f16_u16(vld1_u16(bits)), b = vreinterpret_f16_u16(vld1_u16(bits + 4 * (f[0] != 99.0f)));
  float16x4_t r = vadd_f16(a, b);
  dump("vadd_f16", &r, 8);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 29 * argc + 3);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 2) * argc) * 0.5f;
  dot(p);
  rdm(p);
  half(f);
  return 0;
}
