#include <stdio.h>

struct Triple {
  int x;
  int y;
  int z;
};

int main(void) {
  struct Triple full       = {1, 2, 3};
  struct Triple partial    = {4, 5};
  struct Triple designated = {.z = 9, .x = 7};
  printf("%d %d %d\n", full.x, full.y, full.z);
  printf("%d %d %d\n", partial.x, partial.y, partial.z);
  printf("%d %d %d\n", designated.x, designated.y, designated.z);

  struct Triple copy = full;
  copy.x             = 42;
  printf("%d %d\n", full.x, copy.x);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Triple {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     y: i32,
// CHECK-NEXT:     z: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Triple {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: 0i32,
// CHECK-NEXT:         y: 0i32,
// CHECK-NEXT:         z: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let full: Triple = Triple { x: 1, y: 2, z: 3 };
// CHECK-NEXT:     let partial: Triple = Triple {
// CHECK-NEXT:         x: 4,
// CHECK-NEXT:         y: 5,
// CHECK-NEXT:         ..Triple::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let designated: Triple = Triple {
// CHECK-NEXT:         x: 7,
// CHECK-NEXT:         z: 9,
// CHECK-NEXT:         ..Triple::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{} {} {}", full.x, full.y, full.z);
// CHECK-NEXT:     println!("{} {} {}", partial.x, partial.y, partial.z);
// CHECK-NEXT:     println!("{} {} {}", designated.x, designated.y, designated.z);
// CHECK-NEXT:     let mut copy: Triple = full;
// CHECK-NEXT:     copy.x = 42;
// CHECK-NEXT:     println!("{} {}", full.x, copy.x);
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
