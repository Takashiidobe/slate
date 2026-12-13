// arch-mode-unit: float_math.c --target=aarch64-linux-gnu -nostdinc -ffreestanding -fno-PIE -march=armv8-a+crypto -mbranch-protection=pac-ret -mlittle-endian

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_fp/src/float_math.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel_aarch64_fp/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "aarch64-unknown-none"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zbranch-protection=pac-ret", "-Zmerge-functions=disabled", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
