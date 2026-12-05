#include <stdio.h>

static long total;

#define NONZERO(c) ((c) != 0)
#define COUNT(c) do { if (NONZERO(c)) total += 1; } while (0)
#define WIDE(x) (total += (long)sizeof(long) * (x))
#define TRY_CLEAR(p) do { if (p) *(p) = 0; } while (0)

static void counts(int i, long l, unsigned char c) {
    COUNT(i);
    COUNT(l);
    COUNT(c);
    printf("%d %d\n", NONZERO(i), NONZERO(l));
}

static void widths(int i, short s) {
    WIDE(i);
    WIDE(s);
}

static void clears(int *ip, long *lp) {
    TRY_CLEAR(ip);
    TRY_CLEAR(lp);
}

int main(void) {
    int a = 5;
    long b = 7;
    counts(1, 0, 3);
    widths(2, 3);
    clears(&a, &b);
    clears(0, 0);
    printf("%ld %d %ld\n", total > 0 ? 1L : 0L, a, b);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_identical_templates.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_identical_templates.c: [] 1 compiled
// CHECK-NEXT: total: 2 compiles across 2 targets
// CHECK-NEXT: unit macro_identical_templates: 20 items, 3 gated, 1 duplicated functions
// CHECK-NEXT:   duplicated fn:clears: 2 variants
// CHECK-NEXT:   spliced fn:counts: 2 variants
// CHECK-NEXT: macros: 4 function-like, 4 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT:   macro COUNT: 6 lifted, inline:
// CHECK-NEXT:   macro NONZERO: 10 lifted, inline:
// CHECK-NEXT:   macro TRY_CLEAR: 4 lifted, inline:
// CHECK-NEXT:   macro WIDE: 4 lifted, inline:
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: fn clears(ip: Option<&mut i32>, lp: Option<&mut i64>) {
// CHECK-NEXT:     let mut ip = ip;
// CHECK-NEXT:     let mut lp = lp;
// CHECK-NEXT:     TRY_CLEAR!(
// CHECK-NEXT:         ip.as_deref_mut().map_or(core::ptr::null_mut::<i32>(), |ip| ip as *mut i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     TRY_CLEAR!(
// CHECK-NEXT:         lp.as_deref_mut().map_or(core::ptr::null_mut::<i64>(), |lp| lp as *mut i64)
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: fn clears(ip: Option<&mut i32>, lp: Option<&mut i32>) {
// CHECK-NEXT:     let mut ip = ip;
// CHECK-NEXT:     let mut lp = lp;
// CHECK-NEXT:     TRY_CLEAR!(
// CHECK-NEXT:         ip.as_deref_mut().map_or(core::ptr::null_mut::<i32>(), |ip| ip as *mut i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     TRY_CLEAR!(
// CHECK-NEXT:         lp.as_deref_mut().map_or(core::ptr::null_mut::<i32>(), |lp| lp as *mut i32)
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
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
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: i32 = 5;
// CHECK-NEXT:     let mut b: c_long = 7;
// CHECK-NEXT:     counts(1i32, 0 as c_long, 3u8);
// CHECK-NEXT:     widths(2i32, 3i16);
// CHECK-NEXT:     clears(Some(&mut a), Some(&mut b));
// CHECK-NEXT:     clears(None, None);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%ld %d %ld\n".as_ptr(), (total > 0) as c_long, a, b)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn counts(i: i32, l: c_long, c: u8) {
// CHECK-NEXT:     COUNT!(i);
// CHECK-NEXT:     COUNT!(l);
// CHECK-NEXT:     COUNT__2!(c);
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 NONZERO!(i) as i32,
// CHECK-NEXT:                 NONZERO!(l) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", NONZERO!(i) as i32, NONZERO!(l) as i32);
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn widths(i: i32, s: i16) {
// CHECK-NEXT:     WIDE!(i);
// CHECK-NEXT:     WIDE!(s);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! COUNT {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         if NONZERO!($c) {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 total += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! COUNT__2 {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         if NONZERO__2!($c) {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 total += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! NONZERO {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         ($c) != 0
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! NONZERO__2 {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         (($c) as i32) != 0
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! TRY_CLEAR {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         if !$p.is_null() {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *$p = 0;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WIDE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             total += (core::mem::size_of::<c_long>() as c_long) * (($x) as c_long);
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut total: c_long = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
