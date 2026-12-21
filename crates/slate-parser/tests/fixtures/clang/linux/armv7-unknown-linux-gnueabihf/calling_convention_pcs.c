// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

float __attribute__((pcs("aapcs"))) soft(float a, double b);
float __attribute__((pcs("aapcs-vfp"))) vfp(float a, double b);
float __attribute__((pcs("aapcs-vfp"))) vfp_variadic(float a, ...);
typedef float (__attribute__((pcs("aapcs"))) *soft_fn)(float, double);
soft_fn pick(void) { return soft; }

float use(void) { return soft(1.0f, 2.0) + vfp(3.0f, 4.0) + vfp_variadic(5.0f, 6.0) + pick()(7.0f, 8.0); }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 8;
// IR-NEXT:         long_double = f64;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=8];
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
// IR-NEXT:     alloca [padding=0, align=8];
// IR-NEXT:     type @type[[TYPE_soft_fn:[0-9]+]] soft_fn = ptr<fn aapcs(f32, f64) -> f32>;
// IR-NEXT:     fn %[[VALUE_soft:[0-9]+]] @soft(%[[VALUE_a:[0-9]+]] a: f32, %[[VALUE_b:[0-9]+]] b: f64) -> f32 [linkage=external] [abi=aapcs32 aapcs(scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_vfp:[0-9]+]] @vfp(%[[VALUE_a_2:[0-9]+]] a: f32, %[[VALUE_b_2:[0-9]+]] b: f64) -> f32 [linkage=external] [abi=aapcs32_hard_float aapcs_vfp(scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_vfp_variadic:[0-9]+]] @vfp_variadic(%[[VALUE_a_3:[0-9]+]] a: f32, ...) -> f32 [linkage=external] [abi=aapcs32 aapcs_vfp(scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_pick:[0-9]+]] @pick() -> ptr<fn aapcs(f32, f64) -> f32> [linkage=external] [fallthrough=ub_if_used] [c="soft_fn(void)"] {
// IR-NEXT:         return function_decay<ptr<fn aapcs(f32, f64) -> f32>>(%[[VALUE_soft]]) [c="soft_fn"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_use:[0-9]+]] @use() -> f32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<f32>(add<f32>(add<f32>(call<f32, abi=aapcs32 aapcs(scalar, scalar) -> scalar>(%[[VALUE_soft]], const<f32>(1.0), const<f64>(2.0)), call<f32, abi=aapcs32_hard_float aapcs_vfp(scalar, scalar) -> scalar>(%[[VALUE_vfp]], const<f32>(3.0), const<f64>(4.0))), call<f32, abi=aapcs32 aapcs_vfp(scalar, scalar) -> scalar>(%[[VALUE_vfp_variadic]], const<f32>(5.0), const<f64>(6.0))), call<f32, abi=aapcs32 aapcs(scalar, scalar) -> scalar>(call<ptr<fn aapcs(f32, f64) -> f32>>(%[[VALUE_pick]]) [c="soft_fn"], const<f32>(7.0), const<f64>(8.0)));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
