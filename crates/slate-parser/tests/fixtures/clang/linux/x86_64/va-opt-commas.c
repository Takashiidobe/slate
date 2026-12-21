#define FIRST(a, ...) a
#define DEFAULTED(...) FIRST(__VA_ARGS__ __VA_OPT__(,) 7)
#define WRAP(P, ...) DEFAULTED(__VA_ARGS__)
#define SUM3(a, b, c) a + b + c
#define SPLIT(...) SUM3(1 __VA_OPT__(, 2, 3))

int defaulted_given = DEFAULTED(1);
int defaulted_omitted = DEFAULTED();
int wrapped_given = WRAP(x, 2);
int wrapped_omitted = WRAP(x);
int split = SPLIT(x);

// SLATE-FILECHECK-ARGS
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
// DEFAULT-NEXT:     global %[[VALUE_defaulted_given:[0-9]+]] defaulted_given: i32 [storage=static] = const<i32>(1) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_defaulted_omitted:[0-9]+]] defaulted_omitted: i32 [storage=static] = const<i32>(7) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_wrapped_given:[0-9]+]] wrapped_given: i32 [storage=static] = const<i32>(2) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_wrapped_omitted:[0-9]+]] wrapped_omitted: i32 [storage=static] = const<i32>(7) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_split:[0-9]+]] split: i32 [storage=static] = add<i32, overflow=ub>(add<i32, overflow=ub>(const<i32>(1), const<i32>(2)), const<i32>(3)) [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
