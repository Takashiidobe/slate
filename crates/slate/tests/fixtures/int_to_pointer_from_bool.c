#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct suite {
  bool is_init;
};

static void *from_constant_bool = (void *)(bool)1;
static void *from_constant_compare = (void *)(2 > 1);
static void *from_constant_logical = (void *)(1 && 0);

static void *attr_is_init_get(void *test_or_suite, bool is_test) {
  struct suite *suite = is_test ? NULL : test_or_suite;
  if (is_test)
    return NULL;
  return (void *)suite->is_init;
}

static unsigned long bits(void *pointer) {
  return (unsigned long)(uintptr_t)pointer;
}

int main(void) {
  struct suite on = {true}, off = {false};
  volatile bool flag = true;
  volatile double value = 2.5;
  printf("%lu %lu %lu\n", bits(attr_is_init_get(&on, false)), bits(attr_is_init_get(&off, false)),
         bits(attr_is_init_get(&on, true)));
  printf("%lu %lu\n", bits((void *)(flag && value > 3.0)), bits((void *)(value > 1.0)));
  printf("%lu %lu %lu\n", bits(from_constant_bool), bits(from_constant_compare), bits(from_constant_logical));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct suite {
// CHECK-NEXT:     is_init: bool,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut from_constant_bool: *mut () = ((1i32 != 0i32) as usize) as *mut ();
// CHECK-EMPTY:
// CHECK-NEXT: static mut from_constant_compare: *mut () = (true as usize) as *mut ();
// CHECK-EMPTY:
// CHECK-NEXT: static mut from_constant_logical: *mut () = core::ptr::null_mut::<()>();
// CHECK-EMPTY:
// CHECK-NEXT: fn attr_is_init_get(test_or_suite: *mut (), is_test: bool) -> *mut () {
// CHECK-NEXT:     let suite: *mut suite = (if is_test {
// CHECK-NEXT:         core::ptr::null_mut::<()>()
// CHECK-NEXT:     } else {
// CHECK-NEXT:         test_or_suite
// CHECK-NEXT:     }) as *mut suite;
// CHECK-NEXT:     if is_test {
// CHECK-NEXT:         return core::ptr::null_mut::<()>();
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { ((*suite).is_init as usize) as *mut () }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bits(pointer: *mut ()) -> u64 {
// CHECK-NEXT:     (pointer as u64) as u64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut on: suite = suite { is_init: true };
// CHECK-NEXT:     let mut off: suite = suite { is_init: false };
// CHECK-NEXT:     let flag: bool = true;
// CHECK-NEXT:     let value: f64 = 2.5f64;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:             bits(attr_is_init_get(core::ptr::addr_of_mut!(on) as *mut (), false)),
// CHECK-NEXT:             bits(attr_is_init_get(core::ptr::addr_of_mut!(off) as *mut (), false)),
// CHECK-NEXT:             bits(attr_is_init_get(core::ptr::addr_of_mut!(on) as *mut (), true)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lu %lu\n".as_ptr(),
// CHECK-NEXT:             bits(
// CHECK-NEXT:                 ((core::ptr::read_volatile(core::ptr::addr_of!(flag))
// CHECK-NEXT:                     && core::ptr::read_volatile(core::ptr::addr_of!(value)) > 3.0f64)
// CHECK-NEXT:                     as usize) as *mut (),
// CHECK-NEXT:             ),
// CHECK-NEXT:             bits(
// CHECK-NEXT:                 ((core::ptr::read_volatile(core::ptr::addr_of!(value)) > 1.0f64)
// CHECK-NEXT:                     as usize) as *mut (),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:             bits(from_constant_bool),
// CHECK-NEXT:             bits(from_constant_compare),
// CHECK-NEXT:             bits(from_constant_logical),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
