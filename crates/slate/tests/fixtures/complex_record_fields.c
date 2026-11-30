typedef __complex__ float complex_float;

struct complex_fields {
  _Complex signed char    c8;
  _Complex unsigned short u16;
  complex_float           f32;
  _Complex double         f64;
};

union complex_union {
  _Complex double    value;
  unsigned long long words[2];
};

int main(void) {
  struct complex_fields fields  = {0};
  union complex_union   overlay = {0};

  fields.c8     = 1 + 2i;
  fields.u16    = 3 + 4i;
  fields.f32    = 5.0f + 6.0fi;
  fields.f64    = 7.0 + 8.0i;
  overlay.value = fields.f64;

  int failed = __real__ fields.c8 != 1 || __imag__ fields.c8 != 2 ||
               __real__ fields.u16 != 3 || __imag__ fields.u16 != 4 ||
               __real__ fields.f32 != 5.0f || __imag__ fields.f32 != 6.0f ||
               __real__ overlay.value != 7.0 || __imag__ overlay.value != 8.0;
  return failed;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct complex_fields {
// CHECK-NEXT:     c8: num_complex::Complex<i8>,
// CHECK-NEXT:     u16: num_complex::Complex<u16>,
// CHECK-NEXT:     f32: num_complex::Complex<f32>,
// CHECK-NEXT:     f64: num_complex::Complex<f64>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union complex_union {
// CHECK-NEXT:     value: num_complex::Complex<f64>,
// CHECK-NEXT:     words: [u64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut fields: complex_fields = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: complex_fields = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].c8 = num_complex::Complex {
// CHECK-NEXT:             re: 0,
// CHECK-NEXT:             im: 0,
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut overlay: complex_union = complex_union {
// CHECK-NEXT:         value: num_complex::Complex {
// CHECK-NEXT:             re: 0i32 as f64,
// CHECK-NEXT:             im: 0.0,
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     fields.c8 = {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = 1i32
// CHECK-NEXT:             + num_complex::Complex {
// CHECK-NEXT:                 re: 0,
// CHECK-NEXT:                 im: 2,
// CHECK-NEXT:             };
// CHECK-NEXT:         num_complex::Complex {
// CHECK-NEXT:             re: [[T_1]].re as i8,
// CHECK-NEXT:             im: [[T_1]].im as i8,
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     fields.u16 = {
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = 3i32
// CHECK-NEXT:             + num_complex::Complex {
// CHECK-NEXT:                 re: 0,
// CHECK-NEXT:                 im: 4,
// CHECK-NEXT:             };
// CHECK-NEXT:         num_complex::Complex {
// CHECK-NEXT:             re: [[T_2]].re as u16,
// CHECK-NEXT:             im: [[T_2]].im as u16,
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     fields.f32 = 5.0f32
// CHECK-NEXT:         + num_complex::Complex {
// CHECK-NEXT:             re: 0.0f32,
// CHECK-NEXT:             im: 6.0f32,
// CHECK-NEXT:         };
// CHECK-NEXT:     fields.f64 = 7.0f64
// CHECK-NEXT:         + num_complex::Complex {
// CHECK-NEXT:             re: 0.0f64,
// CHECK-NEXT:             im: 8.0f64,
// CHECK-NEXT:         };
// CHECK-NEXT:     overlay.value = fields.f64;
// CHECK-NEXT:     let failed: i32 = ((fields.c8.re as i32) != 1 || (fields.c8.im as i32) != 2
// CHECK-NEXT:         || (fields.u16.re as i32) != 3 || (fields.u16.im as i32) != 4
// CHECK-NEXT:         || fields.f32.re != 5.0f32 || fields.f32.im != 6.0f32
// CHECK-NEXT:         || (unsafe { overlay.value.re }) != 7.0f64
// CHECK-NEXT:         || (unsafe { overlay.value.im }) != 8.0f64) as i32;
// CHECK-NEXT:     failed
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
