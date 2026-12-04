// SLATE-FILECHECK-DEFINES BOOLEAN BOOLEAN
// SLATE-FILECHECK-DEFINES ODD_BITINT ODD_BITINT
// SLATE-FILECHECK-DEFINES DECIMAL DECIMAL
// SLATE-FILECHECK-DEFINES PARTIAL PARTIAL
// SLATE-FILECHECK-DEFINES EMPTY EMPTY
// SLATE-FILECHECK-DEFINES LANES LANES
// SLATE-FILECHECK-DEFINES RESIZE RESIZE
// SLATE-FILECHECK-DEFINES REMAINDER REMAINDER
// SLATE-FILECHECK-DEFINES COMPLEMENT COMPLEMENT
// SLATE-FILECHECK-DEFINES CONDITION CONDITION
// SLATE-FILECHECK-DEFINES LOGICAL LOGICAL
// SLATE-FILECHECK-ERROR BOOLEAN
// SLATE-FILECHECK-ERROR ODD_BITINT
// SLATE-FILECHECK-ERROR DECIMAL
// SLATE-FILECHECK-ERROR PARTIAL
// SLATE-FILECHECK-ERROR EMPTY
// SLATE-FILECHECK-ERROR LANES
// SLATE-FILECHECK-ERROR RESIZE
// SLATE-FILECHECK-ERROR REMAINDER
// SLATE-FILECHECK-ERROR COMPLEMENT
// SLATE-FILECHECK-ERROR CONDITION
// SLATE-FILECHECK-ERROR LOGICAL
// SLATE-FILECHECK-ARGS --dump-ir

typedef int v4si __attribute__((vector_size(16)));
typedef int v2si __attribute__((vector_size(8)));
typedef float v4sf __attribute__((vector_size(16)));

#ifdef BOOLEAN
typedef _Bool v4b __attribute__((vector_size(4)));
v4b boolean;
#endif
#ifdef ODD_BITINT
typedef _BitInt(17) v4b17 __attribute__((ext_vector_type(4)));
v4b17 odd_bitint;
#endif
#ifdef DECIMAL
typedef _Decimal64 v2d __attribute__((vector_size(16)));
v2d decimal;
#endif
#ifdef PARTIAL
typedef int v3si __attribute__((vector_size(6)));
v3si partial;
#endif
#ifdef EMPTY
typedef int v0si __attribute__((vector_size(0)));
v0si empty;
#endif
#ifdef LANES
typedef int v0ext __attribute__((ext_vector_type(0)));
v0ext lanes;
#endif

v4si invalid(v4si a, v2si b, v4sf c) {
#ifdef RESIZE
    return b;
#endif
#ifdef REMAINDER
    return c % c;
#endif
#ifdef COMPLEMENT
    return ~c;
#endif
#ifdef CONDITION
    if (a) {
        return a;
    }
#endif
#ifdef LOGICAL
    return a && a;
#endif
    return a;
}

