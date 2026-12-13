#include <stdio.h>

__attribute__((noinline)) static float half_pair_bits(_Float16 _Complex h) { return __builtin_bit_cast(float, h); }

__attribute__((noinline)) static double float_pair_bits(float _Complex z) { return __builtin_bit_cast(double, z); }

__attribute__((noinline)) static float _Complex from_long(long long bits) { return __builtin_bit_cast(float _Complex, bits); }

__attribute__((noinline)) static unsigned short _Complex from_unsigned(unsigned bits) {
  return __builtin_bit_cast(unsigned short _Complex, bits);
}

int main(int argc, char **argv) {
  (void)argv;
  _Float16 _Complex h = (_Float16)(1.5f * argc) + (_Float16)(-2.0f * argc) * 1.0if16;
  float f = half_pair_bits(h);
  printf("half %08x\n", __builtin_bit_cast(unsigned, f));

  float _Complex z = 0.25f * argc + 3.0f * argc * 1.0if;
  printf("float %016llx\n", __builtin_bit_cast(unsigned long long, float_pair_bits(z)));

  float _Complex back = from_long(0x4040000040800000LL * argc);
  printf("long %g %g\n", __real__ back, __imag__ back);

  unsigned short _Complex parts = from_unsigned(0xbeef1234u * (unsigned)argc);
  printf("unsigned %04x %04x\n", __real__ parts, __imag__ parts);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn half_pair_bits(h: num_complex::Complex<f16>) -> f32 {
// CHECK-NEXT:     unsafe { core::mem::transmute::<num_complex::Complex<f16>, f32>(h) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn float_pair_bits(z: num_complex::Complex<f32>) -> f64 {
// CHECK-NEXT:     unsafe { core::mem::transmute::<num_complex::Complex<f32>, f64>(z) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_long(bits: i64) -> num_complex::Complex<f32> {
// CHECK-NEXT:     unsafe { core::mem::transmute::<i64, num_complex::Complex<f32>>(bits) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_unsigned(bits: u32) -> num_complex::Complex<u16> {
// CHECK-NEXT:     unsafe { core::mem::transmute::<u32, num_complex::Complex<u16>>(bits) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let h: num_complex::Complex<f16> = {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = (((1.5f32 * (argc as f32)) as f16) as f32)
// CHECK-NEXT:             + (((-2.0f32 * (argc as f32)) as f16) as f32)
// CHECK-NEXT:                 * num_complex::Complex {
// CHECK-NEXT:                     re: 0f16 as f32,
// CHECK-NEXT:                     im: 1f16 as f32,
// CHECK-NEXT:                 };
// CHECK-NEXT:         num_complex::Complex {
// CHECK-NEXT:             re: [[T_0]].re as f16,
// CHECK-NEXT:             im: [[T_0]].im as f16,
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     let f: f32 = half_pair_bits(h);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"half %08x\n".as_ptr(),
// CHECK-NEXT:             core::mem::transmute::<f32, u32>(f),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let z: num_complex::Complex<f32> = 0.25f32 * (argc as f32)
// CHECK-NEXT:         + 3.0f32 * (argc as f32)
// CHECK-NEXT:             * num_complex::Complex {
// CHECK-NEXT:                 re: 0.0f32,
// CHECK-NEXT:                 im: 1.0f32,
// CHECK-NEXT:             };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"float %016llx\n".as_ptr(),
// CHECK-NEXT:             core::mem::transmute::<f64, u64>(float_pair_bits(z)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let back: num_complex::Complex<f32> = from_long(0x4040000040800000 * (argc as i64));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"long %g %g\n".as_ptr(), back.re as f64, back.im as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let parts: num_complex::Complex<u16> = from_unsigned(
// CHECK-NEXT:         0xbeef1234u32.wrapping_mul(argc as u32),
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"unsigned %04x %04x\n".as_ptr(),
// CHECK-NEXT:             parts.re as i32,
// CHECK-NEXT:             parts.im as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
