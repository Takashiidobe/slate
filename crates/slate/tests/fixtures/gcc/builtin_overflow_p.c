#include <limits.h>
#include <stdio.h>

static int counter;

static short bump(void) {
  ++counter;
  return 0;
}

enum { FOLDED_MUL = __builtin_mul_overflow_p(1 << 20, 1 << 12, 0) };
enum { FOLDED_ADD = __builtin_add_overflow_p(1, 2, (unsigned char)0) };
static const int folded_sub = __builtin_sub_overflow_p(0u, 1u, 0u);
_Static_assert(__builtin_add_overflow_p(200, 100, (unsigned char)0), "narrow");

static int same(int a, int b) {
  return __builtin_add_overflow_p(a, b, (int)0) * 4 +
         __builtin_sub_overflow_p(a, b, (int)0) * 2 +
         __builtin_mul_overflow_p(a, b, (int)0);
}

static int narrow(int a, long long b) {
  return __builtin_add_overflow_p(a, b, (short)0) * 4 +
         __builtin_sub_overflow_p(a, b, (unsigned char)0) * 2 +
         __builtin_mul_overflow_p(a, b, (signed char)0);
}

int main(void) {
  int effectful = __builtin_add_overflow_p(30000, 30000, bump());
  printf("%d %d %d %d %d\n", FOLDED_MUL, FOLDED_ADD, folded_sub, effectful,
         counter);
  printf("%d %d %d\n", same(1, 2), same(INT_MAX, 1), same(INT_MIN, 2));
  printf("%d %d %d\n", same(-1, INT_MIN), same(65536, 65536), same(0, 0));
  printf("%d %d %d\n", narrow(1, 2), narrow(127, 1), narrow(-5, 10));
  printf("%d %d\n", narrow(32767, 1), narrow(300, -1LL << 40));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const FOLDED_MUL: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const FOLDED_ADD: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: static mut counter: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i16 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         counter += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static folded_sub: i32 = true as i32;
// CHECK-EMPTY:
// CHECK-NEXT: fn same(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     (a.overflowing_add(b).1 as i32) * 4 + (a.overflowing_sub(b).1 as i32) * 2
// CHECK-NEXT:         + (a.overflowing_mul(b).1 as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn narrow(a: i32, b: i64) -> i32 {
// CHECK-NEXT:     (({
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: i128 = (a as i128) + (b as i128);
// CHECK-NEXT:         (([[T_0]] as i16) as i128) != [[T_0]]
// CHECK-NEXT:     }) as i32) * 4
// CHECK-NEXT:         + (({
// CHECK-NEXT:             let [[T_1:__t[0-9]+]]: i128 = (a as i128) - (b as i128);
// CHECK-NEXT:             (([[T_1]] as u8) as i128) != [[T_1]]
// CHECK-NEXT:         }) as i32) * 2
// CHECK-NEXT:         + (({
// CHECK-NEXT:             let [[T_2:__t[0-9]+]]: i128 = (a as i128) * (b as i128);
// CHECK-NEXT:             (([[T_2]] as i8) as i128) != [[T_2]]
// CHECK-NEXT:         }) as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     bump();
// CHECK-NEXT:     let effectful: i32 = ({
// CHECK-NEXT:         let [[T_0]]: i128 = (30000 as i128) + (30000 as i128);
// CHECK-NEXT:         (([[T_0]] as i16) as i128) != [[T_0]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         FOLDED_MUL as i32,
// CHECK-NEXT:         FOLDED_ADD as i32,
// CHECK-NEXT:         unsafe { folded_sub },
// CHECK-NEXT:         effectful,
// CHECK-NEXT:         unsafe { counter }
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = same(slate_support::INT_MIN as i32, 2i32);
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = same(slate_support::INT_MAX as i32, 1i32);
// CHECK-NEXT:     println!("{} {} {}", same(1i32, 2i32), [[V_1]], [[V_0]]);
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: i32 = same(0i32, 0i32);
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: i32 = same(65536i32, 65536i32);
// CHECK-NEXT:     println!("{} {} {}", same(-1i32, slate_support::INT_MIN as i32), [[V_3]], [[V_2]]);
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: i32 = narrow(-5i32, 10i64);
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: i32 = narrow(127i32, 1i64);
// CHECK-NEXT:     println!("{} {} {}", narrow(1i32, 2i64), [[V_5]], [[V_4]]);
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: i32 = narrow(300i32, -1i64 << 40i32);
// CHECK-NEXT:     println!("{} {}", narrow(32767i32, 1i64), [[V_6]]);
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
