// { dg-options "-DNDEBUG" }
// SLATE-DEBUG-ASSERT-FAILS: 1: assertion failed: n != 1
// SLATE-DEBUG-ASSERT-FAILS: 2: n must not be {two}
// SLATE-DEBUG-ASSERT-FAILS: 3: assertion failed: 0
// SLATE-DEBUG-ASSERT-FAILS: 4: unknown kind
// SLATE-DEBUG-ASSERT-FAILS: 5: no negative values
// SLATE-DEBUG-ASSERT-FAILS: 6: assertion failed: (n) != 6
// SLATE-DEBUG-ASSERT-FAILS: 7: assertion failed: true && valid(p) != 0
// SLATE-DEBUG-ASSERT-FAILS: 8: assertion failed: limit != 16
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) assert((x) != 6)

static int calls;
static volatile int device = 1;

static int bump(void) { return ++calls; }

static int valid(const int *p) {
  int copy = *p;
  copy += 1;
  return copy != 8;
}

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

static int load(const int *p) {
  assert(p != NULL && valid(p));
  return *p;
}

static int pick(int key, int limit) {
  int result;
  assert(limit > 0);
  if (key < limit) {
    result = key * 2;
  } else {
    assert(limit != 0);
    result = key;
  }
  return result;
}

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 0;
  int limit = n * 2;
#ifndef NDEBUG
  int saved = n;
#endif
  printf("before %d\n", n);
  fflush(stdout);
  assert(saved == n);
  assert(n != 1);
  assert(n != 2 && "n must not be {two}");
  kind(n);
  assert((n == 5 ? -1 : n) >= 0 && "no negative values");
  CHECK(n);
  load(&n);
  assert(limit != 16);
  assert(device);
  assert(bump() || 1);
  printf("after %d %d\n", pick(n, 3), n);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-DNDEBUG" }
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         debug_assert!(($x) != 6);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush([[ARG_0:arg[0-9]+]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut device: i32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn valid(p: &i32) -> i32 {
// CHECK-NEXT:     let mut copy: i32 = *p;
// CHECK-NEXT:     copy += 1;
// CHECK-NEXT:     (copy != 8) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn kind(n: i32) -> i32 {
// CHECK-NEXT:     match n {
// CHECK-NEXT:         3 => {
// CHECK-NEXT:             debug_assert!(false, "assertion failed: 0");
// CHECK-NEXT:             debug_assert!(false, "unknown kind");
// CHECK-NEXT:             return n;
// CHECK-NEXT:         }
// CHECK-NEXT:         4 => {
// CHECK-NEXT:             debug_assert!(false, "unknown kind");
// CHECK-NEXT:             return n;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return n;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn load(p: &i32) -> i32 {
// CHECK-NEXT:     debug_assert!(true && valid(p) != 0);
// CHECK-NEXT:     *p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(key: i32, limit: i32) -> i32 {
// CHECK-NEXT:     debug_assert!(limit > 0);
// CHECK-NEXT:     let result: i32 = if key < limit {
// CHECK-NEXT:         key * 2
// CHECK-NEXT:     } else {
// CHECK-NEXT:         debug_assert!(limit != 0);
// CHECK-NEXT:         key
// CHECK-NEXT:     };
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     let n: i32 = if argc > 1 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::__slate_atoi(
// CHECK-NEXT:                 ((*argv.add(1) as *const i8) as *const core::ffi::c_char) as *const i8,
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     let limit: i32 = n * 2;
// CHECK-NEXT:     println!("before {}", n);
// CHECK-NEXT:     unsafe { fflush(slate_support::stdout()) };
// CHECK-NEXT:     debug_assert!(n != 1);
// CHECK-NEXT:     debug_assert!(n != 2, "n must not be {{[{][{]}}two}}");
// CHECK-NEXT:     kind(n);
// CHECK-NEXT:     debug_assert!((if n == 5 { -1i32 } else { n }) >= 0, "no negative values");
// CHECK-NEXT:     CHECK!(n);
// CHECK-NEXT:     load(&n);
// CHECK-NEXT:     debug_assert!(limit != 16);
// CHECK-NEXT:     println!("after {} {}", pick(n, 3i32), n);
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
