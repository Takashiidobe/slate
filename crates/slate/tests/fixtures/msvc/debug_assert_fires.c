// { dg-options "/Zc:preprocessor /DNDEBUG" }
// SLATE-DEBUG-ASSERT-FAILS: 1: assertion failed: n != 1
// SLATE-DEBUG-ASSERT-FAILS: 2: n must not be {two}
// SLATE-DEBUG-ASSERT-FAILS: 3: assertion failed: (n) != 3
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) assert((x) != 3)

static int calls;

static int bump(void) { return ++calls; }

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 0;
  printf("before %d\n", n);
  fflush(stdout);
  assert(n != 1);
  assert(n != 2 && "n must not be {two}");
  CHECK(n);
  assert(bump());
  printf("after %d\n", n);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor /DNDEBUG" }
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         debug_assert!(($x) != 3);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush([[ARG_0:arg[0-9]+]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     let mut n: i32 = 0;
// CHECK-NEXT:     let [[V_0]]: i32 = if argc > 1 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::__slate_atoi(
// CHECK-NEXT:                 ((*argv.add(1) as *const i8) as *const core::ffi::c_char) as *const i8,
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     n = [[V_0]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"before %d\n".as_ptr(), n) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { fflush(slate_support::stdout()) };
// CHECK-NEXT:     debug_assert!(n != 1);
// CHECK-NEXT:     debug_assert!(n != 2, "n must not be {{[{][{]}}two}}");
// CHECK-NEXT:     CHECK!(n);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"after %d\n".as_ptr(), n) };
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
