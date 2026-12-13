#include <stdio.h>
#include <x86intrin.h>

#pragma GCC push_options
#pragma GCC target("bmi")
static __attribute__((noinline)) unsigned field(unsigned x, unsigned start, unsigned len) {
  return _bextr_u32(x, start, len) + __builtin_ia32_bextr_u32(x, (len << 8) | (start + 4));
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC target("popcnt")
static __attribute__((noinline)) int count(unsigned x) {
  return _mm_popcnt_u32(x);
}
#pragma GCC pop_options

int main(int argc, char **argv) {
  (void)argv;
  unsigned x = 0x12345678u * (unsigned)argc;
  if (__builtin_cpu_supports("bmi"))
    printf("bextr %u\n", field(x, 4, 8));
  else
    printf("bextr %u\n", ((x >> 4) & 0xff) + ((x >> 8) & 0xff));
  printf("popcnt %d\n", __builtin_cpu_supports("popcnt") ? count(x) : __builtin_popcount(x));
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.bmi.bextr.32"]
// CHECK-NEXT:     fn __slate_intrinsic_3dba00505693e9de([[ARG_0]]: u32, [[ARG_1:arg[0-9]+]]: u32) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi1")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _bextr_u32(__X: u32, __Y: u32, __Z: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_3dba00505693e9de(__X, __Y & 0xff | (__Z & 0xff) << 8i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "popcnt")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_popcnt_u32(__X: u32) -> i32 {
// CHECK-NEXT:     __X.count_ones() as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi1")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn field(x: u32, start: u32, len: u32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _bextr_u32(x, start, len)
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 __slate_intrinsic_3dba00505693e9de(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                     len << 8i32 | start.wrapping_add(4),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "popcnt")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn count(x: u32) -> i32 {
// CHECK-NEXT:     unsafe { _mm_popcnt_u32(x) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let x: u32 = 0x12345678u32.wrapping_mul(argc as u32);
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("bmi1") {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"bextr %u\n".as_ptr(), field(x, 4u32, 8u32)) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"bextr %u\n".as_ptr(),
// CHECK-NEXT:                 (x >> 4i32 & 0xff).wrapping_add(x >> 8i32 & 0xff),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "popcnt {}",
// CHECK-NEXT:         if std::arch::is_x86_feature_detected!("popcnt") {
// CHECK-NEXT:             unsafe { count(x) }
// CHECK-NEXT:         } else {
// CHECK-NEXT:             x.count_ones() as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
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
