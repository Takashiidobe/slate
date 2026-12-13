#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[32];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p) {
  uint8x8_t  a = vld1_u8(p), b = vld1_u8(p + 8);
  uint16x8_t qa = vreinterpretq_u16_u8(vld1q_u8(p)), qb = vreinterpretq_u16_u8(vld1q_u8(p + 16));
  uint8x8x2_t   z = vzip_u8(a, b);          dump("vzip_u8", &z, 16);
  uint8x8x2_t   uz = vuzp_u8(a, b);         dump("vuzp_u8", &uz, 16);
  uint16x8x2_t  t = vtrnq_u16(qa, qb);      dump("vtrnq_u16", &t, 32);
  float32x2x2_t fz = vzip_f32(vdup_n_f32(1.5f), vdup_n_f32(-2.0f)); dump("vzip_f32", &fz, 16);
  uint8x8_t idx = vand_u8(vld1_u8(p + 16), vdup_n_u8(31));
  uint8x8_t r;
  r = vtbl1_u8(a, idx);                     dump("vtbl1_u8", &r, 8);
  r = vtbl2_u8((uint8x8x2_t){{a, b}}, idx); dump("vtbl2_u8", &r, 8);
  r = vtbl4_u8((uint8x8x4_t){{a, b, b, a}}, idx); dump("vtbl4_u8", &r, 8);
  r = vtbx1_u8(b, a, idx);                  dump("vtbx1_u8", &r, 8);
  r = vtbx3_u8(a, (uint8x8x3_t){{a, b, a}}, idx); dump("vtbx3_u8", &r, 8);
  uint8x16_t q = vqtbx1q_u8(vld1q_u8(p), vld1q_u8(p + 16), vld1q_u8(p + 8)); dump("vqtbx1q_u8", &q, 16);
  r = vqtbx2_u8(a, (uint8x16x2_t){{vld1q_u8(p), vld1q_u8(p + 16)}}, idx); dump("vqtbx2_u8", &r, 8);
  printf("dup_lane %u %u %u %llu\n", vdupb_lane_u8(a, 3), vduph_laneq_u16(qa, 5), vdups_lane_u32(vreinterpret_u32_u8(b), 1),
         (unsigned long long)vdupd_laneq_u64(vreinterpretq_u64_u16(qb), 1));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[32];
  for (int i = 0; i < 32; i++)
    bytes[i] = (unsigned char)(i * 29 * argc + 5);
  ops(bytes);
  return 0;
}
