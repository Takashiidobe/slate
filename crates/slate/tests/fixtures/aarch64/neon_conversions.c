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

__attribute__((noinline)) static void ops(const int *w, const double *d) {
  int32x4_t   i = vld1q_s32(w);
  float64x2_t g = vld1q_f64(d);
  float32x4_t f = vcvtq_f32_s32(i);               dump("vcvtq_f32_s32", &f, 16);
  float32x4_t fu = vcvtq_f32_u32(vreinterpretq_u32_s32(i)); dump("vcvtq_f32_u32", &fu, 16);
  int32x4_t   back = vcvtq_s32_f32(f);            dump("vcvtq_s32_f32", &back, 16);
  float64x2_t f64 = vcvtq_f64_s64(vmovl_s32(vget_low_s32(i))); dump("vcvtq_f64_s64", &f64, 16);
  int64x2_t   i64 = vcvtq_s64_f64(g);             dump("vcvtq_s64_f64", &i64, 16);
  float32x4_t fx = vcvtq_n_f32_s32(i, 8);         dump("vcvtq_n_f32_s32", &fx, 16);
  int32x4_t   ix = vcvtq_n_s32_f32(f, 4);         dump("vcvtq_n_s32_f32", &ix, 16);
  float32x2_t nar = vcvt_f32_f64(g);              dump("vcvt_f32_f64", &nar, 8);
  float64x2_t wid = vcvt_f64_f32(nar);            dump("vcvt_f64_f32", &wid, 16);
  float32x2_t odd = vcvtx_f32_f64(g);             dump("vcvtx_f32_f64", &odd, 8);
  printf("scalar %d %lld %u %d %d %d %d %.3f %.3f %.3f\n", vcvts_s32_f32((float)d[0]), (long long)vcvtd_s64_f64(d[1]),
         vcvts_u32_f32((float)d[1]), vcvtas_s32_f32((float)d[0]), vcvtms_s32_f32((float)d[0]), vcvtns_s32_f32((float)d[0]),
         vcvtps_s32_f32((float)d[0]), vcvts_f32_s32(w[1]), vcvtd_n_f64_s64(w[2], 3), vrndns_f32(2.5f));
}

int main(int argc, char **argv) {
  (void)argv;
  int    w[4] = {-7, 1000001, 33, -2147483647};
  double d[2] = {-2.5, 3.0e9};
  for (int k = 0; k < 4; k++)
    w[k] *= argc;
  d[0] *= argc;
  ops(w, d);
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
// CHECK-NEXT: fn ops(w: *const i32, d: *const f64) {
// CHECK-NEXT:     let i: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(w),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let g: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f64(d),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut f: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f32_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f32_s32".as_ptr(), core::ptr::addr_of_mut!(f) as *const (), 16i32);
// CHECK-NEXT:     let mut fu: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f32_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u32_s32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                 i,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f32_u32".as_ptr(), core::ptr::addr_of_mut!(fu) as *const (), 16i32);
// CHECK-NEXT:     let mut back: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s32_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     f,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_s32_f32".as_ptr(), core::ptr::addr_of_mut!(back) as *const (), 16i32);
// CHECK-NEXT:     let mut f64: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_f64_s64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vmovl_s32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                                     core::arch::aarch64::vget_low_s32(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                             i,
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_f64_s64".as_ptr(), core::ptr::addr_of_mut!(f64) as *const (), 16i32);
// CHECK-NEXT:     let mut i64: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_s64_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_s64_f64".as_ptr(), core::ptr::addr_of_mut!(i64) as *const (), 16i32);
// CHECK-NEXT:     let mut fx: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_n_f32_s32::<{ (8i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     i,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_n_f32_s32".as_ptr(), core::ptr::addr_of_mut!(fx) as *const (), 16i32);
// CHECK-NEXT:     let mut ix: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtq_n_s32_f32::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     f,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtq_n_s32_f32".as_ptr(), core::ptr::addr_of_mut!(ix) as *const (), 16i32);
// CHECK-NEXT:     let mut nar: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f32_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvt_f32_f64".as_ptr(), core::ptr::addr_of_mut!(nar) as *const (), 8i32);
// CHECK-NEXT:     let mut wid: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvt_f64_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     nar,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvt_f64_f32".as_ptr(), core::ptr::addr_of_mut!(wid) as *const (), 16i32);
// CHECK-NEXT:     let mut odd: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcvtx_f32_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     g,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcvtx_f32_f64".as_ptr(), core::ptr::addr_of_mut!(odd) as *const (), 8i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %d %lld %u %d %d %d %d %.3f %.3f %.3f\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vcvts_s32_f32(*d.add(0) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvtd_s64_f64(*d.add(1)) as i64,
// CHECK-NEXT:             core::arch::aarch64::vcvts_u32_f32(*d.add(1) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvtas_s32_f32(*d.add(0) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvtms_s32_f32(*d.add(0) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvtns_s32_f32(*d.add(0) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvtps_s32_f32(*d.add(0) as f32),
// CHECK-NEXT:             core::arch::aarch64::vcvts_f32_s32(*w.add(1)) as f64,
// CHECK-NEXT:             core::arch::aarch64::vcvtd_n_f64_s64::<{ (3i32) as i32 }>(*w.add(2) as i64),
// CHECK-NEXT:             core::arch::aarch64::vrndns_f32(2.5f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut w: [i32; 4] = [-7, 1000001, 33, -2147483647];
// CHECK-NEXT:     let mut d: [f64; 2] = [-2.5f64, 3.0e9f64];
// CHECK-NEXT:     for k in 0i32..4i32 {
// CHECK-NEXT:         w[k as usize] *= argc;
// CHECK-NEXT:     }
// CHECK-NEXT:     d[0] *= argc as f64;
// CHECK-NEXT:     ops(w.as_mut_ptr() as *const i32, d.as_mut_ptr() as *const f64);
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
