/* { dg-options "-ftrapv" } */
#include <limits.h>
#include <stdio.h>

static int add_i32(int a, int b) { return a + b; }
static int sub_i32(int a, int b) { return a - b; }
static int mul_i32(int a, int b) { return a * b; }
static long long add_i64(long long a, long long b) { return a + b; }
static int add_const(void) { return 20 + 22; }
static int update_ops(int x) {
  x += 3;
  x -= 1;
  x *= 2;
  x++;
  x--;
  return x;
}

int main(void) {
  volatile int a = 10;
  volatile int b = -3;
  volatile long long l1 = 1000000000000LL;
  volatile long long l2 = 234567890123LL;
  printf("%d %d %d %lld %d %d\n", add_i32(a, b), sub_i32(a, b), mul_i32(a, b),
         add_i64(l1, l2), add_const(), update_ops(a));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-ftrapv" }
// CHECK-NEXT: fn add_i32(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     a.checked_add(b).expect("attempt to add with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sub_i32(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     a.checked_sub(b).expect("attempt to subtract with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mul_i32(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     a.checked_mul(b).expect("attempt to multiply with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_i64(a: i64, b: i64) -> i64 {
// CHECK-NEXT:     a.checked_add(b).expect("attempt to add with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_const() -> i32 {
// CHECK-NEXT:     20i32.checked_add(22i32).expect("attempt to add with overflow")
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn update_ops(mut x: i32) -> i32 {
// CHECK-NEXT:     x = x.checked_add(3i32).expect("attempt to add with overflow");
// CHECK-NEXT:     x = x.checked_sub(1i32).expect("attempt to subtract with overflow");
// CHECK-NEXT:     x = x.checked_mul(2i32).expect("attempt to multiply with overflow");
// CHECK-NEXT:     x = x.checked_add(1i32).expect("attempt to add with overflow");
// CHECK-NEXT:     x = x.checked_sub(1i32).expect("attempt to subtract with overflow");
// CHECK-NEXT:     x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: i32 = 10;
// CHECK-NEXT:     let b: i32 = -3;
// CHECK-NEXT:     let l1: i64 = 1000000000000;
// CHECK-NEXT:     let l2: i64 = 234567890123;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %lld %d %d\n".as_ptr(),
// CHECK-NEXT:             add_i32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             sub_i32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             mul_i32(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             add_i64(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(l1)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(l2)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             add_const(),
// CHECK-NEXT:             update_ops(core::ptr::read_volatile(core::ptr::addr_of!(a))),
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
