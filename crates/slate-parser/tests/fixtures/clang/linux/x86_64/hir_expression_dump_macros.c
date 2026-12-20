// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir-expressions --show-macros

#define PAIR(x) (x) + 1; (x) + 2
#define RESULT(x) return (short)(x)

long roots(void) {
    PAIR(3);
    RESULT(4);
}

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: add<i32, overflow=ub>(const<i32>(3), const<i32>(1))
// DEFAULT-NEXT: add<i32, overflow=ub>(const<i32>(3), const<i32>(2))
// DEFAULT-NEXT: truncate<i16, reason=explicit, fits=always>(const<i32>(4))
// SLATE-FILECHECK-END DEFAULT
