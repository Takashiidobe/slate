/* Test for restrict: in C99 only.  Test handling of arrays of restricted
   pointers.  */
/* Origin: Joseph Myers <jsm@polyomino.org.uk> */
/* { dg-do compile } */
/* { dg-options "-std=iso9899:1999 -pedantic-errors" } */

typedef int *ipa[2];

int *restrict x[2];
restrict ipa y;

void f(int *restrict a[2], restrict ipa b, int *restrict c[restrict]);

// SLATE-FILECHECK-STD DEFAULT iso9899:1999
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
// DEFAULT-NEXT:     type @type[[TYPE_ipa:[0-9]+]] ipa = array<ptr<i32>, 2>;
// DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: array<ptr<i32>, 2> [storage=static] [restrict] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_y:[0-9]+]] y: array<ptr<i32>, 2> [storage=static] [restrict] [align=16] [linkage=external] [c="restrict ipa"];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_a:[0-9]+]] a: ptr<ptr<i32>> [array=2], %[[VALUE_b:[0-9]+]] b: ptr<ptr<i32>> [array=2] [c="restrict ipa"], %[[VALUE_c:[0-9]+]] c: ptr<ptr<i32>> [restrict]) -> void [linkage=external] [c="void(int *restrict[2], restrict ipa, int *restrict[])"];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
