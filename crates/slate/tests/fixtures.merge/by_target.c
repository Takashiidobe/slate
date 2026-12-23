#include <stdio.h>

#ifdef _WIN32
#define NAME "windows"
#else
#define NAME "unix"
#endif

const char *platform(void) { return NAME; }

#ifdef ALPHA
const char *platform_alpha(void) { return NAME "-alpha"; }
#endif

int main(void) {
    puts(platform());
#ifdef ALPHA
    puts(platform_alpha());
#endif
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 2 compiles
// CHECK-NEXT:   by_target.c: [alpha] 2 compiled
// CHECK-NEXT: target windows-x86_64: 2 compiles
// CHECK-NEXT:   by_target.c: [alpha] 2 compiled
// CHECK-NEXT: total: 4 compiles across 2 targets
// CHECK-NEXT: unit by_target: 10 items, 6 gated, 0 duplicated functions
// CHECK-NEXT:   hoisted fn:platform: 2 variants
// CHECK-NEXT:   hoisted fn:platform_alpha: 2 variants
// CHECK-NEXT:   spliced fn:__slate_main: 4 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT: const __SLATE_HOIST_platform_alpha: &core::ffi::CStr = c"unix-alpha";
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT: const __SLATE_HOIST_platform_alpha: &core::ffi::CStr = c"windows-alpha";
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(feature = "alpha")]
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn platform_alpha() -> *const c_char {
// CHECK-NEXT:     __SLATE_HOIST_platform_alpha.as_ptr()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: const __SLATE_HOIST_platform: &core::ffi::CStr = c"unix";
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: const __SLATE_HOIST_platform: &core::ffi::CStr = c"windows";
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn platform() -> *const c_char {
// CHECK-NEXT:     __SLATE_HOIST_platform.as_ptr()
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
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::puts(platform()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(all(windows, feature = "alpha"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::puts(platform_alpha()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         slate_support::c_println!("{}", unsafe { slate_support::c_text(platform()) });
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(unix, feature = "alpha"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{}",
// CHECK-NEXT:             unsafe { slate_support::c_text(platform_alpha()) }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
