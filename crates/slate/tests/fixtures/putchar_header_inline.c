/* { dg-options "-O2" } */
#include <stdio.h>

int main(int argc, char **argv) {
  puts("start");
  for (int i = 0; i < 3; i++) putchar('*');
  putchar('\n');
  putchar('0' + argc);
  putchar('\n');
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-O2" }
// CHECK-NEXT: fn putchar(__c: i32) -> i32 {
// CHECK-NEXT:     unsafe { slate_support::putc(__c, slate_support::stdout()) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     println!("start");
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         print!("*");
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!();
// CHECK-NEXT:     putchar((b'0' as i32) + argc);
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!();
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
