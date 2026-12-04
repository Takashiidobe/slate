static int signal32(float value) {
  return __builtin_issignaling(value);
}

static int signal64(double value) {
  return __builtin_issignaling(value);
}

int main(void) {
  return !signal32(__builtin_nansf("")) || signal32(__builtin_nanf("")) ||
         signal32(__builtin_inff()) || !signal64(__builtin_nans("")) ||
         signal64(__builtin_nan("")) || signal64(__builtin_inf());
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn signal32(value: f32) -> i32 {
// CHECK-NEXT:     ((value.to_bits() & 0x7fffffff).wrapping_sub(0x7f800001) < 0x3fffff) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn signal64(value: f64) -> i32 {
// CHECK-NEXT:     ((value.to_bits() & 0x7fffffffffffffff).wrapping_sub(0x7ff0000000000001)
// CHECK-NEXT:         < 0x7ffffffffffff) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: bool = signal32(f32::from_bits(0x7fa00000)) == 0
// CHECK-NEXT:         || signal32(f32::from_bits(0x7fc00000)) != 0;
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: bool = [[V_0]] || signal32(f32::INFINITY) != 0;
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: bool = [[V_1]] || signal64(f64::from_bits(0x7ff4000000000000)) == 0;
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: bool = [[V_2]] || signal64(f64::from_bits(0x7ff8000000000000)) != 0;
// CHECK-NEXT:     ([[V_3]] || signal64(f64::INFINITY) != 0) as i32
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
