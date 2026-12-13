/* { dg-options "/Zc:preprocessor /O2 /MT /TC" } */
#include <immintrin.h>
#include <intrin.h>
void abort(void);

static int has_avx512(void) {
  int info[4];
  __cpuidex(info, 7, 0);
  return (info[1] & (1 << 16)) && (info[1] & (1 << 31)) && (info[1] & (1 << 30));
}

static void avx512_ops(unsigned mask, int seed) {
  int     out[16];
  __m512i a = _mm512_set1_epi32(seed * 3);
  __m512i b = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  _mm512_storeu_si512(out, _mm512_add_epi32(a, b));
  if (out[15] != seed * 3 + 15)
    abort();
  _mm512_storeu_si512(out, _mm512_mask_add_epi32(a, (__mmask16)mask, a, b));
  if (out[0] != seed * 3 || out[2] != seed * 3 + 2 || out[1] != seed * 3)
    abort();
  if (_mm512_reduce_add_epi32(b) != 120)
    abort();
  if (_mm512_cmplt_epi32_mask(b, a) != (__mmask16)((1u << (seed * 3)) - 1))
    abort();
  __m256i v = _mm256_maskz_mov_epi32((__mmask8)mask, _mm256_set1_epi32(9));
  _mm256_storeu_si256((__m256i *)out, v);
  if (out[0] != 9 || out[1] != 0)
    abort();
}

int main(int argc, char **argv) {
  (void)argv;
  if (has_avx512())
    avx512_ops(0x5555u * (unsigned)argc, argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor /O2 /MT /TC" }
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn abort();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m256i {
// CHECK-NEXT:     m256i_i8: [i8; 32],
// CHECK-NEXT:     m256i_i16: [i16; 16],
// CHECK-NEXT:     m256i_i32: [i32; 8],
// CHECK-NEXT:     m256i_i64: [i64; 4],
// CHECK-NEXT:     m256i_u8: [u8; 32],
// CHECK-NEXT:     m256i_u16: [u16; 16],
// CHECK-NEXT:     m256i_u32: [u32; 8],
// CHECK-NEXT:     m256i_u64: [u64; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(64))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m512i {
// CHECK-NEXT:     m512i_i8: [i8; 64],
// CHECK-NEXT:     m512i_i16: [i16; 32],
// CHECK-NEXT:     m512i_i32: [i32; 16],
// CHECK-NEXT:     m512i_i64: [i64; 8],
// CHECK-NEXT:     m512i_u8: [u8; 64],
// CHECK-NEXT:     m512i_u16: [u16; 32],
// CHECK-NEXT:     m512i_u32: [u32; 16],
// CHECK-NEXT:     m512i_u64: [u64; 8],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::__cpuidex;
// CHECK-EMPTY:
// CHECK-NEXT: fn has_avx512() -> i32 {
// CHECK-NEXT:     let mut info: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe { __cpuidex(info.0.as_mut_ptr(), 7i32, 0i32) };
// CHECK-NEXT:     (info.0[1] & 1i32 << 16i32 != 0 && info.0[1] & 1i32 << 31i32 != 0
// CHECK-NEXT:         && info.0[1] & 1i32 << 30i32 != 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn avx512_ops(mask: u32, seed: i32) {
// CHECK-NEXT:     let mut out: __SlateAlign16<[i32; 16]> = __SlateAlign16([0i32; 16]);
// CHECK-NEXT:     let a: __m512i = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, __m512i>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi32(seed * 3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m512i = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, __m512i>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_epi32(
// CHECK-NEXT:                 0i32, 1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, 8i32, 9i32, 10i32, 11i32,
// CHECK-NEXT:                 12i32, 13i32, 14i32, 15i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_epi32(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, __m512i>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_add_epi32(
// CHECK-NEXT:                         core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(a),
// CHECK-NEXT:                         core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(b),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     if out.0[15] != seed * 3 + 15 {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_storeu_epi32(
// CHECK-NEXT:             out.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m512i, __m512i>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_mask_add_epi32(
// CHECK-NEXT:                         core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(a),
// CHECK-NEXT:                         mask as u16,
// CHECK-NEXT:                         core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(a),
// CHECK-NEXT:                         core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(b),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     if out.0[0] != seed * 3 || out.0[2] != seed * 3 + 2 || out.0[1] != seed * 3 {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT:     if (unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_reduce_add_epi32(
// CHECK-NEXT:             core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(b),
// CHECK-NEXT:         )
// CHECK-NEXT:     }) != 120 {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT:     if (unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm512_cmplt_epi32_mask(
// CHECK-NEXT:             core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(b),
// CHECK-NEXT:             core::mem::transmute::<__m512i, core::arch::x86_64::__m512i>(a),
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }) != (((1u32 << seed * 3).wrapping_sub(1) as u16) as i32) {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT:     let v: __m256i = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, __m256i>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_maskz_mov_epi32(
// CHECK-NEXT:                 mask as u8,
// CHECK-NEXT:                 core::mem::transmute::<__m256i, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256i, __m256i>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_epi32(9i32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut __m256i) as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<__m256i, core::arch::x86_64::__m256i>(v),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     if out.0[0] != 9 || out.0[1] != 0 {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     if has_avx512() != 0 {
// CHECK-NEXT:         avx512_ops(0x5555u32.wrapping_mul(argc as u32), argc);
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
