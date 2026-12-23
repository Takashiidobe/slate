#include <stdio.h>
#include <string.h>

#define SHOW(type, ...) \
  do { \
    struct { char c; type t; } placed; \
    type value; \
    memset(&value, 0, sizeof value); \
    __VA_ARGS__ \
    printf(#type " %d %d %d:", (int)sizeof(type), (int)_Alignof(type), \
           (int)((char *)&placed.t - (char *)&placed)); \
    for (unsigned i = 0; i < sizeof value; i++) \
      printf(" %02x", ((unsigned char *)&value)[i]); \
    printf("\n"); \
  } while (0)

#define MS __attribute__((ms_struct))

typedef union MS { long long a; } wide_union;
typedef union MS { unsigned a : 20; unsigned b : 9; long long c; long d[2]; } mixed_union;
typedef union MS { int a : 9; int : 0; signed b : 7; } bit_union;
typedef union MS { unsigned char a : 7; long b : 20; long c : 31; } narrow_bits;
typedef union MS { char : 0; short a : 15; } leading_zero;
typedef struct MS { long long a[0]; int b; } empty_array;
typedef struct MS { char a : 3; char : 0; long long b : 40; short c; } runs;
typedef struct MS { int a; long long b : 7; } trailing_bits;
typedef struct MS __attribute__((packed)) { short a : 4; long b; int c : 17; long long : 0; } packed_bits;
typedef struct MS { char a; wide_union b; } nested_ms;
typedef struct { char a; wide_union b; trailing_bits c; } nested_plain;
typedef struct MS { char a; union { long long b; long c[3]; } d; double e; } blocks;
typedef struct MS { long double a; } extended;
typedef struct MS { long long a; long double b; unsigned c : 20; unsigned char d : 8; } extended_bits;
typedef union MS { long double a[0]; char b; } extended_empty;

