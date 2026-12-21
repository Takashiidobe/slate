#ifdef __x86_64__
int wrong_target_macro;
#else
int cleared_target_macro;
#endif
#ifdef REMOVED
int wrong_removed_macro;
#else
int removed_macro;
#endif
int final_value[ORDERED_VALUE];

// SLATE-FILECHECK-ARGS -DORDERED_VALUE=1 -UORDERED_VALUE -D ORDERED_VALUE=3 -DREMOVED=1 -U REMOVED -U__x86_64__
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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     global %[[VALUE_cleared_target_macro:[0-9]+]] cleared_target_macro: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_removed_macro:[0-9]+]] removed_macro: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_final_value:[0-9]+]] final_value: array<i32, 3> [storage=static] [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
