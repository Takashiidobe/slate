#include <limits.h>

static int signed_add(int a, int b) {
  int result;
  return !__builtin_sadd_overflow(a, b, &result) || result != INT_MIN;
}

static int signed_sub(long a, long b) {
  long result;
  return !__builtin_ssubl_overflow(a, b, &result) || result != LONG_MAX;
}

static int signed_mul(long long a, long long b) {
  long long result;
  return !__builtin_smulll_overflow(a, b, &result) || result != LLONG_MIN;
}

static int unsigned_add(unsigned a, unsigned b) {
  unsigned result;
  return !__builtin_uadd_overflow(a, b, &result) || result != 0;
}

static int unsigned_sub(unsigned long a, unsigned long b) {
  unsigned long result;
  return !__builtin_usubl_overflow(a, b, &result) || result != ULONG_MAX;
}

int main(void) {
  return signed_add(INT_MAX, 1) + 2 * signed_sub(LONG_MIN, 1) +
         4 * signed_mul(LLONG_MIN, -1) + 8 * unsigned_add(UINT_MAX, 1) +
         16 * unsigned_sub(0, 1);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn signed_add(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     let mut result: i32 = 0;
// CHECK-NEXT:     (!{
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: i128 = (a as i128) + (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(result) = [[T_0]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i32) as i128) != [[T_0]]
// CHECK-NEXT:     } || result != (slate_support::INT_MIN as i32)) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn signed_sub(a: i64, b: i64) -> i32 {
// CHECK-NEXT:     let mut result: i64 = 0;
// CHECK-NEXT:     (!{
// CHECK-NEXT:         let [[T_0]]: i128 = (a as i128) - (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(result) = [[T_0]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i64) as i128) != [[T_0]]
// CHECK-NEXT:     } || result != 0x7fffffffffffffff) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn signed_mul(a: i64, b: i64) -> i32 {
// CHECK-NEXT:     let mut result: i64 = 0;
// CHECK-NEXT:     (!{
// CHECK-NEXT:         let [[T_0]]: i128 = (a as i128) * (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(result) = [[T_0]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i64) as i128) != [[T_0]]
// CHECK-NEXT:     } || result != -0x7fffffffffffffff - 1) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unsigned_add(a: u32, b: u32) -> i32 {
// CHECK-NEXT:     let mut result: u32 = 0;
// CHECK-NEXT:     (!{
// CHECK-NEXT:         let [[T_0]]: i128 = (a as i128) + (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(result) = [[T_0]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as u32) as i128) != [[T_0]]
// CHECK-NEXT:     } || result != 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unsigned_sub(a: u64, b: u64) -> i32 {
// CHECK-NEXT:     let mut result: u64 = 0;
// CHECK-NEXT:     (!{
// CHECK-NEXT:         let [[T_0]]: i128 = (a as i128) - (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(result) = [[T_0]] as u64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as u64) as i128) != [[T_0]]
// CHECK-NEXT:     } || result != 0x7fffffffffffffffu64.wrapping_mul(2u64).wrapping_add(1)) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     signed_add(slate_support::INT_MAX as i32, 1i32)
// CHECK-NEXT:         + 2 * signed_sub(-0x7fffffffffffffffi64 - 1i64, 1i64)
// CHECK-NEXT:         + 4 * signed_mul(-0x7fffffffffffffffi64 - 1i64, -1i64)
// CHECK-NEXT:         + 8 * unsigned_add(0x7fffffffu32.wrapping_mul(2u32).wrapping_add(1), 1u32)
// CHECK-NEXT:         + 16 * unsigned_sub(0u64, 1u64)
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
