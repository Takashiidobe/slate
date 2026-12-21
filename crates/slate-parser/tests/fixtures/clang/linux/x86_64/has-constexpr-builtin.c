// SLATE-FILECHECK-DEFINES C23
// SLATE-FILECHECK-STD C23 c23
// SLATE-FILECHECK-DEFINES MS
// SLATE-FILECHECK-STD MS c23
// SLATE-FILECHECK-PREFIX-ARGS MS -fms-extensions
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

#if __has_constexpr_builtin(__builtin_elementwise_bitreverse)
int constexpr_elementwise_bitreverse;
#endif
#if __has_constexpr_builtin(__builtin_clz)
int constexpr_clz;
#endif
#if __has_constexpr_builtin(__builtin_strlen) && __has_constexpr_builtin(strlen)
int constexpr_strlen;
#endif
#if __has_builtin(printf)
int builtin_printf;
#endif
#if __has_constexpr_builtin(printf)
int constexpr_printf;
#endif
#if __has_builtin(__builtin_trap)
int builtin_trap;
#endif
#if __has_constexpr_builtin(__builtin_trap)
int constexpr_trap;
#endif
#if __has_constexpr_builtin(__builtin_ia32_pdep_si)
int constexpr_ia32_pdep_si;
#endif
#if __has_constexpr_builtin(__builtin_ia32_pdep_di)
int constexpr_ia32_pdep_di;
#endif
#if __has_constexpr_builtin(__popcnt)
int constexpr_ms_popcnt;
#endif
#if __has_constexpr_builtin(not_a_builtin)
int constexpr_unknown;
#endif

// SLATE-FILECHECK-BEGIN C23
// C23: module {
// C23-NEXT:     target "x86_64-unknown-linux-gnu" {
// C23-NEXT:         endian = little;
// C23-NEXT:         pointer [size=8, align=8];
// C23-NEXT:         stack_alignment = 16;
// C23-NEXT:         long_double = f80;
// C23-NEXT:         storage bool [size=1, align=1];
// C23-NEXT:         storage i8, u8 [size=1, align=1];
// C23-NEXT:         storage i16, u16 [size=2, align=2];
// C23-NEXT:         storage i32, u32 [size=4, align=4];
// C23-NEXT:         storage i64, u64 [size=8, align=8];
// C23-NEXT:         storage i128, u128 [size=16, align=16];
// C23-NEXT:         storage bf16 [size=2, align=2];
// C23-NEXT:         storage f16 [size=2, align=2];
// C23-NEXT:         storage f32 [size=4, align=4];
// C23-NEXT:         storage f64 [size=8, align=8];
// C23-NEXT:         storage f80 [size=16, align=16];
// C23-NEXT:         storage f128 [size=16, align=16];
// C23-NEXT:         storage d32 [size=4, align=4];
// C23-NEXT:         storage d64 [size=8, align=8];
// C23-NEXT:         storage d128 [size=16, align=16];
// C23-NEXT:     }
// C23-NEXT:     atomic_layout = promote;
// C23-NEXT:     global %[[VALUE_constexpr_elementwise_bitreverse:[0-9]+]] constexpr_elementwise_bitreverse: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_constexpr_clz:[0-9]+]] constexpr_clz: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_constexpr_strlen:[0-9]+]] constexpr_strlen: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_builtin_printf:[0-9]+]] builtin_printf: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_builtin_trap:[0-9]+]] builtin_trap: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_constexpr_ia32_pdep_si:[0-9]+]] constexpr_ia32_pdep_si: i32 [storage=static] [linkage=external];
// C23-NEXT:     global %[[VALUE_constexpr_ia32_pdep_di:[0-9]+]] constexpr_ia32_pdep_di: i32 [storage=static] [linkage=external];
// C23-NEXT: }
// SLATE-FILECHECK-END C23
// SLATE-FILECHECK-BEGIN MS
// MS: module {
// MS-NEXT:     target "x86_64-unknown-linux-gnu" {
// MS-NEXT:         endian = little;
// MS-NEXT:         pointer [size=8, align=8];
// MS-NEXT:         stack_alignment = 16;
// MS-NEXT:         long_double = f80;
// MS-NEXT:         storage bool [size=1, align=1];
// MS-NEXT:         storage i8, u8 [size=1, align=1];
// MS-NEXT:         storage i16, u16 [size=2, align=2];
// MS-NEXT:         storage i32, u32 [size=4, align=4];
// MS-NEXT:         storage i64, u64 [size=8, align=8];
// MS-NEXT:         storage i128, u128 [size=16, align=16];
// MS-NEXT:         storage bf16 [size=2, align=2];
// MS-NEXT:         storage f16 [size=2, align=2];
// MS-NEXT:         storage f32 [size=4, align=4];
// MS-NEXT:         storage f64 [size=8, align=8];
// MS-NEXT:         storage f80 [size=16, align=16];
// MS-NEXT:         storage f128 [size=16, align=16];
// MS-NEXT:         storage d32 [size=4, align=4];
// MS-NEXT:         storage d64 [size=8, align=8];
// MS-NEXT:         storage d128 [size=16, align=16];
// MS-NEXT:     }
// MS-NEXT:     atomic_layout = promote;
// MS-NEXT:     global %[[VALUE_constexpr_elementwise_bitreverse:[0-9]+]] constexpr_elementwise_bitreverse: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_constexpr_clz:[0-9]+]] constexpr_clz: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_constexpr_strlen:[0-9]+]] constexpr_strlen: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_builtin_printf:[0-9]+]] builtin_printf: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_builtin_trap:[0-9]+]] builtin_trap: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_constexpr_ia32_pdep_si:[0-9]+]] constexpr_ia32_pdep_si: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_constexpr_ia32_pdep_di:[0-9]+]] constexpr_ia32_pdep_di: i32 [storage=static] [linkage=external];
// MS-NEXT:     global %[[VALUE_constexpr_ms_popcnt:[0-9]+]] constexpr_ms_popcnt: i32 [storage=static] [linkage=external];
// MS-NEXT: }
// SLATE-FILECHECK-END MS
