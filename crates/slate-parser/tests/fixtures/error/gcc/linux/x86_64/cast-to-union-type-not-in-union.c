union U {
  int i;
  float f;
};

union U g(double d) { return (union U)d; }

// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × cast to union type from type not present in union
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/cast-to-union-type-not-in-union.c:6:30]
// PARSE:  5 │
// PARSE:  6 │ union U g(double d) { return (union U)d; }
// PARSE:    ·                              ──────────
// PARSE:  7 │
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
