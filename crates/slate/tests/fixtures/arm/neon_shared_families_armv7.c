#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[64];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  uint8x8_t   a = vld1_u8(p), b = vld1_u8(p + 8);
  int16x8_t   s = vreinterpretq_s16_u8(vld1q_u8(p)), t = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  uint8x8_t   r8 = vabd_u8(a, b);               dump("vabd_u8", &r8, 8);
  r8 = vhadd_u8(a, b);                          dump("vhadd_u8", &r8, 8);
  r8 = vpadd_u8(a, b);                          dump("vpadd_u8", &r8, 8);
  r8 = vcnt_u8(a);                              dump("vcnt_u8", &r8, 8);
  int16x8_t   r16 = vqshlq_s16(s, t);           dump("vqshlq_s16", &r16, 16);
  r16 = vqdmulhq_s16(s, t);                     dump("vqdmulhq_s16", &r16, 16);
  r16 = vrshrq_n_s16(s, 3);                     dump("vrshrq_n_s16", &r16, 16);
  r16 = vsraq_n_s16(s, t, 2);                   dump("vsraq_n_s16", &r16, 16);
  int8x8_t    n8 = vqshrn_n_s16(s, 4);          dump("vqshrn_n_s16", &n8, 8);
  uint8x8x2_t z = vzip_u8(a, b);                dump("vzip_u8", &z, 16);
  r8 = vtbl2_u8(z, vand_u8(b, vdup_n_u8(15)));  dump("vtbl2_u8", &r8, 8);
  uint8x8x3_t l3 = vld3_u8(p);                  dump("vld3_u8", &l3, 24);
  uint8x8x2_t d2 = vld2_dup_u8(p + 3);          dump("vld2_dup_u8", &d2, 16);
  uint32x4_t  m = vtstq_u32(vreinterpretq_u32_s16(s), vreinterpretq_u32_s16(t)); dump("vtstq_u32", &m, 16);
  m = vcageq_f32(fa, fb);                       dump("vcageq_f32", &m, 16);
  float32x4_t e = vrecpeq_f32(fb);              dump("vrecpeq_f32", &e, 16);
  e = vcvtq_n_f32_s32(vreinterpretq_s32_s16(s), 8); dump("vcvtq_n_f32_s32", &e, 16);
  e = vcvtq_f32_s32(vreinterpretq_s32_s16(t));  dump("vcvtq_f32_s32", &e, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f + 0.25f;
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut b: [u8; 64] = [0u8; 64];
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
// CHECK-NEXT:     let a: core::arch::arm::uint8x8_t = unsafe { core::arch::arm::vld1_u8(p) };
// CHECK-NEXT:     let b: core::arch::arm::uint8x8_t = unsafe { core::arch::arm::vld1_u8(p.add(8)) };
// CHECK-NEXT:     let s: core::arch::arm::int16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s16_u8(core::arch::arm::vld1q_u8(p))
// CHECK-NEXT:     };
// CHECK-NEXT:     let t: core::arch::arm::int16x8_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vreinterpretq_s16_u8(core::arch::arm::vld1q_u8(p.add(16)))
// CHECK-NEXT:     };
// CHECK-NEXT:     let fa: core::arch::arm::float32x4_t = unsafe { core::arch::arm::vld1q_f32(f) };
// CHECK-NEXT:     let fb: core::arch::arm::float32x4_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1q_f32(f.add(4))
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r8: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vabd_u8(a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vabd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r8 = <core::simd::Simd<u8, 8>>::from(unsafe { core::arch::arm::vhadd_u8(a, b) });
// CHECK-NEXT:     dump(c"vhadd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r8 = <core::simd::Simd<u8, 8>>::from(unsafe { core::arch::arm::vpadd_u8(a, b) });
// CHECK-NEXT:     dump(c"vpadd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r8 = <core::simd::Simd<u8, 8>>::from(unsafe { core::arch::arm::vcnt_u8(a) });
// CHECK-NEXT:     dump(c"vcnt_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     let mut r16: core::simd::Simd<i16, 8> = <core::simd::Simd<i16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqshlq_s16(s, t) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqshlq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = <core::simd::Simd<i16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqdmulhq_s16(s, t) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqdmulhq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = <core::simd::Simd<i16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vrshrq_n_s16::<{ 3i32 }>(s) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vrshrq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = <core::simd::Simd<i16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vsraq_n_s16::<{ 2i32 }>(s, t) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vsraq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     let mut n8: core::simd::Simd<i8, 8> = <core::simd::Simd<i8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqshrn_n_s16::<{ 4i32 }>(s) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(n8) as *const (), 8i32);
// CHECK-NEXT:     let mut z: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::arm::vzip_u8(a, b),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vzip_u8".as_ptr(), core::ptr::addr_of_mut!(z) as *const (), 16i32);
// CHECK-NEXT:     r8 = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vtbl2_u8(
// CHECK-NEXT:                 core::mem::transmute::<uint8x8x2_t, core::arch::arm::uint8x8x2_t>(z),
// CHECK-NEXT:                 core::arch::arm::vand_u8(b, core::arch::arm::vdup_n_u8(15u8)),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vtbl2_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     let mut l3: uint8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint8x8x3_t, uint8x8x3_t>(
// CHECK-NEXT:             core::arch::arm::vld3_u8(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_u8".as_ptr(), core::ptr::addr_of_mut!(l3) as *const (), 24i32);
// CHECK-NEXT:     let mut d2: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::arm::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::arm::vld2_dup_u8(p.add(3)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_dup_u8".as_ptr(), core::ptr::addr_of_mut!(d2) as *const (), 16i32);
// CHECK-NEXT:     let mut m: core::simd::Simd<u32, 4> = <core::simd::Simd<u32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vtstq_u32(
// CHECK-NEXT:                 core::arch::arm::vreinterpretq_u32_s16(s),
// CHECK-NEXT:                 core::arch::arm::vreinterpretq_u32_s16(t),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vtstq_u32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = <core::simd::Simd<u32, 4>>::from(unsafe { core::arch::arm::vcageq_f32(fa, fb) });
// CHECK-NEXT:     dump(c"vcageq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     let mut e: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vrecpeq_f32(fb) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vrecpeq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vcvtq_n_f32_s32::<{ 8i32 }>(
// CHECK-NEXT:                 core::arch::arm::vreinterpretq_s32_s16(s),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcvtq_n_f32_s32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::arm::vcvtq_f32_s32(core::arch::arm::vreinterpretq_s32_s16(t))
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vcvtq_f32_s32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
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
// CHECK-NEXT:         f[i as usize] = (((i - 3) * argc) as f32) * 1.5f32 + 0.25f32;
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
