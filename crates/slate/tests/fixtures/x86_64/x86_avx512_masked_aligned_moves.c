#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512vl"), noinline)) static void aligned_moves(unsigned mask) {
  static float     fsrc[16] __attribute__((aligned(64)));
  static double    dst[8] __attribute__((aligned(64)));
  static int       isrc[16] __attribute__((aligned(64)));
  static long long qdst[8] __attribute__((aligned(64)));
  static int       idst[8] __attribute__((aligned(32)));
  for (int i = 0; i < 16; i++) {
    fsrc[i] = (float)i * 1.25f;
    isrc[i] = 100 + i;
  }
  for (int i = 0; i < 8; i++) {
    dst[i]  = -1.0;
    qdst[i] = -1;
    idst[i] = -1;
  }

  __m512 f = _mm512_mask_load_ps(_mm512_set1_ps(-2.0f), (__mmask16)mask, fsrc);
  float  fo[16];
  _mm512_storeu_ps(fo, f);
  printf("load_ps");
  for (int i = 0; i < 16; i++)
    printf(" %.2f", fo[i]);
  printf("\n");

  _mm512_mask_store_pd(dst, (__mmask8)mask, _mm512_set1_pd(3.5));
  printf("store_pd");
  for (int i = 0; i < 8; i++)
    printf(" %.1f", dst[i]);
  printf("\n");

  __m512i v = _mm512_maskz_load_epi32((__mmask16)~mask, isrc);
  int     io[16];
  _mm512_storeu_si512(io, v);
  printf("load_epi32");
  for (int i = 0; i < 16; i++)
    printf(" %d", io[i]);
  printf("\n");

  _mm512_mask_store_epi64(qdst, (__mmask8)(mask >> 3), _mm512_set1_epi64(77));
  _mm256_mask_store_epi32(idst, (__mmask8)mask, _mm256_set1_epi32(55));
  printf("store_epi");
  for (int i = 0; i < 8; i++)
    printf(" %lld/%d", qdst[i], idst[i]);
  printf("\n");

  float  one   = 9.0f;
  double dout  = -4.0;
  __m128 s     = _mm_mask_load_ss(_mm_set1_ps(6.0f), (__mmask8)mask, &one);
  _mm_mask_store_sd(&dout, (__mmask8)(mask >> 1), _mm_set1_pd(8.0));
  printf("scalar %.1f %.1f %.1f\n", _mm_cvtss_f32(s), _mm_cvtss_f32(_mm_shuffle_ps(s, s, 1)), dout);
}

__attribute__((target("sse4a"), noinline)) static void stream_scalars(void) {
  float  f = 0.0f;
  double d = 0.0;
  _mm_stream_ss(&f, _mm_set1_ps(2.5f));
  _mm_stream_sd(&d, _mm_set1_pd(4.5));
  _mm_sfence();
  printf("movnts %.1f %.1f\n", f, d);
}

