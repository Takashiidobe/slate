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

__attribute__((noinline)) static void ops(const short *s, const int *w) {
  int16x8_t a = vld1q_s16(s), b = vld1q_s16(s + 8);
  int32x4_t x = vld1q_s32(w), y = vld1q_s32(w + 4);
  int16x8_t r16;
  int32x4_t r32;
  r16 = vqshlq_s16(a, vdupq_n_s16(3));            dump("vqshlq_s16", &r16, 16);
  r16 = vqrshlq_s16(a, vdupq_n_s16(-2));          dump("vqrshlq_s16", &r16, 16);
  r16 = vrshlq_s16(a, vdupq_n_s16(-3));           dump("vrshlq_s16", &r16, 16);
  r16 = vqabsq_s16(a);                            dump("vqabsq_s16", &r16, 16);
  r16 = vqnegq_s16(a);                            dump("vqnegq_s16", &r16, 16);
  int8x8_t  n8 = vqmovn_s16(a);                   dump("vqmovn_s16", &n8, 8);
  uint8x8_t u8 = vqmovun_s16(b);                  dump("vqmovun_s16", &u8, 8);
  uint16x8_t us = vsqaddq_u16(vreinterpretq_u16_s16(a), b); dump("vsqaddq_u16", &us, 16);
  r16 = vuqaddq_s16(a, vreinterpretq_u16_s16(b)); dump("vuqaddq_s16", &r16, 16);
  r16 = vqdmulhq_s16(a, b);                       dump("vqdmulhq_s16", &r16, 16);
  r32 = vqrdmulhq_s32(x, y);                      dump("vqrdmulhq_s32", &r32, 16);
  r32 = vqdmull_s16(vget_low_s16(a), vget_low_s16(b)); dump("vqdmull_s16", &r32, 16);
  r32 = vqdmlal_s16(x, vget_low_s16(a), vget_low_s16(b)); dump("vqdmlal_s16", &r32, 16);
  r32 = vqdmlsl_s16(x, vget_high_s16(a), vget_high_s16(b)); dump("vqdmlsl_s16", &r32, 16);
  r16 = vqdmulhq_laneq_s16(a, b, 3);              dump("vqdmulhq_laneq_s16", &r16, 16);
  r32 = vqrdmulhq_lane_s32(x, vget_low_s32(y), 1); dump("vqrdmulhq_lane_s32", &r32, 16);
  printf("scalar %d %d %d %lld %d %d %d\n", vqaddb_s8(100, (int8_t)s[0]), vqsubh_s16(s[1], 30000), vqabss_s32(w[0]),
         (long long)vqshld_s64(w[1], 40), vqmovns_s32(w[2]), vqdmulhs_s32(w[3], w[4]), vqrshls_s32(w[5], -4));
}

int main(int argc, char **argv) {
  (void)argv;
  short s[16];
  int   w[8];
  for (int i = 0; i < 16; i++)
    s[i] = (short)((i - 8) * 4111 * argc);
  for (int i = 0; i < 8; i++)
    w[i] = (i - 4) * 536870911 * argc;
  ops(s, w);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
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
// CHECK-NEXT: fn ops(s: *const i16, w: *const i32) {
// CHECK-NEXT:     let a: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16(s),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16(s.add(8)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let x: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(w),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let y: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(w.add(4)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshlq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s16(3i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshlq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshlq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s16(-2i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrshlq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrshlq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vdupq_n_s16(-3i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshlq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqabsq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqabsq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqnegq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqnegq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     let mut n8: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqmovn_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqmovn_s16".as_ptr(), core::ptr::addr_of_mut!(n8) as *const (), 8i32);
// CHECK-NEXT:     let mut u8: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqmovun_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqmovun_s16".as_ptr(), core::ptr::addr_of_mut!(u8) as *const (), 8i32);
// CHECK-NEXT:     let mut us: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vsqaddq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u16_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsqaddq_u16".as_ptr(), core::ptr::addr_of_mut!(us) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vuqaddq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u16_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vuqaddq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmulhq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmulhq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     let mut r32: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqrdmulhq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrdmulhq_s32".as_ptr(), core::ptr::addr_of_mut!(r32) as *const (), 16i32);
// CHECK-NEXT:     r32 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmull_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmull_s16".as_ptr(), core::ptr::addr_of_mut!(r32) as *const (), 16i32);
// CHECK-NEXT:     r32 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmlal_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmlal_s16".as_ptr(), core::ptr::addr_of_mut!(r32) as *const (), 16i32);
// CHECK-NEXT:     r32 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmlsl_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqdmlsl_s16".as_ptr(), core::ptr::addr_of_mut!(r32) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqdmulhq_laneq_s16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqdmulhq_laneq_s16".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r16) as *const (),
// CHECK-NEXT:         16i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     r32 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqrdmulhq_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                 y,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"vqrdmulhq_lane_s32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(r32) as *const (),
// CHECK-NEXT:         16i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %d %d %d %lld %d %d %d\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vqaddb_s8(100i8, *s.add(0) as i8) as i32,
// CHECK-NEXT:             core::arch::aarch64::vqsubh_s16(*s.add(1), 30000i16) as i32,
// CHECK-NEXT:             core::arch::aarch64::vqabss_s32(*w.add(0)),
// CHECK-NEXT:             core::arch::aarch64::vqshld_s64(*w.add(1) as i64, 40i64) as i64,
// CHECK-NEXT:             core::arch::aarch64::vqmovns_s32(*w.add(2)) as i32,
// CHECK-NEXT:             core::arch::aarch64::vqdmulhs_s32(*w.add(3), *w.add(4)),
// CHECK-NEXT:             core::arch::aarch64::vqrshls_s32(*w.add(5), -4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut s: [i16; 16] = [0i16; 16];
// CHECK-NEXT:     let mut w: [i32; 8] = [0i32; 8];
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         s[i as usize] = ((i - 8) * 4111 * argc) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         w[i as usize] = (i - 4) * 536870911 * argc;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(s.as_mut_ptr() as *const i16, w.as_mut_ptr() as *const i32);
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
