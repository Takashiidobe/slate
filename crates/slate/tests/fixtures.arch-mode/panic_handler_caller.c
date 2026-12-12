// arch-mode-unit: noreturn_panic_definition.c -nostdinc -ffreestanding -mcmodel=kernel -fno-PIE -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -mno-80387 -fcf-protection=branch -mretpoline-external-thunk -mindirect-branch-cs-prefix -mfunction-return=thunk-extern
// arch-mode-unit: noreturn_panic_caller.c -nostdinc -ffreestanding -mcmodel=kernel -fno-PIE -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -mno-80387 -fcf-protection=branch -mretpoline-external-thunk -mindirect-branch-cs-prefix -mfunction-return=thunk-extern
// arch-mode-args: --crate-type staticlib
// arch-mode-dump: .cargo/config.toml src/lib.rs

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/panic_handler_caller/src/noreturn_panic_definition.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/panic_handler_caller/src/noreturn_panic_caller.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/panic_handler_caller/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "x86_64-unknown-none"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zcf-protection=branch", "-Zretpoline-external-thunk", "-Zfunction-return=thunk-extern", "-Zindirect-branch-cs-prefix", "-Ctarget-feature=-x87", "-Zmerge-functions=disabled", "-Zplt=yes", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NEXT: file src/lib.rs
// CHECK-NEXT: #![no_std]
// CHECK-NEXT: #![no_builtins]
// CHECK-NEXT: #![allow(non_camel_case_types, non_snake_case, non_upper_case_globals, rustdoc::all)]
// CHECK-NEXT: #![feature(linkage)]
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "noreturn_panic_definition.rs"]
// CHECK-NEXT: mod __slate_unit_noreturn_panic_definition;
// CHECK-NEXT: #[path = "noreturn_panic_caller.rs"]
// CHECK-NEXT: mod __slate_unit_noreturn_panic_caller;
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_panic {
// CHECK-NEXT:     unsafe extern "C" {
// CHECK-NEXT:         fn panic(fmt: *const core::ffi::c_char, ...) -> !;
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     #[panic_handler]
// CHECK-NEXT:     fn __slate_panic_handler(_: &core::panic::PanicInfo) -> ! {
// CHECK-NEXT:         unsafe { panic(c"rust panic\n".as_ptr()) }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     #[linkage = "weak"]
// CHECK-NEXT:     #[unsafe(no_mangle)]
// CHECK-NEXT:     extern "C" fn rust_eh_personality() {}
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
