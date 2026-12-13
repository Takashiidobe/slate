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
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_load_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_ps(-2.0f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u16,
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fsrc.0) as *const ()) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut fo: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_ps(
// CHECK-NEXT:             fo.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                 f,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("load_ps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.2f".as_ptr(), fo.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_mask_store_pd(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(dst.0) as *mut ()) as *mut f64,
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_set1_pd(3.5f64),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_maskz_load_epi32(
// CHECK-NEXT:                 !mask as u16,
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(isrc.0) as *const ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut io: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_si512(
// CHECK-NEXT:             io.0.as_mut_ptr() as *mut core::arch::x86_64::__m512i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 v,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("load_epi32");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         print!(" {}", io.0[i as usize]);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_mask_store_epi64(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(qdst.0) as *mut ()) as *mut i64,
// CHECK-NEXT:             (mask >> 3i32) as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_set1_epi64(77i64),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_mask_store_epi32(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(idst.0) as *mut ()) as *mut i32,
// CHECK-NEXT:             mask as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_set1_epi32(55i32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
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
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_load_ss(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_set1_ps(6.0f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(one) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_mask_store_sd(
// CHECK-NEXT:             core::ptr::addr_of_mut!(dout),
// CHECK-NEXT:             (mask >> 1i32) as u8,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_set1_pd(8.0f64),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %.1f %.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm_cvtss_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     s,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::x86_64::_mm_cvtss_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm_shuffle_ps::<{ 1i32 }>(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                                 s,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                                 s,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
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
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_stream_ss(
// CHECK-NEXT:             core::ptr::addr_of_mut!(f),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_set1_ps(2.5f32),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_stream_sd(
// CHECK-NEXT:             core::ptr::addr_of_mut!(d),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_set1_pd(4.5f64),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
