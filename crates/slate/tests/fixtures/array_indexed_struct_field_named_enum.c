#include <stdio.h>

typedef enum { E_OK = 0, E_FAIL = 1 } Status;

int main(void) {
  struct CaseData {
    int    input;
    Status expected;
  };
  struct CaseData cases[2] = {{1, E_OK}, {2, E_FAIL}};
  Status          actual   = E_OK;
  for (int i = 0; i < 2; i++) {
    if (actual != cases[i].expected) {
      printf("mismatch %d\n", i);
    } else {
      printf("match %d\n", i);
    }
  }
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct CaseData {
// CHECK-NEXT:     input: i32,
// CHECK-NEXT:     expected: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const E_OK: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const E_FAIL: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let cases: __SlateAlign16<[CaseData; 2]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             CaseData {
// CHECK-NEXT:                 input: 1,
// CHECK-NEXT:                 expected: E_OK,
// CHECK-NEXT:             },
// CHECK-NEXT:             CaseData {
// CHECK-NEXT:                 input: 2,
// CHECK-NEXT:                 expected: E_FAIL,
// CHECK-NEXT:             },
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let actual: u32 = E_OK;
// CHECK-NEXT:     for i in 0i32..2i32 {
// CHECK-NEXT:         if actual != cases.0[i as usize].expected {
// CHECK-NEXT:             println!("mismatch {}", i);
// CHECK-NEXT:         } else {
// CHECK-NEXT:             println!("match {}", i);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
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
