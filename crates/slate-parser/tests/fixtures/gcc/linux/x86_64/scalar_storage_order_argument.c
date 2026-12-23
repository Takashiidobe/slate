// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-IR-ERROR IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

struct __attribute__((scalar_storage_order("middle-endian"))) S { int a; } s;

// SLATE-FILECHECK-BEGIN IR
// IR: Error:   × semantic analysis failed
// IR: Error:
// IR:   × invalid attribute
// IR:    ╭─[tests/fixtures/gcc/linux/x86_64/scalar_storage_order_argument.c:2:1]
// IR:  1 │
// IR:  2 │ struct __attribute__((scalar_storage_order("middle-endian"))) S { int a; } s;
// IR:    · ─────────────────────────────────────────────────────────────────────────────
// IR:    ╰────
// IR: Error:
// IR:   × invalid arguments for attribute `scalar_storage_order`
// IR:    ╭─[tests/fixtures/gcc/linux/x86_64/scalar_storage_order_argument.c:2:23]
// IR:  1 │
// IR:  2 │ struct __attribute__((scalar_storage_order("middle-endian"))) S { int a; } s;
// IR:    ·                       ────────────────────
// IR:    ╰────
// SLATE-FILECHECK-END IR
