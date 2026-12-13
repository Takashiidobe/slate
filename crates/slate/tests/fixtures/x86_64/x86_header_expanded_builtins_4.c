#include <immintrin.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void show(const char *name, const void *data, int bytes) {
  const unsigned char *p = data;
  unsigned hash = 2166136261u;
  for (int i = 0; i < bytes; i++)
    hash = (hash ^ p[i]) * 16777619u;
  printf("%s %08x\n", name, hash);
}

#define SHOW(name, v) do { __typeof__(v) t_ = (v); show(name, &t_, sizeof t_); } while (0)

#define CLASSES_PS(a, m)                                                                         \
  printf("ps %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x\n",                               \
         _mm512_fpclass_ps_mask(a, 0x01), _mm512_fpclass_ps_mask(a, 0x02),                       \
         _mm512_fpclass_ps_mask(a, 0x04), _mm512_fpclass_ps_mask(a, 0x08),                       \
         _mm512_fpclass_ps_mask(a, 0x10), _mm512_fpclass_ps_mask(a, 0x20),                       \
         _mm512_fpclass_ps_mask(a, 0x40), _mm512_fpclass_ps_mask(a, 0x80),                       \
         _mm512_fpclass_ps_mask(a, 0x99), _mm512_mask_fpclass_ps_mask(m, a, 0xff))

#define CLASSES_PD(a, m)                                                                         \
  printf("pd %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n",                               \
         _mm512_fpclass_pd_mask(a, 0x01), _mm512_fpclass_pd_mask(a, 0x02),                       \
         _mm512_fpclass_pd_mask(a, 0x04), _mm512_fpclass_pd_mask(a, 0x08),                       \
         _mm512_fpclass_pd_mask(a, 0x10), _mm512_fpclass_pd_mask(a, 0x20),                       \
         _mm512_fpclass_pd_mask(a, 0x40), _mm512_fpclass_pd_mask(a, 0x80),                       \
         _mm512_fpclass_pd_mask(a, 0x66), _mm512_mask_fpclass_pd_mask(m, a, 0xff))

__attribute__((target("avx512f,avx512dq,avx512vl"), noinline)) static void
avx512(const float *fs, const double *ds, int *table, const int *index, __mmask16 m) {
  __m512 a = _mm512_loadu_ps(fs);
  __m512d b = _mm512_loadu_pd(ds), c = _mm512_loadu_pd(ds + 8);
  CLASSES_PS(a, m);
  CLASSES_PD(b, (__mmask8)m);
  CLASSES_PD(c, (__mmask8)(m >> 8));
  printf("ps128 %x ps256 %x pd128 %x pd256 %x\n",
         _mm_fpclass_ps_mask(_mm512_castps512_ps128(a), 0x81),
         _mm256_mask_fpclass_ps_mask((__mmask8)m, _mm512_castps512_ps256(a), 0x26),
         _mm_fpclass_pd_mask(_mm512_castpd512_pd128(c), 0x18),
         _mm256_fpclass_pd_mask(_mm512_castpd512_pd256(b), 0x06));

  __m256i idx = _mm256_loadu_si256((const __m256i *)index);
  __m256i old = _mm256_set1_epi32(-1);
  SHOW("gather3siv8si", _mm256_mmask_i32gather_epi32(old, (__mmask8)m, idx, table, 4));
  SHOW("gather3siv8sf",
       _mm256_mmask_i32gather_ps(_mm256_set1_ps(-1), (__mmask8)m, idx, (const float *)table, 4));
  SHOW("gather3siv4si", _mm_mmask_i32gather_epi32(_mm_set1_epi32(7), (__mmask8)m,
                                                  _mm256_castsi256_si128(idx), table, 4));
  SHOW("gather3div4di", _mm256_mmask_i64gather_epi64(_mm256_set1_epi64x(9), (__mmask8)m,
                                                     _mm256_cvtepi32_epi64(_mm256_castsi256_si128(idx)),
                                                     (const long long *)table, 4));
  _mm256_mask_i32scatter_epi32(table, (__mmask8)(m >> 3), idx, _mm256_set1_epi32(1000 + m), 4);
  _mm_mask_i32scatter_epi32(table + 32, (__mmask8)m, _mm256_castsi256_si128(idx),
                            _mm_set1_epi32(-5), 4);
  show("scattered", table, 64 * sizeof *table);
}

