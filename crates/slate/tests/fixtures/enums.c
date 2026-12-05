#include <stdio.h>

enum Basic {
  BasicZero,
  BasicOne,
  BasicFive = 5,
  BasicSix,
  BasicNegative = -2,
  BasicNegativeNext
};

int main(void) {
  printf("%d\n", BasicZero);
  printf("%d\n", BasicOne);
  printf("%d\n", BasicFive);
  printf("%d\n", BasicSix);
  printf("%d\n", BasicNegative);
  printf("%d\n", BasicNegativeNext);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const BasicZero: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const BasicOne: i32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const BasicFive: i32 = 5;
// CHECK-EMPTY:
// CHECK-NEXT: const BasicSix: i32 = 6;
// CHECK-EMPTY:
// CHECK-NEXT: const BasicNegative: i32 = -2;
// CHECK-EMPTY:
// CHECK-NEXT: const BasicNegativeNext: i32 = -1;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", BasicZero);
// CHECK-NEXT:     println!("{}", BasicOne);
// CHECK-NEXT:     println!("{}", BasicFive);
// CHECK-NEXT:     println!("{}", BasicSix);
// CHECK-NEXT:     println!("{}", BasicNegative);
// CHECK-NEXT:     println!("{}", BasicNegativeNext);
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
