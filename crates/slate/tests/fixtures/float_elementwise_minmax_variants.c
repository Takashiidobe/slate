static float minimum(float a, float b) {
  return __builtin_elementwise_minimum(a, b);
}

static float maximum(float a, float b) {
  return __builtin_elementwise_maximum(a, b);
}

static float minimum_number(float a, float b) {
  return __builtin_elementwise_minimumnum(a, b);
}

static float maximum_number(float a, float b) {
  return __builtin_elementwise_maximumnum(a, b);
}

int main(void) {
  float nan = __builtin_nanf("");
  int bad_min = !__builtin_isnan(minimum(nan, 2.0f)) ||
                !__builtin_signbit(minimum(0.0f, -0.0f));
  int bad_max = !__builtin_isnan(maximum(2.0f, nan)) ||
                __builtin_signbit(maximum(-0.0f, 0.0f));
  int bad_minnum = minimum_number(nan, 2.0f) != 2.0f ||
                   !__builtin_signbit(minimum_number(0.0f, -0.0f));
  int bad_maxnum = maximum_number(2.0f, nan) != 2.0f ||
                   __builtin_signbit(maximum_number(-0.0f, 0.0f));
  return bad_min + 2 * bad_max + 4 * bad_minnum + 8 * bad_maxnum;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.minimumnum.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_28c5130ce053a76b([[ARG_0:arg[0-9]+]]: f32, [[ARG_1:arg[0-9]+]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.maximum.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_946fffe9a80dff0d([[ARG_0]]: f32, [[ARG_1]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.maximumnum.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_d5bbcaec2603acaa([[ARG_0]]: f32, [[ARG_1]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.minimum.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_e4bc18d584304707([[ARG_0]]: f32, [[ARG_1]]: f32) -> f32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn minimum(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_e4bc18d584304707(a, b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maximum(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_946fffe9a80dff0d(a, b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn minimum_number(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_28c5130ce053a76b(a, b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maximum_number(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_d5bbcaec2603acaa(a, b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let nan: f32 = f32::from_bits(0x7fc00000);
// CHECK-NEXT:     let bad_min: i32 = (!minimum(nan, 2.0f32).is_nan()
// CHECK-NEXT:         || !minimum(0.0f32, -0.0f32).is_sign_negative()) as i32;
// CHECK-NEXT:     let bad_max: i32 = (!maximum(2.0f32, nan).is_nan()
// CHECK-NEXT:         || maximum(-0.0f32, 0.0f32).is_sign_negative()) as i32;
// CHECK-NEXT:     let bad_minnum: i32 = (minimum_number(nan, 2.0f32) != 2.0f32
// CHECK-NEXT:         || !minimum_number(0.0f32, -0.0f32).is_sign_negative()) as i32;
// CHECK-NEXT:     let bad_maxnum: i32 = (maximum_number(2.0f32, nan) != 2.0f32
// CHECK-NEXT:         || maximum_number(-0.0f32, 0.0f32).is_sign_negative()) as i32;
// CHECK-NEXT:     bad_min + 2 * bad_max + 4 * bad_minnum + 8 * bad_maxnum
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
