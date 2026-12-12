// cli-cwd: {fixtures}/project-infer
// cli-run: project target add {work}/manifest.json gnu gcc.json --project {fixtures}/project-infer
// cli-run: project target add {work}/manifest.json gnu-app gcc.json --project {fixtures}/project-infer --build-target app
// cli-run: project target add {work}/manifest.json windows clang-cl.json --project {fixtures}/project-infer
// cli-run: project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --flavor gcc
// cli-run: project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --triple x86_64-linux-gnu
// cli-run: project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --triple x86_64-linux-gnu --flavor gcc
// cli-run: project target add {work}/manifest.json bad gcc.json --project {fixtures}/project-infer --build-target nope
// cli-dump: {work}/manifest.json

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate project target add {work}/manifest.json gnu gcc.json --project {fixtures}/project-infer
// CHECK-NEXT: target gnu: x86_64-unknown-linux-gnu gcc, 1 units from gcc.json
// CHECK-NEXT: build target static (others: app, shared, pass --build-target to choose one)
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target add {work}/manifest.json gnu-app gcc.json --project {fixtures}/project-infer --build-target app
// CHECK-NEXT: target gnu-app: x86_64-unknown-linux-gnu gcc, 1 units from gcc.json
// CHECK-NEXT: build target app (others: shared, static, pass --build-target to choose one)
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target add {work}/manifest.json windows clang-cl.json --project {fixtures}/project-infer
// CHECK-NEXT: target windows: x86_64-pc-windows-msvc msvc, 1 units from clang-cl.json
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --flavor gcc
// CHECK-NEXT: error: target mixed: {{.*}}tests/fixtures.cli/project-infer/mixed.json compiles for several triples (aarch64-unknown-linux-gnu, x86_64-unknown-linux-gnu), pass --triple
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --triple x86_64-linux-gnu
// CHECK-NEXT: error: target mixed: {{.*}}tests/fixtures.cli/project-infer/mixed.json uses compilers of several flavors (clang, gcc), pass --flavor
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target add {work}/manifest.json mixed mixed.json --project {fixtures}/project-infer --triple x86_64-linux-gnu --flavor gcc
// CHECK-NEXT: error: manifest target mixed: {{.*}}tests/fixtures.matrix/generated/value.c is compiled for aarch64-linux-gnu, not x86_64-unknown-linux-gnu
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target add {work}/manifest.json bad gcc.json --project {fixtures}/project-infer --build-target nope
// CHECK-NEXT: error: manifest target bad: unknown build target nope, the compile commands have: app, shared, static
// CHECK-NEXT: exit: 1
// CHECK-NEXT: file {work}/manifest.json
// CHECK-NEXT: {
// CHECK-NEXT:   "version": 1,
// CHECK-NEXT:   "targets": {
// CHECK-NEXT:     "gnu": {
// CHECK-NEXT:       "triple": "x86_64-unknown-linux-gnu",
// CHECK-NEXT:       "flavor": "gcc",
// CHECK-NEXT:       "compile_commands": "gcc.json",
// CHECK-NEXT:       "build_target": "static"
// CHECK-NEXT:     },
// CHECK-NEXT:     "gnu-app": {
// CHECK-NEXT:       "triple": "x86_64-unknown-linux-gnu",
// CHECK-NEXT:       "flavor": "gcc",
// CHECK-NEXT:       "compile_commands": "gcc.json",
// CHECK-NEXT:       "build_target": "app"
// CHECK-NEXT:     },
// CHECK-NEXT:     "windows": {
// CHECK-NEXT:       "triple": "x86_64-pc-windows-msvc",
// CHECK-NEXT:       "flavor": "msvc",
// CHECK-NEXT:       "compile_commands": "clang-cl.json"
// CHECK-NEXT:     }
// CHECK-NEXT:   }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
