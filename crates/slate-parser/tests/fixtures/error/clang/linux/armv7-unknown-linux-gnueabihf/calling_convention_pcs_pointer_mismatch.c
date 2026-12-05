// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ERROR IR
// SLATE-FILECHECK-ARGS --dump-ir

float __attribute__((pcs("aapcs-vfp"))) vfp(float a);
float (*plain)(float) = vfp;

// SLATE-FILECHECK-BEGIN IR
// IR: Error:   × semantic analysis failed
// IR: Error: -Wincompatible-pointer-types
// IR:   × incompatible pointer types
// IR:    ╭─[tests/fixtures/error/clang/linux/armv7-unknown-linux-gnueabihf/calling_convention_pcs_pointer_mismatch.c:3:25]
// IR:  2 │ float __attribute__((pcs("aapcs-vfp"))) vfp(float a);
// IR:  3 │ float (*plain)(float) = vfp;
// IR:    ·                         ───
// IR:  4 │
// IR:    ╰────
// SLATE-FILECHECK-END IR
