#include <stdio.h>

static int counter;

static int bump(void) { return ++counter; }

int main(void) {
  int table[4] = {10, 20, 30, 40};
  volatile unsigned index = 2;
  unsigned i = __builtin_speculation_safe_value(index);
  int *p = __builtin_speculation_safe_value(&table[i], (int *)0);
  short s = __builtin_speculation_safe_value((short)-7, (short)bump());
  long long w = __builtin_speculation_safe_value(123456789012LL);
  unsigned char c = __builtin_speculation_safe_value((unsigned char)200, (unsigned char)0);
  printf("%u %d %d %lld %u %d\n", i, *p, s, w, c, counter);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut counter: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { counter }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         counter = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut table: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:         [10i32, 20i32, 30i32, 40i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let index: u32 = 2;
// CHECK-NEXT:     let i: u32 = unsafe { core::ptr::read_volatile(core::ptr::addr_of!(index)) };
// CHECK-NEXT:     let p: *mut i32 = unsafe { table.0.as_mut_ptr().add(i as usize) };
// CHECK-NEXT:     bump() as i16;
// CHECK-NEXT:     let s: i16 = -7i32 as i16;
// CHECK-NEXT:     let w: i64 = 123456789012;
// CHECK-NEXT:     let c: u8 = 200i32 as u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d %d %lld %u %d\n".as_ptr(),
// CHECK-NEXT:             i,
// CHECK-NEXT:             *p,
// CHECK-NEXT:             s as i32,
// CHECK-NEXT:             w,
// CHECK-NEXT:             c as i32,
// CHECK-NEXT:             counter,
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
