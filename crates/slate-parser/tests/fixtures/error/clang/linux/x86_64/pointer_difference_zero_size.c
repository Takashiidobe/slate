// SLATE-FILECHECK-ERROR PARSE
// SLATE-FILECHECK-ARGS -std=gnu11

struct empty {};
enum { difference = (struct empty *)8 - (struct empty *)4 };

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × subtraction of pointers to a zero-sized type in a constant expression
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/pointer_difference_zero_size.c:3:1]
// PARSE:  2 │ struct empty {};
// PARSE:  3 │ enum { difference = (struct empty *)8 - (struct empty *)4 };
// PARSE:    · ────────────────────────────────────────────────────────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
