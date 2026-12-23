// merge-extra-targets: musl-x86_64 x86_64-unknown-linux-musl clang android-x86_64 x86_64-linux-android clang darwin-x86_64 x86_64-apple-darwin clang freebsd-x86_64 x86_64-unknown-freebsd clang
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static long number(const char *text) {
  return strtol(text, NULL, 10);
}

static int retry_code(void) {
  return EAGAIN;
}

int main(void) {
  printf("%ld %d\n", number("41") + 1, retry_code() > 0);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target android-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: target darwin-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: target freebsd-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: target musl-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   libc_symbol_paths.c: [] 1 compiled
// CHECK-NEXT: total: 6 compiles across 6 targets
// CHECK-NEXT: unit libc_symbol_paths: 10 items, 2 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_os = "freebsd")]
// CHECK-NEXT: core::arch::global_asm!(
// CHECK-NEXT:     ".symver __qsort_r_compat, qsort_r@FBSD_1.0",
// CHECK-NEXT:     options(att_syntax),
// CHECK-NEXT: );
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
// CHECK-NEXT: //! merge-extra-targets: musl-x86_64 x86_64-unknown-linux-musl clang android-x86_64 x86_64-linux-android clang darwin-x86_64 x86_64-apple-darwin clang freebsd-x86_64 x86_64-unknown-freebsd clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "android"), all(target_arch = "x86_64", target_os = "macos"), all(target_arch = "x86_64", target_os = "freebsd"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", target_os = "linux", target_env = "musl"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%ld %d\n".as_ptr(),
// CHECK-NEXT:                 number(c"41".as_ptr()) + 1,
// CHECK-NEXT:                 (retry_code() > 0) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", number(c"41".as_ptr()) + 1, (retry_code() > 0) as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn number(text: *const c_char) -> c_long {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         strtol(
// CHECK-NEXT:             text as *const core::ffi::c_char,
// CHECK-NEXT:             core::ptr::null_mut::<*mut c_char>() as *mut *mut core::ffi::c_char,
// CHECK-NEXT:             10,
// CHECK-NEXT:         ) as c_long
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn retry_code() -> i32 {
// CHECK-NEXT:     slate_support::EAGAIN as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use slate_support::strtol;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
