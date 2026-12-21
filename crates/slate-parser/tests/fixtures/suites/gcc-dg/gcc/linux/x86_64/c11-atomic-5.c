/* PR c/82679 */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

typedef _Atomic int A[10];
A a;

typedef _Atomic int I;
typedef I T[10];
T t;

// SLATE-FILECHECK-STD DEFAULT gnu11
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
// DEFAULT-NEXT:     type @type[[TYPE_A:[0-9]+]] A = array<i32, 10>;
// DEFAULT-NEXT:     type @type[[TYPE_I:[0-9]+]] I = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T:[0-9]+]] T = array<i32, 10> [c="I[10]"];
// DEFAULT-NEXT:     global %[[VALUE_a:[0-9]+]] a: atomic array<i32, 10> [storage=static] [align=16] [linkage=external] [c="A"];
// DEFAULT-NEXT:     global %[[VALUE_t:[0-9]+]] t: atomic array<i32, 10> [storage=static] [align=16] [linkage=external] [c="T"];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
