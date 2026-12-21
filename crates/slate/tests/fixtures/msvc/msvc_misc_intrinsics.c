// { dg-options "/Zc:preprocessor" }
#if defined(_M_IX86) || defined(_M_X64) || defined(_M_ARM64)
#include <intrin.h>
#include <stdint.h>

static int never_run_traps(int x) {
  if (x == 12345) {
    __debugbreak();
  }
  if (x == 54321) {
    __fastfail(7);
  }
  return x == 99999 ? (__fastfail(3), 0) : 1;
}

static __declspec(noreturn) void fail_helper(unsigned int code) {
  __fastfail(code);
}

static int check_bits(uint32_t v) {
  if (__popcnt(0) != 0 || __popcnt(0xffffffffu) != 32 || __popcnt(v) != 3)
    return 1;
  if (__popcnt16(0) != 0 || __popcnt16(0xffffu) != 16 || __popcnt16((uint16_t)v) != 2)
    return 2;
#if defined(_M_IX86) || defined(_M_X64)
  if (__lzcnt(0) != 32 || __lzcnt(1) != 31 || __lzcnt(0x80000000u) != 0 || __lzcnt(v) != 12)
    return 3;
  if (__lzcnt16(0) != 16 || __lzcnt16(1) != 15 || __lzcnt16(0x8000u) != 0 || __lzcnt16((uint16_t)v) != 7)
    return 4;
#endif
#if defined(_M_X64) || defined(_M_ARM64)
  if (__popcnt64(0) != 0 || __popcnt64(0xffffffffffffffffULL) != 64 || __popcnt64(0x100000000ULL | v) != 4)
    return 5;
#endif
#ifdef _M_X64
  if (__lzcnt64(0) != 64 || __lzcnt64(1) != 63 || __lzcnt64(0x8000000000000000ULL) != 0 || __lzcnt64(0x100000000ULL | v) != 31)
    return 6;
#endif
  return 0;
}

static int check_barriers_and_teb(void) {
  int slot = 1;
  _ReadWriteBarrier();
  slot += 2;
  _ReadBarrier();
  slot += 4;
  _WriteBarrier();
  if (slot != 7)
    return 1;
#ifdef _M_X64
  uint64_t teb = __readgsqword(0x30);
  if (teb == 0 || *(const uint64_t *)(teb + 0x30) != teb)
    return 2;
#endif
#ifdef _M_IX86
  uint32_t teb = __readfsdword(0x18);
  if (teb == 0 || *(const uint32_t *)(teb + 0x18) != teb)
    return 2;
#endif
  return 0;
}
#endif

int main(void) {
#if defined(_M_IX86) || defined(_M_X64) || defined(_M_ARM64)
  volatile int x = 0;
  if (x == 77777)
    fail_helper(9);
  if (check_bits(0x00080101u) != 0)
    return 1;
  if (check_barriers_and_teb() != 0)
    return 2;
  if (never_run_traps(x) != 1)
    return 3;
#endif
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor" }
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn never_run_traps(x: i32) -> i32 {
// CHECK-NEXT:     if x == 12345 {
// CHECK-NEXT:         {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::asm!("int3", options(nostack, preserves_flags));
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     if x == 54321 {
// CHECK-NEXT:         {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::asm!(
// CHECK-NEXT:                     "int 0x29",
// CHECK-NEXT:                     in("ecx") 7u32,
// CHECK-NEXT:                     options(noreturn, nomem, nostack),
// CHECK-NEXT:                 );
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     if x == 99999 {
// CHECK-NEXT:         {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::asm!(
// CHECK-NEXT:                     "int 0x29",
// CHECK-NEXT:                     in("ecx") 3u32,
// CHECK-NEXT:                     options(noreturn, nomem, nostack),
// CHECK-NEXT:                 );
// CHECK-NEXT:             }
// CHECK-NEXT:         };
// CHECK-NEXT:         0i32
// CHECK-NEXT:     } else {
// CHECK-NEXT:         1
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fail_helper(code: u32) {
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "int 0x29",
// CHECK-NEXT:                 in("ecx") code as u32,
// CHECK-NEXT:                 options(noreturn, nomem, nostack),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check_bits(v: u32) -> i32 {
// CHECK-NEXT:     if (0u32.count_ones() as u32) != 0 || (0xffffffffu32.count_ones() as u32) != 32
// CHECK-NEXT:         || (v.count_ones() as u32) != 3 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     if ((0u16.count_ones() as u16) as i32) != 0
// CHECK-NEXT:         || ((0xffffu16.count_ones() as u16) as i32) != 16
// CHECK-NEXT:         || (((v as u16).count_ones() as u16) as i32) != 2 {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     if (0u32.leading_zeros() as u32) != 32 || (1u32.leading_zeros() as u32) != 31
// CHECK-NEXT:         || (0x80000000u32.leading_zeros() as u32) != 0
// CHECK-NEXT:         || (v.leading_zeros() as u32) != 12 {
// CHECK-NEXT:         return 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     if ((0u16.leading_zeros() as u16) as i32) != 16
// CHECK-NEXT:         || ((1u16.leading_zeros() as u16) as i32) != 15
// CHECK-NEXT:         || ((0x8000u16.leading_zeros() as u16) as i32) != 0
// CHECK-NEXT:         || (((v as u16).leading_zeros() as u16) as i32) != 7 {
// CHECK-NEXT:         return 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     if (0u64.count_ones() as u64) != 0
// CHECK-NEXT:         || (0xffffffffffffffffu64.count_ones() as u64) != 64
// CHECK-NEXT:         || ((0x100000000 | (v as u64)).count_ones() as u64) != 4 {
// CHECK-NEXT:         return 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     if (0u64.leading_zeros() as u64) != 64 || (1u64.leading_zeros() as u64) != 63
// CHECK-NEXT:         || (0x8000000000000000u64.leading_zeros() as u64) != 0
// CHECK-NEXT:         || ((0x100000000 | (v as u64)).leading_zeros() as u64) != 31 {
// CHECK-NEXT:         return 6;
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check_barriers_and_teb() -> i32 {
// CHECK-NEXT:     let mut slot: i32 = 1;
// CHECK-NEXT:     core::sync::atomic::compiler_fence(core::sync::atomic::Ordering::SeqCst);
// CHECK-NEXT:     slot += 2;
// CHECK-NEXT:     core::sync::atomic::compiler_fence(core::sync::atomic::Ordering::SeqCst);
// CHECK-NEXT:     slot += 4;
// CHECK-NEXT:     core::sync::atomic::compiler_fence(core::sync::atomic::Ordering::SeqCst);
// CHECK-NEXT:     if slot != 7 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let teb: u64 = {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "mov {0}, qword ptr gs:[{1}]",
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 in(reg) 0x30u64,
// CHECK-NEXT:                 options(readonly, nostack, preserves_flags),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     if teb == 0 || (unsafe { *(teb.wrapping_add(0x30) as *const u64) }) != teb {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let x: i32 = 0;
// CHECK-NEXT:     if (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(x)) }) == 77777 {
// CHECK-NEXT:         fail_helper(9);
// CHECK-NEXT:         unsafe { core::hint::unreachable_unchecked() };
// CHECK-NEXT:     }
// CHECK-NEXT:     if check_bits(0x00080101) != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     if check_barriers_and_teb() != 0 {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     if never_run_traps(unsafe { core::ptr::read_volatile(core::ptr::addr_of!(x)) })
// CHECK-NEXT:         != 1 {
// CHECK-NEXT:         return 3;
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
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
