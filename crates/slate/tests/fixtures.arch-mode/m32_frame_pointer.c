// arch-mode-unit: realmode.c -m32 -fno-omit-frame-pointer

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/m32_frame_pointer/src/realmode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/m32_frame_pointer/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "i686-unknown-linux-gnu"
// CHECK-NEXT: rustflags = ["-Cforce-frame-pointers=yes"]
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
