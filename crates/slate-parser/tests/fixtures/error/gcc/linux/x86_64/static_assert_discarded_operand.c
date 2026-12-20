// SLATE-FILECHECK-DEFINES CONSTANTS CONSTANTS
// SLATE-FILECHECK-DEFINES CALL CALL
// SLATE-FILECHECK-DEFINES VOLATILE VOLATILE
// SLATE-FILECHECK-ERROR CONSTANTS
// SLATE-FILECHECK-ERROR CALL
// SLATE-FILECHECK-ERROR VOLATILE
// SLATE-FILECHECK-ARGS --dump-ir

int f(void);
volatile int v;

#ifdef CONSTANTS
_Static_assert((0 / 0 + 1) || 1, "");
#endif
#ifdef CALL
_Static_assert(f() || 1, "");
#endif
#ifdef VOLATILE
_Static_assert(v || 1, "");
#endif

// SLATE-FILECHECK-BEGIN CONSTANTS
// CONSTANTS: Error:   × semantic analysis failed
// CONSTANTS: Error:
// CONSTANTS:   × static assertion requires an integer constant expression: nonconstant or
// CONSTANTS:   │ undefined integer expression
// CONSTANTS:    ╭─[tests/fixtures/error/gcc/linux/x86_64/static_assert_discarded_operand.c:6:16]
// CONSTANTS:  5 │ #ifdef CONSTANTS
// CONSTANTS:  6 │ _Static_assert((0 / 0 + 1) || 1, "");
// CONSTANTS:    ·                ────────────────
// CONSTANTS:  7 │ #endif
// CONSTANTS:    ╰────
// SLATE-FILECHECK-END CONSTANTS
// SLATE-FILECHECK-BEGIN CALL
// CALL: Error:   × semantic analysis failed
// CALL: Error:
// CALL:   × static assertion requires an integer constant expression: call to a
// CALL:   │ function that cannot be constant folded
// CALL:     ╭─[tests/fixtures/error/gcc/linux/x86_64/static_assert_discarded_operand.c:9:16]
// CALL:   8 │ #ifdef CALL
// CALL:   9 │ _Static_assert(f() || 1, "");
// CALL:     ·                ───
// CALL:  10 │ #endif
// CALL:     ╰────
// SLATE-FILECHECK-END CALL
// SLATE-FILECHECK-BEGIN VOLATILE
// VOLATILE: Error:   × semantic analysis failed
// VOLATILE: Error:
// VOLATILE:   × static assertion requires an integer constant expression: nonconstant or
// VOLATILE:   │ unknown identifier
// VOLATILE:     ╭─[tests/fixtures/error/gcc/linux/x86_64/static_assert_discarded_operand.c:12:16]
// VOLATILE:  11 │ #ifdef VOLATILE
// VOLATILE:  12 │ _Static_assert(v || 1, "");
// VOLATILE:     ·                ──────
// VOLATILE:  13 │ #endif
// VOLATILE:     ╰────
// SLATE-FILECHECK-END VOLATILE
