#include <stdio.h>

static long buffer[4] = {1, 2, 3, 4};

#define PREFETCH(op, address) __asm__ volatile("prfm " #op ", [%0]" : : "r"(address) : "memory")
#define BARRIER(op) __asm__ volatile("dmb " #op : : : "memory")
#define READ_SYSREG(reg)                                \
    ({                                                  \
        unsigned long value;                            \
        __asm__ volatile("mrs %0, " #reg : "=r"(value)); \
        value;                                          \
    })

static void pldl1keep(long *address) { PREFETCH(pldl1keep, address); }
static void ish(void) { BARRIER(ish); }
static unsigned long tpidr_el0(void) { return READ_SYSREG(tpidr_el0); }

int main(void) {
    pldl1keep(buffer);
    ish();
    printf("%ld %d\n", buffer[2], tpidr_el0() != 0);
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut buffer: [i64; 4] = [1, 2, 3, 4];
// CHECK-EMPTY:
// CHECK-NEXT: fn pldl1keep(address: *mut i64) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "prfm pldl1keep, [{0:x}]",
// CHECK-NEXT:             in(reg) address,
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn ish() {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!("dmb ish", options(nostack, preserves_flags));
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tpidr_el0() -> u64 {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: u64;
// CHECK-NEXT:     let mut value: u64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mrs {0:x}, tpidr_el0",
// CHECK-NEXT:             lateout(reg) value,
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] = value;
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     pldl1keep(core::ptr::addr_of_mut!(buffer) as *mut i64);
// CHECK-NEXT:     ish();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%ld %d\n".as_ptr(), buffer[2], (tpidr_el0() != 0) as i32)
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
