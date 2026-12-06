static int calls;

static long expected(void) {
  ++calls;
  return 1;
}

static long plain(long value) {
  return __builtin_expect(value, expected());
}

static long probability(long value) {
  return __builtin_expect_with_probability(value, expected(), 0.5);
}

int main(void) {
  long value = plain(42);
  int plain_failed = value != 42 || calls != 1;
  value = probability(43);
  int probability_failed = value != 43 || calls != 2;
  return plain_failed + 2 * probability_failed;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_expect([[ARG_0:arg[0-9]+]]: i64, [[ARG_1:arg[0-9]+]]: i64) -> i64;
// CHECK-NEXT:     fn __builtin_expect_with_probability([[ARG_0]]: i64, [[ARG_1]]: i64, [[ARG_2:arg[0-9]+]]: f64) -> i64;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn expected() -> i64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn plain(value: i64) -> i64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = value;
// CHECK-NEXT:         let _ = expected();
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn probability(value: i64) -> i64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]] = value;
// CHECK-NEXT:         let _ = expected();
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut value: i64 = plain(42i64);
// CHECK-NEXT:     let plain_failed: i32 = (value != 42 || (unsafe { calls }) != 1) as i32;
// CHECK-NEXT:     value = probability(43i64);
// CHECK-NEXT:     let probability_failed: i32 = (value != 43 || (unsafe { calls }) != 2) as i32;
// CHECK-NEXT:     plain_failed + 2 * probability_failed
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
