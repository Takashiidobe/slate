#include <stdio.h>

static float tied_integer(int bits) {
  float result;
  __asm__("addss %0, %0" : "=x"(result) : "0"(bits));
  return result;
}

static double tied_narrow(float value) {
  double result;
  __asm__("cvtss2sd %0, %0" : "=x"(result) : "0"(value));
  return result;
}

static _Float16 half(_Float16 value) {
  _Float16 result;
  __asm__("movaps %1, %0" : "=x"(result) : "x"(value));
  return result;
}

int main(void) {
  printf("%g %g %g\n", tied_integer(0x40000000), tied_narrow(2.5f),
         (double)half((_Float16)8.5));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_integer(bits: i32) -> f32 {
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "addss {0}, {0}",
// CHECK-NEXT:                 inlateout(xmm_reg) bits as u32 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         result = f32::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_narrow(value: f32) -> f64 {
// CHECK-NEXT:     let mut result: f64 = 0 as f64;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "cvtss2sd {0}, {0}",
// CHECK-NEXT:                 inlateout(xmm_reg) value.to_bits() as u64 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         result = f64::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn half(value: f16) -> f16 {
// CHECK-NEXT:     let mut result: f16 = 0 as f16;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movaps {1}, {0}",
// CHECK-NEXT:                 lateout(xmm_reg) [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) value.to_bits() as u32,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         result = f16::from_bits([[T_0]] as u16);
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: f64 = half(8.5f64 as f16) as f64;
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: f64 = tied_narrow(2.5f32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g\n".as_ptr(),
// CHECK-NEXT:             tied_integer(0x40000000i32) as f64,
// CHECK-NEXT:             [[V_1]],
// CHECK-NEXT:             [[V_0]],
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
