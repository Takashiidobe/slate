#include <math.h>
#include <stdio.h>

typedef int                v4si __attribute__((vector_size(16)));
typedef unsigned           v4su __attribute__((vector_size(16)));
typedef float              v4sf __attribute__((vector_size(16)));
typedef double             v2df __attribute__((vector_size(16)));
typedef long long          v2di __attribute__((vector_size(16)));
typedef signed char        v16qi __attribute__((vector_size(16)));
typedef unsigned long long v2du __attribute__((vector_size(16)));

static int calls;

static v4si next(v4si value) {
  calls = calls * 10 + value[0];
  return value;
}

static void show(const char *name, v4si mask) {
  printf("%s %d %d %d %d\n", name, mask[0], mask[1], mask[2], mask[3]);
}

int main(void) {
  v4si a = {1, -2, 3, 4};
  v4si b = {1, 2, -3, 5};
  show("eq", a == b);
  show("ne", a != b);
  show("lt", a < b);
  show("le", a <= b);
  show("gt", a > b);
  show("ge", a >= b);

  v4su ua = {1, 0xffffffffu, 3, 0};
  v4su ub = {2, 1, 3, 0x80000000u};
  show("unsigned lt", ua < ub);

  v4sf fa = {1.0f, NAN, -0.0f, 2.0f};
  v4sf fb = {1.0f, NAN, 0.0f, 1.0f};
  show("float eq", fa == fb);
  show("float ne", fa != fb);
  show("float ge", fa >= fb);

  v2df da = {1.5, NAN};
  v2df db = {2.5, 0.0};
  v2di wide = da < db;
  printf("double lt %lld %lld\n", wide[0], wide[1]);

  v2du la = {1, ~0ull};
  wide    = la > (v2du){2, 2};
  printf("ulong gt %lld %lld\n", wide[0], wide[1]);

  v16qi bytes = {1, -1, 2};
  v16qi mask  = bytes > (v16qi){0};
  printf("bytes %d %d %d %d\n", mask[0], mask[1], mask[2], mask[15]);

  show("ordered", next(a) < next((v4si){2, 2, 2, 2}));
  printf("%d\n", calls);
  show("select", ((a < b) & a) | (~(a < b) & b));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn next(value: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = calls * 10 + value[0];
// CHECK-NEXT:     }
// CHECK-NEXT:     return value;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const i8, mask: core::simd::Simd<i32, 4>) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             mask[0],
// CHECK-NEXT:             mask[1],
// CHECK-NEXT:             mask[2],
// CHECK-NEXT:             mask[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let a: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i32, -2i32, 3i32, 4i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i32, 2i32, -3i32, 5i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"eq".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"ne".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"lt".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"le".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_le(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"gt".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_gt(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"ge".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_ge(a, b)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     let ua: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1u32, 0xffffffffu32, 3u32, 0u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let ub: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [2u32, 1u32, 3u32, 0x80000000u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"unsigned lt".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<u32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(ua, ub)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     let fa: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.0f32, f32::from_bits(0x7fc00000), -0.0f32, 2.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fb: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.0f32, f32::from_bits(0x7fc00000), 0.0f32, 1.0f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"float eq".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<f32, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(fa, fb)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"float ne".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<f32, 4> as core::simd::cmp::SimdPartialEq>::simd_ne(fa, fb)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"float ge".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<f32, 4> as core::simd::cmp::SimdPartialOrd>::simd_ge(fa, fb)
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     let da: core::simd::Simd<f64, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1.5f64, f32::from_bits(0x7fc00000) as f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let db: core::simd::Simd<f64, 2> = core::simd::Simd::from_array([2.5f64, 0.0f64]);
// CHECK-NEXT:     let mut wide: core::simd::Simd<i64, 2> = <core::simd::Simd<f64, 2> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:             da,
// CHECK-NEXT:             db,
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"double lt %lld %lld\n".as_ptr(), wide[0], wide[1])
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let la: core::simd::Simd<u64, 2> = core::simd::Simd::from_array([1u64, !0u64]);
// CHECK-NEXT:     wide = <core::simd::Simd<u64, 2> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:             la,
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([2u64, 2u64]);
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 }
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"ulong gt %lld %lld\n".as_ptr(), wide[0], wide[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let bytes: core::simd::Simd<i8, 16> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i8, -1i8, 2i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8, 0i8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mask: core::simd::Simd<i8, 16> = <core::simd::Simd<i8, 16> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:             bytes,
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array([0i8; 16]);
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                 }
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_simd();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "bytes {} {} {} {}",
// CHECK-NEXT:         mask[0] as i32,
// CHECK-NEXT:         mask[1] as i32,
// CHECK-NEXT:         mask[2] as i32,
// CHECK-NEXT:         mask[15] as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"ordered".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                 next(a),
// CHECK-NEXT:                 next(
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         *{
// CHECK-NEXT:                             [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                                 [2i32, 2i32, 2i32, 2i32],
// CHECK-NEXT:                             );
// CHECK-NEXT:                             core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:                         }
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_simd(),
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{}", unsafe { calls });
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"select".as_ptr(),
// CHECK-NEXT:         <core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(a, b)
// CHECK-NEXT:             .to_simd() & a
// CHECK-NEXT:             | !<core::simd::Simd<i32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd() & b,
// CHECK-NEXT:     );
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
