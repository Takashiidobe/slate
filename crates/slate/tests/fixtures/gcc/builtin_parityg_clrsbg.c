#include <stdio.h>

enum {
  PARITYG_CONST = __builtin_parityg(7U),
  CLRSBG_CONST = __builtin_clrsbg(-1),
};

static int parity_u8(unsigned char x) { return __builtin_parityg(x); }
static int parity_u64(unsigned long long x) { return __builtin_parityg(x); }
static int clrsb_i16(short x) { return __builtin_clrsbg(x); }
static int clrsb_i64(long long x) { return __builtin_clrsbg(x); }

int main(void) {
  volatile unsigned long long values[] = {0, 1, 3, 0x80, 0xff00ff00ff00ff01ULL};
  volatile long long signed_values[] = {0, -1, 1, 0x7fff, -0x8000, 0x123456789LL};
  for (unsigned i = 0; i < sizeof values / sizeof values[0]; i++)
    printf("%d %d\n", parity_u8((unsigned char)values[i]), parity_u64(values[i]));
  for (unsigned i = 0; i < sizeof signed_values / sizeof signed_values[0]; i++)
    printf("%d %d\n", clrsb_i16((short)signed_values[i]), clrsb_i64(signed_values[i]));
  printf("%d %d\n", PARITYG_CONST, CLRSBG_CONST);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const PARITYG_CONST: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const CLRSBG_CONST: u32 = 31;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn parity_u8(x: u8) -> i32 {
// CHECK-NEXT:     (x.count_ones() & 1) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn parity_u64(x: u64) -> i32 {
// CHECK-NEXT:     (x.count_ones() & 1) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clrsb_i16(x: i16) -> i32 {
// CHECK-NEXT:     ((if x < 0 { (!x).leading_zeros() } else { x.leading_zeros() }) - 1) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clrsb_i64(x: i64) -> i32 {
// CHECK-NEXT:     ((if x < 0 { (!x).leading_zeros() } else { x.leading_zeros() }) - 1) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut values: __SlateAlign16<[u64; 5]> = __SlateAlign16(
// CHECK-NEXT:         [0u64, 1u64, 3u64, 0x80u64, 0xff00ff00ff00ff01u64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut signed_values: __SlateAlign16<[i64; 6]> = __SlateAlign16(
// CHECK-NEXT:         [0i64, -1i64, 1i64, 0x7fffi64, -0x8000i64, 0x123456789i64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[u64; 5]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<u64>() as u64) {
// CHECK-NEXT:         let [[V_0:__v[0-9]+]]: i32 = parity_u64(
// CHECK-NEXT:             unsafe { core::ptr::read_volatile(values.0.as_mut_ptr().add(i as usize)) },
// CHECK-NEXT:         );
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             parity_u8(
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     core::ptr::read_volatile(values.0.as_mut_ptr().add(i as usize)) as u8
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:             [[V_0]]
// CHECK-NEXT:         );
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[i64; 6]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<i64>() as u64) {
// CHECK-NEXT:         let [[V_1:__v[0-9]+]]: i32 = clrsb_i64(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::ptr::read_volatile(signed_values.0.as_mut_ptr().add(i as usize))
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             clrsb_i16(
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     core::ptr::read_volatile(
// CHECK-NEXT:                         signed_values.0.as_mut_ptr().add(i as usize),
// CHECK-NEXT:                     ) as i16
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:             [[V_1]]
// CHECK-NEXT:         );
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {}", PARITYG_CONST as i32, CLRSBG_CONST as i32);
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
