#include <stdio.h>

static int write_r6(void) {
  register int value __asm__("r6");
  __asm__("mov %0, #7" : "=r"(value));
  return value;
}

static int read_write_r6(int input) {
  register int value __asm__("r6") = input;
  __asm__("add %0, %0, #3" : "+r"(value));
  return value;
}

static unsigned r6_and_other(unsigned left, unsigned right) {
  register unsigned value __asm__("r6") = left;
  __asm__("add %0, %0, #1\n\tadd %1, %1, #2" : "+&r"(value), "+r"(right));
  return value * 10 + right;
}

int main(void) {
  printf("%d %d %u\n", write_r6(), read_write_r6(-5), r6_and_other(3, 4));
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn write_r6() -> i32 {
// CHECK-NEXT:     let mut value: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {1}, r6\nmov r6, #7\nmov {0}, r6\nmov r6, {1}",
// CHECK-NEXT:             out(reg) value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_write_r6(input: i32) -> i32 {
// CHECK-NEXT:     let mut value: i32 = input;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {1}, r6\nmov r6, {0}\nadd r6, r6, #3\nmov {0}, r6\nmov r6, {1}",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn r6_and_other(left: u32, mut right: u32) -> u32 {
// CHECK-NEXT:     let mut value: u32 = left;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {2}, r6\nmov r6, {0}\nadd r6, r6, #1\n\tadd {1}, {1}, #2\nmov {0}, r6\nmov r6, {2}",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             inlateout(reg) right => right,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value.wrapping_mul(10).wrapping_add(right)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u\n".as_ptr(),
// CHECK-NEXT:             write_r6(),
// CHECK-NEXT:             read_write_r6(-5i32),
// CHECK-NEXT:             r6_and_other(3u32, 4u32),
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
