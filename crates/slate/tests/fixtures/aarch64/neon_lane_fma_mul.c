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

__attribute__((noinline)) static void ops(const float *f, const double *d) {
  float32x4_t a = vld1q_f32(f), b = vld1q_f32(f + 4);
  float32x2_t c = vld1_f32(f + 8);
  float64x2_t x = vld1q_f64(d), y = vld1q_f64(d + 2);
  float32x4_t r;
  float64x2_t g;
  r = vfmaq_lane_f32(a, b, c, 1);     dump("vfmaq_lane_f32", &r, 16);
  r = vfmsq_laneq_f32(a, b, a, 2);    dump("vfmsq_laneq_f32", &r, 16);
  g = vfmaq_laneq_f64(x, y, x, 1);    dump("vfmaq_laneq_f64", &g, 16);
  float32x2_t s = vfma_lane_f32(c, c, c, 0); dump("vfma_lane_f32", &s, 8);
  float64x1_t m = vmul_lane_f64(vget_low_f64(x), vget_high_f64(y), 0); dump("vmul_lane_f64", &m, 8);
  m = vmul_laneq_f64(vget_low_f64(y), x, 1); dump("vmul_laneq_f64", &m, 8);
  m = vmul_n_f64(vget_high_f64(x), d[3]);    dump("vmul_n_f64", &m, 8);
  printf("scalar %.4f %.4f %.4f\n", vfmas_lane_f32(f[0], f[1], c, 1), vfmad_laneq_f64(d[0], d[1], y, 0), vfmss_laneq_f32(f[2], f[3], b, 3));
}

int main(int argc, char **argv) {
  (void)argv;
  float  f[10];
  double d[4];
  for (int i = 0; i < 10; i++)
    f[i] = (float)(i * argc) * 0.75f - 2.0f;
  for (int i = 0; i < 4; i++)
    d[i] = (double)(i * argc) * 1.5 + 0.25;
  ops(f, d);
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
// CHECK-NEXT: fn ops(f: *const f32, d: *const f64) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(f.add(4)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vld1_f32(f.add(8)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let x: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f64(d),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let y: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f64(d.add(2)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmaq_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmaq_lane_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vfmsq_laneq_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmsq_laneq_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     let mut g: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vfmaq_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfmaq_laneq_f64".as_ptr(), core::ptr::addr_of_mut!(g) as *const (), 16i32);
// CHECK-NEXT:     let mut s: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vfma_lane_f32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vfma_lane_f32".as_ptr(), core::ptr::addr_of_mut!(s) as *const (), 8i32);
// CHECK-NEXT:     let mut m: core::simd::Simd<f64, 1> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                                 x,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_f64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                                 y,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_lane_f64".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 8i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_laneq_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_f64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                                 y,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     x,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_laneq_f64".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 8i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:             core::arch::aarch64::vmul_n_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 1>, core::arch::aarch64::float64x1_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float64x1_t, core::simd::Simd<f64, 1>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_high_f64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                                 x,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 *d.add(3),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmul_n_f64".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 8i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %.4f %.4f %.4f\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vfmas_lane_f32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 *f.add(0),
// CHECK-NEXT:                 *f.add(1),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     c,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::aarch64::vfmad_laneq_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 *d.add(0),
// CHECK-NEXT:                 *d.add(1),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     y,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vfmss_laneq_f32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 *f.add(2),
// CHECK-NEXT:                 *f.add(3),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut f: [f32; 10] = [0 as f32; 10];
// CHECK-NEXT:     let mut d: [f64; 4] = [0 as f64; 4];
// CHECK-NEXT:     for i in 0i32..10i32 {
// CHECK-NEXT:         f[i as usize] = ((i * argc) as f32) * 0.75f32 - 2.0f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         d[i as usize] = ((i * argc) as f64) * 1.5f64 + 0.25f64;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(f.as_mut_ptr() as *const f32, d.as_mut_ptr() as *const f64);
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
