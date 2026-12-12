// arch-mode-unit: packed_read.c --target=aarch64-linux-gnu -mstrict-align

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/strict_align/src/main.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "aarch64-unknown-linux-gnu"
// CHECK-NEXT: rustflags = ["-Ctarget-feature=+strict-align"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
