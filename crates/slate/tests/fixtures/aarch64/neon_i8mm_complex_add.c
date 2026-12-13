/* { dg-options "-march=armv8.6-a+i8mm+fp16" } */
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
  uint8x16_t u = vld1q_u8(p);
  int8x16_t  s = vreinterpretq_s8_u8(vld1q_u8(p + 16));
  int32x4_t  r = vusdotq_s32(vdupq_n_s32(1), u, s);   dump("vusdotq_s32", &r, 16);
  int32x2_t  r2 = vusdot_s32(vdup_n_s32(2), vget_low_u8(u), vget_low_s8(s)); dump("vusdot_s32", &r2, 8);
  r = vusmmlaq_s32(vdupq_n_s32(0), u, s);             dump("vusmmlaq_s32", &r, 16);
  r = vmmlaq_s32(vdupq_n_s32(3), s, s);               dump("vmmlaq_s32", &r, 16);
  uint32x4_t ur = vmmlaq_u32(vdupq_n_u32(0), u, u);   dump("vmmlaq_u32", &ur, 16);
  float32x4_t a = vld1q_f32(f), b = vld1q_f32(f + 4);
  float32x4_t c = vcaddq_rot90_f32(a, b);             dump("vcaddq_rot90_f32", &c, 16);
  c = vcaddq_rot270_f32(a, b);                        dump("vcaddq_rot270_f32", &c, 16);
  float32x2_t c2 = vcadd_rot90_f32(vget_low_f32(a), vget_high_f32(b)); dump("vcadd_rot90_f32", &c2, 8);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[32];
  float         f[8];
  for (int i = 0; i < 32; i++)
    p[i] = (unsigned char)(i * 23 * argc + 7);
  for (int i = 0; i < 8; i++)
    f[i] = (float)(i * argc) - 2.5f;
  ops(p, f);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(stdarch_neon_fcma)]
// CHECK-NEXT: #![feature(stdarch_neon_i8mm)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.6-a+i8mm+fp16" }
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,fhm,fp16,frintts,i8mm,jsconv,lse,rcpc,rdm")]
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
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,fhm,fp16,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn ops(p: &[u8], f: &[f32]) {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (p.as_ptr() as *mut core::simd::Simd<u8, 16>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let u: core::simd::Simd<u8, 16> = [[V_0]];
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (p.as_ptr().add(16) as *mut core::simd::Simd<u8, 16>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let s: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_s8_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vusdotq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s32(1i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     u,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vusdotq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r2: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vusdot_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vdup_n_s32(2i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                                 u,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                                 s,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vusdot_s32".as_ptr(), core::ptr::addr_of_mut!(r2) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vusmmlaq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s32(0i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     u,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vusmmlaq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmmlaq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s32(3i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vmmlaq_s32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut ur: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmmlaq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_u32(0u32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     u,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     u,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vmmlaq_u32".as_ptr(), core::ptr::addr_of_mut!(ur) as *const (), 16i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = [[V_2]];
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr().add(4) as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = [[V_3]];
// CHECK-NEXT:     let mut c: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcaddq_rot90_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcaddq_rot90_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(c) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     c = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcaddq_rot270_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"vcaddq_rot270_f32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(c) as *const (),
// CHECK-NEXT:             16i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut c2: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcadd_rot90_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         dump(c"vcadd_rot90_f32".as_ptr(), core::ptr::addr_of_mut!(c2) as *const (), 8i32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bf16,bti,crc,dotprod,fcma,fhm,fp16,frintts,i8mm,jsconv,lse,rcpc,rdm")]
// CHECK-NEXT: unsafe fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut p: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     let mut f: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         p[i as usize] = (i * 23 * argc + 7) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         f[i as usize] = ((i * argc) as f32) - 2.5f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { ops(p.as_slice(), f.as_slice()) };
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
