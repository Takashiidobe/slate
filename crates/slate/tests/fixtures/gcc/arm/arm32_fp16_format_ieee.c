/* { dg-options "-mfp16-format=ieee" } */
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static float16x4_t id_f16x4(float16x4_t a) {
  return a;
}

int main(void) {
  uint16x4_t raw = {0x3e00u, 0xc100u, 0x4300u, 0x3400u};
  float16x4_t h = id_f16x4(vreinterpret_f16_u16(raw));
  uint16x4_t out = vreinterpret_u16_f16(h);
  printf("%04x %04x %04x %04x\n", out[0], out[1], out[2], out[3]);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-mfp16-format=ieee" }
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn id_f16x4(a: core::arch::arm::float16x4_t) -> core::arch::arm::float16x4_t {
// CHECK-NEXT:     return a;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let raw: core::arch::arm::uint16x4_t = core::arch::arm::uint16x4_t::from(
// CHECK-NEXT:         core::simd::Simd::from_array([0x3e00u16, 0xc100u16, 0x4300u16, 0x3400u16]),
// CHECK-NEXT:     );
// CHECK-NEXT:     let h: core::arch::arm::float16x4_t = id_f16x4(
// CHECK-NEXT:         unsafe { core::arch::arm::vreinterpret_f16_u16(raw) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let out: core::simd::Simd<u16, 4> = <core::simd::Simd<u16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vreinterpret_u16_f16(h) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%04x %04x %04x %04x\n".as_ptr(),
// CHECK-NEXT:             out[0] as i32,
// CHECK-NEXT:             out[1] as i32,
// CHECK-NEXT:             out[2] as i32,
// CHECK-NEXT:             out[3] as i32,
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
