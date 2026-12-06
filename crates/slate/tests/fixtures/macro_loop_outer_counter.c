#include <stdio.h>
static void bar(int n, char c) { printf("%d %d\n", n, c); }
struct S { char x[4]; };
#define L(N, s) for (i = 0; i < N; i++) bar(N, s.x[i]);
#define TAKE(v, s) v = s; bar(0, v.x[0]);
int main(void) {
  struct S a = {{1, 2, 3, 4}}, b = {{5, 6, 7, 8}};
  int i;
  L(2, a) L(4, b)
  struct S c;
  TAKE(c, b)
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! L {
// CHECK-NEXT:     ($N:expr, $s:expr, $i:expr) => {
// CHECK-NEXT:         $i = 0;
// CHECK-NEXT:         while ($i) < $N {
// CHECK-NEXT:             bar($N, $s.x[($i) as usize]);
// CHECK-NEXT:             $i += 1;
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! TAKE {
// CHECK-NEXT:     ($v:expr, $s:expr) => {
// CHECK-NEXT:         $v = $s;
// CHECK-NEXT:         bar(0i32, $v.x[0]);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bar(n: i32, c: i8) {
// CHECK-NEXT:     println!("{} {}", n, c as i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct S {
// CHECK-NEXT:     x: [i8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl S {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: [0i8; 4],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: S = S { x: [1, 2, 3, 4] };
// CHECK-NEXT:     let b: S = S { x: [5, 6, 7, 8] };
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     L!(2i32, a, i);
// CHECK-NEXT:     L!(4i32, b, i);
// CHECK-NEXT:     let mut c: S = S::ZERO;
// CHECK-NEXT:     TAKE!(c, b);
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
