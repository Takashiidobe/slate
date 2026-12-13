/* { dg-options "-march=armv8.6-a+i8mm+fp16" } */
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

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  uint8x16_t u = vld1q_u8(p);
  int8x16_t  s = vreinterpretq_s8_u8(vld1q_u8(p + 16));
  int32x4_t  r = vusdotq_s32(vdupq_n_s32(1), u, s);   dump("vusdotq_s32", &r, 16);
  int32x2_t  r2 = vusdot_s32(vdup_n_s32(2), vget_low_u8(u), vget_low_s8(s)); dump("vusdot_s32", &r2, 8);
  r = vusmmlaq_s32(vdupq_n_s32(0), u, s);             dump("vusmmlaq_s32", &r, 16);
  r = vmmlaq_s32(vdupq_n_s32(3), s, s);               dump("vmmlaq_s32", &r, 16);
  uint32x4_t ur = vmmlaq_u32(vdupq_n_u32(0), u, u);   dump("vmmlaq_u32", &ur, 16);
  float32x4_t a = vld1q_f32(f), b = vld1q_f32(f + 4);
  float32x4_t c = vcaddq_rot90_f32(a, b);             dump("vcaddq_rot90_f32", &c, 16);
  c = vcaddq_rot270_f32(a, b);                        dump("vcaddq_rot270_f32", &c, 16);
  float32x2_t c2 = vcadd_rot90_f32(vget_low_f32(a), vget_high_f32(b)); dump("vcadd_rot90_f32", &c2, 8);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 23 * argc + 7);
  for (int i = 0; i < 8; i++)
    f[i] = (float)(i * argc) - 2.5f;
  ops(p, f);
  return 0;
}
