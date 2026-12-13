// arch-mode-unit: long_mode.c --target=aarch64-linux-gnu -nostdinc -ffreestanding -fno-PIE -mgeneral-regs-only -fno-omit-frame-pointer

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_frame_pointer/src/long_mode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_frame_pointer/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "aarch64-unknown-none-softfloat"
// CHECK-NEXT: rustflags = ["-Cforce-frame-pointers=yes", "-Crelocation-model=static", "-Zmerge-functions=disabled", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
