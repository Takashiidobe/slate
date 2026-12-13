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
  uint8x8_t   a8 = vld1_u8(p), b8 = vld1_u8(p + 8);
  int16x8_t   a16 = vreinterpretq_s16_u8(vld1q_u8(p)), b16 = vreinterpretq_s16_u8(vld1q_u8(p + 16));
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  uint8x8_t   r8;
  int16x8_t   r16;
  float32x4_t rf;
  r8 = vabd_u8(a8, b8);                   dump("vabd_u8", &r8, 8);
  rf = vabdq_f32(fa, fb);                 dump("vabdq_f32", &rf, 16);
  r8 = vhadd_u8(a8, b8);                  dump("vhadd_u8", &r8, 8);
  r16 = vhsubq_s16(a16, b16);             dump("vhsubq_s16", &r16, 16);
  r8 = vrhadd_u8(a8, b8);                 dump("vrhadd_u8", &r8, 8);
  r8 = vpadd_u8(a8, b8);                  dump("vpadd_u8", &r8, 8);
  r16 = vpmaxq_s16(a16, b16);             dump("vpmaxq_s16", &r16, 16);
  rf = vpminq_f32(fa, fb);                dump("vpminq_f32", &rf, 16);
  rf = vpmaxnmq_f32(fa, fb);              dump("vpmaxnmq_f32", &rf, 16);
  int32x4_t w = vpaddlq_s16(a16);         dump("vpaddlq_s16", &w, 16);
  w = vpadalq_s16(w, b16);                dump("vpadalq_s16", &w, 16);
  int8x8_t n = vaddhn_s16(a16, b16);      dump("vaddhn_s16", &n, 8);
  n = vrsubhn_s16(a16, b16);              dump("vrsubhn_s16", &n, 8);
  r8 = vcnt_u8(a8);                       dump("vcnt_u8", &r8, 8);
  r16 = vclzq_s16(a16);                   dump("vclzq_s16", &r16, 16);
  r16 = vclsq_s16(a16);                   dump("vclsq_s16", &r16, 16);
  r8 = vrbit_u8(a8);                      dump("vrbit_u8", &r8, 8);
  poly8x8_t px = vadd_p8(vreinterpret_p8_u8(a8), vreinterpret_p8_u8(b8)); dump("vadd_p8", &px, 8);
  printf("scalar %.2f %lld %.2f\n", vpadds_f32(vget_low_f32(fa)), (long long)vpaddd_s64(vreinterpretq_s64_s16(a16)), vpmaxs_f32(vget_low_f32(fb)));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[32];
  float         floats[8];
  for (int i = 0; i < 32; i++)
    bytes[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 8; i++)
    floats[i] = (float)(i * argc) * 1.25f - 3.0f;
  ops(bytes, floats);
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
// CHECK-NEXT: fn ops(p: &[u8], f: &[f32]) {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<u8, 8>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 (p.as_ptr() as *mut core::simd::Simd<u8, 8>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let a8: core::simd::Simd<u8, 8> = [[V_0]];
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<u8, 8>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 (p.as_ptr().add(8) as *mut core::simd::Simd<u8, 8>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let b8: core::simd::Simd<u8, 8> = [[V_1]];
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (p.as_ptr() as *mut core::simd::Simd<u8, 16>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let a16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_s16_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     [[V_2]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (p.as_ptr().add(16) as *mut core::simd::Simd<u8, 16>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     let b16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_s16_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     [[V_3]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_4:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_4]] = __ret;
// CHECK-NEXT:     let fa: core::simd::Simd<f32, 4> = [[V_4]];
// CHECK-NEXT:     let mut [[V_5:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr().add(4) as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_5]] = __ret;
// CHECK-NEXT:     let fb: core::simd::Simd<f32, 4> = [[V_5]];
// CHECK-NEXT:     let mut r8: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vabd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vabd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     let mut rf: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vabdq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vabdq_f32".as_ptr(), core::ptr::addr_of_mut!(rf) as *const (), 16i32);
// CHECK-NEXT:     r8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vhadd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vhadd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     let mut r16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vhsubq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vhsubq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrhadd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrhadd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpadd_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpadd_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vpmaxq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpmaxq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     rf = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpminq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpminq_f32".as_ptr(), core::ptr::addr_of_mut!(rf) as *const (), 16i32);
// CHECK-NEXT:     rf = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpmaxnmq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpmaxnmq_f32".as_ptr(), core::ptr::addr_of_mut!(rf) as *const (), 16i32);
// CHECK-NEXT:     let mut w: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpaddlq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpaddlq_s16".as_ptr(), core::ptr::addr_of_mut!(w) as *const (), 16i32);
// CHECK-NEXT:     w = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vpadalq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     w,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vpadalq_s16".as_ptr(), core::ptr::addr_of_mut!(w) as *const (), 16i32);
// CHECK-NEXT:     let mut n: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vaddhn_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vaddhn_s16".as_ptr(), core::ptr::addr_of_mut!(n) as *const (), 8i32);
// CHECK-NEXT:     n = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrsubhn_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsubhn_s16".as_ptr(), core::ptr::addr_of_mut!(n) as *const (), 8i32);
// CHECK-NEXT:     r8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vcnt_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcnt_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vclzq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vclzq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r16 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vclsq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vclsq_s16".as_ptr(), core::ptr::addr_of_mut!(r16) as *const (), 16i32);
// CHECK-NEXT:     r8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrbit_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrbit_u8".as_ptr(), core::ptr::addr_of_mut!(r8) as *const (), 8i32);
// CHECK-NEXT:     let mut px: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vadd_p8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpret_p8_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                 a8,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::poly8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::poly8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpret_p8_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                 b8,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vadd_p8".as_ptr(), core::ptr::addr_of_mut!(px) as *const (), 8i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %.2f %lld %.2f\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vpadds_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 fa,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vpaddd_s64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_s64_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a16,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i64,
// CHECK-NEXT:             core::arch::aarch64::vpmaxs_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 fb,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut bytes: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     let mut floats: [f32; 8] = [0 as f32; 8];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         bytes[i as usize] = (i * 37 * argc + 11) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         floats[i as usize] = ((i * argc) as f32) * 1.25f32 - 3.0f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(bytes.as_slice(), floats.as_slice());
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
