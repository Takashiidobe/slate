#include <stdio.h>

static int run(int a) {
  unsigned r = 7;
  int out = 0;
  {
    if (a > 3)
      goto skip;
    out += r;
    int *r = &out;
    *r += 10;
  skip:
    if (a <= 3)
      out += *r;
  }
  return out + (int)r;
}

int main(void) {
  printf("%d %d\n", run(1), run(5));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn run(a: i32) -> i32 {
// CHECK-NEXT:     let r: u32 = 7;
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[R_0:r_[0-9]+]]: *mut i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         if a <= 3 {
// CHECK-NEXT:             out = (out as u32).wrapping_add(r) as i32;
// CHECK-NEXT:             [[R_0]] = core::ptr::addr_of_mut!(out);
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *[[R_0]] += 10;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         if a <= 3 {
// CHECK-NEXT:             out += unsafe { *[[R_0]] };
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     out + (r as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{} {}", run(1i32), run(5i32));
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
