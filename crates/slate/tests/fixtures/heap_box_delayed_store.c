#include <stdio.h>
#include <stdlib.h>

int main(void) {
  int *p      = malloc(sizeof(int));
  int  marker = 7;
  marker      = marker + 1;
  *p          = 41;
  printf("%d %d\n", *p, marker);
  free(p);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let p: *mut i32 = unsafe {
// CHECK-NEXT:         (malloc((core::mem::size_of::<i32>() as u64) as usize) as *mut ()) as *mut i32
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut marker: i32 = 7;
// CHECK-NEXT:     marker = marker + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *p = 41;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {}", unsafe { *p }, marker);
// CHECK-NEXT:     unsafe { free((p as *mut ()) as *mut core::ffi::c_void) };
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
