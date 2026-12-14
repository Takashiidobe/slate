// cli-run: lowering-barriers --target=i686-pc-windows-msvc --flavor=msvc {fixtures}/inputs/msvc_3dnow/intrinsics.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}$ slate lowering-barriers --target=i686-pc-windows-msvc --flavor=msvc {fixtures}/inputs/msvc_3dnow/intrinsics.c
// CHECK-NEXT: add	{{.*}}tests/fixtures.cli/inputs/msvc_3dnow/intrinsics.c:3:38	function	function add: intrinsic `_m_pfadd` needs target feature `3dnow`, which rustc cannot enable
// CHECK-NEXT: leave	{{.*}}tests/fixtures.cli/inputs/msvc_3dnow/intrinsics.c:4:20	function	function leave: intrinsic `_m_femms` needs target feature `3dnow`, which rustc cannot enable
// CHECK-NEXT: convert	{{.*}}tests/fixtures.cli/inputs/msvc_3dnow/intrinsics.c:5:41	function	function convert: intrinsic `_m_pf2id` needs target feature `3dnow`, which rustc cannot enable
// CHECK-NEXT: prefetch	ok
// CHECK-NEXT: mmx	ok
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
