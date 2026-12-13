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
  int8x16_t   a = vreinterpretq_s8_u8(vld1q_u8(p)), b = vreinterpretq_s8_u8(vld1q_u8(p + 16));
  uint16x8_t  u = vreinterpretq_u16_u8(vld1q_u8(p)), w = vreinterpretq_u16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int8x16_t   r = vqaddq_s8(a, b);          dump("vqaddq_s8", &r, 16);
  uint16x8_t  q = vqsubq_u16(u, w);         dump("vqsubq_u16", &q, 16);
  r = vshlq_s8(a, vdupq_n_s8(-2));          dump("vshlq_s8", &r, 16);
  q = vshlq_u16(u, vdupq_n_s16(3));         dump("vshlq_u16", &q, 16);
  r = vabsq_s8(a);                          dump("vabsq_s8", &r, 16);
  r = vmaxq_s8(a, b);                       dump("vmaxq_s8", &r, 16);
  q = vminq_u16(u, w);                      dump("vminq_u16", &q, 16);
  float32x4_t m = vmaxq_f32(fa, fb);        dump("vmaxq_f32", &m, 16);
  m = vminq_f32(fa, fb);                    dump("vminq_f32", &m, 16);
  uint32x4_t  g = vcagtq_f32(fa, fb);       dump("vcagtq_f32", &g, 16);
  poly8x8_t   pm = vmul_p8(vreinterpret_p8_u8(vld1_u8(p)), vreinterpret_p8_u8(vld1_u8(p + 8))); dump("vmul_p8", &pm, 8);
  poly16x8_t  pl = vmull_p8(vreinterpret_p8_u8(vld1_u8(p)), vreinterpret_p8_u8(vld1_u8(p + 8))); dump("vmull_p8", &pl, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f;
  ops(p, f);
  return 0;
}
