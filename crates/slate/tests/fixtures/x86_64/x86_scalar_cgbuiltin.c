#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((noinline)) static void bit_counts(unsigned short h, unsigned w, unsigned long long q) {
  printf("tzcnt %u %u %llu\n", __tzcnt_u16(h), __tzcnt_u32(w), __tzcnt_u64(q));
  printf("lzcnt %u %u %llu\n", __lzcnt16(h), __lzcnt32(w), __lzcnt64(q));
  printf("tzcnt0 %u %u %llu\n", __tzcnt_u16(0), __tzcnt_u32(0), __tzcnt_u64(0));
}

__attribute__((target("bmi2"), noinline)) static void deposit_extract(unsigned w, unsigned long long q) {
  printf("pdep %08x %016llx\n", _pdep_u32(w, 0xf0f0f0f0u), _pdep_u64(q, 0x00ff00ff00ff00ffull));
  printf("pext %08x %016llx\n", _pext_u32(w, 0xff00ff00u), _pext_u64(q, 0xf0f0f0f0f0f0f0f0ull));
}

__attribute__((target("adx"), noinline)) static void carries(unsigned a, unsigned long long b) {
  unsigned           lo32;
  unsigned long long lo64;
  unsigned char      c1 = _addcarryx_u32(1, a, 0xffffffffu, &lo32);
  unsigned char      c2 = _addcarryx_u64(c1, b, 1ull, &lo64);
  printf("addcarryx %u %08x %u %016llx\n", c1, lo32, c2, lo64);
  unsigned char b1 = _subborrow_u32(0, 0u, a, &lo32);
  unsigned char b2 = _subborrow_u64(b1, b, b, &lo64);
  printf("subborrow %u %08x %u %016llx\n", b1, lo32, b2, lo64);
}

__attribute__((target("rdrnd,rdseed"), noinline)) static void randoms(void) {
  unsigned short     h;
  unsigned           w;
  unsigned long long q;
  int                ok = 0;
  for (int i = 0; i < 100 && !ok; i++)
    ok = _rdrand16_step(&h) & _rdrand32_step(&w) & _rdrand64_step(&q);
  printf("rdrand %d\n", ok);
  ok = 0;
  for (int i = 0; i < 1000 && !ok; i++)
    ok = _rdseed16_step(&h) & _rdseed32_step(&w) & _rdseed64_step(&q);
  printf("rdseed %d\n", ok);
}

__attribute__((noinline)) static void timestamps(void) {
  unsigned           aux   = 0xffffffffu;
  unsigned long long first = __rdtsc();
  unsigned long long next  = __rdtscp(&aux);
  printf("rdtscp %d %d\n", next >= first, aux < 0x10000000u);
}

__attribute__((noinline)) static void streams(int *w, long long *q) {
  _mm_stream_si32(w, 0x1234);
  _mm_stream_si64(q, 0x123456789ll);
  _mm_sfence();
  printf("movnti %x %llx\n", *w, *q);
}

__attribute__((target("xsave"), noinline)) static void save_restore(void) {
  static unsigned char area[4096] __attribute__((aligned(64)));
  _xsave(area, 3);
  _xrstor(area, 3);
  printf("xsave %d\n", area[0] | 1);
}

