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

__attribute__((noinline)) static void ops(const short *s) {
  int16x8_t  a = vld1q_s16(s), b = vld1q_s16(s + 8);
  uint16x8_t u = vreinterpretq_u16_s16(a);
  int16x8_t  r;
  r = vrshrq_n_s16(a, 3);                   dump("vrshrq_n_s16", &r, 16);
  r = vsraq_n_s16(a, b, 2);                 dump("vsraq_n_s16", &r, 16);
  r = vrsraq_n_s16(a, b, 5);                dump("vrsraq_n_s16", &r, 16);
  r = vsliq_n_s16(a, b, 4);                 dump("vsliq_n_s16", &r, 16);
  r = vsriq_n_s16(a, b, 4);                 dump("vsriq_n_s16", &r, 16);
  r = vqshlq_n_s16(a, 2);                   dump("vqshlq_n_s16", &r, 16);
  uint16x8_t q = vqshluq_n_s16(a, 1);       dump("vqshluq_n_s16", &q, 16);
  int8x8_t   n = vshrn_n_s16(a, 4);         dump("vshrn_n_s16", &n, 8);
  n = vrshrn_n_s16(a, 5);                   dump("vrshrn_n_s16", &n, 8);
  n = vqshrn_n_s16(a, 3);                   dump("vqshrn_n_s16", &n, 8);
  uint8x8_t un = vqrshrun_n_s16(a, 2);      dump("vqrshrun_n_s16", &un, 8);
  uint8x8_t uq = vqshrn_n_u16(u, 7);        dump("vqshrn_n_u16", &uq, 8);
  int8x16_t hi = vshrn_high_n_s16(n, b, 6); dump("vshrn_high_n_s16", &hi, 16);
  int32x4_t l = vshll_n_s16(vget_low_s16(a), 3); dump("vshll_n_s16", &l, 16);
  l = vmovl_high_s16(a);                    dump("vmovl_high_s16", &l, 16);
  long long d = s[0] * 1000003LL;
  printf("scalar %lld %lld %lld %lld %lld %d\n", (long long)vshld_n_s64(d, 7), (long long)vshrd_n_s64(d, 9),
         (long long)vsrad_n_s64(d, d, 3), (long long)vrshrd_n_s64(d, 11), (long long)vslid_n_s64(d, 5, 60),
         vqshrns_n_s32(s[1] * 70000, 4));
}

int main(int argc, char **argv) {
  (void)argv;
  short s[16];
  for (int i = 0; i < 16; i++)
    s[i] = (short)((i * 2731 - 20000) * argc);
  ops(s);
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
// CHECK-NEXT: fn ops(s: *const i16) {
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
// CHECK-NEXT:     let u: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_u16_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrshrq_n_s16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshrq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vsraq_n_s16::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsraq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrsraq_n_s16::<{ (5i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrsraq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vsliq_n_s16::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsliq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vsriq_n_s16::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vsriq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshlq_n_s16::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshlq_n_s16".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 16i32);
// CHECK-NEXT:     let mut q: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshluq_n_s16::<{ (1i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshluq_n_s16".as_ptr(), core::ptr::addr_of_mut!(q) as *const (), 16i32);
// CHECK-NEXT:     let mut n: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vshrn_n_s16::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(n) as *const (), 8i32);
// CHECK-NEXT:     n = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vrshrn_n_s16::<{ (5i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vrshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(n) as *const (), 8i32);
// CHECK-NEXT:     n = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x8_t, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrn_n_s16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrn_n_s16".as_ptr(), core::ptr::addr_of_mut!(n) as *const (), 8i32);
// CHECK-NEXT:     let mut un: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqrshrun_n_s16::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqrshrun_n_s16".as_ptr(), core::ptr::addr_of_mut!(un) as *const (), 8i32);
// CHECK-NEXT:     let mut uq: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqshrn_n_u16::<{ (7i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     u,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vqshrn_n_u16".as_ptr(), core::ptr::addr_of_mut!(uq) as *const (), 8i32);
// CHECK-NEXT:     let mut hi: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vshrn_high_n_s16::<{ (6i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 8>, core::arch::aarch64::int8x8_t>(
// CHECK-NEXT:                     n,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vshrn_high_n_s16".as_ptr(), core::ptr::addr_of_mut!(hi) as *const (), 16i32);
// CHECK-NEXT:     let mut l: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vshll_n_s16::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                         core::arch::aarch64::vget_low_s16(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vshll_n_s16".as_ptr(), core::ptr::addr_of_mut!(l) as *const (), 16i32);
// CHECK-NEXT:     l = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmovl_high_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     dump(c"vmovl_high_s16".as_ptr(), core::ptr::addr_of_mut!(l) as *const (), 16i32);
// CHECK-NEXT:     let d: i64 = (unsafe { *s.add(0) as i64 }) * 1000003;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %lld %lld %lld %lld %lld %d\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vshld_n_s64::<{ (7i32) as i32 }>(d) as i64,
// CHECK-NEXT:             core::arch::aarch64::vshrd_n_s64::<{ (9i32) as i32 }>(d) as i64,
// CHECK-NEXT:             core::arch::aarch64::vsrad_n_s64::<{ (3i32) as i32 }>(d, d) as i64,
// CHECK-NEXT:             core::arch::aarch64::vrshrd_n_s64::<{ (11i32) as i32 }>(d) as i64,
// CHECK-NEXT:             core::arch::aarch64::vslid_n_s64::<{ (60i32) as i32 }>(d, 5i64) as i64,
// CHECK-NEXT:             core::arch::aarch64::vqshrns_n_s32::<{ (4i32) as i32 }>(
// CHECK-NEXT:                 (*s.add(1) as i32) * 70000,
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let mut s: [i16; 16] = [0i16; 16];
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         s[i as usize] = ((i * 2731 - 20000) * argc) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     ops(s.as_mut_ptr() as *const i16);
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
