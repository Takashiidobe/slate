// cli-cwd: {matrix}/generated
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 {matrix}/generated {work}/plain
// cli-cargo-run: {work}/plain
// cli-clang: -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 main.c value.c
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features fast {matrix}/generated {work}/fast
// cli-cargo-run: {work}/fast
// cli-clang: -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 -DFAST main.c value.c
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features level-two,small {matrix}/generated {work}/level
// cli-cargo-run: {work}/level
// cli-clang: -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 -DLEVEL=2 -DHAS_LEVEL -DSMALL main.c value.c
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --merge --manifest-target linux-x86_64,windows-x86_64 {matrix}/generated {work}/merge
// cli-cargo-run: {work}/merge
// cli-clang: -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 main.c value.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 {matrix}/generated {work}/plain
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/plain/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/plain/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ cargo run {work}/plain
// CHECK-NEXT: 108
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ clang -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 main.c value.c
// CHECK-NEXT: 108
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features fast {matrix}/generated {work}/fast
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/fast/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/fast/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ cargo run {work}/fast
// CHECK-NEXT: 1108
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ clang -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 -DFAST main.c value.c
// CHECK-NEXT: 1108
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features level-two,small {matrix}/generated {work}/level
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/level/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/level/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ cargo run {work}/level
// CHECK-NEXT: 2128
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ clang -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 -DLEVEL=2 -DHAS_LEVEL -DSMALL main.c value.c
// CHECK-NEXT: 2128
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --merge --manifest-target linux-x86_64,windows-x86_64 {matrix}/generated {work}/merge
// CHECK-NEXT: target linux-x86_64: 7 compiles
// CHECK-NEXT:   main.c: [] 1 compiled
// CHECK-NEXT:   value.c: [fast,level-two,small] 6 compiled
// CHECK-NEXT: target windows-x86_64: 7 compiles
// CHECK-NEXT:   main.c: [] 1 compiled
// CHECK-NEXT:   value.c: [fast,level-two,small] 6 compiled
// CHECK-NEXT: total: 14 compiles across 2 targets
// CHECK-NEXT: unit main: 6 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: unit value: 6 items, 5 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:project_value: 12 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: signatures: 2 shared symbols, 0 mismatches
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/merge/src/main.rs
// CHECK-NEXT: wrote {{.*}}target/difftest-generated/cli/work/manifest_selection/merge/src/value.rs
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ cargo run {work}/merge
// CHECK-NEXT: 108
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ clang -DPROJECT_BASE=100 -Iinclude -Igen-linux -DTARGET_EXTRA=7 main.c value.c
// CHECK-NEXT: 108
// CHECK-NEXT: exit: 0
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
