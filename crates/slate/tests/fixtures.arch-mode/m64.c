// arch-mode-unit: long_mode.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/m64/src/long_mode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/m64/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: no file .cargo/config.toml
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
