// arch-mode-unit: packed_read.c --target=aarch64-linux-gnu -nostdinc -ffreestanding -fpie -mgeneral-regs-only -mbranch-protection=none -mstrict-align -mcmodel=tiny

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_pie/src/packed_read.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_pie/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "aarch64-unknown-none-softfloat"
// CHECK-NEXT: rustflags = ["-Ctarget-feature=+strict-align", "-Crelocation-model=pie", "-Zdirect-access-external-data=yes", "-Ccode-model=tiny", "-Zmerge-functions=disabled", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
