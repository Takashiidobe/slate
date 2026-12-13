#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512fp16,avx512vl"), noinline)) static void fp16_ops(unsigned mask, int seed) {
  _Float16 in[32];
  for (int i = 0; i < 32; i++)
    in[i] = (_Float16)(seed * (i + 1)) / (_Float16)4;
  __m512h v = _mm512_loadu_ph(in);
  printf("reduce_add %.2f\n", (float)_mm512_reduce_add_ph(v));
  printf("reduce_max %.2f\n", (float)_mm512_reduce_max_ph(v));
  printf("reduce_min %.2f\n", (float)_mm512_reduce_min_ph(v));

  _Float16 out[32];
  _mm512_storeu_ph(out, _mm512_mask_blend_ph((__mmask32)mask, v, _mm512_set1_ph((_Float16)-1)));
  printf("blend %.2f %.2f %.2f\n", (float)out[0], (float)out[1], (float)out[31]);
  _mm512_storeu_ph(out, _mm512_mask_fmadd_ph(v, (__mmask32)mask, v, _mm512_set1_ph((_Float16)2)));
  printf("fmadd %.2f %.2f\n", (float)out[0], (float)out[1]);

  _mm256_storeu_ph(out, _mm512_cvtepi32_ph(_mm512_set1_epi32(seed * 7)));
  printf("cvtdq2ph %.1f\n", (float)out[0]);
  _mm512_storeu_ph(out, _mm512_mask3_fmsub_ph(v, v, _mm512_set1_ph((_Float16)1), (__mmask32)mask));
  printf("fmsub3 %.2f %.2f\n", (float)out[0], (float)out[1]);
  _mm512_storeu_ph(out, _mm512_maskz_fmaddsub_ph((__mmask32)mask, v, v, v));
  printf("fmaddsub %.2f %.2f\n", (float)out[0], (float)out[2]);
  _mm512_storeu_ph(out, _mm512_fmadd_round_ph(v, v, v, _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC));
  printf("fmadd_round %.2f\n", (float)out[3]);
  __m256h half = _mm512_castph512_ph256(v);
  __m128h quarter = _mm512_castph512_ph128(v);
  printf("reduce256 %.2f %.2f\n", (float)_mm256_reduce_mul_ph(half), (float)_mm256_reduce_min_ph(half));
  printf("reduce128 %.2f %.2f\n", (float)_mm_reduce_add_ph(quarter), (float)_mm_reduce_max_ph(quarter));
  _mm_storeu_ph(out, _mm_mask_add_ph(quarter, (__mmask8)mask, quarter, quarter));
  printf("select128 %.2f %.2f\n", (float)out[0], (float)out[1]);
  _mm_storeu_ph(out, _mm_mask_fmadd_sh(quarter, (__mmask8)mask, quarter, quarter));
  printf("fmadd_sh %.2f %.2f\n", (float)out[0], (float)out[1]);
  _mm_storeu_ph(out, _mm_mask3_fmsub_sh(quarter, quarter, quarter, (__mmask8)mask));
  printf("fmsub_sh %.2f\n", (float)out[0]);
  _mm_storeu_ph(out, _mm_mask_sqrt_round_sh(quarter, (__mmask8)mask, quarter, quarter, _MM_FROUND_CUR_DIRECTION));
  printf("sqrt_sh %.3f\n", (float)out[0]);
  _mm_storeu_ph(out, _mm_mask_load_sh(quarter, (__mmask8)mask, in + 5));
  printf("load_sh %.2f %.2f\n", (float)out[0], (float)out[1]);
  _mm_mask_store_sh(out + 7, (__mmask8)mask, quarter);
  printf("store_sh %.2f\n", (float)out[7]);
  _mm256_storeu_ph(out, _mm512_maskz_cvtepu32_ph((__mmask16)mask, _mm512_set1_epi32(seed * 70001)));
  printf("cvtudq2ph %.1f %.1f\n", (float)out[0], (float)out[1]);
  _mm512_storeu_ph(out, _mm512_cvtepi16_ph(_mm512_set1_epi16((short)(-seed * 2049))));
  printf("cvtw2ph %.1f\n", (float)out[0]);
  _mm512_storeu_ph(out, _mm512_cvtepu16_ph(_mm512_set1_epi16((short)(seed * 4097))));
  printf("cvtuw2ph %.1f\n", (float)out[0]);
  _mm_storeu_ph(out, _mm512_cvtepi64_ph(_mm512_set1_epi64(-seed * 65537LL)));
  printf("cvtqq2ph %.1f\n", (float)out[0]);
  _mm_storeu_ph(out, _mm512_cvtepu64_ph(_mm512_set1_epi64(seed * 3LL)));
  printf("cvtuqq2ph %.1f\n", (float)out[0]);
  _mm512_storeu_ph(out, _mm512_mask_fcmadd_pch(v, (__mmask16)mask, v, v));
  printf("fcmaddc512 %.2f %.2f\n", (float)out[0], (float)out[1]);
  _mm_storeu_ph(out, _mm_mask_fmadd_sch(quarter, (__mmask8)mask, quarter, quarter));
  printf("fmaddc_sch %.2f %.2f %.2f\n", (float)out[0], (float)out[1], (float)out[2]);
  _mm_storeu_ph(out, _mm_mask3_fcmadd_sch(quarter, quarter, _mm_set1_ph((_Float16)5), (__mmask8)mask));
  printf("fcmaddc_sch3 %.2f %.2f %.2f\n", (float)out[0], (float)out[1], (float)out[2]);
  _mm512_storeu_ph(out, _mm512_set1_pch((_Float16)1.5 + (_Float16)-2 * 1.0if16));
  printf("set1_pch %.2f %.2f %.2f\n", (float)out[0], (float)out[1], (float)out[2]);

  __m128h c = _mm_fmadd_pch(_mm_set1_ph((_Float16)1), _mm_set1_ph((_Float16)2), _mm_set1_ph((_Float16)3));
  _mm_storeu_ph(out, c);
  printf("fmaddc %.1f %.1f\n", (float)out[0], (float)out[1]);
}

