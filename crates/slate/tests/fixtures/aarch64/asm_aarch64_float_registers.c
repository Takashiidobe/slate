#include <stdio.h>

static float add_float(float a, float b) {
  float result;
  __asm__("fadd %s0, %s1, %s2" : "=w"(result) : "w"(a), "w"(b));
  return result;
}

static double add_double(double a, double b) {
  __asm__("fadd %d0, %d0, %d1" : "+w"(a) : "w"(b));
  return a;
}

static double literal_input(void) {
  double result;
  __asm__("fsub %d0, %d1, %d2" : "=w"(result) : "w"(4.0), "w"(1.5));
  return result;
}

static long double quad(long double value) {
  long double result;
  __asm__("mov %0.16b, %1.16b" : "=w"(result) : "w"(value));
  return result;
}

static float general_register(float value) {
  float result;
  __asm__("mov %w0, %w1" : "=r"(result) : "r"(value));
  return result;
}

int main(void) {
  printf("%g %g\n", add_float(1.0f, 2.5f), add_double(3.0, 4.5));
  printf("%g %g %g\n", literal_input(), (double)quad(9.5L),
         general_register(7.5f));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f128)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_libgcc {
// CHECK-NEXT:     #[link(name = "gcc", kind = "static", modifiers = "-bundle")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_float(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "fadd {0:s}, {1:s}, {2:s}",
// CHECK-NEXT:             lateout(vreg) result,
// CHECK-NEXT:             in(vreg) a,
// CHECK-NEXT:             in(vreg) b,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_double(mut a: f64, b: f64) -> f64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "fadd {0:d}, {0:d}, {1:d}",
// CHECK-NEXT:             inlateout(vreg) a => a,
// CHECK-NEXT:             in(vreg) b,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     a
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn literal_input() -> f64 {
// CHECK-NEXT:     let mut result: f64 = 0 as f64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "fsub {0:d}, {1:d}, {2:d}",
// CHECK-NEXT:             lateout(vreg) result,
// CHECK-NEXT:             in(vreg) 4.0f64,
// CHECK-NEXT:             in(vreg) 1.5f64,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn quad(value: f128) -> f128 {
// CHECK-NEXT:     let mut result: f128 = 0 as f128;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {0:v}.16b, {1:v}.16b",
// CHECK-NEXT:             lateout(vreg) result,
// CHECK-NEXT:             in(vreg) value,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn general_register(value: f32) -> f32 {
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "mov {0:w}, {1:w}",
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 in(reg) value.to_bits(),
// CHECK-NEXT:                 options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         result = f32::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g\n".as_ptr(),
// CHECK-NEXT:             add_float(1.0f32, 2.5f32) as f64,
// CHECK-NEXT:             add_double(3.0f64, 4.5f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g\n".as_ptr(),
// CHECK-NEXT:             literal_input(),
// CHECK-NEXT:             quad(9.5f128) as f64,
// CHECK-NEXT:             general_register(7.5f32) as f64,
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
