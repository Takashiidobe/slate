// SLATE-FILECHECK-DEFINES C89 C89
// SLATE-FILECHECK-STD C89 c89
// SLATE-FILECHECK-WARNING C89
// SLATE-FILECHECK-DEFINES GNU89 GNU89
// SLATE-FILECHECK-STD GNU89 gnu89
// SLATE-FILECHECK-WARNING GNU89
// SLATE-FILECHECK-DEFINES C99 C99
// SLATE-FILECHECK-STD C99 c99
// SLATE-FILECHECK-WARNING C99
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

// gcc's C90 rule: a decimal literal whose narrowest signed type is wider than
// long takes the narrowest unsigned type, at least unsigned long, if narrower.
#define T(x) _Generic((x), int: 1, long: 2, unsigned long: 3, long long: 4, unsigned long long: 5, default: 0)

int ll_big = T(10805158207799782817ll);
int big = T(10805158207799782817);
int u64_max = T(18446744073709551615);
int ll_llong_max_plus_one = T(9223372036854775808LL);
int l_big = T(9223372036854775808l);
int int_max_plus_one = T(2147483648);
int int_max_plus_one_ll = T(2147483648ll);
int uint_max_plus_one = T(4294967296);
int truncated = T(99999999999999999999);
int ll_big_size = sizeof(10805158207799782817ll);
int ll_big_compare = 14132384154226433426ll < ~2147483647l;

