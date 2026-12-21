// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES C23
// SLATE-FILECHECK-STD C23 c23
// SLATE-FILECHECK-WARNING C23
// SLATE-FILECHECK-DEFINES SHORT -DSHORT
// SLATE-FILECHECK-STD SHORT gnu17
// SLATE-FILECHECK-PREFIX-ARGS SHORT -fshort-wchar
// SLATE-FILECHECK-WARNING SHORT

// gcc keeps the last code unit of a u'', U'' or L'' constant that is not one
// code unit, with a warning; clang rejects it, and gcc rejects u8'' ones.
_Static_assert(u'\U0001F600' == 0xde00, "non-BMP in u'' keeps the low surrogate");
_Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
_Static_assert(u'😀' == 0xde00, "source character, not a UCN");
_Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
_Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
#ifdef SHORT
_Static_assert(L'\U0001F600' == 0xde00, "16-bit wchar_t encodes UTF-16");
#endif
#if u'\U0001F600' != 0xde00 || u'ab' != 'b'
#error "#if takes the same value"
#endif

// SLATE-FILECHECK-BEGIN C23
// C23: -Wprefixed-character-constant
// C23:   ⚠ character not encodable in a single code unit
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:4:16]
// C23:  3 │ // code unit, with a warning; clang rejects it, and gcc rejects u8'' ones.
// C23:  4 │ _Static_assert(u'\U0001F600' == 0xde00, "non-BMP in u'' keeps the low surrogate");
// C23:    ·                ─────────────
// C23:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ character not encodable in a single code unit
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:5:16]
// C23:  4 │ _Static_assert(u'\U0001F600' == 0xde00, "non-BMP in u'' keeps the low surrogate");
// C23:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// C23:    ·                ─────────────
// C23:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ character not encodable in a single code unit
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:6:16]
// C23:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// C23:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// C23:    ·                ─────
// C23:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ multi-character literal cannot have an encoding prefix
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:16]
// C23:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// C23:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// C23:    ·                ─────
// C23:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ multi-character literal cannot have an encoding prefix
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:32]
// C23:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// C23:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// C23:    ·                                ─────
// C23:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ multi-character literal cannot have an encoding prefix
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:48]
// C23:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// C23:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// C23:    ·                                                ─────
// C23:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// C23:    ╰────
// C23: -Wprefixed-character-constant
// C23:   ⚠ multi-character literal cannot have an encoding prefix
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:8:16]
// C23:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// C23:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// C23:    ·                ──────────────
// C23:  9 │ #ifdef SHORT
// C23:    ╰────
// SLATE-FILECHECK-END C23
// SLATE-FILECHECK-BEGIN SHORT
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ character not encodable in a single code unit
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:4:16]
// SHORT:  3 │ // code unit, with a warning; clang rejects it, and gcc rejects u8'' ones.
// SHORT:  4 │ _Static_assert(u'\U0001F600' == 0xde00, "non-BMP in u'' keeps the low surrogate");
// SHORT:    ·                ─────────────
// SHORT:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ character not encodable in a single code unit
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:5:16]
// SHORT:  4 │ _Static_assert(u'\U0001F600' == 0xde00, "non-BMP in u'' keeps the low surrogate");
// SHORT:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// SHORT:    ·                ─────────────
// SHORT:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ character not encodable in a single code unit
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:6:16]
// SHORT:  5 │ _Static_assert(u'\U00010000' == 0xdc00, "first non-BMP code point");
// SHORT:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// SHORT:    ·                ─────
// SHORT:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ multi-character literal cannot have an encoding prefix
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:16]
// SHORT:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// SHORT:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// SHORT:    ·                ─────
// SHORT:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ multi-character literal cannot have an encoding prefix
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:32]
// SHORT:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// SHORT:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// SHORT:    ·                                ─────
// SHORT:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ multi-character literal cannot have an encoding prefix
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:7:48]
// SHORT:  6 │ _Static_assert(u'😀' == 0xde00, "source character, not a UCN");
// SHORT:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// SHORT:    ·                                                ─────
// SHORT:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ multi-character literal cannot have an encoding prefix
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:8:16]
// SHORT:  7 │ _Static_assert(u'ab' == 'b' && U'ab' == 'b' && L'ab' == 'b', "multi-character keeps the last");
// SHORT:  8 │ _Static_assert(u'a\U0001F600' == 0xde00, "last unit of the last character");
// SHORT:    ·                ──────────────
// SHORT:  9 │ #ifdef SHORT
// SHORT:    ╰────
// SHORT: -Wprefixed-character-constant
// SHORT:   ⚠ character not encodable in a single code unit
// SHORT:     ╭─[tests/fixtures/gcc/linux/x86_64/prefixed_char_constant_last_unit.c:10:16]
// SHORT:   9 │ #ifdef SHORT
// SHORT:  10 │ _Static_assert(L'\U0001F600' == 0xde00, "16-bit wchar_t encodes UTF-16");
// SHORT:     ·                ─────────────
// SHORT:  11 │ #endif
// SHORT:     ╰────
// SLATE-FILECHECK-END SHORT
// SLATE-FILECHECK-BEGIN IR-C23
// IR-C23: module {
// IR-C23-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-C23-NEXT:         endian = little;
// IR-C23-NEXT:         pointer [size=8, align=8];
// IR-C23-NEXT:         stack_alignment = 16;
// IR-C23-NEXT:         long_double = f80;
// IR-C23-NEXT:         storage bool [size=1, align=1];
// IR-C23-NEXT:         storage i8, u8 [size=1, align=1];
// IR-C23-NEXT:         storage i16, u16 [size=2, align=2];
// IR-C23-NEXT:         storage i32, u32 [size=4, align=4];
// IR-C23-NEXT:         storage i64, u64 [size=8, align=8];
// IR-C23-NEXT:         storage i128, u128 [size=16, align=16];
// IR-C23-NEXT:         storage bf16 [size=2, align=2];
// IR-C23-NEXT:         storage f16 [size=2, align=2];
// IR-C23-NEXT:         storage f32 [size=4, align=4];
// IR-C23-NEXT:         storage f64 [size=8, align=8];
// IR-C23-NEXT:         storage f80 [size=16, align=16];
// IR-C23-NEXT:         storage f128 [size=16, align=16];
// IR-C23-NEXT:         storage d32 [size=4, align=4];
// IR-C23-NEXT:         storage d64 [size=8, align=8];
// IR-C23-NEXT:         storage d128 [size=16, align=16];
// IR-C23-NEXT:     }
// IR-C23-NEXT:     atomic_layout = unchanged;
// IR-C23-NEXT: alloca [padding=8, align=16];
// IR-C23-NEXT: }
// SLATE-FILECHECK-END IR-C23
// SLATE-FILECHECK-BEGIN IR-SHORT
// IR-SHORT: module {
// IR-SHORT-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-SHORT-NEXT:         endian = little;
// IR-SHORT-NEXT:         pointer [size=8, align=8];
// IR-SHORT-NEXT:         stack_alignment = 16;
// IR-SHORT-NEXT:         long_double = f80;
// IR-SHORT-NEXT:         storage bool [size=1, align=1];
// IR-SHORT-NEXT:         storage i8, u8 [size=1, align=1];
// IR-SHORT-NEXT:         storage i16, u16 [size=2, align=2];
// IR-SHORT-NEXT:         storage i32, u32 [size=4, align=4];
// IR-SHORT-NEXT:         storage i64, u64 [size=8, align=8];
// IR-SHORT-NEXT:         storage i128, u128 [size=16, align=16];
// IR-SHORT-NEXT:         storage bf16 [size=2, align=2];
// IR-SHORT-NEXT:         storage f16 [size=2, align=2];
// IR-SHORT-NEXT:         storage f32 [size=4, align=4];
// IR-SHORT-NEXT:         storage f64 [size=8, align=8];
// IR-SHORT-NEXT:         storage f80 [size=16, align=16];
// IR-SHORT-NEXT:         storage f128 [size=16, align=16];
// IR-SHORT-NEXT:         storage d32 [size=4, align=4];
// IR-SHORT-NEXT:         storage d64 [size=8, align=8];
// IR-SHORT-NEXT:         storage d128 [size=16, align=16];
// IR-SHORT-NEXT:     }
// IR-SHORT-NEXT:     atomic_layout = unchanged;
// IR-SHORT-NEXT: alloca [padding=8, align=16];
// IR-SHORT-NEXT: }
// SLATE-FILECHECK-END IR-SHORT
