enum model { MODEL_A, MODEL_B };
enum model assign(void *p) { enum model m = p; return m; }

// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error: -Wint-conversion
// PARSE:   × incompatible pointer to integer conversion
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/pointer_to_enum_assignment.c:2:45]
// PARSE:  1 │ enum model { MODEL_A, MODEL_B };
// PARSE:  2 │ enum model assign(void *p) { enum model m = p; return m; }
// PARSE:    ·                                             ─
// PARSE:  3 │
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
