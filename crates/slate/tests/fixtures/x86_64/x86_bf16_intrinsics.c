#include <immintrin.h>
#include <stdio.h>

__bf16 global_half = 1.5;

__attribute__((noinline)) static __bf16 scale(__bf16 x) { return (__bf16)((float)x * 2.0f); }

__attribute__((target("avx512bf16,avx512vl"), noinline)) static void bf16_conversions(float seed) {
  __bf16 h = _mm_cvtness_sbh(seed);
  printf("cvtness %.4f %.4f\n", _mm_cvtsbh_ss(h), (float)h);

  float in[16], out[16];
  for (int i = 0; i < 16; i++)
    in[i] = seed * (float)(i + 1);
  __m256bh packed = _mm512_cvtneps_pbh(_mm512_loadu_ps(in));
  _mm512_storeu_ps(out, _mm512_cvtpbh_ps(packed));
  printf("cvtneps");
  for (int i = 0; i < 16; i++)
    printf(" %.3f", out[i]);
  printf("\n");

  for (int i = 0; i < 16; i++)
    in[i] = (i & 1) ? seed * 1e-39f : -seed * (float)i;
  __m512 wide = _mm512_loadu_ps(in);
  __m256bh pass = _mm512_cvtneps_pbh(_mm512_set1_ps(-7.0f));
  _mm512_storeu_ps(out, _mm512_cvtpbh_ps(_mm512_mask_cvtneps_pbh(pass, 0x5a3c, wide)));
  printf("mask512");
  for (int i = 0; i < 16; i++)
    printf(" %g", out[i]);
  printf("\n");
  _mm256_storeu_ps(out, _mm256_cvtpbh_ps(_mm256_maskz_cvtneps_pbh(0xb7, _mm512_castps512_ps256(wide))));
  printf("maskz256");
  for (int i = 0; i < 8; i++)
    printf(" %g", out[i]);
  printf("\n");
  _mm256_storeu_ps(out, _mm256_cvtpbh_ps(_mm_mask_cvtneps_pbh(_mm256_castsi256_si128((__m256i)pass), 0x6, _mm512_castps512_ps128(wide))));
  printf("mask128");
  for (int i = 0; i < 8; i++)
    printf(" %g", out[i]);
  printf("\n");

  __m256bh lhs = _mm256_cvtne2ps_pbh(_mm256_set1_ps(seed), _mm256_set1_ps(seed));
  __m256bh rhs = _mm256_cvtne2ps_pbh(_mm256_set1_ps(1.0f), _mm256_set1_ps(2.0f));
  _mm256_storeu_ps(out, _mm256_dpbf16_ps(_mm256_set1_ps(1.0f), lhs, rhs));
  printf("dpbf16 %.3f\n", out[0]);
}

