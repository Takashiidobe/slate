#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512dq,avx512bw"), noinline)) static void mask_tests(unsigned long long a, unsigned long long b) {
  __mmask16 a16 = (__mmask16)a, b16 = (__mmask16)b;
  __mmask8  a8 = (__mmask8)a, b8 = (__mmask8)b;
  __mmask32 a32 = (__mmask32)a, b32 = (__mmask32)b;
  __mmask64 a64 = a, b64 = b;
  unsigned char carry;
  printf("kortest16 %d %d\n", _mm512_kortestc(a16, b16), _mm512_kortestz(a16, b16));
  printf("kortestc8 %u kortestz8 %u\n", _kortestc_mask8_u8(a8, b8), _kortestz_mask8_u8(a8, b8));
  unsigned char zero = _kortest_mask16_u8(a16, b16, &carry);
  printf("kortest16 %u %u\n", zero, carry);
  zero = _kortest_mask32_u8(a32, b32, &carry);
  printf("kortest32 %u %u\n", zero, carry);
  zero = _kortest_mask64_u8(a64, b64, &carry);
  printf("kortest64 %u %u\n", zero, carry);
  printf("ktest8 %u %u\n", _ktestc_mask8_u8(a8, b8), _ktestz_mask8_u8(a8, b8));
  printf("ktest16 %u %u\n", _ktestc_mask16_u8(a16, b16), _ktestz_mask16_u8(a16, b16));
  printf("ktest32 %u %u\n", _ktestc_mask32_u8(a32, b32), _ktestz_mask32_u8(a32, b32));
  zero = _ktest_mask64_u8(a64, b64, &carry);
  printf("ktest64 %u %u\n", zero, carry);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned long long scale = (unsigned long long)argc;
  mask_tests(0xffff0000ffff0000ull * scale, 0x0000ffff0000ffffull * scale);
  mask_tests(0ull, 0ull);
  mask_tests(0x00ff00ff00ff00ffull * scale, 0x00f000f000f000f0ull * scale);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_kortestc(__A: u16, __B: u16) -> i32 {
// CHECK-NEXT:     (__A | __B == 65535) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_kortestz(__A: u16, __B: u16) -> i32 {
// CHECK-NEXT:     (__A | __B == 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _kortest_mask16_u8(__A: u16, __B: u16, __C: &mut u8) -> u8 {
// CHECK-NEXT:     *__C = ((__A | __B == 65535) as i32) as u8;
// CHECK-NEXT:     ((__A | __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _kortest_mask32_u8(__A: u32, __B: u32, __C: &mut u8) -> u8 {
// CHECK-NEXT:     *__C = ((__A | __B == 4294967295) as i32) as u8;
// CHECK-NEXT:     ((__A | __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _kortest_mask64_u8(__A: u64, __B: u64, __C: &mut u8) -> u8 {
// CHECK-NEXT:     *__C = ((__A | __B == 18446744073709551615) as i32) as u8;
// CHECK-NEXT:     ((__A | __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestc_mask32_u8(__A: u32, __B: u32) -> u8 {
// CHECK-NEXT:     ((!__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestz_mask32_u8(__A: u32, __B: u32) -> u8 {
// CHECK-NEXT:     ((__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bw")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktest_mask64_u8(__A: u64, __B: u64, __C: &mut u8) -> u8 {
// CHECK-NEXT:     *__C = ((!__A & __B == 0) as i32) as u8;
// CHECK-NEXT:     ((__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _kortestc_mask8_u8(__A: u8, __B: u8) -> u8 {
// CHECK-NEXT:     ((__A | __B == 255) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _kortestz_mask8_u8(__A: u8, __B: u8) -> u8 {
// CHECK-NEXT:     ((__A | __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestc_mask8_u8(__A: u8, __B: u8) -> u8 {
// CHECK-NEXT:     ((!__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestz_mask8_u8(__A: u8, __B: u8) -> u8 {
// CHECK-NEXT:     ((__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestc_mask16_u8(__A: u16, __B: u16) -> u8 {
// CHECK-NEXT:     ((!__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _ktestz_mask16_u8(__A: u16, __B: u16) -> u8 {
// CHECK-NEXT:     ((__A & __B == 0) as i32) as u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512dq,avx512bw")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn mask_tests(a: u64, b: u64) {
// CHECK-NEXT:     let a16: u16 = a as u16;
// CHECK-NEXT:     let b16: u16 = b as u16;
// CHECK-NEXT:     let a8: u8 = a as u8;
// CHECK-NEXT:     let b8: u8 = b as u8;
// CHECK-NEXT:     let a32: u32 = a as u32;
// CHECK-NEXT:     let b32: u32 = b as u32;
// CHECK-NEXT:     let a64: u64 = a;
// CHECK-NEXT:     let b64: u64 = b;
// CHECK-NEXT:     let mut carry: u8 = 0;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "kortest16 {} {}",
// CHECK-NEXT:         unsafe { _mm512_kortestc(a16, b16) },
// CHECK-NEXT:         unsafe { _mm512_kortestz(a16, b16) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"kortestc8 %u kortestz8 %u\n".as_ptr(),
// CHECK-NEXT:             _kortestc_mask8_u8(a8, b8) as i32,
// CHECK-NEXT:             _kortestz_mask8_u8(a8, b8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut zero: u8 = unsafe { _kortest_mask16_u8(a16, b16, &mut carry) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"kortest16 %u %u\n".as_ptr(), zero as i32, carry as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     zero = unsafe { _kortest_mask32_u8(a32, b32, &mut carry) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"kortest32 %u %u\n".as_ptr(), zero as i32, carry as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     zero = unsafe { _kortest_mask64_u8(a64, b64, &mut carry) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"kortest64 %u %u\n".as_ptr(), zero as i32, carry as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ktest8 %u %u\n".as_ptr(),
// CHECK-NEXT:             _ktestc_mask8_u8(a8, b8) as i32,
// CHECK-NEXT:             _ktestz_mask8_u8(a8, b8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ktest16 %u %u\n".as_ptr(),
// CHECK-NEXT:             _ktestc_mask16_u8(a16, b16) as i32,
// CHECK-NEXT:             _ktestz_mask16_u8(a16, b16) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ktest32 %u %u\n".as_ptr(),
// CHECK-NEXT:             _ktestc_mask32_u8(a32, b32) as i32,
// CHECK-NEXT:             _ktestz_mask32_u8(a32, b32) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     zero = unsafe { _ktest_mask64_u8(a64, b64, &mut carry) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"ktest64 %u %u\n".as_ptr(), zero as i32, carry as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let scale: u64 = argc as u64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         mask_tests(
// CHECK-NEXT:             0xffff0000ffff0000u64.wrapping_mul(scale),
// CHECK-NEXT:             0x0000ffff0000ffffu64.wrapping_mul(scale),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { mask_tests(0u64, 0u64) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         mask_tests(
// CHECK-NEXT:             0x00ff00ff00ff00ffu64.wrapping_mul(scale),
// CHECK-NEXT:             0x00f000f000f000f0u64.wrapping_mul(scale),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
