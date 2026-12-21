// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES C23 -DC23
// SLATE-FILECHECK-STD C23 c23
// SLATE-FILECHECK-WARNING C23
// SLATE-FILECHECK-DEFINES SHORT
// SLATE-FILECHECK-STD SHORT gnu17
// SLATE-FILECHECK-PREFIX-ARGS SHORT -fshort-wchar
// SLATE-FILECHECK-WARNING SHORT

// gcc warns on a hex or octal escape wider than the code unit and keeps its low
// bits; clang rejects it.
_Static_assert(u'\x10ffff' == 0xffff, "u'' keeps the low 16 bits");
_Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
_Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
_Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
_Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
_Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
#ifdef C23
_Static_assert(u8'\xffff' == 0xff, "u8'' keeps the low byte");
_Static_assert(u8'\x100' == 0, "u8'' 0x100 truncates to 0");
_Static_assert(u8'\777' == 0xff, "octal escape out of range");
#else
_Static_assert(L'\x10ffff' == 0xffff, "16-bit wchar_t keeps the low 16 bits");
#endif
_Static_assert(u'\777' == 0x1ff && u'\x0000000041' == 0x41, "in range: no warning");

// SLATE-FILECHECK-BEGIN C23
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:4:16]
// C23:  3 │ // bits; clang rejects it.
// C23:  4 │ _Static_assert(u'\x10ffff' == 0xffff, "u'' keeps the low 16 bits");
// C23:    ·                ───────────
// C23:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:5:16]
// C23:  4 │ _Static_assert(u'\x10ffff' == 0xffff, "u'' keeps the low 16 bits");
// C23:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// C23:    ·                ──────────────
// C23:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:6:16]
// C23:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// C23:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// C23:    ·                ──────────────
// C23:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:7:16]
// C23:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// C23:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// C23:    ·                ───────
// C23:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:8:23]
// C23:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// C23:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// C23:    ·                       ───────────────
// C23:  9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ octal escape sequence out of range
// C23:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:8:23]
// C23:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// C23:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// C23:    ·                       ───────────────
// C23:  9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// C23:    ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:9:23]
// C23:   8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// C23:   9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// C23:     ·                       ───────────
// C23:  10 │ #ifdef C23
// C23:     ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:11:16]
// C23:  10 │ #ifdef C23
// C23:  11 │ _Static_assert(u8'\xffff' == 0xff, "u8'' keeps the low byte");
// C23:     ·                ──────────
// C23:  12 │ _Static_assert(u8'\x100' == 0, "u8'' 0x100 truncates to 0");
// C23:     ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ hex escape sequence out of range
// C23:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:12:16]
// C23:  11 │ _Static_assert(u8'\xffff' == 0xff, "u8'' keeps the low byte");
// C23:  12 │ _Static_assert(u8'\x100' == 0, "u8'' 0x100 truncates to 0");
// C23:     ·                ─────────
// C23:  13 │ _Static_assert(u8'\777' == 0xff, "octal escape out of range");
// C23:     ╰────
// C23: -Wescape-out-of-range
// C23:   ⚠ octal escape sequence out of range
// C23:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:13:16]
// C23:  12 │ _Static_assert(u8'\x100' == 0, "u8'' 0x100 truncates to 0");
// C23:  13 │ _Static_assert(u8'\777' == 0xff, "octal escape out of range");
// C23:     ·                ────────
// C23:  14 │ #else
// C23:     ╰────
// SLATE-FILECHECK-END C23
// SLATE-FILECHECK-BEGIN SHORT
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:4:16]
// SHORT:  3 │ // bits; clang rejects it.
// SHORT:  4 │ _Static_assert(u'\x10ffff' == 0xffff, "u'' keeps the low 16 bits");
// SHORT:    ·                ───────────
// SHORT:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:5:16]
// SHORT:  4 │ _Static_assert(u'\x10ffff' == 0xffff, "u'' keeps the low 16 bits");
// SHORT:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// SHORT:    ·                ──────────────
// SHORT:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:6:16]
// SHORT:  5 │ _Static_assert(u'\xfffff0041' == 0x41, "digits past 32 bits still truncate");
// SHORT:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// SHORT:    ·                ──────────────
// SHORT:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:7:16]
// SHORT:  6 │ _Static_assert(U'\x1ffffffff' == 0xffffffff, "U'' escape wider than 32 bits");
// SHORT:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// SHORT:    ·                ───────
// SHORT:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:8:23]
// SHORT:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// SHORT:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// SHORT:    ·                       ───────────────
// SHORT:  9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ octal escape sequence out of range
// SHORT:    ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:8:23]
// SHORT:  7 │ _Static_assert('\x1ff' == -1, "plain char keeps the low byte, then sign-extends");
// SHORT:  8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// SHORT:    ·                       ───────────────
// SHORT:  9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// SHORT:    ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:9:23]
// SHORT:   8 │ _Static_assert(sizeof("\x41\x1ff\777") == 4, "string escapes stay one unit each");
// SHORT:   9 │ _Static_assert(sizeof(u"\x10ffff") == 4, "u\"\" escape stays one unit");
// SHORT:     ·                       ───────────
// SHORT:  10 │ #ifdef C23
// SHORT:     ╰────
// SHORT: -Wescape-out-of-range
// SHORT:   ⚠ hex escape sequence out of range
// SHORT:     ╭─[tests/fixtures/gcc/linux/x86_64/escape_out_of_range.c:15:16]
// SHORT:  14 │ #else
// SHORT:  15 │ _Static_assert(L'\x10ffff' == 0xffff, "16-bit wchar_t keeps the low 16 bits");
// SHORT:     ·                ───────────
// SHORT:  16 │ #endif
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
