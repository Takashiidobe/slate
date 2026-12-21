int scale(short s, float f, char *name __attribute__((unused)));

int promoted(s, f)
    short s;
    float f;
{
    return s + (int)f;
}

int __attribute__((noinline)) aligned_parameter(int x __attribute__((aligned(16)))) {
    int (^twice)(int, short) = ^(int a, short b) { return a * 2 + b; };
    return twice(x, 1) + scale(1, 2.0f, 0);
}

#ifdef IMPLICIT
int caller(n)
    int n;
{
    return undeclared(n);
}
#endif

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -fblocks -std=gnu17 --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES IMPLICIT IMPLICIT
// SLATE-FILECHECK-ERROR IMPLICIT

// SLATE-FILECHECK-BEGIN IMPLICIT
// IMPLICIT: Error:   × semantic analysis failed
// IMPLICIT: Error: -Wimplicit-function-declaration
// IMPLICIT:   × call to undeclared function 'undeclared'; ISO C99 and later do not support
// IMPLICIT:   │ implicit function declarations
// IMPLICIT:     ╭─[tests/fixtures/clang/linux/x86_64/hir_function_headers.c:19:12]
// IMPLICIT:  18 │ {
// IMPLICIT:  19 │     return undeclared(n);
// IMPLICIT:     ·            ──────────
// IMPLICIT:  20 │ }
// IMPLICIT:     ╰────
// IMPLICIT:   ⚠ a function definition without a prototype is deprecated in all versions of
// IMPLICIT:   │ C and is not supported in C23
// IMPLICIT:     ╭─[tests/fixtures/clang/linux/x86_64/hir_function_headers.c:16:1]
// IMPLICIT:  15 │     #ifdef IMPLICIT
// IMPLICIT:  16 │ ╭─▶ int caller(n)
// IMPLICIT:  17 │ │       int n;
// IMPLICIT:  18 │ │   {
// IMPLICIT:  19 │ │       return undeclared(n);
// IMPLICIT:  20 │ ╰─▶ }
// IMPLICIT:  21 │     #endif
// IMPLICIT:     ╰────
// SLATE-FILECHECK-END IMPLICIT
// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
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
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     fn %[[VALUE_scale:[0-9]+]] @scale(%[[VALUE_s:[0-9]+]] s: i16, %[[VALUE_f:[0-9]+]] f: f32, %[[VALUE_name:[0-9]+]] name: ptr<i8>) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_promoted:[0-9]+]] @promoted(%[[VALUE_s_2:[0-9]+]] s: i32, %[[VALUE_f_2:[0-9]+]] f: f64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_s_3:[0-9]+]] s: i16 [storage=automatic] = truncate<i16>(read<i32>(%[[VALUE_s_2]]));
// IR-NEXT:         let %[[VALUE_f_3:[0-9]+]] f: f32 [storage=automatic] = float_narrow<f32>(read<f64>(%[[VALUE_f_2]]));
// IR-NEXT:         return add<i32>(widen<i32>(read<i16>(%[[VALUE_s_3]])), float_to_int<i32>(read<f32>(%[[VALUE_f_3]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_aligned_parameter:[0-9]+]] @aligned_parameter(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_twice:[0-9]+]] twice: block<fn(i32, i16) -> i32> [storage=automatic] = block_literal<block<fn(i32, i16) -> i32>, %[[VALUE0:[0-9]+]], captures=[]>;
// IR-NEXT:         block_fn %[[VALUE0]](%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i16) -> i32 {
// IR-NEXT:             return add<i32>(mul<i32>(read<i32>(%[[VALUE_a]]), const<i32>(2)), widen<i32>(read<i16>(%[[VALUE_b]])));
// IR-NEXT:         }
// IR-NEXT:         return add<i32>(call<i32>(read<block<fn(i32, i16) -> i32>>(%[[VALUE_twice]]), read<i32>(%[[VALUE_x]]), truncate<i16>(const<i32>(1))), call<i32>(%[[VALUE_scale]], truncate<i16>(const<i32>(1)), const<f32>(2.0), null<ptr<i8>>));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
