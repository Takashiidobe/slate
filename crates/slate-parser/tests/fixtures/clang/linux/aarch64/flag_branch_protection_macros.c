// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES BASE
// SLATE-FILECHECK-DEFINES NONE
// SLATE-FILECHECK-PREFIX-ARGS NONE -mbranch-protection=none
// SLATE-FILECHECK-DEFINES STANDARD
// SLATE-FILECHECK-PREFIX-ARGS STANDARD -mbranch-protection=standard
// SLATE-FILECHECK-DEFINES PAC-RET
// SLATE-FILECHECK-PREFIX-ARGS PAC-RET -mbranch-protection=pac-ret
// SLATE-FILECHECK-DEFINES LEAF-BKEY
// SLATE-FILECHECK-PREFIX-ARGS LEAF-BKEY -mbranch-protection=pac-ret+leaf+b-key
// SLATE-FILECHECK-DEFINES BTI-PAC-RET
// SLATE-FILECHECK-PREFIX-ARGS BTI-PAC-RET -mbranch-protection=bti+pac-ret
// SLATE-FILECHECK-DEFINES GCS
// SLATE-FILECHECK-PREFIX-ARGS GCS -mbranch-protection=gcs
// SLATE-FILECHECK-DEFINES PC
// SLATE-FILECHECK-PREFIX-ARGS PC -mbranch-protection=pac-ret+leaf+pc

