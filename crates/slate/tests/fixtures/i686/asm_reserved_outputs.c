#include <stdio.h>

static unsigned write_esi(void) {
  unsigned value = 0;
  __asm__("movl $7, %0" : "=S"(value));
  return value;
}

static int read_write_esi(int value) {
  __asm__("addl $3, %0" : "+S"(value));
  return value;
}

static const char *pointer_esi(const char *text) {
  __asm__("incl %0" : "+S"(text));
  return text;
}

static unsigned esi_and_ebx(unsigned left, unsigned right) {
  __asm__("addl $1, %0; addl $2, %1" : "+S"(left), "+b"(right));
  return left * 10 + right;
}

int main(void) {
  printf("%u %d %s %u\n", write_esi(), read_write_esi(-5), pointer_esi("slate"),
         esi_and_ebx(3, 4));
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn write_esi() -> u32 {
// CHECK-NEXT:     let mut value: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %esi, {1:e}\nmovl $7, %esi\nmov %esi, {0:e}\nmov {1:e}, %esi",
// CHECK-NEXT:             out(reg) value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_write_esi(mut value: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %esi, {1:e}\nmov {0:e}, %esi\naddl $3, %esi\nmov %esi, {0:e}\nmov {1:e}, %esi",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointer_esi(mut text: *const i8) -> *const i8 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %esi, {1:e}\nmov {0:e}, %esi\nincl %esi\nmov %esi, {0:e}\nmov {1:e}, %esi",
// CHECK-NEXT:             inout(reg) text => text,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     text
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn esi_and_ebx(mut left: u32, mut right: u32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %esi, {1:e}\nmov {0:e}, %esi\naddl $1, %esi; addl $2, %ebx\nmov %esi, {0:e}\nmov {1:e}, %esi",
// CHECK-NEXT:             inout(reg) left => left,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             inlateout("bx") right => right,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     left.wrapping_mul(10).wrapping_add(right)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d %s %u\n".as_ptr(),
// CHECK-NEXT:             write_esi(),
// CHECK-NEXT:             read_write_esi(-5i32),
// CHECK-NEXT:             pointer_esi(c"slate".as_ptr()),
// CHECK-NEXT:             esi_and_ebx(3u32, 4u32),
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
