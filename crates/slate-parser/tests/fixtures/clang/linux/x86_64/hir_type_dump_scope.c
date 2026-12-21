// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir-types --show-metadata

typedef int Count;

Count first(Count n) {
    struct Local { int x; };
    typedef char Byte;
    return n;
}

typedef unsigned long Size;
Size second(Count n);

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_Count:[0-9]+]] Count = i32 [c="int"];
// DEFAULT-NEXT:     type @type[[TYPE_Size:[0-9]+]] Size = u64 [c="unsigned long"];
// DEFAULT-NEXT:     fn %[[VALUE_first:[0-9]+]] @first(%[[VALUE_n:[0-9]+]] n: i32 [c="Count"] [c_canon="int"] [typedef_chain="Count"]) -> i32 [linkage=external] [c="Count"] [c_canon="int"] [typedef_chain="Count"];
// DEFAULT-NEXT:     fn %[[VALUE_second:[0-9]+]] @second(%[[VALUE_n_2:[0-9]+]] n: i32 [c="Count"] [c_canon="int"] [typedef_chain="Count"]) -> u64 [linkage=external] [c="Size"] [c_canon="unsigned long"] [typedef_chain="Size"];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
