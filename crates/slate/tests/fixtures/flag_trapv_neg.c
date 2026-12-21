/* { dg-options "-ftrapv" } */
#include <limits.h>
#include <stdio.h>

static int neg_i32(int x) { return -x; }
static long long neg_i64(long long x) { return -x; }
static signed char neg_i8(signed char x) { return -x; }
static int neg_const(void) { return -(-127 - 1); }

int main(void) {
  volatile int a = 42;
  volatile int b = -17;
  volatile int z = 0;
  volatile int mx = INT_MAX;
  volatile long long l = -1000000000000LL;
  volatile signed char c = -128;
  printf("%d %d %d %d %lld %d %d\n", neg_i32(a), neg_i32(b), neg_i32(z),
         neg_i32(mx), neg_i64(l), neg_i8(c), neg_const());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-ftrapv" }
// CHECK-NEXT: fn neg_i32(x: i32) -> i32 {
// CHECK-NEXT:     x.checked_neg().expect("attempt to negate with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg_i64(x: i64) -> i64 {
// CHECK-NEXT:     x.checked_neg().expect("attempt to negate with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg_i8(x: i8) -> i8 {
// CHECK-NEXT:     (x as i32).checked_neg().expect("attempt to negate with overflow") as i8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg_const() -> i32 {
// CHECK-NEXT:     (-127i32)
// CHECK-NEXT:         .checked_sub(1i32)
// CHECK-NEXT:         .expect("attempt to subtract with overflow")
// CHECK-NEXT:         .checked_neg()
// CHECK-NEXT:         .expect("attempt to negate with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: i32 = 42;
// CHECK-NEXT:     let b: i32 = -17;
// CHECK-NEXT:     let z: i32 = 0;
// CHECK-NEXT:     let mx: i32 = slate_support::INT_MAX as i32;
// CHECK-NEXT:     let l: i64 = -1000000000000;
// CHECK-NEXT:     let c: i8 = -128;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %lld %d %d\n".as_ptr(),
// CHECK-NEXT:             neg_i32(core::ptr::read_volatile(core::ptr::addr_of!(a))),
// CHECK-NEXT:             neg_i32(core::ptr::read_volatile(core::ptr::addr_of!(b))),
// CHECK-NEXT:             neg_i32(core::ptr::read_volatile(core::ptr::addr_of!(z))),
// CHECK-NEXT:             neg_i32(core::ptr::read_volatile(core::ptr::addr_of!(mx))),
// CHECK-NEXT:             neg_i64(core::ptr::read_volatile(core::ptr::addr_of!(l))),
// CHECK-NEXT:             neg_i8(core::ptr::read_volatile(core::ptr::addr_of!(c))) as i32,
// CHECK-NEXT:             neg_const(),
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
