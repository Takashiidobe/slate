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
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_epi8(($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_epi8(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_epi8(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_epi8(out.0.as_mut_ptr() as *mut (), ($m) as u16, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_epi8(
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_pd(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_pd(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_pd(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_epi32(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_epi32(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_epi32(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_epi32(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_epi32(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_ps(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_ps(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_ps(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_ps(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_ps(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_ps(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_ps(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_ps(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_ps(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_ps(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_ps(($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_ps(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_ps(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_ps".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm512_mask_compressstoreu_ps(out.0.as_mut_ptr() as *mut (), ($m) as u16, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_ps".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_ps(
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_pd(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm512_mask_compressstoreu_pd(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_pd(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_epi32(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_epi32(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_epi32(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_epi32(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_epi32(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_epi64(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_epi64(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_epi64(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_epi8(($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_epi8(s, ($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_epi8(s, ($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_epi8(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_epi8(
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_epi16(($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_epi16(s, ($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_epi16(s, ($m) as u32, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm512_mask_compressstoreu_epi16(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_epi16(
// CHECK-NEXT:                 ($m) as u32,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_epi64(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_epi64(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_epi64(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_pd(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_pd(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_pd".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_pd(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_pd".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_pd(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_epi64(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_epi64(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi64".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm512_mask_compressstoreu_epi64(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi64".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_epi64(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_epi32(($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_epi32(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_epi32(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi32".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm512_mask_compressstoreu_epi32(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi32".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_epi32(
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm512_maskz_compress_epi8($m, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_maskz_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_compress_epi8(s, $m, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compress_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm512_mask_expand_epi8(s, $m, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_expand_epi8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe { _mm512_mask_compressstoreu_epi8(out.0.as_mut_ptr() as *mut (), $m, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm512_mask_compressstoreu_epi8".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             64u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm512_maskz_expandloadu_epi8(
// CHECK-NEXT:                 $m,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm_maskz_compress_epi16(($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_compress_epi16(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm_mask_expand_epi16(s, ($m) as u8, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm_mask_compressstoreu_epi16(out.0.as_mut_ptr() as *mut (), ($m) as u8, v)
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm_maskz_expandloadu_epi16(
// CHECK-NEXT:                 ($m) as u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT:         r = unsafe { _mm256_maskz_compress_epi16(($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_maskz_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_compress_epi16(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compress_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe { _mm256_mask_expand_epi16(s, ($m) as u16, v) };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_expand_epi16".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(r) as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         out.0[0usize..64usize].fill(0xeeu8);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             _mm256_mask_compressstoreu_epi16(
// CHECK-NEXT:                 out.0.as_mut_ptr() as *mut (),
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 v,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         dump(
// CHECK-NEXT:             c"_mm256_mask_compressstoreu_epi16".as_ptr(),
// CHECK-NEXT:             out.0.as_mut_ptr() as *const (),
// CHECK-NEXT:             32u64,
// CHECK-NEXT:         );
// CHECK-NEXT:         r = unsafe {
// CHECK-NEXT:             _mm256_maskz_expandloadu_epi16(
// CHECK-NEXT:                 ($m) as u16,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(src.0) as *const (),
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
// CHECK-NEXT: macro_rules! WIDTHS {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__4!($V128, $m);
// CHECK-NEXT:         OPS__5!($V256, $m);
// CHECK-NEXT:         OPS__6!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__2 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__17!($V128, $m);
// CHECK-NEXT:         OPS__18!($V256, $m);
// CHECK-NEXT:         OPS__11!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__3 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS!($V128, $m);
// CHECK-NEXT:         OPS__10!($V256, $m);
// CHECK-NEXT:         OPS__16!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__4 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__13!($V128, $m);
// CHECK-NEXT:         OPS__2!($V256, $m);
// CHECK-NEXT:         OPS__7!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__5 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__12!($V128, $m);
// CHECK-NEXT:         OPS__9!($V256, $m);
// CHECK-NEXT:         OPS__14!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDTHS__6 {
// CHECK-NEXT:     ($V128:ty, $V256:ty, $V512:ty, $m:expr) => {
// CHECK-NEXT:         OPS__8!($V128, $m);
// CHECK-NEXT:         OPS__3!($V256, $m);
// CHECK-NEXT:         OPS__15!($V512, $m);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.d.128"]
// CHECK-NEXT:     fn __slate_intrinsic_181ce5c1dd546d94(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.w.512"]
// CHECK-NEXT:     fn __slate_intrinsic_1c7ee961d5bbe048(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.b.256"]
// CHECK-NEXT:     fn __slate_intrinsic_1d0be93ed5ec81eb(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.ps.512"]
// CHECK-NEXT:     fn __slate_intrinsic_21389a9f9bde7ca4(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.b.256"]
// CHECK-NEXT:     fn __slate_intrinsic_2253662e8c27420a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.ps.256"]
// CHECK-NEXT:     fn __slate_intrinsic_23cebbbf36084a81(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.ps.512"]
// CHECK-NEXT:     fn __slate_intrinsic_24a5631f3c54fbbb(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.b.256"]
// CHECK-NEXT:     fn __slate_intrinsic_2a3d895131570d1c(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.b.512"]
// CHECK-NEXT:     fn __slate_intrinsic_2cdb6604dcfc9aac(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_2]]: u64,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 64>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.q.128"]
// CHECK-NEXT:     fn __slate_intrinsic_2edab948bbff8784(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.ps.256"]
// CHECK-NEXT:     fn __slate_intrinsic_30dd888ce286f8d3(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.b.128"]
// CHECK-NEXT:     fn __slate_intrinsic_32f15e5b5beaa377(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.pd.256"]
// CHECK-NEXT:     fn __slate_intrinsic_34877ec9f21b1e76(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.pd.128"]
// CHECK-NEXT:     fn __slate_intrinsic_3604aff827ad430a(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.ps.256"]
// CHECK-NEXT:     fn __slate_intrinsic_367e09417dae6afc(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.d.256"]
// CHECK-NEXT:     fn __slate_intrinsic_36a14b893e1d3294(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.q.256"]
// CHECK-NEXT:     fn __slate_intrinsic_3764d2fdc2179f87(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.q.512"]
// CHECK-NEXT:     fn __slate_intrinsic_3a0e2049b018e4de(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.w.256"]
// CHECK-NEXT:     fn __slate_intrinsic_3afa07573f4aa1c0(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.ps.512"]
// CHECK-NEXT:     fn __slate_intrinsic_3dc6915a431bbb76(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.b.512"]
// CHECK-NEXT:     fn __slate_intrinsic_496c27b9896b79e0(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_2]]: u64,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 64>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.q.512"]
// CHECK-NEXT:     fn __slate_intrinsic_5b9766d1bf84bba5(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.w.512"]
// CHECK-NEXT:     fn __slate_intrinsic_5d46b8b48205a0aa(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.ps.128"]
// CHECK-NEXT:     fn __slate_intrinsic_5f7c82b3302650d5(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.d.512"]
// CHECK-NEXT:     fn __slate_intrinsic_6bddc9a0f7caf04f(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.d.256"]
// CHECK-NEXT:     fn __slate_intrinsic_6f34a3d2a385c7ed(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.b.256"]
// CHECK-NEXT:     fn __slate_intrinsic_6fe67d0dc67cb7d4(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.pd.128"]
// CHECK-NEXT:     fn __slate_intrinsic_772f0931d6b3577(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.d.128"]
// CHECK-NEXT:     fn __slate_intrinsic_7bf9a4211b90b0df(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.b.512"]
// CHECK-NEXT:     fn __slate_intrinsic_7caac5af3e941d6d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_2]]: u64,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 64>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.ps.256"]
// CHECK-NEXT:     fn __slate_intrinsic_7d857bd86314b5aa(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.q.256"]
// CHECK-NEXT:     fn __slate_intrinsic_7ddce060151296c4(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.ps.128"]
// CHECK-NEXT:     fn __slate_intrinsic_7e55cc2be514916a(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.pd.256"]
// CHECK-NEXT:     fn __slate_intrinsic_819e6849df4194db(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.w.256"]
// CHECK-NEXT:     fn __slate_intrinsic_8441ce2fe62622c0(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.b.128"]
// CHECK-NEXT:     fn __slate_intrinsic_84d7d5a6167fe5d8(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.w.512"]
// CHECK-NEXT:     fn __slate_intrinsic_85d4420ec8f6b8a2(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.pd.512"]
// CHECK-NEXT:     fn __slate_intrinsic_8cb4bfc0e15e3fde(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.d.512"]
// CHECK-NEXT:     fn __slate_intrinsic_8d637866f7734a2f(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.w.128"]
// CHECK-NEXT:     fn __slate_intrinsic_8d73714b0448e364(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.pd.512"]
// CHECK-NEXT:     fn __slate_intrinsic_90727e8469d8618f(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.d.512"]
// CHECK-NEXT:     fn __slate_intrinsic_9100baf96cfc8bd0(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.q.512"]
// CHECK-NEXT:     fn __slate_intrinsic_92e60c5eceb59ef2(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.pd.256"]
// CHECK-NEXT:     fn __slate_intrinsic_a5c045e63155517f(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.q.256"]
// CHECK-NEXT:     fn __slate_intrinsic_a751cb5a5b3d5e24(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.ps.512"]
// CHECK-NEXT:     fn __slate_intrinsic_ac08ed2feafb6997(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.q.128"]
// CHECK-NEXT:     fn __slate_intrinsic_adf5086807971bd4(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.w.512"]
// CHECK-NEXT:     fn __slate_intrinsic_b0253cf44dd7c5a1(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 32>,
// CHECK-NEXT:         [[ARG_2]]: u32,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 32>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.b.128"]
// CHECK-NEXT:     fn __slate_intrinsic_b18c74ca472bccfc(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.q.512"]
// CHECK-NEXT:     fn __slate_intrinsic_b1c5859fedb9cb6d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.ps.128"]
// CHECK-NEXT:     fn __slate_intrinsic_b4e1ae701322caf4(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.pd.128"]
// CHECK-NEXT:     fn __slate_intrinsic_bb41e1f0df4666bf(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.d.256"]
// CHECK-NEXT:     fn __slate_intrinsic_c385b00d39214c0b(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.pd.512"]
// CHECK-NEXT:     fn __slate_intrinsic_c4b3e0ec78436a2(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.pd.512"]
// CHECK-NEXT:     fn __slate_intrinsic_c76b2c9b7accd70(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.pd.128"]
// CHECK-NEXT:     fn __slate_intrinsic_cac44bc070df3d6d(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.w.128"]
// CHECK-NEXT:     fn __slate_intrinsic_cb55ef2dc013f154(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.d.128"]
// CHECK-NEXT:     fn __slate_intrinsic_cd6573a8bf0f8e81(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.b.512"]
// CHECK-NEXT:     fn __slate_intrinsic_d6e2db8aaefbd9e2(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 64>,
// CHECK-NEXT:         [[ARG_2]]: u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.load.q.128"]
// CHECK-NEXT:     fn __slate_intrinsic_d9366fc33dbd3a4e(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.q.128"]
// CHECK-NEXT:     fn __slate_intrinsic_da4db43b0628373b(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 2>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 2>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.w.128"]
// CHECK-NEXT:     fn __slate_intrinsic_dbfd08261ecbd92a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.b.128"]
// CHECK-NEXT:     fn __slate_intrinsic_dd77a6f64f361791(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i8, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.d.128"]
// CHECK-NEXT:     fn __slate_intrinsic_dfea65d1c077c812(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.d.256"]
// CHECK-NEXT:     fn __slate_intrinsic_e0f5a226fdeace73(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 8>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.d.512"]
// CHECK-NEXT:     fn __slate_intrinsic_e2ebdb11c5fd8138(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.w.128"]
// CHECK-NEXT:     fn __slate_intrinsic_e90e1994413afadc(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 8>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.q.256"]
// CHECK-NEXT:     fn __slate_intrinsic_ea1761caaa13cdb2(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<i64, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.ps.128"]
// CHECK-NEXT:     fn __slate_intrinsic_eace04e7f0edc0a8(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f32, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.expand.w.256"]
// CHECK-NEXT:     fn __slate_intrinsic_f089584075f1bbb(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     ) -> core::simd::Simd<i16, 16>;
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.store.w.256"]
// CHECK-NEXT:     fn __slate_intrinsic_f492a23e8062f665(
// CHECK-NEXT:         [[ARG_0]]: *mut (),
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i16, 16>,
// CHECK-NEXT:         [[ARG_2]]: u16,
// CHECK-NEXT:     );
// CHECK-NEXT:     #[link_name = "llvm.x86.avx512.mask.compress.pd.256"]
// CHECK-NEXT:     fn __slate_intrinsic_f962750770b6a51c(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<f64, 4>,
// CHECK-NEXT:         [[ARG_2]]: u8,
// CHECK-NEXT:     ) -> core::simd::Simd<f64, 4>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_ps() -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<f32, 4> = unsafe {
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
// CHECK-NEXT: unsafe fn _mm_setzero_pd() -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0.0f64, 0.0f64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_setzero_si128() -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 2> = unsafe {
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
// CHECK-NEXT: unsafe fn _mm256_setzero_pd() -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0.0f64, 0.0f64, 0.0f64, 0.0f64],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setzero_ps() -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_setzero_si256() -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([0i64, 0i64, 0i64, 0i64]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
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
// CHECK-NEXT: unsafe fn _mm512_setzero_ps() -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32,
// CHECK-NEXT:                     0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32, 0.0f32,
// CHECK-NEXT:                 ],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_setzero_pd() -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: core::simd::Simd<f64, 8> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                 [0.0f64, 0.0f64, 0.0f64, 0.0f64, 0.0f64, 0.0f64, 0.0f64, 0.0f64],
// CHECK-NEXT:             );
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_c4b3e0ec78436a2(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_pd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_c4b3e0ec78436a2(__A, _mm512_setzero_pd(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_3a0e2049b018e4de(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_3a0e2049b018e4de(__A, _mm512_setzero_si512(), __U)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_3dc6915a431bbb76(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_ps(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_3dc6915a431bbb76(__A, _mm512_setzero_ps(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_e2ebdb11c5fd8138(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_epi32(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_e2ebdb11c5fd8138(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_c76b2c9b7accd70(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_b1c5859fedb9cb6d(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_pd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_90727e8469d8618f(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f64, 8>) as *const (),
// CHECK-NEXT:             _mm512_setzero_pd(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_5b9766d1bf84bba5(
// CHECK-NEXT:             (__P as *const core::simd::Simd<i64, 8>) as *const (),
// CHECK-NEXT:             _mm512_setzero_si512(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_ps(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_24a5631f3c54fbbb(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f32, 16>) as *const (),
// CHECK-NEXT:             _mm512_setzero_ps(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_epi32(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_8d637866f7734a2f(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i32, 16>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 16>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 16> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_21389a9f9bde7ca4(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 16>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_9100baf96cfc8bd0(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_pd(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_8cb4bfc0e15e3fde(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f64, 8>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_epi64(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_92e60c5eceb59ef2(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i64, 8>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_ps(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 16>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_ac08ed2feafb6997(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f32, 16>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_epi32(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_6bddc9a0f7caf04f(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i32, 16>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i32, 16>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_cac44bc070df3d6d(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_pd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_cac44bc070df3d6d(__A, _mm_setzero_pd(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_f962750770b6a51c(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_pd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_f962750770b6a51c(__A, _mm256_setzero_pd(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_2edab948bbff8784(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_2edab948bbff8784(__A, _mm_setzero_si128(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_7ddce060151296c4(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_7ddce060151296c4(__A, _mm256_setzero_si256(), __U)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_eace04e7f0edc0a8(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_ps(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_eace04e7f0edc0a8(__A, _mm_setzero_ps(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_23cebbbf36084a81(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_ps(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_23cebbbf36084a81(__A, _mm256_setzero_ps(), __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_cd6573a8bf0f8e81(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_epi32(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_cd6573a8bf0f8e81(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_36a14b893e1d3294(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_epi32(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_36a14b893e1d3294(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_pd(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_bb41e1f0df4666bf(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f64, 2>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_pd(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_34877ec9f21b1e76(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f64, 4>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_epi64(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_adf5086807971bd4(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i64, 2>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_epi64(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_a751cb5a5b3d5e24(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i64, 4>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_ps(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_5f7c82b3302650d5(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f32, 4>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_ps(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_30dd888ce286f8d3(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<f32, 8>) as *mut (),
// CHECK-NEXT:             __A,
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_epi32(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_7bf9a4211b90b0df(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i32, 4>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_epi32(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_6f34a3d2a385c7ed(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i32, 8>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                 __A,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_772f0931d6b3577(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_pd(
// CHECK-NEXT:     __W: core::simd::Simd<f64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_819e6849df4194db(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_da4db43b0628373b(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_epi64(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_ea1761caaa13cdb2(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_pd(__U: u8, __P: *const ()) -> core::simd::Simd<f64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_3604aff827ad430a(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f64, 2>) as *const (),
// CHECK-NEXT:             _mm_setzero_pd(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_pd(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_a5c045e63155517f(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f64, 4>) as *const (),
// CHECK-NEXT:             _mm256_setzero_pd(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 __slate_intrinsic_d9366fc33dbd3a4e(
// CHECK-NEXT:                     (__P as *const core::simd::Simd<i64, 2>) as *const (),
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                     __U,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_epi64(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_3764d2fdc2179f87(
// CHECK-NEXT:             (__P as *const core::simd::Simd<i64, 4>) as *const (),
// CHECK-NEXT:             _mm256_setzero_si256(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_ps(__U: u8, __P: *const ()) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_7e55cc2be514916a(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f32, 4>) as *const (),
// CHECK-NEXT:             _mm_setzero_ps(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_ps(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_intrinsic_7d857bd86314b5aa(
// CHECK-NEXT:             (__P as *const core::simd::Simd<f32, 8>) as *const (),
// CHECK-NEXT:             _mm256_setzero_ps(),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_epi32(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_181ce5c1dd546d94(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i32, 4>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_epi32(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_c385b00d39214c0b(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i32, 8>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 4> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_b4e1ae701322caf4(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_ps(
// CHECK-NEXT:     __W: core::simd::Simd<f32, 8>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<f32, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 8> {
// CHECK-NEXT:     return unsafe { __slate_intrinsic_367e09417dae6afc(__A, __W, __U) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 4>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_dfea65d1c077c812(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_epi32(
// CHECK-NEXT:     __W: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __A: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i32, 8>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_e0f5a226fdeace73(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __A,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i32, 8>>(
// CHECK-NEXT:                     __W,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_85d4420ec8f6b8a2(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_epi16(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_85d4420ec8f6b8a2(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compress_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 64>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_2cdb6604dcfc9aac(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_compress_epi8(
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 64>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_2cdb6604dcfc9aac(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_epi16(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_1c7ee961d5bbe048(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i16, 32>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_compressstoreu_epi8(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_d6e2db8aaefbd9e2(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i8, 64>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_b0253cf44dd7c5a1(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_mask_expand_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 8>,
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 64>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_7caac5af3e941d6d(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_epi16(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 32>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_5d46b8b48205a0aa(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i16, 32>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i16, 32>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm512_maskz_expandloadu_epi8(
// CHECK-NEXT:     __U: u64,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 64>, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             __slate_intrinsic_496c27b9896b79e0(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i8, 64>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::simd::Simd<i8, 64>>(
// CHECK-NEXT:                     _mm512_setzero_si512(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_dbfd08261ecbd92a(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_epi16(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_dbfd08261ecbd92a(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compress_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_84d7d5a6167fe5d8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_compress_epi8(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_84d7d5a6167fe5d8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_epi16(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_e90e1994413afadc(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i16, 8>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_compressstoreu_epi8(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_dd77a6f64f361791(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i8, 16>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_8d73714b0448e364(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_mask_expand_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 2>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 2>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_b18c74ca472bccfc(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_epi16(
// CHECK-NEXT:     __U: u8,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_cb55ef2dc013f154(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i16, 8>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_maskz_expandloadu_epi8(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 2> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:             __slate_intrinsic_32f15e5b5beaa377(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i8, 16>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                     _mm_setzero_si128(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_8441ce2fe62622c0(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_epi16(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_8441ce2fe62622c0(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compress_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 32>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_2253662e8c27420a(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_compress_epi8(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 32>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_2253662e8c27420a(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_epi16(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_f492a23e8062f665(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i16, 16>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_compressstoreu_epi8(
// CHECK-NEXT:     __P: *mut (),
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __slate_intrinsic_1d0be93ed5ec81eb(
// CHECK-NEXT:             (__P as *mut core::simd::Simd<i8, 32>) as *mut (),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                 __D,
// CHECK-NEXT:             ),
// CHECK-NEXT:             __U,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_epi16(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_f089584075f1bbb(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_mask_expand_epi8(
// CHECK-NEXT:     __S: core::simd::Simd<i64, 4>,
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __D: core::simd::Simd<i64, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 32>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_6fe67d0dc67cb7d4(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     __D,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     __S,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_epi16(
// CHECK-NEXT:     __U: u16,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i16, 16>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_3afa07573f4aa1c0(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i16, 16>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i16, 16>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512vl,avx512vbmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm256_maskz_expandloadu_epi8(
// CHECK-NEXT:     __U: u32,
// CHECK-NEXT:     __P: *const (),
// CHECK-NEXT: ) -> core::simd::Simd<i64, 4> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 32>, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             __slate_intrinsic_2a3d895131570d1c(
// CHECK-NEXT:                 (__P as *const core::simd::Simd<i8, 32>) as *const (),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::simd::Simd<i8, 32>>(
// CHECK-NEXT:                     _mm256_setzero_si256(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 __U,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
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
// CHECK-NEXT:     WIDTHS__3!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__2!(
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
// CHECK-NEXT:     WIDTHS__5!(
// CHECK-NEXT:         core::simd::Simd<i64, 2>,
// CHECK-NEXT:         core::simd::Simd<i64, 4>,
// CHECK-NEXT:         core::simd::Simd<i64, 8>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS!(
// CHECK-NEXT:         core::simd::Simd<f32, 4>,
// CHECK-NEXT:         core::simd::Simd<f32, 8>,
// CHECK-NEXT:         core::simd::Simd<f32, 16>,
// CHECK-NEXT:         m
// CHECK-NEXT:     );
// CHECK-NEXT:     WIDTHS__4!(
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
