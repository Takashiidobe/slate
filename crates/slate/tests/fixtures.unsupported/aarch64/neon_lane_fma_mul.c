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

__attribute__((noinline)) static void ops(const float *f, const double *d) {
  float32x4_t a = vld1q_f32(f), b = vld1q_f32(f + 4);
  float32x2_t c = vld1_f32(f + 8);
  float64x2_t x = vld1q_f64(d), y = vld1q_f64(d + 2);
  float32x4_t r;
  float64x2_t g;
  r = vfmaq_lane_f32(a, b, c, 1);     dump("vfmaq_lane_f32", &r, 16);
  r = vfmsq_laneq_f32(a, b, a, 2);    dump("vfmsq_laneq_f32", &r, 16);
  g = vfmaq_laneq_f64(x, y, x, 1);    dump("vfmaq_laneq_f64", &g, 16);
  float32x2_t s = vfma_lane_f32(c, c, c, 0); dump("vfma_lane_f32", &s, 8);
  float64x1_t m = vmul_lane_f64(vget_low_f64(x), vget_high_f64(y), 0); dump("vmul_lane_f64", &m, 8);
  m = vmul_laneq_f64(vget_low_f64(y), x, 1); dump("vmul_laneq_f64", &m, 8);
  m = vmul_n_f64(vget_high_f64(x), d[3]);    dump("vmul_n_f64", &m, 8);
  printf("scalar %.4f %.4f %.4f\n", vfmas_lane_f32(f[0], f[1], c, 1), vfmad_laneq_f64(d[0], d[1], y, 0), vfmss_laneq_f32(f[2], f[3], b, 3));
}

int main(int argc, char **argv) {
  (void)argv;
  float  f[10];
  double d[4];
  for (int i = 0; i < 10; i++)
    f[i] = (float)(i * argc) * 0.75f - 2.0f;
  for (int i = 0; i < 4; i++)
    d[i] = (double)(i * argc) * 1.5 + 0.25;
  ops(f, d);
  return 0;
}
