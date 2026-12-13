// arch-mode-unit: float_math.c -m32 -nostdinc -ffreestanding -fno-pic
// arch-mode-dump: .cargo/config.toml i386-unknown-none-hardfloat.json

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_m32_sse/src/float_math.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/arch-mode/crates/freestanding_m32_sse/src/lib.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file .cargo/config.toml
// CHECK-NEXT: [build]
// CHECK-NEXT: target = "i386-unknown-none-hardfloat.json"
// CHECK-NEXT: rustflags = ["-Crelocation-model=static", "-Zmerge-functions=disabled", "-Zplt=yes", "-Zunstable-options", "-Cpanic=immediate-abort"]
// CHECK-EMPTY:
// CHECK-NEXT: [unstable]
// CHECK-NEXT: build-std = ["core", "compiler_builtins"]
// CHECK-NEXT: json-target-spec = true
// CHECK-NEXT: file i386-unknown-none-hardfloat.json
// CHECK-NEXT: {
// CHECK-NEXT:   "arch": "x86",
// CHECK-NEXT:   "cpu": "pentium4",
// CHECK-NEXT:   "data-layout": "e-m:e-p:32:32-p270:32:32-p271:32:32-p272:64:64-i128:128-f64:32:64-f80:32-n8:16:32-S128",
// CHECK-NEXT:   "llvm-target": "i386-unknown-none-elf",
// CHECK-NEXT:   "target-pointer-width": 32,
// CHECK-NEXT:   "max-atomic-width": 64,
// CHECK-NEXT:   "os": "none",
// CHECK-NEXT:   "panic-strategy": "abort",
// CHECK-NEXT:   "disable-redzone": true,
// CHECK-NEXT:   "features": "+sse,+sse2",
// CHECK-NEXT:   "linker": "rust-lld",
// CHECK-NEXT:   "linker-flavor": "gnu-lld",
// CHECK-NEXT:   "relocation-model": "static",
// CHECK-NEXT:   "position-independent-executables": false,
// CHECK-NEXT:   "crt-objects-fallback": "false",
// CHECK-NEXT:   "stack-probes": {
// CHECK-NEXT:     "kind": "inline"
// CHECK-NEXT:   }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
