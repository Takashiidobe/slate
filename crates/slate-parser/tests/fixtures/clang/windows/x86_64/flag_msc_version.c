#ifdef _MSC_VER
int val_MSC_VER[_MSC_VER + 1];
#endif
#ifdef _MSC_FULL_VER
int val_MSC_FULL_VER[_MSC_FULL_VER % 1000000 + 1];
long long full = _MSC_FULL_VER;
#endif
#ifdef _MSC_BUILD
int val_MSC_BUILD[_MSC_BUILD + 1];
#endif

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-DEFINES COMPAT-FULL
// SLATE-FILECHECK-PREFIX-ARGS COMPAT-FULL -fms-compatibility-version=19.38.33130
// SLATE-FILECHECK-DEFINES COMPAT-MAJOR
// SLATE-FILECHECK-PREFIX-ARGS COMPAT-MAJOR -fms-compatibility-version=19
// SLATE-FILECHECK-DEFINES COMPAT-WIDE-MINOR
// SLATE-FILECHECK-PREFIX-ARGS COMPAT-WIDE-MINOR -fms-compatibility-version=19.123
// SLATE-FILECHECK-DEFINES COMPAT-ZERO
// SLATE-FILECHECK-PREFIX-ARGS COMPAT-ZERO -fms-compatibility-version=0
// SLATE-FILECHECK-DEFINES MSC
// SLATE-FILECHECK-PREFIX-ARGS MSC -fmsc-version=1938
// SLATE-FILECHECK-DEFINES MSC-MAJOR
// SLATE-FILECHECK-PREFIX-ARGS MSC-MAJOR -fmsc-version=19
// SLATE-FILECHECK-DEFINES MSC-FULL
// SLATE-FILECHECK-PREFIX-ARGS MSC-FULL -fmsc-version=193833130
// SLATE-FILECHECK-DEFINES MSC-FIVE
// SLATE-FILECHECK-PREFIX-ARGS MSC-FIVE -fmsc-version=19380
// SLATE-FILECHECK-DEFINES MSC-ZERO
// SLATE-FILECHECK-PREFIX-ARGS MSC-ZERO -fmsc-version=0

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
// DEFAULT-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1934> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 300001> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193300000)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN COMPAT-FULL
// COMPAT-FULL: module {
// COMPAT-FULL-NEXT:     target "x86_64-pc-windows-msvc" {
// COMPAT-FULL-NEXT:         endian = little;
// COMPAT-FULL-NEXT:         pointer [size=8, align=8];
// COMPAT-FULL-NEXT:         stack_alignment = 16;
// COMPAT-FULL-NEXT:         long_double = f64;
// COMPAT-FULL-NEXT:         storage bool [size=1, align=1];
// COMPAT-FULL-NEXT:         storage i8, u8 [size=1, align=1];
// COMPAT-FULL-NEXT:         storage i16, u16 [size=2, align=2];
// COMPAT-FULL-NEXT:         storage i32, u32 [size=4, align=4];
// COMPAT-FULL-NEXT:         storage i64, u64 [size=8, align=8];
// COMPAT-FULL-NEXT:         storage i128, u128 [size=16, align=16];
// COMPAT-FULL-NEXT:         storage bf16 [size=2, align=2];
// COMPAT-FULL-NEXT:         storage f16 [size=2, align=2];
// COMPAT-FULL-NEXT:         storage f32 [size=4, align=4];
// COMPAT-FULL-NEXT:         storage f64 [size=8, align=8];
// COMPAT-FULL-NEXT:         storage f128 [size=16, align=16];
// COMPAT-FULL-NEXT:         storage d32 [size=4, align=4];
// COMPAT-FULL-NEXT:         storage d64 [size=8, align=8];
// COMPAT-FULL-NEXT:         storage d128 [size=16, align=16];
// COMPAT-FULL-NEXT:     }
// COMPAT-FULL-NEXT:     atomic_layout = promote;
// COMPAT-FULL-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1939> [storage=static] [align=16] [linkage=external];
// COMPAT-FULL-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 833131> [storage=static] [align=16] [linkage=external];
// COMPAT-FULL-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193833130)) [linkage=external];
// COMPAT-FULL-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// COMPAT-FULL-NEXT: }
// SLATE-FILECHECK-END COMPAT-FULL
// SLATE-FILECHECK-BEGIN COMPAT-MAJOR
// COMPAT-MAJOR: module {
// COMPAT-MAJOR-NEXT:     target "x86_64-pc-windows-msvc" {
// COMPAT-MAJOR-NEXT:         endian = little;
// COMPAT-MAJOR-NEXT:         pointer [size=8, align=8];
// COMPAT-MAJOR-NEXT:         stack_alignment = 16;
// COMPAT-MAJOR-NEXT:         long_double = f64;
// COMPAT-MAJOR-NEXT:         storage bool [size=1, align=1];
// COMPAT-MAJOR-NEXT:         storage i8, u8 [size=1, align=1];
// COMPAT-MAJOR-NEXT:         storage i16, u16 [size=2, align=2];
// COMPAT-MAJOR-NEXT:         storage i32, u32 [size=4, align=4];
// COMPAT-MAJOR-NEXT:         storage i64, u64 [size=8, align=8];
// COMPAT-MAJOR-NEXT:         storage i128, u128 [size=16, align=16];
// COMPAT-MAJOR-NEXT:         storage bf16 [size=2, align=2];
// COMPAT-MAJOR-NEXT:         storage f16 [size=2, align=2];
// COMPAT-MAJOR-NEXT:         storage f32 [size=4, align=4];
// COMPAT-MAJOR-NEXT:         storage f64 [size=8, align=8];
// COMPAT-MAJOR-NEXT:         storage f128 [size=16, align=16];
// COMPAT-MAJOR-NEXT:         storage d32 [size=4, align=4];
// COMPAT-MAJOR-NEXT:         storage d64 [size=8, align=8];
// COMPAT-MAJOR-NEXT:         storage d128 [size=16, align=16];
// COMPAT-MAJOR-NEXT:     }
// COMPAT-MAJOR-NEXT:     atomic_layout = promote;
// COMPAT-MAJOR-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1901> [storage=static] [align=16] [linkage=external];
// COMPAT-MAJOR-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 1> [storage=static] [linkage=external];
// COMPAT-MAJOR-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(190000000)) [linkage=external];
// COMPAT-MAJOR-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// COMPAT-MAJOR-NEXT: }
// SLATE-FILECHECK-END COMPAT-MAJOR
// SLATE-FILECHECK-BEGIN COMPAT-WIDE-MINOR
// COMPAT-WIDE-MINOR: module {
// COMPAT-WIDE-MINOR-NEXT:     target "x86_64-pc-windows-msvc" {
// COMPAT-WIDE-MINOR-NEXT:         endian = little;
// COMPAT-WIDE-MINOR-NEXT:         pointer [size=8, align=8];
// COMPAT-WIDE-MINOR-NEXT:         stack_alignment = 16;
// COMPAT-WIDE-MINOR-NEXT:         long_double = f64;
// COMPAT-WIDE-MINOR-NEXT:         storage bool [size=1, align=1];
// COMPAT-WIDE-MINOR-NEXT:         storage i8, u8 [size=1, align=1];
// COMPAT-WIDE-MINOR-NEXT:         storage i16, u16 [size=2, align=2];
// COMPAT-WIDE-MINOR-NEXT:         storage i32, u32 [size=4, align=4];
// COMPAT-WIDE-MINOR-NEXT:         storage i64, u64 [size=8, align=8];
// COMPAT-WIDE-MINOR-NEXT:         storage i128, u128 [size=16, align=16];
// COMPAT-WIDE-MINOR-NEXT:         storage bf16 [size=2, align=2];
// COMPAT-WIDE-MINOR-NEXT:         storage f16 [size=2, align=2];
// COMPAT-WIDE-MINOR-NEXT:         storage f32 [size=4, align=4];
// COMPAT-WIDE-MINOR-NEXT:         storage f64 [size=8, align=8];
// COMPAT-WIDE-MINOR-NEXT:         storage f128 [size=16, align=16];
// COMPAT-WIDE-MINOR-NEXT:         storage d32 [size=4, align=4];
// COMPAT-WIDE-MINOR-NEXT:         storage d64 [size=8, align=8];
// COMPAT-WIDE-MINOR-NEXT:         storage d128 [size=16, align=16];
// COMPAT-WIDE-MINOR-NEXT:     }
// COMPAT-WIDE-MINOR-NEXT:     atomic_layout = promote;
// COMPAT-WIDE-MINOR-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 2024> [storage=static] [align=16] [linkage=external];
// COMPAT-WIDE-MINOR-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 300001> [storage=static] [align=16] [linkage=external];
// COMPAT-WIDE-MINOR-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(202300000)) [linkage=external];
// COMPAT-WIDE-MINOR-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// COMPAT-WIDE-MINOR-NEXT: }
// SLATE-FILECHECK-END COMPAT-WIDE-MINOR
// SLATE-FILECHECK-BEGIN COMPAT-ZERO
// COMPAT-ZERO: module {
// COMPAT-ZERO-NEXT:     target "x86_64-pc-windows-msvc" {
// COMPAT-ZERO-NEXT:         endian = little;
// COMPAT-ZERO-NEXT:         pointer [size=8, align=8];
// COMPAT-ZERO-NEXT:         stack_alignment = 16;
// COMPAT-ZERO-NEXT:         long_double = f64;
// COMPAT-ZERO-NEXT:         storage bool [size=1, align=1];
// COMPAT-ZERO-NEXT:         storage i8, u8 [size=1, align=1];
// COMPAT-ZERO-NEXT:         storage i16, u16 [size=2, align=2];
// COMPAT-ZERO-NEXT:         storage i32, u32 [size=4, align=4];
// COMPAT-ZERO-NEXT:         storage i64, u64 [size=8, align=8];
// COMPAT-ZERO-NEXT:         storage i128, u128 [size=16, align=16];
// COMPAT-ZERO-NEXT:         storage bf16 [size=2, align=2];
// COMPAT-ZERO-NEXT:         storage f16 [size=2, align=2];
// COMPAT-ZERO-NEXT:         storage f32 [size=4, align=4];
// COMPAT-ZERO-NEXT:         storage f64 [size=8, align=8];
// COMPAT-ZERO-NEXT:         storage f128 [size=16, align=16];
// COMPAT-ZERO-NEXT:         storage d32 [size=4, align=4];
// COMPAT-ZERO-NEXT:         storage d64 [size=8, align=8];
// COMPAT-ZERO-NEXT:         storage d128 [size=16, align=16];
// COMPAT-ZERO-NEXT:     }
// COMPAT-ZERO-NEXT:     atomic_layout = promote;
// COMPAT-ZERO-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1934> [storage=static] [align=16] [linkage=external];
// COMPAT-ZERO-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 300001> [storage=static] [align=16] [linkage=external];
// COMPAT-ZERO-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193300000)) [linkage=external];
// COMPAT-ZERO-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// COMPAT-ZERO-NEXT: }
// SLATE-FILECHECK-END COMPAT-ZERO
// SLATE-FILECHECK-BEGIN MSC
// MSC: module {
// MSC-NEXT:     target "x86_64-pc-windows-msvc" {
// MSC-NEXT:         endian = little;
// MSC-NEXT:         pointer [size=8, align=8];
// MSC-NEXT:         stack_alignment = 16;
// MSC-NEXT:         long_double = f64;
// MSC-NEXT:         storage bool [size=1, align=1];
// MSC-NEXT:         storage i8, u8 [size=1, align=1];
// MSC-NEXT:         storage i16, u16 [size=2, align=2];
// MSC-NEXT:         storage i32, u32 [size=4, align=4];
// MSC-NEXT:         storage i64, u64 [size=8, align=8];
// MSC-NEXT:         storage i128, u128 [size=16, align=16];
// MSC-NEXT:         storage bf16 [size=2, align=2];
// MSC-NEXT:         storage f16 [size=2, align=2];
// MSC-NEXT:         storage f32 [size=4, align=4];
// MSC-NEXT:         storage f64 [size=8, align=8];
// MSC-NEXT:         storage f128 [size=16, align=16];
// MSC-NEXT:         storage d32 [size=4, align=4];
// MSC-NEXT:         storage d64 [size=8, align=8];
// MSC-NEXT:         storage d128 [size=16, align=16];
// MSC-NEXT:     }
// MSC-NEXT:     atomic_layout = promote;
// MSC-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1939> [storage=static] [align=16] [linkage=external];
// MSC-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 800001> [storage=static] [align=16] [linkage=external];
// MSC-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193800000)) [linkage=external];
// MSC-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// MSC-NEXT: }
// SLATE-FILECHECK-END MSC
// SLATE-FILECHECK-BEGIN MSC-MAJOR
// MSC-MAJOR: module {
// MSC-MAJOR-NEXT:     target "x86_64-pc-windows-msvc" {
// MSC-MAJOR-NEXT:         endian = little;
// MSC-MAJOR-NEXT:         pointer [size=8, align=8];
// MSC-MAJOR-NEXT:         stack_alignment = 16;
// MSC-MAJOR-NEXT:         long_double = f64;
// MSC-MAJOR-NEXT:         storage bool [size=1, align=1];
// MSC-MAJOR-NEXT:         storage i8, u8 [size=1, align=1];
// MSC-MAJOR-NEXT:         storage i16, u16 [size=2, align=2];
// MSC-MAJOR-NEXT:         storage i32, u32 [size=4, align=4];
// MSC-MAJOR-NEXT:         storage i64, u64 [size=8, align=8];
// MSC-MAJOR-NEXT:         storage i128, u128 [size=16, align=16];
// MSC-MAJOR-NEXT:         storage bf16 [size=2, align=2];
// MSC-MAJOR-NEXT:         storage f16 [size=2, align=2];
// MSC-MAJOR-NEXT:         storage f32 [size=4, align=4];
// MSC-MAJOR-NEXT:         storage f64 [size=8, align=8];
// MSC-MAJOR-NEXT:         storage f128 [size=16, align=16];
// MSC-MAJOR-NEXT:         storage d32 [size=4, align=4];
// MSC-MAJOR-NEXT:         storage d64 [size=8, align=8];
// MSC-MAJOR-NEXT:         storage d128 [size=16, align=16];
// MSC-MAJOR-NEXT:     }
// MSC-MAJOR-NEXT:     atomic_layout = promote;
// MSC-MAJOR-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1901> [storage=static] [align=16] [linkage=external];
// MSC-MAJOR-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 1> [storage=static] [linkage=external];
// MSC-MAJOR-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(190000000)) [linkage=external];
// MSC-MAJOR-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// MSC-MAJOR-NEXT: }
// SLATE-FILECHECK-END MSC-MAJOR
// SLATE-FILECHECK-BEGIN MSC-FULL
// MSC-FULL: module {
// MSC-FULL-NEXT:     target "x86_64-pc-windows-msvc" {
// MSC-FULL-NEXT:         endian = little;
// MSC-FULL-NEXT:         pointer [size=8, align=8];
// MSC-FULL-NEXT:         stack_alignment = 16;
// MSC-FULL-NEXT:         long_double = f64;
// MSC-FULL-NEXT:         storage bool [size=1, align=1];
// MSC-FULL-NEXT:         storage i8, u8 [size=1, align=1];
// MSC-FULL-NEXT:         storage i16, u16 [size=2, align=2];
// MSC-FULL-NEXT:         storage i32, u32 [size=4, align=4];
// MSC-FULL-NEXT:         storage i64, u64 [size=8, align=8];
// MSC-FULL-NEXT:         storage i128, u128 [size=16, align=16];
// MSC-FULL-NEXT:         storage bf16 [size=2, align=2];
// MSC-FULL-NEXT:         storage f16 [size=2, align=2];
// MSC-FULL-NEXT:         storage f32 [size=4, align=4];
// MSC-FULL-NEXT:         storage f64 [size=8, align=8];
// MSC-FULL-NEXT:         storage f128 [size=16, align=16];
// MSC-FULL-NEXT:         storage d32 [size=4, align=4];
// MSC-FULL-NEXT:         storage d64 [size=8, align=8];
// MSC-FULL-NEXT:         storage d128 [size=16, align=16];
// MSC-FULL-NEXT:     }
// MSC-FULL-NEXT:     atomic_layout = promote;
// MSC-FULL-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1939> [storage=static] [align=16] [linkage=external];
// MSC-FULL-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 833131> [storage=static] [align=16] [linkage=external];
// MSC-FULL-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193833130)) [linkage=external];
// MSC-FULL-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// MSC-FULL-NEXT: }
// SLATE-FILECHECK-END MSC-FULL
// SLATE-FILECHECK-BEGIN MSC-FIVE
// MSC-FIVE: module {
// MSC-FIVE-NEXT:     target "x86_64-pc-windows-msvc" {
// MSC-FIVE-NEXT:         endian = little;
// MSC-FIVE-NEXT:         pointer [size=8, align=8];
// MSC-FIVE-NEXT:         stack_alignment = 16;
// MSC-FIVE-NEXT:         long_double = f64;
// MSC-FIVE-NEXT:         storage bool [size=1, align=1];
// MSC-FIVE-NEXT:         storage i8, u8 [size=1, align=1];
// MSC-FIVE-NEXT:         storage i16, u16 [size=2, align=2];
// MSC-FIVE-NEXT:         storage i32, u32 [size=4, align=4];
// MSC-FIVE-NEXT:         storage i64, u64 [size=8, align=8];
// MSC-FIVE-NEXT:         storage i128, u128 [size=16, align=16];
// MSC-FIVE-NEXT:         storage bf16 [size=2, align=2];
// MSC-FIVE-NEXT:         storage f16 [size=2, align=2];
// MSC-FIVE-NEXT:         storage f32 [size=4, align=4];
// MSC-FIVE-NEXT:         storage f64 [size=8, align=8];
// MSC-FIVE-NEXT:         storage f128 [size=16, align=16];
// MSC-FIVE-NEXT:         storage d32 [size=4, align=4];
// MSC-FIVE-NEXT:         storage d64 [size=8, align=8];
// MSC-FIVE-NEXT:         storage d128 [size=16, align=16];
// MSC-FIVE-NEXT:     }
// MSC-FIVE-NEXT:     atomic_layout = promote;
// MSC-FIVE-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1939> [storage=static] [align=16] [linkage=external];
// MSC-FIVE-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 800001> [storage=static] [align=16] [linkage=external];
// MSC-FIVE-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193800000)) [linkage=external];
// MSC-FIVE-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// MSC-FIVE-NEXT: }
// SLATE-FILECHECK-END MSC-FIVE
// SLATE-FILECHECK-BEGIN MSC-ZERO
// MSC-ZERO: module {
// MSC-ZERO-NEXT:     target "x86_64-pc-windows-msvc" {
// MSC-ZERO-NEXT:         endian = little;
// MSC-ZERO-NEXT:         pointer [size=8, align=8];
// MSC-ZERO-NEXT:         stack_alignment = 16;
// MSC-ZERO-NEXT:         long_double = f64;
// MSC-ZERO-NEXT:         storage bool [size=1, align=1];
// MSC-ZERO-NEXT:         storage i8, u8 [size=1, align=1];
// MSC-ZERO-NEXT:         storage i16, u16 [size=2, align=2];
// MSC-ZERO-NEXT:         storage i32, u32 [size=4, align=4];
// MSC-ZERO-NEXT:         storage i64, u64 [size=8, align=8];
// MSC-ZERO-NEXT:         storage i128, u128 [size=16, align=16];
// MSC-ZERO-NEXT:         storage bf16 [size=2, align=2];
// MSC-ZERO-NEXT:         storage f16 [size=2, align=2];
// MSC-ZERO-NEXT:         storage f32 [size=4, align=4];
// MSC-ZERO-NEXT:         storage f64 [size=8, align=8];
// MSC-ZERO-NEXT:         storage f128 [size=16, align=16];
// MSC-ZERO-NEXT:         storage d32 [size=4, align=4];
// MSC-ZERO-NEXT:         storage d64 [size=8, align=8];
// MSC-ZERO-NEXT:         storage d128 [size=16, align=16];
// MSC-ZERO-NEXT:     }
// MSC-ZERO-NEXT:     atomic_layout = promote;
// MSC-ZERO-NEXT:     global %[[VALUE_val_MSC_VER:[0-9]+]] val_MSC_VER: array<i32, 1934> [storage=static] [align=16] [linkage=external];
// MSC-ZERO-NEXT:     global %[[VALUE_val_MSC_FULL_VER:[0-9]+]] val_MSC_FULL_VER: array<i32, 300001> [storage=static] [align=16] [linkage=external];
// MSC-ZERO-NEXT:     global %[[VALUE_full:[0-9]+]] full: i64 [storage=static] = widen<i64>(const<i32>(193300000)) [linkage=external];
// MSC-ZERO-NEXT:     global %[[VALUE_val_MSC_BUILD:[0-9]+]] val_MSC_BUILD: array<i32, 2> [storage=static] [linkage=external];
// MSC-ZERO-NEXT: }
// SLATE-FILECHECK-END MSC-ZERO