int main(int argc, char **argv) {
  (void)argv;
  if (__builtin_cpu_supports("avx512fp16"))
    fp16_ops(0x55555555u * (unsigned)argc, argc);
  else
    printf("skip avx512fp16\n");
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
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.vfmadd.ph.512"]
// CHECK-NEXT:     fn __slate_intrinsic_35043e72a36fabbf(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.fmax.v8f16"]
// CHECK-NEXT:     fn __slate_intrinsic_483bf96715b69c27([[ARG_0]]: core::simd::Simd<f16, 8>) -> f16;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.vfmaddsub.ph.512"]
// CHECK-NEXT:     fn __slate_intrinsic_6fe2e18d35bc1ec3(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_3]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.mask.vfmadd.csh"]
// CHECK-NEXT:     fn __slate_intrinsic_bbe8688dc77edbfb(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_3]]: i8,
// CHECK-NEXT:         [[ARG_4:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.mask.vfcmadd.cph.512"]
// CHECK-NEXT:     fn __slate_intrinsic_c49c9f8349e49516(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_3]]: i16,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.fmin.v32f16"]
// CHECK-NEXT:     fn __slate_intrinsic_caa353ee88f75459([[ARG_0]]: core::simd::Simd<f16, 32>) -> f16;
// CHECK-NEXT:     #[link_name = "llvm.fma.v8f16"]
// CHECK-NEXT:     fn __slate_intrinsic_cb52361392f5d6d1(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.mask.vfmadd.cph.128"]
// CHECK-NEXT:     fn __slate_intrinsic_cc2e508c76a303c9(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_3]]: i8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.mask.vfcmadd.csh"]
// CHECK-NEXT:     fn __slate_intrinsic_cca27fbf7d9aae20(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_3]]: i8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.fmin.v16f16"]
// CHECK-NEXT:     fn __slate_intrinsic_d12f1f94b9a880c([[ARG_0]]: core::simd::Simd<f16, 16>) -> f16;
// CHECK-NEXT:     #[link_name = "llvm.fma.v32f16"]
// CHECK-NEXT:     fn __slate_intrinsic_d42622ff46e3e91d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512fp16.mask.sqrt.sh"]
// CHECK-NEXT:     fn __slate_intrinsic_eb336ce65486f11a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<f16, 8>,
// CHECK-NEXT:         [[ARG_3]]: i8,
// CHECK-NEXT:         [[ARG_4]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<f16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.fmax.v32f16"]
// CHECK-NEXT:     fn __slate_intrinsic_eff3d9f1a066a4eb([[ARG_0]]: core::simd::Simd<f16, 32>) -> f16;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __loadu_ph {
// CHECK-NEXT:     __v: core::simd::Simd<f16, 32>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ph__922 {
// CHECK-NEXT:     __v: core::simd::Simd<f16, 32>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ph__930 {
// CHECK-NEXT:     __v: core::simd::Simd<f16, 16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __storeu_ph__938 {
// CHECK-NEXT:     __v: core::simd::Simd<f16, 8>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_ps(__w: f32) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 16> = unsafe {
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
// CHECK-NEXT: unsafe fn _mm512_set1_epi16(__w: i16) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i16, 32> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
// CHECK-NEXT:                         __w,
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
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_ph() -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setzero_ph() -> core::simd::Simd<f16, 16> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f16, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_setzero_ph() -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f16, 32> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                     0.0f64 as f16,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_ph(__h: f16) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f16, 32> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                     __h,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_pch(__h: num_complex::Complex<f16>) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:             _mm512_set1_ps(core::mem::transmute::<num_complex::Complex<f16>, f32>(__h)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castph512_ph128(
// CHECK-NEXT:     __a: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(__a, __a, [0, 1, 2, 3, 4, 5, 6, 7]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_castph512_ph256(
// CHECK-NEXT:     __a: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 16> {
// CHECK-NEXT:     return core::simd::simd_swizzle!(
// CHECK-NEXT:         __a,
// CHECK-NEXT:         __a,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_load_sh(
// CHECK-NEXT:     __W: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let src: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::simd::simd_swizzle!(__W, _mm_setzero_ph(), [0, 8, 8, 8, 8, 8, 8, 8])
// CHECK-NEXT:     };
// CHECK-NEXT:     return core::simd::Simd::load_select_ptr(
// CHECK-NEXT:         (__A as *const core::simd::Simd<f16, 8>) as *const f16,
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask((((__U as i32) & 1) as u8) as u64),
// CHECK-NEXT:         src,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_loadu_ph(__p: *const ()) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__p as *const __loadu_ph)).__v).read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_store_sh(__W: *mut (), __U: u8, __A: core::simd::Simd<f16, 8>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __A,
// CHECK-NEXT:         (__W as *mut core::simd::Simd<f16, 8>) as *mut f16,
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask((((__U as i32) & 1) as u8) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_storeu_ph(__P: *mut (), __A: core::simd::Simd<f16, 32>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_ph__922)).__v)
// CHECK-NEXT:             .write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_ph(__P: *mut (), __A: core::simd::Simd<f16, 16>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_ph__930)).__v)
// CHECK-NEXT:             .write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_storeu_ph(__P: *mut (), __A: core::simd::Simd<f16, 8>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_ph__938)).__v)
// CHECK-NEXT:             .write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi16_ph(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask(((-1i32 as u32) as u32) as u64),
// CHECK-NEXT:         core::simd::num::SimdInt::cast::<f16>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         unsafe { _mm512_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepu16_ph(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask(((-1i32 as u32) as u32) as u64),
// CHECK-NEXT:         core::simd::num::SimdUint::cast::<f16>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<u16, 32>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         unsafe { _mm512_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi32_ph(
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 16> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 16>::from_bitmask(((-1i32 as u16) as u16) as u64),
// CHECK-NEXT:         core::simd::num::SimdInt::cast::<f16>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         unsafe { _mm256_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_cvtepu32_ph(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 16> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 16>::from_bitmask((__U as u16) as u64),
// CHECK-NEXT:         core::simd::num::SimdUint::cast::<f16>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<u32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         unsafe { _mm256_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepi64_ph(__A: core::simd::Simd<i64, 8>) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask(((-1i32 as u8) as u8) as u64),
// CHECK-NEXT:         core::simd::num::SimdInt::cast::<f16>(__A),
// CHECK-NEXT:         unsafe { _mm_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtepu64_ph(__A: core::simd::Simd<i64, 8>) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask(((-1i32 as u8) as u8) as u64),
// CHECK-NEXT:         core::simd::num::SimdUint::cast::<f16>(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<u64, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         unsafe { _mm_setzero_ph() },
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_fmadd_ph(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask((__U as u32) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_d42622ff46e3e91d(__A, __B, __C) },
// CHECK-NEXT:         __A,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_fmaddsub_ph(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __A: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask((__U as u32) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_6fe2e18d35bc1ec3(__A, __B, __C, const { 0x04i32 }) },
// CHECK-NEXT:         core::simd::Simd::splat(0f16),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask3_fmsub_ph(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask((__U as u32) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_d42622ff46e3e91d(__A, __B, -__C) },
// CHECK-NEXT:         __C,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_fmadd_sh(
// CHECK-NEXT:     __W: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_cb52361392f5d6d1(__W, __A, __B) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask3_fmsub_sh(
// CHECK-NEXT:     __W: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __X: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __Y: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask(((__U & 1) as u8) as u64),
// CHECK-NEXT:         unsafe { __slate_intrinsic_cb52361392f5d6d1(__W, __X, -__Y) },
// CHECK-NEXT:         __Y,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask3_fcmadd_sch(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(__C)
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::simd::simd_swizzle!(
// CHECK-NEXT:                 __slate_intrinsic_cca27fbf7d9aae20(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         __A,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     __U as i8,
// CHECK-NEXT:                     const { 0x04i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 [[V_0]],
// CHECK-NEXT:                 [0, 5, 6, 7]
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_fmadd_sch(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(__A)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: u8 = __U;
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i32, 4>::from_bitmask(([[V_1]] as u8) as u64),
// CHECK-NEXT:                 __slate_intrinsic_bbe8688dc77edbfb(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         __C,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [[V_1]] as i8,
// CHECK-NEXT:                     const { 0x04i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 [[V_0]],
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_fcmadd_pch(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f16, 32>, core::simd::Simd<f32, 16>>(__A)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: u16 = __U;
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i32, 16>::from_bitmask(([[V_1]] as u16) as u64),
// CHECK-NEXT:                 __slate_intrinsic_c49c9f8349e49516(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 32>, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         __B,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f16, 32>, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         __C,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [[V_1]] as i16,
// CHECK-NEXT:                     const { 0x04i32 },
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 [[V_0]],
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_reduce_add_ph(__W: core::simd::Simd<f16, 32>) -> f16 {
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<f16, 16> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __W,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:     )
// CHECK-NEXT:         + core::simd::simd_swizzle!(
// CHECK-NEXT:             __W,
// CHECK-NEXT:             [16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31]
// CHECK-NEXT:         );
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<f16, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         [[V_0]],
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     ) + core::simd::simd_swizzle!([[V_0]], [8, 9, 10, 11, 12, 13, 14, 15]);
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: core::simd::Simd<f16, 4> = core::simd::simd_swizzle!([[V_1]], [0, 1, 2, 3])
// CHECK-NEXT:         + core::simd::simd_swizzle!([[V_1]], [4, 5, 6, 7]);
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: core::simd::Simd<f16, 2> = core::simd::simd_swizzle!([[V_2]], [0, 1])
// CHECK-NEXT:         + core::simd::simd_swizzle!([[V_2]], [2, 3]);
// CHECK-NEXT:     -0f16
// CHECK-NEXT:         + (core::simd::simd_swizzle!([[V_3]], [0])
// CHECK-NEXT:             + core::simd::simd_swizzle!([[V_3]], [1]))[0]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_reduce_max_ph(__V: core::simd::Simd<f16, 32>) -> f16 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_eff3d9f1a066a4eb(__V) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_reduce_min_ph(__V: core::simd::Simd<f16, 32>) -> f16 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_caa353ee88f75459(__V) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_blend_ph(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __A: core::simd::Simd<f16, 32>,
// CHECK-NEXT:     __W: core::simd::Simd<f16, 32>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 32>::from_bitmask((__U as u32) as u64),
// CHECK-NEXT:         __W,
// CHECK-NEXT:         __A,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_set1_ph(__h: f16) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [__h, __h, __h, __h, __h, __h, __h, __h],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_add_ph(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return __A + __B;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_add_ph(
// CHECK-NEXT:     __W: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:         unsafe { _mm_add_ph(__A, __B) },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_fmadd_pch(
// CHECK-NEXT:     __A: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f16, 8>,
// CHECK-NEXT:     __C: core::simd::Simd<f16, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 4>, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             __slate_intrinsic_cc2e508c76a303c9(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     __B,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     __C,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 (-1i32 as u8) as i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_reduce_mul_ph(__W: core::simd::Simd<f16, 16>) -> f16 {
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<f16, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __W,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     ) * core::simd::simd_swizzle!(__W, [8, 9, 10, 11, 12, 13, 14, 15]);
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<f16, 4> = core::simd::simd_swizzle!([[V_0]], [0, 1, 2, 3])
// CHECK-NEXT:         * core::simd::simd_swizzle!([[V_0]], [4, 5, 6, 7]);
// CHECK-NEXT:     let [[V_2]]: core::simd::Simd<f16, 2> = core::simd::simd_swizzle!([[V_1]], [0, 1])
// CHECK-NEXT:         * core::simd::simd_swizzle!([[V_1]], [2, 3]);
// CHECK-NEXT:     1f16
// CHECK-NEXT:         * (core::simd::simd_swizzle!([[V_2]], [0])
// CHECK-NEXT:             * core::simd::simd_swizzle!([[V_2]], [1]))[0]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_reduce_min_ph(__V: core::simd::Simd<f16, 16>) -> f16 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_d12f1f94b9a880c(__V) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_reduce_add_ph(__W: core::simd::Simd<f16, 8>) -> f16 {
// CHECK-NEXT:     let [[V_0]]: core::simd::Simd<f16, 4> = core::simd::simd_swizzle!(__W, [0, 1, 2, 3])
// CHECK-NEXT:         + core::simd::simd_swizzle!(__W, [4, 5, 6, 7]);
// CHECK-NEXT:     let [[V_1]]: core::simd::Simd<f16, 2> = core::simd::simd_swizzle!([[V_0]], [0, 1])
// CHECK-NEXT:         + core::simd::simd_swizzle!([[V_0]], [2, 3]);
// CHECK-NEXT:     -0f16
// CHECK-NEXT:         + (core::simd::simd_swizzle!([[V_1]], [0])
// CHECK-NEXT:             + core::simd::simd_swizzle!([[V_1]], [1]))[0]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_reduce_max_ph(__V: core::simd::Simd<f16, 8>) -> f16 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_483bf96715b69c27(__V) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn fp16_ops(mask: u32, seed: i32) {
// CHECK-NEXT:     let mut r#in: __SlateAlign16<[f16; 32]> = __SlateAlign16([0 as f16; 32]);
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         r#in.0[i as usize] = ((((seed * (i + 1)) as f16) as f32)
// CHECK-NEXT:             / ((4i32 as f16) as f32)) as f16;
// CHECK-NEXT:     }
// CHECK-NEXT:     let v: core::simd::Simd<f16, 32> = unsafe {
// CHECK-NEXT:         _mm512_loadu_ph(r#in.0.as_mut_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_add %.2f\n".as_ptr(),
// CHECK-NEXT:             (_mm512_reduce_add_ph(v) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_max %.2f\n".as_ptr(),
// CHECK-NEXT:             (_mm512_reduce_max_ph(v) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_min %.2f\n".as_ptr(),
// CHECK-NEXT:             (_mm512_reduce_min_ph(v) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut out: __SlateAlign16<[f16; 32]> = __SlateAlign16([0 as f16; 32]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask_blend_ph(mask as u32, v, _mm512_set1_ph(-1i32 as f16)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"blend %.2f %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:             (out.0[31] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask_fmadd_ph(v, mask as u32, v, _mm512_set1_ph(2i32 as f16)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmadd %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtepi32_ph(_mm512_set1_epi32(seed * 7)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtdq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask3_fmsub_ph(v, v, _mm512_set1_ph(1i32 as f16), mask as u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmsub3 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_maskz_fmaddsub_ph(mask as u32, v, v, v),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmaddsub %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[2] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i16, 32>::from_bitmask(
// CHECK-NEXT:                     ((-1i32 as u32) as u32) as u64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __slate_intrinsic_35043e72a36fabbf(v, v, v, const { 0x03i32 | 0x08i32 }),
// CHECK-NEXT:                 v,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"fmadd_round %.2f\n".as_ptr(), (out.0[3] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let half: core::simd::Simd<f16, 16> = unsafe { _mm512_castph512_ph256(v) };
// CHECK-NEXT:     let quarter: core::simd::Simd<f16, 8> = unsafe { _mm512_castph512_ph128(v) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce256 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (_mm256_reduce_mul_ph(half) as f32) as f64,
// CHECK-NEXT:             (_mm256_reduce_min_ph(half) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce128 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (_mm_reduce_add_ph(quarter) as f32) as f64,
// CHECK-NEXT:             (_mm_reduce_max_ph(quarter) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask_add_ph(quarter, mask as u8, quarter, quarter),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"select128 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask_fmadd_sh(quarter, mask as u8, quarter, quarter),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmadd_sh %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask3_fmsub_sh(quarter, quarter, quarter, mask as u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"fmsub_sh %.2f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             __slate_intrinsic_eb336ce65486f11a(
// CHECK-NEXT:                 quarter,
// CHECK-NEXT:                 quarter,
// CHECK-NEXT:                 quarter,
// CHECK-NEXT:                 (mask as u8) as i8,
// CHECK-NEXT:                 const { 0x04i32 },
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"sqrt_sh %.3f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask_load_sh(
// CHECK-NEXT:                 quarter,
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 r#in.0.as_mut_ptr().add(5) as *const (),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"load_sh %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_mask_store_sh(out.0.as_mut_ptr().add(7) as *mut (), mask as u8, quarter)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"store_sh %.2f\n".as_ptr(), (out.0[7] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_maskz_cvtepu32_ph(mask as u16, _mm512_set1_epi32(seed * 70001)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cvtudq2ph %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtepi16_ph(_mm512_set1_epi16((-seed * 2049) as i16)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtw2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtepu16_ph(_mm512_set1_epi16((seed * 4097) as i16)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtuw2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtepi64_ph(_mm512_set1_epi64((-seed as i64) * 65537)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtqq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtepu64_ph(_mm512_set1_epi64((seed as i64) * 3)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtuqq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_mask_fcmadd_pch(v, mask as u16, v, v),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fcmaddc512 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask_fmadd_sch(quarter, mask as u8, quarter, quarter),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmaddc_sch %.2f %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:             (out.0[2] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm_mask3_fcmadd_sch(quarter, quarter, _mm_set1_ph(5i32 as f16), mask as u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fcmaddc_sch3 %.2f %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:             (out.0[2] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_set1_pch(
// CHECK-NEXT:                 {
// CHECK-NEXT:                     let [[T_0:__t[0-9]+]] = ((1.5f64 as f16) as f32)
// CHECK-NEXT:                         + ((-2i32 as f16) as f32)
// CHECK-NEXT:                             * num_complex::Complex {
// CHECK-NEXT:                                 re: 0f16 as f32,
// CHECK-NEXT:                                 im: 1f16 as f32,
// CHECK-NEXT:                             };
// CHECK-NEXT:                     num_complex::Complex {
// CHECK-NEXT:                         re: [[T_0]].re as f16,
// CHECK-NEXT:                         im: [[T_0]].im as f16,
// CHECK-NEXT:                     }
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"set1_pch %.2f %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:             (out.0[2] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let c: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         _mm_fmadd_pch(
// CHECK-NEXT:             _mm_set1_ph(1i32 as f16),
// CHECK-NEXT:             _mm_set1_ph(2i32 as f16),
// CHECK-NEXT:             _mm_set1_ph(3i32 as f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { _mm_storeu_ph(out.0.as_mut_ptr() as *mut (), c) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fmaddc %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             (out.0[0] as f32) as f64,
// CHECK-NEXT:             (out.0[1] as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512fp16") {
// CHECK-NEXT:         unsafe { fp16_ops(0x55555555u32.wrapping_mul(argc as u32), argc) };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("skip avx512fp16");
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
