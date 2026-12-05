// merge-extra-targets: darwin-x86_64 x86_64-apple-darwin clang
#define _LARGEFILE64_SOURCE 1
#include <stdio.h>
#ifndef _WIN32
#include <sys/types.h>
#include <unistd.h>
#endif

#if defined(_WIN32)
#define file_off __int64
#elif defined(__GLIBC__)
#define file_off off64_t
#else
#define file_off off_t
#endif

struct cursor {
    unsigned have;
    file_off pos;
    file_off start;
};

static file_off advance(struct cursor *cursor, file_off by) {
    file_off next = cursor->pos + by;
    cursor->pos = next;
    return next - cursor->start;
}

int main(void) {
    struct cursor cursor = {0, 10, 4};
    file_off moved = advance(&cursor, 5);
    printf("%lld %lld\n", (long long)moved, (long long)cursor.pos);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target darwin-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias.c: [] 1 compiled
// CHECK-NEXT: total: 3 compiles across 3 targets
// CHECK-NEXT: unit macro_type_alias: 12 items, 6 gated, 0 duplicated functions
// CHECK-NEXT:   hoisted fn:advance: 3 variants
// CHECK-NEXT:   spliced record:cursor: 3 variants
// CHECK-NEXT:   spliced fn:__slate_main: 3 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_env = "gnu")]
// CHECK-NEXT: type file_off = off64_t;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_os = "macos")]
// CHECK-NEXT: type file_off = off_t;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: type file_off = i64;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct cursor {
// CHECK-NEXT:     have: u32,
// CHECK-NEXT:     pos: file_off,
// CHECK-NEXT:     start: file_off,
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
// CHECK-NEXT: //! merge-extra-targets: darwin-x86_64 x86_64-apple-darwin clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "macos"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     #[cfg(target_os = "macos")]
// CHECK-NEXT:     let mut cursor: cursor = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: cursor = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].have = 0u32;
// CHECK-NEXT:         [[T_0]].pos = 10 as off_t;
// CHECK-NEXT:         [[T_0]].start = 4 as off_t;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     #[cfg(target_os = "macos")]
// CHECK-NEXT:     let moved: off_t = advance(&mut cursor, 5 as off_t);
// CHECK-NEXT:     #[cfg(target_env = "gnu")]
// CHECK-NEXT:     let mut cursor: cursor = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: cursor = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].have = 0u32;
// CHECK-NEXT:         [[T_1]].pos = 10 as off64_t;
// CHECK-NEXT:         [[T_1]].start = 4 as off64_t;
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     #[cfg(target_env = "gnu")]
// CHECK-NEXT:     let moved: off64_t = advance(&mut cursor, 5 as off64_t);
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let mut cursor: cursor = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: cursor = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].have = 0u32;
// CHECK-NEXT:         [[T_2]].pos = 10i64;
// CHECK-NEXT:         [[T_2]].start = 4i64;
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let moved: i64 = advance(&mut cursor, 5i64);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lld %lld\n".as_ptr(),
// CHECK-NEXT:                 moved as i64,
// CHECK-NEXT:                 cursor.pos as i64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%lld %lld\n".as_ptr(), moved, cursor.pos) };
// CHECK-NEXT:     }
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn advance(cursor: &mut cursor, by: file_off) -> file_off {
// CHECK-NEXT:     let next: file_off = (*cursor).pos + by;
// CHECK-NEXT:     (*cursor).pos = next;
// CHECK-NEXT:     return next - (*cursor).start;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: #[cfg(target_env = "gnu")]
// CHECK-NEXT: use slate_support::off64_t;
// CHECK-NEXT: #[cfg(target_os = "macos")]
// CHECK-NEXT: use slate_support::off_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
