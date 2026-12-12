// cli-env: PATH=
// cli-env: SLATE_TARGET=invalid-default-target
// cli-run: translate --target=x86_64-unknown-linux-gnu {fixtures}/inputs/builtin/atoi.c
// cli-run: translate-project --compile-commands {fixtures}/inputs/builtin/compile_commands.json {fixtures}/inputs/builtin {work}/crate

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate --target=x86_64-unknown-linux-gnu {fixtures}/inputs/builtin/atoi.c
// CHECK-NEXT: #![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::atoi;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     "0".parse::<i32>().unwrap()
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
// CHECK-NEXT: $ slate translate-project --compile-commands {fixtures}/inputs/builtin/compile_commands.json {fixtures}/inputs/builtin {work}/crate
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/builtin_frontend/crate/src/main.rs
// CHECK-NEXT: exit: 0
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
