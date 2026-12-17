#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static void check(uint32_t x, unsigned long l, uint64_t ll) {
  printf("%08x %08lx %016llx\n", (unsigned)__rev16(x), __rev16l(l), (unsigned long long)__rev16ll(ll));
}

int main(int argc, char **argv) {
  (void)argv;
  check(0x12345678u * (uint32_t)argc, 0x9abcdef0ul, 0x0123456789abcdefull * (uint64_t)argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.bswap.i32"]
// CHECK-NEXT:     fn __slate_intrinsic_e94e9cf815168b51([[ARG_0:arg[0-9]+]]: u32) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __ror(__x: u32, mut __y: u32) -> u32 {
// CHECK-NEXT:     __y %= 32;
// CHECK-NEXT:     if __y == 0 {
// CHECK-NEXT:         return __x;
// CHECK-NEXT:     }
// CHECK-NEXT:     __x >> __y | __x << 32u32.wrapping_sub(__y)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev(__t: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_e94e9cf815168b51(__t) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16(__t: u32) -> u32 {
// CHECK-NEXT:     __ror(__rev(__t), 16u32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16ll(__t: u64) -> u64 {
// CHECK-NEXT:     (__rev16((__t >> 32i32) as u32) as u64) << 32i32 | (__rev16(__t as u32) as u64)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16l(__t: u32) -> u32 {
// CHECK-NEXT:     __rev16(__t)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn check(x: u32, l: u32, ll: u64) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%08x %08lx %016llx\n".as_ptr(),
// CHECK-NEXT:             __rev16(x) as u32,
// CHECK-NEXT:             __rev16l(l),
// CHECK-NEXT:             __rev16ll(ll) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     check(
// CHECK-NEXT:         0x12345678u32.wrapping_mul(argc as u32),
// CHECK-NEXT:         0x9abcdef0u32,
// CHECK-NEXT:         0x0123456789abcdefu64.wrapping_mul(argc as u64),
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
