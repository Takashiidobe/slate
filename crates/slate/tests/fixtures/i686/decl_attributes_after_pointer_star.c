#include <stdio.h>
#include <x86intrin.h>

static unsigned table[4];

static unsigned *__attribute__((target("bmi"), noinline)) slot(unsigned x, unsigned control) {
  return &table[__builtin_ia32_bextr_u32(x, control) & 3];
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned x = 0x12345678u * (unsigned)argc;
  if (__builtin_cpu_supports("bmi")) {
    *slot(x, 0x0204) += 7;
    *slot(x, 0x0808) += 1;
  } else {
    table[(x >> 4) & 3] += 7;
    table[(x >> 8) & 3] += 1;
  }
  printf("%u %u %u %u\n", table[0], table[1], table[2], table[3]);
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
// CHECK-NEXT: static mut table: [u32; 4] = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi1")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn slot(x: u32, control: u32) -> *mut u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(table) as *mut u32)
// CHECK-NEXT:             .add((__slate_intrinsic_3dba00505693e9de(x, control) & 3) as usize)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let x: u32 = 0x12345678u32.wrapping_mul(argc as u32);
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("bmi1") {
// CHECK-NEXT:         let [[V_0:__v[0-9]+]]: *mut u32 = unsafe { slot(x, 0x0204u32) };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *[[V_0]] = (*[[V_0]]).wrapping_add(7);
// CHECK-NEXT:         }
// CHECK-NEXT:         let [[V_1:__v[0-9]+]]: *mut u32 = unsafe { slot(x, 0x0808u32) };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *[[V_1]] = (*[[V_1]]).wrapping_add(1);
// CHECK-NEXT:         }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             table[(x >> 4i32 & 3) as usize] = table[(x >> 4i32 & 3) as usize]
// CHECK-NEXT:                 .wrapping_add(7);
// CHECK-NEXT:             table[(x >> 8i32 & 3) as usize] = table[(x >> 8i32 & 3) as usize]
// CHECK-NEXT:                 .wrapping_add(1);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             table[0],
// CHECK-NEXT:             table[1],
// CHECK-NEXT:             table[2],
// CHECK-NEXT:             table[3],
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
