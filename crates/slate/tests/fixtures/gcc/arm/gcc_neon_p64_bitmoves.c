/* { dg-options "-march=armv8-a -mfpu=crypto-neon-fp-armv8" } */
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[16];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void test_p64(uint64_t s0, uint64_t s1, uint64_t s2) {
  poly64x1_t a = vcreate_p64(s0);
  poly64x1_t b = vcreate_p64(s1);
  uint64x1_t mask = vcreate_u64(0xff00ff00ff00ff00ull);
  poly64x1_t sel = vbsl_p64(mask, a, b);
  poly64x1_t dup = vdup_lane_p64(a, 0);
  poly64x1_t ext = vext_p64(a, b, 0);
  dump("vbsl_p64", &sel, 8);
  dump("vdup_lane_p64", &dup, 8);
  dump("vext_p64", &ext, 8);

  poly64x2_t aq = vcombine_p64(a, b);
  poly64x2_t bq = vcombine_p64(b, vcreate_p64(s2));
  uint64x2_t maskq = vdupq_n_u64(0x0f0f0f0f0f0f0f0full);
  poly64x2_t selq = vbslq_p64(maskq, aq, bq);
  poly64x2_t dupq = vdupq_lane_p64(a, 0);
  poly64x2_t extq = vextq_p64(aq, bq, 1);
  dump("vbslq_p64", &selq, 16);
  dump("vdupq_lane_p64", &dupq, 16);
  dump("vextq_p64", &extq, 16);
}

__attribute__((target("arch=armv8.2-a+bf16"), noinline)) static void test_bf16_cvt(void) {
  float f4a[4] = {1.5f, -2.25f, 3.75f, -0.5f};
  float f4b[4] = {2.0f, 4.0f, -1.0f, 0.25f};
  bfloat16x8_t lo = vcvtq_low_bf16_f32(vld1q_f32(f4a));
  bfloat16x4_t lo_half = vget_low_bf16(lo);
  bfloat16x8_t hi = vcvtq_high_bf16_f32(lo, vld1q_f32(f4b));
  dump("vcvtq_low_bf16_f32", &lo_half, 8);
  dump("vcvtq_high_bf16_f32", &hi, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  test_p64(0x0123456789abcdefull * argc, 0xfedcba9876543210ull, 0x1122334455667788ull);
  test_bf16_cvt();
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(arm_target_feature)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8-a -mfpu=crypto-neon-fp-armv8" }
// CHECK-NEXT: #[target_feature(enable = "aes,sha2")]
// CHECK-NEXT: unsafe fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut b: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(v as *const u8, b.as_mut_ptr(), n as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %02x".as_ptr(), b[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn test_p64(s0: u64, s1: u64, s2: u64) {
// CHECK-NEXT:     let a: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::poly64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vcreate_p64(s0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::poly64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vcreate_p64(s1),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mask: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vcreate_u64(0xff00ff00ff00ff00u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut sel: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vbsl_u64(
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(mask),
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(a),
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut dup: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vdup_lane_u64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(a),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut ext: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vext_u64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(a),
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbsl_p64".as_ptr(), core::ptr::addr_of_mut!(sel) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vdup_lane_p64".as_ptr(), core::ptr::addr_of_mut!(dup) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vext_p64".as_ptr(), core::ptr::addr_of_mut!(ext) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let aq: core::arch::arm::uint64x2_t = core::arch::arm::uint64x2_t::from(
// CHECK-NEXT:         <core::simd::Simd<u64, 2>>::from(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::arm::vcombine_p64(
// CHECK-NEXT:                     core::mem::transmute::<u64, core::arch::arm::poly64x1_t>(a),
// CHECK-NEXT:                     core::mem::transmute::<u64, core::arch::arm::poly64x1_t>(b),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     let bq: core::arch::arm::uint64x2_t = core::arch::arm::uint64x2_t::from(
// CHECK-NEXT:         <core::simd::Simd<u64, 2>>::from(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::arm::vcombine_p64(
// CHECK-NEXT:                     core::mem::transmute::<u64, core::arch::arm::poly64x1_t>(b),
// CHECK-NEXT:                     core::arch::arm::vcreate_p64(s2),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:     );
// CHECK-NEXT:     let maskq: core::arch::arm::uint64x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vdupq_n_u64(0x0f0f0f0f0f0f0f0fu64)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut selq: core::simd::Simd<u64, 2> = <core::simd::Simd<u64, 2>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vbslq_u64(maskq, aq, bq) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut dupq: core::simd::Simd<u64, 2> = <core::simd::Simd<u64, 2>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vdupq_lane_u64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(a),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut extq: core::simd::Simd<u64, 2> = <core::simd::Simd<u64, 2>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vextq_u64::<{ 1i32 }>(aq, bq) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vbslq_p64".as_ptr(), core::ptr::addr_of_mut!(selq) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vdupq_lane_p64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(dupq) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vextq_p64".as_ptr(), core::ptr::addr_of_mut!(extq) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,v8,bf16")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn test_bf16_cvt() {
// CHECK-NEXT:     let mut f4a: [f32; 4] = [1.5f32, -2.25f32, 3.75f32, -0.5f32];
// CHECK-NEXT:     let mut f4b: [f32; 4] = [2.0f32, 4.0f32, -1.0f32, 0.25f32];
// CHECK-NEXT:     let lo: core::arch::arm::uint16x8_t = unsafe {
// CHECK-NEXT:         slate_support::vcvtq_low_bf16_f32(
// CHECK-NEXT:             core::arch::arm::vld1q_f32(f4a.as_mut_ptr() as *const f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut lo_half: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vget_low_u16(lo) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut hi: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::vcvtq_high_bf16_f32(
// CHECK-NEXT:                 lo,
// CHECK-NEXT:                 core::arch::arm::vld1q_f32(f4b.as_mut_ptr() as *const f32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvtq_low_bf16_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(lo_half) as *const (),
// CHECK-NEXT:             8i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcvtq_high_bf16_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(hi) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         test_p64(
// CHECK-NEXT:             0x0123456789abcdefu64.wrapping_mul(argc as u64),
// CHECK-NEXT:             0xfedcba9876543210u64,
// CHECK-NEXT:             0x1122334455667788u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { test_bf16_cvt() };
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
