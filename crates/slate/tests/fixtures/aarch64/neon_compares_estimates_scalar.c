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

__attribute__((noinline)) static void ops(const float *f, const int *w) {
  float32x4_t fa = vld1q_f32(f), fb = vld1q_f32(f + 4);
  int32x4_t   ia = vld1q_s32(w), ib = vld1q_s32(w + 4);
  uint32x4_t  m;
  m = vceqzq_f32(fa);                      dump("vceqzq_f32", &m, 16);
  m = vcgezq_s32(ia);                      dump("vcgezq_s32", &m, 16);
  m = vcgtzq_f32(fa);                      dump("vcgtzq_f32", &m, 16);
  m = vclezq_s32(ia);                      dump("vclezq_s32", &m, 16);
  m = vcltzq_f32(fb);                      dump("vcltzq_f32", &m, 16);
  m = vtstq_s32(ia, ib);                   dump("vtstq_s32", &m, 16);
  m = vcageq_f32(fa, fb);                  dump("vcageq_f32", &m, 16);
  m = vcaltq_f32(fa, fb);                  dump("vcaltq_f32", &m, 16);
  float32x4_t e;
  e = vrecpeq_f32(fb);                     dump("vrecpeq_f32", &e, 16);
  e = vrsqrteq_f32(vabsq_f32(fb));         dump("vrsqrteq_f32", &e, 16);
  e = vrecpsq_f32(fa, fb);                 dump("vrecpsq_f32", &e, 16);
  e = vrsqrtsq_f32(fa, fb);                dump("vrsqrtsq_f32", &e, 16);
  e = vmulxq_f32(fa, fb);                  dump("vmulxq_f32", &e, 16);
  uint32x4_t ue = vrecpeq_u32(vreinterpretq_u32_s32(ia)); dump("vrecpeq_u32", &ue, 16);
  long long x = w[0] * 99991LL, y = w[1] * -77LL;
  printf("scalar %llu %llu %llu %u %u %lld %lld %lld %lld %llu\n", (unsigned long long)vceqd_s64(x, x), (unsigned long long)vcgtd_s64(x, y),
         (unsigned long long)vceqzd_s64(y), vcges_f32(f[0], f[1]), vcagts_f32(f[2], f[3]), (long long)vabsd_s64(y),
         (long long)vnegd_s64(x), (long long)vaddd_s64(x, y), (long long)vshld_s64(x, -3), (unsigned long long)vtstd_s64(x, y));
  printf("scalar_fp %.6f %.6f %.6f\n", vrecpes_f32(f[5]), vrsqrted_f64(9.0 * w[2] * w[2] + 1.0), vmulxd_f64(f[6], f[7]));
}

int main(int argc, char **argv) {
  (void)argv;
  float f[8] = {0.0f, 2.5f, -1.0f, 0.0f, 4.0f, -0.5f, 3.0f, 8.0f};
  int   w[8];
  for (int i = 0; i < 8; i++) {
    f[i] *= (float)argc;
    w[i] = (i - 3) * 12345 * argc;
  }
  ops(f, w);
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
// CHECK-NEXT: fn ops(f: &[f32], w: &[i32]) {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr() as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let fa: core::simd::Simd<f32, 4> = [[V_0]];
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<f32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (f.as_ptr().add(4) as *mut core::simd::Simd<f32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let fb: core::simd::Simd<f32, 4> = [[V_1]];
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<i32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (w.as_ptr() as *mut core::simd::Simd<i32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let ia: core::simd::Simd<i32, 4> = [[V_2]];
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: core::simd::Simd<i32, 4>;
// CHECK-NEXT:     let __ret: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 (w.as_ptr().add(4) as *mut core::simd::Simd<i32, 4>).read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     let ib: core::simd::Simd<i32, 4> = [[V_3]];
// CHECK-NEXT:     let mut m: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vceqzq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vceqzq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcgezq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcgezq_s32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcgtzq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcgtzq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vclezq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vclezq_s32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcltzq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcltzq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vtstq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ib,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtstq_s32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcageq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcageq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     m = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcaltq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vcaltq_f32".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 16i32);
// CHECK-NEXT:     let mut e: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrecpeq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrecpeq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrsqrteq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vabsq_f32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                 fb,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsqrteq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrecpsq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrecpsq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrsqrtsq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsqrtsq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     e = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmulxq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmulxq_f32".as_ptr(), core::ptr::addr_of_mut!(e) as *const (), 16i32);
// CHECK-NEXT:     let mut ue: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vrecpeq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u32_s32(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                                 ia,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrecpeq_u32".as_ptr(), core::ptr::addr_of_mut!(ue) as *const (), 16i32);
// CHECK-NEXT:     let x: i64 = (w[0] as i64) * 99991;
// CHECK-NEXT:     let y: i64 = (w[1] as i64) * -77;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %llu %llu %llu %u %u %lld %lld %lld %lld %llu\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vceqd_s64(x, x) as u64,
// CHECK-NEXT:             core::arch::aarch64::vcgtd_s64(x, y) as u64,
// CHECK-NEXT:             core::arch::aarch64::vceqzd_s64(y) as u64,
// CHECK-NEXT:             core::arch::aarch64::vcges_f32(f[0], f[1]),
// CHECK-NEXT:             core::arch::aarch64::vcagts_f32(f[2], f[3]),
// CHECK-NEXT:             core::arch::aarch64::vabsd_s64(y) as i64,
// CHECK-NEXT:             core::arch::aarch64::vnegd_s64(x) as i64,
// CHECK-NEXT:             core::arch::aarch64::vaddd_s64(x, y) as i64,
// CHECK-NEXT:             core::arch::aarch64::vshld_s64(x, -3i64) as i64,
// CHECK-NEXT:             core::arch::aarch64::vtstd_s64(x, y) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar_fp %.6f %.6f %.6f\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vrecpes_f32(f[5]) as f64,
// CHECK-NEXT:             core::arch::aarch64::vrsqrted_f64(
// CHECK-NEXT:                 9.0f64 * (w[2] as f64) * (w[2] as f64) + 1.0f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vmulxd_f64(f[6] as f64, f[7] as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut f: [f32; 8] = [
// CHECK-NEXT:         0.0f32, 2.5f32, -1.0f32, 0.0f32, 4.0f32, -0.5f32, 3.0f32, 8.0f32,
// CHECK-NEXT:     ];
// CHECK-NEXT:     let mut w: [i32; 8] = [0i32; 8];
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         f[i as usize] *= argc as f32;
// CHECK-NEXT:         w[i as usize] = (i - 3) * 12345 * argc;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(f.as_slice(), w.as_slice());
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
