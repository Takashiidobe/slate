// SLATE-FILECHECK-DEFINES CHECK
// SLATE-FILECHECK-ARGS --dump-ir -march=haswell

#ifdef __AVX2__
int has__AVX2__;
#endif
#ifdef __BMI2__
int has__BMI2__;
#endif
#ifdef __FMA__
int has__FMA__;
#endif
#ifdef __AVX512F__
int has__AVX512F__;
#endif
#ifdef __haswell__
int has__haswell__;
#endif
#ifdef __core_avx2__
int has__core_avx2__;
#endif
#ifdef __tune_haswell__
int has__tune_haswell__;
#endif
#ifdef __tune_core_avx2__
int has__tune_core_avx2__;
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
// CHECK-NEXT:     atomic_layout = unchanged;
// CHECK-NEXT:     alloca [padding=8, align=32];
// CHECK-NEXT:     global %[[VALUE_has__AVX2__:[0-9]+]] has__AVX2__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__BMI2__:[0-9]+]] has__BMI2__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__FMA__:[0-9]+]] has__FMA__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__haswell__:[0-9]+]] has__haswell__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__core_avx2__:[0-9]+]] has__core_avx2__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__tune_haswell__:[0-9]+]] has__tune_haswell__: i32 [storage=static] [linkage=external];
// CHECK-NEXT:     global %[[VALUE_has__tune_core_avx2__:[0-9]+]] has__tune_core_avx2__: i32 [storage=static] [linkage=external];
// CHECK-NEXT: }
// SLATE-FILECHECK-END CHECK
