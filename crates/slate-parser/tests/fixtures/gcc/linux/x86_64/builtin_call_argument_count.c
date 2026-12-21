void exit();

void call_exit(float extra)
{
    exit();
    exit(0, extra);
    exit(0.0);
}

// SLATE-FILECHECK-STD DEFAULT gnu17
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-WARNING DEFAULT
// SLATE-FILECHECK-STD SUPPRESSED gnu17
// SLATE-FILECHECK-DEFINES SUPPRESSED
// SLATE-FILECHECK-PREFIX-ARGS SUPPRESSED -Werror -Wno-builtin-declaration-mismatch
// SLATE-FILECHECK-STD PROMOTED gnu17
// SLATE-FILECHECK-DEFINES PROMOTED
// SLATE-FILECHECK-ERROR PROMOTED
// SLATE-FILECHECK-PREFIX-ARGS PROMOTED -Werror=builtin-declaration-mismatch

// SLATE-FILECHECK-BEGIN PROMOTED
// PROMOTED: Error:   × semantic analysis failed
// PROMOTED: Error: -Wbuiltin-declaration-mismatch
// PROMOTED:   × too few arguments to built-in function 'exit' expecting 1
// PROMOTED:    ╭─[tests/fixtures/gcc/linux/x86_64/builtin_call_argument_count.c:5:5]
// PROMOTED:  4 │ {
// PROMOTED:  5 │     exit();
// PROMOTED:    ·     ────
// PROMOTED:  6 │     exit(0, extra);
// PROMOTED:    ╰────
// PROMOTED: Error: -Wbuiltin-declaration-mismatch
// PROMOTED:   × too many arguments to built-in function 'exit' expecting 1
// PROMOTED:    ╭─[tests/fixtures/gcc/linux/x86_64/builtin_call_argument_count.c:6:5]
// PROMOTED:  5 │     exit();
// PROMOTED:  6 │     exit(0, extra);
// PROMOTED:    ·     ────
// PROMOTED:  7 │     exit(0.0);
// PROMOTED:    ╰────
// SLATE-FILECHECK-END PROMOTED
// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: -Wbuiltin-declaration-mismatch
// DEFAULT:   ⚠ too few arguments to built-in function 'exit' expecting 1
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/builtin_call_argument_count.c:5:5]
// DEFAULT:  4 │ {
// DEFAULT:  5 │     exit();
// DEFAULT:    ·     ────
// DEFAULT:  6 │     exit(0, extra);
// DEFAULT:    ╰────
// DEFAULT: -Wbuiltin-declaration-mismatch
// DEFAULT:   ⚠ too many arguments to built-in function 'exit' expecting 1
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/builtin_call_argument_count.c:6:5]
// DEFAULT:  5 │     exit();
// DEFAULT:  6 │     exit(0, extra);
// DEFAULT:    ·     ────
// DEFAULT:  7 │     exit(0.0);
// DEFAULT:    ╰────
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN IR-DEFAULT
// IR-DEFAULT: module {
// IR-DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-DEFAULT-NEXT:         endian = little;
// IR-DEFAULT-NEXT:         pointer [size=8, align=8];
// IR-DEFAULT-NEXT:         stack_alignment = 16;
// IR-DEFAULT-NEXT:         long_double = f80;
// IR-DEFAULT-NEXT:         storage bool [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage f64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage f80 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage f128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage d32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage d64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage d128 [size=16, align=16];
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT:     atomic_layout = unchanged;
// IR-DEFAULT-NEXT:     alloca [padding=8, align=16];
// IR-DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(unprototyped) -> void [linkage=external] [noreturn];
// IR-DEFAULT-NEXT:     fn %[[VALUE_call_exit:[0-9]+]] @call_exit(%[[VALUE_extra:[0-9]+]] extra: f32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-DEFAULT-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]]);
// IR-DEFAULT-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]], const<i32>(0), float_widen<f64, reason=vararg>(read<f32>(%[[VALUE_extra]])));
// IR-DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], float_to_int<i32, reason=arg, out_of_range=ub, exceptions=observable>(const<f64>(0.0)));
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT: }
// SLATE-FILECHECK-END IR-DEFAULT
// SLATE-FILECHECK-BEGIN SUPPRESSED
// SUPPRESSED: module {
// SUPPRESSED-NEXT:     target "x86_64-unknown-linux-gnu" {
// SUPPRESSED-NEXT:         endian = little;
// SUPPRESSED-NEXT:         pointer [size=8, align=8];
// SUPPRESSED-NEXT:         stack_alignment = 16;
// SUPPRESSED-NEXT:         long_double = f80;
// SUPPRESSED-NEXT:         storage bool [size=1, align=1];
// SUPPRESSED-NEXT:         storage i8, u8 [size=1, align=1];
// SUPPRESSED-NEXT:         storage i16, u16 [size=2, align=2];
// SUPPRESSED-NEXT:         storage i32, u32 [size=4, align=4];
// SUPPRESSED-NEXT:         storage i64, u64 [size=8, align=8];
// SUPPRESSED-NEXT:         storage i128, u128 [size=16, align=16];
// SUPPRESSED-NEXT:         storage bf16 [size=2, align=2];
// SUPPRESSED-NEXT:         storage f16 [size=2, align=2];
// SUPPRESSED-NEXT:         storage f32 [size=4, align=4];
// SUPPRESSED-NEXT:         storage f64 [size=8, align=8];
// SUPPRESSED-NEXT:         storage f80 [size=16, align=16];
// SUPPRESSED-NEXT:         storage f128 [size=16, align=16];
// SUPPRESSED-NEXT:         storage d32 [size=4, align=4];
// SUPPRESSED-NEXT:         storage d64 [size=8, align=8];
// SUPPRESSED-NEXT:         storage d128 [size=16, align=16];
// SUPPRESSED-NEXT:     }
// SUPPRESSED-NEXT:     atomic_layout = unchanged;
// SUPPRESSED-NEXT:     alloca [padding=8, align=16];
// SUPPRESSED-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(unprototyped) -> void [linkage=external] [noreturn];
// SUPPRESSED-NEXT:     fn %[[VALUE_call_exit:[0-9]+]] @call_exit(%[[VALUE_extra:[0-9]+]] extra: f32) -> void [linkage=external] [fallthrough=ret_void] {
// SUPPRESSED-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]]);
// SUPPRESSED-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]], const<i32>(0), float_widen<f64, reason=vararg>(read<f32>(%[[VALUE_extra]])));
// SUPPRESSED-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], float_to_int<i32, reason=arg, out_of_range=ub, exceptions=observable>(const<f64>(0.0)));
// SUPPRESSED-NEXT:     }
// SUPPRESSED-NEXT: }
// SLATE-FILECHECK-END SUPPRESSED
