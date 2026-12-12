// arch-mode-unit: realmode.c -m16 -march=i386

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/m16/src/realmode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/m16/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "i686-unknown-linux-gnu"
// CHECK-NEXT: rustflags = ["-Ctarget-feature=+16bit-mode,-32bit-mode"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
