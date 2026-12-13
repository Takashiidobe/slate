#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  const unsigned char *b = v;
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  unsigned char out[64];
  float         fout[16];
  uint8x8x2_t   x2 = vld1_u8_x2(p);           dump("vld1_u8_x2", &x2, 16);
  uint8x16x3_t  x3 = vld1q_u8_x3(p);          dump("vld1q_u8_x3", &x3, 48);
  uint8x8_t     d1 = vld1_dup_u8(p + 5);      dump("vld1_dup_u8", &d1, 8);
  uint16x4x2_t  d2 = vld2_dup_u16((const uint16_t *)p); dump("vld2_dup_u16", &d2, 16);
  uint8x8x3_t   l3 = vld3_u8(p);              dump("vld3_u8", &l3, 24);
  uint8x16x4_t  l4 = vld4q_u8(p);             dump("vld4q_u8", &l4, 64);
  float32x4x3_t f3 = vld3q_f32(f);            dump("vld3q_f32", &f3, 48);
  uint8x8x2_t   ln = vld2_lane_u8(p + 40, x2, 3); dump("vld2_lane_u8", &ln, 16);
  uint32x4x4_t  q4 = vld4q_dup_u32((const uint32_t *)p); dump("vld4q_dup_u32", &q4, 64);

  memset(out, 0, sizeof out);
  vst1_u8_x2(out, x2);                        dump("vst1_u8_x2", out, 16);
  vst3_u8(out, l3);                           dump("vst3_u8", out, 24);
  vst4q_u8(out, l4);                          dump("vst4q_u8", out, 64);
  memset(out, 0, sizeof out);
  vst2_lane_u8(out, x2, 6);                   dump("vst2_lane_u8", out, 4);
  vst3q_f32(fout, f3);                        dump("vst3q_f32", fout, 48);
  float32x4x4_t f4 = {{f3.val[0], f3.val[1], f3.val[2], f3.val[0]}};
  vst1q_f32_x4(fout, f4);                     dump("vst1q_f32_x4", fout, 64);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[64];
  float         floats[16];
  for (int i = 0; i < 64; i++)
    bytes[i] = (unsigned char)(i * 13 * argc + 1);
  for (int i = 0; i < 16; i++)
    floats[i] = (float)(i * argc) - 0.5f;
  ops(bytes, floats);
  return 0;
}
