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

__attribute__((noinline)) static void ops(const short *s, const int *w) {
  int16x8_t a = vld1q_s16(s), b = vld1q_s16(s + 8);
  int32x4_t x = vld1q_s32(w), y = vld1q_s32(w + 4);
  int16x8_t r16;
  int32x4_t r32;
  r16 = vqshlq_s16(a, vdupq_n_s16(3));            dump("vqshlq_s16", &r16, 16);
  r16 = vqrshlq_s16(a, vdupq_n_s16(-2));          dump("vqrshlq_s16", &r16, 16);
  r16 = vrshlq_s16(a, vdupq_n_s16(-3));           dump("vrshlq_s16", &r16, 16);
  r16 = vqabsq_s16(a);                            dump("vqabsq_s16", &r16, 16);
  r16 = vqnegq_s16(a);                            dump("vqnegq_s16", &r16, 16);
  int8x8_t  n8 = vqmovn_s16(a);                   dump("vqmovn_s16", &n8, 8);
  uint8x8_t u8 = vqmovun_s16(b);                  dump("vqmovun_s16", &u8, 8);
  uint16x8_t us = vsqaddq_u16(vreinterpretq_u16_s16(a), b); dump("vsqaddq_u16", &us, 16);
  r16 = vuqaddq_s16(a, vreinterpretq_u16_s16(b)); dump("vuqaddq_s16", &r16, 16);
  r16 = vqdmulhq_s16(a, b);                       dump("vqdmulhq_s16", &r16, 16);
  r32 = vqrdmulhq_s32(x, y);                      dump("vqrdmulhq_s32", &r32, 16);
  r32 = vqdmull_s16(vget_low_s16(a), vget_low_s16(b)); dump("vqdmull_s16", &r32, 16);
  r32 = vqdmlal_s16(x, vget_low_s16(a), vget_low_s16(b)); dump("vqdmlal_s16", &r32, 16);
  r32 = vqdmlsl_s16(x, vget_high_s16(a), vget_high_s16(b)); dump("vqdmlsl_s16", &r32, 16);
  r16 = vqdmulhq_laneq_s16(a, b, 3);              dump("vqdmulhq_laneq_s16", &r16, 16);
  r32 = vqrdmulhq_lane_s32(x, vget_low_s32(y), 1); dump("vqrdmulhq_lane_s32", &r32, 16);
  printf("scalar %d %d %d %lld %d %d %d\n", vqaddb_s8(100, (int8_t)s[0]), vqsubh_s16(s[1], 30000), vqabss_s32(w[0]),
         (long long)vqshld_s64(w[1], 40), vqmovns_s32(w[2]), vqdmulhs_s32(w[3], w[4]), vqrshls_s32(w[5], -4));
}

int main(int argc, char **argv) {
  (void)argv;
  short s[16];
  int   w[8];
  for (int i = 0; i < 16; i++)
    s[i] = (short)((i - 8) * 4111 * argc);
  for (int i = 0; i < 8; i++)
    w[i] = (i - 4) * 536870911 * argc;
  ops(s, w);
  return 0;
}
