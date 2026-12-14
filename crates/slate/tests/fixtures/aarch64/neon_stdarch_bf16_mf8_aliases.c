#include <arm_neon.h>
#include <stdio.h>
#include <string.h>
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
__attribute__((target("neon,bf16"))) static void t_vcopy_lane_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16x4_t a2; take(&a2, sizeof a2);
  bfloat16x4_t r = vcopy_lane_bf16(a0, 1, a2, 1);
  dump("vcopy_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcopy_lane_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8x8_t a2; take(&a2, sizeof a2);
  mfloat8x8_t r = vcopy_lane_mf8(a0, 1, a2, 1);
  dump("vcopy_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vcopy_laneq_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16x8_t a2; take(&a2, sizeof a2);
  bfloat16x4_t r = vcopy_laneq_bf16(a0, 1, a2, 1);
  dump("vcopy_laneq_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcopy_laneq_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8x16_t a2; take(&a2, sizeof a2);
  mfloat8x8_t r = vcopy_laneq_mf8(a0, 1, a2, 1);
  dump("vcopy_laneq_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vcopyq_lane_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16x4_t a2; take(&a2, sizeof a2);
  bfloat16x8_t r = vcopyq_lane_bf16(a0, 1, a2, 1);
  dump("vcopyq_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcopyq_lane_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8x8_t a2; take(&a2, sizeof a2);
  mfloat8x16_t r = vcopyq_lane_mf8(a0, 1, a2, 1);
  dump("vcopyq_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vcopyq_laneq_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16x8_t a2; take(&a2, sizeof a2);
  bfloat16x8_t r = vcopyq_laneq_bf16(a0, 1, a2, 1);
  dump("vcopyq_laneq_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcopyq_laneq_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8x16_t a2; take(&a2, sizeof a2);
  mfloat8x16_t r = vcopyq_laneq_mf8(a0, 1, a2, 1);
  dump("vcopyq_laneq_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vcreate_bf16(void) {
  uint64_t a0; take(&a0, sizeof a0);
  bfloat16x4_t r = vcreate_bf16(a0);
  dump("vcreate_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vcreate_mf8(void) {
  uint64_t a0; take(&a0, sizeof a0);
  mfloat8x8_t r = vcreate_mf8(a0);
  dump("vcreate_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vdup_lane_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16x4_t r = vdup_lane_bf16(a0, 1);
  dump("vdup_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdup_lane_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8x8_t r = vdup_lane_mf8(a0, 1);
  dump("vdup_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vdup_laneq_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16x4_t r = vdup_laneq_bf16(a0, 1);
  dump("vdup_laneq_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdup_laneq_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8x8_t r = vdup_laneq_mf8(a0, 1);
  dump("vdup_laneq_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupb_lane_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8_t r = vdupb_lane_mf8(a0, 1);
  dump("vdupb_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupb_laneq_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8_t r = vdupb_laneq_mf8(a0, 1);
  dump("vdupb_laneq_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vduph_lane_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16_t r = vduph_lane_bf16(a0, 1);
  dump("vduph_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vduph_laneq_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16_t r = vduph_laneq_bf16(a0, 1);
  dump("vduph_laneq_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vdupq_lane_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16x8_t r = vdupq_lane_bf16(a0, 1);
  dump("vdupq_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupq_lane_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8x16_t r = vdupq_lane_mf8(a0, 1);
  dump("vdupq_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vdupq_laneq_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16x8_t r = vdupq_laneq_bf16(a0, 1);
  dump("vdupq_laneq_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vdupq_laneq_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8x16_t r = vdupq_laneq_mf8(a0, 1);
  dump("vdupq_laneq_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vext_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8x8_t a1; take(&a1, sizeof a1);
  mfloat8x8_t r = vext_mf8(a0, a1, 3);
  dump("vext_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vextq_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8x16_t a1; take(&a1, sizeof a1);
  mfloat8x16_t r = vextq_mf8(a0, a1, 3);
  dump("vextq_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vget_lane_bf16(void) {
  bfloat16x4_t a0; take(&a0, sizeof a0);
  bfloat16_t r = vget_lane_bf16(a0, 1);
  dump("vget_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vget_lane_mf8(void) {
  mfloat8x8_t a0; take(&a0, sizeof a0);
  mfloat8_t r = vget_lane_mf8(a0, 1);
  dump("vget_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vgetq_lane_bf16(void) {
  bfloat16x8_t a0; take(&a0, sizeof a0);
  bfloat16_t r = vgetq_lane_bf16(a0, 1);
  dump("vgetq_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vgetq_lane_mf8(void) {
  mfloat8x16_t a0; take(&a0, sizeof a0);
  mfloat8_t r = vgetq_lane_mf8(a0, 1);
  dump("vgetq_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4_t r = vld1_bf16(buf);
  dump("vld1_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_bf16_x2(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x2_t r = vld1_bf16_x2(buf);
  dump("vld1_bf16_x2", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_bf16_x3(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x3_t r = vld1_bf16_x3(buf);
  dump("vld1_bf16_x3", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_bf16_x4(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x4_t r = vld1_bf16_x4(buf);
  dump("vld1_bf16_x4", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4_t r = vld1_dup_bf16(buf);
  dump("vld1_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8_t r = vld1_dup_mf8(buf);
  dump("vld1_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4_t a1; take(&a1, sizeof a1);
  bfloat16x4_t r = vld1_lane_bf16(buf, a1, 1);
  dump("vld1_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8_t a1; take(&a1, sizeof a1);
  mfloat8x8_t r = vld1_lane_mf8(buf, a1, 1);
  dump("vld1_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8_t r = vld1_mf8(buf);
  dump("vld1_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_mf8_x2(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x2_t r = vld1_mf8_x2(buf);
  dump("vld1_mf8_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_mf8_x3(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x3_t r = vld1_mf8_x3(buf);
  dump("vld1_mf8_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1_mf8_x4(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x4_t r = vld1_mf8_x4(buf);
  dump("vld1_mf8_x4", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8_t r = vld1q_bf16(buf);
  dump("vld1q_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_bf16_x2(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x2_t r = vld1q_bf16_x2(buf);
  dump("vld1q_bf16_x2", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_bf16_x3(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x3_t r = vld1q_bf16_x3(buf);
  dump("vld1q_bf16_x3", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_bf16_x4(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x4_t r = vld1q_bf16_x4(buf);
  dump("vld1q_bf16_x4", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8_t r = vld1q_dup_bf16(buf);
  dump("vld1q_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16_t r = vld1q_dup_mf8(buf);
  dump("vld1q_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld1q_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8_t a1; take(&a1, sizeof a1);
  bfloat16x8_t r = vld1q_lane_bf16(buf, a1, 1);
  dump("vld1q_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16_t a1; take(&a1, sizeof a1);
  mfloat8x16_t r = vld1q_lane_mf8(buf, a1, 1);
  dump("vld1q_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16_t r = vld1q_mf8(buf);
  dump("vld1q_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_mf8_x2(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x2_t r = vld1q_mf8_x2(buf);
  dump("vld1q_mf8_x2", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_mf8_x3(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x3_t r = vld1q_mf8_x3(buf);
  dump("vld1q_mf8_x3", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld1q_mf8_x4(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x4_t r = vld1q_mf8_x4(buf);
  dump("vld1q_mf8_x4", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x2_t r = vld2_bf16(buf);
  dump("vld2_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x2_t r = vld2_dup_bf16(buf);
  dump("vld2_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x2_t r = vld2_dup_mf8(buf);
  dump("vld2_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x2_t a1; take(&a1, sizeof a1);
  bfloat16x4x2_t r = vld2_lane_bf16(buf, a1, 1);
  dump("vld2_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x2_t a1; take(&a1, sizeof a1);
  mfloat8x8x2_t r = vld2_lane_mf8(buf, a1, 1);
  dump("vld2_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x2_t r = vld2_mf8(buf);
  dump("vld2_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2q_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x2_t r = vld2q_bf16(buf);
  dump("vld2q_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2q_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x2_t r = vld2q_dup_bf16(buf);
  dump("vld2q_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2q_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x2_t r = vld2q_dup_mf8(buf);
  dump("vld2q_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld2q_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x2_t a1; take(&a1, sizeof a1);
  bfloat16x8x2_t r = vld2q_lane_bf16(buf, a1, 1);
  dump("vld2q_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2q_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x2_t a1; take(&a1, sizeof a1);
  mfloat8x16x2_t r = vld2q_lane_mf8(buf, a1, 1);
  dump("vld2q_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld2q_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x2_t r = vld2q_mf8(buf);
  dump("vld2q_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x3_t r = vld3_bf16(buf);
  dump("vld3_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x3_t r = vld3_dup_bf16(buf);
  dump("vld3_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x3_t r = vld3_dup_mf8(buf);
  dump("vld3_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x3_t a1; take(&a1, sizeof a1);
  bfloat16x4x3_t r = vld3_lane_bf16(buf, a1, 1);
  dump("vld3_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x3_t a1; take(&a1, sizeof a1);
  mfloat8x8x3_t r = vld3_lane_mf8(buf, a1, 1);
  dump("vld3_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x3_t r = vld3_mf8(buf);
  dump("vld3_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3q_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x3_t r = vld3q_bf16(buf);
  dump("vld3q_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3q_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x3_t r = vld3q_dup_bf16(buf);
  dump("vld3q_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3q_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x3_t r = vld3q_dup_mf8(buf);
  dump("vld3q_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld3q_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x3_t a1; take(&a1, sizeof a1);
  bfloat16x8x3_t r = vld3q_lane_bf16(buf, a1, 1);
  dump("vld3q_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3q_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x3_t a1; take(&a1, sizeof a1);
  mfloat8x16x3_t r = vld3q_lane_mf8(buf, a1, 1);
  dump("vld3q_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld3q_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x3_t r = vld3q_mf8(buf);
  dump("vld3q_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x4_t r = vld4_bf16(buf);
  dump("vld4_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x4_t r = vld4_dup_bf16(buf);
  dump("vld4_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x4_t r = vld4_dup_mf8(buf);
  dump("vld4_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x4x4_t a1; take(&a1, sizeof a1);
  bfloat16x4x4_t r = vld4_lane_bf16(buf, a1, 1);
  dump("vld4_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x4_t a1; take(&a1, sizeof a1);
  mfloat8x8x4_t r = vld4_lane_mf8(buf, a1, 1);
  dump("vld4_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x8x4_t r = vld4_mf8(buf);
  dump("vld4_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4q_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x4_t r = vld4q_bf16(buf);
  dump("vld4q_bf16", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4q_dup_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x4_t r = vld4q_dup_bf16(buf);
  dump("vld4q_dup_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4q_dup_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x4_t r = vld4q_dup_mf8(buf);
  dump("vld4q_dup_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vld4q_lane_bf16(void) {
  bfloat16_t buf[64]; take(buf, sizeof buf);
  bfloat16x8x4_t a1; take(&a1, sizeof a1);
  bfloat16x8x4_t r = vld4q_lane_bf16(buf, a1, 1);
  dump("vld4q_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4q_lane_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x4_t a1; take(&a1, sizeof a1);
  mfloat8x16x4_t r = vld4q_lane_mf8(buf, a1, 1);
  dump("vld4q_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vld4q_mf8(void) {
  mfloat8_t buf[64]; take(buf, sizeof buf);
  mfloat8x16x4_t r = vld4q_mf8(buf);
  dump("vld4q_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vset_lane_bf16(void) {
  bfloat16_t a0; take(&a0, sizeof a0);
  bfloat16x4_t a1; take(&a1, sizeof a1);
  bfloat16x4_t r = vset_lane_bf16(a0, a1, 1);
  dump("vset_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vset_lane_mf8(void) {
  mfloat8_t a0; take(&a0, sizeof a0);
  mfloat8x8_t a1; take(&a1, sizeof a1);
  mfloat8x8_t r = vset_lane_mf8(a0, a1, 1);
  dump("vset_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vsetq_lane_bf16(void) {
  bfloat16_t a0; take(&a0, sizeof a0);
  bfloat16x8_t a1; take(&a1, sizeof a1);
  bfloat16x8_t r = vsetq_lane_bf16(a0, a1, 1);
  dump("vsetq_lane_bf16", &r, sizeof r);
}
__attribute__((target("neon"))) static void t_vsetq_lane_mf8(void) {
  mfloat8_t a0; take(&a0, sizeof a0);
  mfloat8x16_t a1; take(&a1, sizeof a1);
  mfloat8x16_t r = vsetq_lane_mf8(a0, a1, 1);
  dump("vsetq_lane_mf8", &r, sizeof r);
}
__attribute__((target("neon,bf16"))) static void t_vst1_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4_t a1; take(&a1, sizeof a1);
  vst1_bf16(buf, a1);
  dump("vst1_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1_bf16_x2(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x2_t a1; take(&a1, sizeof a1);
  vst1_bf16_x2(buf, a1);
  dump("vst1_bf16_x2", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1_bf16_x3(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x3_t a1; take(&a1, sizeof a1);
  vst1_bf16_x3(buf, a1);
  dump("vst1_bf16_x3", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1_bf16_x4(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x4_t a1; take(&a1, sizeof a1);
  vst1_bf16_x4(buf, a1);
  dump("vst1_bf16_x4", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4_t a1; take(&a1, sizeof a1);
  vst1_lane_bf16(buf, a1, 1);
  dump("vst1_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8_t a1; take(&a1, sizeof a1);
  vst1_lane_mf8(buf, a1, 1);
  dump("vst1_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8_t a1; take(&a1, sizeof a1);
  vst1_mf8(buf, a1);
  dump("vst1_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1_mf8_x2(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x2_t a1; take(&a1, sizeof a1);
  vst1_mf8_x2(buf, a1);
  dump("vst1_mf8_x2", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1_mf8_x3(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x3_t a1; take(&a1, sizeof a1);
  vst1_mf8_x3(buf, a1);
  dump("vst1_mf8_x3", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1_mf8_x4(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x4_t a1; take(&a1, sizeof a1);
  vst1_mf8_x4(buf, a1);
  dump("vst1_mf8_x4", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1q_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8_t a1; take(&a1, sizeof a1);
  vst1q_bf16(buf, a1);
  dump("vst1q_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1q_bf16_x2(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x2_t a1; take(&a1, sizeof a1);
  vst1q_bf16_x2(buf, a1);
  dump("vst1q_bf16_x2", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1q_bf16_x3(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x3_t a1; take(&a1, sizeof a1);
  vst1q_bf16_x3(buf, a1);
  dump("vst1q_bf16_x3", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1q_bf16_x4(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x4_t a1; take(&a1, sizeof a1);
  vst1q_bf16_x4(buf, a1);
  dump("vst1q_bf16_x4", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst1q_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8_t a1; take(&a1, sizeof a1);
  vst1q_lane_bf16(buf, a1, 1);
  dump("vst1q_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1q_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16_t a1; take(&a1, sizeof a1);
  vst1q_lane_mf8(buf, a1, 1);
  dump("vst1q_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1q_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16_t a1; take(&a1, sizeof a1);
  vst1q_mf8(buf, a1);
  dump("vst1q_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1q_mf8_x2(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x2_t a1; take(&a1, sizeof a1);
  vst1q_mf8_x2(buf, a1);
  dump("vst1q_mf8_x2", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1q_mf8_x3(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x3_t a1; take(&a1, sizeof a1);
  vst1q_mf8_x3(buf, a1);
  dump("vst1q_mf8_x3", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst1q_mf8_x4(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x4_t a1; take(&a1, sizeof a1);
  vst1q_mf8_x4(buf, a1);
  dump("vst1q_mf8_x4", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst2_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x2_t a1; take(&a1, sizeof a1);
  vst2_bf16(buf, a1);
  dump("vst2_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst2_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x2_t a1; take(&a1, sizeof a1);
  vst2_lane_bf16(buf, a1, 1);
  dump("vst2_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst2_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x2_t a1; take(&a1, sizeof a1);
  vst2_lane_mf8(buf, a1, 1);
  dump("vst2_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst2_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x2_t a1; take(&a1, sizeof a1);
  vst2_mf8(buf, a1);
  dump("vst2_mf8", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst2q_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x2_t a1; take(&a1, sizeof a1);
  vst2q_bf16(buf, a1);
  dump("vst2q_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst2q_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x2_t a1; take(&a1, sizeof a1);
  vst2q_lane_bf16(buf, a1, 1);
  dump("vst2q_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst2q_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x2_t a1; take(&a1, sizeof a1);
  vst2q_lane_mf8(buf, a1, 1);
  dump("vst2q_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst2q_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x2_t a1; take(&a1, sizeof a1);
  vst2q_mf8(buf, a1);
  dump("vst2q_mf8", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst3_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x3_t a1; take(&a1, sizeof a1);
  vst3_bf16(buf, a1);
  dump("vst3_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst3_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x3_t a1; take(&a1, sizeof a1);
  vst3_lane_bf16(buf, a1, 1);
  dump("vst3_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst3_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x3_t a1; take(&a1, sizeof a1);
  vst3_lane_mf8(buf, a1, 1);
  dump("vst3_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst3_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x3_t a1; take(&a1, sizeof a1);
  vst3_mf8(buf, a1);
  dump("vst3_mf8", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst3q_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x3_t a1; take(&a1, sizeof a1);
  vst3q_bf16(buf, a1);
  dump("vst3q_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst3q_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x3_t a1; take(&a1, sizeof a1);
  vst3q_lane_bf16(buf, a1, 1);
  dump("vst3q_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst3q_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x3_t a1; take(&a1, sizeof a1);
  vst3q_lane_mf8(buf, a1, 1);
  dump("vst3q_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst3q_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x3_t a1; take(&a1, sizeof a1);
  vst3q_mf8(buf, a1);
  dump("vst3q_mf8", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst4_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x4_t a1; take(&a1, sizeof a1);
  vst4_bf16(buf, a1);
  dump("vst4_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst4_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x4x4_t a1; take(&a1, sizeof a1);
  vst4_lane_bf16(buf, a1, 1);
  dump("vst4_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst4_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x4_t a1; take(&a1, sizeof a1);
  vst4_lane_mf8(buf, a1, 1);
  dump("vst4_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst4_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x8x4_t a1; take(&a1, sizeof a1);
  vst4_mf8(buf, a1);
  dump("vst4_mf8", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst4q_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x4_t a1; take(&a1, sizeof a1);
  vst4q_bf16(buf, a1);
  dump("vst4q_bf16", buf, sizeof buf);
}
__attribute__((target("neon,bf16"))) static void t_vst4q_lane_bf16(void) {
  bfloat16_t buf[64]; memset(buf, 0, sizeof buf);
  bfloat16x8x4_t a1; take(&a1, sizeof a1);
  vst4q_lane_bf16(buf, a1, 1);
  dump("vst4q_lane_bf16", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst4q_lane_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x4_t a1; take(&a1, sizeof a1);
  vst4q_lane_mf8(buf, a1, 1);
  dump("vst4q_lane_mf8", buf, sizeof buf);
}
__attribute__((target("neon"))) static void t_vst4q_mf8(void) {
  mfloat8_t buf[64]; memset(buf, 0, sizeof buf);
  mfloat8x16x4_t a1; take(&a1, sizeof a1);
  vst4q_mf8(buf, a1);
  dump("vst4q_mf8", buf, sizeof buf);
}
int main(void) {
  for (unsigned i = 0; i < sizeof pool; i++)
    pool[i] = (unsigned char)(i * 37u + (i >> 5) * 11u + 5u);
  t_vcopy_lane_bf16();
  t_vcopy_lane_mf8();
  t_vcopy_laneq_bf16();
  t_vcopy_laneq_mf8();
  t_vcopyq_lane_bf16();
  t_vcopyq_lane_mf8();
  t_vcopyq_laneq_bf16();
  t_vcopyq_laneq_mf8();
  t_vcreate_bf16();
  t_vcreate_mf8();
  t_vdup_lane_bf16();
  t_vdup_lane_mf8();
  t_vdup_laneq_bf16();
  t_vdup_laneq_mf8();
  t_vdupb_lane_mf8();
  t_vdupb_laneq_mf8();
  t_vduph_lane_bf16();
  t_vduph_laneq_bf16();
  t_vdupq_lane_bf16();
  t_vdupq_lane_mf8();
  t_vdupq_laneq_bf16();
  t_vdupq_laneq_mf8();
  t_vext_mf8();
  t_vextq_mf8();
  t_vget_lane_bf16();
  t_vget_lane_mf8();
  t_vgetq_lane_bf16();
  t_vgetq_lane_mf8();
  t_vld1_bf16();
  t_vld1_bf16_x2();
  t_vld1_bf16_x3();
  t_vld1_bf16_x4();
  t_vld1_dup_bf16();
  t_vld1_dup_mf8();
  t_vld1_lane_bf16();
  t_vld1_lane_mf8();
  t_vld1_mf8();
  t_vld1_mf8_x2();
  t_vld1_mf8_x3();
  t_vld1_mf8_x4();
  t_vld1q_bf16();
  t_vld1q_bf16_x2();
  t_vld1q_bf16_x3();
  t_vld1q_bf16_x4();
  t_vld1q_dup_bf16();
  t_vld1q_dup_mf8();
  t_vld1q_lane_bf16();
  t_vld1q_lane_mf8();
  t_vld1q_mf8();
  t_vld1q_mf8_x2();
  t_vld1q_mf8_x3();
  t_vld1q_mf8_x4();
  t_vld2_bf16();
  t_vld2_dup_bf16();
  t_vld2_dup_mf8();
  t_vld2_lane_bf16();
  t_vld2_lane_mf8();
  t_vld2_mf8();
  t_vld2q_bf16();
  t_vld2q_dup_bf16();
  t_vld2q_dup_mf8();
  t_vld2q_lane_bf16();
  t_vld2q_lane_mf8();
  t_vld2q_mf8();
  t_vld3_bf16();
  t_vld3_dup_bf16();
  t_vld3_dup_mf8();
  t_vld3_lane_bf16();
  t_vld3_lane_mf8();
  t_vld3_mf8();
  t_vld3q_bf16();
  t_vld3q_dup_bf16();
  t_vld3q_dup_mf8();
  t_vld3q_lane_bf16();
  t_vld3q_lane_mf8();
  t_vld3q_mf8();
  t_vld4_bf16();
  t_vld4_dup_bf16();
  t_vld4_dup_mf8();
  t_vld4_lane_bf16();
  t_vld4_lane_mf8();
  t_vld4_mf8();
  t_vld4q_bf16();
  t_vld4q_dup_bf16();
  t_vld4q_dup_mf8();
  t_vld4q_lane_bf16();
  t_vld4q_lane_mf8();
  t_vld4q_mf8();
  t_vset_lane_bf16();
  t_vset_lane_mf8();
  t_vsetq_lane_bf16();
  t_vsetq_lane_mf8();
  t_vst1_bf16();
  t_vst1_bf16_x2();
  t_vst1_bf16_x3();
  t_vst1_bf16_x4();
  t_vst1_lane_bf16();
  t_vst1_lane_mf8();
  t_vst1_mf8();
  t_vst1_mf8_x2();
  t_vst1_mf8_x3();
  t_vst1_mf8_x4();
  t_vst1q_bf16();
  t_vst1q_bf16_x2();
  t_vst1q_bf16_x3();
  t_vst1q_bf16_x4();
  t_vst1q_lane_bf16();
  t_vst1q_lane_mf8();
  t_vst1q_mf8();
  t_vst1q_mf8_x2();
  t_vst1q_mf8_x3();
  t_vst1q_mf8_x4();
  t_vst2_bf16();
  t_vst2_lane_bf16();
  t_vst2_lane_mf8();
  t_vst2_mf8();
  t_vst2q_bf16();
  t_vst2q_lane_bf16();
  t_vst2q_lane_mf8();
  t_vst2q_mf8();
  t_vst3_bf16();
  t_vst3_lane_bf16();
  t_vst3_lane_mf8();
  t_vst3_mf8();
  t_vst3q_bf16();
  t_vst3q_lane_bf16();
  t_vst3q_lane_mf8();
  t_vst3q_mf8();
  t_vst4_bf16();
  t_vst4_lane_bf16();
  t_vst4_lane_mf8();
  t_vst4_mf8();
  t_vst4q_bf16();
  t_vst4q_lane_bf16();
  t_vst4q_lane_mf8();
  t_vst4q_mf8();
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mfloat8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 4],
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
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vcopy_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopy_lane_u16::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopy_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcopy_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopy_lane_u8::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopy_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vcopy_laneq_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopy_laneq_u16::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopy_laneq_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcopy_laneq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopy_laneq_u8::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopy_laneq_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vcopyq_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopyq_lane_u16::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopyq_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcopyq_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopyq_lane_u8::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopyq_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vcopyq_laneq_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopyq_laneq_u16::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopyq_laneq_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcopyq_laneq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a2: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a2) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcopyq_laneq_u8::<{ 1i32 }, { 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a2),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcopyq_laneq_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vcreate_bf16() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vcreate_u16(a0) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcreate_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vcreate_mf8() {
// CHECK-NEXT:     let mut a0: u64 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u64>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vcreate_u8(a0) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcreate_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vdup_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdup_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdup_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdup_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdup_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdup_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vdup_laneq_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdup_laneq_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdup_laneq_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdup_laneq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdup_laneq_u8::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdup_laneq_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupb_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupb_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupb_lane_mf8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupb_laneq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupb_laneq_u8::<{ 1i32 }>(
// CHECK-NEXT:             core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vdupb_laneq_mf8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vduph_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: slate_support::bf16 = slate_support::bf16::from_bits(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vduph_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vduph_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vduph_laneq_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: slate_support::bf16 = slate_support::bf16::from_bits(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vduph_laneq_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vduph_laneq_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vdupq_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdupq_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupq_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdupq_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vdupq_laneq_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_laneq_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdupq_laneq_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vdupq_laneq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vdupq_laneq_u8::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vdupq_laneq_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vext_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vext_u8::<{ 3i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vext_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vextq_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vextq_u8::<{ 3i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vextq_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vget_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: slate_support::bf16 = slate_support::bf16::from_bits(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vget_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vget_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vget_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vget_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             core::arch::aarch64::uint8x8_t::from(a0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vget_lane_mf8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vgetq_lane_bf16() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: slate_support::bf16 = slate_support::bf16::from_bits(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vgetq_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 2u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vgetq_lane_mf8() {
// CHECK-NEXT:     let mut a0: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: u8 = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vgetq_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             core::arch::aarch64::uint8x16_t::from(a0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vgetq_lane_mf8".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:         core::mem::size_of::<u8>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1_u16(buf.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_bf16_x2() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, bfloat16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u16_x2(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_bf16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_bf16_x3() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x3_t, bfloat16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u16_x3(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_bf16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_bf16_x4() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x4_t, bfloat16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u16_x4(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_bf16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1_dup_u16(buf.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1_dup_u8(buf.as_mut_ptr() as *const u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vld1_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vld1_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1_u8(buf.as_mut_ptr() as *const u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_mf8_x2() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, mfloat8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8_x2(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_mf8_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_mf8_x3() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x3_t, mfloat8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8_x3(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_mf8_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1_mf8_x4() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x4_t, mfloat8x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8_x4(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_mf8_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1q_u16(buf.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_bf16_x2() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, bfloat16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x2(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_bf16_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_bf16_x3() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x3_t, bfloat16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x3(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_bf16_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_bf16_x4() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x4_t, bfloat16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u16_x4(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_bf16_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1q_dup_u16(buf.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1q_dup_u8(buf.as_mut_ptr() as *const u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld1q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vld1q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vld1q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1q_u8(buf.as_mut_ptr() as *const u8) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vld1q_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_mf8_x2() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, mfloat8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x2(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_mf8_x2".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_mf8_x3() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, mfloat8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x3(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_mf8_x3".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld1q_mf8_x4() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, mfloat8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x4(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_mf8_x4".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, bfloat16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, bfloat16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, mfloat8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: bfloat16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, bfloat16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x4x2_t, core::arch::aarch64::uint16x4x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: mfloat8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, mfloat8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x8x2_t, core::arch::aarch64::uint8x8x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, mfloat8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, bfloat16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2q_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, bfloat16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2q_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, mfloat8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld2q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: bfloat16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, bfloat16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x8x2_t, core::arch::aarch64::uint16x8x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: mfloat8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, mfloat8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x16x2_t, core::arch::aarch64::uint8x16x2_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld2q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, mfloat8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2q_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x3_t, bfloat16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x3_t, bfloat16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x3_t, mfloat8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     let mut r: bfloat16x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x3_t, bfloat16x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x4x3_t, core::arch::aarch64::uint16x4x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     let mut r: mfloat8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x3_t, mfloat8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x8x3_t, core::arch::aarch64::uint8x8x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x3_t, mfloat8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 24u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x3_t, bfloat16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3q_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x3_t, bfloat16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3q_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, mfloat8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld3q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     let mut r: bfloat16x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x3_t, bfloat16x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x8x3_t, core::arch::aarch64::uint16x8x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     let mut r: mfloat8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, mfloat8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x16x3_t, core::arch::aarch64::uint8x16x3_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld3q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, mfloat8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 48u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x4_t, bfloat16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x4_t, bfloat16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x4_t, mfloat8x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: bfloat16x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x4_t, bfloat16x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x4x4_t, core::arch::aarch64::uint16x4x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     let mut r: mfloat8x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x4_t, mfloat8x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x8x4_t, core::arch::aarch64::uint8x8x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x4_t, mfloat8x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 32u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x4_t, bfloat16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4q_dup_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut r: bfloat16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x4_t, bfloat16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_dup_u16(buf.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_dup_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4q_dup_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, mfloat8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_dup_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_dup_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vld4q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), 128u32);
// CHECK-NEXT:     let mut a1: bfloat16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: bfloat16x8x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x4_t, bfloat16x8x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 core::mem::transmute::<bfloat16x8x4_t, core::arch::aarch64::uint16x8x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut a1: mfloat8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     let mut r: mfloat8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, mfloat8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 buf.as_mut_ptr() as *const u8,
// CHECK-NEXT:                 core::mem::transmute::<mfloat8x16x4_t, core::arch::aarch64::uint8x16x4_t>(
// CHECK-NEXT:                     a1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vld4q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     take(buf.as_mut_ptr() as *mut (), core::mem::size_of::<[u8; 64]>() as u32);
// CHECK-NEXT:     let mut r: mfloat8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, mfloat8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_u8(buf.as_mut_ptr() as *const u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 64u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vset_lane_bf16() {
// CHECK-NEXT:     let mut a0: slate_support::bf16 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vset_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 slate_support::bf16::to_bits(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x4_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vset_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vset_lane_mf8() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vset_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::arch::aarch64::uint8x8_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vset_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vsetq_lane_bf16() {
// CHECK-NEXT:     let mut a0: slate_support::bf16 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), 2u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vsetq_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 slate_support::bf16::to_bits(a0),
// CHECK-NEXT:                 core::arch::aarch64::uint16x8_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vsetq_lane_bf16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vsetq_lane_mf8() {
// CHECK-NEXT:     let mut a0: u8 = 0;
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a0) as *mut (), core::mem::size_of::<u8>() as u32);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vsetq_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:                 a0,
// CHECK-NEXT:                 core::arch::aarch64::uint8x16_t::from(a1),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vsetq_lane_mf8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x4_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1_bf16_x2() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u16_x2(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x2_t, core::arch::aarch64::uint16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_bf16_x2".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1_bf16_x3() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u16_x3(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x3_t, core::arch::aarch64::uint16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_bf16_x3".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1_bf16_x4() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u16_x4(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x4_t, core::arch::aarch64::uint16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_bf16_x4".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x4_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::arch::aarch64::uint8x8_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 8u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::arch::aarch64::uint8x8_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_mf8_x2() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u8_x2(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x2_t, core::arch::aarch64::uint8x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_mf8_x2".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_mf8_x3() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u8_x3(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x3_t, core::arch::aarch64::uint8x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_mf8_x3".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1_mf8_x4() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u8_x4(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x4_t, core::arch::aarch64::uint8x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1_mf8_x4".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x8_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1q_bf16_x2() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x2(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x2_t, core::arch::aarch64::uint16x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_bf16_x2".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1q_bf16_x3() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x3(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x3_t, core::arch::aarch64::uint16x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_bf16_x3".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1q_bf16_x4() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16_x4(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x4_t, core::arch::aarch64::uint16x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_bf16_x4".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst1q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x8_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::arch::aarch64::uint8x16_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::arch::aarch64::uint8x16_t::from(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_mf8_x2() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x2(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x2_t, core::arch::aarch64::uint8x16x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_mf8_x2".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_mf8_x3() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x3(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x3_t, core::arch::aarch64::uint8x16x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_mf8_x3".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst1q_mf8_x4() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8_x4(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x4_t, core::arch::aarch64::uint8x16x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst1q_mf8_x4".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst2_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x2_t, core::arch::aarch64::uint16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst2_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst2_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x2_t, core::arch::aarch64::uint16x4x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst2_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst2_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x2_t, core::arch::aarch64::uint8x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst2_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst2_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 16u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x2_t, core::arch::aarch64::uint8x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst2_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst2q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x2_t, core::arch::aarch64::uint16x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst2q_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst2q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x2_t, core::arch::aarch64::uint16x8x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst2q_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst2q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x2_t, core::arch::aarch64::uint8x16x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst2q_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst2q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x2_t, core::arch::aarch64::uint8x16x2_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst2q_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst3_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x3_t, core::arch::aarch64::uint16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst3_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x3_t, core::arch::aarch64::uint16x4x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x3_t, core::arch::aarch64::uint8x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 24u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x3_t, core::arch::aarch64::uint8x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst3q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3q_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x3_t, core::arch::aarch64::uint16x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3q_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst3q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x3_t, core::arch::aarch64::uint16x8x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3q_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x3_t, core::arch::aarch64::uint8x16x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3q_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst3q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 48u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3q_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x3_t, core::arch::aarch64::uint8x16x3_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst3q_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst4_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x4_t, core::arch::aarch64::uint16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst4_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst4_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x4x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x4_t, core::arch::aarch64::uint16x4x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst4_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x4_t, core::arch::aarch64::uint8x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 32u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x8x4_t, core::arch::aarch64::uint8x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst4q_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4q_u16(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x4_t, core::arch::aarch64::uint16x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst4q_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,bf16")]
// CHECK-NEXT: unsafe fn t_vst4q_lane_bf16() {
// CHECK-NEXT:     let mut buf: [slate_support::bf16; 64] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe { core::ptr::write_bytes(buf.as_mut_ptr() as *mut u8, 0u8, 128 as usize) };
// CHECK-NEXT:     let mut a1: bfloat16x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4q_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x8x4_t, core::arch::aarch64::uint16x8x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst4q_lane_bf16".as_ptr(), buf.as_mut_ptr() as *const (), 128u32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4q_lane_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4q_lane_u8::<{ 1i32 }>(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x4_t, core::arch::aarch64::uint8x16x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4q_lane_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: unsafe fn t_vst4q_mf8() {
// CHECK-NEXT:     let mut buf: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     buf[0usize..64usize].fill(0u8);
// CHECK-NEXT:     let mut a1: mfloat8x16x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     take(core::ptr::addr_of_mut!(a1) as *mut (), 64u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4q_u8(
// CHECK-NEXT:             buf.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<mfloat8x16x4_t, core::arch::aarch64::uint8x16x4_t>(a1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vst4q_mf8".as_ptr(),
// CHECK-NEXT:         buf.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 64]>() as u32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64) < (core::mem::size_of::<[u8; 8192]>() as u64) {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             pool[i as usize] = i
// CHECK-NEXT:                 .wrapping_mul(37)
// CHECK-NEXT:                 .wrapping_add((i >> 5i32).wrapping_mul(11))
// CHECK-NEXT:                 .wrapping_add(5) as u8;
// CHECK-NEXT:         }
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { t_vcopy_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vcopy_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vcopy_laneq_bf16() };
// CHECK-NEXT:     unsafe { t_vcopy_laneq_mf8() };
// CHECK-NEXT:     unsafe { t_vcopyq_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vcopyq_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vcopyq_laneq_bf16() };
// CHECK-NEXT:     unsafe { t_vcopyq_laneq_mf8() };
// CHECK-NEXT:     unsafe { t_vcreate_bf16() };
// CHECK-NEXT:     unsafe { t_vcreate_mf8() };
// CHECK-NEXT:     unsafe { t_vdup_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vdup_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vdup_laneq_bf16() };
// CHECK-NEXT:     unsafe { t_vdup_laneq_mf8() };
// CHECK-NEXT:     unsafe { t_vdupb_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vdupb_laneq_mf8() };
// CHECK-NEXT:     unsafe { t_vduph_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vduph_laneq_bf16() };
// CHECK-NEXT:     unsafe { t_vdupq_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vdupq_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vdupq_laneq_bf16() };
// CHECK-NEXT:     unsafe { t_vdupq_laneq_mf8() };
// CHECK-NEXT:     unsafe { t_vext_mf8() };
// CHECK-NEXT:     unsafe { t_vextq_mf8() };
// CHECK-NEXT:     unsafe { t_vget_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vget_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vgetq_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vgetq_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld1_bf16() };
// CHECK-NEXT:     unsafe { t_vld1_bf16_x2() };
// CHECK-NEXT:     unsafe { t_vld1_bf16_x3() };
// CHECK-NEXT:     unsafe { t_vld1_bf16_x4() };
// CHECK-NEXT:     unsafe { t_vld1_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld1_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld1_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld1_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld1_mf8() };
// CHECK-NEXT:     unsafe { t_vld1_mf8_x2() };
// CHECK-NEXT:     unsafe { t_vld1_mf8_x3() };
// CHECK-NEXT:     unsafe { t_vld1_mf8_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_bf16() };
// CHECK-NEXT:     unsafe { t_vld1q_bf16_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_bf16_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_bf16_x4() };
// CHECK-NEXT:     unsafe { t_vld1q_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld1q_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld1q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld1q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld1q_mf8() };
// CHECK-NEXT:     unsafe { t_vld1q_mf8_x2() };
// CHECK-NEXT:     unsafe { t_vld1q_mf8_x3() };
// CHECK-NEXT:     unsafe { t_vld1q_mf8_x4() };
// CHECK-NEXT:     unsafe { t_vld2_bf16() };
// CHECK-NEXT:     unsafe { t_vld2_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld2_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld2_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld2_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld2_mf8() };
// CHECK-NEXT:     unsafe { t_vld2q_bf16() };
// CHECK-NEXT:     unsafe { t_vld2q_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld2q_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld2q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld2q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld2q_mf8() };
// CHECK-NEXT:     unsafe { t_vld3_bf16() };
// CHECK-NEXT:     unsafe { t_vld3_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld3_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld3_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld3_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld3_mf8() };
// CHECK-NEXT:     unsafe { t_vld3q_bf16() };
// CHECK-NEXT:     unsafe { t_vld3q_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld3q_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld3q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld3q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld3q_mf8() };
// CHECK-NEXT:     unsafe { t_vld4_bf16() };
// CHECK-NEXT:     unsafe { t_vld4_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld4_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld4_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld4_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld4_mf8() };
// CHECK-NEXT:     unsafe { t_vld4q_bf16() };
// CHECK-NEXT:     unsafe { t_vld4q_dup_bf16() };
// CHECK-NEXT:     unsafe { t_vld4q_dup_mf8() };
// CHECK-NEXT:     unsafe { t_vld4q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vld4q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vld4q_mf8() };
// CHECK-NEXT:     unsafe { t_vset_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vset_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vsetq_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vsetq_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst1_bf16() };
// CHECK-NEXT:     unsafe { t_vst1_bf16_x2() };
// CHECK-NEXT:     unsafe { t_vst1_bf16_x3() };
// CHECK-NEXT:     unsafe { t_vst1_bf16_x4() };
// CHECK-NEXT:     unsafe { t_vst1_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst1_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst1_mf8() };
// CHECK-NEXT:     unsafe { t_vst1_mf8_x2() };
// CHECK-NEXT:     unsafe { t_vst1_mf8_x3() };
// CHECK-NEXT:     unsafe { t_vst1_mf8_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_bf16() };
// CHECK-NEXT:     unsafe { t_vst1q_bf16_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_bf16_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_bf16_x4() };
// CHECK-NEXT:     unsafe { t_vst1q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst1q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst1q_mf8() };
// CHECK-NEXT:     unsafe { t_vst1q_mf8_x2() };
// CHECK-NEXT:     unsafe { t_vst1q_mf8_x3() };
// CHECK-NEXT:     unsafe { t_vst1q_mf8_x4() };
// CHECK-NEXT:     unsafe { t_vst2_bf16() };
// CHECK-NEXT:     unsafe { t_vst2_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst2_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst2_mf8() };
// CHECK-NEXT:     unsafe { t_vst2q_bf16() };
// CHECK-NEXT:     unsafe { t_vst2q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst2q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst2q_mf8() };
// CHECK-NEXT:     unsafe { t_vst3_bf16() };
// CHECK-NEXT:     unsafe { t_vst3_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst3_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst3_mf8() };
// CHECK-NEXT:     unsafe { t_vst3q_bf16() };
// CHECK-NEXT:     unsafe { t_vst3q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst3q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst3q_mf8() };
// CHECK-NEXT:     unsafe { t_vst4_bf16() };
// CHECK-NEXT:     unsafe { t_vst4_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst4_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst4_mf8() };
// CHECK-NEXT:     unsafe { t_vst4q_bf16() };
// CHECK-NEXT:     unsafe { t_vst4q_lane_bf16() };
// CHECK-NEXT:     unsafe { t_vst4q_lane_mf8() };
// CHECK-NEXT:     unsafe { t_vst4q_mf8() };
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
