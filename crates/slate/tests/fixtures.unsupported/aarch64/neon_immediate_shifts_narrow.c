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

__attribute__((noinline)) static void ops(const short *s) {
  int16x8_t  a = vld1q_s16(s), b = vld1q_s16(s + 8);
  uint16x8_t u = vreinterpretq_u16_s16(a);
  int16x8_t  r;
  r = vrshrq_n_s16(a, 3);                   dump("vrshrq_n_s16", &r, 16);
  r = vsraq_n_s16(a, b, 2);                 dump("vsraq_n_s16", &r, 16);
  r = vrsraq_n_s16(a, b, 5);                dump("vrsraq_n_s16", &r, 16);
  r = vsliq_n_s16(a, b, 4);                 dump("vsliq_n_s16", &r, 16);
  r = vsriq_n_s16(a, b, 4);                 dump("vsriq_n_s16", &r, 16);
  r = vqshlq_n_s16(a, 2);                   dump("vqshlq_n_s16", &r, 16);
  uint16x8_t q = vqshluq_n_s16(a, 1);       dump("vqshluq_n_s16", &q, 16);
  int8x8_t   n = vshrn_n_s16(a, 4);         dump("vshrn_n_s16", &n, 8);
  n = vrshrn_n_s16(a, 5);                   dump("vrshrn_n_s16", &n, 8);
  n = vqshrn_n_s16(a, 3);                   dump("vqshrn_n_s16", &n, 8);
  uint8x8_t un = vqrshrun_n_s16(a, 2);      dump("vqrshrun_n_s16", &un, 8);
  uint8x8_t uq = vqshrn_n_u16(u, 7);        dump("vqshrn_n_u16", &uq, 8);
  int8x16_t hi = vshrn_high_n_s16(n, b, 6); dump("vshrn_high_n_s16", &hi, 16);
  int32x4_t l = vshll_n_s16(vget_low_s16(a), 3); dump("vshll_n_s16", &l, 16);
  l = vmovl_high_s16(a);                    dump("vmovl_high_s16", &l, 16);
  long long d = s[0] * 1000003LL;
  printf("scalar %lld %lld %lld %lld %lld %d\n", (long long)vshld_n_s64(d, 7), (long long)vshrd_n_s64(d, 9),
         (long long)vsrad_n_s64(d, d, 3), (long long)vrshrd_n_s64(d, 11), (long long)vslid_n_s64(d, 5, 60),
         vqshrns_n_s32(s[1] * 70000, 4));
}

int main(int argc, char **argv) {
  (void)argv;
  short s[16];
  for (int i = 0; i < 16; i++)
    s[i] = (short)((i * 2731 - 20000) * argc);
  ops(s);
  return 0;
}
