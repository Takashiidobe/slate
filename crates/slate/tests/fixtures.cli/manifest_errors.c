// cli-run: translate-project --manifest {fixtures}/manifest-errors/version.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/no-targets.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/unsupported-triple.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/flavor-mismatch.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/bad-feature-name.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/feature-without-defines.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/invalid-names-unknown-feature.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/empty-invalid-group.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/unknown-field.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/foreign-target.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/feature-in-base.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {fixtures}/manifest-errors/missing-database.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest manifest.json --manifest-target a {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target nope {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features nope {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features small,fast {matrix}/generated {work}/out
// cli-run: translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --compile-commands x.json {matrix}/generated {work}/out

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate translate-project --manifest {fixtures}/manifest-errors/version.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest {{.*}}tests/fixtures.cli/manifest-errors/version.json has version 2, the supported version is 1
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/no-targets.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest has no targets
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/unsupported-triple.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest target a: unsupported target triple mips-unknown-linux-gnu
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/flavor-mismatch.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest target a: x86_64-unknown-linux-musl does not support flavor gcc
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/bad-feature-name.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest feature "not valid" is not a valid Cargo feature name
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/feature-without-defines.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest feature x has no defines
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/invalid-names-unknown-feature.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: invalid_features names unknown manifest feature y
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/empty-invalid-group.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: invalid_features entries need at least two features: []
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/unknown-field.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: parse manifest {{.*}}tests/fixtures.cli/manifest-errors/unknown-field.json: unknown field `typo`, expected one of `triple`, `flavor`, `sysroot`, `compile_commands`, `build_target` at line 8 column 12
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/foreign-target.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest target a: {{.*}}tests/fixtures.matrix/generated/main.c is compiled for aarch64-linux-gnu, not x86_64-unknown-linux-gnu
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/feature-in-base.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest target a: {{.*}}tests/fixtures.matrix/generated/main.c already sets feature macro TARGET_EXTRA, so feature extra cannot be turned off
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {fixtures}/manifest-errors/missing-database.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest target a: read compile commands {{.*}}tests/fixtures.matrix/generated/missing.json: No such file or directory (os error 2)
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest manifest.json --manifest-target a {matrix}/generated {work}/out
// CHECK-NEXT: error: pass one --manifest
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json {matrix}/generated {work}/out
// CHECK-NEXT: error: --manifest requires --manifest-target
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target nope {matrix}/generated {work}/out
// CHECK-NEXT: error: unknown manifest target nope
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features nope {matrix}/generated {work}/out
// CHECK-NEXT: error: unknown manifest feature nope
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --features small,fast {matrix}/generated {work}/out
// CHECK-NEXT: error: manifest features fast, small cannot be combined
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate translate-project --manifest {matrix}/generated/manifest.json --manifest-target linux-x86_64 --compile-commands x.json {matrix}/generated {work}/out
// CHECK-NEXT: error: --manifest cannot be combined with --compile-commands
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
