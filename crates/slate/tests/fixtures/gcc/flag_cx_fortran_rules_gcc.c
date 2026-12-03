/* { dg-options "-fcx-fortran-rules" } */
#include <stdio.h>

static void show(const char *name, double _Complex z) { printf("%s %a %a\n", name, __real__ z, __imag__ z); }

int main(void) {
#ifdef __STDC_IEC_559_COMPLEX__
  puts("iec_559_complex");
#endif
  volatile double big = 1e300, one = 1.0, zero = 0.0, inf = __builtin_inf();
  double _Complex z = big + big * 1.0i;
  show("big", z / z);
  show("small", (one + 2.0i) / (3.0 + 4.0i));
  show("tilted", (one + 2.0i) / (4.0 + 3.0i));
  show("equal", (one + 2.0i) / (3.0 - 3.0i));
  show("zero", (one + one * 1.0i) / (zero + zero * 1.0i));
  show("inf", (inf + one * 1.0i) / (one + one * 1.0i));
  show("mul", (inf + inf * 1.0i) * (one + zero * 1.0i));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-fcx-fortran-rules" }
// I686-UNKNOWN-LINUX-GNU-NEXT: unsafe extern "C" {
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_add(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_sub(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_mul(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_div(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_copysign(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fmax(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fmin(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_powi(__a: LongDouble, __n: i32) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_neg(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn __slate_f80_va_arg(__ap: *mut core::ffi::VaList<'static>) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_abs(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_ceil(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_floor(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_sqrt(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_cbrt(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_exp(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_exp2(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_expm1(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_log(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_log2(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_log10(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_log1p(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_sin(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_cos(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_tan(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_asin(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_acos(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_atan(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_sinh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_cosh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_tanh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_asinh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_acosh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_atanh(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_nearbyint(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fract(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_round(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_trunc(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_rint(__a: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fmod(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_remainder(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_pow(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fdim(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_hypot(__a: LongDouble, __b: LongDouble) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_signbit(__a: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_is_fp_class(__a: LongDouble, __flags: i32) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_add(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_sub(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_mul(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_div(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_mul_basic(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_div_basic(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_cf80_neg(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: num_complex::Complex<LongDouble>,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> num_complex::Complex<LongDouble>;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_fma(
// I686-UNKNOWN-LINUX-GNU-NEXT:         __a: LongDouble,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __b: LongDouble,
// I686-UNKNOWN-LINUX-GNU-NEXT:         __c: LongDouble,
// I686-UNKNOWN-LINUX-GNU-NEXT:     ) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_lt(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_le(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_gt(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_ge(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_eq(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_ne(__a: LongDouble, __b: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_i8(__a: i8) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_u8(__a: u8) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_i16(__a: i16) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_u16(__a: u16) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_i32(__a: i32) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_u32(__a: u32) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_i64(__a: i64) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_u64(__a: u64) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_i128(__a: i128) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_u128(__a: u128) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_f32(__a: f32) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_f64(__a: f64) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_from_bool(__a: bool) -> LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_i8(__a: LongDouble) -> i8;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_u8(__a: LongDouble) -> u8;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_i16(__a: LongDouble) -> i16;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_u16(__a: LongDouble) -> u16;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_i32(__a: LongDouble) -> i32;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_u32(__a: LongDouble) -> u32;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_i64(__a: LongDouble) -> i64;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_u64(__a: LongDouble) -> u64;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_i128(__a: LongDouble) -> i128;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_u128(__a: LongDouble) -> u128;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_f32(__a: LongDouble) -> f32;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_f64(__a: LongDouble) -> f64;
// I686-UNKNOWN-LINUX-GNU-NEXT:     safe fn __slate_f80_to_bool(__a: LongDouble) -> bool;
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: #[repr(C, align(4))]
// I686-UNKNOWN-LINUX-GNU-NEXT: #[derive(Clone, Copy)]
// I686-UNKNOWN-LINUX-GNU-NEXT: struct LongDouble([u8; 10]);
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::Add for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     type Output = LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn add(self, __o: LongDouble) -> LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_add(self, __o)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::Sub for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     type Output = LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn sub(self, __o: LongDouble) -> LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_sub(self, __o)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::Mul for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     type Output = LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn mul(self, __o: LongDouble) -> LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_mul(self, __o)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::Div for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     type Output = LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn div(self, __o: LongDouble) -> LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_div(self, __o)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::AddAssign for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn add_assign(&mut self, __o: LongDouble) {
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             *self = __slate_f80_add(*self, __o);
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::SubAssign for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn sub_assign(&mut self, __o: LongDouble) {
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             *self = __slate_f80_sub(*self, __o);
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::MulAssign for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn mul_assign(&mut self, __o: LongDouble) {
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             *self = __slate_f80_mul(*self, __o);
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::DivAssign for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn div_assign(&mut self, __o: LongDouble) {
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             *self = __slate_f80_div(*self, __o);
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::ops::Neg for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     type Output = LongDouble;
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn neg(self) -> LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_neg(self)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::cmp::PartialEq for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn eq(&self, __other: &LongDouble) -> bool {
// I686-UNKNOWN-LINUX-GNU-NEXT:         __slate_f80_eq(*self, *__other)
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// I686-UNKNOWN-LINUX-GNU-NEXT: impl core::cmp::PartialOrd for LongDouble {
// I686-UNKNOWN-LINUX-GNU-NEXT:     fn partial_cmp(&self, __other: &LongDouble) -> Option<core::cmp::Ordering> {
// I686-UNKNOWN-LINUX-GNU-NEXT:         if __slate_f80_lt(*self, *__other) {
// I686-UNKNOWN-LINUX-GNU-NEXT:             Some(core::cmp::Ordering::Less)
// I686-UNKNOWN-LINUX-GNU-NEXT:         } else if __slate_f80_gt(*self, *__other) {
// I686-UNKNOWN-LINUX-GNU-NEXT:             Some(core::cmp::Ordering::Greater)
// I686-UNKNOWN-LINUX-GNU-NEXT:         } else if __slate_f80_eq(*self, *__other) {
// I686-UNKNOWN-LINUX-GNU-NEXT:             Some(core::cmp::Ordering::Equal)
// I686-UNKNOWN-LINUX-GNU-NEXT:         } else {
// I686-UNKNOWN-LINUX-GNU-NEXT:             None
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     }
// I686-UNKNOWN-LINUX-GNU-NEXT: }
// I686-UNKNOWN-LINUX-GNU-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn show(name: *const i8, z: num_complex::Complex<f64>) {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn show(name: *const i8, z: num_complex::Complex<f64>) {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn show(name: *const u8, z: num_complex::Complex<f64>) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %a %a\n".as_ptr(), name, z.re, z.im) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let big: f64 = 1e300f64;
// I686-UNKNOWN-LINUX-GNU-NEXT:     let big: f64 = __slate_f80_to_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:         LongDouble([45, 221, 172, 3, 64, 228, 33, 191, 227, 67]),
// I686-UNKNOWN-LINUX-GNU-NEXT:     );
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let big: f64 = 1e300f64;
// CHECK-NEXT:     let one: f64 = 1.0f64;
// CHECK-NEXT:     let zero: f64 = 0.0f64;
// CHECK-NEXT:     let inf: f64 = f64::INFINITY;
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_0:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(big))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let z: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(big))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_0]];
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     show(c"big".as_ptr(), z.c_div_improved(z));
// I686-UNKNOWN-LINUX-GNU-NEXT:     let z: num_complex::Complex<f64> = {
// I686-UNKNOWN-LINUX-GNU-NEXT:         let [[T_0:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:             unsafe { core::ptr::read_volatile(core::ptr::addr_of!(big)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:         );
// I686-UNKNOWN-LINUX-GNU-NEXT:         let [[T_1:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:             unsafe { core::ptr::read_volatile(core::ptr::addr_of!(big)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:         );
// I686-UNKNOWN-LINUX-GNU-NEXT:         num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:             re: __slate_f80_to_f64([[T_0]] + [[T_1]] * __slate_f80_from_f64(0.0f64)),
// I686-UNKNOWN-LINUX-GNU-NEXT:             im: __slate_f80_to_f64([[T_1]] * __slate_f80_from_f64(1.0f64)),
// I686-UNKNOWN-LINUX-GNU-NEXT:         }
// I686-UNKNOWN-LINUX-GNU-NEXT:     };
// I686-UNKNOWN-LINUX-GNU-NEXT:     show(
// I686-UNKNOWN-LINUX-GNU-NEXT:         c"big".as_ptr(),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_2:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     re: __slate_f80_from_f64(z.re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     im: __slate_f80_from_f64(z.im),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     re: __slate_f80_from_f64(z.re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     im: __slate_f80_from_f64(z.im),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_2]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_2]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// I686-UNKNOWN-LINUX-GNU-NEXT:     );
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_0:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(big))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let z: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(big))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_0]];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     show(c"big".as_ptr(), z.c_div_improved(z));
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"small".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 3.0f64
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     + num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         im: 4.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     },
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_3:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_4:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_4]] + __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: __slate_f80_from_f64(2.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     re: LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 0, 64])
// I686-UNKNOWN-LINUX-GNU-NEXT:                         + __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     im: __slate_f80_from_f64(4.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_3]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_3]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 3.0f64
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     + num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         im: 4.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"tilted".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 4.0f64
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     + num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         im: 3.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     },
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_5:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_6:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_6]] + __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: __slate_f80_from_f64(2.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     re: LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 1, 64])
// I686-UNKNOWN-LINUX-GNU-NEXT:                         + __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     im: __slate_f80_from_f64(3.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_5]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_5]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 4.0f64
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     + num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         im: 3.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"equal".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 3.0f64
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     - num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                         im: 3.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                     },
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_7:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_8:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_8]] + __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: __slate_f80_from_f64(2.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     re: LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 0, 64])
// I686-UNKNOWN-LINUX-GNU-NEXT:                         - __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     im: -__slate_f80_from_f64(3.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_7]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_7]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         ((unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 + num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     im: 2.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 3.0f64
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     - num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                         im: 3.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                     },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_1:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_2:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_1]];
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_3:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(zero))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_1:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_2:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_1]];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_3:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(zero))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"zero".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         [[V_2]]
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(zero)) }) + [[V_3]],
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_9:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_10:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_11:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_10]] + [[T_11]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_11]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_12:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(zero)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_13:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(zero)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_12]] + [[T_13]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_13]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_9]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_9]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         [[V_2]]
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(zero)) }) + [[V_3]],
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_4:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_5:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_4]];
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_6:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_4:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_5:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_4]];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_6:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(one))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"inf".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         [[V_5]]
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) }) + [[V_6]],
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_14:__t[0-9]+]] = __slate_cf80_div_improved(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_15:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(inf)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_16:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_15]] + [[T_16]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_16]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_17:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_18:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_17]] + [[T_18]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_18]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_14]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_14]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         [[V_5]]
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_div_improved(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) }) + [[V_6]],
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_7:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_8:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_7]];
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_9:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(zero))
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_7:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_8:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(inf))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     }) + [[V_7]];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let [[V_9:__v[0-9]+]]: num_complex::Complex<f64> = (unsafe {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(zero))
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         * num_complex::Complex {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             re: 0.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             im: 1.0f64,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"mul".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         [[V_8]]
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             .c_mul(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) }) + [[V_9]],
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 true,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             ),
// I686-UNKNOWN-LINUX-GNU-NEXT:         {
// I686-UNKNOWN-LINUX-GNU-NEXT:             let [[T_19:__t[0-9]+]] = __slate_cf80_mul_basic(
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_20:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(inf)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_21:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(inf)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_20]] + [[T_21]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_21]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:                 {
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_22:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     let [[T_23:__t[0-9]+]] = __slate_f80_from_f64(
// I686-UNKNOWN-LINUX-GNU-NEXT:                         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(zero)) },
// I686-UNKNOWN-LINUX-GNU-NEXT:                     );
// I686-UNKNOWN-LINUX-GNU-NEXT:                     num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                         re: [[T_22]] + [[T_23]] * __slate_f80_from_f64(0.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                         im: [[T_23]] * __slate_f80_from_f64(1.0f64),
// I686-UNKNOWN-LINUX-GNU-NEXT:                     }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 },
// I686-UNKNOWN-LINUX-GNU-NEXT:             );
// I686-UNKNOWN-LINUX-GNU-NEXT:             num_complex::Complex {
// I686-UNKNOWN-LINUX-GNU-NEXT:                 re: __slate_f80_to_f64([[T_19]].re),
// I686-UNKNOWN-LINUX-GNU-NEXT:                 im: __slate_f80_to_f64([[T_19]].im),
// I686-UNKNOWN-LINUX-GNU-NEXT:             }
// I686-UNKNOWN-LINUX-GNU-NEXT:         },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         [[V_8]]
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             .c_mul(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(one)) }) + [[V_9]],
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 true,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             ),
// CHECK-NEXT:     );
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
