#include <immintrin.h>
#include <stdio.h>
#include <string.h>

static void show_i(const char *name, __m128i v) {
  int w[4];
  memcpy(w, &v, 16);
  printf("%s %d %d %d %d\n", name, w[0], w[1], w[2], w[3]);
}

static void show_d(const char *name, const double *d, int n) {
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %g", d[i]);
  printf("\n");
}

__attribute__((target("avx2,sse4.1"), noinline)) static void avx2_ops(int seed) {
  double d[4];
  float f[4];
  __m256d a = _mm256_setr_pd(1.5 * seed, -2.5, 3.5, -0.5);
  _mm256_storeu_pd(d, _mm256_round_pd(a, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC));
  show_d("round_pd", d, 4);
  __m128d x = _mm_setr_pd(1.0, (double)seed), y = _mm_setr_pd(2.0, 1.0);
  _mm_storeu_pd(d, _mm_cmp_pd(x, y, _CMP_LT_OQ));
  printf("cmp_pd %d %d\n", d[0] != 0, d[1] != 0);
  __m128i v = _mm_setr_epi32(seed, 20, 30, 40);
  show_i("shuffle_epi32", _mm_shuffle_epi32(v, 0x1b));
  show_i("extractf128", _mm256_extractf128_si256(_mm256_setr_epi32(1, 2, 3, 4, 5, 6, 7, seed), 1));
  __m128 p = _mm_setr_ps(1, 2, 3, (float)seed), q = _mm_setr_ps(10, 20, 30, 40);
  _mm_storeu_ps(f, _mm_blend_ps(p, q, 0x5));
  printf("blend_ps %g %g %g %g\n", f[0], f[1], f[2], f[3]);
  _mm_storeu_ps(f, _mm_dp_ps(p, q, 0xf1));
  printf("dp_ps %g %g\n", f[0], f[1]);
  show_i("insert_epi32", _mm_insert_epi32(v, -7, 2));
  printf("extract_epi16 %d\n", _mm_extract_epi16(_mm_set1_epi16((short)(seed * 300)), 3));
  __m256i r = _mm256_permute4x64_epi64(_mm256_setr_epi64x(1, 2, 3, seed), 0x1b);
  long long q4[4];
  memcpy(q4, &r, 32);
  printf("permute4x64 %lld %lld %lld %lld\n", q4[0], q4[1], q4[2], q4[3]);
}

__attribute__((target("avx512f,avx512vl"), noinline)) static void avx512_ops(int seed) {
  int out[16];
  __m512i a = _mm512_set1_epi32(seed * 3);
  __m512i b = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  printf("cmp_mask %04x\n", _mm512_cmp_epi32_mask(a, b, _MM_CMPINT_LT));
  _mm512_storeu_si512(out, _mm512_ternarylogic_epi32(a, b, _mm512_set1_epi32(0xff), 0x96));
  printf("ternlog %d %d\n", out[1], out[15]);
}

