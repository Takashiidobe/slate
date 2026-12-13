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
// CHECK-NEXT: #![feature(stdarch_x86_avx512_f16)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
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
// CHECK-NEXT: #[target_feature(enable = "avx512fp16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_set1_pch(__h: num_complex::Complex<f16>) -> core::simd::Simd<f16, 32> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f32, 16>, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_set1_ps(
// CHECK-NEXT:                     core::mem::transmute::<num_complex::Complex<f16>, f32>(__h),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_loadu_ph(r#in.0.as_mut_ptr() as *const f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_add %.2f\n".as_ptr(),
// CHECK-NEXT:             (core::arch::x86_64::_mm512_reduce_add_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_max %.2f\n".as_ptr(),
// CHECK-NEXT:             (core::arch::x86_64::_mm512_reduce_max_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce_min %.2f\n".as_ptr(),
// CHECK-NEXT:             (core::arch::x86_64::_mm512_reduce_min_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut out: __SlateAlign16<[f16; 32]> = __SlateAlign16([0 as f16; 32]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_blend_ph(
// CHECK-NEXT:                         mask as u32,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_ph(-1i32 as f16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_fmadd_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u32,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_ph(2i32 as f16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 16>, core::arch::x86_64::__m256h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256h, core::simd::Simd<f16, 16>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_cvtepi32_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi32(seed * 7),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtdq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask3_fmsub_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_ph(1i32 as f16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_maskz_fmaddsub_ph(
// CHECK-NEXT:                         mask as u32,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_fmadd_round_ph::<{ (0x03i32 | 0x08i32)
// CHECK-NEXT:                         as i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"fmadd_round %.2f\n".as_ptr(), (out.0[3] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let half: core::simd::Simd<f16, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256h, core::simd::Simd<f16, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castph512_ph256(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let quarter: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_castph512_ph128(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce256 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (core::arch::x86_64::_mm256_reduce_mul_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 16>, core::arch::x86_64::__m256h>(
// CHECK-NEXT:                     half,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:             (core::arch::x86_64::_mm256_reduce_min_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 16>, core::arch::x86_64::__m256h>(
// CHECK-NEXT:                     half,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"reduce128 %.2f %.2f\n".as_ptr(),
// CHECK-NEXT:             (core::arch::x86_64::_mm_reduce_add_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                     quarter,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:             (core::arch::x86_64::_mm_reduce_max_ph(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                     quarter,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f32) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_add_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_fmadd_sh(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask3_fmsub_sh(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"fmsub_sh %.2f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_sqrt_round_sh::<{ 0x04i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"sqrt_sh %.3f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_load_sh(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         r#in.0.as_mut_ptr().add(5) as *const f16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm_mask_store_sh(
// CHECK-NEXT:             out.0.as_mut_ptr().add(7),
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 quarter,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"store_sh %.2f\n".as_ptr(), (out.0[7] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 16>, core::arch::x86_64::__m256h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256h, core::simd::Simd<f16, 16>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_maskz_cvtepu32_ph(
// CHECK-NEXT:                         mask as u16,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi32(seed * 70001),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_cvtepi16_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi16((-seed * 2049) as i16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtw2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_cvtepu16_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi16((seed * 4097) as i16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtuw2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_cvtepi64_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi64(
// CHECK-NEXT:                                     (-seed as i64) * 65537,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtqq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_cvtepu64_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm512_set1_epi64((seed as i64) * 3),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"cvtuqq2ph %.1f\n".as_ptr(), (out.0[0] as f32) as f64)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512h, core::simd::Simd<f16, 32>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_fcmadd_pch(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u16,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                             v,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask_fmadd_sch(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_mask3_fcmadd_sch(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             quarter,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                                 core::arch::x86_64::_mm_set1_ph(5i32 as f16),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         mask as u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 32>, core::arch::x86_64::__m512h>(
// CHECK-NEXT:                 _mm512_set1_pch(
// CHECK-NEXT:                     {
// CHECK-NEXT:                         let [[T_0:__t[0-9]+]] = ((1.5f64 as f16) as f32)
// CHECK-NEXT:                             + ((-2i32 as f16) as f32)
// CHECK-NEXT:                                 * num_complex::Complex {
// CHECK-NEXT:                                     re: 0f16 as f32,
// CHECK-NEXT:                                     im: 1f16 as f32,
// CHECK-NEXT:                                 };
// CHECK-NEXT:                         num_complex::Complex {
// CHECK-NEXT:                             re: [[T_0]].re as f16,
// CHECK-NEXT:                             im: [[T_0]].im as f16,
// CHECK-NEXT:                         }
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ),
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
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_fmadd_pch(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_ph(1i32 as f16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_ph(2i32 as f16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_ph(3i32 as f16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ph(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 c,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
