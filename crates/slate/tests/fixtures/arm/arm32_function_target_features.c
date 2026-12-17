/* { dg-options "-march=armv8-a" } */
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

__attribute__((target("dotprod"), noinline)) static void dot(const unsigned char *p) {
  uint32x4_t r = vdotq_u32(vdupq_n_u32(1), vld1q_u8(p), vld1q_u8(p + 16));
  dump("vdotq_u32", &r, 16);
}

__attribute__((target("fullfp16"), noinline)) static void half(const float *f) {
  static const unsigned short bits[8] = {0x3c00, 0x4000, 0xbc00, 0x3800, 0x4200, 0x3400, 0xc000, 0x4400};
  float16x4_t a = vreinterpret_f16_u16(vld1_u16(bits)), b = vreinterpret_f16_u16(vld1_u16(bits + 4 * (f[0] != 99.0f)));
  float16x4_t r = vadd_f16(a, b);
  dump("vadd_f16", &r, 8);
}

__attribute__((target("crc"), noinline)) static unsigned crc(const unsigned char *p) {
  unsigned c = 0xffffffffu;
  for (int i = 0; i < 32; i++)
    c = (c >> 3) ^ (c << 29) ^ p[i];
  return c;
}

__attribute__((target("aes"), noinline)) static void aes(const unsigned char *p) {
  uint8x16_t r = vaesmcq_u8(vaeseq_u8(vld1q_u8(p), vld1q_u8(p + 16)));
  dump("vaeseq_u8", &r, 16);
}

__attribute__((target("sha2"), noinline)) static void sha(const unsigned char *p) {
  uint32x4_t a = vreinterpretq_u32_u8(vld1q_u8(p)), b = vreinterpretq_u32_u8(vld1q_u8(p + 16));
  uint32x4_t r = vsha256hq_u32(a, b, a);
  dump("vsha256hq_u32", &r, 16);
}

__attribute__((target("i8mm"), noinline)) static void mm(const unsigned char *p) {
  int8x16_t a = vreinterpretq_s8_u8(vld1q_u8(p)), b = vreinterpretq_s8_u8(vld1q_u8(p + 16));
  int32x4_t r = vmmlaq_s32(vdupq_n_s32(7), a, b);
  dump("vmmlaq_s32", &r, 16);
}

__attribute__((target("dsp"), noinline)) static int sat(int a, int b) {
  long long s = (long long)a + b;
  return s > 0x7fffffff ? 0x7fffffff : s < -0x7fffffff - 1 ? -0x7fffffff - 1 : (int)s;
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 29 * argc + 3);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 2) * argc) * 0.5f;
  dot(p);
  half(f);
  printf("crc %08x\n", crc(p));
  aes(p);
  sha(p);
  mm(p);
  printf("qadd %d %d\n", sat(0x7ffffff0 * argc, 0x100), sat(-5, 3 * argc));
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
// CHECK-NEXT: //! { dg-options "-march=armv8-a" }
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2")]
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
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2,dotprod")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn dot(p: *const u8) {
// CHECK-NEXT:     let mut r: core::simd::Simd<u32, 4> = <core::simd::Simd<u32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vdotq_u32(
// CHECK-NEXT:                 core::arch::arm::vdupq_n_u32(1u32),
// CHECK-NEXT:                 core::arch::arm::vld1q_u8(p),
// CHECK-NEXT:                 core::arch::arm::vld1q_u8(p.add(16)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vdotq_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2,fp16")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn half(f: &[f32]) {
// CHECK-NEXT:     let a: core::arch::arm::float16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpret_f16_u16(
// CHECK-NEXT:             core::arch::arm::vld1_u16(
// CHECK-NEXT:                 (core::ptr::addr_of!(bits) as *const ()) as *const u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::arch::arm::float16x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpret_f16_u16(
// CHECK-NEXT:             core::arch::arm::vld1_u16(
// CHECK-NEXT:                 (core::ptr::addr_of!(bits) as *const u16)
// CHECK-NEXT:                     .offset((4 * ((f[0] != 99.0f32) as i32)) as isize),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 4> = <core::simd::Simd<f16, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vadd_f16(a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { dump(c"vadd_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static bits: [u16; 8] = [0x3c00, 0x4000, 48128, 0x3800, 0x4200, 0x3400, 49152, 0x4400];
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn crc(p: *const u8) -> u32 {
// CHECK-NEXT:     let mut c: u32 = 0xffffffff;
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         c = c >> 3i32 ^ c << 29i32 ^ unsafe { *p.offset(i as isize) as u32 };
// CHECK-NEXT:     }
// CHECK-NEXT:     c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn aes(p: *const u8) {
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 16> = <core::simd::Simd<u8, 16>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vaesmcq_u8(
// CHECK-NEXT:                 core::arch::arm::vaeseq_u8(
// CHECK-NEXT:                     core::arch::arm::vld1q_u8(p),
// CHECK-NEXT:                     core::arch::arm::vld1q_u8(p.add(16)),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vaeseq_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn sha(p: *const u8) {
// CHECK-NEXT:     let a: core::arch::arm::uint32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_u32_u8(core::arch::arm::vld1q_u8(p))
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::arch::arm::uint32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_u32_u8(core::arch::arm::vld1q_u8(p.add(16)))
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<u32, 4> = <core::simd::Simd<u32, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vsha256hq_u32(a, b, a) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vsha256hq_u32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2,i8mm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn mm(p: *const u8) {
// CHECK-NEXT:     let a: core::arch::arm::int8x16_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s8_u8(core::arch::arm::vld1q_u8(p))
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::arch::arm::int8x16_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s8_u8(core::arch::arm::vld1q_u8(p.add(16)))
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<i32, 4> = <core::simd::Simd<i32, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vmmlaq_s32(core::arch::arm::vdupq_n_s32(7i32), a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vmmlaq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2,dsp")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn sat(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     let s: i64 = (a as i64) + (b as i64);
// CHECK-NEXT:     if s > 0x7fffffff {
// CHECK-NEXT:         0x7fffffff
// CHECK-NEXT:     } else if s < ((-0x7fffffffi32 - 1i32) as i64) {
// CHECK-NEXT:         -0x7fffffff - 1
// CHECK-NEXT:     } else {
// CHECK-NEXT:         s as i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,crc,sha2")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut p: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     let mut f: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         p[i as usize] = (i * 29 * argc + 3) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         f[i as usize] = (((i - 2) * argc) as f32) * 0.5f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { dot(p.as_mut_ptr() as *const u8) };
// CHECK-NEXT:     unsafe { half(f.as_slice()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"crc %08x\n".as_ptr(), crc(p.as_mut_ptr() as *const u8))
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { aes(p.as_mut_ptr() as *const u8) };
// CHECK-NEXT:     unsafe { sha(p.as_mut_ptr() as *const u8) };
// CHECK-NEXT:     unsafe { mm(p.as_mut_ptr() as *const u8) };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "qadd {} {}",
// CHECK-NEXT:         unsafe { sat(0x7ffffff0 * argc, 0x100i32) },
// CHECK-NEXT:         unsafe { sat(-5i32, 3 * argc) }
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
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
