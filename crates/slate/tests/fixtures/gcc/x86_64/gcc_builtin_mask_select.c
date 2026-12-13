#include <immintrin.h>
#include <stdio.h>
#include <string.h>

static void show_d(const char *name, const void *v, int n) {
  double d[8];
  memcpy(d, v, (size_t)n * sizeof(double));
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %g", d[i]);
  printf("\n");
}

static void show_i(const char *name, const void *v, int n) {
  int w[16];
  memcpy(w, v, (size_t)n * sizeof(int));
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %d", w[i]);
  printf("\n");
}

static void show_h(const char *name, const void *v, int n) {
  short h[32];
  memcpy(h, v, (size_t)n * sizeof(short));
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %d", h[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512vl,avx512bw"), noinline)) static void masked(unsigned mask, int seed) {
  __m512d a = _mm512_setr_pd(1, 2, 3, 4, 5, 6, 7, seed);
  __m512d b = _mm512_set1_pd(0.5 * seed);
  __m512d src = _mm512_set1_pd(-1);
  __m512d r = _mm512_mask_add_pd(src, (__mmask8)mask, a, b);
  show_d("mask_add_pd", &r, 8);
  r = _mm512_mask_add_round_pd(src, (__mmask8)~mask, a, b, _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC);
  show_d("mask_add_round_pd", &r, 8);
  __m512 s = _mm512_mask_mul_ps(_mm512_set1_ps(-2), (__mmask16)mask, _mm512_set1_ps(2.25f * seed),
                                _mm512_set1_ps(4));
  show_i("mask_mul_ps_bits", &s, 16);
  __m256d m = _mm256_mask_max_pd(_mm256_set1_pd(9), (__mmask8)mask, _mm256_setr_pd(1, -2, 3, -4),
                                 _mm256_set1_pd(seed - 1.0));
  show_d("mask_max_pd", &m, 4);
  __m128i x = _mm_setr_epi32(1, -2, 3, seed);
  __m128i sl = _mm_mask_slli_epi32(_mm_set1_epi32(77), (__mmask8)mask, x, 3);
  show_i("mask_slli_epi32", &sl, 4);
  __m512i h = _mm512_set1_epi16((short)(-1000 * seed));
  __m512i sr = _mm512_mask_srai_epi16(_mm512_set1_epi16(5), mask * 0x10001u, h, 4);
  show_h("mask_srai_epi16", &sr, 32);
  __m256d f = _mm256_maskz_fmaddsub_pd((__mmask8)mask, _mm256_set1_pd(2), _mm256_set1_pd(3),
                                       _mm256_setr_pd(1, 2, 3, seed));
  show_d("maskz_fmaddsub_pd", &f, 4);
  f = _mm256_mask3_fmaddsub_pd(_mm256_set1_pd(2), _mm256_set1_pd(3), _mm256_setr_pd(1, 2, 3, seed),
                               (__mmask8)~mask);
  show_d("mask3_fmaddsub_pd", &f, 4);
  __m256i p = _mm256_mask_permutexvar_epi32(_mm256_set1_epi32(-9), (__mmask8)mask,
                                            _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0),
                                            _mm256_setr_epi32(10, 11, 12, 13, 14, 15, 16, seed));
  show_i("mask_permutexvar_epi32", &p, 8);
  __m512i q = _mm512_mask_shuffle_epi32(_mm512_set1_epi32(-3), (__mmask16)mask,
                                        _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, seed),
                                        _MM_PERM_ABCD);
  show_i("mask_shuffle_epi32", &q, 16);
  __m128i c = _mm256_mask_cvtpd_epi32(_mm_set1_epi32(-5), (__mmask8)mask, _mm256_setr_pd(1.5, -2.5, 3.7, seed));
  show_i("mask_cvtpd_epi32", &c, 4);
  __m512i rl = _mm512_mask_rol_epi32(_mm512_set1_epi32(1), (__mmask16)~mask, _mm512_set1_epi32(0x80000001 + seed), 5);
  show_i("mask_rol_epi32", &rl, 16);
  __m128i pk = _mm_mask_packs_epi32(_mm_set1_epi16(4), (__mmask8)mask, _mm_setr_epi32(70000, -70000, 5, seed),
                                    _mm_setr_epi32(-1, 32768, -32769, 0));
  show_h("mask_packs_epi32", &pk, 8);
}

