// arch-mode-unit: float_math.c --target=arm-linux-gnueabi -march=armv8-a -mthumb -mfloat-abi=soft -nostdinc -ffreestanding -fno-PIE
// arch-mode-unit: v8_barrier.c --target=arm-linux-gnueabi -march=armv8-a -mthumb -mfloat-abi=soft -nostdinc -ffreestanding -fno-PIE

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_arm_soft/src/float_math.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_arm_soft/src/v8_barrier.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_arm_soft/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "armv7a-none-eabi"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Ctarget-feature=+v8", "-Zmerge-functions=disabled", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
