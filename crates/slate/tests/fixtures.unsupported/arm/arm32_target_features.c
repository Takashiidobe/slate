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

__attribute__((target("v8.1a"), noinline)) static void rdm(const unsigned char *p) {
  int16x8_t a = vreinterpretq_s16_u8(vld1q_u8(p)), b = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  int16x8_t r = vqrdmlahq_s16(a, b, a);
  dump("vqrdmlahq_s16", &r, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 29 * argc + 3);
  rdm(p);
  return 0;
}
