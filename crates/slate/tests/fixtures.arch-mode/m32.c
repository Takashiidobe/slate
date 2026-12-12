// arch-mode-unit: realmode.c -m32

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/m32/src/realmode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/m32/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "i686-unknown-linux-gnu"
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
