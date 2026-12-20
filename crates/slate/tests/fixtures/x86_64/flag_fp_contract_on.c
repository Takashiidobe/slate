/* { dg-options "-mfma" } */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint64_t bits_f64(double x) {
  uint64_t b;
  memcpy(&b, &x, 8);
  return b;
}

static uint32_t bits_f32(float x) {
  uint32_t b;
  memcpy(&b, &x, 4);
  return b;
}

static double contracted_sub(double a, double b, double c) {
#pragma STDC FP_CONTRACT ON
  return a - b * c;
}

static double uncontracted_sub(double a, double b, double c) {
#pragma STDC FP_CONTRACT OFF
  return a - b * c;
}

static float contracted_add(float a, float b, float c) {
#pragma STDC FP_CONTRACT ON
  return a * b + c;
}

int main(void) {
  volatile double x = 0x1.fffffffffffffp+0;
  double y = x;
  double z = x * x;
  volatile float fa = 1.0f + 0x1p-13f;
  float fb = fa;
  float fc = -(1.0f + 0x1p-12f);
  printf("%016llx %016llx %08x\n",
         (unsigned long long)bits_f64(contracted_sub(z, x, y)),
         (unsigned long long)bits_f64(uncontracted_sub(z, x, y)),
         bits_f32(contracted_add(fa, fb, fc)));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-mfma" }
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn bits_f64(mut x: f64) -> u64 {
// CHECK-NEXT:     let mut b: u64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(x) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn bits_f32(mut x: f32) -> u32 {
// CHECK-NEXT:     let mut b: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(x) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             4 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn contracted_sub(a: f64, b: f64, c: f64) -> f64 {
// CHECK-NEXT:     (-b).mul_add(c, a)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn uncontracted_sub(a: f64, b: f64, c: f64) -> f64 {
// CHECK-NEXT:     a - b * c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn contracted_add(a: f32, b: f32, c: f32) -> f32 {
// CHECK-NEXT:     a.mul_add(b, c)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx,fma,popcnt,sse3,sse4.1,sse4.2,ssse3,xsave")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let x: f64 = 1.9999999999999998f64;
// CHECK-NEXT:     let y: f64 = unsafe { core::ptr::read_volatile(core::ptr::addr_of!(x)) };
// CHECK-NEXT:     let z: f64 = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(x))
// CHECK-NEXT:             * core::ptr::read_volatile(core::ptr::addr_of!(x))
// CHECK-NEXT:     };
// CHECK-NEXT:     let fa: f32 = 1.0f32 + 0.00012207031f32;
// CHECK-NEXT:     let fb: f32 = unsafe { core::ptr::read_volatile(core::ptr::addr_of!(fa)) };
// CHECK-NEXT:     let fc: f32 = -(1.0f32 + 0.00024414063f32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%016llx %016llx %08x\n".as_ptr(),
// CHECK-NEXT:             bits_f64(
// CHECK-NEXT:                 contracted_sub(z, core::ptr::read_volatile(core::ptr::addr_of!(x)), y),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             bits_f64(
// CHECK-NEXT:                 uncontracted_sub(z, core::ptr::read_volatile(core::ptr::addr_of!(x)), y),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             bits_f32(
// CHECK-NEXT:                 contracted_add(core::ptr::read_volatile(core::ptr::addr_of!(fa)), fb, fc),
// CHECK-NEXT:             ),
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