int main(void) {
  SHOW(wide_union, value.a = 12345678901ll;);
  SHOW(mixed_union, value.a = 500000;);
  SHOW(mixed_union, value.d[1] = 7;);
  SHOW(bit_union, value.a = 200;);
  SHOW(narrow_bits, value.c = 100000;);
  SHOW(leading_zero, value.a = 3000;);
  SHOW(empty_array, value.b = 9;);
  SHOW(runs, value.a = 2; value.b = 98765432; value.c = 8;);
  SHOW(trailing_bits, value.a = 4; value.b = 33;);
  SHOW(packed_bits, value.a = 5; value.b = 6; value.c = 1234;);
  SHOW(nested_ms, value.a = 1; value.b.a = 2;);
  SHOW(nested_plain, value.a = 1; value.b.a = 2; value.c.a = 3; value.c.b = 4;);
  SHOW(blocks, value.a = 1; value.d.c[2] = 2; value.e = 0.5;);
  SHOW(extended, memcpy(&value.a, &(long double){1.5L}, 10););
  SHOW(extended_bits, value.a = 1; memcpy(&value.b, &(long double){2.5L}, 10); value.c = 70000; value.d = 200;);
  SHOW(extended_empty, value.b = 4;);
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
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
// CHECK-NEXT: #[repr(C, align(4))]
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_19 {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_19 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_20 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits3U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits3U1,
// CHECK-NEXT:     c: i64,
// CHECK-NEXT:     d: [i32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_20 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_21 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits5U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_22 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits7U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits7U1,
// CHECK-NEXT:     __slate_bits_2: __slate_bits::__SlateBits7U2,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_23 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits9U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_24 {
// CHECK-NEXT:     a: [i64; 0],
// CHECK-NEXT:     b: i32,
// CHECK-NEXT:     __slate_pad_2: [u8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_24 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: [0i64; 0],
// CHECK-NEXT:         b: 0i32,
// CHECK-NEXT:         __slate_pad_2: [0u8; 4],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_25 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits13U0,
// CHECK-NEXT:     __slate_pad_1: [u8; 7],
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits13U1,
// CHECK-NEXT:     c: i16,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_26 {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     __slate_pad_1: [u8; 4],
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits15U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_27 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits17U0,
// CHECK-NEXT:     b: core::mem::MaybeUninit<[u8; 4]>,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits17U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_28 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     __slate_pad_1: [u8; 7],
// CHECK-NEXT:     b: __SlateRecord_ms_struct_layout_c_19,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_28 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i8,
// CHECK-NEXT:         __slate_pad_1: [0u8; 7],
// CHECK-NEXT:         b: __SlateRecord_ms_struct_layout_c_19::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_29 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     b: __SlateRecord_ms_struct_layout_c_19,
// CHECK-NEXT:     c: __SlateRecord_ms_struct_layout_c_26,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_30 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     d: __SlateRecord_ms_struct_layout_c_30_2,
// CHECK-NEXT:     e: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_30 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i8,
// CHECK-NEXT:         d: __SlateRecord_ms_struct_layout_c_30_2::ZERO,
// CHECK-NEXT:         e: 0 as f64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_30_2 {
// CHECK-NEXT:     b: i64,
// CHECK-NEXT:     c: [i32; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_30_2 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: [0i32; 3],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_31 {
// CHECK-NEXT:     a: LongDouble,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_32 {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT:     b: LongDouble,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits28U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits28U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_c_33 {
// CHECK-NEXT:     a: [LongDouble; 0],
// CHECK-NEXT:     b: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_36 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_19,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_36 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_19::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_37 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_20,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_37 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_20::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_38 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_20,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_38 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_20::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_39 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_21,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_40 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_22,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_41 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_23,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_42 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_24,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_42 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_24::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_43 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_25,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_44 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_26,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_45 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_27,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_46 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_28,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_46 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_28::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_47 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_29,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_48 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_30,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_c_48 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_c_30::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_49 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_31,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_50 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_c_51 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_c_33,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits3U0 {
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub a: u32,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits3U1 {
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub b: u32,
// CHECK-NEXT:         #[bits(23, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub a: i32,
// CHECK-NEXT:         #[bits(23, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U1 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub b: i32,
// CHECK-NEXT:         #[bits(25, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U0 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub a: u8,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U1 {
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub b: i32,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U2 {
// CHECK-NEXT:         #[bits(31)]
// CHECK-NEXT:         pub c: i32,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits9U0 {
// CHECK-NEXT:         #[bits(15)]
// CHECK-NEXT:         pub a: i16,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits13U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub a: i8,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits13U1 {
// CHECK-NEXT:         #[bits(40)]
// CHECK-NEXT:         pub b: i64,
// CHECK-NEXT:         #[bits(24, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits15U0 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub b: i64,
// CHECK-NEXT:         #[bits(57, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u64,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits17U0 {
// CHECK-NEXT:         #[bits(4)]
// CHECK-NEXT:         pub a: i16,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits17U1 {
// CHECK-NEXT:         pub bytes: [u8; 4],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits28U0 {
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub c: u32,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits28U1 {
// CHECK-NEXT:         #[bits(8)]
// CHECK-NEXT:         pub d: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits17U1 {
// CHECK-NEXT:     const fn __get_c(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 17) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_c(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 17, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: LongDouble = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: LongDouble = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_36 = __SlateRecord_ms_struct_layout_c_36::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_19 = __SlateRecord_ms_struct_layout_c_19::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_19>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 12345678901;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "wide_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_19>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_19>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_19>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_37 = __SlateRecord_ms_struct_layout_c_37::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_20 = __SlateRecord_ms_struct_layout_c_20::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(500000u32) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "mixed_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_20>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_38 = __SlateRecord_ms_struct_layout_c_38::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_20 = __SlateRecord_ms_struct_layout_c_20::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         value.d[1] = 7;
// CHECK-NEXT:     }
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "mixed_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_20>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_20>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_39 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_21 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_21>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(200i32) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "bit_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_21>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_21>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_21>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_40 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_22 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_22>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_2.__set_c(100000i32) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "narrow_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_22>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_22>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_22>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_41 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_23 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_23>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(3000i16) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "leading_zero {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_23>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_23>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_23>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_42 = __SlateRecord_ms_struct_layout_c_42::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_24 = __SlateRecord_ms_struct_layout_c_24::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_24>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.b = 9;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "empty_array {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_24>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_24>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_24>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_43 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_25 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_25>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(2i8);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(98765432i64);
// CHECK-NEXT:     value.c = 8;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "runs {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_25>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_25>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_25>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_44 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_26 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_26>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 4;
// CHECK-NEXT:     value.__slate_bits_0.__set_b(33i64);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "trailing_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_26>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_26>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_26>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_45 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_27 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_27>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(5i16);
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(value.b) as *mut i32).write_unaligned(6i32) };
// CHECK-NEXT:     value.__slate_bits_1.__set_c(1234i32);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "packed_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_27>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_27>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_27>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_46 = __SlateRecord_ms_struct_layout_c_46::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_28 = __SlateRecord_ms_struct_layout_c_28::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_28>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     value.b.a = 2;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "nested_ms {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_28>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_28>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_28>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_47 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_29 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_29>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     value.b.a = 2;
// CHECK-NEXT:     value.c.a = 3;
// CHECK-NEXT:     value.c.__slate_bits_0.__set_b(4i64);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "nested_plain {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_29>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_29>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_29>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_48 = __SlateRecord_ms_struct_layout_c_48::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_30 = __SlateRecord_ms_struct_layout_c_30::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_30>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         value.d.c[2] = 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     value.e = 0.5f64;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "blocks {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_30>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_30>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_30>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_49 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_31 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_31>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 63]);
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             }) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(value.a) as *mut u8,
// CHECK-NEXT:             10 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "extended {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_31>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_31>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_31>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_50 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_32>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = LongDouble([0, 0, 0, 0, 0, 0, 0, 160, 0, 64]);
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             }) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(value.b) as *mut u8,
// CHECK-NEXT:             10 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_c(70000u32);
// CHECK-NEXT:     value.__slate_bits_1.__set_d(200u8);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "extended_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_32>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_32>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_32>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_c_51 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_c_33 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_c_33>() as u32) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.b = 4;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "extended_empty {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_c_33>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_c_33>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i32) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0..core::mem::size_of::<__SlateRecord_ms_struct_layout_c_33>() as u32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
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
