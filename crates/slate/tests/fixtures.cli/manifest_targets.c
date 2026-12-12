// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 {matrix}/generated {work}/linux-x86_64
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64-gcc {matrix}/generated {work}/linux-x86_64-gcc
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target windows-x86_64 {matrix}/generated {work}/windows-x86_64
// cli-dump: {work}/linux-x86_64/src/value.rs
// cli-dump: {work}/linux-x86_64-gcc/src/value.rs
// cli-dump: {work}/windows-x86_64/src/value.rs

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 {matrix}/generated {work}/linux-x86_64
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/linux-x86_64/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/linux-x86_64/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64-gcc {matrix}/generated {work}/linux-x86_64-gcc
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/linux-x86_64-gcc/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/linux-x86_64-gcc/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target windows-x86_64 {matrix}/generated {work}/windows-x86_64
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/windows-x86_64/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_targets/windows-x86_64/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file {work}/linux-x86_64/src/value.rs
// CHECK-EMPTY:
// CHECK-NEXT: const CONFIG_VALUE: i32 = 1i32;
// CHECK-EMPTY:
// CHECK-NEXT: const LEVEL: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn project_value() -> i32 {
// CHECK-NEXT:     let value: i32 = 100 + CONFIG_VALUE + 7 + LEVEL * 10;
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-NEXT: file {work}/linux-x86_64-gcc/src/value.rs
// CHECK-EMPTY:
// CHECK-NEXT: const CONFIG_VALUE: i32 = 1i32;
// CHECK-EMPTY:
// CHECK-NEXT: const LEVEL: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn project_value() -> i32 {
// CHECK-NEXT:     let value: i32 = 100 + CONFIG_VALUE + 7 + LEVEL * 10;
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-NEXT: file {work}/windows-x86_64/src/value.rs
// CHECK-EMPTY:
// CHECK-NEXT: const CONFIG_VALUE: i32 = 2i32;
// CHECK-EMPTY:
// CHECK-NEXT: const LEVEL: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: const TARGET_EXTRA: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn project_value() -> i32 {
// CHECK-NEXT:     let value: i32 = 100 + CONFIG_VALUE + TARGET_EXTRA + LEVEL * 10;
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
