// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-DEFINES IEEE
// SLATE-FILECHECK-PREFIX-ARGS IEEE -mfp16-format=ieee
// SLATE-FILECHECK-DEFINES ALT
// SLATE-FILECHECK-PREFIX-ARGS ALT -mfp16-format=alternative
// SLATE-FILECHECK-DEFINES NONE
// SLATE-FILECHECK-PREFIX-ARGS NONE -mfp16-format=ieee -mfp16-format=none
// SLATE-FILECHECK-DEFINES V82-FP16
// SLATE-FILECHECK-PREFIX-ARGS V82-FP16 -march=armv8.2-a+fp16
// SLATE-FILECHECK-DEFINES V82-FP16-NONE
// SLATE-FILECHECK-PREFIX-ARGS V82-FP16-NONE -march=armv8.2-a+fp16 -mfp16-format=none

int dummy;
#ifdef __ARM_FP16_FORMAT_IEEE
int has_ieee;
#endif
#ifdef __ARM_FP16_FORMAT_ALTERNATIVE
int has_alt;
#endif
#ifdef __ARM_FP16_ARGS
int has_args;
#endif

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT

// SLATE-FILECHECK-BEGIN IEEE
// IEEE: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// IEEE-NEXT: global %[[V1:[0-9]+]] has_ieee: i32 [storage=static] [linkage=external];
// IEEE-NEXT: global %[[V2:[0-9]+]] has_args: i32 [storage=static] [linkage=external];
// IEEE-NEXT: }
// SLATE-FILECHECK-END IEEE

// SLATE-FILECHECK-BEGIN ALT
// ALT: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// ALT-NEXT: global %[[V1:[0-9]+]] has_alt: i32 [storage=static] [linkage=external];
// ALT-NEXT: global %[[V2:[0-9]+]] has_args: i32 [storage=static] [linkage=external];
// ALT-NEXT: }
// SLATE-FILECHECK-END ALT

// SLATE-FILECHECK-BEGIN NONE
// NONE: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// NONE-NEXT: }
// SLATE-FILECHECK-END NONE

// SLATE-FILECHECK-BEGIN V82-FP16
// V82-FP16: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT: global %[[V1:[0-9]+]] has_ieee: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT: global %[[V2:[0-9]+]] has_args: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT: }
// SLATE-FILECHECK-END V82-FP16

// SLATE-FILECHECK-BEGIN V82-FP16-NONE
// V82-FP16-NONE: global %[[V0:[0-9]+]] dummy: i32 [storage=static] [linkage=external];
// V82-FP16-NONE-NEXT: }
// SLATE-FILECHECK-END V82-FP16-NONE
