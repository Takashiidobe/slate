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
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CLASSES_PD {
// CHECK-NEXT:     ($a:expr, $m:expr) => {
// CHECK-NEXT:         let __v: core::simd::Simd<f64, 8> = $a;
// CHECK-NEXT:         let [[V_0:__v[0-9]+]]: core::simd::Simd<f64, 8> = $a;
// CHECK-NEXT:         let [[V_1:__v[0-9]+]]: core::simd::Simd<f64, 8> = $a;
// CHECK-NEXT:         let [[V_2:__v[0-9]+]]: core::simd::Simd<f64, 8> = $a;
// CHECK-NEXT:         let [[V_3:__v[0-9]+]]: core::simd::Simd<f64, 8> = $a;
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"pd %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n".as_ptr(),
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                 core::simd::Simd::splat(9221120237041090560u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(0u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(18442240474082181120u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     __v,
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                 core::simd::Simd::splat(0u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         __v,
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(4503599627370496u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     [[V_0]],
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_0]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_0]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     [[V_1]],
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                 core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_1]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(9221120237041090560u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     [[V_2]],
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(0u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_2]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(4503599627370496u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_2]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_2]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:                 (((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                     [[V_3]],
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                 core::simd::Simd::splat(9221120237041090560u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(18442240474082181120u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(4503599627370496u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(0u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                     core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u64, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(9223372036854775807u64),
// CHECK-NEXT:                                         core::simd::Simd::splat(9221120237041090560u64),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i64, 8>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u8) & (($m) as u8)) as u8) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CLASSES_PS {
// CHECK-NEXT:     ($a:expr, $m:expr) => {
// CHECK-NEXT:         let __v: core::simd::Simd<f32, 16> = $a;
// CHECK-NEXT:         let [[V_0]]: core::simd::Simd<f32, 16> = $a;
// CHECK-NEXT:         let [[V_1]]: core::simd::Simd<f32, 16> = $a;
// CHECK-NEXT:         let [[V_2]]: core::simd::Simd<f32, 16> = $a;
// CHECK-NEXT:         let [[V_3]]: core::simd::Simd<f32, 16> = $a;
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"ps %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x\n".as_ptr(),
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                 core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(0u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(2147483648u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     $a,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(4286578688u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     __v,
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                 core::simd::Simd::splat(0u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         __v,
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(8388608u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     [[V_0]],
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(2147483648u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_0]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_0]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     [[V_1]],
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                 core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_1]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     [[V_2]],
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                 core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(4286578688u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_2]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                             [[V_2]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                         core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:                 (((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                         <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                     [[V_3]],
// CHECK-NEXT:                                 ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                 core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(2147483648u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(4286578688u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(0u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                         core::simd::Simd::splat(8388608u32),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ),
// CHECK-NEXT:                                     core::simd::Simd::splat(2147483648u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                         core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                         core::simd::Simd::splat(0u32),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd()
// CHECK-NEXT:                             | <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                         [[V_3]],
// CHECK-NEXT:                                     ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                     core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                                 )
// CHECK-NEXT:                                 .to_simd()
// CHECK-NEXT:                                 & <core::simd::Simd<u32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                                         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                                             [[V_3]],
// CHECK-NEXT:                                         ) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                                         core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                                     )
// CHECK-NEXT:                                     .to_simd(),
// CHECK-NEXT:                         core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_bitmask() as u16) & (($m) as u16)) as u16) as i32,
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
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.scattersiv8.si"]
// CHECK-NEXT:     fn __slate_intrinsic_1c56c32a576cea93(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: u8,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_4:arg[0-9]+]]: i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.gather3siv8.si"]
// CHECK-NEXT:     fn __slate_intrinsic_d845dcc4f0821be7(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_1]]: *const (),
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_3]]: u8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.gather3div4.di"]
// CHECK-NEXT:     fn __slate_intrinsic_dcace36ff1920e96(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: *const (),
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_3]]: u8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.scattersiv4.si"]
// CHECK-NEXT:     fn __slate_intrinsic_dcbd38e03beb4a70(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: u8,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_3]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.gather3siv8.sf"]
// CHECK-NEXT:     fn __slate_intrinsic_de7d192b04610b62(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_1]]: *const (),
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_3]]: u8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.gather3siv4.si"]
// CHECK-NEXT:     fn __slate_intrinsic_eda93fa9c8d7e134(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: *const (),
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_3]]: u8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_si256 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_pd {
// CHECK-NEXT:     __v: core::simd::Simd<f64, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_ps {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi32(
// CHECK-NEXT:     __i3: i32,
// CHECK-NEXT:     __i2: i32,
// CHECK-NEXT:     __i1: i32,
// CHECK-NEXT:     __i0: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__i0, __i1, __i2, __i3],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_epi32(__i: i32) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi32(__i, __i, __i, __i) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_loadu_si256(
// CHECK-NEXT:     __p: *const core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__p as *const __loadu_si256)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_ps(
// CHECK-NEXT:     __a: f32,
// CHECK-NEXT:     __b: f32,
// CHECK-NEXT:     __c: f32,
// CHECK-NEXT:     __d: f32,
// CHECK-NEXT:     __e: f32,
// CHECK-NEXT:     __f: f32,
// CHECK-NEXT:     __g: f32,
// CHECK-NEXT:     __h: f32,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__h, __g, __f, __e, __d, __c, __b, __a],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_epi32(
// CHECK-NEXT:     __i0: i32,
// CHECK-NEXT:     __i1: i32,
// CHECK-NEXT:     __i2: i32,
// CHECK-NEXT:     __i3: i32,
// CHECK-NEXT:     __i4: i32,
// CHECK-NEXT:     __i5: i32,
// CHECK-NEXT:     __i6: i32,
// CHECK-NEXT:     __i7: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__i7, __i6, __i5, __i4, __i3, __i2, __i1, __i0],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_epi64x(
// CHECK-NEXT:     __a: i64,
// CHECK-NEXT:     __b: i64,
// CHECK-NEXT:     __c: i64,
// CHECK-NEXT:     __d: i64,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__d, __c, __b, __a]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set1_ps(__w: f32) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe { _mm256_set_ps(__w, __w, __w, __w, __w, __w, __w, __w) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set1_epi32(__i: i32) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi32(__i, __i, __i, __i, __i, __i, __i, __i) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set1_epi64x(__q: i64) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi64x(__q, __q, __q, __q) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_castsi256_si128(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__a, __a, [0, 1]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_cvtepi32_epi64(
// CHECK-NEXT:     __V: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return core::simd::num::SimdInt::cast::<i64>(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 __V,
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castpd512_pd128(
// CHECK-NEXT:     __a: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__a, __a, [0, 1]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castpd512_pd256(
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__A, __A, [0, 1, 2, 3]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castps512_ps128(
// CHECK-NEXT:     __a: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__a, __a, [0, 1, 2, 3]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castps512_ps256(
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__A, __A, [0, 1, 2, 3, 4, 5, 6, 7]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_loadu_pd(__p: *const ()) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__p as *const __loadu_pd)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_loadu_ps(__p: *const ()) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__p as *const __loadu_ps)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show(name: *const i8, data: *const (), bytes: i32) {
// CHECK-NEXT:     let p: *const u8 = data as *const u8;
// CHECK-NEXT:     let mut hash: u32 = 2166136261;
// CHECK-NEXT:     for i in 0..bytes {
// CHECK-NEXT:         hash = (hash ^ unsafe { (*p.offset(i as isize) as i32) as u32 })
// CHECK-NEXT:             .wrapping_mul(16777619);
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
// CHECK-NEXT:         _mm512_loadu_ps(fs.as_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         _mm512_loadu_pd(ds.as_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         _mm512_loadu_pd(ds.as_ptr().add(8) as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     CLASSES_PS!(a, m);
// CHECK-NEXT:     CLASSES_PD!(b, m as u8);
// CHECK-NEXT:     CLASSES_PD!(c, ((m as i32) >> 8i32) as u8);
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: core::simd::Simd<f32, 4> = unsafe { _mm512_castps512_ps128(a) };
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: i32 = ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<u32, 4> as core::simd::cmp::SimdPartialOrd>::simd_ge(
// CHECK-NEXT:                     (unsafe {
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                             [[V_4]],
// CHECK-NEXT:                         )
// CHECK-NEXT:                     }) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                     core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd()
// CHECK-NEXT:                 | <core::simd::Simd<u32, 4> as core::simd::cmp::SimdPartialOrd>::simd_gt(
// CHECK-NEXT:                         (unsafe {
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                                 [[V_4]],
// CHECK-NEXT:                             )
// CHECK-NEXT:                         }) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                         core::simd::Simd::splat(2139095040u32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd()
// CHECK-NEXT:                     & <core::simd::Simd<u32, 4> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             (unsafe {
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                                     [[V_4]],
// CHECK-NEXT:                                 )
// CHECK-NEXT:                             }) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                             core::simd::Simd::splat(2143289344u32),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i32, 4>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u8) as u8) as i32;
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: core::simd::Simd<f32, 8> = unsafe { _mm512_castps512_ps256(a) };
// CHECK-NEXT:     let [[V_7:__v[0-9]+]]: i32 = (((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<u32, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                             [[V_6]],
// CHECK-NEXT:                         )
// CHECK-NEXT:                     },
// CHECK-NEXT:                     core::simd::Simd::splat(0u32),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd()
// CHECK-NEXT:                 | <core::simd::Simd<u32, 8> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         unsafe {
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 8>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                                 [[V_6]],
// CHECK-NEXT:                             )
// CHECK-NEXT:                         },
// CHECK-NEXT:                         core::simd::Simd::splat(2147483648u32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd()
// CHECK-NEXT:                 | <core::simd::Simd<u32, 8> as core::simd::cmp::SimdPartialEq>::simd_ne(
// CHECK-NEXT:                         (unsafe {
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 8>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                                 [[V_6]],
// CHECK-NEXT:                             )
// CHECK-NEXT:                         }) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                         core::simd::Simd::splat(0u32),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd()
// CHECK-NEXT:                     & <core::simd::Simd<u32, 8> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             (unsafe {
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::simd::Simd<u32, 8>>(
// CHECK-NEXT:                                     [[V_6]],
// CHECK-NEXT:                                 )
// CHECK-NEXT:                             }) & core::simd::Simd::splat(2147483647u32),
// CHECK-NEXT:                             core::simd::Simd::splat(8388608u32),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i32, 8>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u8) & (m as u8)) as u8) as i32;
// CHECK-NEXT:     let [[V_8:__v[0-9]+]]: core::simd::Simd<f64, 2> = unsafe { _mm512_castpd512_pd128(c) };
// CHECK-NEXT:     let [[V_9:__v[0-9]+]]: i32 = ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<u64, 2> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                             [[V_8]],
// CHECK-NEXT:                         )
// CHECK-NEXT:                     },
// CHECK-NEXT:                     core::simd::Simd::splat(9218868437227405312u64),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd()
// CHECK-NEXT:                 | <core::simd::Simd<u64, 2> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         unsafe {
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                                 [[V_8]],
// CHECK-NEXT:                             )
// CHECK-NEXT:                         },
// CHECK-NEXT:                         core::simd::Simd::splat(18442240474082181120u64),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i64, 2>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u8) as u8) as i32;
// CHECK-NEXT:     let [[V_10:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe { _mm512_castpd512_pd256(b) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ps128 %x ps256 %x pd128 %x pd256 %x\n".as_ptr(),
// CHECK-NEXT:             [[V_5]],
// CHECK-NEXT:             [[V_7]],
// CHECK-NEXT:             [[V_9]],
// CHECK-NEXT:             ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                     <core::simd::Simd<u64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f64, 4>, core::simd::Simd<u64, 4>>(
// CHECK-NEXT:                                 [[V_10]],
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::simd::Simd::splat(0u64),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd()
// CHECK-NEXT:                         | <core::simd::Simd<u64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::simd::Simd<u64, 4>>(
// CHECK-NEXT:                                     [[V_10]],
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                                 core::simd::Simd::splat(9223372036854775808u64),
// CHECK-NEXT:                             )
// CHECK-NEXT:                             .to_simd(),
// CHECK-NEXT:                     core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_bitmask() as u8) as u8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let idx: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         _mm256_loadu_si256(index.as_ptr() as *const core::simd::Simd<i64, 4>)
// CHECK-NEXT:     };
// CHECK-NEXT:     let old: core::simd::Simd<i64, 4> = unsafe { _mm256_set1_epi32(-1i32) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"gather3siv8si".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 __slate_intrinsic_d845dcc4f0821be7(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                         old,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const (),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     const { 4i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"gather3siv8sf".as_ptr() as *mut i8,
// CHECK-NEXT:             __slate_intrinsic_de7d192b04610b62(
// CHECK-NEXT:                 _mm256_set1_ps(-1i32 as f32),
// CHECK-NEXT:                 (table as *const f32) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     idx,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 m as u8,
// CHECK-NEXT:                 const { 4i32 },
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"gather3siv4si".as_ptr() as *mut i8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 __slate_intrinsic_eda93fa9c8d7e134(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         _mm_set1_epi32(7i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     table as *const (),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         _mm256_castsi256_si128(idx),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     m as u8,
// CHECK-NEXT:                     const { 4i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"gather3div4di".as_ptr() as *mut i8,
// CHECK-NEXT:             __slate_intrinsic_dcace36ff1920e96(
// CHECK-NEXT:                 _mm256_set1_epi64x(9i64),
// CHECK-NEXT:                 (table as *const i64) as *const (),
// CHECK-NEXT:                 _mm256_cvtepi32_epi64(_mm256_castsi256_si128(idx)),
// CHECK-NEXT:                 m as u8,
// CHECK-NEXT:                 const { 4i32 },
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_1c56c32a576cea93(
// CHECK-NEXT:             table as *mut (),
// CHECK-NEXT:             ((m as i32) >> 3i32) as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                 idx,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                 _mm256_set1_epi32(1000 + (m as i32)),
// CHECK-NEXT:             ),
// CHECK-NEXT:             const { 4i32 },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_dcbd38e03beb4a70(
// CHECK-NEXT:             table.add(32) as *mut (),
// CHECK-NEXT:             m as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 _mm256_castsi256_si128(idx),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 _mm_set1_epi32(-5i32),
// CHECK-NEXT:             ),
// CHECK-NEXT:             const { 4i32 },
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
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(snan) as *const ()) as *const core::ffi::c_void)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             ((fs.0.as_mut_ptr().add(14) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             (4u64 as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(nsnan) as *const ()) as *const core::ffi::c_void)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             ((fs.0.as_mut_ptr().add(15) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             (4u64 as usize) as usize,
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
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(dsnan) as *const ()) as *const core::ffi::c_void)
// CHECK-NEXT:                 as *const u8,
// CHECK-NEXT:             ((ds.0.as_mut_ptr().add(12) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             (8u64 as usize) as usize,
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
