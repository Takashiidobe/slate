#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static unsigned scale(unsigned value, unsigned factor) { return value * factor; }

static uint64_t mix(uint64_t state) {
  state ^= state >> 33;
  state *= 0xff51afd7ed558ccdULL;
  state ^= state >> 33;
  state *= 0xc4ceb9fe1a85ec53ULL;
  return state ^ (state >> 33);
}

int main(void) {
  unsigned top = UINT_MAX;
  unsigned zero = 0;
  unsigned long long big = ULLONG_MAX;
  top += 5;
  zero -= 3;
  big *= 3;
  unsigned counter = UINT_MAX;
  counter++;
  unsigned negated = -top;
  printf("%u %u %llu %u %u\n", top, zero, big, counter, negated);
  printf("%u %llu\n", scale(0x80000001u, 6u), (unsigned long long)mix(42));

  int narrow = 0;
  long wide = 0;
  unsigned unsigned_out = 0;
  long long ll_out = 0;
  int a = __builtin_add_overflow(INT_MAX, 1, &wide);
  int b = __builtin_add_overflow(INT_MAX, 1, &narrow);
  int c = __builtin_sub_overflow(0u, 1u, &narrow);
  int d = __builtin_sub_overflow(-1, 0, &unsigned_out);
  int e = __builtin_mul_overflow(UINT_MAX, UINT_MAX, &ll_out);
  int f = __builtin_mul_overflow(LLONG_MIN, -1LL, &ll_out);
  int g = __builtin_mul_overflow(-7, 6, &narrow);
  printf("%d %ld %d %d %d %u\n", a, wide, b, c, d, unsigned_out);
  printf("%d %d %lld %d %d\n", e, f, ll_out, g, narrow);
  if (__builtin_add_overflow(ULLONG_MAX, 2ULL, &unsigned_out)) {
    printf("wrapped %u\n", unsigned_out);
  }
  return (int)(top + zero) & 0x3f;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn scale(value: u32, factor: u32) -> u32 {
// CHECK-NEXT:     value.wrapping_mul(factor)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mix(mut state: u64) -> u64 {
// CHECK-NEXT:     state ^= state >> 33i32;
// CHECK-NEXT:     state = state.wrapping_mul(0xff51afd7ed558ccd);
// CHECK-NEXT:     state ^= state >> 33i32;
// CHECK-NEXT:     state = state.wrapping_mul(0xc4ceb9fe1a85ec53);
// CHECK-NEXT:     state ^ state >> 33i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut top: u32 = 2147483647u32.wrapping_mul(2u32).wrapping_add(1);
// CHECK-NEXT:     let mut zero: u32 = 0;
// CHECK-NEXT:     let mut big: u64 = 9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1);
// CHECK-NEXT:     top = top.wrapping_add(5);
// CHECK-NEXT:     zero = zero.wrapping_sub(3);
// CHECK-NEXT:     big = big.wrapping_mul(3);
// CHECK-NEXT:     let mut counter: u32 = 2147483647u32.wrapping_mul(2u32).wrapping_add(1);
// CHECK-NEXT:     counter = counter.wrapping_add(1);
// CHECK-NEXT:     let negated: u32 = top.wrapping_neg();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %llu %u %u\n".as_ptr(),
// CHECK-NEXT:             top,
// CHECK-NEXT:             zero,
// CHECK-NEXT:             big,
// CHECK-NEXT:             counter,
// CHECK-NEXT:             negated,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %llu\n".as_ptr(),
// CHECK-NEXT:             scale(0x80000001u32, 6u32),
// CHECK-NEXT:             mix(42u64) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut narrow: i32 = 0;
// CHECK-NEXT:     let mut wide: i64 = 0;
// CHECK-NEXT:     let mut unsigned_out: u32 = 0;
// CHECK-NEXT:     let mut ll_out: i64 = 0;
// CHECK-NEXT:     let a: i32 = ({
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: i128 = ((slate_support::INT_MAX as i32) as i128) + 1;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(wide) = [[T_0]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i64) as i128) != [[T_0]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let b: i32 = ({
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: i128 = ((slate_support::INT_MAX as i32) as i128) + 1;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(narrow) = [[T_1]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_1]] as i32) as i128) != [[T_1]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let c: i32 = ({
// CHECK-NEXT:         let [[T_2:__t[0-9]+]]: i128 = (0 as i128) - (1 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(narrow) = [[T_2]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_2]] as i32) as i128) != [[T_2]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let d: i32 = ({
// CHECK-NEXT:         let [[T_3:__t[0-9]+]]: i128 = (-1 as i128) - (0 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_out) = [[T_3]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_3]] as u32) as i128) != [[T_3]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let e: i32 = ({
// CHECK-NEXT:         let [[T_4:__t[0-9]+]]: i128 = (2147483647u32.wrapping_mul(2u32).wrapping_add(1) as i128)
// CHECK-NEXT:             * (2147483647u32.wrapping_mul(2u32).wrapping_add(1) as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(ll_out) = [[T_4]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_4]] as i64) as i128) != [[T_4]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let f: i32 = ({
// CHECK-NEXT:         let [[T_5:__t[0-9]+]]: i128 = ((-9223372036854775807i64 - 1i64) as i128) * -1;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(ll_out) = [[T_5]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_5]] as i64) as i128) != [[T_5]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let g: i32 = ({
// CHECK-NEXT:         let [[T_6:__t[0-9]+]]: i128 = (-7 as i128) * (6 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(narrow) = [[T_6]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_6]] as i32) as i128) != [[T_6]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %ld %d %d %d %u\n".as_ptr(),
// CHECK-NEXT:             a,
// CHECK-NEXT:             wide,
// CHECK-NEXT:             b,
// CHECK-NEXT:             c,
// CHECK-NEXT:             d,
// CHECK-NEXT:             unsigned_out,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %d %lld %d %d\n".as_ptr(), e, f, ll_out, g, narrow)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     if {
// CHECK-NEXT:         let [[T_7:__t[0-9]+]]: i128 = (9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1)
// CHECK-NEXT:             as i128) + 2;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_out) = [[T_7]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_7]] as u32) as i128) != [[T_7]]
// CHECK-NEXT:     } {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"wrapped %u\n".as_ptr(), unsigned_out) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     (top.wrapping_add(zero) as i32) & 0x3f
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
