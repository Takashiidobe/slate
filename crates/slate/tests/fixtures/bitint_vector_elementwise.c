typedef _BitInt(8) lanes8 __attribute__((ext_vector_type(4)));
typedef _BitInt(32) lanes32 __attribute__((ext_vector_type(4)));
typedef unsigned _BitInt(64) ulanes64 __attribute__((ext_vector_type(2)));

static lanes8 add_lanes8(lanes8 left, lanes8 right) {
  return left + right;
}

static lanes32 abs_lanes(lanes32 value) {
  return __builtin_elementwise_abs(value);
}

static lanes32 max_lanes(lanes32 left, lanes32 right) {
  return __builtin_elementwise_max(left, right);
}

static ulanes64 min_lanes(ulanes64 left, ulanes64 right) {
  return __builtin_elementwise_min(left, right);
}

int main(void) {
  lanes8 bytes = {127, -128, 1, -1};
  lanes8 sum = add_lanes8(bytes, bytes);
  if (sum[0] != -2 || sum[1] != 0 || sum[2] != 2 || sum[3] != -2)
    return 1;
  lanes32 values = {-1, 2, -2147483647 - 1, 5};
  lanes32 absolute = abs_lanes(values);
  if (absolute[0] != 1 || absolute[1] != 2 ||
      absolute[2] != -2147483647 - 1 || absolute[3] != 5)
    return 2;
  lanes32 others = {0, 3, 1, -7};
  lanes32 larger = max_lanes(values, others);
  if (larger[0] != 0 || larger[1] != 3 || larger[2] != 1 || larger[3] != 5)
    return 3;
  ulanes64 high = {1, (unsigned _BitInt(64))0xffffffffffffffffull};
  ulanes64 low = {2, 3};
  ulanes64 smaller = min_lanes(high, low);
  if (smaller[0] != 1 || smaller[1] != 3)
    return 4;
  return (int)sizeof(lanes8) + (int)sizeof(lanes32) - 20;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.smax.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_5c586c009dd3a02a(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.umin.v2i64"]
// CHECK-NEXT:     fn __slate_intrinsic_fd7956f326c958f5(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u64, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<u64, 2>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_lanes8(
// CHECK-NEXT:     left: core::simd::Simd<i8, 4>,
// CHECK-NEXT:     right: core::simd::Simd<i8, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i8, 4> {
// CHECK-NEXT:     return left + right;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn abs_lanes(value: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return core::simd::Simd::from_array(
// CHECK-NEXT:         value.to_array().map(|__lane| __lane.wrapping_abs()),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn max_lanes(
// CHECK-NEXT:     left: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_5c586c009dd3a02a(left, right) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn min_lanes(
// CHECK-NEXT:     left: core::simd::Simd<u64, 2>,
// CHECK-NEXT:     right: core::simd::Simd<u64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<u64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_fd7956f326c958f5(left, right) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let bytes: core::simd::Simd<i8, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [127i8, -128i8, 1i8, -1i8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let sum: core::simd::Simd<i8, 4> = add_lanes8(bytes, bytes);
// CHECK-NEXT:     if (sum[0] as i32) != -2 || (sum[1] as i32) != 0 || (sum[2] as i32) != 2
// CHECK-NEXT:         || (sum[3] as i32) != -2 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let values: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [-1i32, 2i32, (-2147483647i32 - 1i32) as i32, 5i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let absolute: core::simd::Simd<i32, 4> = abs_lanes(values);
// CHECK-NEXT:     if (absolute[0] as i32) != 1 || (absolute[1] as i32) != 2
// CHECK-NEXT:         || (absolute[2] as i32) != -2147483647 - 1 || (absolute[3] as i32) != 5 {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     let others: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0i32, 3i32, 1i32, -7i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let larger: core::simd::Simd<i32, 4> = max_lanes(values, others);
// CHECK-NEXT:     if (larger[0] as i32) != 0 || (larger[1] as i32) != 3 || (larger[2] as i32) != 1
// CHECK-NEXT:         || (larger[3] as i32) != 5 {
// CHECK-NEXT:         return 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     let high: core::simd::Simd<u64, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1u64, 0xffffffffffffffffu64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let low: core::simd::Simd<u64, 2> = core::simd::Simd::from_array([2u64, 3u64]);
// CHECK-NEXT:     let smaller: core::simd::Simd<u64, 2> = min_lanes(high, low);
// CHECK-NEXT:     if smaller[0] != 1 || smaller[1] != 3 {
// CHECK-NEXT:         return 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     (4u64 as i32) + (16u64 as i32) - 20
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
