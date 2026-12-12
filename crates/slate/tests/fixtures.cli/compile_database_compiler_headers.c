// cli-unset: SLATE_SYSROOTS
// cli-copy: {fixtures}/inputs/wrapper/compile_commands.json {work}/compile_commands.json
// cli-run: translate-project --compile-commands {work}/compile_commands.json {fixtures}/inputs/wrapper {work}/out
// cli-dump: {work}/out/src/main.rs

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate-project --compile-commands {work}/compile_commands.json {fixtures}/inputs/wrapper {work}/out
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/compile_database_compiler_headers/out/src/main.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file {work}/out/src/main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", 42i32);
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
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
