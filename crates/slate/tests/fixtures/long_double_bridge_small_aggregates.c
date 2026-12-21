#include <stdio.h>

struct mixed {
  float x, y;
  int z;
};

struct int_sse {
  int a;
  float b, c;
};

struct sse_only {
  float x;
};

struct sse_pair {
  float x, y;
};

struct sse_double {
  double x;
  float y;
};

struct dbl_int {
  double d;
  int i;
};

struct int_only {
  int a;
  char b;
};

struct one_byte {
  char c;
};

struct merged {
  int a;
  float b;
};

union dbl_pair {
  double d;
  float f[2];
};

struct mixed use_mixed(struct mixed m, long double ld) {
  struct mixed r = {m.x + (float)ld, m.y * 2.0f, m.z + (int)ld};
  return r;
}

struct int_sse use_int_sse(struct int_sse s, long double ld) {
  struct int_sse r = {s.a + (int)ld, s.b + 0.5f, s.c - (float)ld};
  return r;
}

struct sse_only use_sse_only(struct sse_only s, long double ld) {
  struct sse_only r = {s.x + (float)ld};
  return r;
}

struct sse_pair use_sse_pair(struct sse_pair s, long double ld) {
  struct sse_pair r = {s.x + (float)ld, s.y - (float)ld};
  return r;
}

struct sse_double use_sse_double(struct sse_double s, long double ld) {
  struct sse_double r = {s.x + (double)ld, s.y + 1.5f};
  return r;
}

struct dbl_int use_dbl_int(struct dbl_int s, long double ld) {
  struct dbl_int r = {s.d + (double)ld, s.i + 10};
  return r;
}

struct int_only use_int_only(struct int_only s, long double ld) {
  struct int_only r = {s.a + (int)ld, (char)(s.b + 1)};
  return r;
}

struct one_byte use_one_byte(struct one_byte s, long double ld) {
  struct one_byte r = {(char)(s.c + (int)ld)};
  return r;
}

struct merged use_merged(struct merged s, long double ld) {
  struct merged r = {s.a + (int)ld, s.b + 0.25f};
  return r;
}

union dbl_pair use_union(union dbl_pair u, long double ld) {
  union dbl_pair r;
  r.d = u.d + (double)ld;
  return r;
}

