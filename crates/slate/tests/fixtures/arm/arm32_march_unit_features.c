/* { dg-options "-march=armv8.6-a+fp16+i8mm+bf16" } */
#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[16];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

int main(void) {
  unsigned char bytes[32];
  for (int i = 0; i < 32; i++)
    bytes[i] = (unsigned char)(i + 1);

  uint32x4_t d = vdotq_u32(vdupq_n_u32(1), vld1q_u8(bytes), vld1q_u8(bytes + 16));
  dump("vdotq_u32", &d, 16);

  static const unsigned short bits[8] = {0x3c00, 0x4000, 0xbc00, 0x3800, 0x4200, 0x3400, 0xc000, 0x4400};
  float16x4_t h = vadd_f16(vreinterpret_f16_u16(vld1_u16(bits)), vreinterpret_f16_u16(vld1_u16(bits + 4)));
  dump("vadd_f16", &h, 8);

  int32x4_t m = vmmlaq_s32(vdupq_n_s32(0), vreinterpretq_s8_u8(vld1q_u8(bytes)), vreinterpretq_s8_u8(vld1q_u8(bytes + 16)));
  dump("vmmlaq_s32", &m, 16);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(arm_target_feature)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.6-a+fp16+i8mm+bf16" }
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,dotprod,fp16,i8mm,sha2")]
// CHECK-NEXT: unsafe fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut b: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(v as *const u8, b.as_mut_ptr(), n as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %02x".as_ptr(), b[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,bf16,crc,dotprod,fp16,i8mm,sha2")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut bytes: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         bytes[i as usize] = (i + 1) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut d: core::simd::Simd<u32, 4> = <core::simd::Simd<u32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vdotq_u32(
// CHECK-NEXT:                 core::arch::arm::vdupq_n_u32(1u32),
// CHECK-NEXT:                 core::arch::arm::vld1q_u8(bytes.as_mut_ptr() as *const u8),
// CHECK-NEXT:                 core::arch::arm::vld1q_u8(bytes.as_mut_ptr().add(16) as *const u8),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vdotq_u32".as_ptr(), core::ptr::addr_of_mut!(d) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut h: core::simd::Simd<f16, 4> = <core::simd::Simd<f16, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vadd_f16(
// CHECK-NEXT:                 core::arch::arm::vreinterpret_f16_u16(
// CHECK-NEXT:                     core::arch::arm::vld1_u16(
// CHECK-NEXT:                         (core::ptr::addr_of!(bits) as *const ()) as *const u16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::arm::vreinterpret_f16_u16(
// CHECK-NEXT:                     core::arch::arm::vld1_u16(
// CHECK-NEXT:                         (core::ptr::addr_of!(bits) as *const u16).add(4),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { dump(c"vadd_f16".as_ptr(), core::ptr::addr_of_mut!(h) as *const (), 8i32) };
// CHECK-NEXT:     let mut m: core::simd::Simd<i32, 4> = <core::simd::Simd<i32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vmmlaq_s32(
// CHECK-NEXT:                 core::arch::arm::vdupq_n_s32(0i32),
// CHECK-NEXT:                 core::arch::arm::vreinterpretq_s8_u8(
// CHECK-NEXT:                     core::arch::arm::vld1q_u8(bytes.as_mut_ptr() as *const u8),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::arm::vreinterpretq_s8_u8(
// CHECK-NEXT:                     core::arch::arm::vld1q_u8(bytes.as_mut_ptr().add(16) as *const u8),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vmmlaq_s32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static bits: [u16; 8] = [0x3c00, 0x4000, 48128, 0x3800, 0x4200, 0x3400, 49152, 0x4400];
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
