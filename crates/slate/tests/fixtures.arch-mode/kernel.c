// arch-mode-unit: long_mode.c -nostdinc -ffreestanding -mcmodel=kernel -fno-PIE -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -mno-80387 -fcf-protection=branch -mretpoline-external-thunk -mindirect-branch-cs-prefix -mfunction-return=thunk-extern

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel/src/long_mode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/kernel/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "x86_64-unknown-none"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zcf-protection=branch", "-Zretpoline-external-thunk", "-Zfunction-return=thunk-extern", "-Zindirect-branch-cs-prefix", "-Ctarget-feature=-x87", "-Zmerge-functions=disabled", "-Zplt=yes", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
