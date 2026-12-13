#include <immintrin.h>
#include <stdio.h>
#include <string.h>

static unsigned char src[64];
static unsigned char fill[64];

static void dump(const char *name, const void *data, size_t size) {
  const unsigned char *bytes = data;
  printf("%s", name);
  for (size_t i = 0; i < size; i++)
    printf(" %02x", bytes[i]);
  printf("\n");
}

#define OPS(P, VT, T)                                                        \
  {                                                                          \
    VT            v, s, r;                                                   \
    unsigned char out[64];                                                   \
    memcpy(&v, src, sizeof v);                                               \
    memcpy(&s, fill, sizeof s);                                              \
    r = P##_maskz_compress_##T(m, v);                                        \
    dump(#P "_maskz_compress_" #T, &r, sizeof r);                            \
    r = P##_mask_compress_##T(s, m, v);                                      \
    dump(#P "_mask_compress_" #T, &r, sizeof r);                             \
    r = P##_mask_expand_##T(s, m, v);                                        \
    dump(#P "_mask_expand_" #T, &r, sizeof r);                               \
    memset(out, 0xee, sizeof out);                                           \
    P##_mask_compressstoreu_##T(out, m, v);                                  \
    dump(#P "_mask_compressstoreu_" #T, out, sizeof v);                      \
    r = P##_maskz_expandloadu_##T(m, src);                                   \
    dump(#P "_maskz_expandloadu_" #T, &r, sizeof r);                         \
  }

#define WIDTHS(T, V128, V256, V512)                                          \
  OPS(_mm, V128, T)                                                          \
  OPS(_mm256, V256, T)                                                       \
  OPS(_mm512, V512, T)

__attribute__((target("avx512f,avx512vl,avx512bw,avx512vbmi2"), noinline)) static void
compress_expand(unsigned long long m) {
  WIDTHS(epi8, __m128i, __m256i, __m512i)
  WIDTHS(epi16, __m128i, __m256i, __m512i)
  WIDTHS(epi32, __m128i, __m256i, __m512i)
  WIDTHS(epi64, __m128i, __m256i, __m512i)
  WIDTHS(ps, __m128, __m256, __m512)
  WIDTHS(pd, __m128d, __m256d, __m512d)
}

int main(int argc, char **argv) {
  (void)argv;
  for (int i = 0; i < 64; i++) {
    src[i]  = (unsigned char)(i * 7 + 3);
    fill[i] = 0xab;
  }
  if (__builtin_cpu_supports("avx512vbmi2") && __builtin_cpu_supports("avx512vl"))
    compress_expand(0xa5c3f00f5aa53cc3ull * (unsigned)argc);
  else
    printf("no avx512vbmi2\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_ps(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_ps(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f32,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_ps(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__2 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_epi32(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_epi32(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i32,
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_epi32(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__3 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_epi32(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_epi32(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i32,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_epi32(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__4 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_epi8(
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_epi8(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i8,
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_epi8(
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__5 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_epi64(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__6 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_ps(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_ps(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f32,
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_ps(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__7 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_epi8(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_epi8(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i8,
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_epi8(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__8 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_epi16(
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_epi16(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i16,
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_epi16(
// CHECK-NEXT:                     ($m) as u32,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__9 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_pd(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 8>, core::arch::x86_64::__m512d>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512d, core::simd::Simd<f64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__10 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_epi64(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__11 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_pd(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 4>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256d, core::simd::Simd<f64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__12 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_epi8(
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_epi8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_epi8(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i8,
// CHECK-NEXT:                 $m,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_epi8(
// CHECK-NEXT:                     $m,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__13 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_epi32(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_epi32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_epi32(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i32,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_epi32(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__14 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_epi16(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_epi16(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i16,
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_epi16(
// CHECK-NEXT:                     ($m) as u16,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__15 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_epi16(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_epi16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_epi16(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i16,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_epi16(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__16 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 64 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_compress_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_compress_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_mask_expand_epi64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_mask_compressstoreu_epi64(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut i64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm512_maskz_expandloadu_epi64(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const i64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_expandloadu_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__17 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 16 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_compress_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_compress_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_mask_expand_pd(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm_mask_compressstoreu_pd(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f64,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::x86_64::__m128d>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m128d, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm_maskz_expandloadu_pd(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_expandloadu_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OPS__18 {
// CHECK-NEXT:     ($VT:ty, $m:expr) => {
// CHECK-NEXT:         let mut v: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut s: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut r: $VT = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut out: __SlateAlign16<[u8; 64]> = __SlateAlign16([0u8; 64]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(src.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(v) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::copy_nonoverlapping(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(fill.0) as *const ()) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(s) as *mut u8,
// CHECK-NEXT:                 32 as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_compress_ps(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_compress_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_mask_expand_ps(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         s,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                         v,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_mask_compressstoreu_ps(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut f32,
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     v,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                 core::arch::x86_64::_mm256_maskz_expandloadu_ps(
// CHECK-NEXT:                     ($m) as u8,
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(src.0) as *const ()) as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_expandloadu_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__7!($V128, $m);
// CHECK-NEXT:         OPS__4!($V256, $m);
// CHECK-NEXT:         OPS__12!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__2 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS!($V128, $m);
// CHECK-NEXT:         OPS__18!($V256, $m);
// CHECK-NEXT:         OPS__6!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__3 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__17!($V128, $m);
// CHECK-NEXT:         OPS__11!($V256, $m);
// CHECK-NEXT:         OPS__9!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__4 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__10!($V128, $m);
// CHECK-NEXT:         OPS__5!($V256, $m);
// CHECK-NEXT:         OPS__16!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__5 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__15!($V128, $m);
// CHECK-NEXT:         OPS__14!($V256, $m);
// CHECK-NEXT:         OPS__8!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__6 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__3!($V128, $m);
// CHECK-NEXT:         OPS__13!($V256, $m);
// CHECK-NEXT:         OPS__2!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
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
// CHECK-NEXT: static mut src: __SlateAlign16<[u8; 64]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut fill: __SlateAlign16<[u8; 64]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const i8, data: *const (), size: u64) {
// CHECK-NEXT:     let bytes: *const u8 = data as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..size {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *bytes.add(i as usize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vl,avx512bw,avx512vbmi2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn compress_expand(mut m: u64) {
// CHECK-NEXT:     WIDTHS!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__5!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__6!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__4!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__2!(
// CHECK-NEXT:         core::simd::Simd<f32, 4>,
// CHECK-NEXT:         core::simd::Simd<f32, 8>,
// CHECK-NEXT:         core::simd::Simd<f32, 16>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__3!(
// CHECK-NEXT:         core::simd::Simd<f64, 2>,
// CHECK-NEXT:         core::simd::Simd<f64, 4>,
// CHECK-NEXT:         core::simd::Simd<f64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     for i in 0i32..64i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             src.0[i as usize] = (i * 7 + 3) as u8;
// CHECK-NEXT:             fill.0[i as usize] = 171;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512vbmi2")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vl") {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             compress_expand(0xa5c3f00f5aa53cc3u64.wrapping_mul((argc as u32) as u64))
// CHECK-NEXT:         };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("no avx512vbmi2");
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
