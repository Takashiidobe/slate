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
  float32x2_t fa = vld1_f32(f), fb = vld1_f32(f + 2);
  float32x2_t r = vadd_f32(fa, fb);           dump("vadd_f32", &r, 8);
  uint8x8_t   q = vqadd_u8(a, b);             dump("vqadd_u8", &q, 8);
  q = vabd_u8(a, b);                          dump("vabd_u8", &q, 8);
  int8x8_t    s = vabs_s8(vreinterpret_s8_u8(a)); dump("vabs_s8", &s, 8);
  q = vshr_n_u8(a, 3);                        dump("vshr_n_u8", &q, 8);
  q = vsra_n_u8(a, b, 2);                     dump("vsra_n_u8", &q, 8);
  q = vmla_u8(a, b, a);                       dump("vmla_u8", &q, 8);
  uint16x8_t  l = vmovl_u8(a);                dump("vmovl_u8", &l, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[16];
  float         f[4];
  for (int i = 0; i < 16; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 4; i++)
    f[i] = (float)((i - 1) * argc) * 1.5f;
  ops(p, f);
  return 0;
}
