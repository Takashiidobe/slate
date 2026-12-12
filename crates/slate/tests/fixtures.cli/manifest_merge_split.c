// cli-cwd: {matrix}/split
// cli-run: translate-project --manifest {matrix}/split/manifest.json --merge {matrix}/split {work}/split
// cli-dump: {work}/split/src/main.rs
// cli-cargo-run: {work}/split
// cli-clang: -Iinclude main.c common.c unix.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate-project --manifest {matrix}/split/manifest.json --merge {matrix}/split {work}/split
// CHECK-NEXT: target linux-x86_64: 3 compiles
// CHECK-NEXT:   common.c: [] 1 compiled
// CHECK-NEXT:   main.c: [] 1 compiled
// CHECK-NEXT:   unix.c: [] 1 compiled
// CHECK-NEXT:   win.c: not compiled
// CHECK-NEXT: target windows-x86_64: 3 compiles
// CHECK-NEXT:   common.c: [] 1 compiled
// CHECK-NEXT:   main.c: [] 1 compiled
// CHECK-NEXT:   unix.c: not compiled
// CHECK-NEXT:   win.c: [] 1 compiled
// CHECK-NEXT: total: 6 compiles across 2 targets
// CHECK-NEXT: unit common: 2 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: unit main: 7 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: unit unix: 5 items, 0 gated, 0 duplicated functions
// CHECK-NEXT:   only on unix
// CHECK-NEXT: unit win: 5 items, 0 gated, 0 duplicated functions
// CHECK-NEXT:   only on windows
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: signatures: 6 shared symbols, 0 mismatches
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_merge_split/split/src/common.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_merge_split/split/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_merge_split/split/src/unix.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_merge_split/split/src/win.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file {work}/split/src/main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "common.rs"]
// CHECK-NEXT: mod __slate_unit_common;
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: #[path = "unix.rs"]
// CHECK-NEXT: mod __slate_unit_unix;
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[path = "win.rs"]
// CHECK-NEXT: mod __slate_unit_win;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn platform_name() -> *const c_char;
// CHECK-NEXT:     fn platform_value() -> i32;
// CHECK-NEXT:     fn printf([[ARG_0:arg[0-9]+]]: *const c_char, ...) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe { printf(c"%s %d\n".as_ptr(), platform_name(), platform_value()) };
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
// CHECK-NEXT: $ cargo run {work}/split
// CHECK-NEXT: unix 42
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ clang -Iinclude main.c common.c unix.c
// CHECK-NEXT: unix 42
// CHECK-NEXT: exit: 0
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
