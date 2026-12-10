typedef int ivec __attribute__((ext_vector_type(4)));
typedef unsigned uvec __attribute__((ext_vector_type(4)));
typedef float fvec __attribute__((ext_vector_type(4)));

static int calls;

static ivec counted(ivec value) {
  calls++;
  return value;
}

static fvec pick_float(ivec condition, fvec left, fvec right) {
  return counted(condition) ? left : right;
}

static uvec pick_unsigned(uvec condition, uvec left, uvec right) {
  return condition ? left : right;
}

static ivec pick_scalar(ivec condition, ivec left) {
  return condition ? left : 7;
}

static ivec mixed(ivec value, int scalar) {
  return (value && scalar) | (!value || 0);
}

int main(void) {
  ivec condition = {0, 1, -1, -2};
  fvec fleft = {1.5f, 2.5f, 3.5f, 4.5f};
  fvec fright = {-1.0f, -2.0f, -3.0f, -4.0f};
  fvec f = pick_float(condition, fleft, fright);
  uvec u = pick_unsigned((uvec){0u, 1u, 0x80000000u, 0xffffffffu},
                         (uvec){1u, 2u, 3u, 4u}, (uvec){5u, 6u, 7u, 8u});
  ivec s = pick_scalar(condition, (ivec){10, 11, 12, 13});
  ivec m = mixed(condition, 3);
  int bad = 0;
  bad |= (f[0] != -1.0f || f[1] != -2.0f || f[2] != 3.5f || f[3] != 4.5f);
  bad |= (u[0] != 5u || u[1] != 6u || u[2] != 3u || u[3] != 4u) << 1;
  bad |= (s[0] != 7 || s[1] != 7 || s[2] != 12 || s[3] != 13) << 2;
  bad |= (m[0] != -1 || m[1] != -1 || m[2] != -1 || m[3] != -1) << 3;
  bad |= (calls != 1) << 4;
  return bad;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn counted(value: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     return value;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_float(
// CHECK-NEXT:     condition: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     left: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<i32, 4> = counted(condition);
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 left,
// CHECK-NEXT:             )
// CHECK-NEXT:                 & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::Simd::splat(0i32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd()
// CHECK-NEXT:                 | core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     right,
// CHECK-NEXT:                 )
// CHECK-NEXT:                     & !<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             core::simd::Simd::splat(0i32),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_unsigned(
// CHECK-NEXT:     condition: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     left: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     right: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 left,
// CHECK-NEXT:             )
// CHECK-NEXT:                 & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                             condition,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::simd::Simd::splat(0i32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd()
// CHECK-NEXT:                 | core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     right,
// CHECK-NEXT:                 )
// CHECK-NEXT:                     & !<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u32, 4>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                                 condition,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::simd::Simd::splat(0i32),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_scalar(
// CHECK-NEXT:     condition: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     left: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return left
// CHECK-NEXT:         & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                 condition,
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd()
// CHECK-NEXT:         | core::simd::Simd::splat(7i32)
// CHECK-NEXT:             & !<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                     condition,
// CHECK-NEXT:                     core::simd::Simd::splat(0i32),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mixed(value: core::simd::Simd<i32, 4>, scalar: i32) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:             value,
// CHECK-NEXT:             core::simd::Simd::splat(0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd()
// CHECK-NEXT:         & <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                 core::simd::Simd::splat(scalar),
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd()
// CHECK-NEXT:         | (<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                 <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         value,
// CHECK-NEXT:                         core::simd::Simd::splat(0i32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::splat(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd()
// CHECK-NEXT:             | <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                     core::simd::Simd::splat(0i32),
// CHECK-NEXT:                     core::simd::Simd::splat(0i32),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd());
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let condition: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0i32, 1i32, -1i32, -2i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fleft: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.5f32, 2.5f32, 3.5f32, 4.5f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fright: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [-1.0f32, -2.0f32, -3.0f32, -4.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let f: core::simd::Simd<f32, 4> = pick_float(condition, fleft, fright);
// CHECK-NEXT:     let u: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         pick_unsigned(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [0u32, 1u32, 0x80000000u32, 0xffffffffu32],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [1u32, 2u32, 3u32, 4u32],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [5u32, 6u32, 7u32, 8u32],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s: core::simd::Simd<i32, 4> = pick_scalar(
// CHECK-NEXT:         condition,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_3]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [10i32, 11i32, 12i32, 13i32],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:             }
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let m: core::simd::Simd<i32, 4> = mixed(condition, 3i32);
// CHECK-NEXT:     let mut bad: i32 = 0;
// CHECK-NEXT:     bad |= (f[0] != -1.0f32 || f[1] != -2.0f32 || f[2] != 3.5f32 || f[3] != 4.5f32)
// CHECK-NEXT:         as i32;
// CHECK-NEXT:     bad |= ((u[0] != 5 || u[1] != 6 || u[2] != 3 || u[3] != 4) as i32) << 1i32;
// CHECK-NEXT:     bad |= ((s[0] != 7 || s[1] != 7 || s[2] != 12 || s[3] != 13) as i32) << 2i32;
// CHECK-NEXT:     bad |= ((m[0] != -1 || m[1] != -1 || m[2] != -1 || m[3] != -1) as i32) << 3i32;
// CHECK-NEXT:     bad |= (((unsafe { calls }) != 1) as i32) << 4i32;
// CHECK-NEXT:     bad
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
