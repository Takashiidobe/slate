#include <stdio.h>

static int calls;

static int bump(void) {
    return ++calls;
}

#ifdef ALPHA
#define TRACE(x) printf x
#define NOTE(n) do { if ((n) > 2) return (n); } while (0)
#define COUNT_UP(v) ((v) += 3)
#else
#define COUNT_UP(v)
#define TRACE(x)
#define NOTE(n)
#endif

#define TRACE_PAIR(a, b) do { TRACE(("pair %d\n", (a))); TRACE(("pair %d\n", (b))); } while (0)

#ifdef BETA
#define ONLY_BETA(x) printf("beta %d\n", (x))
#else
#define ONLY_BETA(x)
#endif

static int traced(int n) {
    int seen = n * 2;
    COUNT_UP(seen);
    TRACE_PAIR(n, seen);
    TRACE(("traced %d %d\n", n, bump()));
    NOTE(n);
#ifdef GAMMA
    ONLY_BETA(seen);
#endif
    TRACE(("seen %d\n", seen));
    return seen + 1;
}

int main(void) {
    int total = 0;
    for (int i = 0; i < 5; i++)
        total += traced(i);
    printf("%d %d\n", total, calls);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 4 compiles
// CHECK-NEXT:   macro_empty_variants.c: [alpha,beta,gamma] 6 compiled
// CHECK-NEXT:     2 assignments preprocess like a compiled one
// CHECK-NEXT: target windows-x86_64: 4 compiles
// CHECK-NEXT:   macro_empty_variants.c: [alpha,beta,gamma] 6 compiled
// CHECK-NEXT:     2 assignments preprocess like a compiled one
// CHECK-NEXT: total: 8 compiles across 2 targets
// CHECK-NEXT: unit macro_empty_variants: 18 items, 13 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:traced: 3 variants
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 5 function-like, 4 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT:   inline empty_expansion: 28
// CHECK-NEXT:   macro COUNT_UP: 4 lifted, inline: empty_expansion 4
// CHECK-NEXT:   macro NOTE: 4 lifted, inline: empty_expansion 4
// CHECK-NEXT:   macro ONLY_BETA: 0 lifted, inline: empty_expansion 4
// CHECK-NEXT:   macro TRACE: 16 lifted, inline: empty_expansion 16
// CHECK-NEXT:   macro TRACE_PAIR: 8 lifted, inline:
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         println!("seen {}", $x);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE_PAIR {
// CHECK-NEXT:     ($a:expr, $b:expr) => {
// CHECK-NEXT:         TRACE__2!($a);
// CHECK-NEXT:         TRACE__2!($b);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE__2 {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         println!("pair {}", $x);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE__3 {
// CHECK-NEXT:     ($x__0:expr, $x:expr) => {
// CHECK-NEXT:         println!("traced {} {}", $x, $x__0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"pair %d\n".as_ptr(), $x) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE_PAIR {
// CHECK-NEXT:     ($a:expr, $b:expr) => {
// CHECK-NEXT:         TRACE!($a);
// CHECK-NEXT:         TRACE!($b);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE__2 {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"seen %d\n".as_ptr(), $x) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT: macro_rules! TRACE__3 {
// CHECK-NEXT:     ($x__0:expr, $x:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"traced %d %d\n".as_ptr(), $x, $x__0) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(feature = "alpha")]
// CHECK-NEXT: macro_rules! COUNT_UP {
// CHECK-NEXT:     ($v:expr) => {
// CHECK-NEXT:         $v += 3;
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(feature = "alpha")]
// CHECK-NEXT: macro_rules! NOTE {
// CHECK-NEXT:     ($n:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             if ($n) > 2 {
// CHECK-NEXT:                 return $n;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(unix, feature = "alpha"), all(windows, feature = "alpha"))))]
// CHECK-NEXT: macro_rules! TRACE_PAIR {
// CHECK-NEXT:     ($($tokens:tt)*) => {};
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(unix, feature = "alpha"), all(windows, feature = "alpha"))))]
// CHECK-NEXT: macro_rules! TRACE__3 {
// CHECK-NEXT:     ($($tokens:tt)*) => {};
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(feature = "alpha"))]
// CHECK-NEXT: macro_rules! COUNT_UP {
// CHECK-NEXT:     ($($tokens:tt)*) => {};
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(feature = "alpha"))]
// CHECK-NEXT: macro_rules! NOTE {
// CHECK-NEXT:     ($($tokens:tt)*) => {};
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: use core::ffi::c_char;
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
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0i32..5i32 {
// CHECK-NEXT:         total += traced(i);
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d %d\n".as_ptr(), total, calls) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", total, unsafe { calls });
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn traced(n: i32) -> i32 {
// CHECK-NEXT:     #[cfg(feature = "alpha")]
// CHECK-NEXT:     let mut seen: i32 = n * 2;
// CHECK-NEXT:     COUNT_UP!(seen);
// CHECK-NEXT:     TRACE_PAIR!(n, seen);
// CHECK-NEXT:     TRACE__3!(bump(), n);
// CHECK-NEXT:     NOTE!(n);
// CHECK-NEXT:     #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         TRACE!(seen);
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         TRACE__2!(seen);
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(not(feature = "alpha"))]
// CHECK-NEXT:     let seen: i32 = n * 2;
// CHECK-NEXT:     seen + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
