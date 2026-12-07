// SLATE-FILECHECK-DEFINES ONE ONE
// SLATE-FILECHECK-ERROR ONE
// SLATE-FILECHECK-DEFINES SECOND SECOND
// SLATE-FILECHECK-ERROR SECOND
// SLATE-FILECHECK-DEFINES ZERO ZERO
// SLATE-FILECHECK-ERROR ZERO
// SLATE-FILECHECK-DEFINES VARIADIC VARIADIC
// SLATE-FILECHECK-ERROR VARIADIC

void *ok(int n, int k) __attribute__((alloc_size(1, 2)));

#ifdef ONE
void *m(int n) __attribute__((alloc_size(3)));
#endif

#ifdef SECOND
void *m(int n, int k) __attribute__((alloc_size(1, 3)));
#endif

#ifdef ZERO
void *m(int n) __attribute__((alloc_size(0)));
#endif

#ifdef VARIADIC
void *m(int n, ...) __attribute__((alloc_size(2)));
#endif

// SLATE-FILECHECK-BEGIN ONE
// ONE: Error:   × semantic analysis failed
// ONE: Error:
// ONE:   × 'alloc_size' attribute parameter 1 is out of bounds
// ONE:    ╭─[tests/fixtures/error/clang/linux/x86_64/alloc_size_out_of_bounds.c:5:42]
// ONE:  4 │ #ifdef ONE
// ONE:  5 │ void *m(int n) __attribute__((alloc_size(3)));
// ONE:    ·                                          ─
// ONE:  6 │ #endif
// ONE:    ╰────
// SLATE-FILECHECK-END ONE
// SLATE-FILECHECK-BEGIN SECOND
// SECOND: Error:   × semantic analysis failed
// SECOND: Error:
// SECOND:   × 'alloc_size' attribute parameter 2 is out of bounds
// SECOND:     ╭─[tests/fixtures/error/clang/linux/x86_64/alloc_size_out_of_bounds.c:9:52]
// SECOND:   8 │ #ifdef SECOND
// SECOND:   9 │ void *m(int n, int k) __attribute__((alloc_size(1, 3)));
// SECOND:     ·                                                    ─
// SECOND:  10 │ #endif
// SECOND:     ╰────
// SLATE-FILECHECK-END SECOND
// SLATE-FILECHECK-BEGIN ZERO
// ZERO: Error:   × semantic analysis failed
// ZERO: Error:
// ZERO:   × 'alloc_size' attribute parameter 1 is out of bounds
// ZERO:     ╭─[tests/fixtures/error/clang/linux/x86_64/alloc_size_out_of_bounds.c:13:42]
// ZERO:  12 │ #ifdef ZERO
// ZERO:  13 │ void *m(int n) __attribute__((alloc_size(0)));
// ZERO:     ·                                          ─
// ZERO:  14 │ #endif
// ZERO:     ╰────
// SLATE-FILECHECK-END ZERO
// SLATE-FILECHECK-BEGIN VARIADIC
// VARIADIC: Error:   × semantic analysis failed
// VARIADIC: Error:
// VARIADIC:   × 'alloc_size' attribute parameter 1 is out of bounds
// VARIADIC:     ╭─[tests/fixtures/error/clang/linux/x86_64/alloc_size_out_of_bounds.c:17:47]
// VARIADIC:  16 │ #ifdef VARIADIC
// VARIADIC:  17 │ void *m(int n, ...) __attribute__((alloc_size(2)));
// VARIADIC:     ·                                               ─
// VARIADIC:  18 │ #endif
// VARIADIC:     ╰────
// SLATE-FILECHECK-END VARIADIC
