// SLATE-FILECHECK-ARGS -std=c17
// SLATE-FILECHECK-ERROR PARSE

// cl rejects a literal above 2^64 (C2177 constant too big) instead of truncating it.
unsigned long long too_big = 99999999999999999999;

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × integer literal `99999999999999999999` is too large to be represented in
// PARSE:   │ any integer type
// PARSE:    ╭─[tests/fixtures/error/msvc/windows/x86_64/integer_literal_too_big.c:3:30]
// PARSE:  2 │ // cl rejects a literal above 2^64 (C2177 constant too big) instead of truncating it.
// PARSE:  3 │ unsigned long long too_big = 99999999999999999999;
// PARSE:    ·                              ────────────────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
