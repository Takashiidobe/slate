/* { dg-options "-march=armv8.2-a+fp16" } */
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

__attribute__((target("fp16fml"), noinline)) static void ops(const float *f) {
  float16x8_t a = vcvt_high_f16_f32(vcvt_f16_f32(vld1q_f32(f)), vld1q_f32(f + 4));
  float16x8_t b = vcvt_high_f16_f32(vcvt_f16_f32(vld1q_f32(f + 8)), vld1q_f32(f + 12));
  float16x8_t r;
  r = vabdq_f16(a, b);                  dump("vabdq_f16", &r, 16);
  uint16x8_t m = vcgezq_f16(a);         dump("vcgezq_f16", &m, 16);
  m = vcageq_f16(a, b);                 dump("vcageq_f16", &m, 16);
  int16x8_t i = vcvtq_s16_f16(a);       dump("vcvtq_s16_f16", &i, 16);
  r = vcvtq_f16_s16(i);                 dump("vcvtq_f16_s16", &r, 16);
  i = vcvtnq_s16_f16(b);                dump("vcvtnq_s16_f16", &i, 16);
  r = vrecpeq_f16(b);                   dump("vrecpeq_f16", &r, 16);
  r = vmulxq_f16(a, b);                 dump("vmulxq_f16", &r, 16);
  float16x4_t p = vpadd_f16(vget_low_f16(a), vget_high_f16(b)); dump("vpadd_f16", &p, 8);
  float16x8x2_t z = vzipq_f16(a, b);    dump("vzipq_f16", &z.val[0], 16);
  r = vfmaq_laneq_f16(a, b, a, 3);      dump("vfmaq_laneq_f16", &r, 16);
  float32x4_t w = vfmlalq_low_f16(vld1q_f32(f), a, b); dump("vfmlalq_low_f16", &w, 16);
  w = vfmlslq_high_f16(vld1q_f32(f + 4), a, b); dump("vfmlslq_high_f16", &w, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  float f[16];
  for (int i = 0; i < 16; i++)
    f[i] = (float)((i - 7) * argc) * 0.625f;
  ops(f);
  return 0;
}
