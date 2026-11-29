#include <stdio.h>
#include <stdlib.h>

static void bump(int *p) { *p = *p + 1; }

static int peek(int *p) { return *p + 1; }

static int use_and_free(int *y) {
  *y    = *y + 1;
  int v = *y;
  free(y);
  return v;
}

int main(void) {
  int a = 1;
  bump(&a);

  int b      = 10;
  int peeked = peek(&b);

  int *c = malloc(sizeof(int));
  *c     = 100;
  int v  = use_and_free(c);

  printf("%d %d %d\n", a, peeked, v);
  return a + peeked + v;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(p: &mut i32) {
// CHECK-NEXT:     *p = *p + 1;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn peek(p: &i32) -> i32 {
// CHECK-NEXT:     *p + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn use_and_free(y: *mut i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *y = *y + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let v: i32 = unsafe { *y };
// CHECK-NEXT:     unsafe { free((y as *mut ()) as *mut core::ffi::c_void) };
// CHECK-NEXT:     v
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: i32 = 1;
// CHECK-NEXT:     bump(&mut a);
// CHECK-NEXT:     let b: i32 = 10;
// CHECK-NEXT:     let peeked: i32 = peek(&b);
// CHECK-NEXT:     let c: *mut i32 = unsafe {
// CHECK-NEXT:         (malloc((core::mem::size_of::<i32>() as u64) as usize) as *mut ()) as *mut i32
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *c = 100;
// CHECK-NEXT:     }
// CHECK-NEXT:     let v: i32 = use_and_free(c);
// CHECK-NEXT:     println!("{} {} {}", a, peeked, v);
// CHECK-NEXT:     a + peeked + v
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
