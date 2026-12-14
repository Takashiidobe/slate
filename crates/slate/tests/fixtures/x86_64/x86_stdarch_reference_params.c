#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx"), noinline)) static void broadcasts(const float *f, const double *d,
                                                                const __m128 *v, const __m128d *w) {
  float  r[8];
  double s[4];
  _mm_storeu_ps(r, _mm_broadcast_ss(f));
  printf("broadcast_ss128 %g %g\n", r[0], r[3]);
  _mm256_storeu_ps(r, _mm256_broadcast_ss(f + 1));
  printf("broadcast_ss %g %g\n", r[0], r[7]);
  _mm256_storeu_pd(s, _mm256_broadcast_sd(d));
  printf("broadcast_sd %g %g\n", s[0], s[3]);
  _mm256_storeu_ps(r, _mm256_broadcast_ps(v));
  printf("broadcast_ps %g %g %g %g\n", r[0], r[3], r[4], r[7]);
  _mm256_storeu_pd(s, _mm256_broadcast_pd(w));
  printf("broadcast_pd %g %g %g %g\n", s[0], s[1], s[2], s[3]);
}

__attribute__((target("bmi2"), noinline)) static void wide_multiply(unsigned a, unsigned long long b) {
  unsigned           hi32;
  unsigned long long hi64;
  unsigned           lo32 = _mulx_u32(a, 0xfffffff0u, &hi32);
  unsigned long long lo64 = _mulx_u64(b, 0xfedcba9876543210ull, &hi64);
  printf("mulx32 %08x %08x\n", lo32, hi32);
  printf("mulx64 %016llx %016llx\n", lo64, hi64);
}

__attribute__((target("avx512f,avx512vl"), noinline)) static void avx512(int seed) {
  float  r[16];
  double s[8];
  __m512 x = _mm512_setr_ps(0.75f, -3.0f, 10.0f, 1e-3f, -0.0f, 6.5f, 100.0f, -1e6f, 2.0f, 3.0f,
                            0.1f, -0.1f, 7.0f, 9.0f, 1e20f, (float)seed);
  _mm512_storeu_ps(r, _mm512_getmant_ps(x, _MM_MANT_NORM_1_2, _MM_MANT_SIGN_src));
  printf("getmant_ps %g %g %g %g %g\n", r[0], r[1], r[3], r[7], r[15]);
  _mm512_storeu_ps(r, _mm512_mask_getmant_ps(x, 0x00ff, x, _MM_MANT_NORM_p5_1, _MM_MANT_SIGN_zero));
  printf("mask_getmant_ps %g %g %g %g\n", r[1], r[6], r[8], r[11]);
  __m512d y = _mm512_setr_pd(12.0, -0.3, 1e300, 5e-310, 3.0, -8.0, 0.5, (double)seed);
  _mm512_storeu_pd(s, _mm512_getmant_round_pd(y, _MM_MANT_NORM_p75_1p5, _MM_MANT_SIGN_nan,
                                              _MM_FROUND_NO_EXC));
  printf("getmant_round_pd %g %g %g %g %g\n", s[0], s[1], s[2], s[3], s[5]);
  __m256i u = _mm256_setr_epi32(0, 1, -1, 0x7fffffff, (int)0x80000000, 123456789, -2, seed);
  _mm256_storeu_ps(r, _mm256_cvtepu32_ps(u));
  printf("cvtepu32_ps %g %g %g %g %g\n", r[1], r[2], r[3], r[4], r[6]);
  _mm_storeu_ps(r, _mm_maskz_cvtepu32_ps(0x5, _mm256_castsi256_si128(u)));
  printf("maskz_cvtepu32_ps %g %g %g %g\n", r[0], r[1], r[2], r[3]);
}

