// SLATE-FILECHECK-DEFINES CHECK
// SLATE-FILECHECK-ARGS --dump-ir -march=corei7

#ifdef __SSE4_2__
int has__SSE4_2__;
#endif
#ifdef __POPCNT__
int has__POPCNT__;
#endif
#ifdef __AVX__
int has__AVX__;
#endif
#ifdef __corei7__
int has__corei7__;
#endif
#ifdef __tune_corei7__
int has__tune_corei7__;
#endif

// SLATE-FILECHECK-BEGIN CHECK
// CHECK: module {
// CHECK-NEXT:     target "x86_64-unknown-linux-gnu" {
// CHECK-NEXT:         endian = little;
// CHECK-NEXT:         pointer [size=8, align=8];
// CHECK-NEXT:         stack_alignment = 16;
// CHECK-NEXT:         long_double = f80;
// CHECK-NEXT:         storage bool [size=1, align=1];
// CHECK-NEXT:         storage i8, u8 [size=1, align=1];
// CHECK-NEXT:         storage i16, u16 [size=2, align=2];
// CHECK-NEXT:         storage i32, u32 [size=4, align=4];
// CHECK-NEXT:         storage i64, u64 [size=8, align=8];
// CHECK-NEXT:         storage i128, u128 [size=16, align=16];
// CHECK-NEXT:         storage bf16 [size=2, align=2];
// CHECK-NEXT:         storage f16 [size=2, align=2];
// CHECK-NEXT:         storage f32 [size=4, align=4];
// CHECK-NEXT:         storage f64 [size=8, align=8];
// CHECK-NEXT:         storage f80 [size=16, align=16];
// CHECK-NEXT:         storage f128 [size=16, align=16];
// CHECK-NEXT:         storage d32 [size=4, align=4];
// CHECK-NEXT:         storage d64 [size=8, align=8];
// CHECK-NEXT:         storage d128 [size=16, align=16];
// CHECK-NEXT:     }
// CHECK-NEXT:     atomic_layout = promote;
// CHECK-NEXT:     global %[[VALUE_has__SSE4_2__:[0-9]+]] has__SSE4_2__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__POPCNT__:[0-9]+]] has__POPCNT__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__corei7__:[0-9]+]] has__corei7__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__tune_corei7__:[0-9]+]] has__tune_corei7__: i32 [storage=static] [linkage=external];
// CHECK-NEXT: }
// SLATE-FILECHECK-END CHECK
