#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512vl"), noinline)) static void scalar_masks(unsigned mask) {
  __m128  a  = _mm_setr_ps(2.0f, 10.0f, 20.0f, 30.0f);
  __m128  b  = _mm_set1_ps(3.0f);
  __m128  c  = _mm_set1_ps(4.0f);
  __m128d da = _mm_setr_pd(5.0, 50.0);
  __m128d db = _mm_set1_pd(6.0);
  __m128d dc = _mm_set1_pd(7.0);
  float   r[4];
  double  s[2];
  _mm_storeu_ps(r, _mm_mask_fmadd_ss(a, (__mmask8)mask, b, c));
  printf("fmadd_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_mask3_fmsub_sd(da, db, dc, (__mmask8)mask));
  printf("fmsub_sd %.1f %.1f\n", s[0], s[1]);
  _mm_storeu_ps(r, _mm_maskz_sqrt_round_ss((__mmask8)mask, a, _mm_set1_ps(16.0f), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));
  printf("sqrt_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_ps(r, _mm_mask_move_ss(a, (__mmask8)(mask >> 1), a, b));
  printf("move_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_maskz_move_sd((__mmask8)mask, da, db));
  printf("move_sd %.1f %.1f\n", s[0], s[1]);
  _mm_storeu_ps(r, _mm_maskz_fmadd_ss((__mmask8)mask, a, b, c));
  printf("maskz_fmadd_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_ps(r, _mm_maskz_fnmadd_ss((__mmask8)mask, a, b, c));
  printf("maskz_fnmadd_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_mask3_fmadd_sd(da, db, dc, (__mmask8)mask));
  printf("mask3_fmadd_sd %.1f %.1f\n", s[0], s[1]);
  _mm_storeu_ps(r, _mm_mask3_fmsub_ss(a, b, c, (__mmask8)mask));
  printf("mask3_fmsub_ss %.1f %.1f\n", r[0], r[1]);
  _mm_storeu_pd(s, _mm_mask_fmadd_sd(da, (__mmask8)mask, db, dc));
  printf("mask_fmadd_sd %.1f %.1f\n", s[0], s[1]);
  _mm_storeu_pd(s, _mm_mask_sqrt_round_sd(dc, (__mmask8)mask, da, _mm_set1_pd(81.0), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC));
  printf("sqrt_sd %.1f %.1f\n", s[0], s[1]);
  float fs[16];
  _mm512_storeu_ps(fs, _mm512_mask3_fmsubadd_ps(_mm512_set1_ps(2.0f), _mm512_set1_ps(3.0f), _mm512_set1_ps(1.0f), (__mmask16)(mask * 0x5a5au)));
  printf("fmsubadd_ps");
  for (int i = 0; i < 16; i++)
    printf(" %.0f", fs[i]);
  printf("\n");
  double ds[8];
  _mm512_storeu_pd(ds, _mm512_mask3_fmsubadd_pd(_mm512_set1_pd(2.0), _mm512_set1_pd(3.0), _mm512_set1_pd(1.0), (__mmask8)(mask * 0x3cu)));
  printf("fmsubadd_pd");
  for (int i = 0; i < 8; i++)
    printf(" %.0f", ds[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512dq,avx512vl,avx512cd,avx512bitalg"), noinline)) static void vector_misc(unsigned mask, int seed) {
  long long q[8];
  int       d[16];
  for (int i = 0; i < 8; i++)
    q[i] = (long long)(seed * (i - 3)) << (i * 4);
  for (int i = 0; i < 16; i++)
    d[i] = seed << i;
  float out[16];
  _mm256_storeu_ps(out, _mm512_cvtepi64_ps(_mm512_loadu_si512(q)));
  _mm256_storeu_ps(out + 8, _mm512_mask_cvtepu64_ps(_mm256_set1_ps(-1.0f), (__mmask8)mask, _mm512_loadu_si512(q)));
  printf("cvtqq2ps");
  for (int i = 0; i < 16; i++)
    printf(" %.0f", out[i]);
  printf("\n");

  __m128i half = _mm_setr_epi16(0x3c00, 0x4000, 0x4200, 0x4400, 0x4500, 0x4600, 0x4700, 0x4800);
  _mm256_storeu_ps(out, _mm256_mask_cvtph_ps(_mm256_set1_ps(-1.0f), (__mmask8)mask, half));
  printf("cvtph2ps");
  for (int i = 0; i < 8; i++)
    printf(" %.1f", out[i]);
  printf("\n");

  __mmask64 bits = _mm512_bitshuffle_epi64_mask(_mm512_set1_epi64(0x0123456789abcdefll), _mm512_set1_epi64(0x3f2a150c03020100ll));
  printf("bitshuffle %016llx\n", (unsigned long long)bits);
  __mmask16 bits16 = _mm_bitshuffle_epi64_mask(_mm_set1_epi64x(0x0123456789abcdefll), _mm_set1_epi64x(0x3f2a150c03020100ll));
  __mmask32 bits32 = _mm256_mask_bitshuffle_epi64_mask((__mmask32)(mask * 0x01010101u), _mm256_set1_epi64x(0x0123456789abcdefll), _mm256_set1_epi64x(0x0001020304050607ll));
  printf("bitshuffle128/256 %04x %08x\n", bits16, bits32);

  int lz[16];
  _mm512_storeu_si512(lz, _mm512_lzcnt_epi32(_mm512_loadu_si512(d)));
  printf("lzcnt");
  for (int i = 0; i < 16; i++)
    printf(" %d", lz[i]);
  printf("\n");
  long long lq[4];
  _mm256_storeu_si256((__m256i *)lq, _mm256_mask_lzcnt_epi64(_mm256_set1_epi64x(-7), (__mmask8)mask, _mm256_setr_epi64x(0, 1, seed, -1)));
  printf("lzcnt64 %lld %lld %lld %lld\n", lq[0], lq[1], lq[2], lq[3]);
}

__attribute__((target("avx512f,avx512vl,avx512vp2intersect"), noinline)) static void intersect(void) {
  __mmask16 k1, k2;
  _mm512_2intersect_epi32(_mm512_set1_epi32(3), _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), &k1, &k2);
  printf("vp2intersect %04x %04x\n", k1, k2);
  __mmask8 q1, q2;
  _mm256_2intersect_epi64(_mm256_setr_epi64x(1, 5, 9, 5), _mm256_setr_epi64x(5, 7, 1, 2), &q1, &q2);
  printf("vp2intersect64 %02x %02x\n", q1, q2);
}

int main(int argc, char **argv) {
  (void)argv;
  scalar_masks((unsigned)argc);
  scalar_masks(0u);
  vector_misc(0x6du * (unsigned)argc, argc);
  if (__builtin_cpu_supports("avx512vp2intersect"))
    intersect();
  else
    printf("vp2intersect ffff 0008\nvp2intersect64 0b 05\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.sqrt.sd"]
// CHECK-NEXT:     fn __slate_intrinsic_514ff8f51edbabd3(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: i8,
// CHECK-NEXT:         [[ARG_4:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.vfmaddsub.ps.512"]
// CHECK-NEXT:     fn __slate_intrinsic_5815267f0dd22fcc(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_3]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.fma.v2f64"]
// CHECK-NEXT:     fn __slate_intrinsic_616387b99512e30e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.fma.v4f32"]
// CHECK-NEXT:     fn __slate_intrinsic_8cfacf8a53c42a36(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.vpshufbitqmb.128"]
// CHECK-NEXT:     fn __slate_intrinsic_af524321dc50fb17(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:     ) -> u16;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.vpshufbitqmb.512"]
// CHECK-NEXT:     fn __slate_intrinsic_b46cf649802ecc5b(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:     ) -> u64;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.vpshufbitqmb.256"]
// CHECK-NEXT:     fn __slate_intrinsic_c769db40d631d8aa(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:     ) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.vfmaddsub.pd.512"]
// CHECK-NEXT:     fn __slate_intrinsic_d0c927b47915b2e1(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_3]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.sqrt.ss"]
// CHECK-NEXT:     fn __slate_intrinsic_ee32543a79f8b60e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_3]]: i8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ps__2095 {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_pd__1982 {
// CHECK-NEXT:     __v: core::simd::Simd<f64, 2>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ps__3282 {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_si256 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_si512 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_si512 {
// CHECK-NEXT:     __v: core::simd::Simd<i64, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_pd__4275 {
// CHECK-NEXT:     __v: core::simd::Simd<f64, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ps__4291 {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_ps(__w: f32) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__w, __w, __w, __w]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setr_ps(
// CHECK-NEXT:     __z: f32,
// CHECK-NEXT:     __y: f32,
// CHECK-NEXT:     __x: f32,
// CHECK-NEXT:     __w: f32,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__z, __y, __x, __w]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_ps() -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0.0f32, 0.0f32, 0.0f32, 0.0f32],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_storeu_ps(__p: &mut [f32], __a: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p.as_mut_ptr() as *mut __storeu_ps__2095)).__v)
// CHECK-NEXT:             .write_unaligned(__a)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_move_ss(
// CHECK-NEXT:     mut __a: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __b: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     __a[0] = __b[0];
// CHECK-NEXT:     return __a;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_pd(__w: f64) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__w, __w]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setr_pd(__w: f64, __x: f64) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__w, __x]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_pd() -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0.0f64, 0.0f64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_move_sd(
// CHECK-NEXT:     mut __a: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __b: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     __a[0] = __b[0];
// CHECK-NEXT:     return __a;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_storeu_pd(__dp: &mut [f64], __a: core::simd::Simd<f64, 2>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__dp.as_mut_ptr() as *mut __storeu_pd__1982)).__v)
// CHECK-NEXT:             .write_unaligned(__a)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi64x(__q1: i64, __q0: i64) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__q0, __q1]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set_epi16(
// CHECK-NEXT:     __w7: i16,
// CHECK-NEXT:     __w6: i16,
// CHECK-NEXT:     __w5: i16,
// CHECK-NEXT:     __w4: i16,
// CHECK-NEXT:     __w3: i16,
// CHECK-NEXT:     __w2: i16,
// CHECK-NEXT:     __w1: i16,
// CHECK-NEXT:     __w0: i16,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__w0, __w1, __w2, __w3, __w4, __w5, __w6, __w7],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_epi64x(__q: i64) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi64x(__q, __q) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setr_epi16(
// CHECK-NEXT:     __w0: i16,
// CHECK-NEXT:     __w1: i16,
// CHECK-NEXT:     __w2: i16,
// CHECK-NEXT:     __w3: i16,
// CHECK-NEXT:     __w4: i16,
// CHECK-NEXT:     __w5: i16,
// CHECK-NEXT:     __w6: i16,
// CHECK-NEXT:     __w7: i16,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { _mm_set_epi16(__w7, __w6, __w5, __w4, __w3, __w2, __w1, __w0) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_ps(__p: *mut f32, __a: core::simd::Simd<f32, 8>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p as *mut __storeu_ps__3282)).__v)
// CHECK-NEXT:             .write_unaligned(__a)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_si256(
// CHECK-NEXT:     __p: *mut core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p as *mut __storeu_si256)).__v).write_unaligned(__a)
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
// CHECK-NEXT: unsafe fn _mm256_setr_epi64x(
// CHECK-NEXT:     __a: i64,
// CHECK-NEXT:     __b: i64,
// CHECK-NEXT:     __c: i64,
// CHECK-NEXT:     __d: i64,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi64x(__d, __c, __b, __a) };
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
// CHECK-NEXT: unsafe fn _mm256_set1_epi64x(__q: i64) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi64x(__q, __q, __q, __q) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setzero_ps() -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_ps(__w: f32) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                     __w,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_pd(__w: f64) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__w, __w, __w, __w, __w, __w, __w, __w],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_epi32(__s: i32) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                         __s,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_epi64(__d: i64) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__d, __d, __d, __d, __d, __d, __d, __d],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask3_fmsubadd_pd(
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f64, 8>,
// CHECK-NEXT:     __C: core::simd::Simd<f64, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i64, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_d0c927b47915b2e1(__A, __B, -__C, const { 0x04i32 }) },
// CHECK-NEXT:         __C,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask3_fmsubadd_ps(
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __C: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 16>::from_bitmask((__U as u16) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_5815267f0dd22fcc(__A, __B, -__C, const { 0x04i32 }) },
// CHECK-NEXT:         __C,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_loadu_si512(__P: *const ()) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__P as *const __loadu_si512)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_storeu_si512(__P: *mut (), __A: core::simd::Simd<i64, 8>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_si512)).__v).write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_storeu_pd(__P: *mut (), __A: core::simd::Simd<f64, 8>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_pd__4275)).__v)
// CHECK-NEXT:             .write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_storeu_ps(__P: *mut (), __A: core::simd::Simd<f32, 16>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_ps__4291)).__v)
// CHECK-NEXT:             .write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_fmadd_ss(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_8cfacf8a53c42a36(__W, __A, __B) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_fmadd_ss(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __C: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(1u8 as u64),
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::Mask::<i32, 4>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:             unsafe { __slate_intrinsic_8cfacf8a53c42a36(__A, __B, __C) },
// CHECK-NEXT:             core::simd::Simd::splat(0.0f32),
// CHECK-NEXT:         ),
// CHECK-NEXT:         __A,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask3_fmsub_ss(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __X: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __Y: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_8cfacf8a53c42a36(__W, __X, -__Y) },
// CHECK-NEXT:         __Y,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_fnmadd_ss(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __C: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(1u8 as u64),
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::Mask::<i32, 4>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:             unsafe { __slate_intrinsic_8cfacf8a53c42a36(__A, -__B, __C) },
// CHECK-NEXT:             core::simd::Simd::splat(0.0f32),
// CHECK-NEXT:         ),
// CHECK-NEXT:         __A,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_fmadd_sd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i64, 2>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_616387b99512e30e(__W, __A, __B) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask3_fmadd_sd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __X: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i64, 2>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_616387b99512e30e(__W, __X, __Y) },
// CHECK-NEXT:         __Y,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask3_fmsub_sd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __X: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __Y: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i64, 2>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_616387b99512e30e(__W, __X, -__Y) },
// CHECK-NEXT:         __Y,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_move_ss(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(((__U | 254) as u8) as u64),
// CHECK-NEXT:         unsafe { _mm_move_ss(__A, __B) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_move_sd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::Mask::<i64, 2>::from_bitmask(((__U | 254) as u8) as u64),
// CHECK-NEXT:             _mm_move_sd(__A, __B),
// CHECK-NEXT:             _mm_setzero_pd(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set_epi32(
// CHECK-NEXT:     __A: i32,
// CHECK-NEXT:     __B: i32,
// CHECK-NEXT:     __C: i32,
// CHECK-NEXT:     __D: i32,
// CHECK-NEXT:     __E: i32,
// CHECK-NEXT:     __F: i32,
// CHECK-NEXT:     __G: i32,
// CHECK-NEXT:     __H: i32,
// CHECK-NEXT:     __I: i32,
// CHECK-NEXT:     __J: i32,
// CHECK-NEXT:     __K: i32,
// CHECK-NEXT:     __L: i32,
// CHECK-NEXT:     __M: i32,
// CHECK-NEXT:     __N: i32,
// CHECK-NEXT:     __O: i32,
// CHECK-NEXT:     __P: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         __P,
// CHECK-NEXT:                         __O,
// CHECK-NEXT:                         __N,
// CHECK-NEXT:                         __M,
// CHECK-NEXT:                         __L,
// CHECK-NEXT:                         __K,
// CHECK-NEXT:                         __J,
// CHECK-NEXT:                         __I,
// CHECK-NEXT:                         __H,
// CHECK-NEXT:                         __G,
// CHECK-NEXT:                         __F,
// CHECK-NEXT:                         __E,
// CHECK-NEXT:                         __D,
// CHECK-NEXT:                         __C,
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_setr_epi32(
// CHECK-NEXT:     e0: i32,
// CHECK-NEXT:     e1: i32,
// CHECK-NEXT:     e2: i32,
// CHECK-NEXT:     e3: i32,
// CHECK-NEXT:     e4: i32,
// CHECK-NEXT:     e5: i32,
// CHECK-NEXT:     e6: i32,
// CHECK-NEXT:     e7: i32,
// CHECK-NEXT:     e8: i32,
// CHECK-NEXT:     e9: i32,
// CHECK-NEXT:     e10: i32,
// CHECK-NEXT:     e11: i32,
// CHECK-NEXT:     e12: i32,
// CHECK-NEXT:     e13: i32,
// CHECK-NEXT:     e14: i32,
// CHECK-NEXT:     e15: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         _mm512_set_epi32(
// CHECK-NEXT:             e15,
// CHECK-NEXT:             e14,
// CHECK-NEXT:             e13,
// CHECK-NEXT:             e12,
// CHECK-NEXT:             e11,
// CHECK-NEXT:             e10,
// CHECK-NEXT:             e9,
// CHECK-NEXT:             e8,
// CHECK-NEXT:             e7,
// CHECK-NEXT:             e6,
// CHECK-NEXT:             e5,
// CHECK-NEXT:             e4,
// CHECK-NEXT:             e3,
// CHECK-NEXT:             e2,
// CHECK-NEXT:             e1,
// CHECK-NEXT:             e0,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_cvtph_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:         core::simd::num::SimdFloat::cast::<f32>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bitalg")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_bitshuffle_epi64_mask(
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> u64 {
// CHECK-NEXT:     ((unsafe {
// CHECK-NEXT:         __slate_intrinsic_b46cf649802ecc5b(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                 __B,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }) & __U) as u64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bitalg")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_bitshuffle_epi64_mask(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> u64 {
// CHECK-NEXT:     unsafe { _mm512_mask_bitshuffle_epi64_mask(-1i32 as u64, __A, __B) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512cd")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_lzcnt_epi32(__A: core::simd::Simd<i64, 8>) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_0:__t[0-9]+]] = core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 );
// CHECK-NEXT:                 let [[T_1:__t[0-9]+]] = core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     _mm512_set1_epi32(32i32),
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::simd::Select::select(
// CHECK-NEXT:                     core::simd::cmp::SimdPartialEq::simd_eq(
// CHECK-NEXT:                         [[T_0]],
// CHECK-NEXT:                         core::simd::Simd::splat(0i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [[T_1]],
// CHECK-NEXT:                     core::simd::num::SimdUint::cast::<i32>(
// CHECK-NEXT:                         core::simd::num::SimdUint::leading_zeros(
// CHECK-NEXT:                             core::simd::num::SimdInt::cast::<u32>([[T_0]]),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi64_ps(__A: core::simd::Simd<i64, 8>) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 8>::from_bitmask(((-1i32 as u8) as u8) as u64),
// CHECK-NEXT:         core::simd::num::SimdInt::cast::<f32>(__A),
// CHECK-NEXT:         unsafe { _mm256_setzero_ps() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512dq")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_cvtepu64_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i32, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:         core::simd::num::SimdUint::cast::<f32>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bitalg")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_bitshuffle_epi64_mask(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> u32 {
// CHECK-NEXT:     ((unsafe {
// CHECK-NEXT:         __slate_intrinsic_c769db40d631d8aa(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                 __B,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }) & __U) as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bitalg")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_bitshuffle_epi64_mask(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> u16 {
// CHECK-NEXT:     ((unsafe {
// CHECK-NEXT:         __slate_intrinsic_af524321dc50fb17(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __B,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }) & __U) as u16
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bitalg")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_bitshuffle_epi64_mask(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __B: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> u16 {
// CHECK-NEXT:     unsafe { _mm_mask_bitshuffle_epi64_mask(-1i32 as u16, __A, __B) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512cd")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_lzcnt_epi64(__A: core::simd::Simd<i64, 4>) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let [[T_0]] = unsafe { _mm256_set1_epi64x(64i32 as i64) };
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::cmp::SimdPartialEq::simd_eq(__A, core::simd::Simd::splat(0i64)),
// CHECK-NEXT:             [[T_0]],
// CHECK-NEXT:             core::simd::num::SimdUint::cast::<i64>(
// CHECK-NEXT:                 core::simd::num::SimdUint::leading_zeros(
// CHECK-NEXT:                     core::simd::num::SimdInt::cast::<u64>(__A),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512cd")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_lzcnt_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i64, 4>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:         unsafe { _mm256_lzcnt_epi64(__A) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vp2intersect")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_2intersect_epi32(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __b: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __m0: &mut u16,
// CHECK-NEXT:     __m1: &mut u16,
// CHECK-NEXT: ) {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(__a)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(__b)
// CHECK-NEXT:     };
// CHECK-NEXT:     *__m0 = (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     core::simd::simd_swizzle!(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_1]],
// CHECK-NEXT:                             [15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16);
// CHECK-NEXT:     *__m1 = (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                     core::simd::simd_swizzle!(
// CHECK-NEXT:                         [[V_0]],
// CHECK-NEXT:                         [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [14, 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         [[V_1]],
// CHECK-NEXT:                         core::simd::simd_swizzle!(
// CHECK-NEXT:                             [[V_0]],
// CHECK-NEXT:                             [15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u16);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vp2intersect")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_2intersect_epi64(
// CHECK-NEXT:     __a: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __b: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __m0: &mut u8,
// CHECK-NEXT:     __m1: &mut u8,
// CHECK-NEXT: ) {
// CHECK-NEXT:     *__m0 = (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     __a,
// CHECK-NEXT:                     core::simd::simd_swizzle!(__b, [0, 1, 2, 3]),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __a,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__b, [1, 2, 3, 0]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __a,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__b, [2, 3, 0, 1]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __a,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__b, [3, 0, 1, 2]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8);
// CHECK-NEXT:     *__m1 = (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:             <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                     __b,
// CHECK-NEXT:                     core::simd::simd_swizzle!(__a, [0, 1, 2, 3]),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_simd(),
// CHECK-NEXT:             core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __b,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__a, [1, 2, 3, 0]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __b,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__a, [2, 3, 0, 1]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8)
// CHECK-NEXT:         | (core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                 <core::simd::Simd<i64, 4> as core::simd::cmp::SimdPartialEq>::simd_eq(
// CHECK-NEXT:                         __b,
// CHECK-NEXT:                         core::simd::simd_swizzle!(__a, [3, 0, 1, 2]),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:                 core::simd::Simd::<i64, 4>::default(),
// CHECK-NEXT:             )
// CHECK-NEXT:             .to_bitmask() as u8);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn scalar_masks(mask: u32) {
// CHECK-NEXT:     let a: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         _mm_setr_ps(2.0f32, 10.0f32, 20.0f32, 30.0f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f32, 4> = unsafe { _mm_set1_ps(3.0f32) };
// CHECK-NEXT:     let c: core::simd::Simd<f32, 4> = unsafe { _mm_set1_ps(4.0f32) };
// CHECK-NEXT:     let da: core::simd::Simd<f64, 2> = unsafe { _mm_setr_pd(5.0f64, 50.0f64) };
// CHECK-NEXT:     let db: core::simd::Simd<f64, 2> = unsafe { _mm_set1_pd(6.0f64) };
// CHECK-NEXT:     let dc: core::simd::Simd<f64, 2> = unsafe { _mm_set1_pd(7.0f64) };
// CHECK-NEXT:     let mut r: __SlateAlign16<[f32; 4]> = __SlateAlign16([0 as f32; 4]);
// CHECK-NEXT:     let mut s: __SlateAlign16<[f64; 2]> = __SlateAlign16([0 as f64; 2]);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]] = unsafe { _mm_mask_fmadd_ss(a, mask as u8, b, c) };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_0]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmadd_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_1]] = unsafe { _mm_mask3_fmsub_sd(da, db, dc, mask as u8) };
// CHECK-NEXT:         unsafe { _mm_storeu_pd(s.0.as_mut_slice(), [[T_1]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"fmsub_sd %.1f %.1f\n".as_ptr(), s.0[0], s.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_ee32543a79f8b60e(
// CHECK-NEXT:                 a,
// CHECK-NEXT:                 _mm_set1_ps(16.0f32),
// CHECK-NEXT:                 _mm_setzero_ps(),
// CHECK-NEXT:                 (mask as u8) as i8,
// CHECK-NEXT:                 const { 0x00i32 | 0x08i32 },
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_2]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"sqrt_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_3:__t[0-9]+]] = unsafe { _mm_mask_move_ss(a, (mask >> 1i32) as u8, a, b) };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_3]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"move_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_4:__t[0-9]+]] = unsafe { _mm_maskz_move_sd(mask as u8, da, db) };
// CHECK-NEXT:         unsafe { _mm_storeu_pd(s.0.as_mut_slice(), [[T_4]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"move_sd %.1f %.1f\n".as_ptr(), s.0[0], s.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_5:__t[0-9]+]] = unsafe { _mm_maskz_fmadd_ss(mask as u8, a, b, c) };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_5]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maskz_fmadd_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_6:__t[0-9]+]] = unsafe { _mm_maskz_fnmadd_ss(mask as u8, a, b, c) };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_6]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maskz_fnmadd_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_7:__t[0-9]+]] = unsafe { _mm_mask3_fmadd_sd(da, db, dc, mask as u8) };
// CHECK-NEXT:         unsafe { _mm_storeu_pd(s.0.as_mut_slice(), [[T_7]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"mask3_fmadd_sd %.1f %.1f\n".as_ptr(), s.0[0], s.0[1])
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_8:__t[0-9]+]] = unsafe { _mm_mask3_fmsub_ss(a, b, c, mask as u8) };
// CHECK-NEXT:         unsafe { _mm_storeu_ps(r.0.as_mut_slice(), [[T_8]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"mask3_fmsub_ss %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_9:__t[0-9]+]] = unsafe { _mm_mask_fmadd_sd(da, mask as u8, db, dc) };
// CHECK-NEXT:         unsafe { _mm_storeu_pd(s.0.as_mut_slice(), [[T_9]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"mask_fmadd_sd %.1f %.1f\n".as_ptr(), s.0[0], s.0[1])
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_10:__t[0-9]+]] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_514ff8f51edbabd3(
// CHECK-NEXT:                 da,
// CHECK-NEXT:                 _mm_set1_pd(81.0f64),
// CHECK-NEXT:                 dc,
// CHECK-NEXT:                 (mask as u8) as i8,
// CHECK-NEXT:                 const { 0x00i32 | 0x08i32 },
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { _mm_storeu_pd(s.0.as_mut_slice(), [[T_10]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"sqrt_sd %.1f %.1f\n".as_ptr(), s.0[0], s.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut fs: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ps(
// CHECK-NEXT:             fs.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask3_fmsubadd_ps(
// CHECK-NEXT:                 _mm512_set1_ps(2.0f32),
// CHECK-NEXT:                 _mm512_set1_ps(3.0f32),
// CHECK-NEXT:                 _mm512_set1_ps(1.0f32),
// CHECK-NEXT:                 mask.wrapping_mul(0x5a5a) as u16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("fmsubadd_ps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.0f".as_ptr(), fs.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut ds: __SlateAlign16<[f64; 8]> = __SlateAlign16([0 as f64; 8]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_pd(
// CHECK-NEXT:             ds.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask3_fmsubadd_pd(
// CHECK-NEXT:                 _mm512_set1_pd(2.0f64),
// CHECK-NEXT:                 _mm512_set1_pd(3.0f64),
// CHECK-NEXT:                 _mm512_set1_pd(1.0f64),
// CHECK-NEXT:                 mask.wrapping_mul(0x3c) as u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("fmsubadd_pd");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.0f".as_ptr(), ds.0[i as usize]) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512dq,avx512vl,avx512cd,avx512bitalg")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn vector_misc(mask: u32, seed: i32) {
// CHECK-NEXT:     let mut q: __SlateAlign16<[i64; 8]> = __SlateAlign16([0i64; 8]);
// CHECK-NEXT:     let mut d: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         q.0[i as usize] = ((seed * (i - 3)) as i64) << i * 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         d.0[i as usize] = seed << i;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut out: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_ps(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             _mm512_cvtepi64_ps(_mm512_loadu_si512(q.0.as_mut_ptr() as *const ())),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_ps(
// CHECK-NEXT:             out.0.as_mut_ptr().add(8),
// CHECK-NEXT:             _mm512_mask_cvtepu64_ps(
// CHECK-NEXT:                 _mm256_set1_ps(-1.0f32),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 _mm512_loadu_si512(q.0.as_mut_ptr() as *const ()),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("cvtqq2ps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.0f".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let half: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         _mm_setr_epi16(
// CHECK-NEXT:             0x3c00i16, 0x4000i16, 0x4200i16, 0x4400i16, 0x4500i16, 0x4600i16, 0x4700i16,
// CHECK-NEXT:             0x4800i16,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_ps(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             _mm256_mask_cvtph_ps(_mm256_set1_ps(-1.0f32), mask as u8, half),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("cvtph2ps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.1f".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let bits: u64 = unsafe {
// CHECK-NEXT:         _mm512_bitshuffle_epi64_mask(
// CHECK-NEXT:             _mm512_set1_epi64(0x0123456789abcdefi64),
// CHECK-NEXT:             _mm512_set1_epi64(0x3f2a150c03020100i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"bitshuffle %016llx\n".as_ptr(), bits as u64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let bits16: u16 = unsafe {
// CHECK-NEXT:         _mm_bitshuffle_epi64_mask(
// CHECK-NEXT:             _mm_set1_epi64x(0x0123456789abcdefi64),
// CHECK-NEXT:             _mm_set1_epi64x(0x3f2a150c03020100i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let bits32: u32 = unsafe {
// CHECK-NEXT:         _mm256_mask_bitshuffle_epi64_mask(
// CHECK-NEXT:             mask.wrapping_mul(0x01010101) as u32,
// CHECK-NEXT:             _mm256_set1_epi64x(0x0123456789abcdefi64),
// CHECK-NEXT:             _mm256_set1_epi64x(0x0001020304050607i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"bitshuffle128/256 %04x %08x\n".as_ptr(),
// CHECK-NEXT:             bits16 as i32,
// CHECK-NEXT:             bits32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut lz: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_si512(
// CHECK-NEXT:             lz.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_lzcnt_epi32(_mm512_loadu_si512(d.0.as_mut_ptr() as *const ())),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("lzcnt");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         print!(" {}", lz.0[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut lq: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_si256(
// CHECK-NEXT:             lq.0.as_mut_ptr() as *mut core::simd::Simd<i64, 4>,
// CHECK-NEXT:             _mm256_mask_lzcnt_epi64(
// CHECK-NEXT:                 _mm256_set1_epi64x(-7i64),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 _mm256_setr_epi64x(0i64, 1i64, seed as i64, -1i64),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lzcnt64 %lld %lld %lld %lld\n".as_ptr(),
// CHECK-NEXT:             lq.0[0],
// CHECK-NEXT:             lq.0[1],
// CHECK-NEXT:             lq.0[2],
// CHECK-NEXT:             lq.0[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512vp2intersect")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn intersect() {
// CHECK-NEXT:     let mut k1: u16 = 0;
// CHECK-NEXT:     let mut k2: u16 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_2intersect_epi32(
// CHECK-NEXT:             _mm512_set1_epi32(3i32),
// CHECK-NEXT:             _mm512_setr_epi32(
// CHECK-NEXT:                 0i32, 1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, 8i32, 9i32, 10i32, 11i32,
// CHECK-NEXT:                 12i32, 13i32, 14i32, 15i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:             &mut k1,
// CHECK-NEXT:             &mut k2,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"vp2intersect %04x %04x\n".as_ptr(), k1 as i32, k2 as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut q1: u8 = 0;
// CHECK-NEXT:     let mut q2: u8 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_2intersect_epi64(
// CHECK-NEXT:             _mm256_setr_epi64x(1i64, 5i64, 9i64, 5i64),
// CHECK-NEXT:             _mm256_setr_epi64x(5i64, 7i64, 1i64, 2i64),
// CHECK-NEXT:             &mut q1,
// CHECK-NEXT:             &mut q2,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vp2intersect64 %02x %02x\n".as_ptr(),
// CHECK-NEXT:             q1 as i32,
// CHECK-NEXT:             q2 as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe { scalar_masks(argc as u32) };
// CHECK-NEXT:     unsafe { scalar_masks(0u32) };
// CHECK-NEXT:     unsafe { vector_misc(0x6du32.wrapping_mul(argc as u32), argc) };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512vp2intersect") {
// CHECK-NEXT:         unsafe { intersect() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("vp2intersect ffff 0008\nvp2intersect64 0b 05");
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
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
