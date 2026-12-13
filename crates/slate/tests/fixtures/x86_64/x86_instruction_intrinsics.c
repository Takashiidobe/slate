#include <immintrin.h>
#include <stdio.h>

__attribute__((target("sse4.2"))) static unsigned long long crc32_probe(void) {
  unsigned int crc = _mm_crc32_u8(0u, 0x12u);
  crc              = _mm_crc32_u16(crc, 0x3456u);
  crc              = _mm_crc32_u32(crc, 0x789abcdeu);
  return _mm_crc32_u64(crc, 0x123456789abcdef0ull);
}

int main(void) {
  unsigned int auxiliary = 0;
  __builtin_ia32_pause();
  __builtin_ia32_lfence();
  unsigned long long first = __builtin_ia32_rdtsc();
  __builtin_ia32_mfence();
  unsigned long long second = __builtin_ia32_rdtscp(&auxiliary);
  __builtin_ia32_sfence();
  printf("%d %d %llu\n", first != 0, second >= first, crc32_probe());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.x86.sse2.lfence"]
// CHECK-NEXT:     fn __slate_intrinsic_6f7c5327cf9e8272();
// CHECK-NEXT:     #[link_name = "llvm.x86.sse2.mfence"]
// CHECK-NEXT:     fn __slate_intrinsic_9ae5c42efd200fe6();
// CHECK-NEXT:     #[link_name = "llvm.x86.rdtsc"]
// CHECK-NEXT:     fn __slate_intrinsic_9e72945d5c6a2d09() -> u64;
// CHECK-NEXT:     #[link_name = "llvm.x86.sse.sfence"]
// CHECK-NEXT:     fn __slate_intrinsic_b2ae1adafd1df521();
// CHECK-NEXT:     #[link_name = "llvm.x86.sse2.pause"]
// CHECK-NEXT:     fn __slate_intrinsic_cf7232a07549d448();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::__builtin_ia32_rdtscp;
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sse4.2")]
// CHECK-NEXT: unsafe fn crc32_probe() -> u64 {
// CHECK-NEXT:     let mut crc: u32 = unsafe { core::arch::x86_64::_mm_crc32_u8(0u32, 0x12u8) };
// CHECK-NEXT:     crc = unsafe { core::arch::x86_64::_mm_crc32_u16(crc, 0x3456u16) };
// CHECK-NEXT:     crc = unsafe { core::arch::x86_64::_mm_crc32_u32(crc, 0x789abcdeu32) };
// CHECK-NEXT:     unsafe { core::arch::x86_64::_mm_crc32_u64(crc as u64, 0x123456789abcdef0u64) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut auxiliary: u32 = 0;
// CHECK-NEXT:     unsafe { __slate_intrinsic_cf7232a07549d448() };
// CHECK-NEXT:     unsafe { __slate_intrinsic_6f7c5327cf9e8272() };
// CHECK-NEXT:     let first: u64 = unsafe { __slate_intrinsic_9e72945d5c6a2d09() };
// CHECK-NEXT:     unsafe { __slate_intrinsic_9ae5c42efd200fe6() };
// CHECK-NEXT:     let second: u64 = unsafe {
// CHECK-NEXT:         __builtin_ia32_rdtscp(core::ptr::addr_of_mut!(auxiliary)) as u64
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { __slate_intrinsic_b2ae1adafd1df521() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %llu\n".as_ptr(),
// CHECK-NEXT:             (first != 0) as i32,
// CHECK-NEXT:             (second >= first) as i32,
// CHECK-NEXT:             crc32_probe(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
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
