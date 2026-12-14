#include <arm_neon.h>

int main(void) {
  uint8x16_t sel = vbslq_u8(vdupq_n_u8(0xf0), vdupq_n_u8(0x1d), vdupq_n_u8(0x62));
  uint8x16_t bits = vcntq_u8(sel);
  uint8x16x2_t zipped = vzipq_u8(sel, bits);
  int32x4_t cvt = vcvtq_s32_f32(vdupq_n_f32(-7.75f));
  uint8x8_t narrow = vmovn_u16(vdupq_n_u16(0x1234));
  uint8x8_t table = vtbl1_u8(vcreate_u8(0x0706050403020100ull), vdup_n_u8(5));
  int16x8_t rdmul = vqrdmulhq_s16(vdupq_n_s16(12345), vdupq_n_s16(-23456));
  int sum = vgetq_lane_u8(sel, 0) + vgetq_lane_u8(bits, 3) + vgetq_lane_u8(zipped.val[1], 1) +
            vgetq_lane_s32(cvt, 2) + vget_lane_u8(narrow, 0) + vget_lane_u8(table, 0) +
            vgetq_lane_s16(rdmul, 4);
  return sum & 0xff;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let sel: core::arch::arm::uint8x16_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vbslq_u8(
// CHECK-NEXT:             core::arch::arm::vdupq_n_u8(240u8),
// CHECK-NEXT:             core::arch::arm::vdupq_n_u8(0x1du8),
// CHECK-NEXT:             core::arch::arm::vdupq_n_u8(0x62u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let bits: core::arch::arm::uint8x16_t = unsafe { core::arch::arm::vcntq_u8(sel) };
// CHECK-NEXT:     let zipped: core::arch::arm::uint8x16x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vzipq_u8(sel, bits)
// CHECK-NEXT:     };
// CHECK-NEXT:     let cvt: core::arch::arm::int32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vcvtq_s32_f32(core::arch::arm::vdupq_n_f32(-7.75f32))
// CHECK-NEXT:     };
// CHECK-NEXT:     let narrow: core::arch::arm::uint8x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vmovn_u16(core::arch::arm::vdupq_n_u16(0x1234u16))
// CHECK-NEXT:     };
// CHECK-NEXT:     let table: core::arch::arm::uint8x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vtbl1_u8(
// CHECK-NEXT:             core::arch::arm::vcreate_u8(0x0706050403020100u64),
// CHECK-NEXT:             core::arch::arm::vdup_n_u8(5u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let rdmul: core::arch::arm::int16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vqrdmulhq_s16(
// CHECK-NEXT:             core::arch::arm::vdupq_n_s16(12345i16),
// CHECK-NEXT:             core::arch::arm::vdupq_n_s16(-23456i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let sum: i32 = unsafe {
// CHECK-NEXT:         (core::arch::arm::vgetq_lane_u8::<{ 0i32 }>(sel) as i32)
// CHECK-NEXT:             + (core::arch::arm::vgetq_lane_u8::<{ 3i32 }>(bits) as i32)
// CHECK-NEXT:             + (core::arch::arm::vgetq_lane_u8::<{ 1i32 }>(zipped.1) as i32)
// CHECK-NEXT:             + core::arch::arm::vgetq_lane_s32::<{ 2i32 }>(cvt)
// CHECK-NEXT:             + (core::arch::arm::vget_lane_u8::<{ 0i32 }>(narrow) as i32)
// CHECK-NEXT:             + (core::arch::arm::vget_lane_u8::<{ 0i32 }>(table) as i32)
// CHECK-NEXT:             + (core::arch::arm::vgetq_lane_s16::<{ 4i32 }>(rdmul) as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     sum & 0xff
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
