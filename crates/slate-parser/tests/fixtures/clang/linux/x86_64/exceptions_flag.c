#ifdef __EXCEPTIONS
int exceptions_enabled = 1;
#else
int exceptions_enabled = 0;
#endif

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-PREFIX-ARGS DEFAULT
// SLATE-FILECHECK-DEFINES ON
// SLATE-FILECHECK-PREFIX-ARGS ON -fexceptions
// SLATE-FILECHECK-DEFINES OFF
// SLATE-FILECHECK-PREFIX-ARGS OFF -fexceptions -fno-exceptions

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
// DEFAULT-NEXT:     global %[[VALUE_exceptions_enabled:[0-9]+]] exceptions_enabled: i32 [storage=static] = const<i32>(0) [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN ON
// ON: module {
// ON-NEXT:     target "x86_64-unknown-linux-gnu" {
// ON-NEXT:         endian = little;
// ON-NEXT:         pointer [size=8, align=8];
// ON-NEXT:         stack_alignment = 16;
// ON-NEXT:         long_double = f80;
// ON-NEXT:         storage bool [size=1, align=1];
// ON-NEXT:         storage i8, u8 [size=1, align=1];
// ON-NEXT:         storage i16, u16 [size=2, align=2];
// ON-NEXT:         storage i32, u32 [size=4, align=4];
// ON-NEXT:         storage i64, u64 [size=8, align=8];
// ON-NEXT:         storage i128, u128 [size=16, align=16];
// ON-NEXT:         storage bf16 [size=2, align=2];
// ON-NEXT:         storage f16 [size=2, align=2];
// ON-NEXT:         storage f32 [size=4, align=4];
// ON-NEXT:         storage f64 [size=8, align=8];
// ON-NEXT:         storage f80 [size=16, align=16];
// ON-NEXT:         storage f128 [size=16, align=16];
// ON-NEXT:         storage d32 [size=4, align=4];
// ON-NEXT:         storage d64 [size=8, align=8];
// ON-NEXT:         storage d128 [size=16, align=16];
// ON-NEXT:     }
// ON-NEXT:     atomic_layout = promote;
// ON-NEXT:     global %[[VALUE_exceptions_enabled:[0-9]+]] exceptions_enabled: i32 [storage=static] = const<i32>(1) [linkage=external];
// ON-NEXT: }
// SLATE-FILECHECK-END ON
// SLATE-FILECHECK-BEGIN OFF
// OFF: module {
// OFF-NEXT:     target "x86_64-unknown-linux-gnu" {
// OFF-NEXT:         endian = little;
// OFF-NEXT:         pointer [size=8, align=8];
// OFF-NEXT:         stack_alignment = 16;
// OFF-NEXT:         long_double = f80;
// OFF-NEXT:         storage bool [size=1, align=1];
// OFF-NEXT:         storage i8, u8 [size=1, align=1];
// OFF-NEXT:         storage i16, u16 [size=2, align=2];
// OFF-NEXT:         storage i32, u32 [size=4, align=4];
// OFF-NEXT:         storage i64, u64 [size=8, align=8];
// OFF-NEXT:         storage i128, u128 [size=16, align=16];
// OFF-NEXT:         storage bf16 [size=2, align=2];
// OFF-NEXT:         storage f16 [size=2, align=2];
// OFF-NEXT:         storage f32 [size=4, align=4];
// OFF-NEXT:         storage f64 [size=8, align=8];
// OFF-NEXT:         storage f80 [size=16, align=16];
// OFF-NEXT:         storage f128 [size=16, align=16];
// OFF-NEXT:         storage d32 [size=4, align=4];
// OFF-NEXT:         storage d64 [size=8, align=8];
// OFF-NEXT:         storage d128 [size=16, align=16];
// OFF-NEXT:     }
// OFF-NEXT:     atomic_layout = promote;
// OFF-NEXT:     global %[[VALUE_exceptions_enabled:[0-9]+]] exceptions_enabled: i32 [storage=static] = const<i32>(0) [linkage=external];
// OFF-NEXT: }
// SLATE-FILECHECK-END OFF
