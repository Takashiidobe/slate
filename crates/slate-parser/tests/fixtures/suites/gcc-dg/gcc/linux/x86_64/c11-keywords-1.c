/* Test new C23 keywords not keywords in C11.  */
/* { dg-do compile } */
/* { dg-options "-std=c11 -pedantic-errors" } */

int alignas;
int alignof;
int bool;
int constexpr;
int false;
int true;
int static_assert;
int thread_local;

// SLATE-FILECHECK-STD DEFAULT c11
// SLATE-FILECHECK-DEFINES DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     global %[[VALUE_alignas:[0-9]+]] alignas: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_alignof:[0-9]+]] alignof: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_bool:[0-9]+]] bool: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_constexpr:[0-9]+]] constexpr: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_false:[0-9]+]] false: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_true:[0-9]+]] true: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_static_assert:[0-9]+]] static_assert: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_thread_local:[0-9]+]] thread_local: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
