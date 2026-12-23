#include <stdio.h>

typedef int (*int_fn)(int);
typedef long (*long_fn)(long);

static int_fn pick(int flag) { return flag ? __builtin_abs : 0; }

int main(int argc, char **argv) {
  (void)argv;
  int_fn p = __builtin_abs;
  long_fn q = argc > 0 ? __builtin_labs : 0;
  printf("%d %ld %d\n", p(-3), q(-40L), pick(0) == 0);
  printf("%d\n", pick(1)(-7));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn abs([[ARG_0:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT:     fn labs([[ARG_0]]: i64) -> i64;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(flag: i32) -> Option<unsafe extern "C-unwind" fn(i32) -> i32> {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: Option<unsafe extern "C-unwind" fn(i32) -> i32> = if flag != 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(i32) -> i32>>(
// CHECK-NEXT:                     abs as *const (),
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         } else {
// CHECK-NEXT:             None
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let p: Option<unsafe extern "C-unwind" fn(i32) -> i32> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(i32) -> i32>>(
// CHECK-NEXT:             abs as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let q: Option<unsafe extern "C-unwind" fn(i64) -> i64> = {
// CHECK-NEXT:         let [[T_0]]: Option<unsafe extern "C-unwind" fn(i64) -> i64> = if argc > 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(i64) -> i64>>(
// CHECK-NEXT:                     labs as *const (),
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         } else {
// CHECK-NEXT:             None
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (pick(0) == None) as i32;
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i64 = unsafe { q.unwrap()(-40) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %ld %d\n".as_ptr(), p.unwrap()(-3), [[V_1]], [[V_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), pick(1).unwrap()(-7)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
