#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[64];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  uint8x8_t   a = vld1_u8(p), b = vld1_u8(p + 8);
  int16x8_t   s = vreinterpretq_s16_u8(vld1q_u8(p)), t = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  uint8x8_t   r8 = vabd_u8(a, b);               dump("vabd_u8", &r8, 8);
  r8 = vhadd_u8(a, b);                          dump("vhadd_u8", &r8, 8);
  r8 = vpadd_u8(a, b);                          dump("vpadd_u8", &r8, 8);
  r8 = vcnt_u8(a);                              dump("vcnt_u8", &r8, 8);
  int16x8_t   r16 = vqshlq_s16(s, t);           dump("vqshlq_s16", &r16, 16);
  r16 = vqdmulhq_s16(s, t);                     dump("vqdmulhq_s16", &r16, 16);
  r16 = vrshrq_n_s16(s, 3);                     dump("vrshrq_n_s16", &r16, 16);
  r16 = vsraq_n_s16(s, t, 2);                   dump("vsraq_n_s16", &r16, 16);
  int8x8_t    n8 = vqshrn_n_s16(s, 4);          dump("vqshrn_n_s16", &n8, 8);
  uint8x8x2_t z = vzip_u8(a, b);                dump("vzip_u8", &z, 16);
  r8 = vtbl2_u8(z, vand_u8(b, vdup_n_u8(15)));  dump("vtbl2_u8", &r8, 8);
  uint8x8x3_t l3 = vld3_u8(p);                  dump("vld3_u8", &l3, 24);
  uint8x8x2_t d2 = vld2_dup_u8(p + 3);          dump("vld2_dup_u8", &d2, 16);
  uint32x4_t  m = vtstq_u32(vreinterpretq_u32_s16(s), vreinterpretq_u32_s16(t)); dump("vtstq_u32", &m, 16);
  m = vcageq_f32(fa, fb);                       dump("vcageq_f32", &m, 16);
  float32x4_t e = vrecpeq_f32(fb);              dump("vrecpeq_f32", &e, 16);
  e = vcvtq_n_f32_s32(vreinterpretq_s32_s16(s), 8); dump("vcvtq_n_f32_s32", &e, 16);
  e = vcvtq_f32_s32(vreinterpretq_s32_s16(t));  dump("vcvtq_f32_s32", &e, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f + 0.25f;
  ops(p, f);
  return 0;
}
