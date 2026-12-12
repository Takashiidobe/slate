#include <stdio.h>

#define EFAULT 14

static int fault_code(void) {
    int ret;
    __asm__ volatile("mov %w0, %w[err]" : "=r"(ret) : [err] "Ir"(-EFAULT));
    return ret;
}

static long wide_add(long x) {
    long ret;
    __asm__("add %x0, %x1, %x[k]" : "=r"(ret) : "r"(x), [k] "I"(42));
    return ret;
}

static int narrow_add(int x) {
    int ret;
    __asm__("add %w0, %w1, %w2" : "=r"(ret) : "r"(x), "Ir"(7));
    return ret;
}

static int zero_move(void) {
    int ret = 5;
    __asm__("mov %w0, %w1" : "=r"(ret) : "Ir"(0));
    return ret;
}

int main(void) {
    printf("%d %ld %d %d\n", fault_code(), wide_add(100), narrow_add(3), zero_move());
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn fault_code() -> i32 {
// CHECK-NEXT:     let mut ret: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {0:w}, {1}",
// CHECK-NEXT:             lateout(reg) ret,
// CHECK-NEXT:             const -14i32,
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn wide_add(x: i64) -> i64 {
// CHECK-NEXT:     let mut ret: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "add {0:x}, {1:x}, {2}",
// CHECK-NEXT:             lateout(reg) ret,
// CHECK-NEXT:             in(reg) x,
// CHECK-NEXT:             const 42i32,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn narrow_add(x: i32) -> i32 {
// CHECK-NEXT:     let mut ret: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "add {0:w}, {1:w}, {2}",
// CHECK-NEXT:             lateout(reg) ret,
// CHECK-NEXT:             in(reg) x,
// CHECK-NEXT:             const 7i32,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn zero_move() -> i32 {
// CHECK-NEXT:     let mut ret: i32 = 5;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov {0:w}, wzr",
// CHECK-NEXT:             lateout(reg) ret,
// CHECK-NEXT:             options(pure, nomem, nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %ld %d %d\n".as_ptr(),
// CHECK-NEXT:             fault_code(),
// CHECK-NEXT:             wide_add(100i64),
// CHECK-NEXT:             narrow_add(3i32),
// CHECK-NEXT:             zero_move(),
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
