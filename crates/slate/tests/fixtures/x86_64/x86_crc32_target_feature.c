#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("crc32"), noinline)) static unsigned crc_bytes(void) {
  unsigned crc = __crc32b(0u, 0x12u);
  crc          = __crc32w(crc, 0x3456u);
  return __crc32d(crc, 0x789abcdeu);
}

int main(void) {
  printf("crc32 %08x\n", crc_bytes());
  printf("supports %d\n", __builtin_cpu_supports("sse4.2") != 0);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.sse42.crc32.32.16"]
// CHECK-NEXT:     fn __slate_intrinsic_8e2938ce4924fdd1([[ARG_0]]: u32, [[ARG_1:arg[0-9]+]]: u16) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.x86.sse42.crc32.32.8"]
// CHECK-NEXT:     fn __slate_intrinsic_a598793e9fb58b80([[ARG_0]]: u32, [[ARG_1]]: u8) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.x86.sse42.crc32.32.32"]
// CHECK-NEXT:     fn __slate_intrinsic_bb0fc9957c7d16f([[ARG_0]]: u32, [[ARG_1]]: u32) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __crc32b(__C: u32, __D: u8) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_a598793e9fb58b80(__C, __D) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __crc32w(__C: u32, __D: u16) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_8e2938ce4924fdd1(__C, __D) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __crc32d(__C: u32, __D: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_bb0fc9957c7d16f(__C, __D) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn crc_bytes() -> u32 {
// CHECK-NEXT:     let mut crc: u32 = unsafe { __crc32b(0u32, 0x12u8) };
// CHECK-NEXT:     crc = unsafe { __crc32w(crc, 0x3456u16) };
// CHECK-NEXT:     unsafe { __crc32d(crc, 0x789abcdeu32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"crc32 %08x\n".as_ptr(), crc_bytes()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("supports {}", std::arch::is_x86_feature_detected!("sse4.2") as i32);
// CHECK-NEXT:     0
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
