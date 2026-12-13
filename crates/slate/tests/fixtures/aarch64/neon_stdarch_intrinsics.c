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
__attribute__((target("fullfp16,neon"))) static void t_vabdq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vabdq_f16(a0, a1);
  dump("vabdq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcageq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vcageq_f16(a0, a1);
  dump("vcageq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcagtq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vcagtq_f16(a0, a1);
  dump("vcagtq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcaleq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vcaleq_f16(a0, a1);
  dump("vcaleq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcaltq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vcaltq_f16(a0, a1);
  dump("vcaltq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vceqzq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vceqzq_f16(a0);
  dump("vceqzq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcgezq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcgezq_f16(a0);
  dump("vcgezq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcgtzq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcgtzq_f16(a0);
  dump("vcgtzq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vclezq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vclezq_f16(a0);
  dump("vclezq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcltzq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcltzq_f16(a0);
  dump("vcltzq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtq_f16_u16(void) {
  uint16x8_t a0; take(&a0, sizeof a0);
  float16x8_t r = vcvtq_f16_u16(a0);
  dump("vcvtq_f16_u16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtq_s16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  int16x8_t r = vcvtq_s16_f16(a0);
  dump("vcvtq_s16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtq_u16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcvtq_u16_f16(a0);
  dump("vcvtq_u16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtaq_s16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  int16x8_t r = vcvtaq_s16_f16(a0);
  dump("vcvtaq_s16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtaq_u16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcvtaq_u16_f16(a0);
  dump("vcvtaq_u16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtmq_s16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  int16x8_t r = vcvtmq_s16_f16(a0);
  dump("vcvtmq_s16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtmq_u16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcvtmq_u16_f16(a0);
  dump("vcvtmq_u16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtnq_s16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  int16x8_t r = vcvtnq_s16_f16(a0);
  dump("vcvtnq_s16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtnq_u16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcvtnq_u16_f16(a0);
  dump("vcvtnq_u16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtpq_s16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  int16x8_t r = vcvtpq_s16_f16(a0);
  dump("vcvtpq_s16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vcvtpq_u16_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vcvtpq_u16_f16(a0);
  dump("vcvtpq_u16_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vpadd_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16x4_t r = vpadd_f16(a0, a1);
  dump("vpadd_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vpmax_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16x4_t r = vpmax_f16(a0, a1);
  dump("vpmax_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vpmin_f16(void) {
  float16x4_t a0; take(&a0, sizeof a0);
  float16x4_t a1; take(&a1, sizeof a1);
  float16x4_t r = vpmin_f16(a0, a1);
  dump("vpmin_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vrecpeq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t r = vrecpeq_f16(a0);
  dump("vrecpeq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vrsqrteq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t r = vrsqrteq_f16(a0);
  dump("vrsqrteq_f16", &r, sizeof r);
}
__attribute__((target("i8mm,neon"))) static void t_vmmlaq_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  uint8x16_t a2; take(&a2, sizeof a2);
  uint32x4_t r = vmmlaq_u32(a0, a1, a2);
  dump("vmmlaq_u32", &r, sizeof r);
}
__attribute__((target("i8mm,neon"))) static void t_vusdotq_s32(void) {
  int32x4_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  int8x16_t a2; take(&a2, sizeof a2);
  int32x4_t r = vusdotq_s32(a0, a1, a2);
  dump("vusdotq_s32", &r, sizeof r);
}
__attribute__((target("i8mm,neon"))) static void t_vusmmlaq_s32(void) {
  int32x4_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  int8x16_t a2; take(&a2, sizeof a2);
  int32x4_t r = vusmmlaq_s32(a0, a1, a2);
  dump("vusmmlaq_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vadd_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  poly8x8_t r = vadd_p8(a0, a1);
  dump("vadd_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vaddhn_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  uint32x4_t a1; take(&a1, sizeof a1);
  uint16x4_t r = vaddhn_u32(a0, a1);
  dump("vaddhn_u32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vclzq_u8(void) {
  uint8x16_t a0; take(&a0, sizeof a0);
  uint8x16_t r = vclzq_u8(a0);
  dump("vclzq_u8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_f32_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  float32x4_t r = vcvtq_f32_u32(a0);
  dump("vcvtq_f32_u32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_s32_f32(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  int32x4_t r = vcvtq_s32_f32(a0);
  dump("vcvtq_s32_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_u32_f32(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  uint32x4_t r = vcvtq_u32_f32(a0);
  dump("vcvtq_u32_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vpadalq_u8(void) {
  uint16x8_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  uint16x8_t r = vpadalq_u8(a0, a1);
  dump("vpadalq_u8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vpaddlq_u8(void) {
  uint8x16_t a0; take(&a0, sizeof a0);
  uint16x8_t r = vpaddlq_u8(a0);
  dump("vpaddlq_u8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlal_s32(void) {
  int64x2_t a0; take(&a0, sizeof a0);
  int32x2_t a1; take(&a1, sizeof a1);
  int32x2_t a2; take(&a2, sizeof a2);
  int64x2_t r = vqdmlal_s32(a0, a1, a2);
  dump("vqdmlal_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlsl_s32(void) {
  int64x2_t a0; take(&a0, sizeof a0);
  int32x2_t a1; take(&a1, sizeof a1);
  int32x2_t a2; take(&a2, sizeof a2);
  int64x2_t r = vqdmlsl_s32(a0, a1, a2);
  dump("vqdmlsl_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vraddhn_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  uint32x4_t a1; take(&a1, sizeof a1);
  uint16x4_t r = vraddhn_u32(a0, a1);
  dump("vraddhn_u32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrsubhn_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  uint32x4_t a1; take(&a1, sizeof a1);
  uint16x4_t r = vrsubhn_u32(a0, a1);
  dump("vrsubhn_u32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsubhn_u32(void) {
  uint32x4_t a0; take(&a0, sizeof a0);
  uint32x4_t a1; take(&a1, sizeof a1);
  uint16x4_t r = vsubhn_u32(a0, a1);
  dump("vsubhn_u32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbl1_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly8x8_t r = vtbl1_p8(a0, a1);
  dump("vtbl1_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbl2_p8(void) {
  poly8x8x2_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly8x8_t r = vtbl2_p8(a0, a1);
  dump("vtbl2_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbl3_p8(void) {
  poly8x8x3_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly8x8_t r = vtbl3_p8(a0, a1);
  dump("vtbl3_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbl4_p8(void) {
  poly8x8x4_t a0; take(&a0, sizeof a0);
  uint8x8_t a1; take(&a1, sizeof a1);
  poly8x8_t r = vtbl4_p8(a0, a1);
  dump("vtbl4_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbx1_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vtbx1_p8(a0, a1, a2);
  dump("vtbx1_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbx2_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8x2_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vtbx2_p8(a0, a1, a2);
  dump("vtbx2_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbx3_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8x3_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vtbx3_p8(a0, a1, a2);
  dump("vtbx3_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtbx4_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8x4_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vtbx4_p8(a0, a1, a2);
  dump("vtbx4_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtrn_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  poly8x8x2_t r = vtrn_p8(a0, a1);
  dump("vtrn_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtst_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  uint8x8_t r = vtst_p8(a0, a1);
  dump("vtst_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vuzp_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  poly8x8x2_t r = vuzp_p8(a0, a1);
  dump("vuzp_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vzip_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t a1; take(&a1, sizeof a1);
  poly8x8x2_t r = vzip_p8(a0, a1);
  dump("vzip_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrndns_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t r = vrndns_f32(a0);
  dump("vrndns_f32", &r, sizeof r);
}
__attribute__((target("fp8,neon"))) static void t_vscale_f32(void) {
  float32x2_t a0; take(&a0, sizeof a0);
  int32x2_t a1; take(&a1, sizeof a1);
  float32x2_t r = vscale_f32(a0, a1);
  dump("vscale_f32", &r, sizeof r);
}
__attribute__((target("neon,faminmax"))) static void t_vamaxq_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  float64x2_t a1; take(&a1, sizeof a1);
  float64x2_t r = vamaxq_f64(a0, a1);
  dump("vamaxq_f64", &r, sizeof r);
}
__attribute__((target("neon,faminmax"))) static void t_vaminq_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  float64x2_t a1; take(&a1, sizeof a1);
  float64x2_t r = vaminq_f64(a0, a1);
  dump("vaminq_f64", &r, sizeof r);
}
__attribute__((target("fp16fml,neon"))) static void t_vfmlalq_high_f16(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float32x4_t r = vfmlalq_high_f16(a0, a1, a2);
  dump("vfmlalq_high_f16", &r, sizeof r);
}
__attribute__((target("fp16fml,neon"))) static void t_vfmlalq_low_f16(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float32x4_t r = vfmlalq_low_f16(a0, a1, a2);
  dump("vfmlalq_low_f16", &r, sizeof r);
}
__attribute__((target("fp16fml,neon"))) static void t_vfmlslq_high_f16(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float32x4_t r = vfmlslq_high_f16(a0, a1, a2);
  dump("vfmlslq_high_f16", &r, sizeof r);
}
__attribute__((target("fp16fml,neon"))) static void t_vfmlslq_low_f16(void) {
  float32x4_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t a2; take(&a2, sizeof a2);
  float32x4_t r = vfmlslq_low_f16(a0, a1, a2);
  dump("vfmlslq_low_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vmulxq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vmulxq_f16(a0, a1);
  dump("vmulxq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vpmaxnmq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vpmaxnmq_f16(a0, a1);
  dump("vpmaxnmq_f16", &r, sizeof r);
}
__attribute__((target("fullfp16,neon"))) static void t_vpminnmq_f16(void) {
  float16x8_t a0; take(&a0, sizeof a0);
  float16x8_t a1; take(&a1, sizeof a1);
  float16x8_t r = vpminnmq_f16(a0, a1);
  dump("vpminnmq_f16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vaddd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vaddd_u64(a0, a1);
  dump("vaddd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vceqd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vceqd_u64(a0, a1);
  dump("vceqd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vceqs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  uint32_t r = vceqs_f32(a0, a1);
  dump("vceqs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vceqzd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t r = vceqzd_u64(a0);
  dump("vceqzd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vceqzs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  uint32_t r = vceqzs_f32(a0);
  dump("vceqzs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcged_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t a1; take(&a1, sizeof a1);
  uint64_t r = vcged_s64(a0, a1);
  dump("vcged_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcges_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  uint32_t r = vcges_f32(a0, a1);
  dump("vcges_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgezd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  uint64_t r = vcgezd_s64(a0);
  dump("vcgezd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgezs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  uint32_t r = vcgezs_f32(a0);
  dump("vcgezs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgtd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t a1; take(&a1, sizeof a1);
  uint64_t r = vcgtd_s64(a0, a1);
  dump("vcgtd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgts_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  uint32_t r = vcgts_f32(a0, a1);
  dump("vcgts_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgtzd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  uint64_t r = vcgtzd_s64(a0);
  dump("vcgtzd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcgtzs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  uint32_t r = vcgtzs_f32(a0);
  dump("vcgtzs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcled_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vcled_u64(a0, a1);
  dump("vcled_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcles_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  uint32_t r = vcles_f32(a0, a1);
  dump("vcles_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vclezd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  uint64_t r = vclezd_s64(a0);
  dump("vclezd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vclezs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  uint32_t r = vclezs_f32(a0);
  dump("vclezs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcltd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vcltd_u64(a0, a1);
  dump("vcltd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vclts_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  uint32_t r = vclts_f32(a0, a1);
  dump("vclts_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcltzd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  uint64_t r = vcltzd_s64(a0);
  dump("vcltzd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcltzs_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  uint32_t r = vcltzs_f32(a0);
  dump("vcltzs_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvts_f32_s32(void) {
  int32_t a0; take(&a0, sizeof a0);
  float32_t r = vcvts_f32_s32(a0);
  dump("vcvts_f32_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtd_f64_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  float64_t r = vcvtd_f64_s64(a0);
  dump("vcvtd_f64_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_f64_u64(void) {
  uint64x2_t a0; take(&a0, sizeof a0);
  float64x2_t r = vcvtq_f64_u64(a0);
  dump("vcvtq_f64_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_s64_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  int64x2_t r = vcvtq_s64_f64(a0);
  dump("vcvtq_s64_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtq_u64_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  uint64x2_t r = vcvtq_u64_f64(a0);
  dump("vcvtq_u64_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcvtx_f32_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  float32x2_t r = vcvtx_f32_f64(a0);
  dump("vcvtx_f32_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vmul_n_f64(void) {
  float64x1_t a0; take(&a0, sizeof a0);
  float64_t a1; take(&a1, sizeof a1);
  float64x1_t r = vmul_n_f64(a0, a1);
  dump("vmul_n_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vnegd_s64(void) {
  int64_t a0; take(&a0, sizeof a0);
  int64_t r = vnegd_s64(a0);
  dump("vnegd_s64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vpaddd_f64(void) {
  float64x2_t a0; take(&a0, sizeof a0);
  float64_t r = vpaddd_f64(a0);
  dump("vpaddd_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vpadds_f32(void) {
  float32x2_t a0; take(&a0, sizeof a0);
  float32_t r = vpadds_f32(a0);
  dump("vpadds_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlals_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlals_s32(a0, a1, a2);
  dump("vqdmlals_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlalh_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlalh_s16(a0, a1, a2);
  dump("vqdmlalh_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlsls_s32(void) {
  int64_t a0; take(&a0, sizeof a0);
  int32_t a1; take(&a1, sizeof a1);
  int32_t a2; take(&a2, sizeof a2);
  int64_t r = vqdmlsls_s32(a0, a1, a2);
  dump("vqdmlsls_s32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqdmlslh_s16(void) {
  int32_t a0; take(&a0, sizeof a0);
  int16_t a1; take(&a1, sizeof a1);
  int16_t a2; take(&a2, sizeof a2);
  int32_t r = vqdmlslh_s16(a0, a1, a2);
  dump("vqdmlslh_s16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqtbx1_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x16_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vqtbx1_p8(a0, a1, a2);
  dump("vqtbx1_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqtbx2_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x16x2_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vqtbx2_p8(a0, a1, a2);
  dump("vqtbx2_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqtbx3_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x16x3_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vqtbx3_p8(a0, a1, a2);
  dump("vqtbx3_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vqtbx4_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x16x4_t a1; take(&a1, sizeof a1);
  uint8x8_t a2; take(&a2, sizeof a2);
  poly8x8_t r = vqtbx4_p8(a0, a1, a2);
  dump("vqtbx4_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrbit_p8(void) {
  poly8x8_t a0; take(&a0, sizeof a0);
  poly8x8_t r = vrbit_p8(a0);
  dump("vrbit_p8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrecpsd_f64(void) {
  float64_t a0; take(&a0, sizeof a0);
  float64_t a1; take(&a1, sizeof a1);
  float64_t r = vrecpsd_f64(a0, a1);
  dump("vrecpsd_f64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vrecpss_f32(void) {
  float32_t a0; take(&a0, sizeof a0);
  float32_t a1; take(&a1, sizeof a1);
  float32_t r = vrecpss_f32(a0, a1);
  dump("vrecpss_f32", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsqaddq_u8(void) {
  uint8x16_t a0; take(&a0, sizeof a0);
  int8x16_t a1; take(&a1, sizeof a1);
  uint8x16_t r = vsqaddq_u8(a0, a1);
  dump("vsqaddq_u8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsubd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vsubd_u64(a0, a1);
  dump("vsubd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vtstd_u64(void) {
  uint64_t a0; take(&a0, sizeof a0);
  uint64_t a1; take(&a1, sizeof a1);
  uint64_t r = vtstd_u64(a0, a1);
  dump("vtstd_u64", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vuqaddq_s8(void) {
  int8x16_t a0; take(&a0, sizeof a0);
  uint8x16_t a1; take(&a1, sizeof a1);
  int8x16_t r = vuqaddq_s8(a0, a1);
  dump("vuqaddq_s8", &r, sizeof r);
}
int main(int argc, char **argv) {
  (void)argv;
  unsigned s = (unsigned)argc * 2463534242u;
  for (unsigned i = 0; i < sizeof pool; i++) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    pool[i] = (unsigned char)(s >> 7);
  }
  t_vabdq_f16();
  t_vcageq_f16();
  t_vcagtq_f16();
  t_vcaleq_f16();
  t_vcaltq_f16();
  t_vceqzq_f16();
  t_vcgezq_f16();
  t_vcgtzq_f16();
  t_vclezq_f16();
  t_vcltzq_f16();
  t_vcvtq_f16_u16();
  t_vcvtq_s16_f16();
  t_vcvtq_u16_f16();
  t_vcvtaq_s16_f16();
  t_vcvtaq_u16_f16();
  t_vcvtmq_s16_f16();
  t_vcvtmq_u16_f16();
  t_vcvtnq_s16_f16();
  t_vcvtnq_u16_f16();
  t_vcvtpq_s16_f16();
  t_vcvtpq_u16_f16();
  t_vpadd_f16();
  t_vpmax_f16();
  t_vpmin_f16();
  t_vrecpeq_f16();
  t_vrsqrteq_f16();
  t_vmmlaq_u32();
  t_vusdotq_s32();
  t_vusmmlaq_s32();
  t_vadd_p8();
  t_vaddhn_u32();
  t_vclzq_u8();
  t_vcvtq_f32_u32();
  t_vcvtq_s32_f32();
  t_vcvtq_u32_f32();
  t_vpadalq_u8();
  t_vpaddlq_u8();
  t_vqdmlal_s32();
  t_vqdmlsl_s32();
  t_vraddhn_u32();
  t_vrsubhn_u32();
  t_vsubhn_u32();
  t_vtbl1_p8();
  t_vtbl2_p8();
  t_vtbl3_p8();
  t_vtbl4_p8();
  t_vtbx1_p8();
  t_vtbx2_p8();
  t_vtbx3_p8();
  t_vtbx4_p8();
  t_vtrn_p8();
  t_vtst_p8();
  t_vuzp_p8();
  t_vzip_p8();
  t_vrndns_f32();
  t_vscale_f32();
  t_vamaxq_f64();
  t_vaminq_f64();
  t_vfmlalq_high_f16();
  t_vfmlalq_low_f16();
  t_vfmlslq_high_f16();
  t_vfmlslq_low_f16();
  t_vmulxq_f16();
  t_vpmaxnmq_f16();
  t_vpminnmq_f16();
  t_vaddd_u64();
  t_vceqd_u64();
  t_vceqs_f32();
  t_vceqzd_u64();
  t_vceqzs_f32();
  t_vcged_s64();
  t_vcges_f32();
  t_vcgezd_s64();
  t_vcgezs_f32();
  t_vcgtd_s64();
  t_vcgts_f32();
  t_vcgtzd_s64();
  t_vcgtzs_f32();
  t_vcled_u64();
  t_vcles_f32();
  t_vclezd_s64();
  t_vclezs_f32();
  t_vcltd_u64();
  t_vclts_f32();
  t_vcltzd_s64();
  t_vcltzs_f32();
  t_vcvts_f32_s32();
  t_vcvtd_f64_s64();
  t_vcvtq_f64_u64();
  t_vcvtq_s64_f64();
  t_vcvtq_u64_f64();
  t_vcvtx_f32_f64();
  t_vmul_n_f64();
  t_vnegd_s64();
  t_vpaddd_f64();
  t_vpadds_f32();
  t_vqdmlals_s32();
  t_vqdmlalh_s16();
  t_vqdmlsls_s32();
  t_vqdmlslh_s16();
  t_vqtbx1_p8();
  t_vqtbx2_p8();
  t_vqtbx3_p8();
  t_vqtbx4_p8();
  t_vrbit_p8();
  t_vrecpsd_f64();
  t_vrecpss_f32();
  t_vsqaddq_u8();
  t_vsubd_u64();
  t_vtstd_u64();
  t_vuqaddq_s8();
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(aarch64_unstable_target_feature)]
// CHECK-NEXT: #![feature(faminmax)]
// CHECK-NEXT: #![feature(stdarch_neon_fp8)]
// CHECK-NEXT: #![feature(stdarch_neon_i8mm)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly8x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct poly8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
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
// CHECK-NEXT: struct poly8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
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
// CHECK-NEXT: struct poly8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 4],
// CHECK-NEXT: }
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
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vabdq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vabdq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vabdq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcageq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcageq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcageq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcagtq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcagtq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcagtq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcaleq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcaleq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcaleq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcaltq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcaltq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcaltq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vceqzq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vceqzq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vceqzq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcgezq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcgezq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcgezq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcgtzq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcgtzq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcgtzq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vclezq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vclezq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vclezq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcltzq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcltzq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcltzq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_f16_u16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f16_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f16_u16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_s16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_u16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_u16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_u16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtaq_s16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtaq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtaq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtaq_u16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtaq_u16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtaq_u16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtmq_s16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtmq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtmq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtmq_u16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtmq_u16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtmq_u16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtnq_s16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtnq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtnq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtnq_u16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtnq_u16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtnq_u16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtpq_s16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtpq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtpq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vcvtpq_u16_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtpq_u16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtpq_u16_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vpadd_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpadd_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpadd_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vpmax_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpmax_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpmax_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vpmin_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpmin_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpmin_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vrecpeq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrecpeq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrecpeq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vrsqrteq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrsqrteq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsqrteq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "i8mm,neon")]
// CHECK-NEXT: unsafe fn t_vmmlaq_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmmlaq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmmlaq_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "i8mm,neon")]
// CHECK-NEXT: unsafe fn t_vusdotq_s32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vusdotq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vusdotq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "i8mm,neon")]
// CHECK-NEXT: unsafe fn t_vusmmlaq_s32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vusmmlaq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vusmmlaq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vadd_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vadd_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vadd_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vaddhn_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vaddhn_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vaddhn_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vclzq_u8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vclzq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vclzq_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_f32_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f32_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f32_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_s32_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s32_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_s32_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_u32_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_u32_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_u32_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vpadalq_u8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpadalq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpadalq_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vpaddlq_u8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpaddlq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpaddlq_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlal_s32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmlal_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmlal_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlsl_s32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmlsl_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmlsl_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vraddhn_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vraddhn_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vraddhn_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrsubhn_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrsubhn_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsubhn_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsubhn_u32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsubhn_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsubhn_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbl1_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl1_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl1_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbl2_p8() {
// CHECK-NEXT:     let mut a0: poly8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl2_p8(
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x2_t, core::arch::aarch64::poly8x8x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl2_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbl3_p8() {
// CHECK-NEXT:     let mut a0: poly8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 24u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl3_p8(
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x3_t, core::arch::aarch64::poly8x8x3_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl3_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbl4_p8() {
// CHECK-NEXT:     let mut a0: poly8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 32u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl4_p8(
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x4_t, core::arch::aarch64::poly8x8x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl4_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbx1_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx1_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx1_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbx2_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx2_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x2_t, core::arch::aarch64::poly8x8x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx2_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbx3_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx3_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x3_t, core::arch::aarch64::poly8x8x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx3_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtbx4_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx4_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x8x4_t, core::arch::aarch64::poly8x8x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx4_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtrn_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: poly8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x2_t, poly8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vtrn_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtrn_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtst_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtst_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtst_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vuzp_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: poly8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x2_t, poly8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vuzp_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vuzp_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vzip_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: poly8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8x2_t, poly8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vzip_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vzip_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrndns_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: f32 = unsafe { core::arch::aarch64::vrndns_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vrndns_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp8,neon")]
// CHECK-NEXT: unsafe fn t_vscale_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vscale_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vscale_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,faminmax")]
// CHECK-NEXT: unsafe fn t_vamaxq_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vamaxq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vamaxq_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,faminmax")]
// CHECK-NEXT: unsafe fn t_vaminq_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vaminq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vaminq_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fhm,neon")]
// CHECK-NEXT: unsafe fn t_vfmlalq_high_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlalq_high_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmlalq_high_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fhm,neon")]
// CHECK-NEXT: unsafe fn t_vfmlalq_low_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlalq_low_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmlalq_low_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fhm,neon")]
// CHECK-NEXT: unsafe fn t_vfmlslq_high_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlslq_high_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmlslq_high_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fhm,neon")]
// CHECK-NEXT: unsafe fn t_vfmlslq_low_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlslq_low_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmlslq_low_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vmulxq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vmulxq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmulxq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vpmaxnmq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpmaxnmq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpmaxnmq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: unsafe fn t_vpminnmq_f16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<f16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpminnmq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpminnmq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vaddd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vaddd_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vaddd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vceqd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vceqd_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vceqs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vceqs_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vceqzd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vceqzd_u64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqzd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vceqzs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vceqzs_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vceqzs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcged_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcged_s64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcged_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcges_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcges_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcges_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgezd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcgezd_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgezd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgezs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcgezs_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgezs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgtd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcgtd_s64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgtd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgts_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcgts_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgts_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgtzd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcgtzd_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgtzd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcgtzs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcgtzs_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcgtzs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcled_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcled_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcled_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcles_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcles_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcles_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vclezd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vclezd_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vclezd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vclezs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vclezs_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vclezs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcltd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcltd_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcltd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vclts_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vclts_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vclts_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcltzd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vcltzd_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcltzd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcltzs_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: u32 = unsafe { core::arch::aarch64::vcltzs_f32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcltzs_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvts_f32_s32() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut r: f32 = unsafe { core::arch::aarch64::vcvts_f32_s32(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvts_f32_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtd_f64_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: f64 = unsafe { core::arch::aarch64::vcvtd_f64_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vcvtd_f64_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_f64_u64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f64_u64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f64_u64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_s64_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s64_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_s64_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtq_u64_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_u64_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_u64_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcvtx_f32_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtx_f32_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtx_f32_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vmul_n_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 1> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 1> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_n_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 a1,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_n_f64".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vnegd_s64() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe { core::arch::aarch64::vnegd_s64(a0) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vnegd_s64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vpaddd_f64() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: f64 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vpaddd_f64(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vpaddd_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vpadds_f32() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<f32, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: f32 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vpadds_f32(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vpadds_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlals_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe { core::arch::aarch64::vqdmlals_s32(a0, a1, a2) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlals_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlalh_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut r: i32 = unsafe { core::arch::aarch64::vqdmlalh_s16(a0, a1, a2) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlalh_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlsls_s32() {
// CHECK-NEXT:     let mut a0: i64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i64>() as u32);
// CHECK-NEXT:     let mut a1: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a2: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut r: i64 = unsafe { core::arch::aarch64::vqdmlsls_s32(a0, a1, a2) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlsls_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqdmlslh_s16() {
// CHECK-NEXT:     let mut a0: i32 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<i32>() as u32);
// CHECK-NEXT:     let mut a1: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut a2: i16 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), core::mem::size_of::<i16>() as u32);
// CHECK-NEXT:     let mut r: i32 = unsafe { core::arch::aarch64::vqdmlslh_s16(a0, a1, a2) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmlslh_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<i32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqtbx1_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx1_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::poly8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx1_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqtbx2_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx2_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x16x2_t, core::arch::aarch64::poly8x16x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx2_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqtbx3_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx3_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x16x3_t, core::arch::aarch64::poly8x16x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx3_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vqtbx4_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: poly8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx4_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<poly8x16x4_t, core::arch::aarch64::poly8x16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx4_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrbit_p8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrbit_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrbit_p8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrecpsd_f64() {
// CHECK-NEXT:     let mut a0: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut a1: f64 = 0 as f64;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f64>() as u32);
// CHECK-NEXT:     let mut r: f64 = unsafe { core::arch::aarch64::vrecpsd_f64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vrecpsd_f64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vrecpss_f32() {
// CHECK-NEXT:     let mut a0: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut a1: f32 = 0 as f32;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<f32>() as u32);
// CHECK-NEXT:     let mut r: f32 = unsafe { core::arch::aarch64::vrecpss_f32(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vrecpss_f32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<f32>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsqaddq_u8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vsqaddq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsqaddq_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsubd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vsubd_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vsubd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vtstd_u64() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut a1: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: u64 = unsafe { core::arch::aarch64::vtstd_u64(a0, a1) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vtstd_u64".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u64>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vuqaddq_s8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vuqaddq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     a0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vuqaddq_s8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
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
// CHECK-NEXT:     unsafe { t_vabdq_f16() };
// CHECK-NEXT:     unsafe { t_vcageq_f16() };
// CHECK-NEXT:     unsafe { t_vcagtq_f16() };
// CHECK-NEXT:     unsafe { t_vcaleq_f16() };
// CHECK-NEXT:     unsafe { t_vcaltq_f16() };
// CHECK-NEXT:     unsafe { t_vceqzq_f16() };
// CHECK-NEXT:     unsafe { t_vcgezq_f16() };
// CHECK-NEXT:     unsafe { t_vcgtzq_f16() };
// CHECK-NEXT:     unsafe { t_vclezq_f16() };
// CHECK-NEXT:     unsafe { t_vcltzq_f16() };
// CHECK-NEXT:     unsafe { t_vcvtq_f16_u16() };
// CHECK-NEXT:     unsafe { t_vcvtq_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtq_u16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtaq_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtaq_u16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtmq_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtmq_u16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtnq_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtnq_u16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtpq_s16_f16() };
// CHECK-NEXT:     unsafe { t_vcvtpq_u16_f16() };
// CHECK-NEXT:     unsafe { t_vpadd_f16() };
// CHECK-NEXT:     unsafe { t_vpmax_f16() };
// CHECK-NEXT:     unsafe { t_vpmin_f16() };
// CHECK-NEXT:     unsafe { t_vrecpeq_f16() };
// CHECK-NEXT:     unsafe { t_vrsqrteq_f16() };
// CHECK-NEXT:     unsafe { t_vmmlaq_u32() };
// CHECK-NEXT:     unsafe { t_vusdotq_s32() };
// CHECK-NEXT:     unsafe { t_vusmmlaq_s32() };
// CHECK-NEXT:     unsafe { t_vadd_p8() };
// CHECK-NEXT:     unsafe { t_vaddhn_u32() };
// CHECK-NEXT:     unsafe { t_vclzq_u8() };
// CHECK-NEXT:     unsafe { t_vcvtq_f32_u32() };
// CHECK-NEXT:     unsafe { t_vcvtq_s32_f32() };
// CHECK-NEXT:     unsafe { t_vcvtq_u32_f32() };
// CHECK-NEXT:     unsafe { t_vpadalq_u8() };
// CHECK-NEXT:     unsafe { t_vpaddlq_u8() };
// CHECK-NEXT:     unsafe { t_vqdmlal_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlsl_s32() };
// CHECK-NEXT:     unsafe { t_vraddhn_u32() };
// CHECK-NEXT:     unsafe { t_vrsubhn_u32() };
// CHECK-NEXT:     unsafe { t_vsubhn_u32() };
// CHECK-NEXT:     unsafe { t_vtbl1_p8() };
// CHECK-NEXT:     unsafe { t_vtbl2_p8() };
// CHECK-NEXT:     unsafe { t_vtbl3_p8() };
// CHECK-NEXT:     unsafe { t_vtbl4_p8() };
// CHECK-NEXT:     unsafe { t_vtbx1_p8() };
// CHECK-NEXT:     unsafe { t_vtbx2_p8() };
// CHECK-NEXT:     unsafe { t_vtbx3_p8() };
// CHECK-NEXT:     unsafe { t_vtbx4_p8() };
// CHECK-NEXT:     unsafe { t_vtrn_p8() };
// CHECK-NEXT:     unsafe { t_vtst_p8() };
// CHECK-NEXT:     unsafe { t_vuzp_p8() };
// CHECK-NEXT:     unsafe { t_vzip_p8() };
// CHECK-NEXT:     unsafe { t_vrndns_f32() };
// CHECK-NEXT:     unsafe { t_vscale_f32() };
// CHECK-NEXT:     unsafe { t_vamaxq_f64() };
// CHECK-NEXT:     unsafe { t_vaminq_f64() };
// CHECK-NEXT:     unsafe { t_vfmlalq_high_f16() };
// CHECK-NEXT:     unsafe { t_vfmlalq_low_f16() };
// CHECK-NEXT:     unsafe { t_vfmlslq_high_f16() };
// CHECK-NEXT:     unsafe { t_vfmlslq_low_f16() };
// CHECK-NEXT:     unsafe { t_vmulxq_f16() };
// CHECK-NEXT:     unsafe { t_vpmaxnmq_f16() };
// CHECK-NEXT:     unsafe { t_vpminnmq_f16() };
// CHECK-NEXT:     unsafe { t_vaddd_u64() };
// CHECK-NEXT:     unsafe { t_vceqd_u64() };
// CHECK-NEXT:     unsafe { t_vceqs_f32() };
// CHECK-NEXT:     unsafe { t_vceqzd_u64() };
// CHECK-NEXT:     unsafe { t_vceqzs_f32() };
// CHECK-NEXT:     unsafe { t_vcged_s64() };
// CHECK-NEXT:     unsafe { t_vcges_f32() };
// CHECK-NEXT:     unsafe { t_vcgezd_s64() };
// CHECK-NEXT:     unsafe { t_vcgezs_f32() };
// CHECK-NEXT:     unsafe { t_vcgtd_s64() };
// CHECK-NEXT:     unsafe { t_vcgts_f32() };
// CHECK-NEXT:     unsafe { t_vcgtzd_s64() };
// CHECK-NEXT:     unsafe { t_vcgtzs_f32() };
// CHECK-NEXT:     unsafe { t_vcled_u64() };
// CHECK-NEXT:     unsafe { t_vcles_f32() };
// CHECK-NEXT:     unsafe { t_vclezd_s64() };
// CHECK-NEXT:     unsafe { t_vclezs_f32() };
// CHECK-NEXT:     unsafe { t_vcltd_u64() };
// CHECK-NEXT:     unsafe { t_vclts_f32() };
// CHECK-NEXT:     unsafe { t_vcltzd_s64() };
// CHECK-NEXT:     unsafe { t_vcltzs_f32() };
// CHECK-NEXT:     unsafe { t_vcvts_f32_s32() };
// CHECK-NEXT:     unsafe { t_vcvtd_f64_s64() };
// CHECK-NEXT:     unsafe { t_vcvtq_f64_u64() };
// CHECK-NEXT:     unsafe { t_vcvtq_s64_f64() };
// CHECK-NEXT:     unsafe { t_vcvtq_u64_f64() };
// CHECK-NEXT:     unsafe { t_vcvtx_f32_f64() };
// CHECK-NEXT:     unsafe { t_vmul_n_f64() };
// CHECK-NEXT:     unsafe { t_vnegd_s64() };
// CHECK-NEXT:     unsafe { t_vpaddd_f64() };
// CHECK-NEXT:     unsafe { t_vpadds_f32() };
// CHECK-NEXT:     unsafe { t_vqdmlals_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlalh_s16() };
// CHECK-NEXT:     unsafe { t_vqdmlsls_s32() };
// CHECK-NEXT:     unsafe { t_vqdmlslh_s16() };
// CHECK-NEXT:     unsafe { t_vqtbx1_p8() };
// CHECK-NEXT:     unsafe { t_vqtbx2_p8() };
// CHECK-NEXT:     unsafe { t_vqtbx3_p8() };
// CHECK-NEXT:     unsafe { t_vqtbx4_p8() };
// CHECK-NEXT:     unsafe { t_vrbit_p8() };
// CHECK-NEXT:     unsafe { t_vrecpsd_f64() };
// CHECK-NEXT:     unsafe { t_vrecpss_f32() };
// CHECK-NEXT:     unsafe { t_vsqaddq_u8() };
// CHECK-NEXT:     unsafe { t_vsubd_u64() };
// CHECK-NEXT:     unsafe { t_vtstd_u64() };
// CHECK-NEXT:     unsafe { t_vuqaddq_s8() };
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