int main(int argc, char **argv) {
  (void)argv;
  avx2_ops(argc);
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl"))
    avx512_ops(argc);
  else
    printf("skip avx512\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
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
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.pternlog.d.512"]
// CHECK-NEXT:     fn __slate_intrinsic_46ee2c9ee22fac55(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx.round.pd.256"]
// CHECK-NEXT:     fn __slate_intrinsic_9c4325d4082bc39c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_1]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.sse41.dpps"]
// CHECK-NEXT:     fn __slate_intrinsic_c5a9bb9de84d897d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: i8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_ps(__Z: f32, __Y: f32, __X: f32, __W: f32) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__Z, __Y, __X, __W]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_storeu_ps(__P: *mut f32, __A: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     unsafe { (__P as *mut core::simd::Simd<f32, 4>).write_unaligned(__A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_pd(__W: f64, __X: f64) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__W, __X]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_storeu_pd(__P: *mut f64, __A: core::simd::Simd<f64, 2>) {
// CHECK-NEXT:     unsafe { (__P as *mut core::simd::Simd<f64, 2>).write_unaligned(__A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set_epi32(
// CHECK-NEXT:     __q3: i32,
// CHECK-NEXT:     __q2: i32,
// CHECK-NEXT:     __q1: i32,
// CHECK-NEXT:     __q0: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__q0, __q1, __q2, __q3],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set_epi16(
// CHECK-NEXT:     __q7: i16,
// CHECK-NEXT:     __q6: i16,
// CHECK-NEXT:     __q5: i16,
// CHECK-NEXT:     __q4: i16,
// CHECK-NEXT:     __q3: i16,
// CHECK-NEXT:     __q2: i16,
// CHECK-NEXT:     __q1: i16,
// CHECK-NEXT:     __q0: i16,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__q0, __q1, __q2, __q3, __q4, __q5, __q6, __q7],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_set1_epi16(__A: i16) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return _mm_set_epi16(__A, __A, __A, __A, __A, __A, __A, __A);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _mm_setr_epi32(
// CHECK-NEXT:     __q0: i32,
// CHECK-NEXT:     __q1: i32,
// CHECK-NEXT:     __q2: i32,
// CHECK-NEXT:     __q3: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return _mm_set_epi32(__q3, __q2, __q1, __q0);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_pd(__P: *mut f64, __A: core::simd::Simd<f64, 4>) {
// CHECK-NEXT:     unsafe { (__P as *mut core::simd::Simd<f64, 4>).write_unaligned(__A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_pd(
// CHECK-NEXT:     __A: f64,
// CHECK-NEXT:     __B: f64,
// CHECK-NEXT:     __C: f64,
// CHECK-NEXT:     __D: f64,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__D, __C, __B, __A]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_set_epi32(
// CHECK-NEXT:     __A: i32,
// CHECK-NEXT:     __B: i32,
// CHECK-NEXT:     __C: i32,
// CHECK-NEXT:     __D: i32,
// CHECK-NEXT:     __E: i32,
// CHECK-NEXT:     __F: i32,
// CHECK-NEXT:     __G: i32,
// CHECK-NEXT:     __H: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [__H, __G, __F, __E, __D, __C, __B, __A],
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
// CHECK-NEXT:     __A: i64,
// CHECK-NEXT:     __B: i64,
// CHECK-NEXT:     __C: i64,
// CHECK-NEXT:     __D: i64,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([__D, __C, __B, __A]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setr_pd(
// CHECK-NEXT:     __A: f64,
// CHECK-NEXT:     __B: f64,
// CHECK-NEXT:     __C: f64,
// CHECK-NEXT:     __D: f64,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_pd(__D, __C, __B, __A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setr_epi32(
// CHECK-NEXT:     __A: i32,
// CHECK-NEXT:     __B: i32,
// CHECK-NEXT:     __C: i32,
// CHECK-NEXT:     __D: i32,
// CHECK-NEXT:     __E: i32,
// CHECK-NEXT:     __F: i32,
// CHECK-NEXT:     __G: i32,
// CHECK-NEXT:     __H: i32,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi32(__H, __G, __F, __E, __D, __C, __B, __A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setr_epi64x(
// CHECK-NEXT:     __A: i64,
// CHECK-NEXT:     __B: i64,
// CHECK-NEXT:     __C: i64,
// CHECK-NEXT:     __D: i64,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi64x(__D, __C, __B, __A) };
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
// CHECK-NEXT: unsafe fn _mm512_set1_epi32(__A: i32) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i32, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                         __A,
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
// CHECK-NEXT: unsafe fn _mm512_storeu_si512(__P: *mut (), __A: core::simd::Simd<i64, 8>) {
// CHECK-NEXT:     unsafe { (__P as *mut core::simd::Simd<i64, 8>).write_unaligned(__A) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_i(name: *const i8, mut v: core::simd::Simd<i64, 2>) {
// CHECK-NEXT:     let mut w: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             w.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             w.0[0],
// CHECK-NEXT:             w.0[1],
// CHECK-NEXT:             w.0[2],
// CHECK-NEXT:             w.0[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_d(name: *const i8, d: *const f64, n: i32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), *d.offset(i as isize)) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2,sse4.1")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx2_ops(seed: i32) {
// CHECK-NEXT:     let mut d: __SlateAlign16<[f64; 4]> = __SlateAlign16([0 as f64; 4]);
// CHECK-NEXT:     let mut f: __SlateAlign16<[f32; 4]> = __SlateAlign16([0 as f32; 4]);
// CHECK-NEXT:     let a: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         _mm256_setr_pd(1.5f64 * (seed as f64), -2.5f64, 3.5f64, -0.5f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_pd(
// CHECK-NEXT:             d.0.as_mut_ptr(),
// CHECK-NEXT:             __slate_intrinsic_9c4325d4082bc39c(a, const { 0x01i32 | 0x08i32 }),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"round_pd".as_ptr(), d.0.as_mut_ptr() as *const f64, 4i32);
// CHECK-NEXT:     let x: core::simd::Simd<f64, 2> = _mm_setr_pd(1.0f64, seed as f64);
// CHECK-NEXT:     let y: core::simd::Simd<f64, 2> = _mm_setr_pd(2.0f64, 1.0f64);
// CHECK-NEXT:     _mm_storeu_pd(
// CHECK-NEXT:         d.0.as_mut_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 <core::simd::Simd<f64, 2> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                         x,
// CHECK-NEXT:                         y,
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .to_simd(),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "cmp_pd {} {}",
// CHECK-NEXT:         (d.0[0] != (0i32 as f64)) as i32,
// CHECK-NEXT:         (d.0[1] != (0i32 as f64)) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     let v: core::simd::Simd<i64, 2> = _mm_setr_epi32(seed, 20i32, 30i32, 40i32);
// CHECK-NEXT:     show_i(
// CHECK-NEXT:         c"shuffle_epi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [3, 2, 1, 0]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_i(
// CHECK-NEXT:         c"extractf128".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                         _mm256_setr_epi32(1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, seed),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [4, 5, 6, 7]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let p: core::simd::Simd<f32, 4> = _mm_setr_ps(
// CHECK-NEXT:         1i32 as f32,
// CHECK-NEXT:         2i32 as f32,
// CHECK-NEXT:         3i32 as f32,
// CHECK-NEXT:         seed as f32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let q: core::simd::Simd<f32, 4> = _mm_setr_ps(
// CHECK-NEXT:         10i32 as f32,
// CHECK-NEXT:         20i32 as f32,
// CHECK-NEXT:         30i32 as f32,
// CHECK-NEXT:         40i32 as f32,
// CHECK-NEXT:     );
// CHECK-NEXT:     _mm_storeu_ps(f.0.as_mut_ptr(), core::simd::simd_swizzle!(p, q, [4, 1, 6, 3]));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"blend_ps %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             f.0[0] as f64,
// CHECK-NEXT:             f.0[1] as f64,
// CHECK-NEXT:             f.0[2] as f64,
// CHECK-NEXT:             f.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     _mm_storeu_ps(
// CHECK-NEXT:         f.0.as_mut_ptr(),
// CHECK-NEXT:         unsafe { __slate_intrinsic_c5a9bb9de84d897d(p, q, const { -15i8 }) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"dp_ps %g %g\n".as_ptr(), f.0[0] as f64, f.0[1] as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     show_i(
// CHECK-NEXT:         c"insert_epi32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::simd::Simd::splat(-7i32),
// CHECK-NEXT:                     [0, 1, 6, 3]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "extract_epi16 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 _mm_set1_epi16((seed * 300) as i16),
// CHECK-NEXT:             )[3] as u16) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut r: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::simd::simd_swizzle!(
// CHECK-NEXT:             _mm256_setr_epi64x(1i64, 2i64, 3i64, seed as i64),
// CHECK-NEXT:             [3, 2, 1, 0]
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut q4: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const u8,
// CHECK-NEXT:             q4.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             32 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"permute4x64 %lld %lld %lld %lld\n".as_ptr(),
// CHECK-NEXT:             q4.0[0],
// CHECK-NEXT:             q4.0[1],
// CHECK-NEXT:             q4.0[2],
// CHECK-NEXT:             q4.0[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512_ops(seed: i32) {
// CHECK-NEXT:     let mut out: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     let a: core::simd::Simd<i64, 8> = unsafe { _mm512_set1_epi32(seed * 3) };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         _mm512_set_epi32(
// CHECK-NEXT:             15i32, 14i32, 13i32, 12i32, 11i32, 10i32, 9i32, 8i32, 7i32, 6i32, 5i32, 4i32,
// CHECK-NEXT:             3i32, 2i32, 1i32, 0i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmp_mask %04x\n".as_ptr(),
// CHECK-NEXT:             ((core::simd::cmp::SimdPartialOrd::simd_lt(
// CHECK-NEXT:                     <core::simd::Simd<i32, 16> as core::simd::cmp::SimdPartialOrd>::simd_lt(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                                 a,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                                 b,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .to_simd(),
// CHECK-NEXT:                     core::simd::Simd::<i32, 16>::default(),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_bitmask() as u16) as u16) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_si512(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_46ee2c9ee22fac55(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         a,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         b,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         _mm512_set1_epi32(0xffi32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     const { 150i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("ternlog {} {}", out.0[1], out.0[15]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe { avx2_ops(argc) };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         unsafe { avx512_ops(argc) };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("skip avx512");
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
