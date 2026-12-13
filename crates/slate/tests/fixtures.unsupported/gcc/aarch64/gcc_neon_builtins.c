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
  uint8x8_t   a = vld1_u8(p), b = vld1_u8(p + 8);
  int16x8_t   s = vreinterpretq_s16_u8(vld1q_u8(p));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int16x8_t   l = vaddl_s8(vreinterpret_s8_u8(a), vreinterpret_s8_u8(b)); dump("vaddl_s8", &l, 16);
  uint8x8_t   r = vabd_u8(a, b);           dump("vabd_u8", &r, 8);
  r = vqadd_u8(a, b);                      dump("vqadd_u8", &r, 8);
  int16x8_t   q = vqshlq_n_s16(s, 3);      dump("vqshlq_n_s16", &q, 16);
  float32x4_t m = vmaxnmq_f32(fa, fb);     dump("vmaxnmq_f32", &m, 16);
  m = vfmaq_f32(fa, fb, fa);               dump("vfmaq_f32", &m, 16);
  uint8x8x2_t z = vzip_u8(a, b);           dump("vzip_u8", &z, 16);
  printf("reduce %u %.2f %d\n", vaddv_u8(a), vmaxvq_f32(fa), vminvq_s16(s));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[16];
  float         f[8];
  for (int i = 0; i < 16; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f;
  ops(p, f);
  return 0;
}
