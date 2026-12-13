/* { dg-options "/Zc:preprocessor /O2 /MT /TC" } */
#include <intrin.h>
#include <stdio.h>

static __declspec(noinline) void mmx(int seed) {
  __m64 a = _mm_set_pi16(1, 2, 3, (short)seed), b = _mm_set1_pi16(7);
  __m64 c = _mm_add_pi16(a, b);
  __m64 d = _m_pmullw(c, a);
  __m64 e = _mm_unpacklo_pi8(d, _mm_cmpgt_pi16(c, b));
  __m64 f = _mm_srli_pi32(_mm_sub_pi8(e, a), 3);
  int lo = _mm_cvtsi64_si32(d), hi = _mm_cvtsi64_si32(_mm_srli_si64(f, 32));
  _mm_empty();
  printf("mmx %08x %08x\n", lo, hi);
}

static __declspec(noinline) void ssse3_mmx(int seed) {
  __m64 a = _mm_set_pi8(-8, 7, -6, 5, -4, 3, (char)-seed, 1), b = _mm_set1_pi8(3);
  __m64 r = _mm_abs_pi8(a);
  __m64 s = _mm_maddubs_pi16(r, b);
  __m64 t = _mm_shuffle_pi8(s, _mm_set_pi8(0, 1, 2, 3, 4, 5, 6, 7));
  int lo = _mm_cvtsi64_si32(t);
  _mm_empty();
  printf("ssse3 %08x\n", lo);
}

static __declspec(noinline) void emul(int seed) {
  unsigned long long m = __emulu(0xffffffffu, (unsigned)seed + 1);
  long long          s = __emul(-3, seed);
  unsigned long long l = __ll_lshift(0x123456789ll * seed, 4);
  long long          r = __ll_rshift(-0x123456789ll * seed, 8);
  unsigned long long u = __ull_rshift(0x8000000000000000ull, seed + 3);
  printf("emul %llu %lld %llu %lld %llu\n", m, s, l, r, u);
}

static __declspec(noinline) void interlocked64(int seed) {
  volatile long long v = 0x123456789ll * seed;
  long long old = _InterlockedCompareExchange64(&v, 5, 0x123456789ll * seed);
  printf("cmpxchg8b %lld %lld\n", old, v);
}

