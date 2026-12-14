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
  float32x2_t fa = vld1_f32(f), fb = vld1_f32(f + 2);
  float32x2_t r = vadd_f32(fa, fb);           dump("vadd_f32", &r, 8);
  uint8x8_t   q = vqadd_u8(a, b);             dump("vqadd_u8", &q, 8);
  q = vabd_u8(a, b);                          dump("vabd_u8", &q, 8);
  int8x8_t    s = vabs_s8(vreinterpret_s8_u8(a)); dump("vabs_s8", &s, 8);
  q = vshr_n_u8(a, 3);                        dump("vshr_n_u8", &q, 8);
  q = vsra_n_u8(a, b, 2);                     dump("vsra_n_u8", &q, 8);
  q = vmla_u8(a, b, a);                       dump("vmla_u8", &q, 8);
  uint16x8_t  l = vmovl_u8(a);                dump("vmovl_u8", &l, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char p[16];
  float         f[4];
  for (int i = 0; i < 16; i++)
    p[i] = (unsigned char)(i * 37 * argc + 11);
  for (int i = 0; i < 4; i++)
    f[i] = (float)((i - 1) * argc) * 1.5f;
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
// CHECK-NEXT:     let a: core::arch::arm::uint8x8_t = unsafe { core::arch::arm::vld1_u8(p) };
// CHECK-NEXT:     let b: core::arch::arm::uint8x8_t = unsafe { core::arch::arm::vld1_u8(p.add(8)) };
// CHECK-NEXT:     let fa: core::arch::arm::float32x2_t = unsafe { core::arch::arm::vld1_f32(f) };
// CHECK-NEXT:     let fb: core::arch::arm::float32x2_t = unsafe {
// CHECK-NEXT:         core::arch::arm::vld1_f32(f.add(2))
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f32, 2> = <core::simd::Simd<f32, 2>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vadd_f32(fa, fb) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vadd_f32".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     let mut q: core::simd::Simd<u8, 8> = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vqadd_u8(a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vqadd_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 8i32);
// CHECK-NEXT:     q = <core::simd::Simd<u8, 8>>::from(unsafe { core::arch::arm::vabd_u8(a, b) });
// CHECK-NEXT:     dump(c"vabd_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 8i32);
// CHECK-NEXT:     let mut s: core::simd::Simd<i8, 8> = <core::simd::Simd<i8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vabs_s8(core::arch::arm::vreinterpret_s8_u8(a)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vabs_s8".as_ptr(), core::ptr::addr_of_mut!(s) as *const (), 8i32);
// CHECK-NEXT:     q = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vshr_n_u8::<{ 3i32 }>(a) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vshr_n_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 8i32);
// CHECK-NEXT:     q = <core::simd::Simd<u8, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vsra_n_u8::<{ 2i32 }>(a, b) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vsra_n_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 8i32);
// CHECK-NEXT:     q = <core::simd::Simd<u8, 8>>::from(unsafe { core::arch::arm::vmla_u8(a, b, a) });
// CHECK-NEXT:     dump(c"vmla_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 8i32);
// CHECK-NEXT:     let mut l: core::simd::Simd<u16, 8> = <core::simd::Simd<u16, 8>>::from(
// CHECK-NEXT:         unsafe { core::arch::arm::vmovl_u8(a) },
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"vmovl_u8".as_ptr(), core::ptr::addr_of_mut!(l) as *const (), 16i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut p: [u8; 16] = [0u8; 16];
// CHECK-NEXT:     let mut f: [f32; 4] = [0 as f32; 4];
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         p[i as usize] = (i * 37 * argc + 11) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         f[i as usize] = (((i - 1) * argc) as f32) * 1.5f32;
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
