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
  uint8x8_t   a8 = vld1_u8(p), b8 = vld1_u8(p + 8);
  int16x8_t   a16 = vreinterpretq_s16_u8(vld1q_u8(p)), b16 = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  uint8x8_t   r8;
  int16x8_t   r16;
  float32x4_t rf;
  r8 = vabd_u8(a8, b8);                   dump("vabd_u8", &r8, 8);
  rf = vabdq_f32(fa, fb);                 dump("vabdq_f32", &rf, 16);
  r8 = vhadd_u8(a8, b8);                  dump("vhadd_u8", &r8, 8);
  r16 = vhsubq_s16(a16, b16);             dump("vhsubq_s16", &r16, 16);
  r8 = vrhadd_u8(a8, b8);                 dump("vrhadd_u8", &r8, 8);
  r8 = vpadd_u8(a8, b8);                  dump("vpadd_u8", &r8, 8);
  r16 = vpmaxq_s16(a16, b16);             dump("vpmaxq_s16", &r16, 16);
  rf = vpminq_f32(fa, fb);                dump("vpminq_f32", &rf, 16);
  rf = vpmaxnmq_f32(fa, fb);              dump("vpmaxnmq_f32", &rf, 16);
  int32x4_t w = vpaddlq_s16(a16);         dump("vpaddlq_s16", &w, 16);
  w = vpadalq_s16(w, b16);                dump("vpadalq_s16", &w, 16);
  int8x8_t n = vaddhn_s16(a16, b16);      dump("vaddhn_s16", &n, 8);
  n = vrsubhn_s16(a16, b16);              dump("vrsubhn_s16", &n, 8);
  r8 = vcnt_u8(a8);                       dump("vcnt_u8", &r8, 8);
  r16 = vclzq_s16(a16);                   dump("vclzq_s16", &r16, 16);
  r16 = vclsq_s16(a16);                   dump("vclsq_s16", &r16, 16);
  r8 = vrbit_u8(a8);                      dump("vrbit_u8", &r8, 8);
  poly8x8_t px = vadd_p8(vreinterpret_p8_u8(a8), vreinterpret_p8_u8(b8)); dump("vadd_p8", &px, 8);
  printf("scalar %.2f %lld %.2f\n", vpadds_f32(vget_low_f32(fa)), (long long)vpaddd_s64(vreinterpretq_s64_s16(a16)), vpmaxs_f32(vget_low_f32(fb)));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[32];
  float         floats[8];
  for (int i = 0; i < 32; i++)
    bytes[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    floats[i] = (float)(i * argc) * 1.25f - 3.0f;
  ops(bytes, floats);
  return 0;
}
