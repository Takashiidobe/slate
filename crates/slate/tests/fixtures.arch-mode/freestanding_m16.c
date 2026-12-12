// arch-mode-unit: realmode.c -nostdinc -ffreestanding -m16 -march=i386 -mno-sse -mno-mmx -fno-pic

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_m16/src/realmode.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_m16/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "i386-unknown-none.json"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zmerge-functions=disabled", "-Zplt=yes", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NEXT: json-target-spec = true
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