int main(void) {
  struct mixed (*volatile p_mixed)(struct mixed, long double) = use_mixed;
  struct int_sse (*volatile p_int_sse)(struct int_sse, long double) = use_int_sse;
  struct sse_only (*volatile p_sse_only)(struct sse_only, long double) = use_sse_only;
  struct sse_pair (*volatile p_sse_pair)(struct sse_pair, long double) = use_sse_pair;
  struct sse_double (*volatile p_sse_double)(struct sse_double, long double) = use_sse_double;
  struct dbl_int (*volatile p_dbl_int)(struct dbl_int, long double) = use_dbl_int;
  struct int_only (*volatile p_int_only)(struct int_only, long double) = use_int_only;
  struct one_byte (*volatile p_one_byte)(struct one_byte, long double) = use_one_byte;
  struct merged (*volatile p_merged)(struct merged, long double) = use_merged;
  union dbl_pair (*volatile p_union)(union dbl_pair, long double) = use_union;

  struct mixed m = p_mixed((struct mixed){1.5f, 2.25f, 3}, 4.0L);
  struct int_sse is = p_int_sse((struct int_sse){5, 1.5f, 9.0f}, 2.0L);
  struct sse_only so = p_sse_only((struct sse_only){3.25f}, 1.5L);
  struct sse_pair sp = p_sse_pair((struct sse_pair){7.0f, 8.5f}, 1.0L);
  struct sse_double sd = p_sse_double((struct sse_double){1.25, 2.5f}, 3.0L);
  struct dbl_int di = p_dbl_int((struct dbl_int){4.5, 6}, 2.0L);
  struct int_only io = p_int_only((struct int_only){10, 'A'}, 3.0L);
  struct one_byte ob = p_one_byte((struct one_byte){'a'}, 2.0L);
  struct merged mg = p_merged((struct merged){7, 1.5f}, 3.0L);
  union dbl_pair u;
  u.d = 12.5;
  union dbl_pair ur = p_union(u, 3.5L);

  printf("%.2f %.2f %d\n", m.x, m.y, m.z);
  printf("%d %.2f %.2f\n", is.a, is.b, is.c);
  printf("%.2f\n", so.x);
  printf("%.2f %.2f\n", sp.x, sp.y);
  printf("%.2f %.2f\n", sd.x, sd.y);
  printf("%.2f %d\n", di.d, di.i);
  printf("%d %c\n", io.a, io.b);
  printf("%c\n", ob.c);
  printf("%d %.2f\n", mg.a, mg.b);
  printf("%.2f\n", ur.d);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_dbl_int();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_int_only();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_int_sse();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_merged();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_mixed();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_one_byte();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_sse_double();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_sse_only();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_sse_pair();
// CHECK-NEXT:     fn __slate_ldfp_long_double_bridge_small_aggregates_use_union();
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
// CHECK-NEXT:     fn __slate_icall__rcda8_cda8_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: dbl_pair,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> dbl_pair;
// CHECK-NEXT:     fn __slate_icall__rcdfa8_cdfa8_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: sse_double,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> sse_double;
// CHECK-NEXT:     fn __slate_icall__rcdi8a8_cdi8a8_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: dbl_int,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> dbl_int;
// CHECK-NEXT:     fn __slate_icall__rcfa4_cfa4_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: sse_only,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> sse_only;
// CHECK-NEXT:     fn __slate_icall__rci1a1_ci1a1_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: one_byte,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> one_byte;
// CHECK-NEXT:     fn __slate_icall__rci8a4_ci8a4_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: int_only,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> int_only;
// CHECK-NEXT:     #[link_name = "__slate_icall__rci8a4_ci8a4_f80"]
// CHECK-NEXT:     fn __slate_icall__rci8a4_ci8a4_f80__1(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: merged,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> merged;
// CHECK-NEXT:     fn __slate_icall__rci8fa4_ci8fa4_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: int_sse,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> int_sse;
// CHECK-NEXT:     fn __slate_icall__rcpa4_cpa4_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: sse_pair,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> sse_pair;
// CHECK-NEXT:     fn __slate_icall__rcpi4a4_cpi4a4_f80(
// CHECK-NEXT:         _0: *const (),
// CHECK-NEXT:         _1: mixed,
// CHECK-NEXT:         _2: LongDouble,
// CHECK-NEXT:     ) -> mixed;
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed {
// CHECK-NEXT:     x: f32,
// CHECK-NEXT:     y: f32,
// CHECK-NEXT:     z: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int_sse {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: f32,
// CHECK-NEXT:     c: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct sse_only {
// CHECK-NEXT:     x: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct sse_pair {
// CHECK-NEXT:     x: f32,
// CHECK-NEXT:     y: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct sse_double {
// CHECK-NEXT:     x: f64,
// CHECK-NEXT:     y: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct dbl_int {
// CHECK-NEXT:     d: f64,
// CHECK-NEXT:     i: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int_only {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct one_byte {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct merged {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union dbl_pair {
// CHECK-NEXT:     d: f64,
// CHECK-NEXT:     f: [f32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl dbl_pair {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         d: 0 as f64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_mixed__rcpi4a4_cpi4a4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_mixed")]
// CHECK-NEXT: extern "C-unwind" fn use_mixed(m: mixed, ld: LongDouble) -> mixed {
// CHECK-NEXT:     let r: mixed = mixed {
// CHECK-NEXT:         x: m.x + __slate_f80_to_f32(ld),
// CHECK-NEXT:         y: m.y * 2.0f32,
// CHECK-NEXT:         z: m.z + __slate_f80_to_i32(ld),
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_int_sse__rci8fa4_ci8fa4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_int_sse")]
// CHECK-NEXT: extern "C-unwind" fn use_int_sse(s: int_sse, ld: LongDouble) -> int_sse {
// CHECK-NEXT:     let r: int_sse = int_sse {
// CHECK-NEXT:         a: s.a + __slate_f80_to_i32(ld),
// CHECK-NEXT:         b: s.b + 0.5f32,
// CHECK-NEXT:         c: s.c - __slate_f80_to_f32(ld),
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_sse_only__rcfa4_cfa4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_sse_only")]
// CHECK-NEXT: extern "C-unwind" fn use_sse_only(s: sse_only, ld: LongDouble) -> sse_only {
// CHECK-NEXT:     let r: sse_only = sse_only {
// CHECK-NEXT:         x: s.x + __slate_f80_to_f32(ld),
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_sse_pair__rcpa4_cpa4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_sse_pair")]
// CHECK-NEXT: extern "C-unwind" fn use_sse_pair(s: sse_pair, ld: LongDouble) -> sse_pair {
// CHECK-NEXT:     let r: sse_pair = sse_pair {
// CHECK-NEXT:         x: s.x + __slate_f80_to_f32(ld),
// CHECK-NEXT:         y: s.y - __slate_f80_to_f32(ld),
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_sse_double__rcdfa8_cdfa8_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_sse_double")]
// CHECK-NEXT: extern "C-unwind" fn use_sse_double(s: sse_double, ld: LongDouble) -> sse_double {
// CHECK-NEXT:     let r: sse_double = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: sse_double = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].x = s.x + __slate_f80_to_f64(ld);
// CHECK-NEXT:         [[T_0]].y = s.y + 1.5f32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_dbl_int__rcdi8a8_cdi8a8_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_dbl_int")]
// CHECK-NEXT: extern "C-unwind" fn use_dbl_int(s: dbl_int, ld: LongDouble) -> dbl_int {
// CHECK-NEXT:     let r: dbl_int = {
// CHECK-NEXT:         let mut [[T_0]]: dbl_int = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].d = s.d + __slate_f80_to_f64(ld);
// CHECK-NEXT:         [[T_0]].i = s.i + 10;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_int_only__rci8a4_ci8a4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_int_only")]
// CHECK-NEXT: extern "C-unwind" fn use_int_only(s: int_only, ld: LongDouble) -> int_only {
// CHECK-NEXT:     let r: int_only = {
// CHECK-NEXT:         let mut [[T_0]]: int_only = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].a = s.a + __slate_f80_to_i32(ld);
// CHECK-NEXT:         [[T_0]].b = ((s.b as i32) + 1) as i8;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_one_byte__rci1a1_ci1a1_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_one_byte")]
// CHECK-NEXT: extern "C-unwind" fn use_one_byte(s: one_byte, ld: LongDouble) -> one_byte {
// CHECK-NEXT:     let r: one_byte = one_byte {
// CHECK-NEXT:         c: ((s.c as i32) + __slate_f80_to_i32(ld)) as i8,
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_merged__rci8a4_ci8a4_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_merged")]
// CHECK-NEXT: extern "C-unwind" fn use_merged(s: merged, ld: LongDouble) -> merged {
// CHECK-NEXT:     let r: merged = merged {
// CHECK-NEXT:         a: s.a + __slate_f80_to_i32(ld),
// CHECK-NEXT:         b: s.b + 0.25f32,
// CHECK-NEXT:     };
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld____slate_ldfp_long_double_bridge_small_aggregates_use_union__rcda8_cda8_f80")]
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.use_union")]
// CHECK-NEXT: extern "C-unwind" fn use_union(u: dbl_pair, ld: LongDouble) -> dbl_pair {
// CHECK-NEXT:     let mut r: dbl_pair = dbl_pair::ZERO;
// CHECK-NEXT:     r.d = (unsafe { u.d }) + __slate_f80_to_f64(ld);
// CHECK-NEXT:     return r;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: mixed = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: int_sse = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: sse_only = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: sse_pair = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_4:__slate_compound_[0-9]+]]: sse_double = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_5:__slate_compound_[0-9]+]]: dbl_int = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_6:__slate_compound_[0-9]+]]: int_only = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_7:__slate_compound_[0-9]+]]: one_byte = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_8:__slate_compound_[0-9]+]]: merged = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let p_mixed: Option<unsafe extern "C-unwind" fn(mixed, LongDouble) -> mixed> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(mixed, LongDouble) -> mixed>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_mixed as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_int_sse: Option<unsafe extern "C-unwind" fn(int_sse, LongDouble) -> int_sse> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(int_sse, LongDouble) -> int_sse>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_int_sse as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_sse_only: Option<unsafe extern "C-unwind" fn(sse_only, LongDouble) -> sse_only> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(sse_only, LongDouble) -> sse_only>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_sse_only as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_sse_pair: Option<unsafe extern "C-unwind" fn(sse_pair, LongDouble) -> sse_pair> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(sse_pair, LongDouble) -> sse_pair>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_sse_pair as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_sse_double: Option<unsafe extern "C-unwind" fn(sse_double, LongDouble) -> sse_double> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(sse_double, LongDouble) -> sse_double>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_sse_double as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_dbl_int: Option<unsafe extern "C-unwind" fn(dbl_int, LongDouble) -> dbl_int> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(dbl_int, LongDouble) -> dbl_int>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_dbl_int as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_int_only: Option<unsafe extern "C-unwind" fn(int_only, LongDouble) -> int_only> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(int_only, LongDouble) -> int_only>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_int_only as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_one_byte: Option<unsafe extern "C-unwind" fn(one_byte, LongDouble) -> one_byte> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(one_byte, LongDouble) -> one_byte>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_one_byte as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_merged: Option<unsafe extern "C-unwind" fn(merged, LongDouble) -> merged> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(merged, LongDouble) -> merged>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_merged as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let p_union: Option<unsafe extern "C-unwind" fn(dbl_pair, LongDouble) -> dbl_pair> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(dbl_pair, LongDouble) -> dbl_pair>>(
// CHECK-NEXT:             __slate_ldfp_long_double_bridge_small_aggregates_use_union as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let m: mixed = unsafe {
// CHECK-NEXT:         __slate_icall__rcpi4a4_cpi4a4_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(mixed, LongDouble) -> mixed>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_mixed)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = mixed {
// CHECK-NEXT:                     x: 1.5f32,
// CHECK-NEXT:                     y: 2.25f32,
// CHECK-NEXT:                     z: 3,
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 1, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let is: int_sse = unsafe {
// CHECK-NEXT:         __slate_icall__rci8fa4_ci8fa4_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(int_sse, LongDouble) -> int_sse>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_int_sse)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = int_sse {
// CHECK-NEXT:                     a: 5,
// CHECK-NEXT:                     b: 1.5f32,
// CHECK-NEXT:                     c: 9.0f32,
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let so: sse_only = unsafe {
// CHECK-NEXT:         __slate_icall__rcfa4_cfa4_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(sse_only, LongDouble) -> sse_only>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_sse_only)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_2]] = sse_only { x: 3.25f32 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 63]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let sp: sse_pair = unsafe {
// CHECK-NEXT:         __slate_icall__rcpa4_cpa4_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(sse_pair, LongDouble) -> sse_pair>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_sse_pair)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_3]] = sse_pair { x: 7.0f32, y: 8.5f32 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 255, 63]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let sd: sse_double = unsafe {
// CHECK-NEXT:         __slate_icall__rcdfa8_cdfa8_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(sse_double, LongDouble) -> sse_double>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_sse_double)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_4]] = {
// CHECK-NEXT:                     let mut [[T_0]]: sse_double = core::mem::zeroed();
// CHECK-NEXT:                     [[T_0]].x = 1.25f64;
// CHECK-NEXT:                     [[T_0]].y = 2.5f32;
// CHECK-NEXT:                     [[T_0]]
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_4]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let di: dbl_int = unsafe {
// CHECK-NEXT:         __slate_icall__rcdi8a8_cdi8a8_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(dbl_int, LongDouble) -> dbl_int>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_dbl_int)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_5]] = {
// CHECK-NEXT:                     let mut [[T_1:__t[0-9]+]]: dbl_int = core::mem::zeroed();
// CHECK-NEXT:                     [[T_1]].d = 4.5f64;
// CHECK-NEXT:                     [[T_1]].i = 6i32;
// CHECK-NEXT:                     [[T_1]]
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_5]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let io: int_only = unsafe {
// CHECK-NEXT:         __slate_icall__rci8a4_ci8a4_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(int_only, LongDouble) -> int_only>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_int_only)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_6]] = {
// CHECK-NEXT:                     let mut [[T_2:__t[0-9]+]]: int_only = core::mem::zeroed();
// CHECK-NEXT:                     [[T_2]].a = 10i32;
// CHECK-NEXT:                     [[T_2]].b = b'A' as i8;
// CHECK-NEXT:                     [[T_2]]
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_6]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let ob: one_byte = unsafe {
// CHECK-NEXT:         __slate_icall__rci1a1_ci1a1_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(one_byte, LongDouble) -> one_byte>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_one_byte)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_7]] = one_byte { c: b'a' as i8 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_7]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mg: merged = unsafe {
// CHECK-NEXT:         __slate_icall__rci8a4_ci8a4_f80__1(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(merged, LongDouble) -> merged>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_merged)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_8]] = merged { a: 7, b: 1.5f32 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_8]])
// CHECK-NEXT:             },
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut u: dbl_pair = dbl_pair::ZERO;
// CHECK-NEXT:     u.d = 12.5f64;
// CHECK-NEXT:     let ur: dbl_pair = unsafe {
// CHECK-NEXT:         __slate_icall__rcda8_cda8_f80(
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(dbl_pair, LongDouble) -> dbl_pair>, *const ()>(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(p_union)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             u,
// CHECK-NEXT:             LongDouble([0, 0, 0, 0, 0, 0, 0, 224, 0, 64]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%.2f %.2f %d\n".as_ptr(), m.x as f64, m.y as f64, m.z)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %.2f %.2f\n".as_ptr(), is.a, is.b as f64, is.c as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f\n".as_ptr(), so.x as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f %.2f\n".as_ptr(), sp.x as f64, sp.y as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f %.2f\n".as_ptr(), sd.x, sd.y as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f %d\n".as_ptr(), di.d, di.i) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %c\n".as_ptr(), io.a, io.b as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%c\n".as_ptr(), ob.c as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %.2f\n".as_ptr(), mg.a, mg.b as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f\n".as_ptr(), ur.d) };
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
