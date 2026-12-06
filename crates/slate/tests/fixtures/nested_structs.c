#include <stdio.h>

struct Inner {
  int x;
  int y;
};

struct Outer {
  struct Inner a;
  int          z;
};

int main(void) {
  struct Outer o;
  o.a.x = 3;
  o.a.y = 4;
  o.z   = 5;
  printf("%d\n", o.a.x + o.a.y + o.z);

  struct Outer init = {{1, 2}, 3};
  printf("%d\n", init.a.x + init.a.y + init.z);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Inner {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     y: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Inner {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: 0i32,
// CHECK-NEXT:         y: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Outer {
// CHECK-NEXT:     a: Inner,
// CHECK-NEXT:     z: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Outer {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: Inner::ZERO,
// CHECK-NEXT:         z: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut o: Outer = Outer::ZERO;
// CHECK-NEXT:     o.a.x = 3;
// CHECK-NEXT:     o.a.y = 4;
// CHECK-NEXT:     o.z = 5;
// CHECK-NEXT:     println!("{}", o.a.x + o.a.y + o.z);
// CHECK-NEXT:     let init: Outer = Outer {
// CHECK-NEXT:         a: Inner { x: 1, y: 2 },
// CHECK-NEXT:         z: 3,
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", init.a.x + init.a.y + init.z);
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
