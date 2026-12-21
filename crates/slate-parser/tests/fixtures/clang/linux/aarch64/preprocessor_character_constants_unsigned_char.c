// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -std=c23

#if '\xff' > 0
int plain_char_is_unsigned = 1;
#endif
#if '\0' - 1 > 0
int plain_arithmetic_is_unsigned = 1;
#endif
#if L'\0' - 1 > 0
int wchar_is_unsigned = 1;
#endif

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "aarch64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f128;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     global %[[VALUE_plain_char_is_unsigned:[0-9]+]] plain_char_is_unsigned: i32 [storage=static] = const<i32>(1) [linkage=external];
// IR-NEXT:     global %[[VALUE_plain_arithmetic_is_unsigned:[0-9]+]] plain_arithmetic_is_unsigned: i32 [storage=static] = const<i32>(1) [linkage=external];
// IR-NEXT:     global %[[VALUE_wchar_is_unsigned:[0-9]+]] wchar_is_unsigned: i32 [storage=static] = const<i32>(1) [linkage=external];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
