/* { dg-options "-march=armv8.6-a+bf16" } */
#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

__attribute__((noinline)) static void ops(const float *f) {
  float32x4_t  a = vld1q_f32(f);
  bfloat16x4_t h = vcvt_bf16_f32(a);
  bfloat16x8_t q = vcvtq_high_bf16_f32(vcvtq_low_bf16_f32(a), vld1q_f32(f + 4));
  float32x4_t  back = vcvt_f32_bf16(h);
  float        out[4];
  vst1q_f32(out, back);
  printf("vcvt_bf16 %.4f %.4f %.4f %.4f\n", out[0], out[1], out[2], out[3]);
  float32x4_t dot = vbfdotq_f32(vdupq_n_f32(1.0f), q, q);
  vst1q_f32(out, dot);
  printf("vbfdotq %.4f %.4f\n", out[0], out[3]);
  float32x4_t mla = vbfmlalbq_f32(vdupq_n_f32(0.5f), q, q);
  vst1q_f32(out, mla);
  printf("vbfmlalbq %.4f %.4f\n", out[0], out[3]);
  bfloat16_t s = vcvth_bf16_f32(f[5]);
  printf("scalar %.4f %.4f\n", vcvtah_f32_bf16(s), vgetq_lane_f32(vcvtq_low_f32_bf16(q), 2));
}

int main(int argc, char **argv) {
  (void)argv;
  float f[8];
  for (int i = 0; i < 8; i++)
    f[i] = (float)(i * argc) / 3.0f - 1.0f;
  ops(f);
  return 0;
}
