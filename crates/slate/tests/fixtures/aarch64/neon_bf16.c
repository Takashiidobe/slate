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
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_b198a4a079c1821c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             <core::simd::Simd<f32, 4>>::from(__p0),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x2_t,
// CHECK-NEXT:     __p1: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT:     __p2: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT: ) -> core::arch::aarch64::float32x2_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::float32x2_t = core::arch::aarch64::float32x2_t::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __slate_intrinsic_e82902325634c99(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                                 <core::simd::Simd<f32, 2>>::from(__p0),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                                 <core::simd::Simd<u16, 4>>::from(__p1),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                                 <core::simd::Simd<u16, 4>>::from(__p2),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vbfmlalbq_f32(
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_803a601ed4248ca(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             <core::simd::Simd<f32, 4>>::from(__p0),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_8c52991ba87cd418(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             <core::simd::Simd<f32, 4>>::from(__p0),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p2: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_b90db83e5f2ead3c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             <core::simd::Simd<f32, 4>>::from(__p0),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT:     __p1: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         <core::simd::Simd<u16, 4>>::from(__p0),
// CHECK-NEXT:         <core::simd::Simd<u16, 4>>::from(__p1),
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
// CHECK-NEXT: unsafe fn vdup_n_bf16(__p0: slate_support::bf16) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(__p0) as u16,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             }
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_high_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         core::simd::simd_swizzle!(__p0, __p0, [4, 5, 6, 7]),
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_low_bf16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         core::simd::simd_swizzle!(__p0, __p0, [0, 1, 2, 3]),
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvt_bf16_f32(
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT: ) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                                 <core::simd::Simd<f32, 4>>::from(__p0),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtq_high_bf16_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p1: core::arch::aarch64::float32x4_t,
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
// CHECK-NEXT:                                     <core::simd::Simd<f32, 4>>::from(__p1),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::float32x4_t,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                                 <core::simd::Simd<f32, 4>>::from(__p0),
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
// CHECK-NEXT:     __p0: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT: ) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 <core::simd::Simd<u16, 4>>::from(__p0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpret_bf16_u16(
// CHECK-NEXT:     __p0: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT: ) -> core::arch::aarch64::uint16x4_t {
// CHECK-NEXT:     let __ret: core::arch::aarch64::uint16x4_t = core::arch::aarch64::uint16x4_t::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 <core::simd::Simd<u16, 4>>::from(__p0),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvt_f32_bf16(
// CHECK-NEXT:     __p0_824: core::arch::aarch64::uint16x4_t,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<u32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             <core::simd::Simd<u16, 4>>::from(__p0_824),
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
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_f32(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::arch::aarch64::float32x4_t::from(v),
// CHECK-NEXT:         )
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
// CHECK-NEXT: unsafe fn print_bf16x4(name: *const u8, v: core::arch::aarch64::uint16x4_t) {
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
// CHECK-NEXT: unsafe fn conversions(f: *const f32) {
// CHECK-NEXT:     let a: core::arch::aarch64::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld1q_f32(f)
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::arch::aarch64::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld1q_f32(f.add(4))
// CHECK-NEXT:     };
// CHECK-NEXT:     let h: core::arch::aarch64::uint16x4_t = unsafe { vcvt_bf16_f32(a) };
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
// CHECK-NEXT:                 scalar_bits(vcvth_bf16_f32(*f.offset(i as isize))) as i32,
// CHECK-NEXT:                 vcvtah_f32_bf16(vcvth_bf16_f32(*f.offset(i as isize))) as f64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn arithmetic(f: *const f32) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let q: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         vcvtq_high_bf16_f32(
// CHECK-NEXT:             vcvtq_low_bf16_f32(core::arch::aarch64::vld1q_f32(f)),
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f.add(4)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let r: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         vcvtq_high_bf16_f32(
// CHECK-NEXT:             vcvtq_low_bf16_f32(core::arch::aarch64::vdupq_n_f32(0.75f32)),
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let lo: core::arch::aarch64::uint16x4_t = unsafe { vget_low_bf16(q) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfdotq".as_ptr(),
// CHECK-NEXT:             vbfdotq_f32(core::arch::aarch64::vdupq_n_f32(1.0f32), q, r),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: core::arch::aarch64::float32x2_t = unsafe {
// CHECK-NEXT:         vbfdot_f32(core::arch::aarch64::vdup_n_f32(0.5f32), lo, vget_high_bf16(r))
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vbfdot %.6g %.6g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f32::<{ 0i32 }>(d) as f64,
// CHECK-NEXT:             core::arch::aarch64::vget_lane_f32::<{ 1i32 }>(d) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut [[V_0]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_808: core::arch::aarch64::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupq_n_f32(0.0f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_808: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_808: core::arch::aarch64::uint16x4_t = unsafe { vget_high_bf16(r) };
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             <core::simd::Simd<u16, 4>>::from(__s2_808),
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
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let __ret_808: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfdotq_f32(
// CHECK-NEXT:             __s0_808,
// CHECK-NEXT:             __s1_808,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 [[V_1]],
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret_808;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfdotq_lane".as_ptr(), [[V_0]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmlalbq".as_ptr(),
// CHECK-NEXT:             vbfmlalbq_f32(core::arch::aarch64::vdupq_n_f32(0.5f32), q, r),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmlaltq".as_ptr(),
// CHECK-NEXT:             vbfmlaltq_f32(core::arch::aarch64::vdupq_n_f32(0.5f32), q, r),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_816: core::arch::aarch64::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupq_n_f32(0.0f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_816: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_816: core::arch::aarch64::uint16x4_t = lo;
// CHECK-NEXT:     let __ret_816: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfmlalbq_f32(
// CHECK-NEXT:             __s0_816,
// CHECK-NEXT:             __s1_816,
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vget_lane_u16::<{ 3i32 }>(__s2_816),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret_816;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfmlalbq_lane".as_ptr(), [[V_2]]) };
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __s0_822: core::arch::aarch64::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vdupq_n_f32(0.0f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let __s1_822: core::simd::Simd<u16, 8> = q;
// CHECK-NEXT:     let __s2_822: core::simd::Simd<u16, 8> = r;
// CHECK-NEXT:     let __ret_822: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         vbfmlaltq_f32(
// CHECK-NEXT:             __s0_822,
// CHECK-NEXT:             __s1_822,
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                         slate_support::bf16::to_bits(
// CHECK-NEXT:                             slate_support::bf16::from_bits(
// CHECK-NEXT:                                 core::arch::aarch64::vgetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                                     core::arch::aarch64::uint16x8_t::from(__s2_822),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ) as u16,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret_822;
// CHECK-NEXT:     unsafe { print_f32x4(c"vbfmlaltq_laneq".as_ptr(), [[V_3]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_f32x4(
// CHECK-NEXT:             c"vbfmmlaq".as_ptr(),
// CHECK-NEXT:             vbfmmlaq_f32(core::arch::aarch64::vdupq_n_f32(-1.0f32), q, r),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn lanes(f: *const f32) {
// CHECK-NEXT:     let mut mem: [slate_support::bf16; 8] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         mem[i as usize] = unsafe { vcvth_bf16_f32(*f.offset(i as isize) * 2.0f32) };
// CHECK-NEXT:     }
// CHECK-NEXT:     let q: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::aarch64::vld1q_u16(mem.as_mut_ptr() as *const u16) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::arch::aarch64::uint16x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld1_u16(mem.as_mut_ptr().add(2) as *const u16)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { print_bf16x8(c"vld1q".as_ptr(), q) };
// CHECK-NEXT:     unsafe { print_bf16x4(c"vld1".as_ptr(), d) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vld1q_lane".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_lane_u16::<{ 0i32 }>(
// CHECK-NEXT:                     mem.as_mut_ptr().add(7) as *const u16,
// CHECK-NEXT:                     core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"vld1_lane".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vld1_lane_u16::<{ 3i32 }>(
// CHECK-NEXT:                 mem.as_mut_ptr() as *const u16,
// CHECK-NEXT:                 d,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"vset_lane".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vset_lane_u16::<{ 1i32 }>(
// CHECK-NEXT:                 slate_support::bf16::to_bits(mem[5]),
// CHECK-NEXT:                 d,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vsetq_lane".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vsetq_lane_u16::<{ 6i32 }>(
// CHECK-NEXT:                     slate_support::bf16::to_bits(mem[1]),
// CHECK-NEXT:                     core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vget_lane %04x %04x\n".as_ptr(),
// CHECK-NEXT:             scalar_bits(
// CHECK-NEXT:                 slate_support::bf16::from_bits(
// CHECK-NEXT:                     core::arch::aarch64::vget_lane_u16::<{ 2i32 }>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             scalar_bits(
// CHECK-NEXT:                 slate_support::bf16::from_bits(
// CHECK-NEXT:                     core::arch::aarch64::vgetq_lane_u16::<{ 7i32 }>(
// CHECK-NEXT:                         core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vduph_lane %04x %04x\n".as_ptr(),
// CHECK-NEXT:             scalar_bits(
// CHECK-NEXT:                 slate_support::bf16::from_bits(
// CHECK-NEXT:                     core::arch::aarch64::vduph_lane_u16::<{ 1i32 }>(d),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             scalar_bits(
// CHECK-NEXT:                 slate_support::bf16::from_bits(
// CHECK-NEXT:                     core::arch::aarch64::vduph_laneq_u16::<{ 4i32 }>(
// CHECK-NEXT:                         core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"vdup_lane".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vdup_lane_u16::<{ 2i32 }>(d),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vdupq_laneq".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vdupq_laneq_u16::<{ 5i32 }>(
// CHECK-NEXT:                     core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { print_bf16x8(c"vdupq_n".as_ptr(), vdupq_n_bf16(mem[3])) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"vcopy_lane".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcopy_lane_u16::<{ 0i32 }, { 3i32 }>(
// CHECK-NEXT:                 d,
// CHECK-NEXT:                 vget_high_bf16(q),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vcopyq_laneq".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vcopyq_laneq_u16::<{ 2i32 }, { 7i32 }>(
// CHECK-NEXT:                     core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                     core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut out: [slate_support::bf16; 8] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u16(
// CHECK-NEXT:             out.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x8_t::from(vcombine_bf16(vget_high_bf16(q), d)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_lane_u16::<{ 0i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(1) as *mut u16,
// CHECK-NEXT:             d,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_u16::<{ 7i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(2) as *mut u16,
// CHECK-NEXT:             core::arch::aarch64::uint16x8_t::from(q),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vst1q".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_u16(out.as_mut_ptr() as *const u16),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let pair: bfloat16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, bfloat16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_u16(mem.as_mut_ptr() as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_u16(
// CHECK-NEXT:             out.as_mut_ptr() as *mut u16,
// CHECK-NEXT:             core::mem::transmute::<bfloat16x4x2_t, core::arch::aarch64::uint16x4x2_t>(
// CHECK-NEXT:                 pair,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x8(
// CHECK-NEXT:             c"vld2_vst2".as_ptr(),
// CHECK-NEXT:             <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_u16(out.as_mut_ptr() as *const u16),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         print_bf16x4(
// CHECK-NEXT:             c"reinterpret".as_ptr(),
// CHECK-NEXT:             vreinterpret_bf16_u16(
// CHECK-NEXT:                 core::arch::aarch64::vadd_u16(
// CHECK-NEXT:                     vreinterpret_u16_bf16(d),
// CHECK-NEXT:                     core::arch::aarch64::vdup_n_u16(1u16),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn shifts(f: *const f32) {
// CHECK-NEXT:     let mut raw: [i16; 4] = [0i16; 4];
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         raw[i as usize] = ((unsafe { *f.offset((i + 2) as isize) }) * 1000.0f32) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     let s: core::arch::aarch64::int16x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vld1_s16(raw.as_mut_ptr() as *const i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     let u: core::arch::aarch64::uint8x8_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vreinterpret_u8_s16(s)
// CHECK-NEXT:     };
// CHECK-NEXT:     let sl: core::arch::aarch64::int32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshll_n_s16::<{ 16i32 }>(s)
// CHECK-NEXT:     };
// CHECK-NEXT:     let ul: core::arch::aarch64::uint16x8_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshll_n_u8::<{ 3i32 }>(u)
// CHECK-NEXT:     };
// CHECK-NEXT:     let ql: core::arch::aarch64::int64x2_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshll_n_s32::<{ 7i32 }>(
// CHECK-NEXT:             core::arch::aarch64::vget_low_s32(sl),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vshll_n_s16 {} {} {} {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vgetq_lane_s32::<{ 0i32 }>(sl) },
// CHECK-NEXT:         unsafe { core::arch::aarch64::vgetq_lane_s32::<{ 1i32 }>(sl) },
// CHECK-NEXT:         unsafe { core::arch::aarch64::vgetq_lane_s32::<{ 2i32 }>(sl) },
// CHECK-NEXT:         unsafe { core::arch::aarch64::vgetq_lane_s32::<{ 3i32 }>(sl) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshll_n_u8 %u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ 0i32 }>(ul) as i32,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ 3i32 }>(ul) as i32,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ 5i32 }>(ul) as i32,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ 7i32 }>(ul) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshll_n_s32 %lld %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s64::<{ 0i32 }>(ql) as i64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s64::<{ 1i32 }>(ql) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let full: core::arch::aarch64::uint32x4_t = unsafe {
// CHECK-NEXT:         core::arch::aarch64::vshll_n_u16::<{ 16i32 }>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpret_u16_s16(s),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshll_n_u16 %08x %08x\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ 0i32 }>(full),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ 3i32 }>(full),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:     unsafe { conversions(f.as_mut_ptr() as *const f32) };
// CHECK-NEXT:     unsafe { arithmetic(f.as_mut_ptr() as *const f32) };
// CHECK-NEXT:     unsafe { lanes(f.as_mut_ptr() as *const f32) };
// CHECK-NEXT:     unsafe { shifts(f.as_mut_ptr() as *const f32) };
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
