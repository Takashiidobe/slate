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

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  int8x16_t   a = vreinterpretq_s8_u8(vld1q_u8(p)), b = vreinterpretq_s8_u8(vld1q_u8(p + 16));
  uint16x8_t  u = vreinterpretq_u16_u8(vld1q_u8(p)), w = vreinterpretq_u16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int8x16_t   r = vqaddq_s8(a, b);          dump("vqaddq_s8", &r, 16);
  uint16x8_t  q = vqsubq_u16(u, w);         dump("vqsubq_u16", &q, 16);
  r = vshlq_s8(a, vdupq_n_s8(-2));          dump("vshlq_s8", &r, 16);
  q = vshlq_u16(u, vdupq_n_s16(3));         dump("vshlq_u16", &q, 16);
  r = vabsq_s8(a);                          dump("vabsq_s8", &r, 16);
  r = vmaxq_s8(a, b);                       dump("vmaxq_s8", &r, 16);
  q = vminq_u16(u, w);                      dump("vminq_u16", &q, 16);
  float32x4_t m = vmaxq_f32(fa, fb);        dump("vmaxq_f32", &m, 16);
  m = vminq_f32(fa, fb);                    dump("vminq_f32", &m, 16);
  uint32x4_t  g = vcagtq_f32(fa, fb);       dump("vcagtq_f32", &g, 16);
  poly8x8_t   pm = vmul_p8(vreinterpret_p8_u8(vld1_u8(p)), vreinterpret_p8_u8(vld1_u8(p + 8))); dump("vmul_p8", &pm, 8);
  poly16x8_t  pl = vmull_p8(vreinterpret_p8_u8(vld1_u8(p)), vreinterpret_p8_u8(vld1_u8(p + 8))); dump("vmull_p8", &pl, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f;
  ops(p, f);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const u8, v: *const (), n: i32) {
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
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn ops(p: *const u8, f: *const f32) {
// CHECK-NEXT:     let a: core::arch::arm::int8x16_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s8_u8(core::arch::arm::vld1q_u8(p))
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::arch::arm::int8x16_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s8_u8(core::arch::arm::vld1q_u8(p.add(16)))
// CHECK-NEXT:     };
// CHECK-NEXT:     let u: core::arch::arm::uint16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_u16_u8(core::arch::arm::vld1q_u8(p))
// CHECK-NEXT:     };
// CHECK-NEXT:     let w: core::arch::arm::uint16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_u16_u8(core::arch::arm::vld1q_u8(p.add(16)))
// CHECK-NEXT:     };
// CHECK-NEXT:     let fa: core::arch::arm::float32x4_t = unsafe { core::arch::arm::vld1q_f32(f) };
// CHECK-NEXT:     let fb: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_f32(f.add(4))
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<i8, 16> = <core::simd::Simd<i8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqaddq_s8(a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqaddq_s8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     let mut q: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqsubq_u16(u, w) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqsubq_u16".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     r = <core::simd::Simd<i8, 16>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vshlq_s8(a, core::arch::arm::vdupq_n_s8(-2i8)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vshlq_s8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     q = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vshlq_u16(u, core::arch::arm::vdupq_n_s16(3i16)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vshlq_u16".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     r = <core::simd::Simd<i8, 16>>::from(unsafe { core::arch::arm::vabsq_s8(a) });
// CHECK-NEXT:     dump(c"vabsq_s8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = <core::simd::Simd<i8, 16>>::from(unsafe { core::arch::arm::vmaxq_s8(a, b) });
// CHECK-NEXT:     dump(c"vmaxq_s8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     q = <core::simd::Simd<u16, 8>>::from(unsafe { core::arch::arm::vminq_u16(u, w) });
// CHECK-NEXT:     dump(c"vminq_u16".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     let mut m: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vmaxq_f32(fa, fb) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vmaxq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = <core::simd::Simd<f32, 4>>::from(unsafe { core::arch::arm::vminq_f32(fa, fb) });
// CHECK-NEXT:     dump(c"vminq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     let mut g: core::simd::Simd<u32, 4> = <core::simd::Simd<u32, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vcagtq_f32(fa, fb) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcagtq_f32".as_ptr(), core::ptr::addr_of_mut!(g) as *const (), 16i32);
// CHECK-NEXT:     let mut pm: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::poly8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::arm::vmul_p8(
// CHECK-NEXT:                 core::arch::arm::vreinterpret_p8_u8(core::arch::arm::vld1_u8(p)),
// CHECK-NEXT:                 core::arch::arm::vreinterpret_p8_u8(core::arch::arm::vld1_u8(p.add(8))),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_p8".as_ptr(), core::ptr::addr_of_mut!(pm) as *const (), 8i32);
// CHECK-NEXT:     let mut pl: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::poly16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::arm::vmull_p8(
// CHECK-NEXT:                 core::arch::arm::vreinterpret_p8_u8(core::arch::arm::vld1_u8(p)),
// CHECK-NEXT:                 core::arch::arm::vreinterpret_p8_u8(core::arch::arm::vld1_u8(p.add(8))),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmull_p8".as_ptr(), core::ptr::addr_of_mut!(pl) as *const (), 16i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut p: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     let mut f: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         p[i as usize] = (i * 37 * argc + 11) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         f[i as usize] = (((i - 3) * argc) as f32) * 1.5f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(p.as_mut_ptr() as *const u8, f.as_mut_ptr() as *const f32);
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