int main(int argc, char **argv) {
  (void)argv;
  aligned_moves(0x5a3cu * (unsigned)argc);
  if (__builtin_cpu_supports("sse4a"))
    stream_scalars();
  else
    printf("movnts 2.5 4.5\n");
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
// CHECK-NEXT:     #[link_name = "llvm.x86.sse.sfence"]
// CHECK-NEXT:     fn __slate_intrinsic_b2ae1adafd1df521();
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
// CHECK-NEXT: struct __storeu_ps {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: struct __SlateAlign32<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign32<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(64))]
// CHECK-NEXT: struct __SlateAlign64<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign64<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_cvtss_f32(__a: core::simd::Simd<f32, 4>) -> f32 {
// CHECK-NEXT:     __a[0]
// CHECK-NEXT: }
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
// CHECK-NEXT: unsafe fn _mm256_set1_epi32(__i: i32) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { _mm256_set_epi32(__i, __i, __i, __i, __i, __i, __i, __i) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_setzero_si512() -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0i64, 0i64, 0i64, 0i64, 0i64, 0i64, 0i64, 0i64],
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
// CHECK-NEXT: unsafe fn _mm512_mask_load_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return core::simd::Simd::load_select_ptr(
// CHECK-NEXT:         (__P as *const core::simd::Simd<f32, 16>) as *const f32,
// CHECK-NEXT:         core::simd::Mask::<i32, 16>::from_bitmask((__U as u16) as u64),
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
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
// CHECK-NEXT: unsafe fn _mm512_storeu_ps(__P: *mut (), __A: core::simd::Simd<f32, 16>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__P as *mut __storeu_ps)).__v).write_unaligned(__A)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_store_pd(__P: *mut (), __U: u8, __A: core::simd::Simd<f64, 8>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __A,
// CHECK-NEXT:         (__P as *mut core::simd::Simd<f64, 8>) as *mut f64,
// CHECK-NEXT:         core::simd::Mask::<i64, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_load_epi32(__U: u16, __P: *const ()) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::simd::Simd::load_select_ptr(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i32, 16>) as *const i32,
// CHECK-NEXT:                 core::simd::Mask::<i32, 16>::from_bitmask((__U as u16) as u64),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_store_epi64(__P: *mut (), __U: u8, __A: core::simd::Simd<i64, 8>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __A,
// CHECK-NEXT:         (__P as *mut core::simd::Simd<i64, 8>) as *mut i64,
// CHECK-NEXT:         core::simd::Mask::<i64, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_store_sd(__W: *mut f64, __U: u8, __A: core::simd::Simd<f64, 2>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __A,
// CHECK-NEXT:         (__W as *mut core::simd::Simd<f64, 2>) as *mut f64,
// CHECK-NEXT:         core::simd::Mask::<i64, 2>::from_bitmask((((__U as i32) & 1) as u8) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_load_ss(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: *const f32,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let src: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::simd::simd_swizzle!(__W, _mm_setzero_ps(), [0, 4, 4, 4])
// CHECK-NEXT:     };
// CHECK-NEXT:     return core::simd::Simd::load_select_ptr(
// CHECK-NEXT:         (__A as *const core::simd::Simd<f32, 4>) as *const f32,
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask((((__U as i32) & 1) as u8) as u64),
// CHECK-NEXT:         src,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_store_epi32(__P: *mut (), __U: u8, __A: core::simd::Simd<i64, 4>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         (__P as *mut core::simd::Simd<i32, 8>) as *mut i32,
// CHECK-NEXT:         core::simd::Mask::<i32, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4a")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_stream_sd(__p: *mut (), __a: core::simd::Simd<f64, 2>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __a,
// CHECK-NEXT:         (__p as *mut f64) as *mut f64,
// CHECK-NEXT:         core::simd::Mask::<i64, 2>::from_bitmask(1u8 as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4a")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_stream_ss(__p: *mut (), __a: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     core::simd::Simd::store_select_ptr(
// CHECK-NEXT:         __a,
// CHECK-NEXT:         (__p as *mut f32) as *mut f32,
// CHECK-NEXT:         core::simd::Mask::<i32, 4>::from_bitmask(1u8 as u64),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn aligned_moves(mask: u32) {
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             fsrc.0[i as usize] = (i as f32) * 1.25f32;
// CHECK-NEXT:             isrc.0[i as usize] = 100 + i;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             dst.0[i as usize] = -1.0f64;
// CHECK-NEXT:             qdst.0[i as usize] = -1;
// CHECK-NEXT:             idst.0[i as usize] = -1;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     let f: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         _mm512_mask_load_ps(
// CHECK-NEXT:             _mm512_set1_ps(-2.0f32),
// CHECK-NEXT:             mask as u16,
// CHECK-NEXT:             core::ptr::addr_of_mut!(fsrc.0) as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut fo: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     unsafe { _mm512_storeu_ps(fo.0.as_mut_ptr() as *mut (), f) };
// CHECK-NEXT:     print!("load_ps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.2f".as_ptr(), fo.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_mask_store_pd(
// CHECK-NEXT:             core::ptr::addr_of_mut!(dst.0) as *mut (),
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             _mm512_set1_pd(3.5f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("store_pd");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.1f".as_ptr(), dst.0[i as usize]) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let v: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         _mm512_maskz_load_epi32(
// CHECK-NEXT:             !mask as u16,
// CHECK-NEXT:             core::ptr::addr_of_mut!(isrc.0) as *const (),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut io: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     unsafe { _mm512_storeu_si512(io.0.as_mut_ptr() as *mut (), v) };
// CHECK-NEXT:     print!("load_epi32");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         print!(" {}", io.0[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_mask_store_epi64(
// CHECK-NEXT:             core::ptr::addr_of_mut!(qdst.0) as *mut (),
// CHECK-NEXT:             (mask >> 3i32) as u8,
// CHECK-NEXT:             _mm512_set1_epi64(77i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm256_mask_store_epi32(
// CHECK-NEXT:             core::ptr::addr_of_mut!(idst.0) as *mut (),
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             _mm256_set1_epi32(55i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("store_epi");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %lld/%d".as_ptr(),
// CHECK-NEXT:                 qdst.0[i as usize],
// CHECK-NEXT:                 idst.0[i as usize],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut one: f32 = 9.0f32;
// CHECK-NEXT:     let mut dout: f64 = -4.0f64;
// CHECK-NEXT:     let s: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         _mm_mask_load_ss(
// CHECK-NEXT:             _mm_set1_ps(6.0f32),
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(one) as *const f32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm_mask_store_sd(
// CHECK-NEXT:             core::ptr::addr_of_mut!(dout),
// CHECK-NEXT:             (mask >> 1i32) as u8,
// CHECK-NEXT:             _mm_set1_pd(8.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %.1f %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             _mm_cvtss_f32(s) as f64,
// CHECK-NEXT:             _mm_cvtss_f32(core::simd::simd_swizzle!(s, s, [1, 0, 4, 4])) as f64,
// CHECK-NEXT:             dout,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut fsrc: __SlateAlign64<[f32; 16]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut dst: __SlateAlign64<[f64; 8]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut isrc: __SlateAlign64<[i32; 16]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut qdst: __SlateAlign64<[i64; 8]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut idst: __SlateAlign32<[i32; 8]> = __SlateAlign32(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4a")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn stream_scalars() {
// CHECK-NEXT:     let mut f: f32 = 0.0f32;
// CHECK-NEXT:     let mut d: f64 = 0.0f64;
// CHECK-NEXT:     unsafe { _mm_stream_ss(core::ptr::addr_of_mut!(f) as *mut (), _mm_set1_ps(2.5f32)) };
// CHECK-NEXT:     unsafe { _mm_stream_sd(core::ptr::addr_of_mut!(d) as *mut (), _mm_set1_pd(4.5f64)) };
// CHECK-NEXT:     unsafe { __slate_intrinsic_b2ae1adafd1df521() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"movnts %.1f %.1f\n".as_ptr(), f as f64, d) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     unsafe { aligned_moves(0x5a3cu32.wrapping_mul(argc as u32)) };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("sse4a") {
// CHECK-NEXT:         unsafe { stream_scalars() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("movnts 2.5 4.5");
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
