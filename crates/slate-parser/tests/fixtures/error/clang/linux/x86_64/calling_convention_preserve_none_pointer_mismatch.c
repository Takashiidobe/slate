// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ERROR IR
// SLATE-FILECHECK-ARGS --dump-ir

int __attribute__((preserve_none)) none(int a);
int (*plain)(int) = none;

// SLATE-FILECHECK-BEGIN IR
// IR: Error:   × semantic analysis failed
// IR: Error: -Wincompatible-pointer-types
// IR:   × incompatible pointer types
// IR:    ╭─[tests/fixtures/error/clang/linux/x86_64/calling_convention_preserve_none_pointer_mismatch.c:3:21]
// IR:  2 │ int __attribute__((preserve_none)) none(int a);
// IR:  3 │ int (*plain)(int) = none;
// IR:    ·                     ────
// IR:  4 │
// IR:    ╰────
// SLATE-FILECHECK-END IR
