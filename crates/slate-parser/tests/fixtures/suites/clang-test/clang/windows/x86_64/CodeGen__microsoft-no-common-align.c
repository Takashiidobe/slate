typedef float TooLargeAlignment __attribute__((__vector_size__(64)));
typedef float NormalAlignment __attribute__((__vector_size__(4)));

TooLargeAlignment TooBig;
NormalAlignment JustRight;

TooLargeAlignment *IsAPointer;

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu17

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-pc-windows-msvc" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f64;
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
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_TooLargeAlignment:[0-9]+]] TooLargeAlignment = vector<f32, 16>;
// DEFAULT-NEXT:     type @type[[TYPE_NormalAlignment:[0-9]+]] NormalAlignment = vector<f32, 1>;
// DEFAULT-NEXT:     global %[[VALUE_TooBig:[0-9]+]] TooBig: vector<f32, 16> [storage=static] [linkage=external] [c="TooLargeAlignment"];
// DEFAULT-NEXT:     global %[[VALUE_JustRight:[0-9]+]] JustRight: vector<f32, 1> [storage=static] [linkage=external] [c="NormalAlignment"];
// DEFAULT-NEXT:     global %[[VALUE_IsAPointer:[0-9]+]] IsAPointer: ptr<vector<f32, 16>> [storage=static] [linkage=external] [c="TooLargeAlignment *"];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
