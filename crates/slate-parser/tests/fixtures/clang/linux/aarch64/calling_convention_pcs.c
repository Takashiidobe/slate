// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

typedef int (__attribute__((aarch64_vector_pcs)) *callback)(int);
int __attribute__((aarch64_vector_pcs)) vector(int x);
int __attribute__((aarch64_sve_pcs)) sve(int x, ...);
callback pick(void) { return vector; }
int use(void) { return pick()(1) + sve(2, 3); }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "aarch64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f128;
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
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_callback:[0-9]+]] callback = ptr<fn aarch64_vector_pcs(i32) -> i32>;
// IR-NEXT:     fn %[[VALUE_vector:[0-9]+]] @vector(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=aapcs64 aarch64_vector_pcs(scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_sve:[0-9]+]] @sve(%[[VALUE_x_2:[0-9]+]] x: i32, ...) -> i32 [linkage=external] [abi=aapcs64 aarch64_sve_pcs(scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_pick:[0-9]+]] @pick() -> ptr<fn aarch64_vector_pcs(i32) -> i32> [linkage=external] [fallthrough=ub_if_used] [c="callback(void)"] {
// IR-NEXT:         return function_decay<ptr<fn aarch64_vector_pcs(i32) -> i32>>(%[[VALUE_vector]]) [c="callback"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_use:[0-9]+]] @use() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(call<i32, abi=aapcs64 aarch64_vector_pcs(scalar) -> scalar>(call<ptr<fn aarch64_vector_pcs(i32) -> i32>>(%[[VALUE_pick]]) [c="callback"], const<i32>(1)), call<i32, abi=aapcs64 aarch64_sve_pcs(scalar, scalar) -> scalar>(%[[VALUE_sve]], const<i32>(2), const<i32>(3)));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
