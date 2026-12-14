/* { dg-options "-march=armv8.5-a" } */
#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static void bits(uint32_t x, uint64_t y) {
  __nop();
  printf("clz %u %u %u %u\n", __clz(x), __clzl(y), __clzll(y >> 7), __clz(0));
  printf("cls %u %u %u\n", __cls(x), __clsll(y), __cls(0xffffffffu));
  printf("rbit %08x %016llx\n", __rbit(x), (unsigned long long)__rbitll(y));
}

__attribute__((noinline)) static void fp(double d, float f) {
  printf("jcvt %d %d\n", __jcvt(d), __jcvt(d * 1e12));
  printf("rint %.1f %.1f %.1f %.1f\n", __rint32z(d), __rint64x(d), __rint32xf(f), __rint64zf(f * 1e20f));
}

__attribute__((target("rand"), noinline)) static void random_numbers(void) {
  uint64_t v;
  int      failed = 1;
  for (int i = 0; i < 100 && failed; i++)
    failed = __rndr(&v) | __rndrrs(&v);
  printf("rndr %d\n", !failed);
}

int main(int argc, char **argv) {
  (void)argv;
  bits(0x00f0f001u * (unsigned)argc, 0x0000123456789abcull * (unsigned)argc);
  fp(-2.5e9 * argc, 3.75f * argc);
  random_numbers();
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(stdarch_aarch64_rand)]
// CHECK-NEXT: #![feature(stdarch_arm_hints)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.5-a" }
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.aarch64.frint64z.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_12a299da07602260([[ARG_0:arg[0-9]+]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.frint32x.f32"]
// CHECK-NEXT:     fn __slate_intrinsic_15223a918e34896f([[ARG_0]]: f32) -> f32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.frint32z.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_26cc6f4278ac1abb([[ARG_0]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.frint64x.f64"]
// CHECK-NEXT:     fn __slate_intrinsic_4b8ec88282bc14da([[ARG_0]]: f64) -> f64;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.cls64"]
// CHECK-NEXT:     fn __slate_intrinsic_62297584c50a8229([[ARG_0]]: i64) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.cls"]
// CHECK-NEXT:     fn __slate_intrinsic_b79b6519de751c5([[ARG_0]]: i32) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __clz(__t: u32) -> u32 {
// CHECK-NEXT:     __t.leading_zeros() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __clzl(__t: u64) -> u32 {
// CHECK-NEXT:     __t.leading_zeros() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __clzll(__t: u64) -> u32 {
// CHECK-NEXT:     __t.leading_zeros() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __cls(__t: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_b79b6519de751c5(__t as i32) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __clsll(__t: u64) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_62297584c50a8229(__t as i64) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rbit(__t: u32) -> u32 {
// CHECK-NEXT:     u32::reverse_bits(__t)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rbitll(__t: u64) -> u64 {
// CHECK-NEXT:     u64::reverse_bits(__t)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rint32z(__a: f64) -> f64 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_26cc6f4278ac1abb(__a) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rint64zf(__a: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_12a299da07602260(__a) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rint32xf(__a: f32) -> f32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_15223a918e34896f(__a) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn __rint64x(__a: f64) -> f64 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_4b8ec88282bc14da(__a) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn bits(x: u32, y: u64) {
// CHECK-NEXT:     unsafe { core::arch::aarch64::__nop() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"clz %u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             __clz(x),
// CHECK-NEXT:             __clzl(y),
// CHECK-NEXT:             __clzll(y >> 7i32),
// CHECK-NEXT:             __clz(0u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cls %u %u %u\n".as_ptr(),
// CHECK-NEXT:             __cls(x),
// CHECK-NEXT:             __clsll(y),
// CHECK-NEXT:             __cls(0xffffffffu32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"rbit %08x %016llx\n".as_ptr(),
// CHECK-NEXT:             __rbit(x),
// CHECK-NEXT:             __rbitll(y) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn fp(d: f64, f: f32) {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "jcvt {} {}",
// CHECK-NEXT:         unsafe { core::arch::aarch64::__jcvt(d) },
// CHECK-NEXT:         unsafe { core::arch::aarch64::__jcvt(d * 1e12f64) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"rint %.1f %.1f %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             __rint32z(d),
// CHECK-NEXT:             __rint64x(d),
// CHECK-NEXT:             __rint32xf(f) as f64,
// CHECK-NEXT:             __rint64zf(f * 1e20f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm,rand")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn random_numbers() {
// CHECK-NEXT:     let mut v: u64 = 0;
// CHECK-NEXT:     let mut failed: i32 = 1;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while i < 100 && failed != 0 {
// CHECK-NEXT:         failed = unsafe {
// CHECK-NEXT:             core::arch::aarch64::__rndr(core::ptr::addr_of_mut!(v))
// CHECK-NEXT:                 | core::arch::aarch64::__rndrrs(core::ptr::addr_of_mut!(v))
// CHECK-NEXT:         };
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("rndr {}", (failed == 0) as i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bti,crc,dotprod,fcma,frintts,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         bits(
// CHECK-NEXT:             0x00f0f001u32.wrapping_mul(argc as u32),
// CHECK-NEXT:             0x0000123456789abcu64.wrapping_mul((argc as u32) as u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fp(-2.5e9f64 * (argc as f64), 3.75f32 * (argc as f32)) };
// CHECK-NEXT:     unsafe { random_numbers() };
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
