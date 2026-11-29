#include <stdio.h>
static double lit(void) {
  double r;
  __asm__("movapd %1, %0\n\taddsd %2, %0" : "=&x"(r) : "x"(1.5), "x"(-2.0));
  return r;
}
static float neg(float a) {
  float r;
  __asm__("movaps %1, %0" : "=x"(r) : "x"(-a));
  return r;
}
static float sum(float a, float b) {
  __asm__("addss %1, %0" : "+x"(a) : "x"(a + b));
  return a;
}
static unsigned in_gpr(float a) {
  unsigned r;
  __asm__("movl %1, %0" : "=r"(r) : "r"(a));
  return r;
}
int main(void) {
  printf("%g %g %g %x\n", lit(), neg(3.0f), sum(1.0f, 2.0f), in_gpr(1.0f));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn lit() -> f64 {
// CHECK-NEXT:     let mut r: f64 = 0 as f64;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movapd {1}, {0}\n\taddsd {2}, {0}",
// CHECK-NEXT:                 out(xmm_reg) [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) 1.5f64.to_bits(),
// CHECK-NEXT:                 in(xmm_reg) (-2.0f64).to_bits(),
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         r = f64::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg(a: f32) -> f32 {
// CHECK-NEXT:     let mut r: f32 = 0 as f32;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movaps {1}, {0}",
// CHECK-NEXT:                 lateout(xmm_reg) [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) (-a).to_bits(),
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         r = f32::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(mut a: f32, b: f32) -> f32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "addss {1}, {0}",
// CHECK-NEXT:                 inlateout(xmm_reg) a.to_bits() => [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) (a + b).to_bits(),
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         a = f32::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     a
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn in_gpr(a: f32) -> u32 {
// CHECK-NEXT:     let mut r: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) r,
// CHECK-NEXT:             in(reg) a.to_bits(),
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g %x\n".as_ptr(),
// CHECK-NEXT:             lit(),
// CHECK-NEXT:             neg(3.0f32) as f64,
// CHECK-NEXT:             sum(1.0f32, 2.0f32) as f64,
// CHECK-NEXT:             in_gpr(1.0f32),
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
