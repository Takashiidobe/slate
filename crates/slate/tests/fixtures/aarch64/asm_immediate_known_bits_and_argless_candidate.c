// { dg-options "-O2" }
#include <stdbool.h>
#include <stdio.h>

bool use_ng = true;

__attribute__((noinline, pure)) static bool lpa2_enabled(void) {
    return use_ng;
}

#define MAYBE_NG (use_ng ? 2048UL : 0UL)
#define MAYBE_SHARED (lpa2_enabled() ? 0UL : 0x300UL)
#define PROT (3UL | MAYBE_NG | MAYBE_SHARED | (1UL << 54) | (1UL << 6))
#define INDEX(prot) (((((prot) >> 54) & 1) << 1) | (((prot) >> 6) & 1))

static long permissions(void) {
    long out;
    __asm__("mov %0, %1" : "=r"(out) : "i"((0x5UL & 0xfUL) << (INDEX(PROT) * 4)));
    return out;
}

static inline __attribute__((always_inline)) bool cap_possible(const unsigned int cap) {
    return cap != 7;
}

static inline __attribute__((always_inline)) bool has_cap(const unsigned long cap) {
    if (!cap_possible(cap))
        return false;
    __asm__ goto("b %l[yes]\n\t// cap %0" : : "i"(cap) : : yes);
    return false;
yes:
    return true;
}

static inline __attribute__((always_inline)) bool finalized(void) {
    return has_cap(0);
}

static inline __attribute__((always_inline)) bool final_cap(int num) {
    if (finalized())
        return has_cap(num);
    return false;
}

static inline bool dead_cap_path(void) {
    return 0 && final_cap(2);
}

int main(void) {
    printf("%#lx %d %d %d\n", permissions(), final_cap(3), final_cap(7), dead_cap_path());
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-O2" }
// CHECK-NEXT: static mut use_ng: bool = true;
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn lpa2_enabled() -> bool {
// CHECK-NEXT:     unsafe { use_ng }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn permissions() -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {0:x}, {1}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             const 20480u64,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn cap_possible(cap: u32) -> bool {
// CHECK-NEXT:     cap != 7
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn has_cap__const1(cap: u64) -> bool {
// CHECK-NEXT:     if !cap_possible(cap as u32) {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "b {0}\n\t// cap 0",
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn has_cap__const2(cap: u64) -> bool {
// CHECK-NEXT:     if !cap_possible(cap as u32) {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "b {1}\n\t// cap {0}",
// CHECK-NEXT:             const 2u64,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn has_cap__const3(cap: u64) -> bool {
// CHECK-NEXT:     if !cap_possible(cap as u32) {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "b {1}\n\t// cap {0}",
// CHECK-NEXT:             const 3u64,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn has_cap__const4(cap: u64) -> bool {
// CHECK-NEXT:     if !cap_possible(cap as u32) {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "b {1}\n\t// cap {0}",
// CHECK-NEXT:             const 7u64,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn finalized() -> bool {
// CHECK-NEXT:     has_cap__const1(0u64)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn final_cap__const5(num: i32) -> bool {
// CHECK-NEXT:     if finalized() {
// CHECK-NEXT:         return has_cap__const2(num as u64);
// CHECK-NEXT:     }
// CHECK-NEXT:     false
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn final_cap__const6(num: i32) -> bool {
// CHECK-NEXT:     if finalized() {
// CHECK-NEXT:         return has_cap__const3(num as u64);
// CHECK-NEXT:     }
// CHECK-NEXT:     false
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn final_cap__const7(num: i32) -> bool {
// CHECK-NEXT:     if finalized() {
// CHECK-NEXT:         return has_cap__const4(num as u64);
// CHECK-NEXT:     }
// CHECK-NEXT:     false
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dead_cap_path() -> bool {
// CHECK-NEXT:     false && final_cap__const5(2i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%#lx %d %d %d\n".as_ptr(),
// CHECK-NEXT:             permissions(),
// CHECK-NEXT:             final_cap__const6(3i32) as i32,
// CHECK-NEXT:             final_cap__const7(7i32) as i32,
// CHECK-NEXT:             dead_cap_path() as i32,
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
