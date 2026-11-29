// { dg-options "/Zc:preprocessor" }
// SLATE-ASSERT-FAILS: 1: assertion failed: n != 1
// SLATE-ASSERT-FAILS: 2: n must not be {two}
// SLATE-ASSERT-FAILS: 3: assertion failed: 0
// SLATE-ASSERT-FAILS: 4: unknown kind
// SLATE-ASSERT-FAILS: 5: no null pointers
// SLATE-ASSERT-FAILS: 6: assertion failed: (n) != 6
// SLATE-ASSERT-FAILS: 7: assertion failed: bump() == 2
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) assert((x) != 6)

static int calls;

static int bump(void) { return ++calls; }

static int kind(int n) {
  switch (n) {
  case 3:
    assert(0);
  case 4:
    assert(0 && "unknown kind");
  default:
    return n;
  }
}

static int always_fails(int n) {
  if (n != 4)
    return n + 1;
  assert(!"unknown kind");
}

static int load(const int *p) {
  assert(p != NULL && "no null pointers");
  return *p;
}

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 0;
  int value = 7;
  printf("before %d\n", n);
  fflush(stdout);
  assert(n != 1);
  assert(n != 2 && "n must not be {two}");
  if (n == 3)
    kind(n);
  always_fails(n);
  load(n == 5 ? NULL : &value);
  CHECK(n);
  n == 7 ? assert(bump() == 2) : (void)0;
  printf("after %d %d\n", kind(n), calls);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor" }
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) != 6);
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
// CHECK-NEXT: fn kind(n: i32) -> i32 {
// CHECK-NEXT:     match n {
// CHECK-NEXT:         3 => {
// CHECK-NEXT:             panic!("assertion failed: 0");
// CHECK-NEXT:         }
// CHECK-NEXT:         4 => {
// CHECK-NEXT:             panic!("unknown kind");
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return n;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn always_fails(n: i32) -> i32 {
// CHECK-NEXT:     if n != 4 {
// CHECK-NEXT:         return n + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     panic!("unknown kind")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn load(p: Option<&i32>) -> i32 {
// CHECK-NEXT:     assert!(p.is_some(), "no null pointers");
// CHECK-NEXT:     *p.unwrap()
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
// CHECK-NEXT:     let mut value: i32 = 7;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"before %d\n".as_ptr(), n) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { fflush(slate_support::stdout()) };
// CHECK-NEXT:     assert!(n != 1);
// CHECK-NEXT:     assert!(n != 2, "n must not be {{[{][{]}}two}}");
// CHECK-NEXT:     if n == 3 {
// CHECK-NEXT:         kind(n);
// CHECK-NEXT:     }
// CHECK-NEXT:     always_fails(n);
// CHECK-NEXT:     load(if n == 5 { None } else { Some(&value) });
// CHECK-NEXT:     CHECK!(n);
// CHECK-NEXT:     if n == 7 {
// CHECK-NEXT:         assert!(bump() == 2);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"after %d %d\n".as_ptr(), kind(n), calls) };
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
