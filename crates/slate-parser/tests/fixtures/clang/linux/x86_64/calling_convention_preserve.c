// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

int __attribute__((preserve_most)) most(int a);
int __attribute__((preserve_all)) all(int a, ...);
int __attribute__((preserve_none)) none(int a, int b);
typedef int (__attribute__((preserve_none)) *none_fn)(int, int);
none_fn pick(void) { return none; }

int use(void) { return most(1) + all(2, 3.0) + pick()(4, 5); }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_none_fn:[0-9]+]] none_fn = ptr<fn preserve_none(i32, i32) -> i32>;
// IR-NEXT:     fn %[[VALUE_most:[0-9]+]] @most(%[[VALUE_a:[0-9]+]] a: i32) -> i32 [linkage=external] [abi=sysv64 preserve_most(scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_all:[0-9]+]] @all(%[[VALUE_a_2:[0-9]+]] a: i32, ...) -> i32 [linkage=external] [abi=sysv64 preserve_all(scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_none:[0-9]+]] @none(%[[VALUE_a_3:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i32) -> i32 [linkage=external] [abi=sysv64 preserve_none(scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_pick:[0-9]+]] @pick() -> ptr<fn preserve_none(i32, i32) -> i32> [linkage=external] [fallthrough=ub_if_used] [c="none_fn(void)"] {
// IR-NEXT:         return function_decay<ptr<fn preserve_none(i32, i32) -> i32>>(%[[VALUE_none]]) [c="none_fn"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_use:[0-9]+]] @use() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(add<i32>(call<i32, abi=sysv64 preserve_most(scalar) -> scalar>(%[[VALUE_most]], const<i32>(1)), call<i32, abi=sysv64 preserve_all(scalar, scalar) -> scalar>(%[[VALUE_all]], const<i32>(2), const<f64>(3.0))), call<i32, abi=sysv64 preserve_none(scalar, scalar) -> scalar>(call<ptr<fn preserve_none(i32, i32) -> i32>>(%[[VALUE_pick]]) [c="none_fn"], const<i32>(4), const<i32>(5)));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
