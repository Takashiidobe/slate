#include <arm_neon.h>
#include <arm_fp16.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
static unsigned char pool[8192];
static unsigned cursor;
static void take(void *p, unsigned n) {
  cursor = (cursor * 1103515245u + 12345u) % 4096u;
  memcpy(p, pool + cursor, n);
}
static void dump(const char *name, const void *p, unsigned n) {
  const unsigned char *b = p;
  unsigned h = 2166136261u;
  for (unsigned i = 0; i < n; i++)
    h = (h ^ b[i]) * 16777619u;
  printf("%s %08x\n", name, h);
}
__attribute__((target("neon,fullfp16"))) static void t_vabsh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vabsh_f16(a0);
  dump("vabsh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vaddh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vaddh_f16(a0, a1);
  dump("vaddh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcageh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcageh_f16(a0, a1);
  dump("vcageh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcagth_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcagth_f16(a0, a1);
  dump("vcagth_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcaleh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcaleh_f16(a0, a1);
  dump("vcaleh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcalth_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcalth_f16(a0, a1);
  dump("vcalth_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vceqh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vceqh_f16(a0, a1);
  dump("vceqh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vceqzh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  uint16_t r = vceqzh_f16(a0);
  dump("vceqzh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcgeh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcgeh_f16(a0, a1);
  dump("vcgeh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcgezh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  uint16_t r = vcgezh_f16(a0);
  dump("vcgezh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcgth_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcgth_f16(a0, a1);
  dump("vcgth_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcgtzh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  uint16_t r = vcgtzh_f16(a0);
  dump("vcgtzh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcleh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vcleh_f16(a0, a1);
  dump("vcleh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vclezh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  uint16_t r = vclezh_f16(a0);
  dump("vclezh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vclth_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  uint16_t r = vclth_f16(a0, a1);
  dump("vclth_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcltzh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  uint16_t r = vcltzh_f16(a0);
  dump("vcltzh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvt_n_f16_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  float16x4_t r = vcvt_n_f16_s16(a0, 1);
  dump("vcvt_n_f16_s16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvtah_s16_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  int16_t r = vcvtah_s16_f16(a0);
  dump("vcvtah_s16_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvth_f16_s16(void) {
  int16_t a0; take(&a0, sizeof a0);
  float16_t r = vcvth_f16_s16(a0);
  dump("vcvth_f16_s16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvth_n_f16_s16(void) {
  int16_t a0; take(&a0, sizeof a0);
  float16_t r = vcvth_n_f16_s16(a0, 1);
  dump("vcvth_n_f16_s16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvtmh_s16_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  int16_t r = vcvtmh_s16_f16(a0);
  dump("vcvtmh_s16_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvtnh_s16_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  int16_t r = vcvtnh_s16_f16(a0);
  dump("vcvtnh_s16_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vcvtph_s16_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  int16_t r = vcvtph_s16_f16(a0);
  dump("vcvtph_s16_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vdivh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vdivh_f16(a0, a1);
  dump("vdivh_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupb_lane_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  uint8_t r = vdupb_lane_p8(a0, 1);
  dump("vdupb_lane_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupb_laneq_p8(void) {
  poly8x16_t a0; take(&a0, sizeof a0);
  uint8_t r = vdupb_laneq_p8(a0, 1);
  dump("vdupb_laneq_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupd_lane_f64(void) {
  float64x1_t a0; take(&a0, sizeof a0);
  double r = vdupd_lane_f64(a0, 0);
  dump("vdupd_lane_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupd_laneq_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  double r = vdupd_laneq_f64(a0, 1);
  dump("vdupd_laneq_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vduph_lane_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16_t r = vduph_lane_f16(a0, 1);
  dump("vduph_lane_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vduph_laneq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16_t r = vduph_laneq_f16(a0, 1);
  dump("vduph_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdups_lane_f32(void) {
  float32x2_t a0; take(&a0, sizeof a0);
  float r = vdups_lane_f32(a0, 1);
  dump("vdups_lane_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdups_laneq_f32(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  float r = vdups_laneq_f32(a0, 1);
  dump("vdups_laneq_f32", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfma_lane_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16x4_t a2; take(&a2, sizeof a2);
  float16x4_t r = vfma_lane_f16(a0, a1, a2, 1);
  dump("vfma_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfma_laneq_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float16x4_t r = vfma_laneq_f16(a0, a1, a2, 1);
  dump("vfma_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmad_lane_f64(void) {
  double a0; take(&a0, sizeof a0);
  double a1; take(&a1, sizeof a1);
  float64x1_t a2; take(&a2, sizeof a2);
  double r = vfmad_lane_f64(a0, a1, a2, 0);
  dump("vfmad_lane_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmad_laneq_f64(void) {
  double a0; take(&a0, sizeof a0);
  double a1; take(&a1, sizeof a1);
  float64x2_t a2; take(&a2, sizeof a2);
  double r = vfmad_laneq_f64(a0, a1, a2, 1);
  dump("vfmad_laneq_f64", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmah_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t a2; take(&a2, sizeof a2);
  float16_t r = vfmah_f16(a0, a1, a2);
  dump("vfmah_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmah_lane_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16x4_t a2; take(&a2, sizeof a2);
  float16_t r = vfmah_lane_f16(a0, a1, a2, 1);
  dump("vfmah_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmah_laneq_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float16_t r = vfmah_laneq_f16(a0, a1, a2, 1);
  dump("vfmah_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmas_lane_f32(void) {
  float a0; take(&a0, sizeof a0);
  float a1; take(&a1, sizeof a1);
  float32x2_t a2; take(&a2, sizeof a2);
  float r = vfmas_lane_f32(a0, a1, a2, 1);
  dump("vfmas_lane_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmas_laneq_f32(void) {
  float a0; take(&a0, sizeof a0);
  float a1; take(&a1, sizeof a1);
  float32x4_t a2; take(&a2, sizeof a2);
  float r = vfmas_laneq_f32(a0, a1, a2, 1);
  dump("vfmas_laneq_f32", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfms_lane_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  int16x4_t i1; take(&i1, sizeof i1);
  float16x4_t a1 = vcvt_f16_s16(i1);
  int16x4_t i2; take(&i2, sizeof i2);
  float16x4_t a2 = vcvt_f16_s16(i2);
  float16x4_t r = vfms_lane_f16(a0, a1, a2, 1);
  dump("vfms_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfms_laneq_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  int16x4_t i1; take(&i1, sizeof i1);
  float16x4_t a1 = vcvt_f16_s16(i1);
  int16x8_t i2; take(&i2, sizeof i2);
  float16x8_t a2 = vcvtq_f16_s16(i2);
  float16x4_t r = vfms_laneq_f16(a0, a1, a2, 1);
  dump("vfms_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmsd_lane_f64(void) {
  double a0; take(&a0, sizeof a0);
  double a1; take(&a1, sizeof a1);
  float64x1_t a2; take(&a2, sizeof a2);
  double r = vfmsd_lane_f64(a0, a1, a2, 0);
  dump("vfmsd_lane_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmsd_laneq_f64(void) {
  double a0; take(&a0, sizeof a0);
  double a1; take(&a1, sizeof a1);
  float64x2_t a2; take(&a2, sizeof a2);
  double r = vfmsd_laneq_f64(a0, a1, a2, 1);
  dump("vfmsd_laneq_f64", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmsh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t a2; take(&a2, sizeof a2);
  float16_t r = vfmsh_f16(a0, a1, a2);
  dump("vfmsh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmsh_lane_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16x4_t a2; take(&a2, sizeof a2);
  float16_t r = vfmsh_lane_f16(a0, a1, a2, 1);
  dump("vfmsh_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vfmsh_laneq_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float16_t r = vfmsh_laneq_f16(a0, a1, a2, 1);
  dump("vfmsh_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmss_lane_f32(void) {
  float a0; take(&a0, sizeof a0);
  float a1; take(&a1, sizeof a1);
  float32x2_t a2; take(&a2, sizeof a2);
  float r = vfmss_lane_f32(a0, a1, a2, 1);
  dump("vfmss_lane_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vfmss_laneq_f32(void) {
  float a0; take(&a0, sizeof a0);
  float a1; take(&a1, sizeof a1);
  float32x4_t a2; take(&a2, sizeof a2);
  float r = vfmss_laneq_f32(a0, a1, a2, 1);
  dump("vfmss_laneq_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_dup_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4_t r = vld1_dup_f16((void *)a0);
  dump("vld1_dup_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x2_t r = vld1_f16_x2((void *)a0);
  dump("vld1_f16_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t r = vld1_f16_x3((void *)a0);
  dump("vld1_f16_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t r = vld1_f16_x4((void *)a0);
  dump("vld1_f16_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x2_t r = vld1_f32_x2((void *)a0);
  dump("vld1_f32_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x3_t r = vld1_f32_x3((void *)a0);
  dump("vld1_f32_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x4_t r = vld1_f32_x4((void *)a0);
  dump("vld1_f32_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x2_t r = vld1_f64_x2((void *)a0);
  dump("vld1_f64_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x3_t r = vld1_f64_x3((void *)a0);
  dump("vld1_f64_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_f64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x4_t r = vld1_f64_x4((void *)a0);
  dump("vld1_f64_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x2_t r = vld1_p16_x2((void *)a0);
  dump("vld1_p16_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x3_t r = vld1_p16_x3((void *)a0);
  dump("vld1_p16_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x4_t r = vld1_p16_x4((void *)a0);
  dump("vld1_p16_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x2_t r = vld1_p64_x2((void *)a0);
  dump("vld1_p64_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x3_t r = vld1_p64_x3((void *)a0);
  dump("vld1_p64_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x4_t r = vld1_p64_x4((void *)a0);
  dump("vld1_p64_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x2_t r = vld1_p8_x2((void *)a0);
  dump("vld1_p8_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x3_t r = vld1_p8_x3((void *)a0);
  dump("vld1_p8_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_p8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x4_t r = vld1_p8_x4((void *)a0);
  dump("vld1_p8_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x2_t r = vld1q_s16_x2((void *)a0);
  dump("vld1q_s16_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x3_t r = vld1q_s16_x3((void *)a0);
  dump("vld1q_s16_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x4_t r = vld1q_s16_x4((void *)a0);
  dump("vld1q_s16_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x2_t r = vld1q_s32_x2((void *)a0);
  dump("vld1q_s32_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x3_t r = vld1q_s32_x3((void *)a0);
  dump("vld1q_s32_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x4_t r = vld1q_s32_x4((void *)a0);
  dump("vld1q_s32_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x2_t r = vld1q_s64_x2((void *)a0);
  dump("vld1q_s64_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x3_t r = vld1q_s64_x3((void *)a0);
  dump("vld1q_s64_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x4_t r = vld1q_s64_x4((void *)a0);
  dump("vld1q_s64_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x2_t r = vld1q_s8_x2((void *)a0);
  dump("vld1q_s8_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x3_t r = vld1q_s8_x3((void *)a0);
  dump("vld1q_s8_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_s8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x4_t r = vld1q_s8_x4((void *)a0);
  dump("vld1q_s8_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x2_t r = vld1q_u16_x2((void *)a0);
  dump("vld1q_u16_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x3_t r = vld1q_u16_x3((void *)a0);
  dump("vld1q_u16_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x4_t r = vld1q_u16_x4((void *)a0);
  dump("vld1q_u16_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x2_t r = vld1q_u32_x2((void *)a0);
  dump("vld1q_u32_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x3_t r = vld1q_u32_x3((void *)a0);
  dump("vld1q_u32_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x4_t r = vld1q_u32_x4((void *)a0);
  dump("vld1q_u32_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x2_t r = vld1q_u64_x2((void *)a0);
  dump("vld1q_u64_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x3_t r = vld1q_u64_x3((void *)a0);
  dump("vld1q_u64_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x4_t r = vld1q_u64_x4((void *)a0);
  dump("vld1q_u64_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x2_t r = vld1q_u8_x2((void *)a0);
  dump("vld1q_u8_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x3_t r = vld1q_u8_x3((void *)a0);
  dump("vld1q_u8_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_u8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x4_t r = vld1q_u8_x4((void *)a0);
  dump("vld1q_u8_x4", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2_dup_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x2_t r = vld2_dup_f16((void *)a0);
  dump("vld2_dup_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x2_t a1; take(&a1, sizeof a1);
  float16x4x2_t r = vld2_lane_f16((void *)a0, a1, 1);
  dump("vld2_lane_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_dup_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t r = vld3_dup_f16((void *)a0);
  dump("vld3_dup_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t r = vld3_f16((void *)a0);
  dump("vld3_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t a1; take(&a1, sizeof a1);
  float16x4x3_t r = vld3_lane_f16((void *)a0, a1, 1);
  dump("vld3_lane_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_dup_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t r = vld4_dup_f16((void *)a0);
  dump("vld4_dup_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t r = vld4_f16((void *)a0);
  dump("vld4_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t a1; take(&a1, sizeof a1);
  float16x4x4_t r = vld4_lane_f16((void *)a0, a1, 1);
  dump("vld4_lane_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vldrq_p128(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  __uint128_t r = vldrq_p128((void *)a0);
  dump("vldrq_p128", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti2_lane_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vluti2_lane_f16(a0, a1, 1);
  dump("vluti2_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti2_laneq_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  float16x8_t r = vluti2_laneq_f16(a0, a1, 1);
  dump("vluti2_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_lane_f16_x2(void) {
  float16x8x2_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vluti4q_lane_f16_x2(a0, a1, 1);
  dump("vluti4q_lane_f16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_lane_p16_x2(void) {
  poly16x8x2_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly16x8_t r = vluti4q_lane_p16_x2(a0, a1, 1);
  dump("vluti4q_lane_p16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_lane_p8(void) {
  poly8x16_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly8x16_t r = vluti4q_lane_p8(a0, a1, 0);
  dump("vluti4q_lane_p8", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_lane_s16_x2(void) {
  int16x8x2_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  int16x8_t r = vluti4q_lane_s16_x2(a0, a1, 1);
  dump("vluti4q_lane_s16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_lane_u16_x2(void) {
  uint16x8x2_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vluti4q_lane_u16_x2(a0, a1, 1);
  dump("vluti4q_lane_u16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_laneq_f16_x2(void) {
  float16x8x2_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  float16x8_t r = vluti4q_laneq_f16_x2(a0, a1, 1);
  dump("vluti4q_laneq_f16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_laneq_p16_x2(void) {
  poly16x8x2_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  poly16x8_t r = vluti4q_laneq_p16_x2(a0, a1, 1);
  dump("vluti4q_laneq_p16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_laneq_p8(void) {
  poly8x16_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  poly8x16_t r = vluti4q_laneq_p8(a0, a1, 1);
  dump("vluti4q_laneq_p8", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_laneq_s16_x2(void) {
  int16x8x2_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  int16x8_t r = vluti4q_laneq_s16_x2(a0, a1, 1);
  dump("vluti4q_laneq_s16_x2", &r, sizeof r);
}
__attribute__((target("neon,lut"))) static void t_vluti4q_laneq_u16_x2(void) {
  uint16x8x2_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vluti4q_laneq_u16_x2(a0, a1, 1);
  dump("vluti4q_laneq_u16_x2", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vmaxh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vmaxh_f16(a0, a1);
  dump("vmaxh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vmaxnmh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vmaxnmh_f16(a0, a1);
  dump("vmaxnmh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vminh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vminh_f16(a0, a1);
  dump("vminh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vminnmh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vminnmh_f16(a0, a1);
  dump("vminnmh_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vmul_lane_f64(void) {
  float64x1_t a0; take(&a0, sizeof a0);
  float64x1_t a1; take(&a1, sizeof a1);
  float64x1_t r = vmul_lane_f64(a0, a1, 0);
  dump("vmul_lane_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vmul_laneq_f64(void) {
  float64x1_t a0; take(&a0, sizeof a0);
  float64x2_t a1; take(&a1, sizeof a1);
  float64x1_t r = vmul_laneq_f64(a0, a1, 1);
  dump("vmul_laneq_f64", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vmulh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vmulh_f16(a0, a1);
  dump("vmulh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vmulxh_lane_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16_t r = vmulxh_lane_f16(a0, a1, 1);
  dump("vmulxh_lane_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vmulxh_laneq_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16_t r = vmulxh_laneq_f16(a0, a1, 1);
  dump("vmulxh_laneq_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vnegh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vnegh_f16(a0);
  dump("vnegh_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlalh_lane_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16x4_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlalh_lane_s16(a0, a1, a2, 1);
  dump("vqdmlalh_lane_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlalh_laneq_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16x8_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlalh_laneq_s16(a0, a1, a2, 1);
  dump("vqdmlalh_laneq_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlals_lane_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32x2_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlals_lane_s32(a0, a1, a2, 1);
  dump("vqdmlals_lane_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlals_laneq_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32x4_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlals_laneq_s32(a0, a1, a2, 1);
  dump("vqdmlals_laneq_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlslh_lane_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16x4_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlslh_lane_s16(a0, a1, a2, 1);
  dump("vqdmlslh_lane_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlslh_laneq_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16x8_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlslh_laneq_s16(a0, a1, a2, 1);
  dump("vqdmlslh_laneq_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlsls_lane_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32x2_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlsls_lane_s32(a0, a1, a2, 1);
  dump("vqdmlsls_lane_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlsls_laneq_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32x4_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlsls_laneq_s32(a0, a1, a2, 1);
  dump("vqdmlsls_laneq_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmulh_lane_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t a1; take(&a1, sizeof a1);
  int16x4_t r = vqdmulh_lane_s16(a0, a1, 1);
  dump("vqdmulh_lane_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmulh_laneq_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int16x4_t r = vqdmulh_laneq_s16(a0, a1, 1);
  dump("vqdmulh_laneq_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrdmulh_lane_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t a1; take(&a1, sizeof a1);
  int16x4_t r = vqrdmulh_lane_s16(a0, a1, 1);
  dump("vqrdmulh_lane_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrdmulh_laneq_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int16x4_t r = vqrdmulh_laneq_s16(a0, a1, 1);
  dump("vqrdmulh_laneq_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrshrn_high_n_s16(void) {
  int8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int8x16_t r = vqrshrn_high_n_s16(a0, a1, 1);
  dump("vqrshrn_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrshrn_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  int8x8_t r = vqrshrn_n_s16(a0, 1);
  dump("vqrshrn_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrshrun_high_n_s16(void) {
  uint8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  uint8x16_t r = vqrshrun_high_n_s16(a0, a1, 1);
  dump("vqrshrun_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqrshrun_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  uint8x8_t r = vqrshrun_n_s16(a0, 1);
  dump("vqrshrun_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshl_n_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t r = vqshl_n_s16(a0, 1);
  dump("vqshl_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshld_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t r = vqshld_n_s64(a0, 1);
  dump("vqshld_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshlu_n_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  uint16x4_t r = vqshlu_n_s16(a0, 1);
  dump("vqshlu_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshlud_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  uint64_t r = vqshlud_n_s64(a0, 1);
  dump("vqshlud_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshrn_high_n_s16(void) {
  int8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int8x16_t r = vqshrn_high_n_s16(a0, a1, 1);
  dump("vqshrn_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshrn_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  int8x8_t r = vqshrn_n_s16(a0, 1);
  dump("vqshrn_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshrun_high_n_s16(void) {
  uint8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  uint8x16_t r = vqshrun_high_n_s16(a0, a1, 1);
  dump("vqshrun_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqshrun_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  uint8x8_t r = vqshrun_n_s16(a0, 1);
  dump("vqshrun_n_s16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrecpsh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vrecpsh_f16(a0, a1);
  dump("vrecpsh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndah_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndah_f16(a0);
  dump("vrndah_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndh_f16(a0);
  dump("vrndh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndih_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndih_f16(a0);
  dump("vrndih_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndmh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndmh_f16(a0);
  dump("vrndmh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndnh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndnh_f16(a0);
  dump("vrndnh_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndph_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndph_f16(a0);
  dump("vrndph_f16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vrndxh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vrndxh_f16(a0);
  dump("vrndxh_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrshr_n_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t r = vrshr_n_s16(a0, 1);
  dump("vrshr_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrshrd_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t r = vrshrd_n_s64(a0, 1);
  dump("vrshrd_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrshrn_high_n_s16(void) {
  int8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int8x16_t r = vrshrn_high_n_s16(a0, a1, 1);
  dump("vrshrn_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrshrn_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  int8x8_t r = vrshrn_n_s16(a0, 1);
  dump("vrshrn_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrsra_n_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t a1; take(&a1, sizeof a1);
  int16x4_t r = vrsra_n_s16(a0, a1, 1);
  dump("vrsra_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrsrad_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t a1; take(&a1, sizeof a1);
  int64_t r = vrsrad_n_s64(a0, a1, 1);
  dump("vrsrad_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vshld_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t r = vshld_n_s64(a0, 1);
  dump("vshld_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vshrd_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t r = vshrd_n_s64(a0, 1);
  dump("vshrd_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vshrn_high_n_s16(void) {
  int8x8_t a0; take(&a0, sizeof a0);
  int16x8_t a1; take(&a1, sizeof a1);
  int8x16_t r = vshrn_high_n_s16(a0, a1, 1);
  dump("vshrn_high_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vshrn_n_s16(void) {
  int16x8_t a0; take(&a0, sizeof a0);
  int8x8_t r = vshrn_n_s16(a0, 1);
  dump("vshrn_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsli_n_p16(void) {
  poly16x4_t a0; take(&a0, sizeof a0);
  poly16x4_t a1; take(&a1, sizeof a1);
  poly16x4_t r = vsli_n_p16(a0, a1, 1);
  dump("vsli_n_p16", &r, sizeof r);
}
__attribute__((target("neon,fullfp16"))) static void t_vsqrth_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t r = vsqrth_f16(a0);
  dump("vsqrth_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsra_n_s16(void) {
  int16x4_t a0; take(&a0, sizeof a0);
  int16x4_t a1; take(&a1, sizeof a1);
  int16x4_t r = vsra_n_s16(a0, a1, 1);
  dump("vsra_n_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsrad_n_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t a1; take(&a1, sizeof a1);
  int64_t r = vsrad_n_s64(a0, a1, 1);
  dump("vsrad_n_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsri_n_p16(void) {
  poly16x4_t a0; take(&a0, sizeof a0);
  poly16x4_t a1; take(&a1, sizeof a1);
  poly16x4_t r = vsri_n_p16(a0, a1, 1);
  dump("vsri_n_p16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vst1_f16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x2_t a1; take(&a1, sizeof a1);
  vst1_f16_x2((void *)a0, a1);
  dump("vst1_f16_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t a1; take(&a1, sizeof a1);
  vst1_f16_x3((void *)a0, a1);
  dump("vst1_f16_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t a1; take(&a1, sizeof a1);
  vst1_f16_x4((void *)a0, a1);
  dump("vst1_f16_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x2_t a1; take(&a1, sizeof a1);
  vst1_f32_x2((void *)a0, a1);
  dump("vst1_f32_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x3_t a1; take(&a1, sizeof a1);
  vst1_f32_x3((void *)a0, a1);
  dump("vst1_f32_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float32x2x4_t a1; take(&a1, sizeof a1);
  vst1_f32_x4((void *)a0, a1);
  dump("vst1_f32_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x2_t a1; take(&a1, sizeof a1);
  vst1_f64_x2((void *)a0, a1);
  dump("vst1_f64_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x3_t a1; take(&a1, sizeof a1);
  vst1_f64_x3((void *)a0, a1);
  dump("vst1_f64_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_f64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float64x1x4_t a1; take(&a1, sizeof a1);
  vst1_f64_x4((void *)a0, a1);
  dump("vst1_f64_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x2_t a1; take(&a1, sizeof a1);
  vst1_p16_x2((void *)a0, a1);
  dump("vst1_p16_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x3_t a1; take(&a1, sizeof a1);
  vst1_p16_x3((void *)a0, a1);
  dump("vst1_p16_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly16x4x4_t a1; take(&a1, sizeof a1);
  vst1_p16_x4((void *)a0, a1);
  dump("vst1_p16_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x2_t a1; take(&a1, sizeof a1);
  vst1_p64_x2((void *)a0, a1);
  dump("vst1_p64_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x3_t a1; take(&a1, sizeof a1);
  vst1_p64_x3((void *)a0, a1);
  dump("vst1_p64_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly64x1x4_t a1; take(&a1, sizeof a1);
  vst1_p64_x4((void *)a0, a1);
  dump("vst1_p64_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x2_t a1; take(&a1, sizeof a1);
  vst1_p8_x2((void *)a0, a1);
  dump("vst1_p8_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x3_t a1; take(&a1, sizeof a1);
  vst1_p8_x3((void *)a0, a1);
  dump("vst1_p8_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1_p8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  poly8x8x4_t a1; take(&a1, sizeof a1);
  vst1_p8_x4((void *)a0, a1);
  dump("vst1_p8_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x2_t a1; take(&a1, sizeof a1);
  vst1q_s16_x2((void *)a0, a1);
  dump("vst1q_s16_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x3_t a1; take(&a1, sizeof a1);
  vst1q_s16_x3((void *)a0, a1);
  dump("vst1q_s16_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int16x8x4_t a1; take(&a1, sizeof a1);
  vst1q_s16_x4((void *)a0, a1);
  dump("vst1q_s16_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x2_t a1; take(&a1, sizeof a1);
  vst1q_s32_x2((void *)a0, a1);
  dump("vst1q_s32_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x3_t a1; take(&a1, sizeof a1);
  vst1q_s32_x3((void *)a0, a1);
  dump("vst1q_s32_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int32x4x4_t a1; take(&a1, sizeof a1);
  vst1q_s32_x4((void *)a0, a1);
  dump("vst1q_s32_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x2_t a1; take(&a1, sizeof a1);
  vst1q_s64_x2((void *)a0, a1);
  dump("vst1q_s64_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x3_t a1; take(&a1, sizeof a1);
  vst1q_s64_x3((void *)a0, a1);
  dump("vst1q_s64_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int64x2x4_t a1; take(&a1, sizeof a1);
  vst1q_s64_x4((void *)a0, a1);
  dump("vst1q_s64_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x2_t a1; take(&a1, sizeof a1);
  vst1q_s8_x2((void *)a0, a1);
  dump("vst1q_s8_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x3_t a1; take(&a1, sizeof a1);
  vst1q_s8_x3((void *)a0, a1);
  dump("vst1q_s8_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_s8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  int8x16x4_t a1; take(&a1, sizeof a1);
  vst1q_s8_x4((void *)a0, a1);
  dump("vst1q_s8_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u16_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x2_t a1; take(&a1, sizeof a1);
  vst1q_u16_x2((void *)a0, a1);
  dump("vst1q_u16_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u16_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x3_t a1; take(&a1, sizeof a1);
  vst1q_u16_x3((void *)a0, a1);
  dump("vst1q_u16_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u16_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint16x8x4_t a1; take(&a1, sizeof a1);
  vst1q_u16_x4((void *)a0, a1);
  dump("vst1q_u16_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u32_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x2_t a1; take(&a1, sizeof a1);
  vst1q_u32_x2((void *)a0, a1);
  dump("vst1q_u32_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u32_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x3_t a1; take(&a1, sizeof a1);
  vst1q_u32_x3((void *)a0, a1);
  dump("vst1q_u32_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u32_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint32x4x4_t a1; take(&a1, sizeof a1);
  vst1q_u32_x4((void *)a0, a1);
  dump("vst1q_u32_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u64_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x2_t a1; take(&a1, sizeof a1);
  vst1q_u64_x2((void *)a0, a1);
  dump("vst1q_u64_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u64_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x3_t a1; take(&a1, sizeof a1);
  vst1q_u64_x3((void *)a0, a1);
  dump("vst1q_u64_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u64_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint64x2x4_t a1; take(&a1, sizeof a1);
  vst1q_u64_x4((void *)a0, a1);
  dump("vst1q_u64_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u8_x2(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x2_t a1; take(&a1, sizeof a1);
  vst1q_u8_x2((void *)a0, a1);
  dump("vst1q_u8_x2.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u8_x3(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x3_t a1; take(&a1, sizeof a1);
  vst1q_u8_x3((void *)a0, a1);
  dump("vst1q_u8_x3.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst1q_u8_x4(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  uint8x16x4_t a1; take(&a1, sizeof a1);
  vst1q_u8_x4((void *)a0, a1);
  dump("vst1q_u8_x4.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst2_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x2_t a1; take(&a1, sizeof a1);
  vst2_lane_f16((void *)a0, a1, 1);
  dump("vst2_lane_f16.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst3_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t a1; take(&a1, sizeof a1);
  vst3_f16((void *)a0, a1);
  dump("vst3_f16.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst3_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x3_t a1; take(&a1, sizeof a1);
  vst3_lane_f16((void *)a0, a1, 1);
  dump("vst3_lane_f16.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst4_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t a1; take(&a1, sizeof a1);
  vst4_f16((void *)a0, a1);
  dump("vst4_f16.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vst4_lane_f16(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  float16x4x4_t a1; take(&a1, sizeof a1);
  vst4_lane_f16((void *)a0, a1, 1);
  dump("vst4_lane_f16.a0", a0, sizeof a0);
}
__attribute__((target("neon"))) static void t_vstrq_p128(void) {
  unsigned char a0[128] __attribute__((aligned(16))); take(a0, sizeof a0);
  __uint128_t a1; take(&a1, sizeof a1);
  vstrq_p128((void *)a0, a1);
  dump("vstrq_p128.a0", a0, sizeof a0);
}
__attribute__((target("neon,fullfp16"))) static void t_vsubh_f16(void) {
  float16_t a0; take(&a0, sizeof a0);
  float16_t a1; take(&a1, sizeof a1);
  float16_t r = vsubh_f16(a0, a1);
  dump("vsubh_f16", &r, sizeof r);
}
int main(int argc, char **argv) {
  (void)argv;
  unsigned s = (unsigned)argc * 2463534242u;
  for (unsigned i = 0; i < sizeof pool; i++) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    pool[i] = (unsigned char)(s >> 7);
  }
  t_vabsh_f16();
  t_vaddh_f16();
  t_vcageh_f16();
  t_vcagth_f16();
  t_vcaleh_f16();
  t_vcalth_f16();
  t_vceqh_f16();
  t_vceqzh_f16();
  t_vcgeh_f16();
  t_vcgezh_f16();
  t_vcgth_f16();
  t_vcgtzh_f16();
  t_vcleh_f16();
  t_vclezh_f16();
  t_vclth_f16();
  t_vcltzh_f16();
  t_vcvt_n_f16_s16();
  t_vcvtah_s16_f16();
  t_vcvth_f16_s16();
  t_vcvth_n_f16_s16();
  t_vcvtmh_s16_f16();
  t_vcvtnh_s16_f16();
  t_vcvtph_s16_f16();
  t_vdivh_f16();
  t_vdupb_lane_p8();
  t_vdupb_laneq_p8();
  t_vdupd_lane_f64();
  t_vdupd_laneq_f64();
  t_vduph_lane_f16();
  t_vduph_laneq_f16();
  t_vdups_lane_f32();
  t_vdups_laneq_f32();
  t_vfma_lane_f16();
  t_vfma_laneq_f16();
  t_vfmad_lane_f64();
  t_vfmad_laneq_f64();
  t_vfmah_f16();
  t_vfmah_lane_f16();
  t_vfmah_laneq_f16();
  t_vfmas_lane_f32();
  t_vfmas_laneq_f32();
  t_vfms_lane_f16();
  t_vfms_laneq_f16();
  t_vfmsd_lane_f64();
  t_vfmsd_laneq_f64();
  t_vfmsh_f16();
  t_vfmsh_lane_f16();
  t_vfmsh_laneq_f16();
  t_vfmss_lane_f32();
  t_vfmss_laneq_f32();
  t_vld1_dup_f16();
  t_vld1_f16_x2();
  t_vld1_f16_x3();
  t_vld1_f16_x4();
  t_vld1_f32_x2();
  t_vld1_f32_x3();
  t_vld1_f32_x4();
  t_vld1_f64_x2();
  t_vld1_f64_x3();
  t_vld1_f64_x4();
  t_vld1_p16_x2();
  t_vld1_p16_x3();
  t_vld1_p16_x4();
  t_vld1_p64_x2();
  t_vld1_p64_x3();
  t_vld1_p64_x4();
  t_vld1_p8_x2();
  t_vld1_p8_x3();
  t_vld1_p8_x4();
  t_vld1q_s16_x2();
  t_vld1q_s16_x3();
  t_vld1q_s16_x4();
  t_vld1q_s32_x2();
  t_vld1q_s32_x3();
  t_vld1q_s32_x4();
  t_vld1q_s64_x2();
  t_vld1q_s64_x3();
  t_vld1q_s64_x4();
  t_vld1q_s8_x2();
  t_vld1q_s8_x3();
  t_vld1q_s8_x4();
  t_vld1q_u16_x2();
  t_vld1q_u16_x3();
  t_vld1q_u16_x4();
  t_vld1q_u32_x2();
  t_vld1q_u32_x3();
  t_vld1q_u32_x4();
  t_vld1q_u64_x2();
  t_vld1q_u64_x3();
  t_vld1q_u64_x4();
  t_vld1q_u8_x2();
  t_vld1q_u8_x3();
  t_vld1q_u8_x4();
  t_vld2_dup_f16();
  t_vld2_lane_f16();
  t_vld3_dup_f16();
  t_vld3_f16();
  t_vld3_lane_f16();
  t_vld4_dup_f16();
  t_vld4_f16();
  t_vld4_lane_f16();
  t_vldrq_p128();
  t_vluti2_lane_f16();
  t_vluti2_laneq_f16();
  t_vluti4q_lane_f16_x2();
  t_vluti4q_lane_p16_x2();
  t_vluti4q_lane_p8();
  t_vluti4q_lane_s16_x2();
  t_vluti4q_lane_u16_x2();
  t_vluti4q_laneq_f16_x2();
  t_vluti4q_laneq_p16_x2();
  t_vluti4q_laneq_p8();
  t_vluti4q_laneq_s16_x2();
  t_vluti4q_laneq_u16_x2();
  t_vmaxh_f16();
  t_vmaxnmh_f16();
  t_vminh_f16();
  t_vminnmh_f16();
  t_vmul_lane_f64();
  t_vmul_laneq_f64();
  t_vmulh_f16();
  t_vmulxh_lane_f16();
  t_vmulxh_laneq_f16();
  t_vnegh_f16();
  t_vqdmlalh_lane_s16();
  t_vqdmlalh_laneq_s16();
  t_vqdmlals_lane_s32();
  t_vqdmlals_laneq_s32();
  t_vqdmlslh_lane_s16();
  t_vqdmlslh_laneq_s16();
  t_vqdmlsls_lane_s32();
  t_vqdmlsls_laneq_s32();
  t_vqdmulh_lane_s16();
  t_vqdmulh_laneq_s16();
  t_vqrdmulh_lane_s16();
  t_vqrdmulh_laneq_s16();
  t_vqrshrn_high_n_s16();
  t_vqrshrn_n_s16();
  t_vqrshrun_high_n_s16();
  t_vqrshrun_n_s16();
  t_vqshl_n_s16();
  t_vqshld_n_s64();
  t_vqshlu_n_s16();
  t_vqshlud_n_s64();
  t_vqshrn_high_n_s16();
  t_vqshrn_n_s16();
  t_vqshrun_high_n_s16();
  t_vqshrun_n_s16();
  t_vrecpsh_f16();
  t_vrndah_f16();
  t_vrndh_f16();
  t_vrndih_f16();
  t_vrndmh_f16();
  t_vrndnh_f16();
  t_vrndph_f16();
  t_vrndxh_f16();
  t_vrshr_n_s16();
  t_vrshrd_n_s64();
  t_vrshrn_high_n_s16();
  t_vrshrn_n_s16();
  t_vrsra_n_s16();
  t_vrsrad_n_s64();
  t_vshld_n_s64();
  t_vshrd_n_s64();
  t_vshrn_high_n_s16();
  t_vshrn_n_s16();
  t_vsli_n_p16();
  t_vsqrth_f16();
  t_vsra_n_s16();
  t_vsrad_n_s64();
  t_vsri_n_p16();
  t_vst1_f16_x2();
  t_vst1_f16_x3();
  t_vst1_f16_x4();
  t_vst1_f32_x2();
  t_vst1_f32_x3();
  t_vst1_f32_x4();
  t_vst1_f64_x2();
  t_vst1_f64_x3();
  t_vst1_f64_x4();
  t_vst1_p16_x2();
  t_vst1_p16_x3();
  t_vst1_p16_x4();
  t_vst1_p64_x2();
  t_vst1_p64_x3();
  t_vst1_p64_x4();
  t_vst1_p8_x2();
  t_vst1_p8_x3();
  t_vst1_p8_x4();
  t_vst1q_s16_x2();
  t_vst1q_s16_x3();
  t_vst1q_s16_x4();
  t_vst1q_s32_x2();
  t_vst1q_s32_x3();
  t_vst1q_s32_x4();
  t_vst1q_s64_x2();
  t_vst1q_s64_x3();
  t_vst1q_s64_x4();
  t_vst1q_s8_x2();
  t_vst1q_s8_x3();
  t_vst1q_s8_x4();
  t_vst1q_u16_x2();
  t_vst1q_u16_x3();
  t_vst1q_u16_x4();
  t_vst1q_u32_x2();
  t_vst1q_u32_x3();
  t_vst1q_u32_x4();
  t_vst1q_u64_x2();
  t_vst1q_u64_x3();
  t_vst1q_u64_x4();
  t_vst1q_u8_x2();
  t_vst1q_u8_x3();
  t_vst1q_u8_x4();
  t_vst2_lane_f16();
  t_vst3_f16();
  t_vst3_lane_f16();
  t_vst4_f16();
  t_vst4_lane_f16();
  t_vstrq_p128();
  t_vsubh_f16();
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(aarch64_unstable_target_feature)]
// CHECK-NEXT: #![feature(stdarch_neon_f16)]
// CHECK-NEXT: #![feature(stdarch_neon_feat_lut)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int32x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i32, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int64x2x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i64, 2>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint32x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u32, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint64x2x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 2>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float16x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f16, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x2x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 2>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float64x1x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f64, 1>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<i8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int16x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<i16, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int32x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<i32, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int64x2x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<i64, 2>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint16x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint32x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u32, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint64x2x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 2>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float16x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<f16, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x2x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 2>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float64x1x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<f64, 1>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<i8, 16>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int16x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<i16, 8>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int32x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<i32, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int64x2x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<i64, 2>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint16x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint32x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u32, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint64x2x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 2>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float16x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<f16, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x2x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 2>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float64x1x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<f64, 1>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly8x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly16x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly64x1x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 1>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly8x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly16x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly64x1x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 1>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly8x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly16x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly64x1x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u64, 1>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut pool: [u8; 8192] = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut cursor: u32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn take(p: *mut (), n: u32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         cursor = cursor.wrapping_mul(1103515245).wrapping_add(12345) % 4096;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(pool) as *mut u8).add(cursor as usize) as *const u8,
// CHECK-NEXT:             p as *mut u8,
// CHECK-NEXT:             n as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const u8, p: *const (), n: u32) {
// CHECK-NEXT:     let b: *const u8 = p as *const u8;
// CHECK-NEXT:     let mut h: u32 = 2166136261;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         h = (h ^ unsafe { *b.add(i as usize) as u32 }).wrapping_mul(16777619);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x\n".as_ptr(), name, h) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vabsh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vabsh_f16(a0) };
// CHECK-NEXT:     dump(c"vabsh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vaddh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vaddh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vaddh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcageh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcageh_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcageh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcagth_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcagth_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcagth_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcaleh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcaleh_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcaleh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcalth_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcalth_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcalth_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vceqh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vceqh_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vceqzh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vceqzh_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqzh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcgeh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcgeh_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgeh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcgezh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcgezh_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgezh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcgth_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcgth_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgth_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcgtzh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcgtzh_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgtzh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcleh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcleh_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcleh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vclezh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vclezh_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vclezh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vclth_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vclth_f16(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vclth_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcltzh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: u16 = unsafe { core::arch::aarch64::vcltzh_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcltzh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvt_n_f16_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_n_f16_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvt_n_f16_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvtah_s16_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: i16 = unsafe { core::arch::aarch64::vcvtah_s16_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvtah_s16_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvth_f16_s16() {
// CHECK-NEXT:     let mut a0: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vcvth_f16_s16(a0) };
// CHECK-NEXT:     dump(c"vcvth_f16_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvth_n_f16_s16() {
// CHECK-NEXT:     let mut a0: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vcvth_n_f16_s16::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvth_n_f16_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvtmh_s16_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: i16 = unsafe { core::arch::aarch64::vcvtmh_s16_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvtmh_s16_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvtnh_s16_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: i16 = unsafe { core::arch::aarch64::vcvtnh_s16_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvtnh_s16_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vcvtph_s16_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: i16 = unsafe { core::arch::aarch64::vcvtph_s16_f16(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvtph_s16_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i16>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vdivh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vdivh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vdivh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupb_lane_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupb_lane_p8::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupb_lane_p8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupb_laneq_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupb_laneq_p8::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::poly8x16_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupb_laneq_p8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupd_lane_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupd_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupd_lane_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupd_laneq_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupd_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupd_laneq_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vduph_lane_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vduph_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vduph_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vduph_laneq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vduph_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vduph_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdups_lane_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdups_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdups_lane_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdups_laneq_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdups_laneq_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdups_laneq_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfma_lane_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfma_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfma_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfma_laneq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfma_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfma_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmad_lane_f64() {
// CHECK-NEXT:     let mut a0: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmad_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmad_lane_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmad_laneq_f64() {
// CHECK-NEXT:     let mut a0: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmad_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmad_laneq_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmah_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vfmah_f16(a0, a1, a2) };
// CHECK-NEXT:     dump(c"vfmah_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmah_lane_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmah_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmah_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmah_laneq_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmah_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmah_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmas_lane_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmas_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmas_lane_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmas_laneq_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmas_laneq_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmas_laneq_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfms_lane_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut i1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(i1) as *mut (), 8u32);
// CHECK-NEXT:     let a1: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     i1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut i2: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(i2) as *mut (), 8u32);
// CHECK-NEXT:     let a2: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     i2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfms_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfms_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfms_laneq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut i1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(i1) as *mut (), 8u32);
// CHECK-NEXT:     let a1: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     i1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut i2: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(i2) as *mut (), 16u32);
// CHECK-NEXT:     let a2: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     i2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfms_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfms_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmsd_lane_f64() {
// CHECK-NEXT:     let mut a0: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmsd_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmsd_lane_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmsd_laneq_f64() {
// CHECK-NEXT:     let mut a0: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmsd_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmsd_laneq_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmsh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vfmsh_f16(a0, a1, a2) };
// CHECK-NEXT:     dump(c"vfmsh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmsh_lane_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmsh_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmsh_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vfmsh_laneq_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmsh_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmsh_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmss_lane_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmss_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmss_lane_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vfmss_laneq_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vfmss_laneq_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vfmss_laneq_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_dup_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1_dup_f16(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_dup_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x2_t, float16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f16_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x3_t, float16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f16_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x4_t, float16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f16_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float32x2x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2x2_t, float32x2x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f32_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f32_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float32x2x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2x3_t, float32x2x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f32_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f32_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float32x2x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2x4_t, float32x2x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f32_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f32_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float64x1x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1x2_t, float64x1x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f64_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f64_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float64x1x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1x3_t, float64x1x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f64_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f64_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_f64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float64x1x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1x4_t, float64x1x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f64_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_f64_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x4x2_t, poly16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p16_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x4x3_t, poly16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p16_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x4x4_t, poly16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p16_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly64x1x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly64x1x2_t, poly64x1x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p64_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p64_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly64x1x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly64x1x3_t, poly64x1x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p64_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p64_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly64x1x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly64x1x4_t, poly64x1x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p64_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p64_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x2_t, poly8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p8_x2((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p8_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x3_t, poly8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p8_x3((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p8_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_p8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: poly8x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x4_t, poly8x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_p8_x4((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_p8_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8x2_t, int16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8x3_t, int16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8x4_t, int16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int32x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4x2_t, int32x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s32_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int32x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4x3_t, int32x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s32_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int32x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4x4_t, int32x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s32_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int64x2x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2x2_t, int64x2x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s64_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s64_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int64x2x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2x3_t, int64x2x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s64_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s64_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int64x2x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2x4_t, int64x2x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s64_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const i64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s64_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16x2_t, int8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s8_x2((a0.0.as_mut_ptr() as *mut ()) as *const i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s8_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16x3_t, int8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s8_x3((a0.0.as_mut_ptr() as *mut ()) as *const i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s8_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_s8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: int8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16x4_t, int8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s8_x4((a0.0.as_mut_ptr() as *mut ()) as *const i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_s8_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, uint16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x3_t, uint16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x4_t, uint16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint32x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4x2_t, uint32x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u32_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u32_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint32x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4x3_t, uint32x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u32_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u32_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint32x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4x4_t, uint32x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u32_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u32_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint64x2x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2x2_t, uint64x2x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u64_x2(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u64_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint64x2x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2x3_t, uint64x2x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u64_x3(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u64_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint64x2x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2x4_t, uint64x2x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u64_x4(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u64_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, uint8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x2((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u8_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, uint8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x3((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u8_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_u8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: uint8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, uint8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x4((a0.0.as_mut_ptr() as *mut ()) as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u8_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2_dup_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x2_t, float16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_dup_f16(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_dup_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: float16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x2_t, float16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:                 core::mem::transmute::<float16x4x2_t, core::arch::aarch64::float16x4x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_dup_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x3_t, float16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_dup_f16(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_dup_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x3_t, float16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_f16((a0.0.as_mut_ptr() as *mut ()) as *const f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     let mut r: float16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x3_t, float16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:                 core::mem::transmute::<float16x4x3_t, core::arch::aarch64::float16x4x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_dup_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x4_t, float16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_dup_f16(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_dup_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: float16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x4_t, float16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_f16((a0.0.as_mut_ptr() as *mut ()) as *const f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: float16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4x4_t, float16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 (a0.0.as_mut_ptr() as *mut ()) as *const f16,
// CHECK-NEXT:                 core::mem::transmute::<float16x4x4_t, core::arch::aarch64::float16x4x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vldrq_p128() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut r: u128 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vldrq_p128((a0.0.as_mut_ptr() as *mut ()) as *const u128)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vldrq_p128".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u128>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti2_lane_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti2_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vluti2_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti2_laneq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti2_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vluti2_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_lane_f16_x2() {
// CHECK-NEXT:     let mut a0: float16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_lane_f16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<float16x8x2_t, core::arch::aarch64::float16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_lane_f16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_lane_p16_x2() {
// CHECK-NEXT:     let mut a0: poly16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_lane_p16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<poly16x8x2_t, core::arch::aarch64::poly16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_lane_p16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_lane_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_lane_p8::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::poly8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vluti4q_lane_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_lane_s16_x2() {
// CHECK-NEXT:     let mut a0: int16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_lane_s16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<int16x8x2_t, core::arch::aarch64::int16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_lane_s16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_lane_u16_x2() {
// CHECK-NEXT:     let mut a0: uint16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_lane_u16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<uint16x8x2_t, core::arch::aarch64::uint16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_lane_u16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_laneq_f16_x2() {
// CHECK-NEXT:     let mut a0: float16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_laneq_f16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<float16x8x2_t, core::arch::aarch64::float16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_laneq_f16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_laneq_p16_x2() {
// CHECK-NEXT:     let mut a0: poly16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_laneq_p16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<poly16x8x2_t, core::arch::aarch64::poly16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_laneq_p16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_laneq_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_laneq_p8::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::poly8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vluti4q_laneq_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_laneq_s16_x2() {
// CHECK-NEXT:     let mut a0: int16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_laneq_s16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<int16x8x2_t, core::arch::aarch64::int16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_laneq_s16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,lut")]
// CHECK-NEXT: unsafe fn t_vluti4q_laneq_u16_x2() {
// CHECK-NEXT:     let mut a0: uint16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vluti4q_laneq_u16_x2::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<uint16x8x2_t, core::arch::aarch64::uint16x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vluti4q_laneq_u16_x2".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vmaxh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vmaxh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vmaxh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vmaxnmh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vmaxnmh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vmaxnmh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vminh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vminh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vminh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vminnmh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vminnmh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vminnmh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vmul_lane_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 1> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_lane_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vmul_laneq_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 1> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_laneq_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vmulh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vmulh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vmulh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vmulxh_lane_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vmulxh_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                 a1,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmulxh_lane_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vmulxh_laneq_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f16 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vmulxh_laneq_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 a1,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmulxh_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vnegh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vnegh_f16(a0) };
// CHECK-NEXT:     dump(c"vnegh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlalh_lane_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: i32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlalh_lane_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlalh_lane_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlalh_laneq_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: i32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlalh_laneq_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlalh_laneq_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlals_lane_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlals_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlals_lane_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlals_laneq_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlals_laneq_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlals_laneq_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlslh_lane_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: i32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlslh_lane_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlslh_lane_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlslh_laneq_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: i32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlslh_laneq_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlslh_laneq_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlsls_lane_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlsls_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlsls_lane_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlsls_laneq_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqdmlsls_laneq_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:             a0,
// CHECK-NEXT:             a1,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                 a2,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlsls_laneq_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmulh_lane_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmulh_lane_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmulh_lane_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmulh_laneq_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmulh_laneq_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmulh_laneq_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrdmulh_lane_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqrdmulh_lane_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrdmulh_lane_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrdmulh_laneq_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqrdmulh_laneq_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrdmulh_laneq_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrshrn_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshrn_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrshrn_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrshrn_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshrn_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrshrun_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshrun_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqrshrun_high_n_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         16u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqrshrun_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshrun_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrshrun_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshl_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqshl_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshl_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshld_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqshld_n_s64::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqshld_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshlu_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqshlu_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshlu_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshlud_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vqshlud_n_s64::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqshlud_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshrn_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrn_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrn_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshrn_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrn_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshrun_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrun_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrun_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqshrun_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrun_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrun_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrecpsh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrecpsh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vrecpsh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndah_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndah_f16(a0) };
// CHECK-NEXT:     dump(c"vrndah_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndh_f16(a0) };
// CHECK-NEXT:     dump(c"vrndh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndih_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndih_f16(a0) };
// CHECK-NEXT:     dump(c"vrndih_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndmh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndmh_f16(a0) };
// CHECK-NEXT:     dump(c"vrndmh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndnh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndnh_f16(a0) };
// CHECK-NEXT:     dump(c"vrndnh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndph_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndph_f16(a0) };
// CHECK-NEXT:     dump(c"vrndph_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vrndxh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vrndxh_f16(a0) };
// CHECK-NEXT:     dump(c"vrndxh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrshr_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrshr_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshr_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrshrd_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vrshrd_n_s64::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vrshrd_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrshrn_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vrshrn_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshrn_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrshrn_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrshrn_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrsra_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrsra_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsra_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrsrad_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vrsrad_n_s64::<{ (1i32) as i32 }>(a0, a1)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vrsrad_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vshld_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshld_n_s64::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vshld_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vshrd_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshrd_n_s64::<{ (1i32) as i32 }>(a0)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vshrd_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vshrn_high_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vshrn_high_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vshrn_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vshrn_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vshrn_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsli_n_p16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsli_n_p16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::poly16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::poly16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsli_n_p16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vsqrth_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vsqrth_f16(a0) };
// CHECK-NEXT:     dump(c"vsqrth_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsra_n_s16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsra_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsra_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsrad_n_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vsrad_n_s64::<{ (1i32) as i32 }>(a0, a1)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vsrad_n_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsri_n_p16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsri_n_p16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::poly16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::poly16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsri_n_p16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f16_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x2_t, core::arch::aarch64::float16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f16_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f16_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x3_t, core::arch::aarch64::float16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f16_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f16_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x4_t, core::arch::aarch64::float16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f16_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float32x2x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f32_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f32,
// CHECK-NEXT:             core::mem::transmute::<float32x2x2_t, core::arch::aarch64::float32x2x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f32_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float32x2x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f32_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f32,
// CHECK-NEXT:             core::mem::transmute::<float32x2x3_t, core::arch::aarch64::float32x2x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f32_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float32x2x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f32_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f32,
// CHECK-NEXT:             core::mem::transmute::<float32x2x4_t, core::arch::aarch64::float32x2x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f32_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float64x1x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f64_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f64,
// CHECK-NEXT:             core::mem::transmute::<float64x1x2_t, core::arch::aarch64::float64x1x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f64_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float64x1x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f64_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f64,
// CHECK-NEXT:             core::mem::transmute::<float64x1x3_t, core::arch::aarch64::float64x1x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f64_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_f64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float64x1x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_f64_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f64,
// CHECK-NEXT:             core::mem::transmute::<float64x1x4_t, core::arch::aarch64::float64x1x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_f64_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p16_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<poly16x4x2_t, core::arch::aarch64::poly16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p16_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p16_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<poly16x4x3_t, core::arch::aarch64::poly16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p16_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p16_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<poly16x4x4_t, core::arch::aarch64::poly16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p16_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly64x1x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p64_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<poly64x1x2_t, core::arch::aarch64::poly64x1x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p64_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly64x1x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p64_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<poly64x1x3_t, core::arch::aarch64::poly64x1x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p64_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly64x1x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p64_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<poly64x1x4_t, core::arch::aarch64::poly64x1x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p64_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p8_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<poly8x8x2_t, core::arch::aarch64::poly8x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p8_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p8_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<poly8x8x3_t, core::arch::aarch64::poly8x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p8_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_p8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: poly8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_p8_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<poly8x8x4_t, core::arch::aarch64::poly8x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_p8_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s16_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i16,
// CHECK-NEXT:             core::mem::transmute::<int16x8x2_t, core::arch::aarch64::int16x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s16_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s16_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i16,
// CHECK-NEXT:             core::mem::transmute::<int16x8x3_t, core::arch::aarch64::int16x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s16_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s16_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i16,
// CHECK-NEXT:             core::mem::transmute::<int16x8x4_t, core::arch::aarch64::int16x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s16_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int32x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s32_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i32,
// CHECK-NEXT:             core::mem::transmute::<int32x4x2_t, core::arch::aarch64::int32x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s32_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int32x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s32_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i32,
// CHECK-NEXT:             core::mem::transmute::<int32x4x3_t, core::arch::aarch64::int32x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s32_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int32x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s32_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i32,
// CHECK-NEXT:             core::mem::transmute::<int32x4x4_t, core::arch::aarch64::int32x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s32_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int64x2x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s64_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i64,
// CHECK-NEXT:             core::mem::transmute::<int64x2x2_t, core::arch::aarch64::int64x2x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s64_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int64x2x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s64_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i64,
// CHECK-NEXT:             core::mem::transmute::<int64x2x3_t, core::arch::aarch64::int64x2x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s64_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int64x2x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s64_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i64,
// CHECK-NEXT:             core::mem::transmute::<int64x2x4_t, core::arch::aarch64::int64x2x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s64_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s8_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<int8x16x2_t, core::arch::aarch64::int8x16x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s8_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s8_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<int8x16x3_t, core::arch::aarch64::int8x16x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s8_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_s8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: int8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_s8_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<int8x16x4_t, core::arch::aarch64::int8x16x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_s8_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u16_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<uint16x8x2_t, core::arch::aarch64::uint16x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u16_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u16_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<uint16x8x3_t, core::arch::aarch64::uint16x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u16_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u16_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<uint16x8x4_t, core::arch::aarch64::uint16x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u16_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u32_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint32x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u32_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u32,
// CHECK-NEXT:             core::mem::transmute::<uint32x4x2_t, core::arch::aarch64::uint32x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u32_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u32_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint32x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u32_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u32,
// CHECK-NEXT:             core::mem::transmute::<uint32x4x3_t, core::arch::aarch64::uint32x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u32_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u32_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint32x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u32_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u32,
// CHECK-NEXT:             core::mem::transmute::<uint32x4x4_t, core::arch::aarch64::uint32x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u32_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u64_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint64x2x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u64_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<uint64x2x2_t, core::arch::aarch64::uint64x2x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u64_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u64_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint64x2x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u64_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<uint64x2x3_t, core::arch::aarch64::uint64x2x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u64_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u64_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint64x2x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u64_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<uint64x2x4_t, core::arch::aarch64::uint64x2x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u64_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u8_x2() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x2(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<uint8x16x2_t, core::arch::aarch64::uint8x16x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u8_x2.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u8_x3() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x3(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<uint8x16x3_t, core::arch::aarch64::uint8x16x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u8_x3.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_u8_x4() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: uint8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x4(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<uint8x16x4_t, core::arch::aarch64::uint8x16x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_u8_x4.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst2_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x2_t, core::arch::aarch64::float16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst2_lane_f16.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_f16(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x3_t, core::arch::aarch64::float16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3_f16.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x3_t, core::arch::aarch64::float16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3_lane_f16.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_f16(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x4_t, core::arch::aarch64::float16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4_f16.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4_lane_f16() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: float16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_lane_f16::<{ (1i32) as i32 }>(
// CHECK-NEXT:             (a0.0.as_mut_ptr() as *mut ()) as *mut f16,
// CHECK-NEXT:             core::mem::transmute::<float16x4x4_t, core::arch::aarch64::float16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4_lane_f16.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vstrq_p128() {
// CHECK-NEXT:     let mut a0: __SlateAlign16<[u8; 128]> = __SlateAlign16([0u8; 128]);
// CHECK-NEXT:     take(a0.0.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 128]>() as u32);
// CHECK-NEXT:     let mut a1: u128 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u128>() as u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vstrq_p128((a0.0.as_mut_ptr() as *mut ()) as *mut u128, a1)
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vstrq_p128.a0".as_ptr(),
// CHECK-NEXT:         a0.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 128]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,fp16")]
// CHECK-NEXT: unsafe fn t_vsubh_f16() {
// CHECK-NEXT:     let mut a0: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: f16 = 0 as f16;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 2u32);
// CHECK-NEXT:     let mut r: f16 = unsafe { core::arch::aarch64::vsubh_f16(a0, a1) };
// CHECK-NEXT:     dump(c"vsubh_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut s: u32 = (argc as u32).wrapping_mul(2463534242);
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64) < (core::mem::size_of::<[u8; 8192]>() as u64) {
// CHECK-NEXT:         s ^= s << 13i32;
// CHECK-NEXT:         s ^= s >> 17i32;
// CHECK-NEXT:         s ^= s << 5i32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             pool[i as usize] = (s >> 7i32) as u8;
// CHECK-NEXT:         }
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { t_vabsh_f16() };
// CHECK-NEXT:     unsafe { t_vaddh_f16() };
// CHECK-NEXT:     unsafe { t_vcageh_f16() };
// CHECK-NEXT:     unsafe { t_vcagth_f16() };
// CHECK-NEXT:     unsafe { t_vcaleh_f16() };
// CHECK-NEXT:     unsafe { t_vcalth_f16() };
// CHECK-NEXT:     unsafe { t_vceqh_f16() };
// CHECK-NEXT:     unsafe { t_vceqzh_f16() };
// CHECK-NEXT:     unsafe { t_vcgeh_f16() };
// CHECK-NEXT:     unsafe { t_vcgezh_f16() };
// CHECK-NEXT:     unsafe { t_vcgth_f16() };
// CHECK-NEXT:     unsafe { t_vcgtzh_f16() };
// CHECK-NEXT:     unsafe { t_vcleh_f16() };
// CHECK-NEXT:     unsafe { t_vclezh_f16() };
// CHECK-NEXT:     unsafe { t_vclth_f16() };
// CHECK-NEXT:     unsafe { t_vcltzh_f16() };
// CHECK-NEXT:     unsafe { t_vcvt_n_f16_s16() };
// CHECK-NEXT:     unsafe { t_vcvtah_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvth_f16_s16() };
// CHECK-NEXT:     unsafe { t_vcvth_n_f16_s16() };
// CHECK-NEXT:     unsafe { t_vcvtmh_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtnh_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtph_s16_f16() };
// CHECK-NEXT:     unsafe { t_vdivh_f16() };
// CHECK-NEXT:     unsafe { t_vdupb_lane_p8() };
// CHECK-NEXT:     unsafe { t_vdupb_laneq_p8() };
// CHECK-NEXT:     unsafe { t_vdupd_lane_f64() };
// CHECK-NEXT:     unsafe { t_vdupd_laneq_f64() };
// CHECK-NEXT:     unsafe { t_vduph_lane_f16() };
// CHECK-NEXT:     unsafe { t_vduph_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vdups_lane_f32() };
// CHECK-NEXT:     unsafe { t_vdups_laneq_f32() };
// CHECK-NEXT:     unsafe { t_vfma_lane_f16() };
// CHECK-NEXT:     unsafe { t_vfma_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vfmad_lane_f64() };
// CHECK-NEXT:     unsafe { t_vfmad_laneq_f64() };
// CHECK-NEXT:     unsafe { t_vfmah_f16() };
// CHECK-NEXT:     unsafe { t_vfmah_lane_f16() };
// CHECK-NEXT:     unsafe { t_vfmah_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vfmas_lane_f32() };
// CHECK-NEXT:     unsafe { t_vfmas_laneq_f32() };
// CHECK-NEXT:     unsafe { t_vfms_lane_f16() };
// CHECK-NEXT:     unsafe { t_vfms_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vfmsd_lane_f64() };
// CHECK-NEXT:     unsafe { t_vfmsd_laneq_f64() };
// CHECK-NEXT:     unsafe { t_vfmsh_f16() };
// CHECK-NEXT:     unsafe { t_vfmsh_lane_f16() };
// CHECK-NEXT:     unsafe { t_vfmsh_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vfmss_lane_f32() };
// CHECK-NEXT:     unsafe { t_vfmss_laneq_f32() };
// CHECK-NEXT:     unsafe { t_vld1_dup_f16() };
// CHECK-NEXT:     unsafe { t_vld1_f16_x2() };
// CHECK-NEXT:     unsafe { t_vld1_f16_x3() };
// CHECK-NEXT:     unsafe { t_vld1_f16_x4() };
// CHECK-NEXT:     unsafe { t_vld1_f32_x2() };
// CHECK-NEXT:     unsafe { t_vld1_f32_x3() };
// CHECK-NEXT:     unsafe { t_vld1_f32_x4() };
// CHECK-NEXT:     unsafe { t_vld1_f64_x2() };
// CHECK-NEXT:     unsafe { t_vld1_f64_x3() };
// CHECK-NEXT:     unsafe { t_vld1_f64_x4() };
// CHECK-NEXT:     unsafe { t_vld1_p16_x2() };
// CHECK-NEXT:     unsafe { t_vld1_p16_x3() };
// CHECK-NEXT:     unsafe { t_vld1_p16_x4() };
// CHECK-NEXT:     unsafe { t_vld1_p64_x2() };
// CHECK-NEXT:     unsafe { t_vld1_p64_x3() };
// CHECK-NEXT:     unsafe { t_vld1_p64_x4() };
// CHECK-NEXT:     unsafe { t_vld1_p8_x2() };
// CHECK-NEXT:     unsafe { t_vld1_p8_x3() };
// CHECK-NEXT:     unsafe { t_vld1_p8_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_s16_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_s16_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_s16_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_s32_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_s32_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_s32_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_s64_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_s64_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_s64_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_s8_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_s8_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_s8_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_u16_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_u16_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_u16_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_u32_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_u32_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_u32_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_u64_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_u64_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_u64_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_u8_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_u8_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_u8_x4() };
// CHECK-NEXT:     unsafe { t_vld2_dup_f16() };
// CHECK-NEXT:     unsafe { t_vld2_lane_f16() };
// CHECK-NEXT:     unsafe { t_vld3_dup_f16() };
// CHECK-NEXT:     unsafe { t_vld3_f16() };
// CHECK-NEXT:     unsafe { t_vld3_lane_f16() };
// CHECK-NEXT:     unsafe { t_vld4_dup_f16() };
// CHECK-NEXT:     unsafe { t_vld4_f16() };
// CHECK-NEXT:     unsafe { t_vld4_lane_f16() };
// CHECK-NEXT:     unsafe { t_vldrq_p128() };
// CHECK-NEXT:     unsafe { t_vluti2_lane_f16() };
// CHECK-NEXT:     unsafe { t_vluti2_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vluti4q_lane_f16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_lane_p16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_lane_p8() };
// CHECK-NEXT:     unsafe { t_vluti4q_lane_s16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_lane_u16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_laneq_f16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_laneq_p16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_laneq_p8() };
// CHECK-NEXT:     unsafe { t_vluti4q_laneq_s16_x2() };
// CHECK-NEXT:     unsafe { t_vluti4q_laneq_u16_x2() };
// CHECK-NEXT:     unsafe { t_vmaxh_f16() };
// CHECK-NEXT:     unsafe { t_vmaxnmh_f16() };
// CHECK-NEXT:     unsafe { t_vminh_f16() };
// CHECK-NEXT:     unsafe { t_vminnmh_f16() };
// CHECK-NEXT:     unsafe { t_vmul_lane_f64() };
// CHECK-NEXT:     unsafe { t_vmul_laneq_f64() };
// CHECK-NEXT:     unsafe { t_vmulh_f16() };
// CHECK-NEXT:     unsafe { t_vmulxh_lane_f16() };
// CHECK-NEXT:     unsafe { t_vmulxh_laneq_f16() };
// CHECK-NEXT:     unsafe { t_vnegh_f16() };
// CHECK-NEXT:     unsafe { t_vqdmlalh_lane_s16() };
// CHECK-NEXT:     unsafe { t_vqdmlalh_laneq_s16() };
// CHECK-NEXT:     unsafe { t_vqdmlals_lane_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlals_laneq_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlslh_lane_s16() };
// CHECK-NEXT:     unsafe { t_vqdmlslh_laneq_s16() };
// CHECK-NEXT:     unsafe { t_vqdmlsls_lane_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlsls_laneq_s32() };
// CHECK-NEXT:     unsafe { t_vqdmulh_lane_s16() };
// CHECK-NEXT:     unsafe { t_vqdmulh_laneq_s16() };
// CHECK-NEXT:     unsafe { t_vqrdmulh_lane_s16() };
// CHECK-NEXT:     unsafe { t_vqrdmulh_laneq_s16() };
// CHECK-NEXT:     unsafe { t_vqrshrn_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vqrshrn_n_s16() };
// CHECK-NEXT:     unsafe { t_vqrshrun_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vqrshrun_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshl_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshld_n_s64() };
// CHECK-NEXT:     unsafe { t_vqshlu_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshlud_n_s64() };
// CHECK-NEXT:     unsafe { t_vqshrn_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshrn_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshrun_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vqshrun_n_s16() };
// CHECK-NEXT:     unsafe { t_vrecpsh_f16() };
// CHECK-NEXT:     unsafe { t_vrndah_f16() };
// CHECK-NEXT:     unsafe { t_vrndh_f16() };
// CHECK-NEXT:     unsafe { t_vrndih_f16() };
// CHECK-NEXT:     unsafe { t_vrndmh_f16() };
// CHECK-NEXT:     unsafe { t_vrndnh_f16() };
// CHECK-NEXT:     unsafe { t_vrndph_f16() };
// CHECK-NEXT:     unsafe { t_vrndxh_f16() };
// CHECK-NEXT:     unsafe { t_vrshr_n_s16() };
// CHECK-NEXT:     unsafe { t_vrshrd_n_s64() };
// CHECK-NEXT:     unsafe { t_vrshrn_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vrshrn_n_s16() };
// CHECK-NEXT:     unsafe { t_vrsra_n_s16() };
// CHECK-NEXT:     unsafe { t_vrsrad_n_s64() };
// CHECK-NEXT:     unsafe { t_vshld_n_s64() };
// CHECK-NEXT:     unsafe { t_vshrd_n_s64() };
// CHECK-NEXT:     unsafe { t_vshrn_high_n_s16() };
// CHECK-NEXT:     unsafe { t_vshrn_n_s16() };
// CHECK-NEXT:     unsafe { t_vsli_n_p16() };
// CHECK-NEXT:     unsafe { t_vsqrth_f16() };
// CHECK-NEXT:     unsafe { t_vsra_n_s16() };
// CHECK-NEXT:     unsafe { t_vsrad_n_s64() };
// CHECK-NEXT:     unsafe { t_vsri_n_p16() };
// CHECK-NEXT:     unsafe { t_vst1_f16_x2() };
// CHECK-NEXT:     unsafe { t_vst1_f16_x3() };
// CHECK-NEXT:     unsafe { t_vst1_f16_x4() };
// CHECK-NEXT:     unsafe { t_vst1_f32_x2() };
// CHECK-NEXT:     unsafe { t_vst1_f32_x3() };
// CHECK-NEXT:     unsafe { t_vst1_f32_x4() };
// CHECK-NEXT:     unsafe { t_vst1_f64_x2() };
// CHECK-NEXT:     unsafe { t_vst1_f64_x3() };
// CHECK-NEXT:     unsafe { t_vst1_f64_x4() };
// CHECK-NEXT:     unsafe { t_vst1_p16_x2() };
// CHECK-NEXT:     unsafe { t_vst1_p16_x3() };
// CHECK-NEXT:     unsafe { t_vst1_p16_x4() };
// CHECK-NEXT:     unsafe { t_vst1_p64_x2() };
// CHECK-NEXT:     unsafe { t_vst1_p64_x3() };
// CHECK-NEXT:     unsafe { t_vst1_p64_x4() };
// CHECK-NEXT:     unsafe { t_vst1_p8_x2() };
// CHECK-NEXT:     unsafe { t_vst1_p8_x3() };
// CHECK-NEXT:     unsafe { t_vst1_p8_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_s16_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_s16_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_s16_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_s32_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_s32_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_s32_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_s64_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_s64_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_s64_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_s8_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_s8_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_s8_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_u16_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_u16_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_u16_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_u32_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_u32_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_u32_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_u64_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_u64_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_u64_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_u8_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_u8_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_u8_x4() };
// CHECK-NEXT:     unsafe { t_vst2_lane_f16() };
// CHECK-NEXT:     unsafe { t_vst3_f16() };
// CHECK-NEXT:     unsafe { t_vst3_lane_f16() };
// CHECK-NEXT:     unsafe { t_vst4_f16() };
// CHECK-NEXT:     unsafe { t_vst4_lane_f16() };
// CHECK-NEXT:     unsafe { t_vstrq_p128() };
// CHECK-NEXT:     unsafe { t_vsubh_f16() };
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
