#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  const unsigned char *b = v;
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p, const float *f) {
  unsigned char out[64];
  float         fout[16];
  uint8x8x2_t   x2 = vld1_u8_x2(p);           dump("vld1_u8_x2", &x2, 16);
  uint8x16x3_t  x3 = vld1q_u8_x3(p);          dump("vld1q_u8_x3", &x3, 48);
  uint8x8_t     d1 = vld1_dup_u8(p + 5);      dump("vld1_dup_u8", &d1, 8);
  uint16x4x2_t  d2 = vld2_dup_u16((const uint16_t *)p); dump("vld2_dup_u16", &d2, 16);
  uint8x8x3_t   l3 = vld3_u8(p);              dump("vld3_u8", &l3, 24);
  uint8x16x4_t  l4 = vld4q_u8(p);             dump("vld4q_u8", &l4, 64);
  float32x4x3_t f3 = vld3q_f32(f);            dump("vld3q_f32", &f3, 48);
  uint8x8x2_t   ln = vld2_lane_u8(p + 40, x2, 3); dump("vld2_lane_u8", &ln, 16);
  uint32x4x4_t  q4 = vld4q_dup_u32((const uint32_t *)p); dump("vld4q_dup_u32", &q4, 64);

  memset(out, 0, sizeof out);
  vst1_u8_x2(out, x2);                        dump("vst1_u8_x2", out, 16);
  vst3_u8(out, l3);                           dump("vst3_u8", out, 24);
  vst4q_u8(out, l4);                          dump("vst4q_u8", out, 64);
  memset(out, 0, sizeof out);
  vst2_lane_u8(out, x2, 6);                   dump("vst2_lane_u8", out, 4);
  vst3q_f32(fout, f3);                        dump("vst3q_f32", fout, 48);
  float32x4x4_t f4 = {{f3.val[0], f3.val[1], f3.val[2], f3.val[0]}};
  vst1q_f32_x4(fout, f4);                     dump("vst1q_f32_x4", fout, 64);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[64];
  float         floats[16];
  for (int i = 0; i < 64; i++)
    bytes[i] = (unsigned char)(i * 13 * argc + 1);
  for (int i = 0; i < 16; i++)
    floats[i] = (float)(i * argc) - 0.5f;
  ops(bytes, floats);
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint16x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x8x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x4x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 4>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint32x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u32, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x4x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 4>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let b: *const u8 = v as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *b.offset(i as isize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn ops(p: *const u8, f: *const f32) {
// CHECK-NEXT:     let mut out: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     let mut fout: [f32; 16] = [0 as f32; 16];
// CHECK-NEXT:     let mut x2: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1_u8_x2(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_u8_x2".as_ptr(), core::ptr::addr_of_mut!(x2) as *const (), 16i32);
// CHECK-NEXT:     let mut x3: uint8x16x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x3_t, uint8x16x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8_x3(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1q_u8_x3".as_ptr(), core::ptr::addr_of_mut!(x3) as *const (), 48i32);
// CHECK-NEXT:     let mut d1: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1_dup_u8(p.add(5)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld1_dup_u8".as_ptr(), core::ptr::addr_of_mut!(d1) as *const (), 8i32);
// CHECK-NEXT:     let mut d2: uint16x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x4x2_t, uint16x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_dup_u16(p as *const u16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_dup_u16".as_ptr(), core::ptr::addr_of_mut!(d2) as *const (), 16i32);
// CHECK-NEXT:     let mut l3: uint8x8x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x3_t, uint8x8x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3_u8(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3_u8".as_ptr(), core::ptr::addr_of_mut!(l3) as *const (), 24i32);
// CHECK-NEXT:     let mut l4: uint8x16x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x4_t, uint8x16x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_u8(p),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_u8".as_ptr(), core::ptr::addr_of_mut!(l4) as *const (), 64i32);
// CHECK-NEXT:     let mut f3: float32x4x3_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4x3_t, float32x4x3_t>(
// CHECK-NEXT:             core::arch::aarch64::vld3q_f32(f),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld3q_f32".as_ptr(), core::ptr::addr_of_mut!(f3) as *const (), 48i32);
// CHECK-NEXT:     let mut ln: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2_lane_u8::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 p.add(40),
// CHECK-NEXT:                 core::mem::transmute::<uint8x8x2_t, core::arch::aarch64::uint8x8x2_t>(x2),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld2_lane_u8".as_ptr(), core::ptr::addr_of_mut!(ln) as *const (), 16i32);
// CHECK-NEXT:     let mut q4: uint32x4x4_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4x4_t, uint32x4x4_t>(
// CHECK-NEXT:             core::arch::aarch64::vld4q_dup_u32(p as *const u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vld4q_dup_u32".as_ptr(), core::ptr::addr_of_mut!(q4) as *const (), 64i32);
// CHECK-NEXT:     out[0usize..64usize].fill(0u8);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_u8_x2(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<uint8x8x2_t, core::arch::aarch64::uint8x8x2_t>(x2),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1_u8_x2".as_ptr(), out.as_mut_ptr() as *const (), 16i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3_u8(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<uint8x8x3_t, core::arch::aarch64::uint8x8x3_t>(l3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3_u8".as_ptr(), out.as_mut_ptr() as *const (), 24i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst4q_u8(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<uint8x16x4_t, core::arch::aarch64::uint8x16x4_t>(l4),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst4q_u8".as_ptr(), out.as_mut_ptr() as *const (), 64i32);
// CHECK-NEXT:     out[0usize..64usize].fill(0u8);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2_lane_u8::<{ (6i32) as i32 }>(
// CHECK-NEXT:             out.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<uint8x8x2_t, core::arch::aarch64::uint8x8x2_t>(x2),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst2_lane_u8".as_ptr(), out.as_mut_ptr() as *const (), 4i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst3q_f32(
// CHECK-NEXT:             fout.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<float32x4x3_t, core::arch::aarch64::float32x4x3_t>(f3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst3q_f32".as_ptr(), fout.as_mut_ptr() as *const (), 48i32);
// CHECK-NEXT:     let f4: float32x4x4_t = float32x4x4_t {
// CHECK-NEXT:         val: [f3.val[0], f3.val[1], f3.val[2], f3.val[0]],
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_f32_x4(
// CHECK-NEXT:             fout.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<float32x4x4_t, core::arch::aarch64::float32x4x4_t>(f4),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vst1q_f32_x4".as_ptr(), fout.as_mut_ptr() as *const (), 64i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut bytes: [u8; 64] = [0u8; 64];
// CHECK-NEXT:     let mut floats: [f32; 16] = [0 as f32; 16];
// CHECK-NEXT:     for i in 0i32..64i32 {
// CHECK-NEXT:         bytes[i as usize] = (i * 13 * argc + 1) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         floats[i as usize] = ((i * argc) as f32) - 0.5f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(bytes.as_mut_ptr() as *const u8, floats.as_mut_ptr() as *const f32);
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
