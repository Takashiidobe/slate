// SLATE-FILECHECK-STD SIZEOF_TYPE c99
// SLATE-FILECHECK-STD SIZEOF_EXPR c99
// SLATE-FILECHECK-DEFINES SIZEOF_TYPE SIZEOF_TYPE
// SLATE-FILECHECK-DEFINES SIZEOF_EXPR SIZEOF_EXPR
// SLATE-FILECHECK-ERROR SIZEOF_TYPE
// SLATE-FILECHECK-ERROR SIZEOF_EXPR
// SLATE-FILECHECK-ARGS --dump-ir

unsigned long f(int n) {
#ifdef SIZEOF_TYPE
  static unsigned long s = sizeof(int[n]);
#endif
#ifdef SIZEOF_EXPR
  int a[n];
  static unsigned long s = sizeof a;
#endif
  return s;
}

// SLATE-FILECHECK-BEGIN SIZEOF_TYPE
// SIZEOF_TYPE: Error:   × semantic analysis failed
// SIZEOF_TYPE: Error:
// SIZEOF_TYPE:   × initializer element is not a compile-time constant: size of a variable
// SIZEOF_TYPE:   │ length array
// SIZEOF_TYPE:    ╭─[tests/fixtures/error/clang/linux/x86_64/static_initializer_vla_size.c:4:28]
// SIZEOF_TYPE:  3 │ #ifdef SIZEOF_TYPE
// SIZEOF_TYPE:  4 │   static unsigned long s = sizeof(int[n]);
// SIZEOF_TYPE:    ·                            ──────────────
// SIZEOF_TYPE:  5 │ #endif
// SIZEOF_TYPE:    ╰────
// SLATE-FILECHECK-END SIZEOF_TYPE
// SLATE-FILECHECK-BEGIN SIZEOF_EXPR
// SIZEOF_EXPR: Error:   × semantic analysis failed
// SIZEOF_EXPR: Error:
// SIZEOF_EXPR:   × initializer element is not a compile-time constant: size of a variable
// SIZEOF_EXPR:   │ length array
// SIZEOF_EXPR:    ╭─[tests/fixtures/error/clang/linux/x86_64/static_initializer_vla_size.c:8:28]
// SIZEOF_EXPR:  7 │   int a[n];
// SIZEOF_EXPR:  8 │   static unsigned long s = sizeof a;
// SIZEOF_EXPR:    ·                            ────────
// SIZEOF_EXPR:  9 │ #endif
// SIZEOF_EXPR:    ╰────
// SLATE-FILECHECK-END SIZEOF_EXPR
