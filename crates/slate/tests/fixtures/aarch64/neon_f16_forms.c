/* { dg-options "-march=armv8.2-a+fp16" } */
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

__attribute__((target("fp16fml"), noinline)) static void ops(const float *f) {
  float16x8_t a = vcvt_high_f16_f32(vcvt_f16_f32(vld1q_f32(f)), vld1q_f32(f + 4));
  float16x8_t b = vcvt_high_f16_f32(vcvt_f16_f32(vld1q_f32(f + 8)), vld1q_f32(f + 12));
  float16x8_t r;
  r = vabdq_f16(a, b);                  dump("vabdq_f16", &r, 16);
  uint16x8_t m = vcgezq_f16(a);         dump("vcgezq_f16", &m, 16);
  m = vcageq_f16(a, b);                 dump("vcageq_f16", &m, 16);
  int16x8_t i = vcvtq_s16_f16(a);       dump("vcvtq_s16_f16", &i, 16);
  r = vcvtq_f16_s16(i);                 dump("vcvtq_f16_s16", &r, 16);
  i = vcvtnq_s16_f16(b);                dump("vcvtnq_s16_f16", &i, 16);
  r = vrecpeq_f16(b);                   dump("vrecpeq_f16", &r, 16);
  r = vmulxq_f16(a, b);                 dump("vmulxq_f16", &r, 16);
  float16x4_t p = vpadd_f16(vget_low_f16(a), vget_high_f16(b)); dump("vpadd_f16", &p, 8);
  float16x8x2_t z = vzipq_f16(a, b);    dump("vzipq_f16", &z.val[0], 16);
  r = vfmaq_laneq_f16(a, b, a, 3);      dump("vfmaq_laneq_f16", &r, 16);
  float32x4_t w = vfmlalq_low_f16(vld1q_f32(f), a, b); dump("vfmlalq_low_f16", &w, 16);
  w = vfmlslq_high_f16(vld1q_f32(f + 4), a, b); dump("vfmlslq_high_f16", &w, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  float f[16];
  for (int i = 0; i < 16; i++)
    f[i] = (float)((i - 7) * argc) * 0.625f;
  ops(f);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.2-a+fp16" }
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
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
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm,fhm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn ops(f: *const f32) {
// CHECK-NEXT:     let a: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_high_f16_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vcvt_f16_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                                     core::arch::aarch64::vld1q_f32(f),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_f32(f.add(4)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_high_f16_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vcvt_f16_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                                     core::arch::aarch64::vld1q_f32(f.add(8)),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_f32(f.add(12)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vabdq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vabdq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut m: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcgezq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcgezq_f16".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcageq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcageq_f16".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut i: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcvtq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(i) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcvtq_f16_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     i = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtnq_s16_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcvtnq_s16_f16".as_ptr(), core::ptr::addr_of_mut!(i) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrecpeq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vrecpeq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vmulxq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vmulxq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut p: core::simd::Simd<f16, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpadd_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 4>, core::arch::aarch64::float16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float16x4_t, core::simd::Simd<f16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_f16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vpadd_f16".as_ptr(), core::ptr::addr_of_mut!(p) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut z: float16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8x2_t, float16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vzipq_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vzipq_f16".as_ptr(), z.val.as_mut_ptr().add(0) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float16x8_t, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vfmaq_laneq_f16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vfmaq_laneq_f16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut w: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlalq_low_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_f32(f),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vfmlalq_low_f16".as_ptr(), core::ptr::addr_of_mut!(w) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     w = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmlslq_high_f16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_f32(f.add(4)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::aarch64::float16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vfmlslq_high_f16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(w) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fp16,lse,rdm")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut f: [f32; 16] = [0 as f32; 16];
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         f[i as usize] = (((i - 7) * argc) as f32) * 0.625f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { ops(f.as_mut_ptr() as *const f32) };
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
