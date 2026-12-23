// merge-extra-targets: linux-i686 i686-unknown-linux-gnu clang
#include <stddef.h>
#include <stdio.h>

static size_t calls;

static size_t read_items(size_t length) {
    calls++;
    return length * 2;
}

static size_t full_items(size_t size, size_t length) {
    return length ? read_items(length) / size : 0;
}

static size_t kept(size_t size, size_t length) {
    return (length ? read_items(length) / size : 0) + (read_items(1), 1);
}

int main(void) {
    printf("%zu %zu\n", full_items(4, 0), full_items(4, 6));
    printf("%zu %zu\n", kept(4, 0), kept(4, 6));
    printf("calls %zu\n", calls);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-i686: 1 compiles
// CHECK-NEXT:   spilled_conditional_size_t.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   spilled_conditional_size_t.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   spilled_conditional_size_t.c: [] 1 compiled
// CHECK-NEXT: total: 3 compiles across 3 targets
// CHECK-NEXT: unit spilled_conditional_size_t: 10 items, 2 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use slate_support::size_t;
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
// CHECK-NEXT: //! merge-extra-targets: linux-i686 i686-unknown-linux-gnu clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%zu %zu\n".as_ptr(),
// CHECK-NEXT:                 full_items(4, 0),
// CHECK-NEXT:                 full_items(4, 6),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%zu %zu\n".as_ptr(), kept(4, 0), kept(4, 6)) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"calls %zu\n".as_ptr(), calls) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", full_items(4, 0), full_items(4, 6));
// CHECK-NEXT:         println!("{} {}", kept(4, 0), kept(4, 6));
// CHECK-NEXT:         println!("calls {}", unsafe { calls });
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn full_items(size: size_t, length: size_t) -> size_t {
// CHECK-NEXT:     if length != 0 { read_items(length) / size } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn kept(size: size_t, length: size_t) -> size_t {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: size_t = if length != 0 {
// CHECK-NEXT:         read_items(length) / size
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     read_items(1);
// CHECK-NEXT:     [[V_0]].wrapping_add(1)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_items(length: size_t) -> size_t {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = calls.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     length.wrapping_mul(2)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: size_t = unsafe { core::mem::zeroed() };
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