int main(int argc, char **argv) {
  (void)argv;
  bit_counts((unsigned short)(0x0100 * argc), 0x00080000u * argc, 0x0000010000000000ull * argc);
  deposit_extract(0x12345678u * argc, 0x0123456789abcdefull * argc);
  carries(0x80000000u * argc, 0xffffffffffffffffull);
  if (__builtin_cpu_supports("rdrnd") && __builtin_cpu_supports("rdseed"))
    randoms();
  else
    printf("rdrand 1\nrdseed 1\n");
  timestamps();
  int       w;
  long long q;
  streams(&w, &q);
  save_restore();
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.rdtsc"]
// CHECK-NEXT:     fn __slate_intrinsic_9e72945d5c6a2d09() -> u64;
// CHECK-NEXT:     #[link_name = "llvm.x86.sse.sfence"]
// CHECK-NEXT:     fn __slate_intrinsic_b2ae1adafd1df521();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(64))]
// CHECK-NEXT: struct __SlateAlign64<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign64<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_stream_si32(__p: *mut (), __a: i32) {
// CHECK-NEXT:     unsafe { __builtin_ia32_movnti(__p as *mut i32, __a) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::__builtin_ia32_movnti;
// CHECK-NEXT: use slate_support::__builtin_ia32_movnti64;
// CHECK-NEXT: use slate_support::__builtin_ia32_tzcnt_u16;
// CHECK-NEXT: use slate_support::__builtin_ia32_tzcnt_u32;
// CHECK-NEXT: use slate_support::__builtin_ia32_tzcnt_u64;
// CHECK-NEXT: use slate_support::__builtin_ia32_pdep_si;
// CHECK-NEXT: use slate_support::__builtin_ia32_pext_si;
// CHECK-NEXT: use slate_support::__builtin_ia32_pdep_di;
// CHECK-NEXT: use slate_support::__builtin_ia32_pext_di;
// CHECK-NEXT: use slate_support::__builtin_ia32_lzcnt_u32;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdrand16_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdrand32_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdrand64_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_xsave;
// CHECK-NEXT: use slate_support::__builtin_ia32_xrstor;
// CHECK-NEXT: use slate_support::__builtin_ia32_subborrow_u32;
// CHECK-NEXT: use slate_support::__builtin_ia32_subborrow_u64;
// CHECK-NEXT: use slate_support::__builtin_ia32_addcarryx_u32;
// CHECK-NEXT: use slate_support::__builtin_ia32_addcarryx_u64;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdseed16_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdseed32_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdseed64_step;
// CHECK-NEXT: use slate_support::__builtin_ia32_rdtscp;
// CHECK-NEXT: use slate_support::__builtin_ia32_lzcnt_u16;
// CHECK-NEXT: use slate_support::__builtin_ia32_lzcnt_u64;
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _mm_stream_si64(__p: *mut (), __a: i64) {
// CHECK-NEXT:     unsafe { __builtin_ia32_movnti64(__p as *mut i64, __a) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __tzcnt_u16(__X: u16) -> u16 {
// CHECK-NEXT:     unsafe { __builtin_ia32_tzcnt_u16(__X) as u16 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __tzcnt_u32(__X: u32) -> u32 {
// CHECK-NEXT:     unsafe { __builtin_ia32_tzcnt_u32(__X) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __tzcnt_u64(__X: u64) -> u64 {
// CHECK-NEXT:     unsafe { __builtin_ia32_tzcnt_u64(__X) as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _pdep_u32(__X: u32, __Y: u32) -> u32 {
// CHECK-NEXT:     unsafe { __builtin_ia32_pdep_si(__X, __Y) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _pext_u32(__X: u32, __Y: u32) -> u32 {
// CHECK-NEXT:     unsafe { __builtin_ia32_pext_si(__X, __Y) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _pdep_u64(__X: u64, __Y: u64) -> u64 {
// CHECK-NEXT:     unsafe { __builtin_ia32_pdep_di(__X, __Y) as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _pext_u64(__X: u64, __Y: u64) -> u64 {
// CHECK-NEXT:     unsafe { __builtin_ia32_pext_di(__X, __Y) as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __lzcnt32(__X: u32) -> u32 {
// CHECK-NEXT:     unsafe { __builtin_ia32_lzcnt_u32(__X) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdrand")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdrand16_step(__p: *mut u16) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdrand16_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdrand")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdrand32_step(__p: *mut u32) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdrand32_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdrand")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdrand64_step(__p: *mut u64) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdrand64_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xsave")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _xsave(__p: *mut (), __m: u64) {
// CHECK-NEXT:     unsafe { __builtin_ia32_xsave(__p as *mut core::ffi::c_void, __m) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xsave")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _xrstor(__p: *mut (), __m: u64) {
// CHECK-NEXT:     unsafe { __builtin_ia32_xrstor(__p as *mut core::ffi::c_void, __m) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _subborrow_u32(__cf: u8, __x: u32, __y: u32, __p: *mut u32) -> u8 {
// CHECK-NEXT:     unsafe { __builtin_ia32_subborrow_u32(__cf, __x, __y, __p) as u8 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn _subborrow_u64(__cf: u8, __x: u64, __y: u64, __p: *mut u64) -> u8 {
// CHECK-NEXT:     unsafe { __builtin_ia32_subborrow_u64(__cf, __x, __y, __p) as u8 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "adx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _addcarryx_u32(__cf: u8, __x: u32, __y: u32, __p: *mut u32) -> u8 {
// CHECK-NEXT:     unsafe { __builtin_ia32_addcarryx_u32(__cf, __x, __y, __p) as u8 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "adx")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _addcarryx_u64(__cf: u8, __x: u64, __y: u64, __p: *mut u64) -> u8 {
// CHECK-NEXT:     unsafe { __builtin_ia32_addcarryx_u64(__cf, __x, __y, __p) as u8 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdseed")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdseed16_step(__p: *mut u16) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdseed16_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdseed")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdseed32_step(__p: *mut u32) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdseed32_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdseed")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn _rdseed64_step(__p: *mut u64) -> i32 {
// CHECK-NEXT:     unsafe { (__builtin_ia32_rdseed64_step(__p) as u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rdtscp(__A: *mut u32) -> u64 {
// CHECK-NEXT:     unsafe { __builtin_ia32_rdtscp(__A) as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn bit_counts(h: u16, w: u32, q: u64) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"tzcnt %u %u %llu\n".as_ptr(),
// CHECK-NEXT:             __tzcnt_u16(h) as i32,
// CHECK-NEXT:             __tzcnt_u32(w),
// CHECK-NEXT:             __tzcnt_u64(q),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lzcnt %u %u %llu\n".as_ptr(),
// CHECK-NEXT:             (__builtin_ia32_lzcnt_u16(h) as u16) as i32,
// CHECK-NEXT:             __lzcnt32(w),
// CHECK-NEXT:             __builtin_ia32_lzcnt_u64(q) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"tzcnt0 %u %u %llu\n".as_ptr(),
// CHECK-NEXT:             __tzcnt_u16(0u16) as i32,
// CHECK-NEXT:             __tzcnt_u32(0u32),
// CHECK-NEXT:             __tzcnt_u64(0u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "bmi2")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn deposit_extract(w: u32, q: u64) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"pdep %08x %016llx\n".as_ptr(),
// CHECK-NEXT:             _pdep_u32(w, 0xf0f0f0f0u32),
// CHECK-NEXT:             _pdep_u64(q, 0x00ff00ff00ff00ffu64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"pext %08x %016llx\n".as_ptr(),
// CHECK-NEXT:             _pext_u32(w, 0xff00ff00u32),
// CHECK-NEXT:             _pext_u64(q, 0xf0f0f0f0f0f0f0f0u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "adx")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn carries(a: u32, b: u64) {
// CHECK-NEXT:     let mut lo32: u32 = 0;
// CHECK-NEXT:     let mut lo64: u64 = 0;
// CHECK-NEXT:     let c1: u8 = unsafe {
// CHECK-NEXT:         _addcarryx_u32(1u8, a, 0xffffffffu32, core::ptr::addr_of_mut!(lo32))
// CHECK-NEXT:     };
// CHECK-NEXT:     let c2: u8 = unsafe { _addcarryx_u64(c1, b, 1u64, core::ptr::addr_of_mut!(lo64)) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addcarryx %u %08x %u %016llx\n".as_ptr(),
// CHECK-NEXT:             c1 as i32,
// CHECK-NEXT:             lo32,
// CHECK-NEXT:             c2 as i32,
// CHECK-NEXT:             lo64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let b1: u8 = _subborrow_u32(0u8, 0u32, a, core::ptr::addr_of_mut!(lo32));
// CHECK-NEXT:     let b2: u8 = _subborrow_u64(b1, b, b, core::ptr::addr_of_mut!(lo64));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"subborrow %u %08x %u %016llx\n".as_ptr(),
// CHECK-NEXT:             b1 as i32,
// CHECK-NEXT:             lo32,
// CHECK-NEXT:             b2 as i32,
// CHECK-NEXT:             lo64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "rdrand,rdseed")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn randoms() {
// CHECK-NEXT:     let mut h: u16 = 0;
// CHECK-NEXT:     let mut w: u32 = 0;
// CHECK-NEXT:     let mut q: u64 = 0;
// CHECK-NEXT:     let mut ok: i32 = 0;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while i < 100 && ok == 0 {
// CHECK-NEXT:         ok = unsafe {
// CHECK-NEXT:             _rdrand16_step(core::ptr::addr_of_mut!(h))
// CHECK-NEXT:                 & _rdrand32_step(core::ptr::addr_of_mut!(w))
// CHECK-NEXT:                 & _rdrand64_step(core::ptr::addr_of_mut!(q))
// CHECK-NEXT:         };
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("rdrand {}", ok);
// CHECK-NEXT:     ok = 0;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while i < 1000 && ok == 0 {
// CHECK-NEXT:         ok = unsafe {
// CHECK-NEXT:             _rdseed16_step(core::ptr::addr_of_mut!(h))
// CHECK-NEXT:                 & _rdseed32_step(core::ptr::addr_of_mut!(w))
// CHECK-NEXT:                 & _rdseed64_step(core::ptr::addr_of_mut!(q))
// CHECK-NEXT:         };
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("rdseed {}", ok);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn timestamps() {
// CHECK-NEXT:     let mut aux: u32 = 0xffffffff;
// CHECK-NEXT:     let first: u64 = unsafe { __slate_intrinsic_9e72945d5c6a2d09() };
// CHECK-NEXT:     let next: u64 = __rdtscp(core::ptr::addr_of_mut!(aux));
// CHECK-NEXT:     println!("rdtscp {} {}", (next >= first) as i32, (aux < 0x10000000) as i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn streams(w: *mut i32, q: *mut i64) {
// CHECK-NEXT:     unsafe { _mm_stream_si32(w as *mut (), 0x1234i32) };
// CHECK-NEXT:     unsafe { _mm_stream_si64(q as *mut (), 0x123456789i64) };
// CHECK-NEXT:     unsafe { __slate_intrinsic_b2ae1adafd1df521() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"movnti %x %llx\n".as_ptr(), *w, *q) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "xsave")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn save_restore() {
// CHECK-NEXT:     unsafe { _xsave(core::ptr::addr_of_mut!(area.0) as *mut (), 3u64) };
// CHECK-NEXT:     unsafe { _xrstor(core::ptr::addr_of_mut!(area.0) as *mut (), 3u64) };
// CHECK-NEXT:     println!("xsave {}", (unsafe { area.0[0] as i32 }) | 1);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut area: __SlateAlign64<[u8; 4096]> = __SlateAlign64(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     bit_counts(
// CHECK-NEXT:         (0x0100 * argc) as u16,
// CHECK-NEXT:         0x00080000u32.wrapping_mul(argc as u32),
// CHECK-NEXT:         0x0000010000000000u64.wrapping_mul(argc as u64),
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         deposit_extract(
// CHECK-NEXT:             0x12345678u32.wrapping_mul(argc as u32),
// CHECK-NEXT:             0x0123456789abcdefu64.wrapping_mul(argc as u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { carries(0x80000000u32.wrapping_mul(argc as u32), 0xffffffffffffffffu64) };
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("rdrand")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("rdseed") {
// CHECK-NEXT:         unsafe { randoms() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("rdrand 1\nrdseed 1");
// CHECK-NEXT:     }
// CHECK-NEXT:     timestamps();
// CHECK-NEXT:     let mut w: i32 = 0;
// CHECK-NEXT:     let mut q: i64 = 0;
// CHECK-NEXT:     streams(core::ptr::addr_of_mut!(w), core::ptr::addr_of_mut!(q));
// CHECK-NEXT:     unsafe { save_restore() };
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
