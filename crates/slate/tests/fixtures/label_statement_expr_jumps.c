#include <stdio.h>
static int sw(int x, int a) {
  int y = 0;
  switch (x) {
  case 1: y = ({ if (a) break; 5; }); y++; break;
  case 2: y = a ? ({ if (a > 3) break; 7; }) : 1; break;
  default: y = 9;
  }
  return y;
}
static int lp(int n) {
  int s = 0;
  for (int i = 0; i < n; i++) {
    s += i ? ({ if (i == 3) continue; i; }) : 1;
    s++;
  }
  return s;
}
int main(void) {
  printf("%d %d %d %d %d\n", sw(1, 0), sw(1, 1), sw(2, 5), sw(2, 2), lp(6));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn sw(x: i32, a: i32) -> i32 {
// CHECK-NEXT:     let mut y: i32 = 0;
// CHECK-NEXT:     '[[SLATE_BREAK_0:__slate_break_[0-9]+]]: {
// CHECK-NEXT:         match x {
// CHECK-NEXT:             1 => {
// CHECK-NEXT:                 let mut [[V_0:__v[0-9]+]]: i32;
// CHECK-NEXT:                 if a == 0 {
// CHECK-NEXT:                     [[V_0]] = 5;
// CHECK-NEXT:                     y = [[V_0]];
// CHECK-NEXT:                     y += 1;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             2 => {
// CHECK-NEXT:                 let [[V_1:__v[0-9]+]]: i32 = if a != 0 {
// CHECK-NEXT:                     let mut [[V_2:__v[0-9]+]]: i32;
// CHECK-NEXT:                     if a > 3 {
// CHECK-NEXT:                         break '[[SLATE_BREAK_0]];
// CHECK-NEXT:                     }
// CHECK-NEXT:                     [[V_2]] = 7;
// CHECK-NEXT:                     [[V_2]]
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     1
// CHECK-NEXT:                 };
// CHECK-NEXT:                 y = [[V_1]];
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 y = 9;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     y
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lp(n: i32) -> i32 {
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let [[V_0]]: i32 = if i != 0 {
// CHECK-NEXT:             let mut [[V_3:__v[0-9]+]]: i32;
// CHECK-NEXT:             if i == 3 {
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             [[V_3]] = i;
// CHECK-NEXT:             [[V_3]]
// CHECK-NEXT:         } else {
// CHECK-NEXT:             1
// CHECK-NEXT:         };
// CHECK-NEXT:         s += [[V_0]];
// CHECK-NEXT:         s += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         sw(1i32, 0i32),
// CHECK-NEXT:         sw(1i32, 1i32),
// CHECK-NEXT:         sw(2i32, 5i32),
// CHECK-NEXT:         sw(2i32, 2i32),
// CHECK-NEXT:         lp(6i32)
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
