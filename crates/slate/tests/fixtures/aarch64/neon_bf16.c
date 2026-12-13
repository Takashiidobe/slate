/* { dg-options "-march=armv8.6-a+bf16" } */
#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void print_f32x4(const char *name, float32x4_t v) {
  float out[4];
  vst1q_f32(out, v);
  printf("%s %.6g %.6g %.6g %.6g\n", name, out[0], out[1], out[2], out[3]);
}

static void print_bf16x8(const char *name, bfloat16x8_t v) {
  unsigned short bits[8];
  memcpy(bits, &v, sizeof bits);
  printf("%s", name);
  for (int i = 0; i < 8; i++)
    printf(" %04x", bits[i]);
  printf("\n");
}

static void print_bf16x4(const char *name, bfloat16x4_t v) {
  print_bf16x8(name, vcombine_bf16(v, vdup_n_bf16(vcvth_bf16_f32(0.0f))));
}

static unsigned short scalar_bits(bfloat16_t s) {
  unsigned short bits;
  memcpy(&bits, &s, sizeof bits);
  return bits;
}

__attribute__((noinline)) static void conversions(const float *f) {
  float32x4_t a = vld1q_f32(f);
  float32x4_t b = vld1q_f32(f + 4);
  bfloat16x4_t h = vcvt_bf16_f32(a);
  bfloat16x8_t q = vcvtq_high_bf16_f32(vcvtq_low_bf16_f32(a), b);
  print_bf16x4("vcvt_bf16", h);
  print_bf16x8("vcvtq_low", vcvtq_low_bf16_f32(b));
  print_bf16x8("vcvtq_high", q);
  print_f32x4("vcvt_f32", vcvt_f32_bf16(h));
  print_f32x4("vcvtq_low_f32", vcvtq_low_f32_bf16(q));
  print_f32x4("vcvtq_high_f32", vcvtq_high_f32_bf16(q));
  for (int i = 0; i < 8; i++)
    printf("vcvth %d %04x %.6g\n", i, scalar_bits(vcvth_bf16_f32(f[i])), vcvtah_f32_bf16(vcvth_bf16_f32(f[i])));
}

__attribute__((noinline)) static void arithmetic(const float *f) {
  bfloat16x8_t q = vcvtq_high_bf16_f32(vcvtq_low_bf16_f32(vld1q_f32(f)), vld1q_f32(f + 4));
  bfloat16x8_t r = vcvtq_high_bf16_f32(vcvtq_low_bf16_f32(vdupq_n_f32(0.75f)), vld1q_f32(f));
  bfloat16x4_t lo = vget_low_bf16(q);
  print_f32x4("vbfdotq", vbfdotq_f32(vdupq_n_f32(1.0f), q, r));
  float32x2_t d = vbfdot_f32(vdup_n_f32(0.5f), lo, vget_high_bf16(r));
  printf("vbfdot %.6g %.6g\n", vget_lane_f32(d, 0), vget_lane_f32(d, 1));
  print_f32x4("vbfdotq_lane", vbfdotq_lane_f32(vdupq_n_f32(0.0f), q, vget_high_bf16(r), 1));
  print_f32x4("vbfmlalbq", vbfmlalbq_f32(vdupq_n_f32(0.5f), q, r));
  print_f32x4("vbfmlaltq", vbfmlaltq_f32(vdupq_n_f32(0.5f), q, r));
  print_f32x4("vbfmlalbq_lane", vbfmlalbq_lane_f32(vdupq_n_f32(0.0f), q, lo, 3));
  print_f32x4("vbfmlaltq_laneq", vbfmlaltq_laneq_f32(vdupq_n_f32(0.0f), q, r, 6));
  print_f32x4("vbfmmlaq", vbfmmlaq_f32(vdupq_n_f32(-1.0f), q, r));
}

