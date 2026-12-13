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
// CHECK-NEXT: #![feature(stdarch_neon_fcma)]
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
// CHECK-NEXT:     #[link_name = "llvm.fptoui.sat.i32.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_13f7d82c2bcd14f1([[ARG_0:arg[0-9]+]]: f64) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fcvtas.i32.f16"]
// CHECK-NEXT:     fn __slate_intrinsic_c03f2a5c5beaf720([[ARG_0]]: f16) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.fmulx.f16"]
// CHECK-NEXT:     fn __slate_intrinsic_fa88003319914c8e([[ARG_0]]: f16, [[ARG_1:arg[0-9]+]]: f16) -> f16;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vcvtd_u32_f64(__p0: f64) -> u32 {
// CHECK-NEXT:     let __ret: u32 = unsafe { __slate_intrinsic_13f7d82c2bcd14f1(__p0) as u32 };
// CHECK-NEXT:     __ret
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
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqdmulh_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqdmulh_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         t16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vqdmulhq_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqdmulhq_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         t32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqrdmulh_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqrdmulh_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         t16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vhadd_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vhadd_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                         v8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vhadd_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vhadd_s8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         i8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vreinterpret_s8_u8(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                     v8,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__8!(
// CHECK-NEXT:             c"vrhaddq_u16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vrhaddq_u16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                         u16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vdupq_n_u16(seed as u16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vhsub_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vhsub_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         t16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__12!(
// CHECK-NEXT:             c"vqshl_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vqshl_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vget_low_s32(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                     s32,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vdup_n_s32(seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vqshl_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vqshl_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vdup_n_s8((seed - 2) as i8),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vrshl_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vrshl_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vdup_n_s16((-seed - 1) as i16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vqrshlq_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqrshlq_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vdupq_n_s32(seed),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqmovn_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqmovn_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vqmovn_u16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vqmovn_u16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                         u16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__10!(
// CHECK-NEXT:             c"vqmovun_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqmovun_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vqabs_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vqabs_s8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         i8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqneg_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqneg_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vcnt_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vcnt_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vcls_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vcls_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vqdmull_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vqdmull_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                         t16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vrhadd_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vrhadd_s8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         i8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vdup_n_s8((seed - 3) as i8),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__9!(
// CHECK-NEXT:             c"vrshlq_u32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vrshlq_u32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vreinterpretq_u32_s32(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                     s32,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vdupq_n_s32(-seed - 4),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vrecps_f32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vrecps_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         f,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         g,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vrsqrts_f32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vrsqrts_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         f,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         g,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scalars(seed: i32) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 2> = unsafe {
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
// CHECK-NEXT:     println!("vqaddb_s8 {}", unsafe { core::arch::aarch64::vqaddb_s8(b, 10i8) as i32 });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqaddh_u16 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqaddh_u16((65530 + seed) as u16, 9u16) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vqadds_s32 {}", unsafe { core::arch::aarch64::vqadds_s32(s, 100i32) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqaddd_u64 %llu\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqaddd_u64(d, 5u64) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqsubb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqsubb_u8(seed as u8, 9u8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqabsb_s8 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqabsb_s8((-128 + seed - 1) as i8) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqnegs_s32 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqnegs_s32(-2147483647 - 1 + seed - 1) }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqdmulhh_s16 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqdmulhh_s16(h, h) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("vqdmulhs_s32 {}", unsafe { core::arch::aarch64::vqdmulhs_s32(s, -s) });
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqdmullh_s16 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqdmullh_s16(h, (1000 * seed) as i16) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqdmulls_s32 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqdmulls_s32(
// CHECK-NEXT:                 -2147483647i32 - 1i32,
// CHECK-NEXT:                 -2147483647 - 1 + seed - 1,
// CHECK-NEXT:             ) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqmovnh_s16 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqmovnh_s16((300 * seed) as i16) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqmovnd_u64 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqmovnd_u64(d),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqmovuns_s32 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqmovuns_s32(-seed) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vqrshlh_s16 {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::vqrshlh_s16(h, (-seed - 2) as i16) as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vqshlb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqshlb_u8((100 + seed) as u8, 2i8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrshld_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrshld_s64(-1000001 * (seed as i64), -3i64) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vshld_u64 %llu\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vshld_u64(d, -((seed + 60) as i64)) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vsqaddb_u8 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vsqaddb_u8((250 + seed) as u8, -100i32 as i8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "vuqaddh_s16 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vuqaddh_s16((32000 + seed) as i16, 1000u16) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vabdd_f64 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vabdd_f64(x, -x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vabds_f32 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vabds_f32(y, 3.0f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vabsd_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vabsd_s64(-9223372036854775807 - 1 + (seed as i64) - 1)
// CHECK-NEXT:                 as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcaged_f64 %llx\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcaged_f64(x, -x) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcalts_f32 %x\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcalts_f32(y, 1.0f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcvtad_s64_f64 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcvtad_s64_f64(x) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("vcvtms_s32_f32 {}", unsafe { core::arch::aarch64::vcvtms_s32_f32(y) });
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
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vcvts_s32_f32(
// CHECK-NEXT:                 f32::from_bits(0x7fc00000) * (seed as f32),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("vcvtns_s32_f32 {}", unsafe { core::arch::aarch64::vcvtns_s32_f32(y) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vcvtxd_f32_f64 %a\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcvtxd_f32_f64(
// CHECK-NEXT:                 1.0f64 + 9.313225746154785e-10f64 * (seed as f64),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vmulxs_f32 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vmulxs_f32(y, 4.0f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpaddd_s64 %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vpaddd_s64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s64((seed as i64) * 1000000000000),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpmaxs_f32 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vpmaxs_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([y, 0.5f32]);
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vpminnmqd_f64 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vpminnmqd_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [x, f64::from_bits(0x7ff8000000000000)],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrecpes_f32 %a\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrecpes_f32(3.0f32 * (seed as f32)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrsqrtes_f32 %a\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrsqrtes_f32(5.0f32 * (seed as f32)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrecpxd_f64 %a\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrecpxd_f64(x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vrsqrtsd_f64 %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrsqrtsd_f64(x, 0.5f64),
// CHECK-NEXT:         )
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
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vcadd_rot90_f32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vcadd_rot90_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"vcaddq_rot270_f64".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vcaddq_rot270_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         c,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         d,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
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
// CHECK-NEXT:         SHOW__11!(
// CHECK-NEXT:             c"vrecps_f16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vrecps_f16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vrsqrtsq_f16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vrsqrtsq_f16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vcombine_f16(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                                     a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                                     b,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vcombine_f16(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                                     b,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                                     a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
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