int main(int argc, char **argv) {
  (void)argv;
  mmx(argc);
  ssse3_mmx(argc);
  emul(argc);
  interlocked64(argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor /O2 /MT /TC" }
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __m64 {
// CHECK-NEXT:     m64_u64: u64,
// CHECK-NEXT:     m64_f32: [f32; 2],
// CHECK-NEXT:     m64_i8: [i8; 8],
// CHECK-NEXT:     m64_i16: [i16; 4],
// CHECK-NEXT:     m64_i32: [i32; 2],
// CHECK-NEXT:     m64_i64: i64,
// CHECK-NEXT:     m64_u8: [u8; 8],
// CHECK-NEXT:     m64_u16: [u16; 4],
// CHECK-NEXT:     m64_u32: [u32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::_m_empty;
// CHECK-NEXT: use slate_support::_m_to_int;
// CHECK-NEXT: use slate_support::_m_punpcklbw;
// CHECK-NEXT: use slate_support::_m_paddw;
// CHECK-NEXT: use slate_support::_m_psubb;
// CHECK-NEXT: use slate_support::_m_pmullw;
// CHECK-NEXT: use slate_support::_m_psrldi;
// CHECK-NEXT: use slate_support::_m_psrlqi;
// CHECK-NEXT: use slate_support::_m_pcmpgtw;
// CHECK-NEXT: use slate_support::_mm_set_pi16;
// CHECK-NEXT: use slate_support::_mm_set_pi8;
// CHECK-NEXT: use slate_support::_mm_set1_pi16;
// CHECK-NEXT: use slate_support::_mm_set1_pi8;
// CHECK-NEXT: use slate_support::_mm_maddubs_pi16;
// CHECK-NEXT: use slate_support::_mm_shuffle_pi8;
// CHECK-NEXT: use slate_support::_mm_abs_pi8;
// CHECK-NEXT: use slate_support::__emul;
// CHECK-NEXT: use slate_support::__emulu;
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn mmx(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi16(1i16, 2i16, 3i16, seed as i16),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(_mm_set1_pi16(7i16))
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_paddw(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_pmullw(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let e: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_punpcklbw(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(d),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_pcmpgtw(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(c),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let f: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _m_psrldi(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _m_psubb(
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(e),
// CHECK-NEXT:                             core::mem::transmute::<__m64, slate_support::__m64>(a),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 3i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let lo: i32 = unsafe {
// CHECK-NEXT:         _m_to_int(core::mem::transmute::<__m64, slate_support::__m64>(d)) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     let hi: i32 = unsafe {
// CHECK-NEXT:         _m_to_int(
// CHECK-NEXT:             core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                 core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                     _m_psrlqi(
// CHECK-NEXT:                         core::mem::transmute::<__m64, slate_support::__m64>(f),
// CHECK-NEXT:                         32i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"mmx %08x %08x\n".as_ptr(), lo, hi) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn ssse3_mmx(seed: i32) {
// CHECK-NEXT:     let a: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set_pi8(
// CHECK-NEXT:                 -8i8 as core::ffi::c_char,
// CHECK-NEXT:                 7i8 as core::ffi::c_char,
// CHECK-NEXT:                 -6i8 as core::ffi::c_char,
// CHECK-NEXT:                 5i8 as core::ffi::c_char,
// CHECK-NEXT:                 -4i8 as core::ffi::c_char,
// CHECK-NEXT:                 3i8 as core::ffi::c_char,
// CHECK-NEXT:                 (-seed as i8) as core::ffi::c_char,
// CHECK-NEXT:                 1i8 as core::ffi::c_char,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_set1_pi8(3i8 as core::ffi::c_char),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let r: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_abs_pi8(core::mem::transmute::<__m64, slate_support::__m64>(a)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_maddubs_pi16(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(r),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(b),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let t: __m64 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:             _mm_shuffle_pi8(
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(s),
// CHECK-NEXT:                 core::mem::transmute::<__m64, slate_support::__m64>(
// CHECK-NEXT:                     core::mem::transmute::<slate_support::__m64, __m64>(
// CHECK-NEXT:                         _mm_set_pi8(
// CHECK-NEXT:                             0i8 as core::ffi::c_char,
// CHECK-NEXT:                             1i8 as core::ffi::c_char,
// CHECK-NEXT:                             2i8 as core::ffi::c_char,
// CHECK-NEXT:                             3i8 as core::ffi::c_char,
// CHECK-NEXT:                             4i8 as core::ffi::c_char,
// CHECK-NEXT:                             5i8 as core::ffi::c_char,
// CHECK-NEXT:                             6i8 as core::ffi::c_char,
// CHECK-NEXT:                             7i8 as core::ffi::c_char,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let lo: i32 = unsafe {
// CHECK-NEXT:         _m_to_int(core::mem::transmute::<__m64, slate_support::__m64>(t)) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { _m_empty() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"ssse3 %08x\n".as_ptr(), lo) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn emul(seed: i32) {
// CHECK-NEXT:     let m: u64 = unsafe { __emulu(0xffffffffu32, (seed as u32).wrapping_add(1)) as u64 };
// CHECK-NEXT:     let s: i64 = unsafe { __emul(-3i32, seed) as i64 };
// CHECK-NEXT:     let l: u64 = ((0x123456789 * (seed as i64)) as u64) << (4i32 & 31);
// CHECK-NEXT:     let r: i64 = -0x123456789 * (seed as i64) >> (8i32 & 31);
// CHECK-NEXT:     let u: u64 = 0x8000000000000000u64 >> (seed + 3 & 31);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"emul %llu %lld %llu %lld %llu\n".as_ptr(), m, s, l, r, u)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn interlocked64(seed: i32) {
// CHECK-NEXT:     let mut v: i64 = 0x123456789 * (seed as i64);
// CHECK-NEXT:     let old: i64 = unsafe {
// CHECK-NEXT:         core::sync::atomic::AtomicI64::from_ptr(core::ptr::addr_of_mut!(v) as *mut i64)
// CHECK-NEXT:             .compare_exchange(
// CHECK-NEXT:                 0x123456789 * (seed as i64),
// CHECK-NEXT:                 5i64,
// CHECK-NEXT:                 core::sync::atomic::Ordering::SeqCst,
// CHECK-NEXT:                 core::sync::atomic::Ordering::SeqCst,
// CHECK-NEXT:             )
// CHECK-NEXT:             .unwrap_or_else(|[[T_0:__t[0-9]+]]| [[T_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"cmpxchg8b %lld %lld\n".as_ptr(),
// CHECK-NEXT:             old,
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(v)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     mmx(argc);
// CHECK-NEXT:     ssse3_mmx(argc);
// CHECK-NEXT:     emul(argc);
// CHECK-NEXT:     interlocked64(argc);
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
