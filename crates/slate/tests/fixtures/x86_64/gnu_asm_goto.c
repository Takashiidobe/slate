#include <stdio.h>

static int gnu_asm_goto(int value) {
  __asm__ goto("testl %[value], %[value]\n\tjz %l[zero]"
               :
               : [value] "r"(value)
               : "cc"
               : zero);
  return 11;
zero:
  return 13;
}

static int gnu_asm_goto_output(int value) {
  int output = value;
  __asm__ goto("testl %[output], %[output]\n\tjz %l[zero]"
               : [output] "+r"(output)
               :
               : "cc"
               : zero);
  return output + 1;
zero:
  return output + 2;
}

static int gnu_asm_goto_changed_outputs(int value) {
  int output = value;
  long wide = 0;
  __asm__ goto("movq $40, %[wide]\n\tsubl $3, %[output]\n\tjs %l[negative]"
               : [output] "+r"(output), [wide] "=&r"(wide)
               :
               : "cc"
               : negative);
  return output + (int)wide;
negative:
  return output * 100 - (int)wide;
}

int main(void) {
  printf("%d %d %d\n", gnu_asm_goto(0), gnu_asm_goto_output(5),
         gnu_asm_goto_output(0));
  printf("%d %d\n", gnu_asm_goto_changed_outputs(5),
         gnu_asm_goto_changed_outputs(1));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(asm_goto_with_outputs)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_asm_goto(value: i32) -> i32 {
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "testl {0:e}, {0:e}\n\tjz {1}",
// CHECK-NEXT:             in(reg) value as u32,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return 13;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return 11;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_asm_goto_output(value: i32) -> i32 {
// CHECK-NEXT:     let mut output: i32 = value;
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "testl {0:e}, {0:e}\n\tjz {1}",
// CHECK-NEXT:             inlateout(reg) output => output,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return output + 2;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return output + 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_asm_goto_changed_outputs(value: i32) -> i32 {
// CHECK-NEXT:     let mut output: i32 = value;
// CHECK-NEXT:     let mut wide: i64 = 0;
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq $40, {1:r}\n\tsubl $3, {0:e}\n\tjs {2}",
// CHECK-NEXT:             inlateout(reg) output => output,
// CHECK-NEXT:             out(reg) wide,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return output * 100 - (wide as i32);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return output + (wide as i32);
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         gnu_asm_goto(0i32),
// CHECK-NEXT:         gnu_asm_goto_output(5i32),
// CHECK-NEXT:         gnu_asm_goto_output(0i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         gnu_asm_goto_changed_outputs(5i32),
// CHECK-NEXT:         gnu_asm_goto_changed_outputs(1i32)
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
