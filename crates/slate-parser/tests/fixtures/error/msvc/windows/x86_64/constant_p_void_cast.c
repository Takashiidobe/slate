// SLATE-FILECHECK-ERROR PARSE

enum { value = __builtin_constant_p((void)42) };

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × void argument to __builtin_constant_p
// PARSE:    ╭─[tests/fixtures/error/msvc/windows/x86_64/constant_p_void_cast.c:2:1]
// PARSE:  1 │
// PARSE:  2 │ enum { value = __builtin_constant_p((void)42) };
// PARSE:    · ────────────────────────────────────────────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
