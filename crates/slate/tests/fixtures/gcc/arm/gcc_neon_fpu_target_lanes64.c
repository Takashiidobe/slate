#include <arm_neon.h>
#include <stdio.h>

__attribute__((target("fpu=neon-vfpv4"), noinline)) static float32x2_t fused(float32x2_t acc, float32x2_t a, float32x2_t b) {
  return vfma_f32(acc, a, b);
}

int main(int argc, char **argv) {
  (void)argv;
  int64x1_t a = vcreate_s64(0x123456789abcdefll * argc), b = vdup_n_s64(-5 * argc);
  int64x1_t sum = vadd_s64(a, b);
  int64x1_t shifted = vshl_n_s64(sum, 3);
  uint64x2_t pair = vcombine_u64(vcreate_u64(7u * argc), vcreate_u64(9u));
  int64x1_t selected = vbsl_s64(vcreate_u64(0xff00ff00ff00ff00ull), a, b);
  uint64x1_t widened = vpaddl_u32(vcreate_u32(0x00000003fffffffdull * argc));
  printf("%lld %lld %llu %llu %lld %llu\n", (long long)vget_lane_s64(sum, 0), (long long)vget_lane_s64(shifted, 0),
         (unsigned long long)vgetq_lane_u64(pair, 1), (unsigned long long)vget_lane_u64(vget_high_u64(pair), 0),
         (long long)vget_lane_s64(selected, 0), (unsigned long long)vget_lane_u64(widened, 0));
  float32x2_t r = fused(vdup_n_f32(1.5f), vdup_n_f32(2.0f * argc), vdup_n_f32(-0.25f));
  printf("%g %g\n", vget_lane_f32(r, 0), vget_lane_f32(r, 1));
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
// CHECK-NEXT: #[target_feature(enable = "neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vadd_s64(__a: i64, __b: i64) -> i64 {
// CHECK-NEXT:     __a + __b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,vfp4")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn fused(
// CHECK-NEXT:     acc: core::arch::arm::float32x2_t,
// CHECK-NEXT:     a: core::arch::arm::float32x2_t,
// CHECK-NEXT:     b: core::arch::arm::float32x2_t,
// CHECK-NEXT: ) -> core::arch::arm::float32x2_t {
// CHECK-NEXT:     return unsafe { core::arch::arm::vfma_f32(acc, a, b) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let a: i64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::int64x1_t, i64>(
// CHECK-NEXT:             core::arch::arm::vcreate_s64((0x123456789abcdef * (argc as i64)) as u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: i64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::int64x1_t, i64>(
// CHECK-NEXT:             core::arch::arm::vdup_n_s64((-5 * argc) as i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let sum: i64 = unsafe { vadd_s64(a, b) };
// CHECK-NEXT:     let shifted: i64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::int64x1_t, i64>(
// CHECK-NEXT:             core::arch::arm::vshl_n_s64::<{ 3i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(sum),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let pair: core::arch::arm::uint64x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vcombine_u64(
// CHECK-NEXT:             core::arch::arm::vcreate_u64(7u32.wrapping_mul(argc as u32) as u64),
// CHECK-NEXT:             core::arch::arm::vcreate_u64(9u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let selected: i64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::int64x1_t, i64>(
// CHECK-NEXT:             core::arch::arm::vbsl_s64(
// CHECK-NEXT:                 core::arch::arm::vcreate_u64(0xff00ff00ff00ff00u64),
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(a),
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let widened: u64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint64x1_t, u64>(
// CHECK-NEXT:             core::arch::arm::vpaddl_u32(
// CHECK-NEXT:                 core::arch::arm::vcreate_u32(
// CHECK-NEXT:                     0x00000003fffffffdu64.wrapping_mul(argc as u64),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vget_lane_s64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(sum),
// CHECK-NEXT:             ) as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vget_lane_s64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(shifted),
// CHECK-NEXT:             ) as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe { core::arch::arm::vgetq_lane_u64::<{ 1i32 }>(pair) as u64 },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vget_lane_u64::<{ 0i32 }>(
// CHECK-NEXT:                 core::arch::arm::vget_high_u64(pair),
// CHECK-NEXT:             ) as u64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vget_lane_s64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<i64, core::arch::arm::int64x1_t>(selected),
// CHECK-NEXT:             ) as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vget_lane_u64::<{ 0i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<u64, core::arch::arm::uint64x1_t>(widened),
// CHECK-NEXT:             ) as u64
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let r: core::arch::arm::float32x2_t = unsafe {
// CHECK-NEXT:         fused(
// CHECK-NEXT:             core::arch::arm::vdup_n_f32(1.5f32),
// CHECK-NEXT:             core::arch::arm::vdup_n_f32(2.0f32 * (argc as f32)),
// CHECK-NEXT:             core::arch::arm::vdup_n_f32(-0.25f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g\n".as_ptr(),
// CHECK-NEXT:             core::arch::arm::vget_lane_f32::<{ 0i32 }>(r) as f64,
// CHECK-NEXT:             core::arch::arm::vget_lane_f32::<{ 1i32 }>(r) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
