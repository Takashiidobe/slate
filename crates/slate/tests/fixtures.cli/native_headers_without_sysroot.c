// cli-unset: SLATE_SYSROOTS
// cli-unset: SLATE_COMPILER_HEADERS
// cli-env: XDG_DATA_HOME={work}/empty
// cli-env: HOME={work}/empty
// cli-env: LOCALAPPDATA={work}/empty
// cli-env: APPDATA={work}/empty
// cli-run: translate {fixtures}/inputs/native/hello.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate {fixtures}/inputs/native/hello.c
// CHECK-NEXT: #![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", (-3i32).wrapping_abs());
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
// CHECK-NEXT: exit: 0
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