#ifdef __ARM_FEATURE_PAC_DEFAULT
int val__ARM_FEATURE_PAC_DEFAULT[__ARM_FEATURE_PAC_DEFAULT];
#endif
#ifdef __ARM_FEATURE_BTI_DEFAULT
int val__ARM_FEATURE_BTI_DEFAULT[__ARM_FEATURE_BTI_DEFAULT];
#endif
#ifdef __ARM_FEATURE_GCS_DEFAULT
int val__ARM_FEATURE_GCS_DEFAULT[__ARM_FEATURE_GCS_DEFAULT];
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
// BASE-NEXT: }
// SLATE-FILECHECK-END BASE
// SLATE-FILECHECK-BEGIN NONE
// NONE: module {
// NONE-NEXT:     target "aarch64-unknown-linux-gnu" {
// NONE-NEXT:         endian = little;
// NONE-NEXT:         pointer [size=8, align=8];
// NONE-NEXT:         stack_alignment = 16;
// NONE-NEXT:         long_double = f128;
// NONE-NEXT:         storage bool [size=1, align=1];
// NONE-NEXT:         storage i8, u8 [size=1, align=1];
// NONE-NEXT:         storage i16, u16 [size=2, align=2];
// NONE-NEXT:         storage i32, u32 [size=4, align=4];
// NONE-NEXT:         storage i64, u64 [size=8, align=8];
// NONE-NEXT:         storage i128, u128 [size=16, align=16];
// NONE-NEXT:         storage bf16 [size=2, align=2];
// NONE-NEXT:         storage f16 [size=2, align=2];
// NONE-NEXT:         storage f32 [size=4, align=4];
// NONE-NEXT:         storage f64 [size=8, align=8];
// NONE-NEXT:         storage f128 [size=16, align=16];
// NONE-NEXT:         storage d32 [size=4, align=4];
// NONE-NEXT:         storage d64 [size=8, align=8];
// NONE-NEXT:         storage d128 [size=16, align=16];
// NONE-NEXT:     }
// NONE-NEXT:     atomic_layout = promote;
// NONE-NEXT: }
// SLATE-FILECHECK-END NONE
// SLATE-FILECHECK-BEGIN STANDARD
// STANDARD: module {
// STANDARD-NEXT:     target "aarch64-unknown-linux-gnu" {
// STANDARD-NEXT:         endian = little;
// STANDARD-NEXT:         pointer [size=8, align=8];
// STANDARD-NEXT:         stack_alignment = 16;
// STANDARD-NEXT:         long_double = f128;
// STANDARD-NEXT:         storage bool [size=1, align=1];
// STANDARD-NEXT:         storage i8, u8 [size=1, align=1];
// STANDARD-NEXT:         storage i16, u16 [size=2, align=2];
// STANDARD-NEXT:         storage i32, u32 [size=4, align=4];
// STANDARD-NEXT:         storage i64, u64 [size=8, align=8];
// STANDARD-NEXT:         storage i128, u128 [size=16, align=16];
// STANDARD-NEXT:         storage bf16 [size=2, align=2];
// STANDARD-NEXT:         storage f16 [size=2, align=2];
// STANDARD-NEXT:         storage f32 [size=4, align=4];
// STANDARD-NEXT:         storage f64 [size=8, align=8];
// STANDARD-NEXT:         storage f128 [size=16, align=16];
// STANDARD-NEXT:         storage d32 [size=4, align=4];
// STANDARD-NEXT:         storage d64 [size=8, align=8];
// STANDARD-NEXT:         storage d128 [size=16, align=16];
// STANDARD-NEXT:     }
// STANDARD-NEXT:     atomic_layout = promote;
// STANDARD-NEXT:     global %[[VALUE_val__ARM_FEATURE_PAC_DEFAULT:[0-9]+]] val__ARM_FEATURE_PAC_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// STANDARD-NEXT:     global %[[VALUE_val__ARM_FEATURE_BTI_DEFAULT:[0-9]+]] val__ARM_FEATURE_BTI_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// STANDARD-NEXT:     global %[[VALUE_val__ARM_FEATURE_GCS_DEFAULT:[0-9]+]] val__ARM_FEATURE_GCS_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// STANDARD-NEXT: }
// SLATE-FILECHECK-END STANDARD
// SLATE-FILECHECK-BEGIN PAC-RET
// PAC-RET: module {
// PAC-RET-NEXT:     target "aarch64-unknown-linux-gnu" {
// PAC-RET-NEXT:         endian = little;
// PAC-RET-NEXT:         pointer [size=8, align=8];
// PAC-RET-NEXT:         stack_alignment = 16;
// PAC-RET-NEXT:         long_double = f128;
// PAC-RET-NEXT:         storage bool [size=1, align=1];
// PAC-RET-NEXT:         storage i8, u8 [size=1, align=1];
// PAC-RET-NEXT:         storage i16, u16 [size=2, align=2];
// PAC-RET-NEXT:         storage i32, u32 [size=4, align=4];
// PAC-RET-NEXT:         storage i64, u64 [size=8, align=8];
// PAC-RET-NEXT:         storage i128, u128 [size=16, align=16];
// PAC-RET-NEXT:         storage bf16 [size=2, align=2];
// PAC-RET-NEXT:         storage f16 [size=2, align=2];
// PAC-RET-NEXT:         storage f32 [size=4, align=4];
// PAC-RET-NEXT:         storage f64 [size=8, align=8];
// PAC-RET-NEXT:         storage f128 [size=16, align=16];
// PAC-RET-NEXT:         storage d32 [size=4, align=4];
// PAC-RET-NEXT:         storage d64 [size=8, align=8];
// PAC-RET-NEXT:         storage d128 [size=16, align=16];
// PAC-RET-NEXT:     }
// PAC-RET-NEXT:     atomic_layout = promote;
// PAC-RET-NEXT:     global %[[VALUE_val__ARM_FEATURE_PAC_DEFAULT:[0-9]+]] val__ARM_FEATURE_PAC_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// PAC-RET-NEXT: }
// SLATE-FILECHECK-END PAC-RET
// SLATE-FILECHECK-BEGIN LEAF-BKEY
// LEAF-BKEY: module {
// LEAF-BKEY-NEXT:     target "aarch64-unknown-linux-gnu" {
// LEAF-BKEY-NEXT:         endian = little;
// LEAF-BKEY-NEXT:         pointer [size=8, align=8];
// LEAF-BKEY-NEXT:         stack_alignment = 16;
// LEAF-BKEY-NEXT:         long_double = f128;
// LEAF-BKEY-NEXT:         storage bool [size=1, align=1];
// LEAF-BKEY-NEXT:         storage i8, u8 [size=1, align=1];
// LEAF-BKEY-NEXT:         storage i16, u16 [size=2, align=2];
// LEAF-BKEY-NEXT:         storage i32, u32 [size=4, align=4];
// LEAF-BKEY-NEXT:         storage i64, u64 [size=8, align=8];
// LEAF-BKEY-NEXT:         storage i128, u128 [size=16, align=16];
// LEAF-BKEY-NEXT:         storage bf16 [size=2, align=2];
// LEAF-BKEY-NEXT:         storage f16 [size=2, align=2];
// LEAF-BKEY-NEXT:         storage f32 [size=4, align=4];
// LEAF-BKEY-NEXT:         storage f64 [size=8, align=8];
// LEAF-BKEY-NEXT:         storage f128 [size=16, align=16];
// LEAF-BKEY-NEXT:         storage d32 [size=4, align=4];
// LEAF-BKEY-NEXT:         storage d64 [size=8, align=8];
// LEAF-BKEY-NEXT:         storage d128 [size=16, align=16];
// LEAF-BKEY-NEXT:     }
// LEAF-BKEY-NEXT:     atomic_layout = promote;
// LEAF-BKEY-NEXT:     global %[[VALUE_val__ARM_FEATURE_PAC_DEFAULT:[0-9]+]] val__ARM_FEATURE_PAC_DEFAULT: array<i32, 6> [storage=static] [linkage=external];
// LEAF-BKEY-NEXT: }
// SLATE-FILECHECK-END LEAF-BKEY
// SLATE-FILECHECK-BEGIN BTI-PAC-RET
// BTI-PAC-RET: module {
// BTI-PAC-RET-NEXT:     target "aarch64-unknown-linux-gnu" {
// BTI-PAC-RET-NEXT:         endian = little;
// BTI-PAC-RET-NEXT:         pointer [size=8, align=8];
// BTI-PAC-RET-NEXT:         stack_alignment = 16;
// BTI-PAC-RET-NEXT:         long_double = f128;
// BTI-PAC-RET-NEXT:         storage bool [size=1, align=1];
// BTI-PAC-RET-NEXT:         storage i8, u8 [size=1, align=1];
// BTI-PAC-RET-NEXT:         storage i16, u16 [size=2, align=2];
// BTI-PAC-RET-NEXT:         storage i32, u32 [size=4, align=4];
// BTI-PAC-RET-NEXT:         storage i64, u64 [size=8, align=8];
// BTI-PAC-RET-NEXT:         storage i128, u128 [size=16, align=16];
// BTI-PAC-RET-NEXT:         storage bf16 [size=2, align=2];
// BTI-PAC-RET-NEXT:         storage f16 [size=2, align=2];
// BTI-PAC-RET-NEXT:         storage f32 [size=4, align=4];
// BTI-PAC-RET-NEXT:         storage f64 [size=8, align=8];
// BTI-PAC-RET-NEXT:         storage f128 [size=16, align=16];
// BTI-PAC-RET-NEXT:         storage d32 [size=4, align=4];
// BTI-PAC-RET-NEXT:         storage d64 [size=8, align=8];
// BTI-PAC-RET-NEXT:         storage d128 [size=16, align=16];
// BTI-PAC-RET-NEXT:     }
// BTI-PAC-RET-NEXT:     atomic_layout = promote;
// BTI-PAC-RET-NEXT:     global %[[VALUE_val__ARM_FEATURE_PAC_DEFAULT:[0-9]+]] val__ARM_FEATURE_PAC_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// BTI-PAC-RET-NEXT:     global %[[VALUE_val__ARM_FEATURE_BTI_DEFAULT:[0-9]+]] val__ARM_FEATURE_BTI_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// BTI-PAC-RET-NEXT: }
// SLATE-FILECHECK-END BTI-PAC-RET
// SLATE-FILECHECK-BEGIN GCS
// GCS: module {
// GCS-NEXT:     target "aarch64-unknown-linux-gnu" {
// GCS-NEXT:         endian = little;
// GCS-NEXT:         pointer [size=8, align=8];
// GCS-NEXT:         stack_alignment = 16;
// GCS-NEXT:         long_double = f128;
// GCS-NEXT:         storage bool [size=1, align=1];
// GCS-NEXT:         storage i8, u8 [size=1, align=1];
// GCS-NEXT:         storage i16, u16 [size=2, align=2];
// GCS-NEXT:         storage i32, u32 [size=4, align=4];
// GCS-NEXT:         storage i64, u64 [size=8, align=8];
// GCS-NEXT:         storage i128, u128 [size=16, align=16];
// GCS-NEXT:         storage bf16 [size=2, align=2];
// GCS-NEXT:         storage f16 [size=2, align=2];
// GCS-NEXT:         storage f32 [size=4, align=4];
// GCS-NEXT:         storage f64 [size=8, align=8];
// GCS-NEXT:         storage f128 [size=16, align=16];
// GCS-NEXT:         storage d32 [size=4, align=4];
// GCS-NEXT:         storage d64 [size=8, align=8];
// GCS-NEXT:         storage d128 [size=16, align=16];
// GCS-NEXT:     }
// GCS-NEXT:     atomic_layout = promote;
// GCS-NEXT:     global %[[VALUE_val__ARM_FEATURE_GCS_DEFAULT:[0-9]+]] val__ARM_FEATURE_GCS_DEFAULT: array<i32, 1> [storage=static] [linkage=external];
// GCS-NEXT: }
// SLATE-FILECHECK-END GCS
// SLATE-FILECHECK-BEGIN PC
// PC: module {
// PC-NEXT:     target "aarch64-unknown-linux-gnu" {
// PC-NEXT:         endian = little;
// PC-NEXT:         pointer [size=8, align=8];
// PC-NEXT:         stack_alignment = 16;
// PC-NEXT:         long_double = f128;
// PC-NEXT:         storage bool [size=1, align=1];
// PC-NEXT:         storage i8, u8 [size=1, align=1];
// PC-NEXT:         storage i16, u16 [size=2, align=2];
// PC-NEXT:         storage i32, u32 [size=4, align=4];
// PC-NEXT:         storage i64, u64 [size=8, align=8];
// PC-NEXT:         storage i128, u128 [size=16, align=16];
// PC-NEXT:         storage bf16 [size=2, align=2];
// PC-NEXT:         storage f16 [size=2, align=2];
// PC-NEXT:         storage f32 [size=4, align=4];
// PC-NEXT:         storage f64 [size=8, align=8];
// PC-NEXT:         storage f128 [size=16, align=16];
// PC-NEXT:         storage d32 [size=4, align=4];
// PC-NEXT:         storage d64 [size=8, align=8];
// PC-NEXT:         storage d128 [size=16, align=16];
// PC-NEXT:     }
// PC-NEXT:     atomic_layout = promote;
// PC-NEXT:     global %[[VALUE_val__ARM_FEATURE_PAC_DEFAULT:[0-9]+]] val__ARM_FEATURE_PAC_DEFAULT: array<i32, 13> [storage=static] [linkage=external];
// PC-NEXT: }
// SLATE-FILECHECK-END PC
