// SLATE-FILECHECK-ARGS -std=c11 -pedantic-errors
// SLATE-FILECHECK-ERROR PARSE

int *ps = &(static int) { 1 };

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error: -Wc11-c23-compat
// PARSE:   × ISO C forbids storage class specifiers in compound literals before C23
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/compound_literal_storage_pedantic_errors.c:2:12]
// PARSE:  1 │
// PARSE:  2 │ int *ps = &(static int) { 1 };
// PARSE:    ·            ──────────────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
