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

__attribute__((noinline)) static void ops(const float *f, const int *w) {
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int32x4_t   ia = vld1q_s32(w), ib = vld1q_s32(w + 4);
  uint32x4_t  m;
  m = vceqzq_f32(fa);                      dump("vceqzq_f32", &m, 16);
  m = vcgezq_s32(ia);                      dump("vcgezq_s32", &m, 16);
  m = vcgtzq_f32(fa);                      dump("vcgtzq_f32", &m, 16);
  m = vclezq_s32(ia);                      dump("vclezq_s32", &m, 16);
  m = vcltzq_f32(fb);                      dump("vcltzq_f32", &m, 16);
  m = vtstq_s32(ia, ib);                   dump("vtstq_s32", &m, 16);
  m = vcageq_f32(fa, fb);                  dump("vcageq_f32", &m, 16);
  m = vcaltq_f32(fa, fb);                  dump("vcaltq_f32", &m, 16);
  float32x4_t e;
  e = vrecpeq_f32(fb);                     dump("vrecpeq_f32", &e, 16);
  e = vrsqrteq_f32(vabsq_f32(fb));         dump("vrsqrteq_f32", &e, 16);
  e = vrecpsq_f32(fa, fb);                 dump("vrecpsq_f32", &e, 16);
  e = vrsqrtsq_f32(fa, fb);                dump("vrsqrtsq_f32", &e, 16);
  e = vmulxq_f32(fa, fb);                  dump("vmulxq_f32", &e, 16);
  uint32x4_t ue = vrecpeq_u32(vreinterpretq_u32_s32(ia)); dump("vrecpeq_u32", &ue, 16);
  long long x = w[0] * 99991LL, y = w[1] * -77LL;
  printf("scalar %llu %llu %llu %u %u %lld %lld %lld %lld %llu\n", (unsigned long long)vceqd_s64(x, x), (unsigned long long)vcgtd_s64(x, y),
         (unsigned long long)vceqzd_s64(y), vcges_f32(f[0], f[1]), vcagts_f32(f[2], f[3]), (long long)vabsd_s64(y),
         (long long)vnegd_s64(x), (long long)vaddd_s64(x, y), (long long)vshld_s64(x, -3), (unsigned long long)vtstd_s64(x, y));
  printf("scalar_fp %.6f %.6f %.6f\n", vrecpes_f32(f[5]), vrsqrted_f64(9.0 * w[2] * w[2] + 1.0), vmulxd_f64(f[6], f[7]));
}

int main(int argc, char **argv) {
  (void)argv;
  float f[8] = {0.0f, 2.5f, -1.0f, 0.0f, 4.0f, -0.5f, 3.0f, 8.0f};
  int   w[8];
  for (int i = 0; i < 8; i++) {
    f[i] *= (float)argc;
    w[i] = (i - 3) * 12345 * argc;
  }
  ops(f, w);
  return 0;
}
