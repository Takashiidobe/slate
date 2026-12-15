#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

__attribute__((target("arch=armv8.2-a+bf16"))) static unsigned bits(bfloat16_t v) {
  unsigned short out;
  memcpy(&out, &v, sizeof out);
  return out;
}

__attribute__((target("arch=armv8.2-a+bf16"), noinline)) static void lanes(const unsigned short *raw) {
  bfloat16x4_t d;
  bfloat16x8_t q;
  memcpy(&d, raw, sizeof d);
  memcpy(&q, raw, sizeof q);
  bfloat16x4_t dup = vdup_laneq_bf16(q, 7);
  bfloat16x8_t dupq = vdupq_laneq_bf16(q, 5);
  printf("%x %x %x %x\n", bits(vduph_lane_bf16(d, 0)), bits(vduph_lane_bf16(d, 3)), bits(vduph_laneq_bf16(q, 6)),
         bits(vduph_laneq_bf16(q, 7)));
  printf("%x %x %x %x\n", bits(vduph_lane_bf16(dup, 0)), bits(vduph_lane_bf16(dup, 3)),
         bits(vduph_laneq_bf16(dupq, 0)), bits(vduph_laneq_bf16(dupq, 7)));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned short raw[8];
  for (int i = 0; i < 8; i++)
    raw[i] = (unsigned short)(0x3f80 + 0x10 * i * argc);
  lanes(raw);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(arm_target_feature)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_n_bf16(__a: slate_support::bf16) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_n_bf16(__a: slate_support::bf16) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                     slate_support::bf16::to_bits(__a) as u16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdup_laneq_bf16(
// CHECK-NEXT:     __a: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __b: i32,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 4> {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: slate_support::bf16;
// CHECK-NEXT:     let __vec: core::simd::Simd<u16, 8> = __a;
// CHECK-NEXT:     let __res: slate_support::bf16 = slate_support::bf16::from_bits(__vec[__b as usize]);
// CHECK-NEXT:     [[V_0]] = __res;
// CHECK-NEXT:     return unsafe { vdup_n_bf16([[V_0]]) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vdupq_laneq_bf16(
// CHECK-NEXT:     __a: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __b: i32,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let mut [[V_0]]: slate_support::bf16;
// CHECK-NEXT:     let __vec: core::simd::Simd<u16, 8> = __a;
// CHECK-NEXT:     let __res: slate_support::bf16 = slate_support::bf16::from_bits(__vec[__b as usize]);
// CHECK-NEXT:     [[V_0]] = __res;
// CHECK-NEXT:     return unsafe { vdupq_n_bf16([[V_0]]) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vduph_lane_bf16(
// CHECK-NEXT:     __a: core::simd::Simd<u16, 4>,
// CHECK-NEXT:     __b: i32,
// CHECK-NEXT: ) -> slate_support::bf16 {
// CHECK-NEXT:     let mut [[V_0]]: slate_support::bf16;
// CHECK-NEXT:     let __vec: core::simd::Simd<u16, 4> = __a;
// CHECK-NEXT:     let __res: slate_support::bf16 = slate_support::bf16::from_bits(__vec[__b as usize]);
// CHECK-NEXT:     [[V_0]] = __res;
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,v8,bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vduph_laneq_bf16(
// CHECK-NEXT:     __a: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __b: i32,
// CHECK-NEXT: ) -> slate_support::bf16 {
// CHECK-NEXT:     let mut [[V_0]]: slate_support::bf16;
// CHECK-NEXT:     let __vec: core::simd::Simd<u16, 8> = __a;
// CHECK-NEXT:     let __res: slate_support::bf16 = slate_support::bf16::from_bits(__vec[__b as usize]);
// CHECK-NEXT:     [[V_0]] = __res;
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "v8,bf16")]
// CHECK-NEXT: unsafe fn bits(mut v: slate_support::bf16) -> u32 {
// CHECK-NEXT:     let mut out: u16 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(out) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<u16>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     out as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "v8,bf16")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn lanes(raw: &[u16]) {
// CHECK-NEXT:     let mut d: core::simd::Simd<u16, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut q: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             raw.as_ptr() as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(d) as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             raw.as_ptr() as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(q) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let dup: core::simd::Simd<u16, 4> = unsafe { vdup_laneq_bf16(q, 7i32) };
// CHECK-NEXT:     let dupq: core::simd::Simd<u16, 8> = unsafe { vdupq_laneq_bf16(q, 5i32) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %x %x %x\n".as_ptr(),
// CHECK-NEXT:             bits(vduph_lane_bf16(d, 0i32)),
// CHECK-NEXT:             bits(vduph_lane_bf16(d, 3i32)),
// CHECK-NEXT:             bits(vduph_laneq_bf16(q, 6i32)),
// CHECK-NEXT:             bits(vduph_laneq_bf16(q, 7i32)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %x %x %x\n".as_ptr(),
// CHECK-NEXT:             bits(vduph_lane_bf16(dup, 0i32)),
// CHECK-NEXT:             bits(vduph_lane_bf16(dup, 3i32)),
// CHECK-NEXT:             bits(vduph_laneq_bf16(dupq, 0i32)),
// CHECK-NEXT:             bits(vduph_laneq_bf16(dupq, 7i32)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut raw: [u16; 8] = [0u16; 8];
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         raw[i as usize] = (0x3f80 + 0x10 * i * argc) as u16;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { lanes(raw.as_slice()) };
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