// SLATE-FILECHECK-BEGIN BOOLEAN
// BOOLEAN: Error:   × semantic analysis failed
// BOOLEAN: Error:
// BOOLEAN:   × vector element must be an integer or real floating type
// BOOLEAN:    ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:7:1]
// BOOLEAN:  6 │ #ifdef BOOLEAN
// BOOLEAN:  7 │ typedef _Bool v4b __attribute__((vector_size(4)));
// BOOLEAN:    · ──────────────────────────────────────────────────
// BOOLEAN:  8 │ v4b boolean;
// BOOLEAN:    ╰────
// SLATE-FILECHECK-END BOOLEAN
// SLATE-FILECHECK-BEGIN ODD_BITINT
// ODD_BITINT: Error:   × semantic analysis failed
// ODD_BITINT: Error:
// ODD_BITINT:   × '_BitInt' vector element width must be a power of 2
// ODD_BITINT:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:11:1]
// ODD_BITINT:  10 │ #ifdef ODD_BITINT
// ODD_BITINT:  11 │ typedef _BitInt(17) v4b17 __attribute__((ext_vector_type(4)));
// ODD_BITINT:     · ──────────────────────────────────────────────────────────────
// ODD_BITINT:  12 │ v4b17 odd_bitint;
// ODD_BITINT:     ╰────
// SLATE-FILECHECK-END ODD_BITINT
// SLATE-FILECHECK-BEGIN DECIMAL
// DECIMAL: Error:   × semantic analysis failed
// DECIMAL: Error:
// DECIMAL:   × vector element must be an integer or real floating type
// DECIMAL:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:15:1]
// DECIMAL:  14 │ #ifdef DECIMAL
// DECIMAL:  15 │ typedef _Decimal64 v2d __attribute__((vector_size(16)));
// DECIMAL:     · ────────────────────────────────────────────────────────
// DECIMAL:  16 │ v2d decimal;
// DECIMAL:     ╰────
// SLATE-FILECHECK-END DECIMAL
// SLATE-FILECHECK-BEGIN PARTIAL
// PARTIAL: Error:   × semantic analysis failed
// PARTIAL: Error:
// PARTIAL:   × vector_size must be a multiple of the element size
// PARTIAL:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:19:1]
// PARTIAL:  18 │ #ifdef PARTIAL
// PARTIAL:  19 │ typedef int v3si __attribute__((vector_size(6)));
// PARTIAL:     · ─────────────────────────────────────────────────
// PARTIAL:  20 │ v3si partial;
// PARTIAL:     ╰────
// SLATE-FILECHECK-END PARTIAL
// SLATE-FILECHECK-BEGIN EMPTY
// EMPTY: Error:   × semantic analysis failed
// EMPTY: Error:
// EMPTY:   × vector_size must be a positive constant
// EMPTY:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:23:1]
// EMPTY:  22 │ #ifdef EMPTY
// EMPTY:  23 │ typedef int v0si __attribute__((vector_size(0)));
// EMPTY:     · ─────────────────────────────────────────────────
// EMPTY:  24 │ v0si empty;
// EMPTY:     ╰────
// SLATE-FILECHECK-END EMPTY
// SLATE-FILECHECK-BEGIN LANES
// LANES: Error:   × semantic analysis failed
// LANES: Error:
// LANES:   × ext_vector_type must be a positive constant
// LANES:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:27:1]
// LANES:  26 │ #ifdef LANES
// LANES:  27 │ typedef int v0ext __attribute__((ext_vector_type(0)));
// LANES:     · ──────────────────────────────────────────────────────
// LANES:  28 │ v0ext lanes;
// LANES:     ╰────
// SLATE-FILECHECK-END LANES
// SLATE-FILECHECK-BEGIN RESIZE
// RESIZE: Error:   × semantic analysis failed
// RESIZE: Error:
// RESIZE:   × conversion between vector types of different size
// RESIZE:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:33:12]
// RESIZE:  32 │ #ifdef RESIZE
// RESIZE:  33 │     return b;
// RESIZE:     ·            ─
// RESIZE:  34 │ #endif
// RESIZE:     ╰────
// SLATE-FILECHECK-END RESIZE
// SLATE-FILECHECK-BEGIN REMAINDER
// REMAINDER: Error:   × semantic analysis failed
// REMAINDER: Error:
// REMAINDER:   × operator requires integer vector elements
// REMAINDER:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:36:12]
// REMAINDER:  35 │ #ifdef REMAINDER
// REMAINDER:  36 │     return c % c;
// REMAINDER:     ·            ─────
// REMAINDER:  37 │ #endif
// REMAINDER:     ╰────
// SLATE-FILECHECK-END REMAINDER
// SLATE-FILECHECK-BEGIN COMPLEMENT
// COMPLEMENT: Error:   × semantic analysis failed
// COMPLEMENT: Error:
// COMPLEMENT:   × bitwise complement of a floating vector
// COMPLEMENT:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:39:12]
// COMPLEMENT:  38 │ #ifdef COMPLEMENT
// COMPLEMENT:  39 │     return ~c;
// COMPLEMENT:     ·            ──
// COMPLEMENT:  40 │ #endif
// COMPLEMENT:     ╰────
// SLATE-FILECHECK-END COMPLEMENT
// SLATE-FILECHECK-BEGIN CONDITION
// CONDITION: Error:   × semantic analysis failed
// CONDITION: Error:
// CONDITION:   × non-scalar condition
// CONDITION:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:42:9]
// CONDITION:  41 │ #ifdef CONDITION
// CONDITION:  42 │     if (a) {
// CONDITION:     ·         ─
// CONDITION:  43 │         return a;
// CONDITION:     ╰────
// SLATE-FILECHECK-END CONDITION
// SLATE-FILECHECK-BEGIN LOGICAL
// LOGICAL: Error:   × semantic analysis failed
// LOGICAL: Error:
// LOGICAL:   × non-scalar condition
// LOGICAL:     ╭─[tests/fixtures/error/clang/linux/x86_64/ir_vector_invalid.c:47:12]
// LOGICAL:  46 │ #ifdef LOGICAL
// LOGICAL:  47 │     return a && a;
// LOGICAL:     ·            ──────
// LOGICAL:  48 │ #endif
// LOGICAL:     ╰────
// SLATE-FILECHECK-END LOGICAL
