#include <arm_fp16.h>
#include <arm_neon.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void show(const char *name, const void *v, int bytes) {
  unsigned char b[16];
  memcpy(b, v, (size_t)bytes);
  printf("%s", name);
  for (int i = 0; i < bytes; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

#define SHOW(name, v)                                                                              \
  do {                                                                                             \
    __typeof__(v) shown_ = (v);                                                                    \
    show(name, &shown_, (int)sizeof shown_);                                                       \
  } while (0)

static void vectors(int seed) {
  int16x4_t s16 = {(int16_t)(30000 + seed), -32768, 1234, (int16_t)(-7 * seed)};
  int16x4_t t16 = {(int16_t)(20000 - seed), -32768, -4321, 99};
  int32x4_t s32 = {0x7fffffff, (int32_t)(-5 * seed), 65536, -2};
  int32x4_t t32 = {0x40000000, 1 << 20, -65536, (int32_t)(3 * seed)};
  uint8x8_t u8 = {(uint8_t)(250 + seed), 1, 128, 255, 0, 17, 200, 3};
  uint8x8_t v8 = {7, 255, (uint8_t)(128 + seed), 255, 1, 18, 100, 4};
  int8x8_t i8 = {(int8_t)(-128 + seed), 127, -1, 5, -128, 64, -64, 0};
  uint16x8_t u16 = {65535, (uint16_t)(1 + seed), 300, 65000, 0, 256, 255, 1024};
  float32x2_t f = {1.5f * (float)seed, -0.25f};
  float32x2_t g = {2.0f, 3.0f + (float)seed};

  SHOW("vqdmulh_s16", vqdmulh_s16(s16, t16));
  SHOW("vqdmulhq_s32", vqdmulhq_s32(s32, t32));
  SHOW("vqrdmulh_s16", vqrdmulh_s16(s16, t16));
  SHOW("vhadd_u8", vhadd_u8(u8, v8));
  SHOW("vhadd_s8", vhadd_s8(i8, vreinterpret_s8_u8(v8)));
  SHOW("vrhaddq_u16", vrhaddq_u16(u16, vdupq_n_u16((uint16_t)seed)));
  SHOW("vhsub_s16", vhsub_s16(s16, t16));
  SHOW("vqshl_s32", vqshl_s32(vget_low_s32(s32), vdup_n_s32(seed)));
  SHOW("vqshl_u8", vqshl_u8(u8, vdup_n_s8((int8_t)(seed - 2))));
  SHOW("vrshl_s16", vrshl_s16(s16, vdup_n_s16((int16_t)(-seed - 1))));
  SHOW("vqrshlq_s32", vqrshlq_s32(s32, vdupq_n_s32(seed)));
  SHOW("vqmovn_s32", vqmovn_s32(s32));
  SHOW("vqmovn_u16", vqmovn_u16(u16));
  SHOW("vqmovun_s32", vqmovun_s32(s32));
  SHOW("vqabs_s8", vqabs_s8(i8));
  SHOW("vqneg_s16", vqneg_s16(s16));
  SHOW("vcnt_u8", vcnt_u8(u8));
  SHOW("vcls_s16", vcls_s16(s16));
  SHOW("vqdmull_s16", vqdmull_s16(s16, t16));
  SHOW("vrhadd_s8", vrhadd_s8(i8, vdup_n_s8((int8_t)(seed - 3))));
  SHOW("vrshlq_u32", vrshlq_u32(vreinterpretq_u32_s32(s32), vdupq_n_s32(-seed - 4)));
  SHOW("vrecps_f32", vrecps_f32(f, g));
  SHOW("vrsqrts_f32", vrsqrts_f32(f, g));
}

static void scalars(int seed) {
  int8_t b = (int8_t)(120 + seed);
  int16_t h = (int16_t)(-32760 - seed);
  int32_t s = 0x7ffffff0 + seed;
  uint64_t d = UINT64_MAX - (uint64_t)seed;
  double x = 2.5 * seed;
  float y = -1.75f * (float)seed;

  printf("vqaddb_s8 %d\n", vqaddb_s8(b, 10));
  printf("vqaddh_u16 %u\n", vqaddh_u16((uint16_t)(65530 + seed), 9));
  printf("vqadds_s32 %d\n", vqadds_s32(s, 100));
  printf("vqaddd_u64 %llu\n", (unsigned long long)vqaddd_u64(d, 5));
  printf("vqsubb_u8 %u\n", vqsubb_u8((uint8_t)seed, 9));
  printf("vqabsb_s8 %d\n", vqabsb_s8((int8_t)(-128 + seed - 1)));
  printf("vqnegs_s32 %d\n", vqnegs_s32(INT32_MIN + seed - 1));
  printf("vqdmulhh_s16 %d\n", vqdmulhh_s16(h, h));
  printf("vqdmulhs_s32 %d\n", vqdmulhs_s32(s, -s));
  printf("vqdmullh_s16 %d\n", vqdmullh_s16(h, (int16_t)(1000 * seed)));
  printf("vqdmulls_s32 %lld\n", (long long)vqdmulls_s32(INT32_MIN, INT32_MIN + seed - 1));
  printf("vqmovnh_s16 %d\n", vqmovnh_s16((int16_t)(300 * seed)));
  printf("vqmovnd_u64 %u\n", vqmovnd_u64(d));
  printf("vqmovuns_s32 %u\n", vqmovuns_s32(-seed));
  printf("vqrshlh_s16 %d\n", vqrshlh_s16(h, (int16_t)(-seed - 2)));
  printf("vqshlb_u8 %u\n", vqshlb_u8((uint8_t)(100 + seed), 2));
  printf("vrshld_s64 %lld\n", (long long)vrshld_s64(-1000001LL * seed, -3));
  printf("vshld_u64 %llu\n", (unsigned long long)vshld_u64(d, -(int64_t)(seed + 60)));
  printf("vsqaddb_u8 %u\n", vsqaddb_u8((uint8_t)(250 + seed), (int8_t)-100));
  printf("vuqaddh_s16 %d\n", vuqaddh_s16((int16_t)(32000 + seed), 1000));
  printf("vabdd_f64 %g\n", vabdd_f64(x, -x));
  printf("vabds_f32 %g\n", vabds_f32(y, 3.0f));
  printf("vabsd_s64 %lld\n", (long long)vabsd_s64(INT64_MIN + seed - 1));
  printf("vcaged_f64 %llx\n", (unsigned long long)vcaged_f64(x, -x));
  printf("vcalts_f32 %x\n", vcalts_f32(y, 1.0f));
  printf("vcvtad_s64_f64 %lld\n", (long long)vcvtad_s64_f64(x));
  printf("vcvtms_s32_f32 %d\n", vcvtms_s32_f32(y));
  printf("vcvtd_u32_f64 %u %u\n", vcvtd_u32_f64(-x), vcvtd_u32_f64(1e20 * seed));
  printf("vcvts_s32_f32 %d\n", vcvts_s32_f32(nanf("") * (float)seed));
  printf("vcvtns_s32_f32 %d\n", vcvtns_s32_f32(y));
  printf("vcvtxd_f32_f64 %a\n", (double)vcvtxd_f32_f64(1.0 + 0x1p-30 * seed));
  printf("vmulxs_f32 %g\n", vmulxs_f32(y, 4.0f));
  printf("vpaddd_s64 %lld\n", (long long)vpaddd_s64(vdupq_n_s64(seed * 1000000000000LL)));
  printf("vpmaxs_f32 %g\n", vpmaxs_f32((float32x2_t){y, 0.5f}));
  printf("vpminnmqd_f64 %g\n", vpminnmqd_f64((float64x2_t){x, nan("")}));
  printf("vrecpes_f32 %a\n", (double)vrecpes_f32(3.0f * (float)seed));
  printf("vrsqrtes_f32 %a\n", (double)vrsqrtes_f32(5.0f * (float)seed));
  printf("vrecpxd_f64 %a\n", vrecpxd_f64(x));
  printf("vrsqrtsd_f64 %g\n", vrsqrtsd_f64(x, 0.5));
}

__attribute__((target("v8.3a"))) static void complex_add(int seed) {
  float32x2_t a = {1.0f * (float)seed, 2.0f};
  float32x2_t b = {3.0f, -4.0f * (float)seed};
  float64x2_t c = {0.5 * seed, -1.5};
  float64x2_t d = {2.25, 8.0};
  SHOW("vcadd_rot90_f32", vcadd_rot90_f32(a, b));
  SHOW("vcaddq_rot270_f64", vcaddq_rot270_f64(c, d));
}

__attribute__((target("fullfp16"))) static void half_forms(int seed) {
  float16x4_t a = {(float16_t)(1.5f * (float)seed), (float16_t)-2.0f, (float16_t)0.25f, (float16_t)7.0f};
  float16x4_t b = {(float16_t)2.0f, (float16_t)(0.5f * (float)seed), (float16_t)-3.0f, (float16_t)1.0f};
  SHOW("vrecps_f16", vrecps_f16(a, b));
  SHOW("vrsqrtsq_f16", vrsqrtsq_f16(vcombine_f16(a, b), vcombine_f16(b, a)));
  SHOW("vmulxh_f16", vmulxh_f16((float16_t)(3.0f * (float)seed), (float16_t)-0.5f));
  printf("vcvtah_s32_f16 %d\n", vcvtah_s32_f16((float16_t)(2.5f * (float)seed)));
}

int main(int argc, char **argv) {
  (void)argv;
  vectors(argc);
  scalars(argc);
  complex_add(argc);
  half_forms(argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__3 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<i32, 4> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             16u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__6 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<f16, 8> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             16u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__7 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<f64, 2> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             16u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__8 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<u16, 8> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             16u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__4 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<i8, 8> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__5 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<f32, 2> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<i16, 4> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__9 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<u32, 4> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             16u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__10 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<u16, 4> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<u8, 8> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__11 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<f16, 4> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__12 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut shown_: core::simd::Simd<i32, 2> = $v;
// CHECK-NEXT:         show(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:             8u64 as i32,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fcvtns.i32.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_139e05c66c3f1e29([[ARG_0:arg[0-9]+]]: f32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.fptoui.sat.i32.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_13f7d82c2bcd14f1([[ARG_0]]: f64) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqxtun.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_1624f5a2a5df932c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.sisd.fcvtxn"]
// CHECK-NEXT:     fn __slate_intrinsic_1699b0ec2e7b5c70([[ARG_0]]: f64) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.scalar.uqxtn.i32.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_198e8cd6c5c79db([[ARG_0]]: u64) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.facge.i64.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_1ac4eeacb5e3d70b([[ARG_0]]: f64, [[ARG_1:arg[0-9]+]]: f64) -> u64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uqsub.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_1b407afc50446f1f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.sisd.fabd.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_2343eb0b088082d1([[ARG_0]]: f64, [[ARG_1]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqrshl.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_2417f69f41e33b8e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fminnmv.f64.v2f64"]
// CHECK-NEXT:     fn __slate_intrinsic_2a596a503c082fd7([[ARG_0]]: core::simd::Simd<f64, 2>) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uqadd.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_2a938f37a9d6724a([[ARG_0]]: u64, [[ARG_1]]: u64) -> u64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frsqrts.v2f32"]
// CHECK-NEXT:     fn __slate_intrinsic_2db2f739f8f78c3f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 2>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqdmull.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_348297f023a40f2d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqdmulh.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_3df13cd5dc06a242(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqrshl.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_47da4b9875f4bd2e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.facgt.i32.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_5a552c48c4553597([[ARG_0]]: f32, [[ARG_1]]: f32) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frsqrts.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_5d97333a44b2ce72([[ARG_0]]: f64, [[ARG_1]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frecps.v4f16"]
// CHECK-NEXT:     fn __slate_intrinsic_5e1ef088ee4a6758(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uqadd.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_611dd118c02024e9(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.urshl.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_641e712ed7e28eca(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqabs.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_68082165e9ab966e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frecpx.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_6957ccc917c24802([[ARG_0]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.add.v2i64"]
// CHECK-NEXT:     fn __slate_intrinsic_6b1441a4f890a44b([[ARG_0]]: core::simd::Simd<i64, 2>) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.srhadd.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_6cbc89de849f5fdb(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqrdmulh.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_7012250e37fbf157(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.srshl.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_79ab4babe54c435c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uhadd.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_834089d0e052a72f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.sisd.fabd.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_848cdeb6e51add98([[ARG_0]]: f32, [[ARG_1]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.abs.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_8aa16b20536bc2e8([[ARG_0]]: i64) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqxtn.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_90ab15e615f4a946(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.usqadd.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_914efdd4b7832e7a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqneg.i32"]
// CHECK-NEXT:     fn __slate_intrinsic_936c749a6451f1bc([[ARG_0]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.ctpop.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_962797dfc2e73745(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqdmulls.scalar"]
// CHECK-NEXT:     fn __slate_intrinsic_98d6f4b1743735db([[ARG_0]]: i32, [[ARG_1]]: i32) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqadd.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_9ba1550734a31716(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.shadd.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_a515c86bbce6db23(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frsqrts.v8f16"]
// CHECK-NEXT:     fn __slate_intrinsic_a610619bfb5778da(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.vcadd.rot270.v2f64"]
// CHECK-NEXT:     fn __slate_intrinsic_a6adcf1b8aada1ca(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frsqrte.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_aad2a00a745fca2a([[ARG_0]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.vcadd.rot90.v2f32"]
// CHECK-NEXT:     fn __slate_intrinsic_aadba9dc551ec737(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 2>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqdmulh.i32"]
// CHECK-NEXT:     fn __slate_intrinsic_abbea63628aa8fff([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqneg.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_b3f60ce1e72a19fe(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.ushl.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_b454e733098a2e9a([[ARG_0]]: u64, [[ARG_1]]: u64) -> u64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.urhadd.v8i16"]
// CHECK-NEXT:     fn __slate_intrinsic_be0e57a35c4d8dbb(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fcvtas.i32.f16"]
// CHECK-NEXT:     fn __slate_intrinsic_c03f2a5c5beaf720([[ARG_0]]: f16) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frecpe.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_c099e3b2a239ce08([[ARG_0]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.shsub.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_c3eb2a5edf39ea4f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fmaxv.f32.v2f32"]
// CHECK-NEXT:     fn __slate_intrinsic_c56b978d94c41a98([[ARG_0]]: core::simd::Simd<f32, 2>) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqxtn.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_c91748221e380a57(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fcvtas.i64.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_ca576acea8102eb9([[ARG_0]]: f64) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.srshl.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_cce0f6ecc406c518([[ARG_0]]: i64, [[ARG_1]]: i64) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uqxtn.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_d10b707fe99eaef3(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.fptosi.sat.i32.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_dac2dda9670d8b20([[ARG_0]]: f32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.cls.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_db9c7a6821ac6a9f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqdmulh.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_de5d5ee0f3465405(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.frecps.v2f32"]
// CHECK-NEXT:     fn __slate_intrinsic_df31427163c37fe3(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 2>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.uqshl.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_e13a2943808b9b99(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.suqadd.v4i16"]
// CHECK-NEXT:     fn __slate_intrinsic_e1613870ac17d237(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 4>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqadd.i32"]
// CHECK-NEXT:     fn __slate_intrinsic_e5a38467d43b54bb([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.sqshl.v2i32"]
// CHECK-NEXT:     fn __slate_intrinsic_e5d59f48c2c7ff85(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 2>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fcvtms.i32.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_ebeb257b2ac1937e([[ARG_0]]: f32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fmulx.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_f4f6568892627b96([[ARG_0]]: f32, [[ARG_1]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fmulx.f16"]
// CHECK-NEXT:     fn __slate_intrinsic_fa88003319914c8e([[ARG_0]]: f16, [[ARG_1]]: f16) -> f16;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrecps_f16(
// CHECK-NEXT:     __p0: core::simd::Simd<f16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<f16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_5e1ef088ee4a6758(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrsqrtsq_f16(
// CHECK-NEXT:     __p0: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_a610619bfb5778da(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcls_s16(__p0: core::simd::Simd<i16, 4>) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_db9c7a6821ac6a9f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcnt_u8(__p0: core::simd::Simd<u8, 8>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_962797dfc2e73745(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcombine_f16(
// CHECK-NEXT:     __p0: core::simd::Simd<f16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<f16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f16, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p1,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_n_u16(__p0: u16) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__p0, __p0, __p0, __p0, __p0, __p0, __p0, __p0],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_n_s32(__p0: i32) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__p0, __p0, __p0, __p0]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_n_s64(__p0: i64) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__p0, __p0]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_n_s8(__p0: i8) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let __ret: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__p0, __p0, __p0, __p0, __p0, __p0, __p0, __p0],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_n_s32(__p0: i32) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__p0, __p0]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_n_s16(__p0: i16) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__p0, __p0, __p0, __p0]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_low_s32(__p0: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 2> = core::simd::simd_swizzle!(__p0, __p0, [0, 1]);
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vhadd_u8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<u8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_834089d0e052a72f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vhadd_s8(
// CHECK-NEXT:     __p0: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<i8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             __slate_intrinsic_a515c86bbce6db23(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __p0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __p1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vhsub_s16(
// CHECK-NEXT:     __p0: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_c3eb2a5edf39ea4f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqabs_s8(__p0: core::simd::Simd<i8, 8>) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             __slate_intrinsic_68082165e9ab966e(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __p0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmulhq_s32(
// CHECK-NEXT:     __p0: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_3df13cd5dc06a242(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmulh_s16(
// CHECK-NEXT:     __p0: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_de5d5ee0f3465405(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmull_s16(
// CHECK-NEXT:     __p0: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_348297f023a40f2d(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovn_u16(__p0: core::simd::Simd<u16, 8>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_d10b707fe99eaef3(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovn_s32(__p0: core::simd::Simd<i32, 4>) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_90ab15e615f4a946(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovun_s32(__p0: core::simd::Simd<i32, 4>) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_1624f5a2a5df932c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqneg_s16(__p0: core::simd::Simd<i16, 4>) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_b3f60ce1e72a19fe(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqrdmulh_s16(
// CHECK-NEXT:     __p0: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_7012250e37fbf157(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqrshlq_s32(
// CHECK-NEXT:     __p0: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_47da4b9875f4bd2e(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqshl_u8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<i8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_e13a2943808b9b99(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqshl_s32(
// CHECK-NEXT:     __p0: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<i32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_e5d59f48c2c7ff85(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrecps_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<f32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_df31427163c37fe3(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrhaddq_u16(
// CHECK-NEXT:     __p0: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<u16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_be0e57a35c4d8dbb(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrhadd_s8(
// CHECK-NEXT:     __p0: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<i8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             __slate_intrinsic_6cbc89de849f5fdb(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __p0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                     __p1,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrshlq_u32(
// CHECK-NEXT:     __p0: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_641e712ed7e28eca(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrshl_s16(
// CHECK-NEXT:     __p0: core::simd::Simd<i16, 4>,
// CHECK-NEXT:     __p1: core::simd::Simd<i16, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i16, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_79ab4babe54c435c(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 4>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrsqrts_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<f32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_2db2f739f8f78c3f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fcma,jsconv,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcadd_rot90_f32(
// CHECK-NEXT:     __p0: core::simd::Simd<f32, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<f32, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_aadba9dc551ec737(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vabdd_f64(__p0: f64, __p1: f64) -> f64 {
// CHECK-NEXT:     let __ret: f64 = unsafe { __slate_intrinsic_2343eb0b088082d1(__p0, __p1) as f64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vabds_f32(__p0: f32, __p1: f32) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_848cdeb6e51add98(__p0, __p1) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vabsd_s64(__p0: i64) -> i64 {
// CHECK-NEXT:     let __ret: i64 = unsafe { __slate_intrinsic_8aa16b20536bc2e8(__p0) as i64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcaged_f64(__p0: f64, __p1: f64) -> u64 {
// CHECK-NEXT:     let __ret: u64 = unsafe { __slate_intrinsic_1ac4eeacb5e3d70b(__p0, __p1) as u64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcalts_f32(__p0: f32, __p1: f32) -> u32 {
// CHECK-NEXT:     let __ret: u32 = unsafe { __slate_intrinsic_5a552c48c4553597(__p1, __p0) as u32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvts_s32_f32(__p0: f32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_dac2dda9670d8b20(__p0) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtd_u32_f64(__p0: f64) -> u32 {
// CHECK-NEXT:     let __ret: u32 = unsafe { __slate_intrinsic_13f7d82c2bcd14f1(__p0) as u32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtad_s64_f64(__p0: f64) -> i64 {
// CHECK-NEXT:     let __ret: i64 = unsafe { __slate_intrinsic_ca576acea8102eb9(__p0) as i64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtms_s32_f32(__p0: f32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_ebeb257b2ac1937e(__p0) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtns_s32_f32(__p0: f32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_139e05c66c3f1e29(__p0) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtxd_f32_f64(__p0: f64) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_1699b0ec2e7b5c70(__p0) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmulxs_f32(__p0: f32, __p1: f32) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_f4f6568892627b96(__p0, __p1) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vpaddd_s64(__p0: core::simd::Simd<i64, 2>) -> i64 {
// CHECK-NEXT:     let __ret: i64 = unsafe { __slate_intrinsic_6b1441a4f890a44b(__p0) as i64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vpmaxs_f32(__p0: core::simd::Simd<f32, 2>) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_c56b978d94c41a98(__p0) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vpminnmqd_f64(__p0: core::simd::Simd<f64, 2>) -> f64 {
// CHECK-NEXT:     let __ret: f64 = unsafe { __slate_intrinsic_2a596a503c082fd7(__p0) as f64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqabsb_s8(__p0: i8) -> i8 {
// CHECK-NEXT:     let __ret: i8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_68082165e9ab966e(core::simd::Simd::splat(__p0))[0] as i8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqaddd_u64(__p0: u64, __p1: u64) -> u64 {
// CHECK-NEXT:     let __ret: u64 = unsafe { __slate_intrinsic_2a938f37a9d6724a(__p0, __p1) as u64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqaddh_u16(__p0: u16, __p1: u16) -> u16 {
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_611dd118c02024e9(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqaddb_s8(__p0: i8, __p1: i8) -> i8 {
// CHECK-NEXT:     let __ret: i8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_9ba1550734a31716(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as i8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqadds_s32(__p0: i32, __p1: i32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_e5a38467d43b54bb(__p0, __p1) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmulhs_s32(__p0: i32, __p1: i32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_abbea63628aa8fff(__p0, __p1) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmulhh_s16(__p0: i16, __p1: i16) -> i16 {
// CHECK-NEXT:     let __ret: i16 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_de5d5ee0f3465405(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as i16
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmulls_s32(__p0: i32, __p1: i32) -> i64 {
// CHECK-NEXT:     let __ret: i64 = unsafe { __slate_intrinsic_98d6f4b1743735db(__p0, __p1) as i64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqdmullh_s16(__p0: i16, __p1: i16) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_348297f023a40f2d(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovnh_s16(__p0: i16) -> i8 {
// CHECK-NEXT:     let __ret: i8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_c91748221e380a57(core::simd::Simd::splat(__p0))[0] as i8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovnd_u64(__p0: u64) -> u32 {
// CHECK-NEXT:     let __ret: u32 = unsafe { __slate_intrinsic_198e8cd6c5c79db(__p0) as u32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqmovuns_s32(__p0: i32) -> u16 {
// CHECK-NEXT:     let __ret: u16 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_1624f5a2a5df932c(core::simd::Simd::splat(__p0 as u32))[0]
// CHECK-NEXT:             as u16
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqnegs_s32(__p0: i32) -> i32 {
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_936c749a6451f1bc(__p0) as i32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqrshlh_s16(__p0: i16, __p1: i16) -> i16 {
// CHECK-NEXT:     let __ret: i16 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_2417f69f41e33b8e(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as i16
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqshlb_u8(__p0: u8, __p1: i8) -> u8 {
// CHECK-NEXT:     let __ret: u8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_e13a2943808b9b99(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1 as u8),
// CHECK-NEXT:         )[0] as u8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vqsubb_u8(__p0: u8, __p1: u8) -> u8 {
// CHECK-NEXT:     let __ret: u8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_1b407afc50446f1f(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1),
// CHECK-NEXT:         )[0] as u8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrecpes_f32(__p0: f32) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_c099e3b2a239ce08(__p0) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrecpxd_f64(__p0: f64) -> f64 {
// CHECK-NEXT:     let __ret: f64 = unsafe { __slate_intrinsic_6957ccc917c24802(__p0) as f64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpretq_u32_s32(
// CHECK-NEXT:     __p0: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<u32, 4>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpret_s8_u8(__p0: core::simd::Simd<u8, 8>) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrshld_s64(__p0: i64, __p1: i64) -> i64 {
// CHECK-NEXT:     let __ret: i64 = unsafe { __slate_intrinsic_cce0f6ecc406c518(__p0, __p1) as i64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrsqrtes_f32(__p0: f32) -> f32 {
// CHECK-NEXT:     let __ret: f32 = unsafe { __slate_intrinsic_aad2a00a745fca2a(__p0) as f32 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vrsqrtsd_f64(__p0: f64, __p1: f64) -> f64 {
// CHECK-NEXT:     let __ret: f64 = unsafe { __slate_intrinsic_5d97333a44b2ce72(__p0, __p1) as f64 };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vshld_u64(__p0: u64, __p1: i64) -> u64 {
// CHECK-NEXT:     let __ret: u64 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_b454e733098a2e9a(__p0, __p1 as u64) as u64
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vsqaddb_u8(__p0: u8, __p1: i8) -> u8 {
// CHECK-NEXT:     let __ret: u8 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_914efdd4b7832e7a(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1 as u8),
// CHECK-NEXT:         )[0] as u8
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vuqaddh_s16(__p0: i16, __p1: u16) -> i16 {
// CHECK-NEXT:     let __ret: i16 = unsafe {
// CHECK-NEXT:         __slate_intrinsic_e1613870ac17d237(
// CHECK-NEXT:             core::simd::Simd::splat(__p0),
// CHECK-NEXT:             core::simd::Simd::splat(__p1 as i16),
// CHECK-NEXT:         )[0] as i16
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fcma,jsconv,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcaddq_rot270_f64(
// CHECK-NEXT:     __p0: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __p1: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_a6adcf1b8aada1ca(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const u8, v: *const (), bytes: i32) {
// CHECK-NEXT:     let mut b: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             v as *const u8,
// CHECK-NEXT:             b.as_mut_ptr(),
// CHECK-NEXT:             (bytes as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..bytes {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %02x".as_ptr(), b[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn vectors(seed: i32) {
// CHECK-NEXT:     let s16: core::simd::Simd<i16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [(30000 + seed) as i16, -32768i16, 1234i16, (-7 * seed) as i16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let t16: core::simd::Simd<i16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [(20000 - seed) as i16, -32768i16, -4321i16, 99i16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let s32: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0x7fffffffi32, (-5 * seed) as i32, 65536i32, -2i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let t32: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0x40000000i32, 1i32 << 20i32, -65536i32, (3 * seed) as i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let u8: core::simd::Simd<u8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [(250 + seed) as u8, 1u8, 128u8, 255u8, 0u8, 17u8, 200u8, 3u8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let v8: core::simd::Simd<u8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [7u8, 255u8, (128 + seed) as u8, 255u8, 1u8, 18u8, 100u8, 4u8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let i8: core::simd::Simd<i8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [(-128 + seed) as i8, 127i8, -1i8, 5i8, -128i8, 64i8, -64i8, 0i8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let u16: core::simd::Simd<u16, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [65535u16, (1 + seed) as u16, 300u16, 65000u16, 0u16, 256u16, 255u16, 1024u16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let f: core::simd::Simd<f32, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.5f32 * (seed as f32), -0.25f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let g: core::simd::Simd<f32, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [2.0f32, 3.0f32 + (seed as f32)],
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(c"vqdmulh_s16".as_ptr() as *mut u8, vqdmulh_s16(s16, t16));
// CHECK-NEXT:         SHOW__3!(c"vqdmulhq_s32".as_ptr() as *mut u8, vqdmulhq_s32(s32, t32));
// CHECK-NEXT:         SHOW!(c"vqrdmulh_s16".as_ptr() as *mut u8, vqrdmulh_s16(s16, t16));
// CHECK-NEXT:         SHOW__2!(c"vhadd_u8".as_ptr() as *mut u8, vhadd_u8(u8, v8));
// CHECK-NEXT:         SHOW__4!(c"vhadd_s8".as_ptr() as *mut u8, vhadd_s8(i8, vreinterpret_s8_u8(v8)));
// CHECK-NEXT:         SHOW__8!(
// CHECK-NEXT:             c"vrhaddq_u16".as_ptr() as *mut u8,
// CHECK-NEXT:             vrhaddq_u16(u16, vdupq_n_u16(seed as u16))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(c"vhsub_s16".as_ptr() as *mut u8, vhsub_s16(s16, t16));
// CHECK-NEXT:         SHOW__12!(
// CHECK-NEXT:             c"vqshl_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             vqshl_s32(vget_low_s32(s32), vdup_n_s32(seed))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vqshl_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             vqshl_u8(u8, vdup_n_s8((seed - 2) as i8))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vrshl_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             vrshl_s16(s16, vdup_n_s16((-seed - 1) as i16))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vqrshlq_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             vqrshlq_s32(s32, vdupq_n_s32(seed))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(c"vqmovn_s32".as_ptr() as *mut u8, vqmovn_s32(s32));
// CHECK-NEXT:         SHOW__2!(c"vqmovn_u16".as_ptr() as *mut u8, vqmovn_u16(u16));
// CHECK-NEXT:         SHOW__10!(c"vqmovun_s32".as_ptr() as *mut u8, vqmovun_s32(s32));
// CHECK-NEXT:         SHOW__4!(c"vqabs_s8".as_ptr() as *mut u8, vqabs_s8(i8));
// CHECK-NEXT:         SHOW!(c"vqneg_s16".as_ptr() as *mut u8, vqneg_s16(s16));
// CHECK-NEXT:         SHOW__2!(c"vcnt_u8".as_ptr() as *mut u8, vcnt_u8(u8));
// CHECK-NEXT:         SHOW!(c"vcls_s16".as_ptr() as *mut u8, vcls_s16(s16));
// CHECK-NEXT:         SHOW__3!(c"vqdmull_s16".as_ptr() as *mut u8, vqdmull_s16(s16, t16));
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vrhadd_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             vrhadd_s8(i8, vdup_n_s8((seed - 3) as i8))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__9!(
// CHECK-NEXT:             c"vrshlq_u32".as_ptr() as *mut u8,
// CHECK-NEXT:             vrshlq_u32(vreinterpretq_u32_s32(s32), vdupq_n_s32(-seed - 4))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(c"vrecps_f32".as_ptr() as *mut u8, vrecps_f32(f, g));
// CHECK-NEXT:         SHOW__5!(c"vrsqrts_f32".as_ptr() as *mut u8, vrsqrts_f32(f, g));
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scalars(seed: i32) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: i8 = (120 + seed) as i8;
// CHECK-NEXT:     let h: i16 = (-32760 - seed) as i16;
// CHECK-NEXT:     let s: i32 = 0x7ffffff0 + seed;
// CHECK-NEXT:     let d: u64 = 18446744073709551615u64.wrapping_sub(seed as u64);
// CHECK-NEXT:     let x: f64 = 2.5f64 * (seed as f64);
// CHECK-NEXT:     let y: f32 = -1.75f32 * (seed as f32);
// CHECK-NEXT:     println!("vqaddb_s8 {}", unsafe { vqaddb_s8(b, 10i8) as i32 });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqaddh_u16 %u\n".as_ptr(),
// CHECK-NEXT:             vqaddh_u16((65530 + seed) as u16, 9u16) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vqadds_s32 {}", unsafe { vqadds_s32(s, 100i32) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vqaddd_u64 %llu\n".as_ptr(), vqaddd_u64(d, 5u64) as u64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqsubb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             vqsubb_u8(seed as u8, 9u8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vqabsb_s8 {}", unsafe { vqabsb_s8((-128 + seed - 1) as i8) as i32 });
// CHECK-NEXT:     println!("vqnegs_s32 {}", unsafe { vqnegs_s32(-2147483647 - 1 + seed - 1) });
// CHECK-NEXT:     println!("vqdmulhh_s16 {}", unsafe { vqdmulhh_s16(h, h) as i32 });
// CHECK-NEXT:     println!("vqdmulhs_s32 {}", unsafe { vqdmulhs_s32(s, -s) });
// CHECK-NEXT:     println!("vqdmullh_s16 {}", unsafe { vqdmullh_s16(h, (1000 * seed) as i16) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqdmulls_s32 %lld\n".as_ptr(),
// CHECK-NEXT:             vqdmulls_s32(-2147483647i32 - 1i32, -2147483647 - 1 + seed - 1) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vqmovnh_s16 {}", unsafe { vqmovnh_s16((300 * seed) as i16) as i32 });
// CHECK-NEXT:     unsafe { slate_support::printf(c"vqmovnd_u64 %u\n".as_ptr(), vqmovnd_u64(d)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vqmovuns_s32 %u\n".as_ptr(), vqmovuns_s32(-seed) as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vqrshlh_s16 {}", unsafe { vqrshlh_s16(h, (-seed - 2) as i16) as i32 });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqshlb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             vqshlb_u8((100 + seed) as u8, 2i8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrshld_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             vrshld_s64(-1000001 * (seed as i64), -3i64) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshld_u64 %llu\n".as_ptr(),
// CHECK-NEXT:             vshld_u64(d, -((seed + 60) as i64)) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vsqaddb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             vsqaddb_u8((250 + seed) as u8, -100i32 as i8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vuqaddh_s16 {}",
// CHECK-NEXT:         unsafe { vuqaddh_s16((32000 + seed) as i16, 1000u16) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { slate_support::printf(c"vabdd_f64 %g\n".as_ptr(), vabdd_f64(x, -x)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vabds_f32 %g\n".as_ptr(), vabds_f32(y, 3.0f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vabsd_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             vabsd_s64(-9223372036854775807 - 1 + (seed as i64) - 1) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vcaged_f64 %llx\n".as_ptr(), vcaged_f64(x, -x) as u64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"vcalts_f32 %x\n".as_ptr(), vcalts_f32(y, 1.0f32)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcvtad_s64_f64 %lld\n".as_ptr(),
// CHECK-NEXT:             vcvtad_s64_f64(x) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vcvtms_s32_f32 {}", unsafe { vcvtms_s32_f32(y) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcvtd_u32_f64 %u %u\n".as_ptr(),
// CHECK-NEXT:             vcvtd_u32_f64(-x),
// CHECK-NEXT:             vcvtd_u32_f64(1e20f64 * (seed as f64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vcvts_s32_f32 {}",
// CHECK-NEXT:         unsafe { vcvts_s32_f32(f32::from_bits(0x7fc00000) * (seed as f32)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("vcvtns_s32_f32 {}", unsafe { vcvtns_s32_f32(y) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcvtxd_f32_f64 %a\n".as_ptr(),
// CHECK-NEXT:             vcvtxd_f32_f64(1.0f64 + 9.313225746154785e-10f64 * (seed as f64)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vmulxs_f32 %g\n".as_ptr(), vmulxs_f32(y, 4.0f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpaddd_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             vpaddd_s64(vdupq_n_s64((seed as i64) * 1000000000000)) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpmaxs_f32 %g\n".as_ptr(),
// CHECK-NEXT:             vpmaxs_f32(
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([y, 0.5f32]);
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpminnmqd_f64 %g\n".as_ptr(),
// CHECK-NEXT:             vpminnmqd_f64(
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [x, f64::from_bits(0x7ff8000000000000)],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrecpes_f32 %a\n".as_ptr(),
// CHECK-NEXT:             vrecpes_f32(3.0f32 * (seed as f32)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrsqrtes_f32 %a\n".as_ptr(),
// CHECK-NEXT:             vrsqrtes_f32(5.0f32 * (seed as f32)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"vrecpxd_f64 %a\n".as_ptr(), vrecpxd_f64(x)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vrsqrtsd_f64 %g\n".as_ptr(), vrsqrtsd_f64(x, 0.5f64))
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fcma,jsconv")]
// CHECK-NEXT: unsafe fn complex_add(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.0f32 * (seed as f32), 2.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<f32, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [3.0f32, -4.0f32 * (seed as f32)],
// CHECK-NEXT:     );
// CHECK-NEXT:     let c: core::simd::Simd<f64, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0.5f64 * (seed as f64), -1.5f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<f64, 2> = core::simd::Simd::from_array([2.25f64, 8.0f64]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__5!(c"vcadd_rot90_f32".as_ptr() as *mut u8, vcadd_rot90_f32(a, b));
// CHECK-NEXT:         SHOW__7!(c"vcaddq_rot270_f64".as_ptr() as *mut u8, vcaddq_rot270_f64(c, d));
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "fp16")]
// CHECK-NEXT: unsafe fn half_forms(seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<f16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [(1.5f32 * (seed as f32)) as f16, -2.0f32 as f16, 0.25f32 as f16, 7.0f32 as f16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<f16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [2.0f32 as f16, (0.5f32 * (seed as f32)) as f16, -3.0f32 as f16, 1.0f32 as f16],
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__11!(c"vrecps_f16".as_ptr() as *mut u8, vrecps_f16(a, b));
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vrsqrtsq_f16".as_ptr() as *mut u8,
// CHECK-NEXT:             vrsqrtsq_f16(vcombine_f16(a, b), vcombine_f16(b, a))
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: f16;
// CHECK-NEXT:     let __s0: f16 = (3.0f32 * (seed as f32)) as f16;
// CHECK-NEXT:     let __s1: f16 = -0.5f32 as f16;
// CHECK-NEXT:     let __ret: f16 = unsafe { __slate_intrinsic_fa88003319914c8e(__s0, __s1) as f16 };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let mut shown_: f16 = [[V_0]];
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"vmulxh_f16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(shown_) as *const (),
// CHECK-NEXT:         2u64 as i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: i32;
// CHECK-NEXT:     let __s0: f16 = (2.5f32 * (seed as f32)) as f16;
// CHECK-NEXT:     let __ret: i32 = unsafe { __slate_intrinsic_c03f2a5c5beaf720(__s0) as i32 };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     println!("vcvtah_s32_f16 {}", [[V_1]]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     vectors(argc);
// CHECK-NEXT:     scalars(argc);
// CHECK-NEXT:     unsafe { complex_add(argc) };
// CHECK-NEXT:     unsafe { half_forms(argc) };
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
