#include <stdio.h>

#define SHOW(x) printf("%s = %d\n", #x, (x))
#define NAME(x) #x
#define FIELD(p, name) ((p)->f_##name)
#define CAT(a, b) a##b
#define LOG(fmt, ...) printf(fmt, __VA_ARGS__)
#define SAY(...) printf(__VA_ARGS__)
#define ELIDE(fmt, ...) printf(fmt, ##__VA_ARGS__)
#define SUM3(...) sum3(__VA_ARGS__)
#define LIST(...) puts(#__VA_ARGS__)

struct pair {
    int f_left;
    int f_right;
};

static int sum3(int a, int b, int c) { return a + b + c; }

int main(void) {
    int value = 3;
    struct pair pair = {1, 2};
    struct pair *p = &pair;
    SHOW(value + 1);
    SHOW(value);
    puts(NAME(hello world));
    printf("%d %d\n", FIELD(p, left), FIELD(p, right));
    int CAT(my, var) = 5;
    printf("%d\n", myvar);
    LOG("%d %d\n", value, value * 2);
    LOG("%d\n", value);
    SAY("hello\n");
    SAY("%d\n", value);
    ELIDE("plain\n");
    ELIDE("%d\n", value);
    printf("%d\n", SUM3(1, 2, value));
    LIST(a, b,   c);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_stringify_variadic.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_stringify_variadic.c: [] 1 compiled
// CHECK-NEXT: total: 2 compiles across 2 targets
// CHECK-NEXT: unit macro_stringify_variadic: 25 items, 13 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 9 function-like, 8 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT:   inline no_statement_region: 2
// CHECK-NEXT:   macro CAT: 0 lifted, inline: no_statement_region 2
// CHECK-NEXT:   macro ELIDE: 4 lifted, inline:
// CHECK-NEXT:   macro FIELD: 4 lifted, inline:
// CHECK-NEXT:   macro LIST: 2 lifted, inline:
// CHECK-NEXT:   macro LOG: 4 lifted, inline:
// CHECK-NEXT:   macro NAME: 2 lifted, inline:
// CHECK-NEXT:   macro SAY: 4 lifted, inline:
// CHECK-NEXT:   macro SHOW: 4 lifted, inline:
// CHECK-NEXT:   macro SUM3: 2 lifted, inline:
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
// CHECK-NEXT: macro_rules! ELIDE {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         println!("plain");
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: macro_rules! ELIDE__2 {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         println!("{}", $__VA_ARGS__);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: macro_rules! LOG {
// CHECK-NEXT:     ($__VA_ARGS____0:expr, $__VA_ARGS__:expr) => {
// CHECK-NEXT:         println!("{} {}", $__VA_ARGS__, $__VA_ARGS____0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: macro_rules! LOG__2 {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         println!("{}", $__VA_ARGS__);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: macro_rules! SAY {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         println!("{}", $__VA_ARGS__);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: macro_rules! SAY__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         println!("hello");
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! ELIDE {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"plain\n".as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! ELIDE__2 {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), $__VA_ARGS__) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! LOG {
// CHECK-NEXT:     ($__VA_ARGS____0:expr, $__VA_ARGS__:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d\n".as_ptr(), $__VA_ARGS__, $__VA_ARGS____0)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! LOG__2 {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), $__VA_ARGS__) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! SAY {
// CHECK-NEXT:     ($__VA_ARGS__:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), $__VA_ARGS__) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! SAY__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"hello\n".as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     f_left: i32,
// CHECK-NEXT:     f_right: i32,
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
// CHECK-NEXT:     let value: i32 = 3;
// CHECK-NEXT:     let mut pair: pair = pair { f_left: 1, f_right: 2 };
// CHECK-NEXT:     let p: *mut pair = core::ptr::addr_of_mut!(pair);
// CHECK-NEXT:     SHOW!(value + 1);
// CHECK-NEXT:     SHOW__2!(value);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::puts(NAME!() as *const c_char) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d %d\n".as_ptr(), FIELD!(p), FIELD__2!(p)) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", FIELD!(p), FIELD__2!(p));
// CHECK-NEXT:     }
// CHECK-NEXT:     let myvar: i32 = 5;
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), myvar) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{}", myvar);
// CHECK-NEXT:     }
// CHECK-NEXT:     LOG!(value * 2, value);
// CHECK-NEXT:     LOG__2!(value);
// CHECK-NEXT:     SAY__2!();
// CHECK-NEXT:     SAY!(value);
// CHECK-NEXT:     ELIDE!();
// CHECK-NEXT:     ELIDE__2!(value);
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), SUM3!(1i32, 2i32, value)) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{}", SUM3!(1i32, 2i32, value));
// CHECK-NEXT:     }
// CHECK-NEXT:     LIST!();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum3(a: i32, b: i32, c: i32) -> i32 {
// CHECK-NEXT:     a + b + c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIELD {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).f_left }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIELD__2 {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).f_right }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! LIST {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::puts(c"a, b, c".as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! NAME {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         c"hello world".as_ptr() as *mut c_char
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%s = %d\n".as_ptr(),
// CHECK-NEXT:                 c"value + 1".as_ptr() as *mut c_char,
// CHECK-NEXT:                 $x,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%s = %d\n".as_ptr(),
// CHECK-NEXT:                 c"value".as_ptr() as *mut c_char,
// CHECK-NEXT:                 $x,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SUM3 {
// CHECK-NEXT:     ($__VA_ARGS____0:expr, $__VA_ARGS____1:expr, $__VA_ARGS__:expr) => {
// CHECK-NEXT:         sum3($__VA_ARGS____0, $__VA_ARGS____1, $__VA_ARGS__)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
