#include <arm_neon.h>
#include <stdio.h>
#include <string.h>

static void dump(const char *name, const void *v, int n) {
  unsigned char b[32];
  memcpy(b, v, n);
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((noinline)) static void ops(const unsigned char *p) {
  uint8x8_t  a = vld1_u8(p), b = vld1_u8(p + 8);
  uint16x8_t qa = vreinterpretq_u16_u8(vld1q_u8(p)), qb = vreinterpretq_u16_u8(vld1q_u8(p + 16));
  uint8x8x2_t   z = vzip_u8(a, b);          dump("vzip_u8", &z, 16);
  uint8x8x2_t   uz = vuzp_u8(a, b);         dump("vuzp_u8", &uz, 16);
  uint16x8x2_t  t = vtrnq_u16(qa, qb);      dump("vtrnq_u16", &t, 32);
  float32x2x2_t fz = vzip_f32(vdup_n_f32(1.5f), vdup_n_f32(-2.0f)); dump("vzip_f32", &fz, 16);
  uint8x8_t idx = vand_u8(vld1_u8(p + 16), vdup_n_u8(31));
  uint8x8_t r;
  r = vtbl1_u8(a, idx);                     dump("vtbl1_u8", &r, 8);
  r = vtbl2_u8((uint8x8x2_t){{a, b}}, idx); dump("vtbl2_u8", &r, 8);
  r = vtbl4_u8((uint8x8x4_t){{a, b, b, a}}, idx); dump("vtbl4_u8", &r, 8);
  r = vtbx1_u8(b, a, idx);                  dump("vtbx1_u8", &r, 8);
  r = vtbx3_u8(a, (uint8x8x3_t){{a, b, a}}, idx); dump("vtbx3_u8", &r, 8);
  uint8x16_t q = vqtbx1q_u8(vld1q_u8(p), vld1q_u8(p + 16), vld1q_u8(p + 8)); dump("vqtbx1q_u8", &q, 16);
  r = vqtbx2_u8(a, (uint8x16x2_t){{vld1q_u8(p), vld1q_u8(p + 16)}}, idx); dump("vqtbx2_u8", &r, 8);
  printf("dup_lane %u %u %u %llu\n", vdupb_lane_u8(a, 3), vduph_laneq_u16(qa, 5), vdups_lane_u32(vreinterpret_u32_u8(b), 1),
         (unsigned long long)vdupd_laneq_u64(vreinterpretq_u64_u16(qb), 1));
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned char bytes[32];
  for (int i = 0; i < 32; i++)
    bytes[i] = (unsigned char)(i * 29 * argc + 5);
  ops(bytes);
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
// CHECK-NEXT: struct uint8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x2x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 2>; 2],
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
// CHECK-NEXT: struct uint8x8x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 8>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const u8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut b: [u8; 32] = [0u8; 32];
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
// CHECK-NEXT: fn ops(p: *const u8) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: uint8x8x2_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: uint8x8x4_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: uint8x8x3_t = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: uint8x16x2_t = unsafe { core::mem::zeroed() };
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
// CHECK-NEXT:     let qa: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_u16_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let qb: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_u16_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p.add(16)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:     let mut uz: uint8x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8x2_t, uint8x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vuzp_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vuzp_u8".as_ptr(), core::ptr::addr_of_mut!(uz) as *const (), 16i32);
// CHECK-NEXT:     let mut t: uint16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8x2_t, uint16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vtrnq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     qa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     qb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtrnq_u16".as_ptr(), core::ptr::addr_of_mut!(t) as *const (), 32i32);
// CHECK-NEXT:     let mut fz: float32x2x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x2x2_t, float32x2x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vzip_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vdup_n_f32(1.5f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 2>, core::arch::aarch64::float32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::float32x2_t, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vdup_n_f32(-2.0f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vzip_f32".as_ptr(), core::ptr::addr_of_mut!(fz) as *const (), 16i32);
// CHECK-NEXT:     let idx: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vand_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1_u8(p.add(16)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::arch::aarch64::vdup_n_u8(31u8),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl1_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl1_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl2_u8(
// CHECK-NEXT:                 core::mem::transmute::<uint8x8x2_t, core::arch::aarch64::uint8x8x2_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_0]] = uint8x8x2_t { val: [a, b] };
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl2_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbl4_u8(
// CHECK-NEXT:                 core::mem::transmute::<uint8x8x4_t, core::arch::aarch64::uint8x8x4_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_1]] = uint8x8x4_t { val: [a, b, b, a] };
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbl4_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx1_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx1_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vtbx3_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<uint8x8x3_t, core::arch::aarch64::uint8x8x3_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_2]] = uint8x8x3_t { val: [a, b, a] };
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vtbx3_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     let mut q: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx1q_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p.add(16)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vld1q_u8(p.add(8)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx1q_u8".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqtbx2_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<uint8x16x2_t, core::arch::aarch64::uint8x16x2_t>(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_3]] = uint8x16x2_t {
// CHECK-NEXT:                             val: [
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                                     core::arch::aarch64::vld1q_u8(p),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                                     core::arch::aarch64::vld1q_u8(p.add(16)),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ],
// CHECK-NEXT:                         };
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqtbx2_u8".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"dup_lane %u %u %u %llu\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vdupb_lane_u8::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vduph_laneq_u16::<{ (5i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     qa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vdups_lane_u32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 2>, core::arch::aarch64::uint32x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint32x2_t, core::simd::Simd<u32, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpret_u32_u8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vdupd_laneq_u64::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u64_u16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                                 qb,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut bytes: [u8; 32] = [0u8; 32];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         bytes[i as usize] = (i * 29 * argc + 5) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(bytes.as_mut_ptr() as *const u8);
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
