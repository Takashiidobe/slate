// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES BASE
// SLATE-FILECHECK-DEFINES STRICT
// SLATE-FILECHECK-PREFIX-ARGS STRICT -mstrict-align

#ifdef __ARM_FEATURE_UNALIGNED
int val__ARM_FEATURE_UNALIGNED[__ARM_FEATURE_UNALIGNED];
#endif

// SLATE-FILECHECK-BEGIN BASE
// BASE: module {
// BASE-NEXT:     target "aarch64-unknown-linux-gnu" {
// BASE-NEXT:         endian = little;
// BASE-NEXT:         pointer [size=8, align=8];
// BASE-NEXT:         stack_alignment = 16;
// BASE-NEXT:         long_double = f128;
// BASE-NEXT:         storage bool [size=1, align=1];
// BASE-NEXT:         storage i8, u8 [size=1, align=1];
// BASE-NEXT:         storage i16, u16 [size=2, align=2];
// BASE-NEXT:         storage i32, u32 [size=4, align=4];
// BASE-NEXT:         storage i64, u64 [size=8, align=8];
// BASE-NEXT:         storage i128, u128 [size=16, align=16];
// BASE-NEXT:         storage bf16 [size=2, align=2];
// BASE-NEXT:         storage f16 [size=2, align=2];
// BASE-NEXT:         storage f32 [size=4, align=4];
// BASE-NEXT:         storage f64 [size=8, align=8];
// BASE-NEXT:         storage f128 [size=16, align=16];
// BASE-NEXT:         storage d32 [size=4, align=4];
// BASE-NEXT:         storage d64 [size=8, align=8];
// BASE-NEXT:         storage d128 [size=16, align=16];
// BASE-NEXT:     }
// BASE-NEXT:     atomic_layout = unchanged;
// BASE-NEXT:     global %[[VALUE_val__ARM_FEATURE_UNALIGNED:[0-9]+]] val__ARM_FEATURE_UNALIGNED: array<i32, 1> [storage=static] [linkage=external];
// BASE-NEXT: }
// SLATE-FILECHECK-END BASE
// SLATE-FILECHECK-BEGIN STRICT
// STRICT: module {
// STRICT-NEXT:     target "aarch64-unknown-linux-gnu" {
// STRICT-NEXT:         endian = little;
// STRICT-NEXT:         pointer [size=8, align=8];
// STRICT-NEXT:         stack_alignment = 16;
// STRICT-NEXT:         long_double = f128;
// STRICT-NEXT:         storage bool [size=1, align=1];
// STRICT-NEXT:         storage i8, u8 [size=1, align=1];
// STRICT-NEXT:         storage i16, u16 [size=2, align=2];
// STRICT-NEXT:         storage i32, u32 [size=4, align=4];
// STRICT-NEXT:         storage i64, u64 [size=8, align=8];
// STRICT-NEXT:         storage i128, u128 [size=16, align=16];
// STRICT-NEXT:         storage bf16 [size=2, align=2];
// STRICT-NEXT:         storage f16 [size=2, align=2];
// STRICT-NEXT:         storage f32 [size=4, align=4];
// STRICT-NEXT:         storage f64 [size=8, align=8];
// STRICT-NEXT:         storage f128 [size=16, align=16];
// STRICT-NEXT:         storage d32 [size=4, align=4];
// STRICT-NEXT:         storage d64 [size=8, align=8];
// STRICT-NEXT:         storage d128 [size=16, align=16];
// STRICT-NEXT:     }
// STRICT-NEXT:     atomic_layout = unchanged;
// STRICT-NEXT:     global %[[VALUE_val__ARM_FEATURE_UNALIGNED:[0-9]+]] val__ARM_FEATURE_UNALIGNED: array<i32, 1> [storage=static] [linkage=external];
// STRICT-NEXT: }
// SLATE-FILECHECK-END STRICT