int main(void) {
  float fs[16] = {1.5f, -2.5f, NAN, -NAN, 0.0f, -0.0f, INFINITY, -INFINITY,
                  1e-40f, -1e-40f, 3.4e38f, -1.2e-38f, 1.17549435e-38f, -7.0f, 0, 0};
  unsigned snan = 0x7fa00000u, nsnan = 0xff800001u;
  memcpy(&fs[14], &snan, 4);
  memcpy(&fs[15], &nsnan, 4);
  double ds[16] = {1.5, -2.5, NAN, -0.0, 0.0, INFINITY, -INFINITY, 4.9e-324,
                   -4.9e-324, 2.2250738585072014e-308, -1e308, 7, 0, 0, -3, 0};
  unsigned long long dsnan = 0x7ff4000000000000ull;
  memcpy(&ds[12], &dsnan, 8);
  ds[13] = -NAN;
  int table[64], index[8] = {3, 0, 17, 9, 31, 5, 12, 2};
  for (int i = 0; i < 64; i++)
    table[i] = i * 37 - 100;
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512dq") &&
      __builtin_cpu_supports("avx512vl")) {
    avx512(fs, ds, table, index, 0xffff);
    avx512(fs, ds, table, index, 0xa5c3);
    avx512(fs, ds, table, index, 0);
  }
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CLASSES_PD {
// CHECK-NEXT:     ($a:expr, $m:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"pd %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n".as_ptr(),
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x01i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x02i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x04i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x08i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x10i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x20i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x40i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x80i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_pd_mask::<{ 0x66i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_fpclass_pd_mask::<{ 0xffi32 }>(
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CLASSES_PS {
// CHECK-NEXT:     ($a:expr, $m:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"ps %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x\n".as_ptr(),
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x01i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x02i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x04i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x08i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x10i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x20i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x40i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x80i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_fpclass_ps_mask::<{ 0x99i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_fpclass_ps_mask::<{ 0xffi32 }>(
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         $a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<i64, 4> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 32i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<f32, 8> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 32i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__3 {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         let mut t_: core::simd::Simd<i64, 2> = $v;
// CHECK-NEXT:         show(($name) as *const i8, core::ptr::addr_of_mut!(t_) as *const (), 16i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const i8, data: *const (), bytes: i32) {
// CHECK-NEXT:     let p: *const u8 = data as *const u8;
// CHECK-NEXT:     let mut hash: u32 = 2166136261;
// CHECK-NEXT:     for i in 0..bytes {
// CHECK-NEXT:         hash = (hash ^ unsafe { *p.offset(i as isize) as u32 }).wrapping_mul(16777619);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x\n".as_ptr(), name, hash) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512dq,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512(fs: &[f32], ds: &[f64], table: *mut i32, index: &[i32], m: u16) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_ps(fs.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_pd(ds.as_ptr()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_pd(ds.as_ptr().add(8)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     CLASSES_PS!(a, m);
// CHECK-NEXT:     CLASSES_PD!(b, m as u8);
// CHECK-NEXT:     CLASSES_PD!(c, ((m as i32) >> 8i32) as u8);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ps128 %x ps256 %x pd128 %x pd256 %x\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm_fpclass_ps_mask::<{ 0x81i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castps512_ps128(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_fpclass_ps_mask::<{ 0x26i32 }>(
// CHECK-NEXT:                 m as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castps512_ps256(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::x86_64::_mm_fpclass_pd_mask::<{ 0x18i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castpd512_pd128(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                                 c,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::x86_64::_mm256_fpclass_pd_mask::<{ 0x06i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_castpd512_pd256(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let idx: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_loadu_si256(
// CHECK-NEXT:                 (index.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:                     as *const core::arch::x86_64::__m256i,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let old: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi32(-1i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"gather3siv8si".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mmask_i32gather_epi32::<{ 4i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         old,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"gather3siv8sf".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mmask_i32gather_ps::<{ 4i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_ps(-1i32 as f32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"gather3siv4si".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mmask_i32gather_epi32::<{ 4i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm_set1_epi32(7i32),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_castsi256_si128(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                                     idx,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"gather3div4di".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mmask_i64gather_epi64::<{ 4i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_set1_epi64x(9i64),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm256_cvtepi32_epi64(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                                         core::arch::x86_64::_mm256_castsi256_si128(
// CHECK-NEXT:                                             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                                                 idx,
// CHECK-NEXT:                                             ),
// CHECK-NEXT:                                         ),
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const i64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_mask_i32scatter_epi32::<{ 4i32 }>(
// CHECK-NEXT:             table,
// CHECK-NEXT:             ((m as i32) >> 3i32) as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 idx,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_set1_epi32(1000 + (m as i32)),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_mask_i32scatter_epi32::<{ 4i32 }>(
// CHECK-NEXT:             table.add(32),
// CHECK-NEXT:             m as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_castsi256_si128(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             idx,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_set1_epi32(-5i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show(
// CHECK-NEXT:         c"scattered".as_ptr(),
// CHECK-NEXT:         table as *const (),
// CHECK-NEXT:         64u64.wrapping_mul(core::mem::size_of::<i32>() as u64) as i32,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut fs: __SlateAlign16<[f32; 16]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             1.5f32,
// CHECK-NEXT:             -2.5f32,
// CHECK-NEXT:             f32::from_bits(0x7fc00000),
// CHECK-NEXT:             -f32::from_bits(0x7fc00000),
// CHECK-NEXT:             0.0f32,
// CHECK-NEXT:             -0.0f32,
// CHECK-NEXT:             f32::INFINITY,
// CHECK-NEXT:             -f32::INFINITY,
// CHECK-NEXT:             1e-40f32,
// CHECK-NEXT:             -1e-40f32,
// CHECK-NEXT:             3.4e38f32,
// CHECK-NEXT:             -1.2e-38f32,
// CHECK-NEXT:             1.17549435e-38f32,
// CHECK-NEXT:             -7.0f32,
// CHECK-NEXT:             0i32 as f32,
// CHECK-NEXT:             0i32 as f32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut snan: u32 = 0x7fa00000;
// CHECK-NEXT:     let mut nsnan: u32 = 0xff800001;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(snan) as *const u8,
// CHECK-NEXT:             fs.0.as_mut_ptr().add(14) as *mut u8,
// CHECK-NEXT:             4 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(nsnan) as *const u8,
// CHECK-NEXT:             fs.0.as_mut_ptr().add(15) as *mut u8,
// CHECK-NEXT:             4 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut ds: __SlateAlign16<[f64; 16]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             1.5f64,
// CHECK-NEXT:             -2.5f64,
// CHECK-NEXT:             f32::from_bits(0x7fc00000) as f64,
// CHECK-NEXT:             -0.0f64,
// CHECK-NEXT:             0.0f64,
// CHECK-NEXT:             f32::INFINITY as f64,
// CHECK-NEXT:             -f32::INFINITY as f64,
// CHECK-NEXT:             4.9e-324f64,
// CHECK-NEXT:             -4.9e-324f64,
// CHECK-NEXT:             2.2250738585072014e-308f64,
// CHECK-NEXT:             -1e308f64,
// CHECK-NEXT:             7i32 as f64,
// CHECK-NEXT:             0i32 as f64,
// CHECK-NEXT:             0i32 as f64,
// CHECK-NEXT:             -3i32 as f64,
// CHECK-NEXT:             0i32 as f64,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut dsnan: u64 = 0x7ff4000000000000;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(dsnan) as *const u8,
// CHECK-NEXT:             ds.0.as_mut_ptr().add(12) as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     ds.0[13] = -f32::from_bits(0x7fc00000) as f64;
// CHECK-NEXT:     let mut table: __SlateAlign16<[i32; 64]> = __SlateAlign16([0i32; 64]);
// CHECK-NEXT:     let index: __SlateAlign16<[i32; 8]> = __SlateAlign16(
// CHECK-NEXT:         [3i32, 0i32, 17i32, 9i32, 31i32, 5i32, 12i32, 2i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     for i in 0i32..64i32 {
// CHECK-NEXT:         table.0[i as usize] = i * 37 - 100;
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512dq")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_0:__t[0-9]+]] = table.0.as_mut_ptr();
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 avx512(
// CHECK-NEXT:                     fs.0.as_slice(),
// CHECK-NEXT:                     ds.0.as_slice(),
// CHECK-NEXT:                     [[T_0]],
// CHECK-NEXT:                     index.0.as_slice(),
// CHECK-NEXT:                     65535u16,
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_1:__t[0-9]+]] = table.0.as_mut_ptr();
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 avx512(
// CHECK-NEXT:                     fs.0.as_slice(),
// CHECK-NEXT:                     ds.0.as_slice(),
// CHECK-NEXT:                     [[T_1]],
// CHECK-NEXT:                     index.0.as_slice(),
// CHECK-NEXT:                     42435u16,
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_2:__t[0-9]+]] = table.0.as_mut_ptr();
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 avx512(fs.0.as_slice(), ds.0.as_slice(), [[T_2]], index.0.as_slice(), 0u16)
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
