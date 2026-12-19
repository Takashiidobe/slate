// SLATE-FILECHECK-ERROR PARSE

union U { int i; };
union U global = (union U)1;

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × cast from a member to a union is not supported by MSVC
// PARSE:    ╭─[tests/fixtures/error/msvc/windows/x86_64/union_member_cast.c:3:18]
// PARSE:  2 │ union U { int i; };
// PARSE:  3 │ union U global = (union U)1;
// PARSE:    ·                  ──────────
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × cast from a member to a union is not supported by MSVC
// PARSE:    ╭─[tests/fixtures/error/msvc/windows/x86_64/union_member_cast.c:3:18]
// PARSE:  2 │ union U { int i; };
// PARSE:  3 │ union U global = (union U)1;
// PARSE:    ·                  ──────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
