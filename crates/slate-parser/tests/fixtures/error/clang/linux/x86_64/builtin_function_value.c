// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ERROR IR
// SLATE-FILECHECK-ARGS --dump-ir

int (*p)(unsigned) = __builtin_popcount;
void *q(void) { return &__builtin_va_start; }

// SLATE-FILECHECK-BEGIN IR
// IR: Error:   × semantic analysis failed
// IR: Error:
// IR:   × builtin functions must be directly called
// IR:    ╭─[tests/fixtures/error/clang/linux/x86_64/builtin_function_value.c:2:22]
// IR:  1 │
// IR:  2 │ int (*p)(unsigned) = __builtin_popcount;
// IR:    ·                      ──────────────────
// IR:  3 │ void *q(void) { return &__builtin_va_start; }
// IR:    ╰────
// IR: Error:
// IR:   × builtin functions must be directly called
// IR:    ╭─[tests/fixtures/error/clang/linux/x86_64/builtin_function_value.c:2:22]
// IR:  1 │
// IR:  2 │ int (*p)(unsigned) = __builtin_popcount;
// IR:    ·                      ──────────────────
// IR:  3 │ void *q(void) { return &__builtin_va_start; }
// IR:    ╰────
// IR: Error:
// IR:   × builtin functions must be directly called
// IR:    ╭─[tests/fixtures/error/clang/linux/x86_64/builtin_function_value.c:3:25]
// IR:  2 │ int (*p)(unsigned) = __builtin_popcount;
// IR:  3 │ void *q(void) { return &__builtin_va_start; }
// IR:    ·                         ──────────────────
// IR:    ╰────
// SLATE-FILECHECK-END IR
