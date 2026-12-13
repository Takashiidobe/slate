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
  uint8x8_t   a = vld1_u8(p), b = vld1_u8(p + 8);
  int16x8_t   s = vreinterpretq_s16_u8(vld1q_u8(p));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int16x8_t   l = vaddl_s8(vreinterpret_s8_u8(a), vreinterpret_s8_u8(b)); dump("vaddl_s8", &l, 16);
  uint8x8_t   r = vabd_u8(a, b);           dump("vabd_u8", &r, 8);
  r = vqadd_u8(a, b);                      dump("vqadd_u8", &r, 8);
  int16x8_t   q = vqshlq_n_s16(s, 3);      dump("vqshlq_n_s16", &q, 16);
  float32x4_t m = vmaxnmq_f32(fa, fb);     dump("vmaxnmq_f32", &m, 16);
  m = vfmaq_f32(fa, fb, fa);               dump("vfmaq_f32", &m, 16);
  uint8x8x2_t z = vzip_u8(a, b);           dump("vzip_u8", &z, 16);
  printf("reduce %u %.2f %d\n", vaddv_u8(a), vmaxvq_f32(fa), vminvq_s16(s));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[16];
  float         f[8];
  for (int i = 0; i < 16; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    f[i] = (float)((i - 3) * argc) * 1.5f;
  ops(p, f);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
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
// CHECK-NEXT:     let a: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8(p.add(8)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_s16_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let fa: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let fb: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f.add(4)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut l: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vaddl_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpret_s8_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpret_s8_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vaddl_s8".as_ptr(), core::ptr::addr_of_mut!(l) as *const (), 16i32);
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vabd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vabd_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqadd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqadd_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     let mut q: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshlq_n_s16::<{ 3i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshlq_n_s16".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     let mut m: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmaxnmq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmaxnmq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmaq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmaq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     let mut z: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vzip_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vzip_u8".as_ptr(), core::ptr::addr_of_mut!(z) as *const (), 16i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce %u %.2f %d\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddv_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vminvq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut p: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     let mut f: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..16i32 {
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
