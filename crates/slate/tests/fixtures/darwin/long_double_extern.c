#include <stdio.h>

int __signbitl(long double);

int sign(long double value) { return __signbitl(value) != 0; }

int main(void) {
    volatile long double zero = 0.0L;
    printf("%d %d\n", sign(1.5L), sign(-1.5L));
    printf("%d %d\n", sign(zero), sign(-zero));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-apple-darwin aarch64-apple-darwin
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_add(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_sub(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_mul(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_div(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_copysign(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fmax(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fmin(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_powi(__a: LongDouble, __n: i32) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_neg(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn __slate_f80_va_arg(__ap: *mut core::ffi::VaList<'static>) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_abs(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_ceil(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_floor(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_sqrt(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_cbrt(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_exp(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_exp2(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_expm1(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_log(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_log2(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_log10(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_log1p(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_sin(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_cos(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_tan(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_asin(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_acos(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_atan(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_sinh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_cosh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_tanh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_asinh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_acosh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_atanh(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_nearbyint(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fract(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_round(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_trunc(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_rint(__a: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fmod(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_remainder(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_pow(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fdim(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_hypot(__a: LongDouble, __b: LongDouble) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_signbit(__a: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_is_fp_class(__a: LongDouble, __flags: i32) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_fma(
// X86_64-APPLE-DARWIN-NEXT:         __a: LongDouble,
// X86_64-APPLE-DARWIN-NEXT:         __b: LongDouble,
// X86_64-APPLE-DARWIN-NEXT:         __c: LongDouble,
// X86_64-APPLE-DARWIN-NEXT:     ) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_lt(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_le(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_gt(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_ge(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_eq(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_ne(__a: LongDouble, __b: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_i8(__a: i8) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_u8(__a: u8) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_i16(__a: i16) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_u16(__a: u16) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_i32(__a: i32) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_u32(__a: u32) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_i64(__a: i64) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_u64(__a: u64) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_i128(__a: i128) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_u128(__a: u128) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_f32(__a: f32) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_f64(__a: f64) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_from_bool(__a: bool) -> LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_i8(__a: LongDouble) -> i8;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_u8(__a: LongDouble) -> u8;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_i16(__a: LongDouble) -> i16;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_u16(__a: LongDouble) -> u16;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_i32(__a: LongDouble) -> i32;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_u32(__a: LongDouble) -> u32;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_i64(__a: LongDouble) -> i64;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_u64(__a: LongDouble) -> u64;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_i128(__a: LongDouble) -> i128;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_u128(__a: LongDouble) -> u128;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_f32(__a: LongDouble) -> f32;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_f64(__a: LongDouble) -> f64;
// X86_64-APPLE-DARWIN-NEXT:     safe fn __slate_f80_to_bool(__a: LongDouble) -> bool;
// X86_64-APPLE-DARWIN-NEXT:     fn __slate___signbitl__ri32_f80(_0: LongDouble) -> i32;
// AARCH64-APPLE-DARWIN-NEXT:     fn __signbitl([[ARG_0:arg[0-9]+]]: f64) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: #[repr(C, align(16))]
// X86_64-APPLE-DARWIN-NEXT: #[derive(Clone, Copy)]
// X86_64-APPLE-DARWIN-NEXT: struct LongDouble([u8; 10]);
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::Add for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     type Output = LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn add(self, __o: LongDouble) -> LongDouble {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_add(self, __o)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::Sub for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     type Output = LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn sub(self, __o: LongDouble) -> LongDouble {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_sub(self, __o)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::Mul for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     type Output = LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn mul(self, __o: LongDouble) -> LongDouble {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_mul(self, __o)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::Div for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     type Output = LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn div(self, __o: LongDouble) -> LongDouble {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_div(self, __o)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::AddAssign for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn add_assign(&mut self, __o: LongDouble) {
// X86_64-APPLE-DARWIN-NEXT:         {
// X86_64-APPLE-DARWIN-NEXT:             *self = __slate_f80_add(*self, __o);
// X86_64-APPLE-DARWIN-NEXT:         }
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::SubAssign for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn sub_assign(&mut self, __o: LongDouble) {
// X86_64-APPLE-DARWIN-NEXT:         {
// X86_64-APPLE-DARWIN-NEXT:             *self = __slate_f80_sub(*self, __o);
// X86_64-APPLE-DARWIN-NEXT:         }
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::MulAssign for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn mul_assign(&mut self, __o: LongDouble) {
// X86_64-APPLE-DARWIN-NEXT:         {
// X86_64-APPLE-DARWIN-NEXT:             *self = __slate_f80_mul(*self, __o);
// X86_64-APPLE-DARWIN-NEXT:         }
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::DivAssign for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn div_assign(&mut self, __o: LongDouble) {
// X86_64-APPLE-DARWIN-NEXT:         {
// X86_64-APPLE-DARWIN-NEXT:             *self = __slate_f80_div(*self, __o);
// X86_64-APPLE-DARWIN-NEXT:         }
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::ops::Neg for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     type Output = LongDouble;
// X86_64-APPLE-DARWIN-NEXT:     fn neg(self) -> LongDouble {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_neg(self)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::cmp::PartialEq for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn eq(&self, __other: &LongDouble) -> bool {
// X86_64-APPLE-DARWIN-NEXT:         __slate_f80_eq(*self, *__other)
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl core::cmp::PartialOrd for LongDouble {
// X86_64-APPLE-DARWIN-NEXT:     fn partial_cmp(&self, __other: &LongDouble) -> Option<core::cmp::Ordering> {
// X86_64-APPLE-DARWIN-NEXT:         if __slate_f80_lt(*self, *__other) {
// X86_64-APPLE-DARWIN-NEXT:             Some(core::cmp::Ordering::Less)
// X86_64-APPLE-DARWIN-NEXT:         } else if __slate_f80_gt(*self, *__other) {
// X86_64-APPLE-DARWIN-NEXT:             Some(core::cmp::Ordering::Greater)
// X86_64-APPLE-DARWIN-NEXT:         } else if __slate_f80_eq(*self, *__other) {
// X86_64-APPLE-DARWIN-NEXT:             Some(core::cmp::Ordering::Equal)
// X86_64-APPLE-DARWIN-NEXT:         } else {
// X86_64-APPLE-DARWIN-NEXT:             None
// X86_64-APPLE-DARWIN-NEXT:         }
// X86_64-APPLE-DARWIN-NEXT:     }
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: fn sign(value: LongDouble) -> i32 {
// X86_64-APPLE-DARWIN-NEXT:     ((unsafe { __slate___signbitl__ri32_f80(value) }) != 0) as i32
// AARCH64-APPLE-DARWIN-NEXT: fn sign(value: f64) -> i32 {
// AARCH64-APPLE-DARWIN-NEXT:     ((unsafe { __signbitl(value) }) != 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// X86_64-APPLE-DARWIN-NEXT:     let zero: LongDouble = LongDouble([0, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
// AARCH64-APPLE-DARWIN-NEXT:     let zero: f64 = 0.0f64;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// X86_64-APPLE-DARWIN-NEXT:     unsafe {
// X86_64-APPLE-DARWIN-NEXT:         slate_support::printf(
// X86_64-APPLE-DARWIN-NEXT:             c"%d %d\n".as_ptr(),
// X86_64-APPLE-DARWIN-NEXT:             sign(LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 63])),
// X86_64-APPLE-DARWIN-NEXT:             sign(LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 191])),
// X86_64-APPLE-DARWIN-NEXT:         )
// X86_64-APPLE-DARWIN-NEXT:     };
// AARCH64-APPLE-DARWIN-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), sign(1.5f64), sign(-1.5f64)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d\n".as_ptr(),
// CHECK-NEXT:             sign(core::ptr::read_volatile(core::ptr::addr_of!(zero))),
// CHECK-NEXT:             sign(-core::ptr::read_volatile(core::ptr::addr_of!(zero))),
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
