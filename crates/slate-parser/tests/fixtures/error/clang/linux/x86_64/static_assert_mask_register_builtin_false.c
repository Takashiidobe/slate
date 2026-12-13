// SLATE-FILECHECK-ERROR PARSE

_Static_assert(__builtin_ia32_kandhi(3, 1) == 0, "kand");
_Static_assert(__builtin_ia32_kortestchi(0xff00, 0xff) == 0, "kortestc");
_Static_assert(__builtin_ia32_kshiftlihi(1, 16) == 1, "kshift past width");

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × static assertion failed: kand
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/static_assert_mask_register_builtin_false.c:2:16]
// PARSE:  1 │
// PARSE:  2 │ _Static_assert(__builtin_ia32_kandhi(3, 1) == 0, "kand");
// PARSE:    ·                ────────────────────────────────
// PARSE:  3 │ _Static_assert(__builtin_ia32_kortestchi(0xff00, 0xff) == 0, "kortestc");
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × static assertion failed: kortestc
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/static_assert_mask_register_builtin_false.c:3:16]
// PARSE:  2 │ _Static_assert(__builtin_ia32_kandhi(3, 1) == 0, "kand");
// PARSE:  3 │ _Static_assert(__builtin_ia32_kortestchi(0xff00, 0xff) == 0, "kortestc");
// PARSE:    ·                ────────────────────────────────────────────
// PARSE:  4 │ _Static_assert(__builtin_ia32_kshiftlihi(1, 16) == 1, "kshift past width");
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × static assertion failed: kshift past width
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/static_assert_mask_register_builtin_false.c:4:16]
// PARSE:  3 │ _Static_assert(__builtin_ia32_kortestchi(0xff00, 0xff) == 0, "kortestc");
// PARSE:  4 │ _Static_assert(__builtin_ia32_kshiftlihi(1, 16) == 1, "kshift past width");
// PARSE:    ·                ─────────────────────────────────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
