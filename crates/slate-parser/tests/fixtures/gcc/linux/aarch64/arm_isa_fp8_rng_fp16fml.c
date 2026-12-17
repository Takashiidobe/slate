// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES FP16FML
// SLATE-FILECHECK-PREFIX-ARGS FP16FML -march=armv8.2-a+fp16fml
// SLATE-FILECHECK-DEFINES RNG
// SLATE-FILECHECK-PREFIX-ARGS RNG -march=armv8.5-a+rng
// SLATE-FILECHECK-DEFINES V9-EXTS
// SLATE-FILECHECK-PREFIX-ARGS V9-EXTS -march=armv9-a+fp8+fp8dot4+fp8dot2+fp8fma+faminmax+lut
// SLATE-FILECHECK-DEFINES NOFP8
// SLATE-FILECHECK-PREFIX-ARGS NOFP8 -march=armv9-a+fp8dot4+nofp8
// SLATE-FILECHECK-DEFINES NOSIMD
// SLATE-FILECHECK-PREFIX-ARGS NOSIMD -march=armv9-a+fp8+faminmax+lut+nosimd

int dummy;
#ifdef __ARM_NEON
int has_neon;
#endif
#ifdef __ARM_FEATURE_FP16_FML
int has_fp16_fml;
#endif
#ifdef __ARM_FEATURE_RNG
int has_rng;
#endif
#ifdef __ARM_FEATURE_FP8
int has_fp8;
#endif
#ifdef __ARM_FEATURE_FP8DOT4
int has_fp8dot4;
#endif
#ifdef __ARM_FEATURE_FP8DOT2
int has_fp8dot2;
#endif
#ifdef __ARM_FEATURE_FP8FMA
int has_fp8fma;
#endif
#ifdef __ARM_FEATURE_FAMINMAX
int has_faminmax;
#endif
#ifdef __ARM_FEATURE_LUT
int has_lut;
#endif

// SLATE-FILECHECK-BEGIN FP16FML
// FP16FML: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// FP16FML-NEXT: global %[[V1:[0-9]+]] has_neon: i32 [storage=static] [linkage=external];
// FP16FML-NEXT: global %[[V2:[0-9]+]] has_fp16_fml: i32 [storage=static] [linkage=external];
// FP16FML-NEXT: }
// SLATE-FILECHECK-END FP16FML

// SLATE-FILECHECK-BEGIN RNG
// RNG: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// RNG-NEXT: global %[[V1:[0-9]+]] has_neon: i32 [storage=static] [linkage=external];
// RNG-NEXT: global %[[V2:[0-9]+]] has_rng: i32 [storage=static] [linkage=external];
// RNG-NEXT: }
// SLATE-FILECHECK-END RNG

// SLATE-FILECHECK-BEGIN V9-EXTS
// V9-EXTS: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V1:[0-9]+]] has_neon: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V2:[0-9]+]] has_fp16_fml: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V3:[0-9]+]] has_fp8: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V4:[0-9]+]] has_fp8dot4: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V5:[0-9]+]] has_fp8dot2: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V6:[0-9]+]] has_fp8fma: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V7:[0-9]+]] has_faminmax: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: global %[[V8:[0-9]+]] has_lut: i32 [storage=static] [linkage=external];
// V9-EXTS-NEXT: }
// SLATE-FILECHECK-END V9-EXTS

// SLATE-FILECHECK-BEGIN NOFP8
// NOFP8: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// NOFP8-NEXT: global %[[V1:[0-9]+]] has_neon: i32 [storage=static] [linkage=external];
// NOFP8-NEXT: global %[[V2:[0-9]+]] has_fp16_fml: i32 [storage=static] [linkage=external];
// NOFP8-NEXT: }
// SLATE-FILECHECK-END NOFP8

// SLATE-FILECHECK-BEGIN NOSIMD
// NOSIMD: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// NOSIMD-NEXT: }
// SLATE-FILECHECK-END NOSIMD
