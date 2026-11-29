#include <stdio.h>
#include <string.h>

typedef float real;

struct sample {
  int tag;
  double value;
};

static float global_value;

static float copy_float(float value) {
  float result;
  __asm__("movaps %1, %0" : "=x"(result) : "x"(value));
  return result;
}

static real add_typedef(real a, real b) {
  __asm__("addss %1, %0" : "+x"(a) : "x"(b));
  return a;
}

static double tied_same_type(double a, double b) {
  double result;
  __asm__("mulsd %2, %0" : "=x"(result) : "0"(a), "x"(b));
  return result;
}

static double literal_input(void) {
  double result;
  __asm__("movapd %1, %0\n\tsubsd %2, %0" : "=&x"(result) : "x"(4.0), "x"(1.5));
  return result;
}

static void staged_places(struct sample *sample, double value) {
  __asm__("movapd %1, %0" : "=x"(sample->value) : "x"(value));
}

static float staged_static(float value) {
  __asm__("movaps %1, %0" : "=x"(global_value) : "x"(value));
  return global_value;
}

static double staged_volatile(double value) {
  volatile double result = 0;
  __asm__("movapd %1, %0" : "=x"(result) : "x"(value));
  return result;
}

static float general_register(float value) {
  float result;
  __asm__("movl %1, %0" : "=r"(result) : "r"(value));
  return result;
}

static __float128 quad(__float128 value) {
  __float128 result;
  __asm__("movaps %1, %0" : "=x"(result) : "x"(value));
  return result;
}

static __float128 quad_read_write(__float128 value, __float128 sign) {
  __asm__("xorps %1, %0" : "+x"(value) : "x"(sign));
  return value;
}

static int nan_payload(void) {
  unsigned bits = 0x7fa12345u, out;
  float value, result;
  memcpy(&value, &bits, sizeof value);
  __asm__("movaps %1, %0" : "=x"(result) : "x"(value));
  memcpy(&out, &result, sizeof out);
  return out == bits;
}

int main(void) {
  struct sample sample = {1, 0};
  staged_places(&sample, 2.25);
  printf("%g %g %g %g\n", copy_float(1.5f), add_typedef(1.0f, 2.0f),
         tied_same_type(3.0, 4.0), literal_input());
  printf("%g %g %g\n", sample.value, staged_static(5.5f), staged_volatile(6.5));
  printf("%g\n", general_register(7.5f));
  printf("%g %g %d\n", (double)quad((__float128)9.5),
         (double)quad_read_write((__float128)10.5, (__float128)-0.0),
         nan_payload());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f128)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_libgcc {
// CHECK-NEXT:     #[link(name = "gcc", kind = "static")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct sample {
// CHECK-NEXT:     tag: i32,
// CHECK-NEXT:     value: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_value: f32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn copy_float(value: f32) -> f32 {
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movaps {1}, {0}",
// CHECK-NEXT:             lateout(xmm_reg) result,
// CHECK-NEXT:             in(xmm_reg) value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_typedef(mut a: f32, b: f32) -> f32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addss {1}, {0}",
// CHECK-NEXT:             inlateout(xmm_reg) a => a,
// CHECK-NEXT:             in(xmm_reg) b,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     a
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_same_type(a: f64, b: f64) -> f64 {
// CHECK-NEXT:     let mut result: f64 = 0 as f64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mulsd {1}, {0}",
// CHECK-NEXT:             inlateout(xmm_reg) a => result,
// CHECK-NEXT:             in(xmm_reg) b,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn literal_input() -> f64 {
// CHECK-NEXT:     let mut result: f64 = 0 as f64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movapd {1}, {0}\n\tsubsd {2}, {0}",
// CHECK-NEXT:             out(xmm_reg) result,
// CHECK-NEXT:             in(xmm_reg) 4.0f64,
// CHECK-NEXT:             in(xmm_reg) 1.5f64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn staged_places(sample: &mut sample, value: f64) {
// CHECK-NEXT:     let [[T_0:__t[0-9]+]]: f64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movapd {1}, {0}",
// CHECK-NEXT:             lateout(xmm_reg) [[T_0]],
// CHECK-NEXT:             in(xmm_reg) value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     (*sample).value = [[T_0]];
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn staged_static(value: f32) -> f32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: f32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movaps {1}, {0}",
// CHECK-NEXT:                 lateout(xmm_reg) [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) value,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             global_value = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { global_value }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn staged_volatile(value: f64) -> f64 {
// CHECK-NEXT:     let mut result: f64 = 0i32 as f64;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: f64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movapd {1}, {0}",
// CHECK-NEXT:                 lateout(xmm_reg) [[T_0]],
// CHECK-NEXT:                 in(xmm_reg) value,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         unsafe { core::ptr::write_volatile(core::ptr::addr_of_mut!(result), [[T_0]]) };
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::ptr::read_volatile(core::ptr::addr_of!(result)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn general_register(value: f32) -> f32 {
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl {1:e}, {0:e}",
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 in(reg) value.to_bits(),
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         result = f32::from_bits([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn quad(value: f128) -> f128 {
// CHECK-NEXT:     let mut result: f128 = 0 as f128;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movaps {1}, {0}",
// CHECK-NEXT:             lateout(xmm_reg) result,
// CHECK-NEXT:             in(xmm_reg) value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn quad_read_write(mut value: f128, sign: f128) -> f128 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xorps {1}, {0}",
// CHECK-NEXT:             inlateout(xmm_reg) value => value,
// CHECK-NEXT:             in(xmm_reg) sign,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nan_payload() -> i32 {
// CHECK-NEXT:     let mut bits: u32 = 0x7fa12345;
// CHECK-NEXT:     let mut out: u32 = 0;
// CHECK-NEXT:     let mut value: f32 = 0 as f32;
// CHECK-NEXT:     let mut result: f32 = 0 as f32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(bits) as *const ()) as *const core::ffi::c_void)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(value) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             ((core::mem::size_of::<f32>() as u64) as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movaps {1}, {0}",
// CHECK-NEXT:             lateout(xmm_reg) result,
// CHECK-NEXT:             in(xmm_reg) value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(result) as *const ()) as *const core::ffi::c_void)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(out) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             ((core::mem::size_of::<u32>() as u64) as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     (out == bits) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut sample: sample = {
// CHECK-NEXT:         let mut [[T_0]]: sample = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].tag = 1i32;
// CHECK-NEXT:         [[T_0]].value = 0i32 as f64;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = 2.25f64;
// CHECK-NEXT:         staged_places(&mut sample, [[T_1]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             copy_float(1.5f32) as f64,
// CHECK-NEXT:             add_typedef(1.0f32, 2.0f32) as f64,
// CHECK-NEXT:             tied_same_type(3.0f64, 4.0f64),
// CHECK-NEXT:             literal_input(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g\n".as_ptr(),
// CHECK-NEXT:             sample.value,
// CHECK-NEXT:             staged_static(5.5f32) as f64,
// CHECK-NEXT:             staged_volatile(6.5f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%g\n".as_ptr(), general_register(7.5f32) as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %d\n".as_ptr(),
// CHECK-NEXT:             quad(9.5f64 as f128) as f64,
// CHECK-NEXT:             quad_read_write(10.5f64 as f128, -0.0f64 as f128) as f64,
// CHECK-NEXT:             nan_payload(),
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
