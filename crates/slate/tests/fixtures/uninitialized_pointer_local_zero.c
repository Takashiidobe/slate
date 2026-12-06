#include <stdio.h>
static int twice(int v) { return v * 2; }
static int pick(const char *text, int which) {
  const char *z;
  int (*f)(int);
  char *w;
  if (which) { z = text + 1; f = twice; } else { z = text; f = 0; }
  w = (char *)z;
  return *w + (f ? f(1) : 0);
}
int main(void) { printf("%d %d\n", pick("ab", 1), pick("ab", 0)); return 0; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn twice(v: i32) -> i32 {
// CHECK-NEXT:     v * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(text: *const i8, which: i32) -> i32 {
// CHECK-NEXT:     let mut z: *const i8 = core::ptr::null();
// CHECK-NEXT:     let mut f: Option<unsafe extern "C-unwind" fn(i32) -> i32> = None;
// CHECK-NEXT:     if which != 0 {
// CHECK-NEXT:         z = unsafe { text.add(1) };
// CHECK-NEXT:         f = Some(twice);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         z = text;
// CHECK-NEXT:         f = None;
// CHECK-NEXT:     }
// CHECK-NEXT:     let w: *mut i8 = z as *mut i8;
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = unsafe { *w as i32 };
// CHECK-NEXT:     [[V_0]] + if f != None { unsafe { f.unwrap()(1i32) } } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{} {}", pick(c"ab".as_ptr(), 1i32), pick(c"ab".as_ptr(), 0i32));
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
