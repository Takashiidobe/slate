// merge-sources: units/assert_templates_ndebug.c
#include <assert.h>
#include <stdio.h>
#include "units/assert_templates.h"

int ndebug_unit(int n);

#define CHECK(x) assert((x) > 0)
#define CHECK_TEXT(x) assert((x) > 0 && "must be positive")
#define FORWARD(x) assert(x)
#define IS_POSITIVE(x) ((x) > 0)
#ifdef EXTRA
#define LIMIT 10
#else
#define LIMIT 20
#endif

static int kind(int n) {
    switch (n) {
    case 1:
        return 10;
    default:
        assert(!"unknown kind");
    }
    return 0;
}

int main(void) {
    int n = 3;
    CHECK(n);
    CHECK(n + 1);
    CHECK_TEXT(n);
    CHECK_TEXT(n + 2);
    FORWARD(n > 1);
    FORWARD(n && "forwarded");
    assert(IS_POSITIVE(n));
    assert(IS_POSITIVE(n + 1) && "positive");
    assert(n < LIMIT);
    printf("%d %d %d\n", kind(1), checked(n), ndebug_unit(0));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 2 compiles
// CHECK-NEXT:   assert_templates.c: [] 1 compiled
// CHECK-NEXT:   units/assert_templates_ndebug.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 2 compiles
// CHECK-NEXT:   assert_templates.c: [] 1 compiled
// CHECK-NEXT:   units/assert_templates_ndebug.c: [] 1 compiled
// CHECK-NEXT: total: 4 compiles across 2 targets
// CHECK-NEXT: unit assert_templates: 14 items, 3 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: unit assert_templates_ndebug: 4 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: macros: 5 function-like, 5 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT:   inline inside_argument: 2
// CHECK-NEXT:   macro CHECK: 4 lifted, inline:
// CHECK-NEXT:   macro CHECK_TEXT: 4 lifted, inline:
// CHECK-NEXT:   macro FORWARD: 4 lifted, inline:
// CHECK-NEXT:   macro HEADER_CHECK: 4 lifted, inline:
// CHECK-NEXT:   macro IS_POSITIVE: 2 lifted, inline: inside_argument 2
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 2 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file assert_templates_ndebug.rs
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn ndebug_unit(n: i32) -> i32 {
// CHECK-NEXT:     checked(n)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn checked(n: i32) -> i32 {
// CHECK-NEXT:     debug_assert!(n > 0);
// CHECK-NEXT:     HEADER_CHECK!(n);
// CHECK-NEXT:     n + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! HEADER_CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         debug_assert!(($x) > 0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: const LIMIT: i32 = 20i32;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: macro_rules! IS_POSITIVE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         ($x) > 0
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "assert_templates_ndebug.rs"]
// CHECK-NEXT: mod __slate_unit_assert_templates_ndebug;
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
// CHECK-NEXT: //! merge-sources: units/assert_templates_ndebug.c
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let n: i32 = 3;
// CHECK-NEXT:     CHECK!(n);
// CHECK-NEXT:     CHECK!(n + 1);
// CHECK-NEXT:     CHECK_TEXT!(n);
// CHECK-NEXT:     CHECK_TEXT!(n + 2);
// CHECK-NEXT:     FORWARD!(n > 1);
// CHECK-NEXT:     FORWARD!(n != 0 && !(c"forwarded".as_ptr() as *mut c_char).is_null());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         assert!(IS_POSITIVE!(n));
// CHECK-NEXT:         assert!(IS_POSITIVE!(n + 1), "positive");
// CHECK-NEXT:         assert!(n < LIMIT);
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d %d\n".as_ptr(),
// CHECK-NEXT:                 kind(1i32),
// CHECK-NEXT:                 checked(n),
// CHECK-NEXT:                 ndebug_unit(0i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         assert!(n > 0);
// CHECK-NEXT:         assert!(n + 1 > 0, "positive");
// CHECK-NEXT:         assert!(n < 20);
// CHECK-NEXT:         println!("{} {} {}", kind(1i32), checked(n), unsafe { ndebug_unit(0i32) });
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn checked(n: i32) -> i32 {
// CHECK-NEXT:     assert!(n > 0);
// CHECK-NEXT:     HEADER_CHECK!(n);
// CHECK-NEXT:     n + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn kind(n: i32) -> i32 {
// CHECK-NEXT:     match n {
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             panic!("unknown kind");
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) > 0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK_TEXT {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) > 0, "must be positive");
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FORWARD {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!($x);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! HEADER_CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) > 0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn ndebug_unit([[ARG_0:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