// SLATE-FILECHECK-BEGIN C89
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:6:16]
// C89:  5 │
// C89:  6 │ int ll_big = T(10805158207799782817ll);
// C89:    ·                ──────────────────────
// C89:  7 │ int big = T(10805158207799782817);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:6:16]
// C89:  5 │
// C89:  6 │ int ll_big = T(10805158207799782817ll);
// C89:    ·                ──────────────────────
// C89:  7 │ int big = T(10805158207799782817);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:7:13]
// C89:  6 │ int ll_big = T(10805158207799782817ll);
// C89:  7 │ int big = T(10805158207799782817);
// C89:    ·             ────────────────────
// C89:  8 │ int u64_max = T(18446744073709551615);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:7:13]
// C89:  6 │ int ll_big = T(10805158207799782817ll);
// C89:  7 │ int big = T(10805158207799782817);
// C89:    ·             ────────────────────
// C89:  8 │ int u64_max = T(18446744073709551615);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:8:17]
// C89:  7 │ int big = T(10805158207799782817);
// C89:  8 │ int u64_max = T(18446744073709551615);
// C89:    ·                 ────────────────────
// C89:  9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:8:17]
// C89:  7 │ int big = T(10805158207799782817);
// C89:  8 │ int u64_max = T(18446744073709551615);
// C89:    ·                 ────────────────────
// C89:  9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:    ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:9:31]
// C89:   8 │ int u64_max = T(18446744073709551615);
// C89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:     ·                               ─────────────────────
// C89:  10 │ int l_big = T(9223372036854775808l);
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:9:31]
// C89:   8 │ int u64_max = T(18446744073709551615);
// C89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:     ·                               ─────────────────────
// C89:  10 │ int l_big = T(9223372036854775808l);
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:10:15]
// C89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:  10 │ int l_big = T(9223372036854775808l);
// C89:     ·               ────────────────────
// C89:  11 │ int int_max_plus_one = T(2147483648);
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:10:15]
// C89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C89:  10 │ int l_big = T(9223372036854775808l);
// C89:     ·               ────────────────────
// C89:  11 │ int int_max_plus_one = T(2147483648);
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:11:26]
// C89:  10 │ int l_big = T(9223372036854775808l);
// C89:  11 │ int int_max_plus_one = T(2147483648);
// C89:     ·                          ──────────
// C89:  12 │ int int_max_plus_one_ll = T(2147483648ll);
// C89:     ╰────
// C89: -Winteger-literal-too-large
// C89:   ⚠ integer constant is too large for its type
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:14:19]
// C89:  13 │ int uint_max_plus_one = T(4294967296);
// C89:  14 │ int truncated = T(99999999999999999999);
// C89:     ·                   ────────────────────
// C89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:15:26]
// C89:  14 │ int truncated = T(99999999999999999999);
// C89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C89:     ·                          ──────────────────────
// C89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:15:26]
// C89:  14 │ int truncated = T(99999999999999999999);
// C89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C89:     ·                          ──────────────────────
// C89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ integer constant is so large that it is unsigned
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:16:22]
// C89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C89:     ·                      ──────────────────────
// C89:     ╰────
// C89: -Wimplicitly-unsigned-literal
// C89:   ⚠ this decimal constant is unsigned only in ISO C90
// C89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:16:22]
// C89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C89:     ·                      ──────────────────────
// C89:     ╰────
// SLATE-FILECHECK-END C89
// SLATE-FILECHECK-BEGIN GNU89
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:6:16]
// GNU89:  5 │
// GNU89:  6 │ int ll_big = T(10805158207799782817ll);
// GNU89:    ·                ──────────────────────
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:6:16]
// GNU89:  5 │
// GNU89:  6 │ int ll_big = T(10805158207799782817ll);
// GNU89:    ·                ──────────────────────
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:7:13]
// GNU89:  6 │ int ll_big = T(10805158207799782817ll);
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:    ·             ────────────────────
// GNU89:  8 │ int u64_max = T(18446744073709551615);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:7:13]
// GNU89:  6 │ int ll_big = T(10805158207799782817ll);
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:    ·             ────────────────────
// GNU89:  8 │ int u64_max = T(18446744073709551615);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:8:17]
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:  8 │ int u64_max = T(18446744073709551615);
// GNU89:    ·                 ────────────────────
// GNU89:  9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:8:17]
// GNU89:  7 │ int big = T(10805158207799782817);
// GNU89:  8 │ int u64_max = T(18446744073709551615);
// GNU89:    ·                 ────────────────────
// GNU89:  9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:    ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:9:31]
// GNU89:   8 │ int u64_max = T(18446744073709551615);
// GNU89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:     ·                               ─────────────────────
// GNU89:  10 │ int l_big = T(9223372036854775808l);
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:9:31]
// GNU89:   8 │ int u64_max = T(18446744073709551615);
// GNU89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:     ·                               ─────────────────────
// GNU89:  10 │ int l_big = T(9223372036854775808l);
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:10:15]
// GNU89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:  10 │ int l_big = T(9223372036854775808l);
// GNU89:     ·               ────────────────────
// GNU89:  11 │ int int_max_plus_one = T(2147483648);
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:10:15]
// GNU89:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// GNU89:  10 │ int l_big = T(9223372036854775808l);
// GNU89:     ·               ────────────────────
// GNU89:  11 │ int int_max_plus_one = T(2147483648);
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:11:26]
// GNU89:  10 │ int l_big = T(9223372036854775808l);
// GNU89:  11 │ int int_max_plus_one = T(2147483648);
// GNU89:     ·                          ──────────
// GNU89:  12 │ int int_max_plus_one_ll = T(2147483648ll);
// GNU89:     ╰────
// GNU89: -Winteger-literal-too-large
// GNU89:   ⚠ integer constant is too large for its type
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:14:19]
// GNU89:  13 │ int uint_max_plus_one = T(4294967296);
// GNU89:  14 │ int truncated = T(99999999999999999999);
// GNU89:     ·                   ────────────────────
// GNU89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:15:26]
// GNU89:  14 │ int truncated = T(99999999999999999999);
// GNU89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// GNU89:     ·                          ──────────────────────
// GNU89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:15:26]
// GNU89:  14 │ int truncated = T(99999999999999999999);
// GNU89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// GNU89:     ·                          ──────────────────────
// GNU89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ integer constant is so large that it is unsigned
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:16:22]
// GNU89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// GNU89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// GNU89:     ·                      ──────────────────────
// GNU89:     ╰────
// GNU89: -Wimplicitly-unsigned-literal
// GNU89:   ⚠ this decimal constant is unsigned only in ISO C90
// GNU89:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:16:22]
// GNU89:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// GNU89:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// GNU89:     ·                      ──────────────────────
// GNU89:     ╰────
// SLATE-FILECHECK-END GNU89
// SLATE-FILECHECK-BEGIN C99
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:6:16]
// C99:  5 │
// C99:  6 │ int ll_big = T(10805158207799782817ll);
// C99:    ·                ──────────────────────
// C99:  7 │ int big = T(10805158207799782817);
// C99:    ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:7:13]
// C99:  6 │ int ll_big = T(10805158207799782817ll);
// C99:  7 │ int big = T(10805158207799782817);
// C99:    ·             ────────────────────
// C99:  8 │ int u64_max = T(18446744073709551615);
// C99:    ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:    ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:8:17]
// C99:  7 │ int big = T(10805158207799782817);
// C99:  8 │ int u64_max = T(18446744073709551615);
// C99:    ·                 ────────────────────
// C99:  9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C99:    ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:9:31]
// C99:   8 │ int u64_max = T(18446744073709551615);
// C99:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C99:     ·                               ─────────────────────
// C99:  10 │ int l_big = T(9223372036854775808l);
// C99:     ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:10:15]
// C99:   9 │ int ll_llong_max_plus_one = T(9223372036854775808LL);
// C99:  10 │ int l_big = T(9223372036854775808l);
// C99:     ·               ────────────────────
// C99:  11 │ int int_max_plus_one = T(2147483648);
// C99:     ╰────
// C99: -Winteger-literal-too-large
// C99:   ⚠ integer constant is too large for its type
// C99:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:14:19]
// C99:  13 │ int uint_max_plus_one = T(4294967296);
// C99:  14 │ int truncated = T(99999999999999999999);
// C99:     ·                   ────────────────────
// C99:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C99:     ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:15:26]
// C99:  14 │ int truncated = T(99999999999999999999);
// C99:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C99:     ·                          ──────────────────────
// C99:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C99:     ╰────
// C99: -Wimplicitly-unsigned-literal
// C99:   ⚠ integer constant is so large that it is unsigned
// C99:     ╭─[tests/fixtures/gcc/linux/i686/integer_literal_c90_unsigned.c:16:22]
// C99:  15 │ int ll_big_size = sizeof(10805158207799782817ll);
// C99:  16 │ int ll_big_compare = 14132384154226433426ll < ~2147483647l;
// C99:     ·                      ──────────────────────
// C99:     ╰────
// SLATE-FILECHECK-END C99
// SLATE-FILECHECK-BEGIN IR-C89
// IR-C89: module {
// IR-C89-NEXT:     target "i686-unknown-linux-gnu" {
// IR-C89-NEXT:         endian = little;
// IR-C89-NEXT:         pointer [size=4, align=4];
// IR-C89-NEXT:         stack_alignment = 16;
// IR-C89-NEXT:         long_double = f80;
// IR-C89-NEXT:         storage bool [size=1, align=1];
// IR-C89-NEXT:         storage i8, u8 [size=1, align=1];
// IR-C89-NEXT:         storage i16, u16 [size=2, align=2];
// IR-C89-NEXT:         storage i32, u32 [size=4, align=4];
// IR-C89-NEXT:         storage i64, u64 [size=8, align=4];
// IR-C89-NEXT:         storage i128, u128 [size=16, align=16];
// IR-C89-NEXT:         storage bf16 [size=2, align=2];
// IR-C89-NEXT:         storage f16 [size=2, align=2];
// IR-C89-NEXT:         storage f32 [size=4, align=4];
// IR-C89-NEXT:         storage f64 [size=8, align=4];
// IR-C89-NEXT:         storage f80 [size=12, align=4];
// IR-C89-NEXT:         storage f128 [size=16, align=16];
// IR-C89-NEXT:         storage d32 [size=4, align=4];
// IR-C89-NEXT:         storage d64 [size=8, align=8];
// IR-C89-NEXT:         storage d128 [size=16, align=16];
// IR-C89-NEXT:     }
// IR-C89-NEXT:     atomic_layout = unchanged;
// IR-C89-NEXT:     alloca [padding=12, align=16];
// IR-C89-NEXT:     global %[[VALUE_ll_big:[0-9]+]] ll_big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_big:[0-9]+]] big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_u64_max:[0-9]+]] u64_max: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_ll_llong_max_plus_one:[0-9]+]] ll_llong_max_plus_one: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_l_big:[0-9]+]] l_big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_int_max_plus_one:[0-9]+]] int_max_plus_one: i32 [storage=static] = const<i32>(3) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_int_max_plus_one_ll:[0-9]+]] int_max_plus_one_ll: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_uint_max_plus_one:[0-9]+]] uint_max_plus_one: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_truncated:[0-9]+]] truncated: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_ll_big_size:[0-9]+]] ll_big_size: i32 [storage=static] = reinterpret<i32>(size_of<u32, u64>(8) [c="__size_t"]) [linkage=external];
// IR-C89-NEXT:     global %[[VALUE_ll_big_compare:[0-9]+]] ll_big_compare: i32 [storage=static] = from_bool<i32>(lt<u64>(const<u64>(14132384154226433426), reinterpret<u64>(widen<i64>(not<i32>(const<i32>(2147483647)))))) [linkage=external];
// IR-C89-NEXT: }
// SLATE-FILECHECK-END IR-C89
// SLATE-FILECHECK-BEGIN IR-GNU89
// IR-GNU89: module {
// IR-GNU89-NEXT:     target "i686-unknown-linux-gnu" {
// IR-GNU89-NEXT:         endian = little;
// IR-GNU89-NEXT:         pointer [size=4, align=4];
// IR-GNU89-NEXT:         stack_alignment = 16;
// IR-GNU89-NEXT:         long_double = f80;
// IR-GNU89-NEXT:         storage bool [size=1, align=1];
// IR-GNU89-NEXT:         storage i8, u8 [size=1, align=1];
// IR-GNU89-NEXT:         storage i16, u16 [size=2, align=2];
// IR-GNU89-NEXT:         storage i32, u32 [size=4, align=4];
// IR-GNU89-NEXT:         storage i64, u64 [size=8, align=4];
// IR-GNU89-NEXT:         storage i128, u128 [size=16, align=16];
// IR-GNU89-NEXT:         storage bf16 [size=2, align=2];
// IR-GNU89-NEXT:         storage f16 [size=2, align=2];
// IR-GNU89-NEXT:         storage f32 [size=4, align=4];
// IR-GNU89-NEXT:         storage f64 [size=8, align=4];
// IR-GNU89-NEXT:         storage f80 [size=12, align=4];
// IR-GNU89-NEXT:         storage f128 [size=16, align=16];
// IR-GNU89-NEXT:         storage d32 [size=4, align=4];
// IR-GNU89-NEXT:         storage d64 [size=8, align=8];
// IR-GNU89-NEXT:         storage d128 [size=16, align=16];
// IR-GNU89-NEXT:     }
// IR-GNU89-NEXT:     atomic_layout = unchanged;
// IR-GNU89-NEXT:     alloca [padding=12, align=16];
// IR-GNU89-NEXT:     global %[[VALUE_ll_big:[0-9]+]] ll_big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_big:[0-9]+]] big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_u64_max:[0-9]+]] u64_max: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_ll_llong_max_plus_one:[0-9]+]] ll_llong_max_plus_one: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_l_big:[0-9]+]] l_big: i32 [storage=static] = const<i32>(5) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_int_max_plus_one:[0-9]+]] int_max_plus_one: i32 [storage=static] = const<i32>(3) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_int_max_plus_one_ll:[0-9]+]] int_max_plus_one_ll: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_uint_max_plus_one:[0-9]+]] uint_max_plus_one: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_truncated:[0-9]+]] truncated: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_ll_big_size:[0-9]+]] ll_big_size: i32 [storage=static] = reinterpret<i32>(size_of<u32, u64>(8) [c="__size_t"]) [linkage=external];
// IR-GNU89-NEXT:     global %[[VALUE_ll_big_compare:[0-9]+]] ll_big_compare: i32 [storage=static] = from_bool<i32>(lt<u64>(const<u64>(14132384154226433426), reinterpret<u64>(widen<i64>(not<i32>(const<i32>(2147483647)))))) [linkage=external];
// IR-GNU89-NEXT: }
// SLATE-FILECHECK-END IR-GNU89
// SLATE-FILECHECK-BEGIN IR-C99
// IR-C99: module {
// IR-C99-NEXT:     target "i686-unknown-linux-gnu" {
// IR-C99-NEXT:         endian = little;
// IR-C99-NEXT:         pointer [size=4, align=4];
// IR-C99-NEXT:         stack_alignment = 16;
// IR-C99-NEXT:         long_double = f80;
// IR-C99-NEXT:         storage bool [size=1, align=1];
// IR-C99-NEXT:         storage i8, u8 [size=1, align=1];
// IR-C99-NEXT:         storage i16, u16 [size=2, align=2];
// IR-C99-NEXT:         storage i32, u32 [size=4, align=4];
// IR-C99-NEXT:         storage i64, u64 [size=8, align=4];
// IR-C99-NEXT:         storage i128, u128 [size=16, align=16];
// IR-C99-NEXT:         storage bf16 [size=2, align=2];
// IR-C99-NEXT:         storage f16 [size=2, align=2];
// IR-C99-NEXT:         storage f32 [size=4, align=4];
// IR-C99-NEXT:         storage f64 [size=8, align=4];
// IR-C99-NEXT:         storage f80 [size=12, align=4];
// IR-C99-NEXT:         storage f128 [size=16, align=16];
// IR-C99-NEXT:         storage d32 [size=4, align=4];
// IR-C99-NEXT:         storage d64 [size=8, align=8];
// IR-C99-NEXT:         storage d128 [size=16, align=16];
// IR-C99-NEXT:     }
// IR-C99-NEXT:     atomic_layout = unchanged;
// IR-C99-NEXT:     alloca [padding=12, align=16];
// IR-C99-NEXT:     global %[[VALUE_ll_big:[0-9]+]] ll_big: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_big:[0-9]+]] big: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_u64_max:[0-9]+]] u64_max: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_ll_llong_max_plus_one:[0-9]+]] ll_llong_max_plus_one: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_l_big:[0-9]+]] l_big: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_int_max_plus_one:[0-9]+]] int_max_plus_one: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_int_max_plus_one_ll:[0-9]+]] int_max_plus_one_ll: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_uint_max_plus_one:[0-9]+]] uint_max_plus_one: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_truncated:[0-9]+]] truncated: i32 [storage=static] = const<i32>(4) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_ll_big_size:[0-9]+]] ll_big_size: i32 [storage=static] = reinterpret<i32>(size_of<u32, i64>(8) [c="__size_t"]) [linkage=external];
// IR-C99-NEXT:     global %[[VALUE_ll_big_compare:[0-9]+]] ll_big_compare: i32 [storage=static] = from_bool<i32>(lt<i64>(const<i64>(-4314359919483118190), widen<i64>(not<i32>(const<i32>(2147483647))))) [linkage=external];
// IR-C99-NEXT: }
// SLATE-FILECHECK-END IR-C99
