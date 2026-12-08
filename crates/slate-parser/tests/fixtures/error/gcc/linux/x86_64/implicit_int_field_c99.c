// SLATE-FILECHECK-DEFINES PARSE
// SLATE-FILECHECK-ERROR PARSE
// SLATE-FILECHECK-STD PARSE c99

struct implicit { const qualified : 3; };

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × unknown type name `qualified`
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/implicit_int_field_c99.c:2:25]
// PARSE:  1 │
// PARSE:  2 │ struct implicit { const qualified : 3; };
// PARSE:    ·                         ─────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
