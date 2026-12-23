// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-IR-ERROR IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

struct __attribute__((scalar_storage_order("big-endian"))) S { int m[2][2]; }; int *f(struct S *s) { return &s->m[1][0]; }

// SLATE-FILECHECK-BEGIN IR
// IR: Error:   × semantic analysis failed
// IR: Error:
// IR:   × cannot take address of scalar with reverse storage order
// IR:    ╭─[tests/fixtures/gcc/linux/x86_64/scalar_storage_order_element_address.c:2:109]
// IR:  1 │
// IR:  2 │ struct __attribute__((scalar_storage_order("big-endian"))) S { int m[2][2]; }; int *f(struct S *s) { return &s->m[1][0]; }
// IR:    ·                                                                                                             ───────────
// IR:    ╰────
// SLATE-FILECHECK-END IR
