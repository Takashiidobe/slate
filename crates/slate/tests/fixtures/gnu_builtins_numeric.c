#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

static int gnu_builtin_bits(void) {
  int total  = 0;
  total     += __builtin_ffs(16);
  total     += __builtin_ffsl(32L);
  total     += __builtin_ffsll(64LL);
  total     += __builtin_clz(1U) == (int)(sizeof(unsigned int) * CHAR_BIT - 1);
  total += __builtin_clzl(1UL) == (int)(sizeof(unsigned long) * CHAR_BIT - 1);
  total +=
      __builtin_clzll(1ULL) == (int)(sizeof(unsigned long long) * CHAR_BIT - 1);
  total += __builtin_ctz(16U);
  total += __builtin_ctzl(32UL);
  total += __builtin_ctzll(64ULL);
  total += __builtin_clrsb(-1);
  total += __builtin_clrsbl(-2L);
  total += __builtin_clrsbll(-4LL);
  total += __builtin_popcount(0xf0U);
  total += __builtin_popcountl(0xffUL);
  total += __builtin_popcountll(0xff00ULL);
  total += __builtin_parity(7U);
  total += __builtin_parityl(15UL);
  total += __builtin_parityll(31ULL);
  return total;
}

static unsigned long long gnu_builtin_reordering(void) {
  unsigned long long total  = 0;
  total                    += __builtin_bswap16(0x1234U);
  total                    += __builtin_bswap32(0x01020304U);
  total                    += __builtin_bswap64(0x0102030405060708ULL);
  total                    += __builtin_bitreverse8(0x12U);
  total                    += __builtin_bitreverse16(0x1234U);
  total                    += __builtin_bitreverse32(0x12345678U);
  total                    += __builtin_bitreverse64(0x0123456789abcdefULL);
  total                    += __builtin_rotateleft32(0x12345678U, 8);
  total                    += __builtin_rotateright32(0x12345678U, 8);
  total                    += __builtin_clzg(0U, 77);
  total                    += __builtin_ctzg(0U, 79);
  return total;
}

static int gnu_builtin_overflow(void) {
  int          signed_result;
  unsigned int unsigned_result;
  long long    long_result;
  int          total = 0;
  total +=
      !__builtin_add_overflow(20, 22, &signed_result) && signed_result == 42;
  total += __builtin_add_overflow(INT_MAX, 1, &signed_result);
  total += !__builtin_sub_overflow(50U, 8U, &unsigned_result) &&
           unsigned_result == 42U;
  total += __builtin_sub_overflow(0U, 1U, &unsigned_result);
  total +=
      !__builtin_mul_overflow(6LL, 7LL, &long_result) && long_result == 42LL;
  total += __builtin_mul_overflow(LLONG_MAX, 2LL, &long_result);
  total +=
      !__builtin_sadd_overflow(17, 25, &signed_result) && signed_result == 42;
  total += !__builtin_uadd_overflow(19U, 23U, &unsigned_result) &&
           unsigned_result == 42U;
  total += __builtin_saddll_overflow(LLONG_MAX, 1LL, &long_result);
  return total;
}

static int gnu_builtin_floating(void) {
  double _Complex value      = __builtin_complex(3.0, 4.0);
  double _Complex conjugate  = __builtin_conj(value);
  int total                  = 0;
  total                     += __builtin_abs(-5);
  total                     += (int)__builtin_labs(-7L);
  total                     += (int)__builtin_llabs(-11LL);
  total                     += (int)__builtin_fabs(-13.0);
  total                     += (int)__builtin_fabsf(-17.0F);
  total                     += (int)__builtin_fabsl(-19.0L);
  total                     += __builtin_isinf(__builtin_inf());
  total                     += __builtin_isinf(__builtin_inff());
  total                     += __builtin_isinf(__builtin_infl());
  total                     += __builtin_isnan(__builtin_nan(""));
  total                     += __builtin_isnan(__builtin_nanf(""));
  total                     += __builtin_isnan(__builtin_nanl(""));
  total                     += __builtin_isfinite(23.0);
  total                     += __builtin_isnormal(29.0);
  total                     += __builtin_signbit(-31.0);
  total += __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL,
                                FP_ZERO, 0.0) == FP_ZERO;
  total += __builtin_isgreater(37.0, 31.0);
  total += __builtin_isgreaterequal(37.0, 37.0);
  total += __builtin_isless(31.0, 37.0);
  total += __builtin_islessequal(37.0, 37.0);
  total += __builtin_islessgreater(31.0, 37.0);
  total += !__builtin_isunordered(31.0, 37.0);
  total += (int)__builtin_creal(value);
  total += (int)__builtin_cimag(value);
  total += (int)__builtin_creal(conjugate);
  total += (int)-__builtin_cimag(conjugate);
  return total;
}

