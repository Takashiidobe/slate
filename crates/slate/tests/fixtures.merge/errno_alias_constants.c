// merge-extra-targets: darwin-x86_64 x86_64-apple-darwin clang
#include <errno.h>
#include <stdio.h>

static int would_block(void) {
    return errno == EAGAIN || errno == EWOULDBLOCK;
}

int main(void) {
    errno = EAGAIN;
    int again = would_block();
    errno = EWOULDBLOCK;
    int block = would_block();
    errno = 0;
    printf("%d %d %d\n", again, block, would_block());
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target darwin-x86_64: 1 compiles
// CHECK-NEXT:   errno_alias_constants.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   errno_alias_constants.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   errno_alias_constants.c: [] 1 compiled
// CHECK-NEXT: total: 3 compiles across 3 targets
// CHECK-NEXT: unit errno_alias_constants: 6 items, 2 gated, 0 duplicated functions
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
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *slate_support::errno_location() = slate_support::EAGAIN as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     let again: i32 = would_block();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *slate_support::errno_location() = slate_support::EWOULDBLOCK as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     let block: i32 = would_block();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *slate_support::errno_location() = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d %d\n".as_ptr(), again, block, would_block())
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {} {}", again, block, would_block());
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn would_block() -> i32 {
// CHECK-NEXT:     ((unsafe { *slate_support::errno_location() }) == (slate_support::EAGAIN as i32)
// CHECK-NEXT:         || (unsafe { *slate_support::errno_location() })
// CHECK-NEXT:             == (slate_support::EWOULDBLOCK as i32)) as i32
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
