typedef unsigned v4u __attribute__((vector_size(16)));

static v4u leading(v4u value, v4u fallback) {
  return __builtin_elementwise_clzg(value, fallback);
}

static v4u trailing(v4u value, v4u fallback) {
  return __builtin_elementwise_ctzg(value, fallback);
}

int main(void) {
  v4u values = {0, 1, 0x80000000U, 0};
  v4u fallback = {11, 22, 33, 44};
  v4u left = leading(values, fallback);
  v4u right = trailing(values, fallback);
  int bad_left = left[0] != 11 || left[1] != 31 || left[2] != 0 || left[3] != 44;
  int bad_right = right[0] != 11 || right[1] != 0 || right[2] != 31 || right[3] != 44;
  return bad_left + 2 * bad_right;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn leading(
// CHECK-NEXT:     value: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     fallback: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::cmp::SimdPartialEq::simd_eq(value, core::simd::Simd::splat(0u32)),
// CHECK-NEXT:         fallback,
// CHECK-NEXT:         core::simd::num::SimdUint::leading_zeros(value),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn trailing(
// CHECK-NEXT:     value: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     fallback: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::cmp::SimdPartialEq::simd_eq(value, core::simd::Simd::splat(0u32)),
// CHECK-NEXT:         fallback,
// CHECK-NEXT:         core::simd::num::SimdUint::trailing_zeros(value),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let values: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0u32, 1u32, 0x80000000u32, 0u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fallback: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [11u32, 22u32, 33u32, 44u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let left: core::simd::Simd<u32, 4> = leading(values, fallback);
// CHECK-NEXT:     let right: core::simd::Simd<u32, 4> = trailing(values, fallback);
// CHECK-NEXT:     let bad_left: i32 = (left[0] != 11 || left[1] != 31 || left[2] != 0 || left[3] != 44)
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     let bad_right: i32 = (right[0] != 11 || right[1] != 0 || right[2] != 31
// CHECK-NEXT:         || right[3] != 44) as i32;
// CHECK-NEXT:     bad_left + 2 * bad_right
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