int main(int argc, char **argv) {
  (void)argv;
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl") && __builtin_cpu_supports("avx512bw"))
    masked(0xa5u * (unsigned)argc, argc);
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
// CHECK-NEXT:     #[link_name = "llvm.x86.sse2.pslli.d"]
// CHECK-NEXT:     fn __slate_intrinsic_3be80d86e3f3f64f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.psrai.w.512"]
// CHECK-NEXT:     fn __slate_intrinsic_9cd9807444b0c706(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_1]]: i32,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 32>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn show_d(name: *const i8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut d: __SlateAlign16<[f64; 8]> = __SlateAlign16([0 as f64; 8]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             v as *const u8,
// CHECK-NEXT:             d.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (n as u64).wrapping_mul(core::mem::size_of::<f64>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), d.0[i as usize]) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_i(name: *const i8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut w: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             v as *const u8,
// CHECK-NEXT:             w.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (n as u64).wrapping_mul(core::mem::size_of::<i32>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         print!(" {}", w.0[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_h(name: *const i8, v: *const (), n: i32) {
// CHECK-NEXT:     let mut h: __SlateAlign16<[i16; 32]> = __SlateAlign16([0i16; 32]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             v as *const u8,
// CHECK-NEXT:             h.0.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (n as u64).wrapping_mul(core::mem::size_of::<i16>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         print!(" {}", h.0[i as usize] as i32);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512bw")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn masked(mask: u32, seed: i32) {
// CHECK-NEXT:     let a: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_pd(
// CHECK-NEXT:                 1i32 as f64,
// CHECK-NEXT:                 2i32 as f64,
// CHECK-NEXT:                 3i32 as f64,
// CHECK-NEXT:                 4i32 as f64,
// CHECK-NEXT:                 5i32 as f64,
// CHECK-NEXT:                 6i32 as f64,
// CHECK-NEXT:                 7i32 as f64,
// CHECK-NEXT:                 seed as f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_pd(0.5f64 * (seed as f64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let src: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_pd(-1i32 as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut r: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_add_pd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     src,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"mask_add_pd".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     r = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_add_round_pd::<{ (0x03i32 | 0x08i32)
// CHECK-NEXT:                 as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     src,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 !mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     a,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     b,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"mask_add_round_pd".as_ptr(), core::ptr::addr_of_mut!(r) as *const (), 8i32);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_ps(4i32 as f32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_ps(2.25f32 * (seed as f32)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut s: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_mul_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_ps(-2i32 as f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     [[V_1]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     [[V_0]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(c"mask_mul_ps_bits".as_ptr(), core::ptr::addr_of_mut!(s) as *const (), 16i32);
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_pd((seed as f64) - 1.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_pd(
// CHECK-NEXT:                 1i32 as f64,
// CHECK-NEXT:                 -2i32 as f64,
// CHECK-NEXT:                 3i32 as f64,
// CHECK-NEXT:                 -4i32 as f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut m: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_max_pd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_pd(9i32 as f64),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_3]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_2]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"mask_max_pd".as_ptr(), core::ptr::addr_of_mut!(m) as *const (), 4i32);
// CHECK-NEXT:     let x: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_epi32(1i32, -2i32, 3i32, seed),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut sl: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i32, 4>::from_bitmask(((mask as u8) as u8) as u64),
// CHECK-NEXT:                 __slate_intrinsic_3be80d86e3f3f64f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                         x,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     (3i32 as u32) as i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi32(77i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(c"mask_slli_epi32".as_ptr(), core::ptr::addr_of_mut!(sl) as *const (), 4i32);
// CHECK-NEXT:     let h: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi16((-1000 * seed) as i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut sr: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i16, 32>::from_bitmask(
// CHECK-NEXT:                     ((mask.wrapping_mul(0x10001) as u32) as u32) as u64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __slate_intrinsic_9cd9807444b0c706(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                         h,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     (4i32 as u32) as i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_epi16(5i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_h(c"mask_srai_epi16".as_ptr(), core::ptr::addr_of_mut!(sr) as *const (), 32i32);
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_pd(
// CHECK-NEXT:                 1i32 as f64,
// CHECK-NEXT:                 2i32 as f64,
// CHECK-NEXT:                 3i32 as f64,
// CHECK-NEXT:                 seed as f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_pd(3i32 as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut f: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_fmaddsub_pd(
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_pd(2i32 as f64),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_5]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_4]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"maskz_fmaddsub_pd".as_ptr(), core::ptr::addr_of_mut!(f) as *const (), 4i32);
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_pd(
// CHECK-NEXT:                 1i32 as f64,
// CHECK-NEXT:                 2i32 as f64,
// CHECK-NEXT:                 3i32 as f64,
// CHECK-NEXT:                 seed as f64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_7:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_pd(3i32 as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     f = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask3_fmaddsub_pd(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_pd(2i32 as f64),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_7]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_6]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 !mask as u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_d(c"mask3_fmaddsub_pd".as_ptr(), core::ptr::addr_of_mut!(f) as *const (), 4i32);
// CHECK-NEXT:     let [[V_8:__v[0-9]+]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_epi32(
// CHECK-NEXT:                 10i32,
// CHECK-NEXT:                 11i32,
// CHECK-NEXT:                 12i32,
// CHECK-NEXT:                 13i32,
// CHECK-NEXT:                 14i32,
// CHECK-NEXT:                 15i32,
// CHECK-NEXT:                 16i32,
// CHECK-NEXT:                 seed,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_9:__v[0-9]+]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_epi32(
// CHECK-NEXT:                 7i32, 6i32, 5i32, 4i32, 3i32, 2i32, 1i32, 0i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut p: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_permutexvar_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_epi32(-9i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     [[V_9]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     [[V_8]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(
// CHECK-NEXT:         c"mask_permutexvar_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(p) as *const (),
// CHECK-NEXT:         8i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut q: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::simd::Select::select(
// CHECK-NEXT:                 core::simd::Mask::<i32, 16>::from_bitmask(((mask as u16) as u16) as u64),
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                             core::arch::x86_64::_mm512_setr_epi32(
// CHECK-NEXT:                                 0i32,
// CHECK-NEXT:                                 1i32,
// CHECK-NEXT:                                 2i32,
// CHECK-NEXT:                                 3i32,
// CHECK-NEXT:                                 4i32,
// CHECK-NEXT:                                 5i32,
// CHECK-NEXT:                                 6i32,
// CHECK-NEXT:                                 7i32,
// CHECK-NEXT:                                 8i32,
// CHECK-NEXT:                                 9i32,
// CHECK-NEXT:                                 10i32,
// CHECK-NEXT:                                 11i32,
// CHECK-NEXT:                                 12i32,
// CHECK-NEXT:                                 13i32,
// CHECK-NEXT:                                 14i32,
// CHECK-NEXT:                                 seed,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12]
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_epi32(-3i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(
// CHECK-NEXT:         c"mask_shuffle_epi32".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(q) as *const (),
// CHECK-NEXT:         16i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_10:__v[0-9]+]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_pd(1.5f64, -2.5f64, 3.7f64, seed as f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut c: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_cvtpd_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi32(-5i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     [[V_10]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(c"mask_cvtpd_epi32".as_ptr(), core::ptr::addr_of_mut!(c) as *const (), 4i32);
// CHECK-NEXT:     let [[V_11:__v[0-9]+]]: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi32(
// CHECK-NEXT:                 0x80000001u32.wrapping_add(seed as u32) as i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut rl: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_rol_epi32::<{ 5i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_epi32(1i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 !mask as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     [[V_11]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_i(c"mask_rol_epi32".as_ptr(), core::ptr::addr_of_mut!(rl) as *const (), 16i32);
// CHECK-NEXT:     let [[V_12:__v[0-9]+]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_epi32(-1i32, 32768i32, -32769i32, 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_13:__v[0-9]+]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_setr_epi32(70000i32, -70000i32, 5i32, seed),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut pk: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_packs_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_epi16(4i16),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     [[V_13]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     [[V_12]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_h(c"mask_packs_epi32".as_ptr(), core::ptr::addr_of_mut!(pk) as *const (), 8i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512bw") {
// CHECK-NEXT:         unsafe { masked(0xa5u32.wrapping_mul(argc as u32), argc) };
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