int main(int argc, char **argv) {
  (void)argv;
  printf("scalar %.2f\n", (float)scale(global_half));
  if (__builtin_cpu_supports("avx512bf16"))
    bf16_conversions(1.0f / 3.0f * (float)argc);
  else
    printf("cvtness 0.3340 0.3340\n");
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
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512bf16.dpbf16ps.256"]
// CHECK-NEXT:     fn __slate_intrinsic_4a8a77c255cf772a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512bf16.mask.cvtneps2bf16.128"]
// CHECK-NEXT:     fn __slate_intrinsic_52cd930595a0b132(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512bf16.cvtneps2bf16.256"]
// CHECK-NEXT:     fn __slate_intrinsic_802186aeca4b39c5(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512bf16.cvtneps2bf16.512"]
// CHECK-NEXT:     fn __slate_intrinsic_9437ce4051331e(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512bf16.cvtne2ps2bf16.256"]
// CHECK-NEXT:     fn __slate_intrinsic_b15a608964cb870c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 16>;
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
// CHECK-NEXT: struct __loadu_ps {
// CHECK-NEXT:     __v: core::simd::Simd<f32, 16>,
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
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_undefined_si128() -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f64, 2>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::simd::Simd::splat(0.0f64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_si128() -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i64, 0i64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_storeu_ps(__p: &mut [f32], __a: core::simd::Simd<f32, 8>) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(__p.as_mut_ptr() as *mut __storeu_ps__3282)).__v)
// CHECK-NEXT:             .write_unaligned(__a)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_undefined_si256() -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<f64, 4>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::simd::Simd::splat(0.0f64),
// CHECK-NEXT:         )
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
// CHECK-NEXT: unsafe fn _mm256_set1_ps(__w: f32) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe { _mm256_set_ps(__w, __w, __w, __w, __w, __w, __w, __w) };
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
// CHECK-NEXT: unsafe fn _mm512_loadu_ps(__p: *const ()) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(__p as *const __loadu_ps)).__v).read_unaligned()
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
// CHECK-NEXT: #[target_feature(enable = "avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_cvtsbh_ss(__A: slate_support::bf16) -> f32 {
// CHECK-NEXT:     slate_support::bf16::to_f32(__A)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtneps_pbh(
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::Mask::<i16, 16>::from_bitmask(((-1i32 as u16) as u16) as u64),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<u16, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_9437ce4051331e(__A),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<u16, 16>>(
// CHECK-NEXT:                 _mm256_undefined_si256(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_cvtneps_pbh(
// CHECK-NEXT:     __W: core::simd::Simd<u16, 16>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 16> {
// CHECK-NEXT:     return core::simd::Select::select(
// CHECK-NEXT:         core::simd::Mask::<i16, 16>::from_bitmask((__U as u16) as u64),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<u16, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_9437ce4051331e(__A),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         __W,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_cvtpbh_ps(__A: core::simd::Simd<u16, 16>) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return slate_support::bf16::lanes_to_f32(__A);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_cvtne2ps_pbh(
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __B: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<u16, 16>>(
// CHECK-NEXT:             __slate_intrinsic_b15a608964cb870c(__A, __B),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_cvtneps_pbh(
// CHECK-NEXT:     __W: core::simd::Simd<u16, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             __slate_intrinsic_52cd930595a0b132(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_cvtneps_pbh(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::simd::Select::select(
// CHECK-NEXT:             core::simd::Mask::<i16, 8>::from_bitmask((__U as u8) as u64),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_802186aeca4b39c5(__A),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                 _mm_setzero_si128(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_dpbf16_ps(
// CHECK-NEXT:     __D: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __A: core::simd::Simd<u16, 16>,
// CHECK-NEXT:     __B: core::simd::Simd<u16, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_4a8a77c255cf772a(
// CHECK-NEXT:             __D,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 16>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 16>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                 __B,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_cvtness_sbh(__A: f32) -> slate_support::bf16 {
// CHECK-NEXT:     let __V: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [__A, 0i32 as f32, 0i32 as f32, 0i32 as f32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let __R: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             __slate_intrinsic_52cd930595a0b132(
// CHECK-NEXT:                 __V,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         _mm_undefined_si128(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 -1i32 as u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::bf16::from_bits(__R[0])
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512bf16")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_cvtpbh_ps(__A: core::simd::Simd<u16, 8>) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return slate_support::bf16::lanes_to_f32(__A);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_half: slate_support::bf16 = slate_support::bf16::from_bits(16320u16);
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn scale(x: slate_support::bf16) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_f32(slate_support::bf16::to_f32(x) * 2.0f32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512bf16,avx512vl")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn bf16_conversions(seed: f32) {
// CHECK-NEXT:     let h: slate_support::bf16 = unsafe { _mm_cvtness_sbh(seed) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cvtness %.4f %.4f\n".as_ptr(),
// CHECK-NEXT:             _mm_cvtsbh_ss(h) as f64,
// CHECK-NEXT:             slate_support::bf16::to_f32(h) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut r#in: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     let mut out: __SlateAlign16<[f32; 16]> = __SlateAlign16([0 as f32; 16]);
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         r#in.0[i as usize] = seed * ((i + 1) as f32);
// CHECK-NEXT:     }
// CHECK-NEXT:     let packed: core::simd::Simd<u16, 16> = unsafe {
// CHECK-NEXT:         _mm512_cvtneps_pbh(_mm512_loadu_ps(r#in.0.as_mut_ptr() as *const ()))
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { _mm512_storeu_ps(out.0.as_mut_ptr() as *mut (), _mm512_cvtpbh_ps(packed)) };
// CHECK-NEXT:     print!("cvtneps");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %.3f".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         r#in.0[i as usize] = if i & 1 != 0 {
// CHECK-NEXT:             seed * 1e-39f32
// CHECK-NEXT:         } else {
// CHECK-NEXT:             -seed * (i as f32)
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let wide: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         _mm512_loadu_ps(r#in.0.as_mut_ptr() as *const ())
// CHECK-NEXT:     };
// CHECK-NEXT:     let pass: core::simd::Simd<u16, 16> = unsafe {
// CHECK-NEXT:         _mm512_cvtneps_pbh(_mm512_set1_ps(-7.0f32))
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         _mm512_storeu_ps(
// CHECK-NEXT:             out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:             _mm512_cvtpbh_ps(_mm512_mask_cvtneps_pbh(pass, 0x5a3cu16, wide)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("mask512");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = unsafe {
// CHECK-NEXT:             _mm256_cvtpbh_ps(
// CHECK-NEXT:                 _mm256_maskz_cvtneps_pbh(183u8, _mm512_castps512_ps256(wide)),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { _mm256_storeu_ps(out.0.as_mut_slice(), [[T_0]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("maskz256");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = unsafe {
// CHECK-NEXT:             _mm256_cvtpbh_ps(
// CHECK-NEXT:                 _mm_mask_cvtneps_pbh(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:                         _mm256_castsi256_si128(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                                 pass,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     0x6u8,
// CHECK-NEXT:                     _mm512_castps512_ps128(wide),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { _mm256_storeu_ps(out.0.as_mut_slice(), [[T_1]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     print!("mask128");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c" %g".as_ptr(), out.0[i as usize] as f64) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let lhs: core::simd::Simd<u16, 16> = unsafe {
// CHECK-NEXT:         _mm256_cvtne2ps_pbh(_mm256_set1_ps(seed), _mm256_set1_ps(seed))
// CHECK-NEXT:     };
// CHECK-NEXT:     let rhs: core::simd::Simd<u16, 16> = unsafe {
// CHECK-NEXT:         _mm256_cvtne2ps_pbh(_mm256_set1_ps(1.0f32), _mm256_set1_ps(2.0f32))
// CHECK-NEXT:     };
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = unsafe { _mm256_dpbf16_ps(_mm256_set1_ps(1.0f32), lhs, rhs) };
// CHECK-NEXT:         unsafe { _mm256_storeu_ps(out.0.as_mut_slice(), [[T_2]]) }
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"dpbf16 %.3f\n".as_ptr(), out.0[0] as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"scalar %.2f\n".as_ptr(),
// CHECK-NEXT:             slate_support::bf16::to_f32(scale(global_half)) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512bf16") {
// CHECK-NEXT:         unsafe { bf16_conversions(1.0f32 / 3.0f32 * (argc as f32)) };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("cvtness 0.3340 0.3340");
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
