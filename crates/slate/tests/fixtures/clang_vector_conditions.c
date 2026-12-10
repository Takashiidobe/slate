typedef int vec __attribute__((ext_vector_type(4)));

static vec choose(vec condition, vec left, vec right) {
  return condition ? left : right;
}

static vec both(vec left, vec right) {
  return left && right;
}

static vec either(vec left, vec right) {
  return left || right;
}

static vec invert(vec value) {
  return !value;
}

int main(void) {
  vec condition = {0, 1, -1, -2};
  vec left = {10, 11, 12, 13};
  vec right = {20, 0, 22, 0};
  vec selected = choose(condition, left, right);
  vec and_mask = both(condition, right);
  vec or_mask = either(condition, right);
  vec not_mask = invert(condition);
  int bad_choice = selected[0] != 20 || selected[1] != 0 ||
                   selected[2] != 12 || selected[3] != 13;
  int bad_and = and_mask[0] != 0 || and_mask[1] != 0 ||
                and_mask[2] != -1 || and_mask[3] != 0;
  int bad_or = or_mask[0] != -1 || or_mask[1] != -1 ||
               or_mask[2] != -1 || or_mask[3] != -1;
  int bad_not = not_mask[0] != -1 || not_mask[1] != 0 ||
                not_mask[2] != 0 || not_mask[3] != 0;
  return bad_choice + 2 * bad_and + 4 * bad_or + 8 * bad_not;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn choose(
// CHECK-NEXT:     condition: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     left: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return left
// CHECK-NEXT:         & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                 condition,
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd()
// CHECK-NEXT:         | right
// CHECK-NEXT:             & !<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                     condition,
// CHECK-NEXT:                     core::simd::Simd::splat(0i32),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn both(
// CHECK-NEXT:     left: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:             left,
// CHECK-NEXT:             core::simd::Simd::splat(0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd()
// CHECK-NEXT:         & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                 right,
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn either(
// CHECK-NEXT:     left: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:             left,
// CHECK-NEXT:             core::simd::Simd::splat(0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd()
// CHECK-NEXT:         | <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                 right,
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn invert(value: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:             value,
// CHECK-NEXT:             core::simd::Simd::splat(0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let condition: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0i32, 1i32, -1i32, -2i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let left: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [10i32, 11i32, 12i32, 13i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let right: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [20i32, 0i32, 22i32, 0i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let selected: core::simd::Simd<i32, 4> = choose(condition, left, right);
// CHECK-NEXT:     let and_mask: core::simd::Simd<i32, 4> = both(condition, right);
// CHECK-NEXT:     let or_mask: core::simd::Simd<i32, 4> = either(condition, right);
// CHECK-NEXT:     let not_mask: core::simd::Simd<i32, 4> = invert(condition);
// CHECK-NEXT:     let bad_choice: i32 = (selected[0] != 20 || selected[1] != 0 || selected[2] != 12
// CHECK-NEXT:         || selected[3] != 13) as i32;
// CHECK-NEXT:     let bad_and: i32 = (and_mask[0] != 0 || and_mask[1] != 0 || and_mask[2] != -1
// CHECK-NEXT:         || and_mask[3] != 0) as i32;
// CHECK-NEXT:     let bad_or: i32 = (or_mask[0] != -1 || or_mask[1] != -1 || or_mask[2] != -1
// CHECK-NEXT:         || or_mask[3] != -1) as i32;
// CHECK-NEXT:     let bad_not: i32 = (not_mask[0] != -1 || not_mask[1] != 0 || not_mask[2] != 0
// CHECK-NEXT:         || not_mask[3] != 0) as i32;
// CHECK-NEXT:     bad_choice + 2 * bad_and + 4 * bad_or + 8 * bad_not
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
