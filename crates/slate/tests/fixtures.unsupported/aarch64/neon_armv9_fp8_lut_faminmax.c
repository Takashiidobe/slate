/* { dg-options "-march=armv9.5-a" } */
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

__attribute__((target("fp8,fp8dot4,faminmax,lut"), noinline)) static void ops(const float *f, const unsigned char *p) {
  float32x4_t a = vld1q_f32(f), b = vld1q_f32(f + 4);
  float32x4_t r = vamaxq_f32(a, b);           dump("vamaxq_f32", &r, 16);
  r = vaminq_f32(a, b);                       dump("vaminq_f32", &r, 16);
  r = vscaleq_f32(a, vdupq_n_s32(2));         dump("vscaleq_f32", &r, 16);
  uint8x16_t t = vld1q_u8(p);
  uint8x16_t l = vluti2q_lane_u8(t, vld1_u8(p + 16), 1); dump("vluti2q_lane_u8", &l, 16);
  l = vluti4q_lane_u8(t, vld1_u8(p + 16), 0);  dump("vluti4q_lane_u8", &l, 16);
  fpm_t        fpm = __arm_fpm_init();
  mfloat8x16_t m = vcvt_high_mf8_f32_fpm(vcvt_mf8_f32_fpm(a, b, fpm), b, a, fpm);
  dump("vcvt_mf8_f32", &m, 16);
  float16x8_t h = vcvt1_low_f16_mf8_fpm(m, fpm); dump("vcvt1_low_f16_mf8", &h, 16);
  float32x4_t d = vdotq_f32_mf8_fpm(vdupq_n_f32(0.0f), m, m, fpm); dump("vdotq_f32_mf8", &d, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  float         f[8];
  unsigned char p[24];
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 4) * argc) * 0.75f;
  for (int i = 0; i < 24; i++)
    p[i] = (unsigned char)(i * 41 * argc + 3);
  if (__builtin_cpu_supports("fp8") && __builtin_cpu_supports("faminmax") && __builtin_cpu_supports("lut"))
    ops(f, p);
  else
    printf("skip armv9.5\n");
  return 0;
}
