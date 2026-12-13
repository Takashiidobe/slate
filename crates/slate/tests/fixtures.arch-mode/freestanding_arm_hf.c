// arch-mode-unit: float_math.c --target=armv7-linux-gnueabihf -nostdinc -ffreestanding -fno-PIE

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_arm_hf/src/float_math.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_arm_hf/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "armv7a-none-eabihf"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zmerge-functions=disabled", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
