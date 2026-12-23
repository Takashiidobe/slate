#include <stdio.h>

struct one {
  int v;
};

static int __attribute__((fastcall)) wide_then_int(long long a, int b) {
  return (int)a + b;
}

static int __attribute__((fastcall)) record_then_ints(struct one r, int a, int b) {
  return r.v + a * 10 + b * 100;
}

int main(void) {
  struct one r = {1};
  printf("%d\n", wide_then_int(40, 2));
  printf("%d\n", record_then_ints(r, 2, 3));
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct one {
// CHECK-NEXT:     v: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "fastcall-unwind" fn wide_then_int(b: i32, a: i64) -> i32 {
// CHECK-NEXT:     (a as i32) + b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "fastcall-unwind" fn record_then_ints(
// CHECK-NEXT:     __slate_register_pad_0: u32,
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     r: one,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     r.v + a * 10 + b * 100
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let r: one = one { v: 1 };
// CHECK-NEXT:     println!("{}", wide_then_int(2, 40));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_0:__t[0-9]+]] = r;
// CHECK-NEXT:             record_then_ints(0, 2, [[T_0]], 3)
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