__attribute__((noinline)) static void lanes(const float *f) {
  bfloat16_t mem[8];
  for (int i = 0; i < 8; i++)
    mem[i] = vcvth_bf16_f32(f[i] * 2.0f);
  bfloat16x8_t q = vld1q_bf16(mem);
  bfloat16x4_t d = vld1_bf16(mem + 2);
  print_bf16x8("vld1q", q);
  print_bf16x4("vld1", d);
  print_bf16x8("vld1q_lane", vld1q_lane_bf16(mem + 7, q, 0));
  print_bf16x4("vld1_lane", vld1_lane_bf16(mem, d, 3));
  print_bf16x4("vset_lane", vset_lane_bf16(mem[5], d, 1));
  print_bf16x8("vsetq_lane", vsetq_lane_bf16(mem[1], q, 6));
  printf("vget_lane %04x %04x\n", scalar_bits(vget_lane_bf16(d, 2)), scalar_bits(vgetq_lane_bf16(q, 7)));
  printf("vduph_lane %04x %04x\n", scalar_bits(vduph_lane_bf16(d, 1)), scalar_bits(vduph_laneq_bf16(q, 4)));
  print_bf16x4("vdup_lane", vdup_lane_bf16(d, 2));
  print_bf16x8("vdupq_laneq", vdupq_laneq_bf16(q, 5));
  print_bf16x8("vdupq_n", vdupq_n_bf16(mem[3]));
  print_bf16x4("vcopy_lane", vcopy_lane_bf16(d, 0, vget_high_bf16(q), 3));
  print_bf16x8("vcopyq_laneq", vcopyq_laneq_bf16(q, 2, q, 7));
  bfloat16_t out[8];
  vst1q_bf16(out, vcombine_bf16(vget_high_bf16(q), d));
  vst1_lane_bf16(out + 1, d, 0);
  vst1q_lane_bf16(out + 2, q, 7);
  print_bf16x8("vst1q", vld1q_bf16(out));
  bfloat16x4x2_t pair = vld2_bf16(mem);
  vst2_bf16(out, pair);
  print_bf16x8("vld2_vst2", vld1q_bf16(out));
  print_bf16x4("reinterpret", vreinterpret_bf16_u16(vadd_u16(vreinterpret_u16_bf16(d), vdup_n_u16(1))));
}

__attribute__((noinline)) static void shifts(const float *f) {
  short raw[4];
  for (int i = 0; i < 4; i++)
    raw[i] = (short)(f[i + 2] * 1000.0f);
  int16x4_t s = vld1_s16(raw);
  uint8x8_t u = vreinterpret_u8_s16(s);
  int32x4_t sl = vshll_n_s16(s, 16);
  uint16x8_t ul = vshll_n_u8(u, 3);
  int64x2_t ql = vshll_n_s32(vget_low_s32(sl), 7);
  printf("vshll_n_s16 %d %d %d %d\n", vgetq_lane_s32(sl, 0), vgetq_lane_s32(sl, 1), vgetq_lane_s32(sl, 2), vgetq_lane_s32(sl, 3));
  printf("vshll_n_u8 %u %u %u %u\n", vgetq_lane_u16(ul, 0), vgetq_lane_u16(ul, 3), vgetq_lane_u16(ul, 5), vgetq_lane_u16(ul, 7));
  printf("vshll_n_s32 %lld %lld\n", (long long)vgetq_lane_s64(ql, 0), (long long)vgetq_lane_s64(ql, 1));
  uint32x4_t full = vshll_n_u16(vreinterpret_u16_s16(s), 16);
  printf("vshll_n_u16 %08x %08x\n", vgetq_lane_u32(full, 0), vgetq_lane_u32(full, 3));
}

