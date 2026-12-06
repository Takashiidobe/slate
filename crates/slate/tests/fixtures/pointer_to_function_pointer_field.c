#include <stdio.h>
#include <stdlib.h>

typedef void (*test_fn)(void);

typedef struct {
  test_fn *tests;
  int      ntests;
} suite_t;

static int last_ran = -1;

static void test_a(void) { last_ran = 0; }

static void test_b(void) { last_ran = 1; }

int main(void) {
  suite_t suite;
  suite.tests    = malloc(2 * sizeof(test_fn));
  suite.tests[0] = test_a;
  suite.tests[1] = test_b;
  suite.ntests   = 2;

  for (int i = 0; i < suite.ntests; i++) {
    suite.tests[i]();
    printf("%d\n", last_ran);
  }

  free(suite.tests);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_pointer_to_function_pointer_field_c_6 {
// CHECK-NEXT:     tests: *mut Option<unsafe extern "C-unwind" fn()>,
// CHECK-NEXT:     ntests: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_pointer_to_function_pointer_field_c_6 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         tests: core::ptr::null_mut::<Option<unsafe extern "C-unwind" fn()>>(),
// CHECK-NEXT:         ntests: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut last_ran: i32 = -1;
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.test_a")]
// CHECK-NEXT: extern "C-unwind" fn test_a() {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         last_ran = 0;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.test_b")]
// CHECK-NEXT: extern "C-unwind" fn test_b() {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         last_ran = 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut suite: __SlateRecord_pointer_to_function_pointer_field_c_6 = __SlateRecord_pointer_to_function_pointer_field_c_6::ZERO;
// CHECK-NEXT:     suite.tests = unsafe {
// CHECK-NEXT:         (malloc(
// CHECK-NEXT:             2u64
// CHECK-NEXT:                 .wrapping_mul(
// CHECK-NEXT:                     core::mem::size_of::<Option<unsafe extern "C-unwind" fn()>>() as u64,
// CHECK-NEXT:                 ) as usize,
// CHECK-NEXT:         ) as *mut ()) as *mut Option<unsafe extern "C-unwind" fn()>
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *suite.tests.add(0) = Some(test_a);
// CHECK-NEXT:         *suite.tests.add(1) = Some(test_b);
// CHECK-NEXT:     }
// CHECK-NEXT:     suite.ntests = 2;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while i < suite.ntests {
// CHECK-NEXT:         unsafe { (*suite.tests.offset(i as isize)).unwrap()() };
// CHECK-NEXT:         println!("{}", unsafe { last_ran });
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { free(suite.tests as *mut core::ffi::c_void) };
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
