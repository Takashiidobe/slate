#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("clflushopt"), noinline)) static int flush_line(char *line) {
  line[0] = 7;
  _mm_clflushopt(line);
  _mm_sfence();
  return line[0];
}

__attribute__((target("avxvnni"), noinline)) static int vnni_dot(void) {
  __m256i acc = _mm256_set1_epi32(1);
  __m256i a   = _mm256_set1_epi8(2);
  __m256i b   = _mm256_set1_epi8(3);
  return _mm256_extract_epi32(_mm256_dpbusd_avx_epi32(acc, a, b), 0);
}

__attribute__((target("avxifma"), noinline)) static long long ifma_low(void) {
  __m256i z = _mm256_set1_epi64x(5);
  __m256i x = _mm256_set1_epi64x(6);
  __m256i y = _mm256_set1_epi64x(7);
  return _mm256_extract_epi64(_mm256_madd52lo_avx_epu64(z, x, y), 0);
}

__attribute__((target("xop"), noinline)) static int xop_hadd(void) {
  __m128i v = _mm_set1_epi32(0x01020304);
  return _mm_cvtsi128_si32(_mm_haddd_epi16(v));
}

__attribute__((target("avx512fp16,avx512vl"), noinline)) static float fp16_add(void) {
  __m128h a = _mm_set1_ph((_Float16)1.5f);
  __m128h b = _mm_set1_ph((_Float16)2.25f);
  return (float)_mm_cvtsh_h(_mm_add_ph(a, b));
}

int main(void) {
  static char line[64] __attribute__((aligned(64)));
  printf("clflushopt %d\n", flush_line(line));
  printf("avxvnni %d\n", __builtin_cpu_supports("avxvnni") ? vnni_dot() : 25);
  printf("avxifma %lld\n", __builtin_cpu_supports("avxifma") ? ifma_low() : 47);
  printf("xop %08x\n", __builtin_cpu_supports("xop") ? xop_hadd() : 0x00000406);
  printf("avx512fp16 %.2f\n", __builtin_cpu_supports("avx512fp16") ? fp16_add() : 3.75f);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(f16)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(clflushopt_target_feature)]
// CHECK-NEXT: #![feature(stdarch_x86_avx512_f16)]
// CHECK-NEXT: #![feature(xop_target_feature)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.xop.vphaddwd"]
// CHECK-NEXT:     fn __slate_intrinsic_17a2c86fb5bb4b47(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.clflushopt"]
// CHECK-NEXT:     fn __slate_intrinsic_361ceedecae35ce9([[ARG_0]]: *const ());
// CHECK-NEXT:     #[link_name = "llvm.x86.sse.sfence"]
// CHECK-NEXT:     fn __slate_intrinsic_b2ae1adafd1df521();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(64))]
// CHECK-NEXT: struct __SlateAlign64<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign64<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "clflushopt")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_clflushopt(__m: *const ()) {
// CHECK-NEXT:     unsafe { __slate_intrinsic_361ceedecae35ce9(__m) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_haddd_epi16(__A: core::simd::Simd<i64, 2>) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_17a2c86fb5bb4b47(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "clflushopt")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn flush_line(line__0: *mut i8) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *line__0.add(0) = 7;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { _mm_clflushopt(line__0 as *const ()) };
// CHECK-NEXT:     unsafe { __slate_intrinsic_b2ae1adafd1df521() };
// CHECK-NEXT:     unsafe { *line__0.add(0) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avxvnni")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn vnni_dot() -> i32 {
// CHECK-NEXT:     let acc: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi32(1i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let a: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi8(2i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi8(3i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_extract_epi32::<{ 0i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_dpbusd_avx_epi32(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             acc,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avxifma")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn ifma_low() -> i64 {
// CHECK-NEXT:     let z: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi64x(5i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let x: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi64x(6i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let y: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi64x(7i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_extract_epi64::<{ 0i32 }>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_madd52lo_avx_epu64(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             z,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             x,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             y,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xop")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn xop_hadd() -> i32 {
// CHECK-NEXT:     let v: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set1_epi32(0x01020304i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_cvtsi128_si32(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 _mm_haddd_epi16(v),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512fp16,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn fp16_add() -> f32 {
// CHECK-NEXT:     let a: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set1_ph(1.5f32 as f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: core::simd::Simd<f16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm_set1_ph(2.25f32 as f16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_cvtsh_h(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128h, core::simd::Simd<f16, 8>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm_add_ph(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             a,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f16, 8>, core::arch::x86_64::__m128h>(
// CHECK-NEXT:                             b,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ) as f32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "clflushopt {}",
// CHECK-NEXT:         unsafe { flush_line(core::ptr::addr_of_mut!(line.0) as *mut i8) }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "avxvnni {}",
// CHECK-NEXT:         if std::arch::is_x86_feature_detected!("avxvnni") {
// CHECK-NEXT:             unsafe { vnni_dot() }
// CHECK-NEXT:         } else {
// CHECK-NEXT:             25i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"avxifma %lld\n".as_ptr(),
// CHECK-NEXT:             if std::arch::is_x86_feature_detected!("avxifma") {
// CHECK-NEXT:                 ifma_low()
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 47i64
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"xop %08x\n".as_ptr(),
// CHECK-NEXT:             if std::arch::is_x86_feature_detected!("xop") {
// CHECK-NEXT:                 xop_hadd()
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 0x00000406i32
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"avx512fp16 %.2f\n".as_ptr(),
// CHECK-NEXT:             (if std::arch::is_x86_feature_detected!("avx512fp16") {
// CHECK-NEXT:                 fp16_add()
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 3.75f32
// CHECK-NEXT:             }) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut line: __SlateAlign64<[i8; 64]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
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
