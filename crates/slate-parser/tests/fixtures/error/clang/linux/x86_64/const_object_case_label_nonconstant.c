int classify(int rate, int x) {
    const int from_argument = x;
    const volatile int volatile_local = 2;
    int mutable_local = 3;
    switch (rate) {
    case from_argument: return 1;
    case volatile_local: return 2;
    case mutable_local: return 3;
    }
    return 0;
}

// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × nonconstant case expression
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/const_object_case_label_nonconstant.c:6:5]
// PARSE:  5 │     switch (rate) {
// PARSE:  6 │     case from_argument: return 1;
// PARSE:    ·     ─────────────────────────────
// PARSE:  7 │     case volatile_local: return 2;
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × nonconstant case expression
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/const_object_case_label_nonconstant.c:7:5]
// PARSE:  6 │     case from_argument: return 1;
// PARSE:  7 │     case volatile_local: return 2;
// PARSE:    ·     ──────────────────────────────
// PARSE:  8 │     case mutable_local: return 3;
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × nonconstant case expression
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/const_object_case_label_nonconstant.c:8:5]
// PARSE:  7 │     case volatile_local: return 2;
// PARSE:  8 │     case mutable_local: return 3;
// PARSE:    ·     ─────────────────────────────
// PARSE:  9 │     }
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
