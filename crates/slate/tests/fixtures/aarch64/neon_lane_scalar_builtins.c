/* { dg-options "-march=armv8.5-a+crypto+dotprod+fp16" } */
#include <arm_neon.h>
#include <stdio.h>
int32x4_t dotl(int32x4_t a, int8x16_t b, int8x8_t c) { return vdotq_lane_s32(a, b, c, 1); }
uint32x2_t udotl(uint32x2_t a, uint8x8_t b, uint8x16_t c) { return vdot_laneq_u32(a, b, c, 3); }
float32x4_t cmlal(float32x4_t a, float32x4_t b, float32x2_t c) { return vcmlaq_lane_f32(a, b, c, 0); }
float32x4_t cmlal90(float32x4_t a, float32x4_t b, float32x4_t c) { return vcmlaq_rot90_laneq_f32(a, b, c, 1); }
int16_t rdmh(int16_t a, int16_t b, int16_t c) { return vqrdmlahh_s16(a, b, c); }
int32_t rdms(int32_t a, int32_t b, int32_t c) { return vqrdmlshs_s32(a, b, c); }
uint32x4_t sha1(uint32x4_t a, uint32_t e, uint32x4_t w) { return vsha1pq_u32(vsha1mq_u32(vsha1cq_u32(a, e, w), e, w), vsha1h_u32(e), w); }
uint64x2_t xar(uint64x2_t a, uint64x2_t b) { return vxarq_u64(a, b, 17); }
uint32x4_t sm3(uint32x4_t a, uint32x4_t b, uint32x4_t c) {
  uint32x4_t s = vsm3ss1q_u32(a, b, c);
  s = vsm3tt1aq_u32(s, a, b, 1);
  s = vsm3tt1bq_u32(s, a, b, 2);
  s = vsm3tt2aq_u32(s, a, b, 3);
  s = vsm3tt2bq_u32(s, a, b, 0);
  return vsm3partw2q_u32(vsm3partw1q_u32(s, a, b), a, b);
}
float16_t hmax(float16x8_t a) { return vmaxvq_f16(a) + vminvq_f16(a) + vmaxnmvq_f16(a) + vminnmv_f16(vget_low_f16(a)); }
static void p32(const char *n, uint32x4_t v) { printf("%s %08x %08x %08x %08x\n", n, vgetq_lane_u32(v, 0), vgetq_lane_u32(v, 1), vgetq_lane_u32(v, 2), vgetq_lane_u32(v, 3)); }
int main(void) {
  int8_t bs[16], cs[16];
  for (int i = 0; i < 16; i++) { bs[i] = (int8_t)(i * 13 - 100); cs[i] = (int8_t)(i * 7 - 50); }
  int32x4_t acc = {1, -2, 3, -4};
  int32x4_t d = dotl(acc, vld1q_s8(bs), vld1_s8(cs));
  printf("dotl %d %d %d %d\n", vgetq_lane_s32(d, 0), vgetq_lane_s32(d, 1), vgetq_lane_s32(d, 2), vgetq_lane_s32(d, 3));
  uint32x2_t ud = udotl((uint32x2_t){5, 6}, vld1_u8((uint8_t *)bs), vld1q_u8((uint8_t *)cs));
  printf("udotl %u %u\n", vget_lane_u32(ud, 0), vget_lane_u32(ud, 1));
  float32x4_t fa = {1.5f, -2.0f, 0.25f, 4.0f}, fb = {3.0f, 0.5f, -1.0f, 2.0f}, fc = {0.75f, -3.0f, 8.0f, 1.25f};
  float32x4_t c1 = cmlal(fa, fb, vget_low_f32(fc)), c2 = cmlal90(fa, fb, fc);
  printf("cmla %g %g %g %g | %g %g %g %g\n", vgetq_lane_f32(c1, 0), vgetq_lane_f32(c1, 1), vgetq_lane_f32(c1, 2), vgetq_lane_f32(c1, 3), vgetq_lane_f32(c2, 0), vgetq_lane_f32(c2, 1), vgetq_lane_f32(c2, 2), vgetq_lane_f32(c2, 3));
  printf("rdmh %d %d %d\n", rdmh(100, 20000, 30000), rdmh(32767, 32767, 32767), rdmh(-5, -32768, -32768));
  printf("rdms %d %d\n", rdms(7, 0x40000000, 0x40000000), rdms(-2147483647 - 1, 0x7fffffff, 0x7fffffff));
  uint32x4_t a = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u}, w = {1u, 0xdeadbeefu, 0x12345678u, 0xffffffffu};
  p32("sha1", sha1(a, 0xc3d2e1f0u, w));
  printf("sha1h %08x\n", vsha1h_u32(0xc3d2e1f0u));
  uint64x2_t x = xar((uint64x2_t){0x0123456789abcdefull, 0xfedcba9876543210ull}, (uint64x2_t){0x1111111111111111ull, 0x8000000000000001ull});
  printf("xar %016llx %016llx\n", (unsigned long long)vgetq_lane_u64(x, 0), (unsigned long long)vgetq_lane_u64(x, 1));
  p32("sm3", sm3(a, w, (uint32x4_t){3u, 5u, 7u, 9u}));
  float16x8_t h = {1.5, -2.0, 65504.0, 0.25, -0.0, 3.0, -65504.0, 7.0};
  printf("hmax %g\n", (double)hmax(h));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(stdarch_neon_f16)]
