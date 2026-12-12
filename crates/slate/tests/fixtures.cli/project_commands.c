// cli-cwd: {matrix}/generated
// cli-run: project target add {work}/manifest.json linux-x86_64 build-linux/compile_commands.json
// cli-run: project target add {work}/manifest.json linux-x86_64 build-linux/compile_commands.json --triple x86_64-linux-gnu
// cli-run: project target add {work}/manifest.json linux-x86_64-gcc build-linux/compile_commands.json --triple x86_64-unknown-linux-gnu --flavor gcc
// cli-run: project target add {work}/manifest.json windows-x86_64 build-windows/compile_commands.json --triple x86_64-pc-windows-msvc
// cli-run: project feature add {work}/manifest.json FAST SMALL NO_THING
// cli-run: project feature add {work}/manifest.json --name level-two LEVEL=2 --define HAS_LEVEL
// cli-run: project feature conflict {work}/manifest.json fast SMALL
// cli-run: project feature conflict {work}/manifest.json no-thing small
// cli-run: project feature remove {work}/manifest.json NO_THING
// cli-dump: {work}/manifest.json
// cli-run: project target add {work}/manifest.json windows-x86_64 build-windows/compile_commands.json
// cli-run: project feature add {work}/manifest.json TARGET_EXTRA
// cli-run: project feature add {work}/manifest.json FAST
// cli-run: project feature add {work}/manifest.json HAS_LEVEL
// cli-run: project feature add {work}/manifest.json NO_GZIP no_gzip
// cli-run: project feature add {work}/manifest.json 9.X
// cli-run: project feature remove {work}/manifest.json MISSING
// cli-run: project feature conflict {work}/manifest.json fast FAST
// cli-run: project target remove {work}/manifest.json linux-x86_64 missing
// cli-run: project target add {work}/manifest.json windows-x86_64 build-linux/compile_commands.json --triple x86_64-pc-windows-msvc --flavor msvc --replace
// cli-run: project feature remove {work}/manifest.json small
// cli-run: project target remove {work}/manifest.json linux-x86_64-gcc
// cli-dump: {work}/manifest.json

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate project target add {work}/manifest.json linux-x86_64 build-linux/compile_commands.json
// CHECK-NEXT: error: target linux-x86_64: neither the compiler name nor a --target in {{.*}}tests/fixtures.matrix/generated/build-linux/compile_commands.json names a triple, pass --triple
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target add {work}/manifest.json linux-x86_64 build-linux/compile_commands.json --triple x86_64-linux-gnu
// CHECK-NEXT: target linux-x86_64: x86_64-unknown-linux-gnu clang, 2 units from build-linux/compile_commands.json
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target add {work}/manifest.json linux-x86_64-gcc build-linux/compile_commands.json --triple x86_64-unknown-linux-gnu --flavor gcc
// CHECK-NEXT: target linux-x86_64-gcc: x86_64-unknown-linux-gnu gcc, 2 units from build-linux/compile_commands.json
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target add {work}/manifest.json windows-x86_64 build-windows/compile_commands.json --triple x86_64-pc-windows-msvc
// CHECK-NEXT: target windows-x86_64: x86_64-pc-windows-msvc msvc, 2 units from build-windows/compile_commands.json
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature add {work}/manifest.json FAST SMALL NO_THING
// CHECK-NEXT: feature fast: FAST
// CHECK-NEXT: feature small: SMALL
// CHECK-NEXT: feature no-thing: NO_THING
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature add {work}/manifest.json --name level-two LEVEL=2 --define HAS_LEVEL
// CHECK-NEXT: feature level-two: LEVEL=2 HAS_LEVEL
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature conflict {work}/manifest.json fast SMALL
// CHECK-NEXT: conflict fast small
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature conflict {work}/manifest.json no-thing small
// CHECK-NEXT: conflict no-thing small
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature remove {work}/manifest.json NO_THING
// CHECK-NEXT: removed feature no-thing
// CHECK-NEXT: removed conflict no-thing small
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file {work}/manifest.json
// CHECK-NEXT: {
// CHECK-NEXT:   "version": 1,
// CHECK-NEXT:   "targets": {
// CHECK-NEXT:     "linux-x86_64": {
// CHECK-NEXT:       "triple": "x86_64-unknown-linux-gnu",
// CHECK-NEXT:       "flavor": "clang",
// CHECK-NEXT:       "compile_commands": "build-linux/compile_commands.json"
// CHECK-NEXT:     },
// CHECK-NEXT:     "linux-x86_64-gcc": {
// CHECK-NEXT:       "triple": "x86_64-unknown-linux-gnu",
// CHECK-NEXT:       "flavor": "gcc",
// CHECK-NEXT:       "compile_commands": "build-linux/compile_commands.json"
// CHECK-NEXT:     },
// CHECK-NEXT:     "windows-x86_64": {
// CHECK-NEXT:       "triple": "x86_64-pc-windows-msvc",
// CHECK-NEXT:       "flavor": "msvc",
// CHECK-NEXT:       "compile_commands": "build-windows/compile_commands.json"
// CHECK-NEXT:     }
// CHECK-NEXT:   },
// CHECK-NEXT:   "features": {
// CHECK-NEXT:     "fast": [
// CHECK-NEXT:       "FAST"
// CHECK-NEXT:     ],
// CHECK-NEXT:     "level-two": [
// CHECK-NEXT:       "LEVEL=2",
// CHECK-NEXT:       "HAS_LEVEL"
// CHECK-NEXT:     ],
// CHECK-NEXT:     "small": [
// CHECK-NEXT:       "SMALL"
// CHECK-NEXT:     ]
// CHECK-NEXT:   },
// CHECK-NEXT:   "invalid_features": [
// CHECK-NEXT:     [
// CHECK-NEXT:       "fast",
// CHECK-NEXT:       "small"
// CHECK-NEXT:     ]
// CHECK-NEXT:   ]
// CHECK-NEXT: }
// CHECK-NEXT: $ slate project target add {work}/manifest.json windows-x86_64 build-windows/compile_commands.json
// CHECK-NEXT: error: manifest already has target windows-x86_64, pass --replace to overwrite it
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature add {work}/manifest.json TARGET_EXTRA
// CHECK-NEXT: error: the compile commands of targets linux-x86_64, linux-x86_64-gcc already set TARGET_EXTRA, so a feature cannot turn it off
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature add {work}/manifest.json FAST
// CHECK-NEXT: error: manifest already has feature fast
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature add {work}/manifest.json HAS_LEVEL
// CHECK-NEXT: error: feature level-two already defines HAS_LEVEL
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature add {work}/manifest.json NO_GZIP no_gzip
// CHECK-NEXT: error: NO_GZIP and no_gzip both become feature no-gzip, add one with --name
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature add {work}/manifest.json 9.X
// CHECK-NEXT: error: feature name "9.x" from 9.X is not a valid Cargo feature name, pass --name
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature remove {work}/manifest.json MISSING
// CHECK-NEXT: error: manifest has no feature or define MISSING
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project feature conflict {work}/manifest.json fast FAST
// CHECK-NEXT: error: a conflict needs at least two different features
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target remove {work}/manifest.json linux-x86_64 missing
// CHECK-NEXT: error: manifest has no target missing
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate project target add {work}/manifest.json windows-x86_64 build-linux/compile_commands.json --triple x86_64-pc-windows-msvc --flavor msvc --replace
// CHECK-NEXT: target windows-x86_64: x86_64-pc-windows-msvc msvc, 2 units from build-linux/compile_commands.json
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project feature remove {work}/manifest.json small
// CHECK-NEXT: removed feature small
// CHECK-NEXT: removed conflict fast small
// CHECK-NEXT: exit: 0
// CHECK-NEXT: $ slate project target remove {work}/manifest.json linux-x86_64-gcc
// CHECK-NEXT: removed target linux-x86_64-gcc
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file {work}/manifest.json
// CHECK-NEXT: {
// CHECK-NEXT:   "version": 1,
// CHECK-NEXT:   "targets": {
// CHECK-NEXT:     "linux-x86_64": {
// CHECK-NEXT:       "triple": "x86_64-unknown-linux-gnu",
// CHECK-NEXT:       "flavor": "clang",
// CHECK-NEXT:       "compile_commands": "build-linux/compile_commands.json"
// CHECK-NEXT:     },
// CHECK-NEXT:     "windows-x86_64": {
// CHECK-NEXT:       "triple": "x86_64-pc-windows-msvc",
// CHECK-NEXT:       "flavor": "msvc",
// CHECK-NEXT:       "compile_commands": "build-linux/compile_commands.json"
// CHECK-NEXT:     }
// CHECK-NEXT:   },
// CHECK-NEXT:   "features": {
// CHECK-NEXT:     "fast": [
// CHECK-NEXT:       "FAST"
// CHECK-NEXT:     ],
// CHECK-NEXT:     "level-two": [
// CHECK-NEXT:       "LEVEL=2",
// CHECK-NEXT:       "HAS_LEVEL"
// CHECK-NEXT:     ]
// CHECK-NEXT:   }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
