// cli-run: lowering-barriers --target=i686-unknown-linux-gnu {fixtures}/inputs/builtin_target_features/clang.c
// cli-run: lowering-barriers --target=i686-unknown-linux-gnu -mbmi -mlwp {fixtures}/inputs/builtin_target_features/clang.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate lowering-barriers --target=i686-unknown-linux-gnu {fixtures}/inputs/builtin_target_features/clang.c
// CHECK-NEXT: no_feature	{{.*}}tests/fixtures.cli/inputs/builtin_target_features/clang.c:3:54	function	function no_feature: builtin `__builtin_ia32_bextr_u32` needs target feature `bmi`
// CHECK-NEXT: lwp_missing	{{.*}}tests/fixtures.cli/inputs/builtin_target_features/clang.c:13:34	function	function lwp_missing: builtin `__builtin_ia32_slwpcb` needs target feature `lwp`
// CHECK-NEXT: own_feature	ok
// CHECK-NEXT: implied_feature	ok
// CHECK-NEXT: baseline	ok
// CHECK-NEXT: exit: 1
// CHECK-NEXT: $ slate lowering-barriers --target=i686-unknown-linux-gnu -mbmi -mlwp {fixtures}/inputs/builtin_target_features/clang.c
// CHECK-NEXT: lwp_missing	{{.*}}tests/fixtures.cli/inputs/builtin_target_features/clang.c:13:34	function	function lwp_missing: builtin `__builtin_ia32_slwpcb` needs target feature `lwp`, which rustc cannot enable
// CHECK-NEXT: no_feature	ok
// CHECK-NEXT: own_feature	ok
// CHECK-NEXT: implied_feature	ok
// CHECK-NEXT: baseline	ok
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