int main(int argc, char **argv) {
  (void)argv;
  float f[8];
  for (int i = 0; i < 8; i++)
    f[i] = (float)(i * argc) / 3.0f - 1.0f;
  f[6] = 1.00390625f * argc;
  f[7] = -3.0e-39f * argc;
  conversions(f);
  arithmetic(f);
  lanes(f);
  shifts(f);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.6-a+bf16" }
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.bfmlalb"]
// CHECK-NEXT:     fn __slate_intrinsic_803a601ed4248ca(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.bfmlalt"]
// CHECK-NEXT:     fn __slate_intrinsic_8c52991ba87cd418(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.bfdot.v4f32.v8bf16"]
// CHECK-NEXT:     fn __slate_intrinsic_b198a4a079c1821c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.bfmmla"]
// CHECK-NEXT:     fn __slate_intrinsic_b90db83e5f2ead3c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.bfdot.v2f32.v4bf16"]
// CHECK-NEXT:     fn __slate_intrinsic_e82902325634c99(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<u16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 2>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bfloat16x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfdotq_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_b198a4a079c1821c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfdot_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 4>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_e82902325634c99(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfmlalbq_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_803a601ed4248ca(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfmlaltq_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_8c52991ba87cd418(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfmmlaq_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_b90db83e5f2ead3c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p2,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtah_f32_bf16(__p0: slate_support::bf16) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<u32, f32>(
// CHECK-NEXT:             ((slate_support::bf16::to_bits(__p0) as u16) as u32) << 16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvth_bf16_f32(__p0: f32) -> slate_support::bf16 {
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_f32(__p0);
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcombine_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p1,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_n_bf16(__p0: slate_support::bf16) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_n_bf16(__p0: slate_support::bf16) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_high_bf16(__p0: core::simd::Simd<u16, 8>) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [4, 5, 6, 7]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_low_bf16(__p0: core::simd::Simd<u16, 8>) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [0, 1, 2, 3]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvt_bf16_f32(__p0: core::simd::Simd<f32, 4>) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtq_high_bf16_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::simd::simd_swizzle!(
// CHECK-NEXT:                         slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                                     __p1,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         [0, 1, 2, 3, 0, 0, 0, 0]
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 1, 2, 3, 8, 9, 10, 11]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtq_low_bf16_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                                 __p0,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::simd::Simd::splat(
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(0u16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpret_u16_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpret_bf16_u16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvt_f32_bf16(__p0_824: core::simd::Simd<u16, 4>) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<u32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             __p0_824,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::num::SimdUint::cast::<u32>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) << core::simd::Simd::splat(16u32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let __ret_824: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<f32, 4>>([[V_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret_824;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtq_high_f32_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe { vcvt_f32_bf16(vget_high_bf16(__p0)) };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtq_low_f32_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe { vcvt_f32_bf16(vget_low_bf16(__p0)) };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn print_f32x4(name: *const u8, v: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     let mut out: [f32; 4] = [0 as f32; 4];
// CHECK-NEXT:     let __s1: core::simd::Simd<f32, 4> = v;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (out.as_mut_ptr() as *mut core::simd::Simd<f32, 4>)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                         __s1,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %.6g %.6g %.6g %.6g\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             out[0] as f64,
// CHECK-NEXT:             out[1] as f64,
// CHECK-NEXT:             out[2] as f64,
// CHECK-NEXT:             out[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn print_bf16x8(name: *const u8, mut v: core::simd::Simd<u16, 8>) {
// CHECK-NEXT:     let mut bits: [u16; 8] = [0u16; 8];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             bits.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<[u16; 8]>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %04x".as_ptr(), bits[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn print_bf16x4(name: *const u8, v: core::simd::Simd<u16, 4>) {
// CHECK-NEXT:     unsafe { print_bf16x8(name, vcombine_bf16(v, vdup_n_bf16(vcvth_bf16_f32(0.0f32)))) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn scalar_bits(mut s: slate_support::bf16) -> u16 {
// CHECK-NEXT:     let mut bits: u16 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(s) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(bits) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<u16>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     bits
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn conversions(f: &[f32]) {
// CHECK-NEXT:     let mut [[V_0]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = [[V_0]];
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr().add(4) as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = [[V_1]];
// CHECK-NEXT:     let h: core::simd::Simd<u16, 4> = unsafe { vcvt_bf16_f32(a) };
// CHECK-NEXT:     let q: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         vcvtq_high_bf16_f32(vcvtq_low_bf16_f32(a), b)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { print_bf16x4(c"vcvt_bf16".as_ptr(), h) };
// CHECK-NEXT:     unsafe { print_bf16x8(c"vcvtq_low".as_ptr(), vcvtq_low_bf16_f32(b)) };
// CHECK-NEXT:     unsafe { print_bf16x8(c"vcvtq_high".as_ptr(), q) };
// CHECK-NEXT:     unsafe { print_f32x4(c"vcvt_f32".as_ptr(), vcvt_f32_bf16(h)) };
// CHECK-NEXT:     unsafe { print_f32x4(c"vcvtq_low_f32".as_ptr(), vcvtq_low_f32_bf16(q)) };
// CHECK-NEXT:     unsafe { print_f32x4(c"vcvtq_high_f32".as_ptr(), vcvtq_high_f32_bf16(q)) };
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"vcvth %d %04x %.6g\n".as_ptr(),
// CHECK-NEXT:                 i,
// CHECK-NEXT:                 scalar_bits(vcvth_bf16_f32(f[i as usize])) as i32,
// CHECK-NEXT:                 vcvtah_f32_bf16(vcvth_bf16_f32(f[i as usize])) as f64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn arithmetic(f: &[f32]) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_0]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<u16, 8> = unsafe { vcvtq_low_bf16_f32([[V_0]]) };
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr().add(4) as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let q: core::simd::Simd<u16, 8> = unsafe { vcvtq_high_bf16_f32([[V_1]], [[V_2]]) };
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         vcvtq_low_bf16_f32(
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vdupq_n_f32(0.75f32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_4:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_4]] = __ret;
// CHECK-NEXT:     let r: core::simd::Simd<u16, 8> = unsafe { vcvtq_high_bf16_f32([[V_3]], [[V_4]]) };
// CHECK-NEXT:     let lo: core::simd::Simd<u16, 4> = unsafe { vget_low_bf16(q) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfdotq".as_ptr(),
// CHECK-NEXT:             vbfdotq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vdupq_n_f32(1.0f32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 q,
// CHECK-NEXT:                 r,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         vbfdot_f32(
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vdup_n_f32(0.5f32),
// CHECK-NEXT:             ),
// CHECK-NEXT:             lo,
// CHECK-NEXT:             vget_high_bf16(r),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_5:__v[0-9]+]]: f32;
// CHECK-NEXT:     let __s0: core::simd::Simd<f32, 2> = d;
// CHECK-NEXT:     let __ret: f32 = __s0[0] as f32;
// CHECK-NEXT:     [[V_5]] = __ret;
// CHECK-NEXT:     let mut [[V_6:__v[0-9]+]]: f32;
// CHECK-NEXT:     let __s0: core::simd::Simd<f32, 2> = d;
// CHECK-NEXT:     let __ret: f32 = __s0[1] as f32;
// CHECK-NEXT:     [[V_6]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vbfdot %.6g %.6g\n".as_ptr(), [[V_5]] as f64, [[V_6]] as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_7:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_808: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(0.0f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_808: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_808: core::simd::Simd<u16, 4> = unsafe { vget_high_bf16(r) };
// CHECK-NEXT:     let mut [[V_8:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             __s2_808,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [1, 1, 1, 1]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_8]] = __ret;
// CHECK-NEXT:     let __ret_808: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfdotq_f32(
// CHECK-NEXT:             __s0_808,
// CHECK-NEXT:             __s1_808,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 [[V_8]],
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_7]] = __ret_808;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfdotq_lane".as_ptr(), [[V_7]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmlalbq".as_ptr(),
// CHECK-NEXT:             vbfmlalbq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vdupq_n_f32(0.5f32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 q,
// CHECK-NEXT:                 r,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmlaltq".as_ptr(),
// CHECK-NEXT:             vbfmlaltq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vdupq_n_f32(0.5f32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 q,
// CHECK-NEXT:                 r,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_9:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_816: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(0.0f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_816: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_816: core::simd::Simd<u16, 4> = lo;
// CHECK-NEXT:     let mut [[V_10:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_10]] = __ret;
// CHECK-NEXT:     let mut [[V_11:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_11]] = __ret;
// CHECK-NEXT:     let mut [[V_12:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_12]] = __ret;
// CHECK-NEXT:     let mut [[V_13:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_13]] = __ret;
// CHECK-NEXT:     let mut [[V_14:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_14]] = __ret;
// CHECK-NEXT:     let mut [[V_15:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_15]] = __ret;
// CHECK-NEXT:     let mut [[V_16:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_16]] = __ret;
// CHECK-NEXT:     let mut [[V_17:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_816;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_17]] = __ret;
// CHECK-NEXT:     let __ret_816: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfmlalbq_f32(
// CHECK-NEXT:             __s0_816,
// CHECK-NEXT:             __s1_816,
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_10]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_11]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_12]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_13]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_14]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_15]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_16]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_17]]) as u16,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_9]] = __ret_816;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfmlalbq_lane".as_ptr(), [[V_9]]) };
// CHECK-NEXT:     let mut [[V_18:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_822: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vdupq_n_f32(0.0f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_822: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_822: core::simd::Simd<u16, 8> = r;
// CHECK-NEXT:     let mut [[V_19:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_19]] = __ret;
// CHECK-NEXT:     let mut [[V_20:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_20]] = __ret;
// CHECK-NEXT:     let mut [[V_21:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_21]] = __ret;
// CHECK-NEXT:     let mut [[V_22:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_22]] = __ret;
// CHECK-NEXT:     let mut [[V_23:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_23]] = __ret;
// CHECK-NEXT:     let mut [[V_24:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_24]] = __ret;
// CHECK-NEXT:     let mut [[V_25:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_25]] = __ret;
// CHECK-NEXT:     let mut [[V_26:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_822;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[6]);
// CHECK-NEXT:     [[V_26]] = __ret;
// CHECK-NEXT:     let __ret_822: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfmlaltq_f32(
// CHECK-NEXT:             __s0_822,
// CHECK-NEXT:             __s1_822,
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_19]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_20]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_21]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_22]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_23]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_24]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_25]]) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits([[V_26]]) as u16,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_18]] = __ret_822;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfmlaltq_laneq".as_ptr(), [[V_18]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmmlaq".as_ptr(),
// CHECK-NEXT:             vbfmmlaq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vdupq_n_f32(-1.0f32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 q,
// CHECK-NEXT:                 r,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn lanes(f: &[f32]) {
// CHECK-NEXT:     let mut mem: [slate_support::bf16; 8] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         mem[i as usize] = unsafe { vcvth_bf16_f32(f[i as usize] * 2.0f32) };
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut [[V_1]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (mem.as_mut_ptr() as *mut core::simd::Simd<u16, 8>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let q: core::simd::Simd<u16, 8> = [[V_1]];
// CHECK-NEXT:     let mut [[V_2]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 (mem.as_mut_ptr().add(2) as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let d: core::simd::Simd<u16, 4> = [[V_2]];
// CHECK-NEXT:     unsafe { print_bf16x8(c"vld1q".as_ptr(), q) };
// CHECK-NEXT:     unsafe { print_bf16x4(c"vld1".as_ptr(), d) };
// CHECK-NEXT:     let mut [[V_3]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::simd::Simd::splat(
// CHECK-NEXT:                         slate_support::bf16::to_bits(*mem.as_mut_ptr().add(7)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [8, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vld1q_lane".as_ptr(), [[V_3]]) };
// CHECK-NEXT:     let mut [[V_4]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::simd::Simd::splat(
// CHECK-NEXT:                         slate_support::bf16::to_bits(*mem.as_mut_ptr()),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 1, 2, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_4]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x4(c"vld1_lane".as_ptr(), [[V_4]]) };
// CHECK-NEXT:     let mut [[V_5]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __s0: slate_support::bf16 = mem[5];
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 __s1,
// CHECK-NEXT:                 core::simd::Simd::splat(slate_support::bf16::to_bits(__s0)),
// CHECK-NEXT:                 [0, 5, 2, 3]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_5]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x4(c"vset_lane".as_ptr(), [[V_5]]) };
// CHECK-NEXT:     let mut [[V_6]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s0: slate_support::bf16 = mem[1];
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 __s1,
// CHECK-NEXT:                 core::simd::Simd::splat(slate_support::bf16::to_bits(__s0)),
// CHECK-NEXT:                 [0, 1, 2, 3, 4, 5, 14, 7]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_6]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vsetq_lane".as_ptr(), [[V_6]]) };
// CHECK-NEXT:     let mut [[V_7]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[2]);
// CHECK-NEXT:     [[V_7]] = __ret;
// CHECK-NEXT:     let [[V_8]]: i32 = unsafe { scalar_bits([[V_7]]) as i32 };
// CHECK-NEXT:     let mut [[V_9]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[7]);
// CHECK-NEXT:     [[V_9]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vget_lane %04x %04x\n".as_ptr(),
// CHECK-NEXT:             [[V_8]],
// CHECK-NEXT:             scalar_bits([[V_9]]) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_10]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[1]);
// CHECK-NEXT:     [[V_10]] = __ret;
// CHECK-NEXT:     let [[V_11]]: i32 = unsafe { scalar_bits([[V_10]]) as i32 };
// CHECK-NEXT:     let mut [[V_12]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[4]);
// CHECK-NEXT:     [[V_12]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vduph_lane %04x %04x\n".as_ptr(),
// CHECK-NEXT:             [[V_11]],
// CHECK-NEXT:             scalar_bits([[V_12]]) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_13]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __s0_48: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let mut [[V_14]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s0_48;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [2, 2, 2, 2]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_14]] = __ret;
// CHECK-NEXT:     let __ret_48: core::simd::Simd<u16, 4> = [[V_14]];
// CHECK-NEXT:     [[V_13]] = __ret_48;
// CHECK-NEXT:     unsafe { print_bf16x4(c"vdup_lane".as_ptr(), [[V_13]]) };
// CHECK-NEXT:     let mut [[V_15]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s0_50: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let mut [[V_16]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s0_50;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [5, 5, 5, 5, 5, 5, 5, 5]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_16]] = __ret;
// CHECK-NEXT:     let __ret_50: core::simd::Simd<u16, 8> = [[V_16]];
// CHECK-NEXT:     [[V_15]] = __ret_50;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vdupq_laneq".as_ptr(), [[V_15]]) };
// CHECK-NEXT:     unsafe { print_bf16x8(c"vdupq_n".as_ptr(), vdupq_n_bf16(mem[3])) };
// CHECK-NEXT:     let mut [[V_17]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let __s0_322: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     let __s2_322: core::simd::Simd<u16, 4> = unsafe { vget_high_bf16(q) };
// CHECK-NEXT:     let mut [[V_27:__v[0-9]+]]: core::simd::Simd<u16, 4>;
// CHECK-NEXT:     let mut [[V_18]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = __s2_322;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[3]);
// CHECK-NEXT:     [[V_18]] = __ret;
// CHECK-NEXT:     let __s0: slate_support::bf16 = [[V_18]];
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 4> = __s0_322;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 __s1,
// CHECK-NEXT:                 core::simd::Simd::splat(slate_support::bf16::to_bits(__s0)),
// CHECK-NEXT:                 [4, 1, 2, 3]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_27]] = __ret;
// CHECK-NEXT:     let __ret_322: core::simd::Simd<u16, 4> = [[V_27]];
// CHECK-NEXT:     [[V_17]] = __ret_322;
// CHECK-NEXT:     unsafe { print_bf16x4(c"vcopy_lane".as_ptr(), [[V_17]]) };
// CHECK-NEXT:     let mut [[V_19]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s0_348: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_348: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let mut [[V_20]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let mut [[V_21]]: slate_support::bf16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = __s2_348;
// CHECK-NEXT:     let __ret: slate_support::bf16 = slate_support::bf16::from_bits(__s0[7]);
// CHECK-NEXT:     [[V_21]] = __ret;
// CHECK-NEXT:     let __s0: slate_support::bf16 = [[V_21]];
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 8> = __s0_348;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 __s1,
// CHECK-NEXT:                 core::simd::Simd::splat(slate_support::bf16::to_bits(__s0)),
// CHECK-NEXT:                 [0, 1, 10, 3, 4, 5, 6, 7]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_20]] = __ret;
// CHECK-NEXT:     let __ret_348: core::simd::Simd<u16, 8> = [[V_20]];
// CHECK-NEXT:     [[V_19]] = __ret_348;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vcopyq_laneq".as_ptr(), [[V_19]]) };
// CHECK-NEXT:     let mut out: [slate_support::bf16; 8] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 8> = unsafe { vcombine_bf16(vget_high_bf16(q), d) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (out.as_mut_ptr() as *mut core::simd::Simd<u16, 8>)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                         __s1,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 4> = d;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *out.as_mut_ptr().add(1) = slate_support::bf16::from_bits(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __s1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )[0],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let __s1: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *out.as_mut_ptr().add(2) = slate_support::bf16::from_bits(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __s1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )[7],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut [[V_22]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (out.as_mut_ptr() as *mut core::simd::Simd<u16, 8>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_22]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vst1q".as_ptr(), [[V_22]]) };
// CHECK-NEXT:     let mut [[V_23]]: bfloat16x4x2_t;
// CHECK-NEXT:     let mut __ret: bfloat16x4x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let [[V_24]]: *mut () = core::ptr::addr_of_mut!(__ret) as *mut ();
// CHECK-NEXT:     let [[V_25]]: *const () = mem.as_mut_ptr() as *const ();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ([[V_24]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     ([[V_25]] as *mut core::simd::Simd<u16, 4>).read_unaligned(),
// CHECK-NEXT:                     ([[V_25]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:                         .wrapping_offset(1 as isize)
// CHECK-NEXT:                         .read_unaligned(),
// CHECK-NEXT:                     [0, 2, 4, 6]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ([[V_24]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:             .wrapping_offset(1 as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     ([[V_25]] as *mut core::simd::Simd<u16, 4>).read_unaligned(),
// CHECK-NEXT:                     ([[V_25]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:                         .wrapping_offset(1 as isize)
// CHECK-NEXT:                         .read_unaligned(),
// CHECK-NEXT:                     [1, 3, 5, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_23]] = __ret;
// CHECK-NEXT:     let pair: bfloat16x4x2_t = [[V_23]];
// CHECK-NEXT:     let __s1: bfloat16x4x2_t = pair;
// CHECK-NEXT:     let [[V_26]]: *mut () = out.as_mut_ptr() as *mut ();
// CHECK-NEXT:     let [[V_28:__v[0-9]+]]: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             __s1.val[0],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_29:__v[0-9]+]]: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             __s1.val[1],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ([[V_26]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         [[V_28]],
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         [[V_29]],
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 4, 1, 5]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ([[V_26]] as *mut core::simd::Simd<u16, 4>)
// CHECK-NEXT:             .wrapping_offset(1 as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         [[V_28]],
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         [[V_29]],
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [2, 6, 3, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_30:__v[0-9]+]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (out.as_mut_ptr() as *mut core::simd::Simd<u16, 8>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_30]] = __ret;
// CHECK-NEXT:     unsafe { print_bf16x8(c"vld2_vst2".as_ptr(), [[V_30]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"reinterpret".as_ptr(),
// CHECK-NEXT:             vreinterpret_bf16_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vadd_u16(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::uint16x4_t>(
// CHECK-NEXT:                             vreinterpret_u16_bf16(d),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::uint16x4_t>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                                 core::arch::aarch64::vdup_n_u16(1u16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn shifts(f: &[f32]) {
// CHECK-NEXT:     let mut raw: [i16; 4] = [0i16; 4];
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         raw[i as usize] = (f[(i + 2) as usize] * 1000.0f32) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut [[V_1]]: core::simd::Simd<i16, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 (raw.as_mut_ptr() as *mut core::simd::Simd<i16, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let s: core::simd::Simd<i16, 4> = [[V_1]];
// CHECK-NEXT:     let u: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpret_u8_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_2]]: core::simd::Simd<i32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<i16, 4> = s;
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i32>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) << core::simd::Simd::splat(16i32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let sl: core::simd::Simd<i32, 4> = [[V_2]];
// CHECK-NEXT:     let mut [[V_3]]: core::simd::Simd<u16, 8>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 8> = u;
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::num::SimdUint::cast::<u16>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) << core::simd::Simd::splat(3u16),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     let ul: core::simd::Simd<u16, 8> = [[V_3]];
// CHECK-NEXT:     let mut [[V_4]]: core::simd::Simd<i64, 2>;
// CHECK-NEXT:     let __s0: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vget_low_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     sl,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::num::SimdInt::cast::<i64>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) << core::simd::Simd::splat(7i64),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_4]] = __ret;
// CHECK-NEXT:     let ql: core::simd::Simd<i64, 2> = [[V_4]];
// CHECK-NEXT:     let mut [[V_5]]: i32;
// CHECK-NEXT:     let __s0: core::simd::Simd<i32, 4> = sl;
// CHECK-NEXT:     let __ret: i32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[0] as u32) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_5]] = __ret;
// CHECK-NEXT:     let mut [[V_6]]: i32;
// CHECK-NEXT:     let __s0: core::simd::Simd<i32, 4> = sl;
// CHECK-NEXT:     let __ret: i32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[1] as u32) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_6]] = __ret;
// CHECK-NEXT:     let mut [[V_7]]: i32;
// CHECK-NEXT:     let __s0: core::simd::Simd<i32, 4> = sl;
// CHECK-NEXT:     let __ret: i32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[2] as u32) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_7]] = __ret;
// CHECK-NEXT:     let mut [[V_8]]: i32;
// CHECK-NEXT:     let __s0: core::simd::Simd<i32, 4> = sl;
// CHECK-NEXT:     let __ret: i32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[3] as u32) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_8]] = __ret;
// CHECK-NEXT:     println!("vshll_n_s16 {} {} {} {}", [[V_5]], [[V_6]], [[V_7]], [[V_8]]);
// CHECK-NEXT:     let mut [[V_9]]: u16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = ul;
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[0] as u16) as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_9]] = __ret;
// CHECK-NEXT:     let mut [[V_10]]: u16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = ul;
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[3] as u16) as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_10]] = __ret;
// CHECK-NEXT:     let mut [[V_11]]: u16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = ul;
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[5] as u16) as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_11]] = __ret;
// CHECK-NEXT:     let mut [[V_12]]: u16;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 8> = ul;
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[7] as u16) as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_12]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshll_n_u8 %u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             [[V_9]] as i32,
// CHECK-NEXT:             [[V_10]] as i32,
// CHECK-NEXT:             [[V_11]] as i32,
// CHECK-NEXT:             [[V_12]] as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_13]]: i64;
// CHECK-NEXT:     let __s0: core::simd::Simd<i64, 2> = ql;
// CHECK-NEXT:     let __ret: i64 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[0] as u64) as i64
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_13]] = __ret;
// CHECK-NEXT:     let mut [[V_14]]: i64;
// CHECK-NEXT:     let __s0: core::simd::Simd<i64, 2> = ql;
// CHECK-NEXT:     let __ret: i64 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[1] as u64) as i64
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_14]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshll_n_s32 %lld %lld\n".as_ptr(),
// CHECK-NEXT:             [[V_13]] as i64,
// CHECK-NEXT:             [[V_14]] as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_15]]: core::simd::Simd<u32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpret_u16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::num::SimdUint::cast::<u32>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) << core::simd::Simd::splat(16u32),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_15]] = __ret;
// CHECK-NEXT:     let full: core::simd::Simd<u32, 4> = [[V_15]];
// CHECK-NEXT:     let mut [[V_16]]: u32;
// CHECK-NEXT:     let __s0: core::simd::Simd<u32, 4> = full;
// CHECK-NEXT:     let __ret: u32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[0] as u32) as u32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_16]] = __ret;
// CHECK-NEXT:     let mut [[V_17]]: u32;
// CHECK-NEXT:     let __s0: core::simd::Simd<u32, 4> = full;
// CHECK-NEXT:     let __ret: u32 = unsafe {
// CHECK-NEXT:         (core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             __s0,
// CHECK-NEXT:         )[3] as u32) as u32
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_17]] = __ret;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"vshll_n_u16 %08x %08x\n".as_ptr(), [[V_16]], [[V_17]]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut f: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         f[i as usize] = ((i * argc) as f32) / 3.0f32 - 1.0f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     f[6] = 1.0039063f32 * (argc as f32);
// CHECK-NEXT:     f[7] = -3.0e-39f32 * (argc as f32);
// CHECK-NEXT:     unsafe { conversions(f.as_slice()) };
// CHECK-NEXT:     unsafe { arithmetic(f.as_slice()) };
// CHECK-NEXT:     unsafe { lanes(f.as_slice()) };
// CHECK-NEXT:     unsafe { shifts(f.as_slice()) };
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
