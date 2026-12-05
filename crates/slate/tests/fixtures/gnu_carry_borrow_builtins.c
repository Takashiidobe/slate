#include <stdio.h>

unsigned add_with_carry(unsigned a, unsigned b, unsigned carry_in,
                        unsigned *carry_out) {
  return __builtin_addc(a, b, carry_in, carry_out);
}

unsigned sub_with_borrow(unsigned a, unsigned b, unsigned borrow_in,
                         unsigned *borrow_out) {
  return __builtin_subc(a, b, borrow_in, borrow_out);
}

int main(void) {
  unsigned carry, borrow;

  unsigned sum = add_with_carry(0xFFFFFFFFu, 1u, 0u, &carry);
  printf("%u %u\n", sum, carry);

  unsigned sum2 = add_with_carry(1u, 1u, 0u, &carry);
  printf("%u %u\n", sum2, carry);

  unsigned diff = sub_with_borrow(0u, 1u, 0u, &borrow);
  printf("%u %u\n", diff, borrow);

  unsigned diff2 = sub_with_borrow(5u, 3u, 0u, &borrow);
  printf("%u %u\n", diff2, borrow);

  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn add_with_carry(a: u32, b: u32, carry_in: u32, carry_out: *mut u32) -> u32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = a.wrapping_add(b);
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = [[T_0]].wrapping_add(carry_in);
// CHECK-NEXT:         unsafe { carry_out.write((([[T_0]] < a) | ([[T_1]] < [[T_0]])) as u32) };
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sub_with_borrow(a: u32, b: u32, borrow_in: u32, borrow_out: *mut u32) -> u32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]] = a.wrapping_sub(b);
// CHECK-NEXT:         let [[T_1]] = [[T_0]].wrapping_sub(borrow_in);
// CHECK-NEXT:         unsafe { borrow_out.write(((a < b) | ([[T_0]] < borrow_in)) as u32) };
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut carry: u32 = 0;
// CHECK-NEXT:     let mut borrow: u32 = 0;
// CHECK-NEXT:     let sum: u32 = add_with_carry(
// CHECK-NEXT:         0xffffffffu32,
// CHECK-NEXT:         1u32,
// CHECK-NEXT:         0u32,
// CHECK-NEXT:         core::ptr::addr_of_mut!(carry),
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u %u\n".as_ptr(), sum, carry) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let sum2: u32 = add_with_carry(1u32, 1u32, 0u32, core::ptr::addr_of_mut!(carry));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u %u\n".as_ptr(), sum2, carry) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let diff: u32 = sub_with_borrow(0u32, 1u32, 0u32, core::ptr::addr_of_mut!(borrow));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u %u\n".as_ptr(), diff, borrow) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let diff2: u32 = sub_with_borrow(5u32, 3u32, 0u32, core::ptr::addr_of_mut!(borrow));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u %u\n".as_ptr(), diff2, borrow) };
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