int main(int argc, char **argv) {
  (void)argv;
  float  f[2] = {1.5f * argc, -2.25f};
  double d    = 3.125 * argc;
  __m128  v   = _mm_setr_ps(1.0f, 2.0f, 3.0f, 4.0f * argc);
  __m128d w   = _mm_setr_pd(-5.0, 6.0 * argc);
  if (__builtin_cpu_supports("avx"))
    broadcasts(f, &d, &v, &w);
  if (__builtin_cpu_supports("bmi2"))
    wide_multiply(0x89abcdefu * (unsigned)argc, 0x123456789abcdef0ull * (unsigned)argc);
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl"))
    avx512(argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(stdarch_x86_avx512_vl_u32_to_f32_conversions)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_NORM_1_2: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_NORM_p5_1: u32 = 2;
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_NORM_p75_1p5: u32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_SIGN_src: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_SIGN_zero: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const _MM_MANT_SIGN_nan: u32 = 2;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn broadcasts(
// CHECK-NEXT:     f: &[f32],
// CHECK-NEXT:     d: &f64,
// CHECK-NEXT:     v: &[core::simd::Simd<f32, 4>],
// CHECK-NEXT:     w: &[core::simd::Simd<f64, 2>],
// CHECK-NEXT: ) {
// CHECK-NEXT:     let mut r: __SlateAlign16<[f32; 8]> = __SlateAlign16([0 as f32; 8]);
// CHECK-NEXT:     let mut s: __SlateAlign16<[f64; 4]> = __SlateAlign16([0 as f64; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm_broadcast_ss(&(*(f.as_ptr() as *const f32))),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"broadcast_ss128 %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_broadcast_ss(
// CHECK-NEXT:                 &(*(f.as_ptr().add(1) as *const f32)),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"broadcast_ss %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[7] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_pd(
// CHECK-NEXT:             s.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_broadcast_sd(
// CHECK-NEXT:                 &(*((d as *const f64) as *const f64)),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"broadcast_sd %g %g\n".as_ptr(), s.0[0], s.0[3]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_broadcast_ps(
// CHECK-NEXT:                 &(*(v.as_ptr() as *const core::arch::x86_64::__m128)),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"broadcast_ps %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[3] as f64,
// CHECK-NEXT:             r.0[4] as f64,
// CHECK-NEXT:             r.0[7] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_pd(
// CHECK-NEXT:             s.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_broadcast_pd(
// CHECK-NEXT:                 &(*(w.as_ptr() as *const core::arch::x86_64::__m128d)),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"broadcast_pd %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             s.0[0],
// CHECK-NEXT:             s.0[1],
// CHECK-NEXT:             s.0[2],
// CHECK-NEXT:             s.0[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn wide_multiply(a: u32, b: u64) {
// CHECK-NEXT:     let mut hi32: u32 = 0;
// CHECK-NEXT:     let mut hi64: u64 = 0;
// CHECK-NEXT:     let lo32: u32 = unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mulx_u32(
// CHECK-NEXT:             a,
// CHECK-NEXT:             0xfffffff0u32,
// CHECK-NEXT:             &mut (*(core::ptr::addr_of_mut!(hi32) as *mut u32)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let lo64: u64 = unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mulx_u64(
// CHECK-NEXT:             b,
// CHECK-NEXT:             0xfedcba9876543210u64,
// CHECK-NEXT:             &mut (*(core::ptr::addr_of_mut!(hi64) as *mut u64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"mulx32 %08x %08x\n".as_ptr(), lo32, hi32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"mulx64 %016llx %016llx\n".as_ptr(), lo64, hi64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn avx512(seed: i32) {
// CHECK-NEXT:     let mut r: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     let mut s: __SlateAlign16<[f64; 8]> = __SlateAlign16([0 as f64; 8]);
// CHECK-NEXT:     let x: core::arch::x86_64::__m512 = unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_setr_ps(
// CHECK-NEXT:             0.75f32,
// CHECK-NEXT:             -3.0f32,
// CHECK-NEXT:             10.0f32,
// CHECK-NEXT:             1e-3f32,
// CHECK-NEXT:             -0.0f32,
// CHECK-NEXT:             6.5f32,
// CHECK-NEXT:             100.0f32,
// CHECK-NEXT:             -1e6f32,
// CHECK-NEXT:             2.0f32,
// CHECK-NEXT:             3.0f32,
// CHECK-NEXT:             0.1f32,
// CHECK-NEXT:             -0.1f32,
// CHECK-NEXT:             7.0f32,
// CHECK-NEXT:             9.0f32,
// CHECK-NEXT:             1e20f32,
// CHECK-NEXT:             seed as f32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_getmant_ps::<{ (_MM_MANT_NORM_1_2 as i32)
// CHECK-NEXT:                 as i32 }, { (_MM_MANT_SIGN_src as i32) as i32 }>(x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"getmant_ps %g %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:             r.0[3] as f64,
// CHECK-NEXT:             r.0[7] as f64,
// CHECK-NEXT:             r.0[15] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_getmant_ps::<{ (_MM_MANT_NORM_p5_1 as i32)
// CHECK-NEXT:                 as i32 }, { (_MM_MANT_SIGN_zero as i32) as i32 }>(x, 0x00ffu16, x),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"mask_getmant_ps %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:             r.0[6] as f64,
// CHECK-NEXT:             r.0[8] as f64,
// CHECK-NEXT:             r.0[11] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let y: core::arch::x86_64::__m512d = unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_setr_pd(
// CHECK-NEXT:             12.0f64,
// CHECK-NEXT:             -0.3f64,
// CHECK-NEXT:             1e300f64,
// CHECK-NEXT:             5e-310f64,
// CHECK-NEXT:             3.0f64,
// CHECK-NEXT:             -8.0f64,
// CHECK-NEXT:             0.5f64,
// CHECK-NEXT:             seed as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_pd(
// CHECK-NEXT:             s.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_getmant_round_pd::<{ (_MM_MANT_NORM_p75_1p5
// CHECK-NEXT:                 as i32) as i32 }, { (_MM_MANT_SIGN_nan as i32) as i32 }, { 0x08i32 }>(y),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"getmant_round_pd %g %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             s.0[0],
// CHECK-NEXT:             s.0[1],
// CHECK-NEXT:             s.0[2],
// CHECK-NEXT:             s.0[3],
// CHECK-NEXT:             s.0[5],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let u: core::arch::x86_64::__m256i = unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_setr_epi32(
// CHECK-NEXT:             0i32,
// CHECK-NEXT:             1i32,
// CHECK-NEXT:             -1i32,
// CHECK-NEXT:             0x7fffffffi32,
// CHECK-NEXT:             0x80000000u32 as i32,
// CHECK-NEXT:             123456789i32,
// CHECK-NEXT:             -2i32,
// CHECK-NEXT:             seed,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm256_cvtepu32_ps(u),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cvtepu32_ps %g %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:             r.0[2] as f64,
// CHECK-NEXT:             r.0[3] as f64,
// CHECK-NEXT:             r.0[4] as f64,
// CHECK-NEXT:             r.0[6] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ps(
// CHECK-NEXT:             r.0.as_mut_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm_maskz_cvtepu32_ps(
// CHECK-NEXT:                 0x5u8,
// CHECK-NEXT:                 core::arch::x86_64::_mm256_castsi256_si128(u),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maskz_cvtepu32_ps %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             r.0[0] as f64,
// CHECK-NEXT:             r.0[1] as f64,
// CHECK-NEXT:             r.0[2] as f64,
// CHECK-NEXT:             r.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let f: [f32; 2] = [1.5f32 * (argc as f32), -2.25f32];
// CHECK-NEXT:     let d: f64 = 3.125f64 * (argc as f64);
// CHECK-NEXT:     let v: core::simd::Simd<f32, 4> = <core::simd::Simd<f32, 4>>::from(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_ps(
// CHECK-NEXT:                 1.0f32,
// CHECK-NEXT:                 2.0f32,
// CHECK-NEXT:                 3.0f32,
// CHECK-NEXT:                 4.0f32 * (argc as f32),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let w: core::simd::Simd<f64, 2> = <core::simd::Simd<f64, 2>>::from(
// CHECK-NEXT:         unsafe { core::arch::x86_64::_mm_setr_pd(-5.0f64, 6.0f64 * (argc as f64)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx") {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             broadcasts(
// CHECK-NEXT:                 f.as_slice(),
// CHECK-NEXT:                 &d,
// CHECK-NEXT:                 core::slice::from_ref(&v),
// CHECK-NEXT:                 core::slice::from_ref(&w),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("bmi2") {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             wide_multiply(
// CHECK-NEXT:                 0x89abcdefu32.wrapping_mul(argc as u32),
// CHECK-NEXT:                 0x123456789abcdef0u64.wrapping_mul((argc as u32) as u64),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         unsafe { avx512(argc) };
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
