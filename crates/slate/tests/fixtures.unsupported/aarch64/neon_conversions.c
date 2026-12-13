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

__attribute__((noinline)) static void ops(const int *w, const double *d) {
  int32x4_t   i = vld1q_s32(w);
  float64x2_t g = vld1q_f64(d);
  float32x4_t f = vcvtq_f32_s32(i);               dump("vcvtq_f32_s32", &f, 16);
  float32x4_t fu = vcvtq_f32_u32(vreinterpretq_u32_s32(i)); dump("vcvtq_f32_u32", &fu, 16);
  int32x4_t   back = vcvtq_s32_f32(f);            dump("vcvtq_s32_f32", &back, 16);
  float64x2_t f64 = vcvtq_f64_s64(vmovl_s32(vget_low_s32(i))); dump("vcvtq_f64_s64", &f64, 16);
  int64x2_t   i64 = vcvtq_s64_f64(g);             dump("vcvtq_s64_f64", &i64, 16);
  float32x4_t fx = vcvtq_n_f32_s32(i, 8);         dump("vcvtq_n_f32_s32", &fx, 16);
  int32x4_t   ix = vcvtq_n_s32_f32(f, 4);         dump("vcvtq_n_s32_f32", &ix, 16);
  float32x2_t nar = vcvt_f32_f64(g);              dump("vcvt_f32_f64", &nar, 8);
  float64x2_t wid = vcvt_f64_f32(nar);            dump("vcvt_f64_f32", &wid, 16);
  float32x2_t odd = vcvtx_f32_f64(g);             dump("vcvtx_f32_f64", &odd, 8);
  printf("scalar %d %lld %u %d %d %d %d %.3f %.3f %.3f\n", vcvts_s32_f32((float)d[0]), (long long)vcvtd_s64_f64(d[1]),
         vcvts_u32_f32((float)d[1]), vcvtas_s32_f32((float)d[0]), vcvtms_s32_f32((float)d[0]), vcvtns_s32_f32((float)d[0]),
         vcvtps_s32_f32((float)d[0]), vcvts_f32_s32(w[1]), vcvtd_n_f64_s64(w[2], 3), vrndns_f32(2.5f));
}

int main(int argc, char **argv) {
  (void)argv;
  int    w[4] = {-7, 1000001, 33, -2147483647};
  double d[2] = {-2.5, 3.0e9};
  for (int k = 0; k < 4; k++)
    w[k] *= argc;
  d[0] *= argc;
  ops(w, d);
  return 0;
}
