int classify(unsigned rate) {
    const unsigned local = 5;
    switch (rate) {
    case local: return 1;
    }
    return 0;
}

// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × nonconstant case expression
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/const_object_case_label.c:4:5]
// PARSE:  3 │     switch (rate) {
// PARSE:  4 │     case local: return 1;
// PARSE:    ·     ─────────────────────
// PARSE:  5 │     }
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