int main(void) {
  printf("%d %llu %d %d\n", gnu_builtin_bits(), gnu_builtin_reordering(),
         gnu_builtin_overflow(), gnu_builtin_floating());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_rotateleft32([[ARG_0:arg[0-9]+]]: u32, [[ARG_1:arg[0-9]+]]: u32) -> u32;
// CHECK-NEXT:     fn __builtin_rotateright32([[ARG_0]]: u32, [[ARG_1]]: u32) -> u32;
// CHECK-NEXT:     #[link_name = "conj"]
// CHECK-NEXT:     fn __builtin_conj([[ARG_0]]: num_complex::Complex<f64>) -> num_complex::Complex<f64>;
// CHECK-NEXT:     #[link_name = "abs"]
// CHECK-NEXT:     fn __builtin_abs([[ARG_0]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "labs"]
// CHECK-NEXT:     fn __builtin_labs([[ARG_0]]: i64) -> i64;
// CHECK-NEXT:     #[link_name = "llabs"]
// CHECK-NEXT:     fn __builtin_llabs([[ARG_0]]: i64) -> i64;
// CHECK-NEXT:     #[link_name = "creal"]
// CHECK-NEXT:     fn __builtin_creal([[ARG_0]]: num_complex::Complex<f64>) -> f64;
// CHECK-NEXT:     #[link_name = "cimag"]
// CHECK-NEXT:     fn __builtin_cimag([[ARG_0]]: num_complex::Complex<f64>) -> f64;
// CHECK-NEXT:     safe fn __slate_f80_add(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sub(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_mul(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_div(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_copysign(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmax(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmin(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_powi(__a: LongDouble, __n: i32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_neg(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     fn __slate_f80_va_arg(__ap: *mut core::ffi::VaList<'static>) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_abs(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_ceil(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_floor(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sqrt(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cbrt(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_exp(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_exp2(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_expm1(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log2(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log10(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log1p(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sin(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cos(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_tan(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_asin(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_acos(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_atan(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sinh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cosh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_tanh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_asinh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_acosh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_atanh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_nearbyint(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fract(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_round(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_trunc(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_rint(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmod(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_remainder(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_pow(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fdim(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_hypot(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_signbit(__a: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_is_fp_class(__a: LongDouble, __flags: i32) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_fma(
// CHECK-NEXT:         __a: LongDouble,
// CHECK-NEXT:         __b: LongDouble,
// CHECK-NEXT:         __c: LongDouble,
// CHECK-NEXT:     ) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_lt(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_le(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_gt(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_ge(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_eq(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_ne(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_from_i8(__a: i8) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u8(__a: u8) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i16(__a: i16) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u16(__a: u16) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i32(__a: i32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u32(__a: u32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i64(__a: i64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u64(__a: u64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i128(__a: i128) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u128(__a: u128) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_f32(__a: f32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_f64(__a: f64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_bool(__a: bool) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_to_i8(__a: LongDouble) -> i8;
// CHECK-NEXT:     safe fn __slate_f80_to_u8(__a: LongDouble) -> u8;
// CHECK-NEXT:     safe fn __slate_f80_to_i16(__a: LongDouble) -> i16;
// CHECK-NEXT:     safe fn __slate_f80_to_u16(__a: LongDouble) -> u16;
// CHECK-NEXT:     safe fn __slate_f80_to_i32(__a: LongDouble) -> i32;
// CHECK-NEXT:     safe fn __slate_f80_to_u32(__a: LongDouble) -> u32;
// CHECK-NEXT:     safe fn __slate_f80_to_i64(__a: LongDouble) -> i64;
// CHECK-NEXT:     safe fn __slate_f80_to_u64(__a: LongDouble) -> u64;
// CHECK-NEXT:     safe fn __slate_f80_to_i128(__a: LongDouble) -> i128;
// CHECK-NEXT:     safe fn __slate_f80_to_u128(__a: LongDouble) -> u128;
// CHECK-NEXT:     safe fn __slate_f80_to_f32(__a: LongDouble) -> f32;
// CHECK-NEXT:     safe fn __slate_f80_to_f64(__a: LongDouble) -> f64;
// CHECK-NEXT:     safe fn __slate_f80_to_bool(__a: LongDouble) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.bswap.i16"]
// CHECK-NEXT:     fn __slate_intrinsic_1a0c079c71348b00([[ARG_0]]: u16) -> u16;
// CHECK-NEXT:     #[link_name = "llvm.fabs.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_1a7588489948374([[ARG_0]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.bswap.i64"]
// CHECK-NEXT:     fn __slate_intrinsic_5c27152fac4a123f([[ARG_0]]: u64) -> u64;
// CHECK-NEXT:     #[link_name = "llvm.fabs.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_999a0f45e9537850([[ARG_0]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.bswap.i32"]
// CHECK-NEXT:     fn __slate_intrinsic_e94e9cf815168b51([[ARG_0]]: u32) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct LongDouble([u8; 10]);
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::Add for LongDouble {
// CHECK-NEXT:     type Output = LongDouble;
// CHECK-NEXT:     fn add(self, __o: LongDouble) -> LongDouble {
// CHECK-NEXT:         __slate_f80_add(self, __o)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::Sub for LongDouble {
// CHECK-NEXT:     type Output = LongDouble;
// CHECK-NEXT:     fn sub(self, __o: LongDouble) -> LongDouble {
// CHECK-NEXT:         __slate_f80_sub(self, __o)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::Mul for LongDouble {
// CHECK-NEXT:     type Output = LongDouble;
// CHECK-NEXT:     fn mul(self, __o: LongDouble) -> LongDouble {
// CHECK-NEXT:         __slate_f80_mul(self, __o)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::Div for LongDouble {
// CHECK-NEXT:     type Output = LongDouble;
// CHECK-NEXT:     fn div(self, __o: LongDouble) -> LongDouble {
// CHECK-NEXT:         __slate_f80_div(self, __o)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::AddAssign for LongDouble {
// CHECK-NEXT:     fn add_assign(&mut self, __o: LongDouble) {
// CHECK-NEXT:         {
// CHECK-NEXT:             *self = __slate_f80_add(*self, __o);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::SubAssign for LongDouble {
// CHECK-NEXT:     fn sub_assign(&mut self, __o: LongDouble) {
// CHECK-NEXT:         {
// CHECK-NEXT:             *self = __slate_f80_sub(*self, __o);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::MulAssign for LongDouble {
// CHECK-NEXT:     fn mul_assign(&mut self, __o: LongDouble) {
// CHECK-NEXT:         {
// CHECK-NEXT:             *self = __slate_f80_mul(*self, __o);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::DivAssign for LongDouble {
// CHECK-NEXT:     fn div_assign(&mut self, __o: LongDouble) {
// CHECK-NEXT:         {
// CHECK-NEXT:             *self = __slate_f80_div(*self, __o);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::ops::Neg for LongDouble {
// CHECK-NEXT:     type Output = LongDouble;
// CHECK-NEXT:     fn neg(self) -> LongDouble {
// CHECK-NEXT:         __slate_f80_neg(self)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::cmp::PartialEq for LongDouble {
// CHECK-NEXT:     fn eq(&self, __other: &LongDouble) -> bool {
// CHECK-NEXT:         __slate_f80_eq(*self, *__other)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl core::cmp::PartialOrd for LongDouble {
// CHECK-NEXT:     fn partial_cmp(&self, __other: &LongDouble) -> Option<core::cmp::Ordering> {
// CHECK-NEXT:         if __slate_f80_lt(*self, *__other) {
// CHECK-NEXT:             Some(core::cmp::Ordering::Less)
// CHECK-NEXT:         } else if __slate_f80_gt(*self, *__other) {
// CHECK-NEXT:             Some(core::cmp::Ordering::Greater)
// CHECK-NEXT:         } else if __slate_f80_eq(*self, *__other) {
// CHECK-NEXT:             Some(core::cmp::Ordering::Equal)
// CHECK-NEXT:         } else {
// CHECK-NEXT:             None
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_builtin_bits() -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = 16i32;
// CHECK-NEXT:         if [[T_0]] == 0 { 0i32 } else { ([[T_0]].trailing_zeros() as i32) + 1 }
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = 32i64;
// CHECK-NEXT:         if [[T_1]] == 0 { 0i32 } else { ([[T_1]].trailing_zeros() as i32) + 1 }
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = 64i64;
// CHECK-NEXT:         if [[T_2]] == 0 { 0i32 } else { ([[T_2]].trailing_zeros() as i32) + 1 }
// CHECK-NEXT:     };
// CHECK-NEXT:     total += ((1u32.leading_zeros() as i32)
// CHECK-NEXT:         == ((core::mem::size_of::<u32>() as u64).wrapping_mul(8).wrapping_sub(1) as i32))
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     total += ((1u64.leading_zeros() as i32)
// CHECK-NEXT:         == ((core::mem::size_of::<u64>() as u64).wrapping_mul(8).wrapping_sub(1) as i32))
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     total += ((1u64.leading_zeros() as i32)
// CHECK-NEXT:         == ((core::mem::size_of::<u64>() as u64).wrapping_mul(8).wrapping_sub(1) as i32))
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     total += 16u32.trailing_zeros() as i32;
// CHECK-NEXT:     total += 32u64.trailing_zeros() as i32;
// CHECK-NEXT:     total += 64u64.trailing_zeros() as i32;
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_3:__t[0-9]+]] = -1i32;
// CHECK-NEXT:         ((if [[T_3]] < 0 { (![[T_3]]).leading_zeros() } else { [[T_3]].leading_zeros() }) - 1)
// CHECK-NEXT:             as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_4:__t[0-9]+]] = -2i64;
// CHECK-NEXT:         ((if [[T_4]] < 0 { (![[T_4]]).leading_zeros() } else { [[T_4]].leading_zeros() }) - 1)
// CHECK-NEXT:             as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_5:__t[0-9]+]] = -4i64;
// CHECK-NEXT:         ((if [[T_5]] < 0 { (![[T_5]]).leading_zeros() } else { [[T_5]].leading_zeros() }) - 1)
// CHECK-NEXT:             as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total += 0xf0u32.count_ones() as i32;
// CHECK-NEXT:     total += 0xffu64.count_ones() as i32;
// CHECK-NEXT:     total += 0xff00u64.count_ones() as i32;
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_6:__t[0-9]+]] = 7u32;
// CHECK-NEXT:         ([[T_6]].count_ones() & 1) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_7:__t[0-9]+]] = 15u64;
// CHECK-NEXT:         ([[T_7]].count_ones() & 1) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total += {
// CHECK-NEXT:         let [[T_8:__t[0-9]+]] = 31u64;
// CHECK-NEXT:         ([[T_8]].count_ones() & 1) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_builtin_reordering() -> u64 {
// CHECK-NEXT:     let mut total: u64 = 0;
// CHECK-NEXT:     total = total
// CHECK-NEXT:         .wrapping_add(unsafe { __slate_intrinsic_1a0c079c71348b00(0x1234u16) as u64 });
// CHECK-NEXT:     total = total
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             unsafe { __slate_intrinsic_e94e9cf815168b51(0x01020304u32) as u64 },
// CHECK-NEXT:         );
// CHECK-NEXT:     total = total
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             unsafe { __slate_intrinsic_5c27152fac4a123f(0x0102030405060708u64) },
// CHECK-NEXT:         );
// CHECK-NEXT:     total = total.wrapping_add(u8::reverse_bits(0x12u8) as u64);
// CHECK-NEXT:     total = total.wrapping_add(u16::reverse_bits(0x1234u16) as u64);
// CHECK-NEXT:     total = total.wrapping_add(u32::reverse_bits(0x12345678u32) as u64);
// CHECK-NEXT:     total = total.wrapping_add(u64::reverse_bits(0x0123456789abcdefu64));
// CHECK-NEXT:     total = total.wrapping_add(0x12345678u32.rotate_left(8u32) as u64);
// CHECK-NEXT:     total = total.wrapping_add(0x12345678u32.rotate_right(8u32) as u64);
// CHECK-NEXT:     total = total
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             ({
// CHECK-NEXT:                 let [[T_0]] = 0u32;
// CHECK-NEXT:                 if [[T_0]] == 0 { 77i32 } else { [[T_0]].leading_zeros() as i32 }
// CHECK-NEXT:             }) as u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     total = total
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             ({
// CHECK-NEXT:                 let [[T_1]] = 0u32;
// CHECK-NEXT:                 if [[T_1]] == 0 { 79i32 } else { [[T_1]].trailing_zeros() as i32 }
// CHECK-NEXT:             }) as u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_builtin_overflow() -> i32 {
// CHECK-NEXT:     let mut signed_result: i32 = 0;
// CHECK-NEXT:     let mut unsigned_result: u32 = 0;
// CHECK-NEXT:     let mut long_result: i64 = 0;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     total += (!{
// CHECK-NEXT:         let [[T_0]]: i128 = (20 as i128) + (22 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(signed_result) = [[T_0]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i32) as i128) != [[T_0]]
// CHECK-NEXT:     } && signed_result == 42) as i32;
// CHECK-NEXT:     total += ({
// CHECK-NEXT:         let [[T_1]]: i128 = ((slate_support::INT_MAX as i32) as i128) + 1;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(signed_result) = [[T_1]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_1]] as i32) as i128) != [[T_1]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     total += (!{
// CHECK-NEXT:         let [[T_2]]: i128 = (50 as i128) - (8 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_result) = [[T_2]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_2]] as u32) as i128) != [[T_2]]
// CHECK-NEXT:     } && unsigned_result == 42) as i32;
// CHECK-NEXT:     total += ({
// CHECK-NEXT:         let [[T_3]]: i128 = (0 as i128) - (1 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_result) = [[T_3]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_3]] as u32) as i128) != [[T_3]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     total += (!{
// CHECK-NEXT:         let [[T_4]]: i128 = (6 as i128) * (7 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(long_result) = [[T_4]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_4]] as i64) as i128) != [[T_4]]
// CHECK-NEXT:     } && long_result == 42) as i32;
// CHECK-NEXT:     total += ({
// CHECK-NEXT:         let [[T_5]]: i128 = (9223372036854775807 as i128) * (2 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(long_result) = [[T_5]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_5]] as i64) as i128) != [[T_5]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     total += (!{
// CHECK-NEXT:         let [[T_6]]: i128 = (17 as i128) + (25 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(signed_result) = [[T_6]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_6]] as i32) as i128) != [[T_6]]
// CHECK-NEXT:     } && signed_result == 42) as i32;
// CHECK-NEXT:     total += (!{
// CHECK-NEXT:         let [[T_7]]: i128 = (19 as i128) + (23 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_result) = [[T_7]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_7]] as u32) as i128) != [[T_7]]
// CHECK-NEXT:     } && unsigned_result == 42) as i32;
// CHECK-NEXT:     total += ({
// CHECK-NEXT:         let [[T_8]]: i128 = (9223372036854775807 as i128) + (1 as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(long_result) = [[T_8]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_8]] as i64) as i128) != [[T_8]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn gnu_builtin_floating() -> i32 {
// CHECK-NEXT:     let value: num_complex::Complex<f64> = num_complex::Complex {
// CHECK-NEXT:         re: 3.0f64,
// CHECK-NEXT:         im: 4.0f64,
// CHECK-NEXT:     };
// CHECK-NEXT:     let conjugate: num_complex::Complex<f64> = value.conj();
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     total += (-5i32).wrapping_abs();
// CHECK-NEXT:     total += (-7i64).wrapping_abs() as i32;
// CHECK-NEXT:     total += (-11i64).wrapping_abs() as i32;
// CHECK-NEXT:     total += unsafe { __slate_intrinsic_999a0f45e9537850(-13.0f64) as i32 };
// CHECK-NEXT:     total += unsafe { __slate_intrinsic_1a7588489948374(-17.0f32) as i32 };
// CHECK-NEXT:     total += __slate_f80_to_i32(
// CHECK-NEXT:         unsafe { __slate_f80_abs(LongDouble([0, 0, 0, 0, 0, 0, 0, 152, 3, 192])) },
// CHECK-NEXT:     );
// CHECK-NEXT:     total += f64::INFINITY.is_infinite() as i32;
// CHECK-NEXT:     total += f32::INFINITY.is_infinite() as i32;
// CHECK-NEXT:     total += __slate_f80_is_fp_class(
// CHECK-NEXT:         LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 255, 127]),
// CHECK-NEXT:         516,
// CHECK-NEXT:     ) as i32;
// CHECK-NEXT:     total += f64::from_bits(0x7ff8000000000000).is_nan() as i32;
// CHECK-NEXT:     total += f32::from_bits(0x7fc00000).is_nan() as i32;
// CHECK-NEXT:     total += __slate_f80_is_fp_class(LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 127]), 3)
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     total += 23.0f64.is_finite() as i32;
// CHECK-NEXT:     total += 29.0f64.is_normal() as i32;
// CHECK-NEXT:     total += (-31.0f64).is_sign_negative() as i32;
// CHECK-NEXT:     total += ((if 0.0f64.is_nan() {
// CHECK-NEXT:         0i32
// CHECK-NEXT:     } else if 0.0f64.is_infinite() {
// CHECK-NEXT:         1i32
// CHECK-NEXT:     } else if 0.0f64.is_normal() {
// CHECK-NEXT:         4i32
// CHECK-NEXT:     } else if 0.0f64.is_subnormal() {
// CHECK-NEXT:         3i32
// CHECK-NEXT:     } else {
// CHECK-NEXT:         2i32
// CHECK-NEXT:     }) == 2i32) as i32;
// CHECK-NEXT:     total += (37.0f64 > 31.0f64) as i32;
// CHECK-NEXT:     total += (37.0f64 >= 37.0f64) as i32;
// CHECK-NEXT:     total += (31.0f64 < 37.0f64) as i32;
// CHECK-NEXT:     total += (37.0f64 <= 37.0f64) as i32;
// CHECK-NEXT:     total += ((31.0f64 < 37.0f64) as i32) | ((31.0f64 > 37.0f64) as i32);
// CHECK-NEXT:     total += ((31.0f64.is_nan() as i32) | (37.0f64.is_nan() as i32) == 0) as i32;
// CHECK-NEXT:     total += value.re as i32;
// CHECK-NEXT:     total += value.im as i32;
// CHECK-NEXT:     total += conjugate.re as i32;
// CHECK-NEXT:     total += -conjugate.im as i32;
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %llu %d %d\n".as_ptr(),
// CHECK-NEXT:             gnu_builtin_bits(),
// CHECK-NEXT:             gnu_builtin_reordering(),
// CHECK-NEXT:             gnu_builtin_overflow(),
// CHECK-NEXT:             gnu_builtin_floating(),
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
