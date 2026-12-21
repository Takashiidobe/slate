// SLATE-FILECHECK-DEFINES LATIN1
// SLATE-FILECHECK-PREFIX-ARGS LATIN1 -finput-charset=latin1
// SLATE-FILECHECK-DEFINES CP850
// SLATE-FILECHECK-PREFIX-ARGS CP850 -finput-charset=CP850
// SLATE-FILECHECK-ARGS --compact-ir

int xý = 9;
const char text[] = "aé";
const char utf8[] = u8"é";

// SLATE-FILECHECK-BEGIN LATIN1
// LATIN1: module {
// LATIN1-NEXT:     target "x86_64-unknown-linux-gnu" {
// LATIN1-NEXT:         endian = little;
// LATIN1-NEXT:         pointer [size=8, align=8];
// LATIN1-NEXT:         stack_alignment = 16;
// LATIN1-NEXT:         long_double = f80;
// LATIN1-NEXT:         storage bool [size=1, align=1];
// LATIN1-NEXT:         storage i8, u8 [size=1, align=1];
// LATIN1-NEXT:         storage i16, u16 [size=2, align=2];
// LATIN1-NEXT:         storage i32, u32 [size=4, align=4];
// LATIN1-NEXT:         storage i64, u64 [size=8, align=8];
// LATIN1-NEXT:         storage i128, u128 [size=16, align=16];
// LATIN1-NEXT:         storage bf16 [size=2, align=2];
// LATIN1-NEXT:         storage f16 [size=2, align=2];
// LATIN1-NEXT:         storage f32 [size=4, align=4];
// LATIN1-NEXT:         storage f64 [size=8, align=8];
// LATIN1-NEXT:         storage f80 [size=16, align=16];
// LATIN1-NEXT:         storage f128 [size=16, align=16];
// LATIN1-NEXT:         storage d32 [size=4, align=4];
// LATIN1-NEXT:         storage d64 [size=8, align=8];
// LATIN1-NEXT:         storage d128 [size=16, align=16];
// LATIN1-NEXT:     }
// LATIN1-NEXT:     atomic_layout = unchanged;
// LATIN1-NEXT:     alloca [padding=8, align=16];
// LATIN1-NEXT:     global %[[VALUE0:[0-9]+]] xÃ½: i32 [storage=static] = const<i32>(9) [linkage=external];
// LATIN1-NEXT:     global %[[VALUE_text:[0-9]+]] text: array<i8, 4> [storage=static] [const] = code_units<array<i8, 4>>([97, 195, 169, 0]) [linkage=external];
// LATIN1-NEXT:     global %[[VALUE_utf8:[0-9]+]] utf8: array<i8, 3> [storage=static] [const] = code_units<array<i8, 3>>([195, 169, 0]) [linkage=external];
// LATIN1-NEXT: }
// SLATE-FILECHECK-END LATIN1
// SLATE-FILECHECK-BEGIN CP850
// CP850: module {
// CP850-NEXT:     target "x86_64-unknown-linux-gnu" {
// CP850-NEXT:         endian = little;
// CP850-NEXT:         pointer [size=8, align=8];
// CP850-NEXT:         stack_alignment = 16;
// CP850-NEXT:         long_double = f80;
// CP850-NEXT:         storage bool [size=1, align=1];
// CP850-NEXT:         storage i8, u8 [size=1, align=1];
// CP850-NEXT:         storage i16, u16 [size=2, align=2];
// CP850-NEXT:         storage i32, u32 [size=4, align=4];
// CP850-NEXT:         storage i64, u64 [size=8, align=8];
// CP850-NEXT:         storage i128, u128 [size=16, align=16];
// CP850-NEXT:         storage bf16 [size=2, align=2];
// CP850-NEXT:         storage f16 [size=2, align=2];
// CP850-NEXT:         storage f32 [size=4, align=4];
// CP850-NEXT:         storage f64 [size=8, align=8];
// CP850-NEXT:         storage f80 [size=16, align=16];
// CP850-NEXT:         storage f128 [size=16, align=16];
// CP850-NEXT:         storage d32 [size=4, align=4];
// CP850-NEXT:         storage d64 [size=8, align=8];
// CP850-NEXT:         storage d128 [size=16, align=16];
// CP850-NEXT:     }
// CP850-NEXT:     atomic_layout = unchanged;
// CP850-NEXT:     alloca [padding=8, align=16];
// CP850-NEXT:     global %[[VALUE0:[0-9]+]] xÂ²: i32 [storage=static] = const<i32>(9) [linkage=external];
// CP850-NEXT:     global %[[VALUE_text:[0-9]+]] text: array<i8, 4> [storage=static] [const] = code_units<array<i8, 4>>([97, 195, 154, 0]) [linkage=external];
// CP850-NEXT:     global %[[VALUE_utf8:[0-9]+]] utf8: array<i8, 3> [storage=static] [const] = code_units<array<i8, 3>>([195, 154, 0]) [linkage=external];
// CP850-NEXT: }
// SLATE-FILECHECK-END CP850