// CHECK-NEXT: #![feature(stdarch_neon_fcma)]
// CHECK-NEXT: #![feature(stdarch_neon_sm4)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.5-a+crypto+dotprod+fp16" }
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn dotl(
// CHECK-NEXT:     a: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<i8, 16>,
// CHECK-NEXT:     c: core::simd::Simd<i8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vdotq_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn udotl(
// CHECK-NEXT:     a: core::simd::Simd<u32, 2>,
// CHECK-NEXT:     b: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     c: core::simd::Simd<u8, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x2_t, core::simd::Simd<u32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vdot_laneq_u32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 2>, core::arch::aarch64::uint32x2_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn cmlal(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcmlaq_lane_f32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn cmlal90(
// CHECK-NEXT:     a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcmlaq_rot90_laneq_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn rdmh(a: i16, b: i16, c: i16) -> i16 {
// CHECK-NEXT:     unsafe { core::arch::aarch64::vqrdmlahh_s16(a, b, c) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn rdms(a: i32, b: i32, c: i32) -> i32 {
// CHECK-NEXT:     unsafe { core::arch::aarch64::vqrdmlshs_s32(a, b, c) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn sha1(
// CHECK-NEXT:     a: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     e: u32,
// CHECK-NEXT:     w: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsha1pq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vsha1mq_u32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                                     core::arch::aarch64::vsha1cq_u32(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                             a,
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                         e,
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                             w,
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             e,
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                 w,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::aarch64::vsha1h_u32(e),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn xar(
// CHECK-NEXT:     a: core::simd::Simd<u64, 2>,
// CHECK-NEXT:     b: core::simd::Simd<u64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<u64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vxarq_u64::<{ (17i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn sm3(
// CHECK-NEXT:     a: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     c: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     let mut s: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3ss1q_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     s = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3tt1aq_u32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     s = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3tt1bq_u32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     s = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3tt2aq_u32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     s = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3tt2bq_u32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vsm3partw2q_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vsm3partw1q_u32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                 s,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn hmax(a: core::simd::Simd<f16, 8>) -> f16 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vmaxvq_f16(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                 a,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:             + core::arch::aarch64::vminvq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             + core::arch::aarch64::vmaxnmvq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             + core::arch::aarch64::vminnmv_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn p32(n: *const u8, v: core::simd::Simd<u32, 4>) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %08x %08x %08x %08x\n".as_ptr(),
// CHECK-NEXT:             n,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bti,crc,dotprod,fcma,fhm,fp16,frintts,jsconv,lse,rcpc,rdm,sha2,sha3,sm4")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut bs: [i8; 16] = [0i8; 16];
// CHECK-NEXT:     let mut cs: [i8; 16] = [0i8; 16];
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         bs[i as usize] = (i * 13 - 100) as i8;
// CHECK-NEXT:         cs[i as usize] = (i * 7 - 50) as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let acc: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i32, -2i32, 3i32, -4i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         dotl(
// CHECK-NEXT:             acc,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_s8(bs.as_mut_ptr() as *const i8),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_s8(cs.as_mut_ptr() as *const i8),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "dotl {} {} {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     d,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     d,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     d,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     d,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let ud: core::simd::Simd<u32, 2> = unsafe {
// CHECK-NEXT:         udotl(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([5u32, 6u32]);
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_u8((bs.as_mut_ptr() as *mut u8) as *const u8),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_u8((cs.as_mut_ptr() as *mut u8) as *const u8),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"udotl %u %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vget_lane_u32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 2>, core::arch::aarch64::uint32x2_t>(
// CHECK-NEXT:                     ud,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vget_lane_u32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 2>, core::arch::aarch64::uint32x2_t>(
// CHECK-NEXT:                     ud,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let fa: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.5f32, -2.0f32, 0.25f32, 4.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fb: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [3.0f32, 0.5f32, -1.0f32, 2.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fc: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0.75f32, -3.0f32, 8.0f32, 1.25f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let c1: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         cmlal(
// CHECK-NEXT:             fa,
// CHECK-NEXT:             fb,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vget_low_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fc,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c2: core::simd::Simd<f32, 4> = unsafe { cmlal90(fa, fb, fc) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmla %g %g %g %g | %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     c2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "rdmh {} {} {}",
// CHECK-NEXT:         unsafe { rdmh(100i16, 20000i16, 30000i16) as i32 },
// CHECK-NEXT:         unsafe { rdmh(32767i16, 32767i16, 32767i16) as i32 },
// CHECK-NEXT:         unsafe { rdmh(-5i16, -32768i16, -32768i16) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "rdms {} {}",
// CHECK-NEXT:         unsafe { rdms(7i32, 0x40000000i32, 0x40000000i32) },
// CHECK-NEXT:         unsafe { rdms(-2147483647i32 - 1i32, 0x7fffffffi32, 0x7fffffffi32) }
// CHECK-NEXT:     );
// CHECK-NEXT:     let a: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0x67452301u32, 0xefcdab89u32, 0x98badcfeu32, 0x10325476u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let w: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1u32, 0xdeadbeefu32, 0x12345678u32, 0xffffffffu32],
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { p32(c"sha1".as_ptr(), sha1(a, 0xc3d2e1f0u32, w)) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"sha1h %08x\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vsha1h_u32(0xc3d2e1f0u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let x: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         xar(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [0x0123456789abcdefu64, 0xfedcba9876543210u64],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [0x1111111111111111u64, 0x8000000000000001u64],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"xar %016llx %016llx\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u64::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         p32(
// CHECK-NEXT:             c"sm3".as_ptr(),
// CHECK-NEXT:             sm3(
// CHECK-NEXT:                 a,
// CHECK-NEXT:                 w,
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_3]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [3u32, 5u32, 7u32, 9u32],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let h: core::simd::Simd<f16, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             1.5f64 as f16,
// CHECK-NEXT:             -2.0f64 as f16,
// CHECK-NEXT:             65504.0f64 as f16,
// CHECK-NEXT:             0.25f64 as f16,
// CHECK-NEXT:             -0.0f64 as f16,
// CHECK-NEXT:             3.0f64 as f16,
// CHECK-NEXT:             -65504.0f64 as f16,
// CHECK-NEXT:             7.0f64 as f16,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"hmax %g\n".as_ptr(), hmax(h) as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
