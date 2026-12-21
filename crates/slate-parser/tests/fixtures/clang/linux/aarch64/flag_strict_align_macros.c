// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES BASE
// SLATE-FILECHECK-DEFINES STRICT
// SLATE-FILECHECK-PREFIX-ARGS STRICT -mstrict-align
// SLATE-FILECHECK-DEFINES NO-STRICT
// SLATE-FILECHECK-PREFIX-ARGS NO-STRICT -mstrict-align -mno-strict-align
// SLATE-FILECHECK-DEFINES NO-UNALIGNED
// SLATE-FILECHECK-PREFIX-ARGS NO-UNALIGNED -mno-unaligned-access
// SLATE-FILECHECK-DEFINES LAST-WINS
// SLATE-FILECHECK-PREFIX-ARGS LAST-WINS -mstrict-align -munaligned-access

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
// BASE-NEXT:     atomic_layout = promote;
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
// STRICT-NEXT:     atomic_layout = promote;
// STRICT-NEXT: }
// SLATE-FILECHECK-END STRICT
// SLATE-FILECHECK-BEGIN NO-STRICT
// NO-STRICT: module {
// NO-STRICT-NEXT:     target "aarch64-unknown-linux-gnu" {
// NO-STRICT-NEXT:         endian = little;
// NO-STRICT-NEXT:         pointer [size=8, align=8];
// NO-STRICT-NEXT:         stack_alignment = 16;
// NO-STRICT-NEXT:         long_double = f128;
// NO-STRICT-NEXT:         storage bool [size=1, align=1];
// NO-STRICT-NEXT:         storage i8, u8 [size=1, align=1];
// NO-STRICT-NEXT:         storage i16, u16 [size=2, align=2];
// NO-STRICT-NEXT:         storage i32, u32 [size=4, align=4];
// NO-STRICT-NEXT:         storage i64, u64 [size=8, align=8];
// NO-STRICT-NEXT:         storage i128, u128 [size=16, align=16];
// NO-STRICT-NEXT:         storage bf16 [size=2, align=2];
// NO-STRICT-NEXT:         storage f16 [size=2, align=2];
// NO-STRICT-NEXT:         storage f32 [size=4, align=4];
// NO-STRICT-NEXT:         storage f64 [size=8, align=8];
// NO-STRICT-NEXT:         storage f128 [size=16, align=16];
// NO-STRICT-NEXT:         storage d32 [size=4, align=4];
// NO-STRICT-NEXT:         storage d64 [size=8, align=8];
// NO-STRICT-NEXT:         storage d128 [size=16, align=16];
// NO-STRICT-NEXT:     }
// NO-STRICT-NEXT:     atomic_layout = promote;
// NO-STRICT-NEXT:     global %[[VALUE_val__ARM_FEATURE_UNALIGNED:[0-9]+]] val__ARM_FEATURE_UNALIGNED: array<i32, 1> [storage=static] [linkage=external];
// NO-STRICT-NEXT: }
// SLATE-FILECHECK-END NO-STRICT
// SLATE-FILECHECK-BEGIN NO-UNALIGNED
// NO-UNALIGNED: module {
// NO-UNALIGNED-NEXT:     target "aarch64-unknown-linux-gnu" {
// NO-UNALIGNED-NEXT:         endian = little;
// NO-UNALIGNED-NEXT:         pointer [size=8, align=8];
// NO-UNALIGNED-NEXT:         stack_alignment = 16;
// NO-UNALIGNED-NEXT:         long_double = f128;
// NO-UNALIGNED-NEXT:         storage bool [size=1, align=1];
// NO-UNALIGNED-NEXT:         storage i8, u8 [size=1, align=1];
// NO-UNALIGNED-NEXT:         storage i16, u16 [size=2, align=2];
// NO-UNALIGNED-NEXT:         storage i32, u32 [size=4, align=4];
// NO-UNALIGNED-NEXT:         storage i64, u64 [size=8, align=8];
// NO-UNALIGNED-NEXT:         storage i128, u128 [size=16, align=16];
// NO-UNALIGNED-NEXT:         storage bf16 [size=2, align=2];
// NO-UNALIGNED-NEXT:         storage f16 [size=2, align=2];
// NO-UNALIGNED-NEXT:         storage f32 [size=4, align=4];
// NO-UNALIGNED-NEXT:         storage f64 [size=8, align=8];
// NO-UNALIGNED-NEXT:         storage f128 [size=16, align=16];
// NO-UNALIGNED-NEXT:         storage d32 [size=4, align=4];
// NO-UNALIGNED-NEXT:         storage d64 [size=8, align=8];
// NO-UNALIGNED-NEXT:         storage d128 [size=16, align=16];
// NO-UNALIGNED-NEXT:     }
// NO-UNALIGNED-NEXT:     atomic_layout = promote;
// NO-UNALIGNED-NEXT: }
// SLATE-FILECHECK-END NO-UNALIGNED
// SLATE-FILECHECK-BEGIN LAST-WINS
// LAST-WINS: module {
// LAST-WINS-NEXT:     target "aarch64-unknown-linux-gnu" {
// LAST-WINS-NEXT:         endian = little;
// LAST-WINS-NEXT:         pointer [size=8, align=8];
// LAST-WINS-NEXT:         stack_alignment = 16;
// LAST-WINS-NEXT:         long_double = f128;
// LAST-WINS-NEXT:         storage bool [size=1, align=1];
// LAST-WINS-NEXT:         storage i8, u8 [size=1, align=1];
// LAST-WINS-NEXT:         storage i16, u16 [size=2, align=2];
// LAST-WINS-NEXT:         storage i32, u32 [size=4, align=4];
// LAST-WINS-NEXT:         storage i64, u64 [size=8, align=8];
// LAST-WINS-NEXT:         storage i128, u128 [size=16, align=16];
// LAST-WINS-NEXT:         storage bf16 [size=2, align=2];
// LAST-WINS-NEXT:         storage f16 [size=2, align=2];
// LAST-WINS-NEXT:         storage f32 [size=4, align=4];
// LAST-WINS-NEXT:         storage f64 [size=8, align=8];
// LAST-WINS-NEXT:         storage f128 [size=16, align=16];
// LAST-WINS-NEXT:         storage d32 [size=4, align=4];
// LAST-WINS-NEXT:         storage d64 [size=8, align=8];
// LAST-WINS-NEXT:         storage d128 [size=16, align=16];
// LAST-WINS-NEXT:     }
// LAST-WINS-NEXT:     atomic_layout = promote;
// LAST-WINS-NEXT:     global %[[VALUE_val__ARM_FEATURE_UNALIGNED:[0-9]+]] val__ARM_FEATURE_UNALIGNED: array<i32, 1> [storage=static] [linkage=external];
// LAST-WINS-NEXT: }
// SLATE-FILECHECK-END LAST-WINS
