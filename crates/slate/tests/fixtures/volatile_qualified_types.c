#include <stdio.h>

static volatile char   marker = 65;
static volatile double gain   = 1.5;

struct VolatileFields {
  volatile int    count;
  volatile double ratio;
};

static volatile int bump_return(int value) { return value + 1; }

static double read_volatile_param(volatile double value) { return value + 0.5; }

static double use_volatile_fields(double input) {
  struct VolatileFields fields;
  fields.count = bump_return(4);
  fields.ratio = input + gain;
  return fields.ratio + fields.count;
}

int main(void) {
  marker = marker + 1;
  gain   = read_volatile_param(gain);
  printf("%c\n", marker);
  printf("%f\n", gain);
  printf("%f\n", use_volatile_fields(2.0));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut marker: i8 = 65;
// CHECK-EMPTY:
// CHECK-NEXT: static mut gain: f64 = 1.5f64;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct VolatileFields {
// CHECK-NEXT:     count: i32,
// CHECK-NEXT:     ratio: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl VolatileFields {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         count: 0i32,
// CHECK-NEXT:         ratio: 0 as f64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bump_return(value: i32) -> i32 {
// CHECK-NEXT:     value + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_volatile_param(value: f64) -> f64 {
// CHECK-NEXT:     (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(value)) }) + 0.5f64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn use_volatile_fields(input: f64) -> f64 {
// CHECK-NEXT:     let mut fields: VolatileFields = VolatileFields::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!(fields.count),
// CHECK-NEXT:             bump_return(4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!(fields.ratio),
// CHECK-NEXT:             input + core::ptr::read_volatile(core::ptr::addr_of!(gain)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(fields.ratio))
// CHECK-NEXT:             + (core::ptr::read_volatile(core::ptr::addr_of!(fields.count)) as f64)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!(marker),
// CHECK-NEXT:             ((core::ptr::read_volatile(core::ptr::addr_of!(marker)) as i32) + 1) as i8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!(gain),
// CHECK-NEXT:             read_volatile_param(core::ptr::read_volatile(core::ptr::addr_of!(gain))),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c\n".as_ptr(),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(marker)) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%f\n".as_ptr(),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(gain)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%f\n".as_ptr(), use_volatile_fields(2.0f64)) };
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
