int g(void) { return h(1); }
int h(int x);
int f();
int f();
int f(int x);
int k();
int k(x) int x; { return x; }
int m(void) { extern int n(); return n(2); }
int n(int y);
int p();
int p(int y) { return y; }

// SLATE-FILECHECK-ARGS -Wno-implicit-function-declaration
// SLATE-FILECHECK-DEFINES C17
// SLATE-FILECHECK-STD C17 c17
// SLATE-FILECHECK-WARNING C17

// SLATE-FILECHECK-BEGIN C17
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ a function declaration without a prototype is deprecated in all versions
// C17:   │ of C and is treated as a zero-parameter prototype in C23, conflicting with
// C17:   │ a subsequent declaration
// C17:    ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:4:5]
// C17:  3 │ int f();
// C17:  4 │ int f();
// C17:    ·     ───
// C17:  5 │ int f(int x);
// C17:    ╰────
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ a function definition without a prototype is deprecated in all versions of
// C17:   │ C and is not supported in C23
// C17:    ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:7:1]
// C17:  6 │ int k();
// C17:  7 │ int k(x) int x; { return x; }
// C17:    · ─────────────────────────────
// C17:  8 │ int m(void) { extern int n(); return n(2); }
// C17:    ╰────
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ a function declaration without a prototype is deprecated in all versions
// C17:   │ of C and is treated as a zero-parameter prototype in C23, conflicting with
// C17:   │ a subsequent definition
// C17:    ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:6:5]
// C17:  5 │ int f(int x);
// C17:  6 │ int k();
// C17:    ·     ───
// C17:  7 │ int k(x) int x; { return x; }
// C17:    ╰────
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ passing arguments to 'n' without a prototype is deprecated in all versions
// C17:   │ of C and is not supported in C23
// C17:    ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:8:38]
// C17:  7 │ int k(x) int x; { return x; }
// C17:  8 │ int m(void) { extern int n(); return n(2); }
// C17:    ·                                      ────
// C17:  9 │ int n(int y);
// C17:    ╰────
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ a function declaration without a prototype is deprecated in all versions
// C17:   │ of C and is treated as a zero-parameter prototype in C23, conflicting with
// C17:   │ a subsequent declaration
// C17:    ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:8:26]
// C17:  7 │ int k(x) int x; { return x; }
// C17:  8 │ int m(void) { extern int n(); return n(2); }
// C17:    ·                          ───
// C17:  9 │ int n(int y);
// C17:    ╰────
// C17: -Wdeprecated-non-prototype
// C17:   ⚠ a function declaration without a prototype is deprecated in all versions
// C17:   │ of C and is treated as a zero-parameter prototype in C23, conflicting with
// C17:   │ a subsequent definition
// C17:     ╭─[tests/fixtures/clang/linux/x86_64/deprecated_non_prototype_conflicts.c:10:5]
// C17:   9 │ int n(int y);
// C17:  10 │ int p();
// C17:     ·     ───
// C17:  11 │ int p(int y) { return y; }
// C17:     ╰────
// SLATE-FILECHECK-END C17
// SLATE-FILECHECK-BEGIN IR-C17
// IR-C17: module {
// IR-C17-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-C17-NEXT:         endian = little;
// IR-C17-NEXT:         pointer [size=8, align=8];
// IR-C17-NEXT:         stack_alignment = 16;
// IR-C17-NEXT:         long_double = f80;
// IR-C17-NEXT:         storage bool [size=1, align=1];
// IR-C17-NEXT:         storage i8, u8 [size=1, align=1];
// IR-C17-NEXT:         storage i16, u16 [size=2, align=2];
// IR-C17-NEXT:         storage i32, u32 [size=4, align=4];
// IR-C17-NEXT:         storage i64, u64 [size=8, align=8];
// IR-C17-NEXT:         storage i128, u128 [size=16, align=16];
// IR-C17-NEXT:         storage bf16 [size=2, align=2];
// IR-C17-NEXT:         storage f16 [size=2, align=2];
// IR-C17-NEXT:         storage f32 [size=4, align=4];
// IR-C17-NEXT:         storage f64 [size=8, align=8];
// IR-C17-NEXT:         storage f80 [size=16, align=16];
// IR-C17-NEXT:         storage f128 [size=16, align=16];
// IR-C17-NEXT:         storage d32 [size=4, align=4];
// IR-C17-NEXT:         storage d64 [size=8, align=8];
// IR-C17-NEXT:         storage d128 [size=16, align=16];
// IR-C17-NEXT:     }
// IR-C17-NEXT:     atomic_layout = promote;
// IR-C17-NEXT:     fn %[[VALUE_h:[0-9]+]] @h(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external];
// IR-C17-NEXT:     fn %[[VALUE_g:[0-9]+]] @g() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-C17-NEXT:         return call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_h]], const<i32>(1));
// IR-C17-NEXT:     }
// IR-C17-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external];
// IR-C17-NEXT:     fn %[[VALUE_k:[0-9]+]] @k(%[[VALUE_x_3:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-C17-NEXT:         return read<i32>(%[[VALUE_x_3]]);
// IR-C17-NEXT:     }
// IR-C17-NEXT:     fn %[[VALUE_n:[0-9]+]] @n(%[[VALUE_y:[0-9]+]] y: i32) -> i32 [linkage=external];
// IR-C17-NEXT:     fn %[[VALUE_m:[0-9]+]] @m() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-C17-NEXT:         return call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_n]], const<i32>(2));
// IR-C17-NEXT:     }
// IR-C17-NEXT:     fn %[[VALUE_p:[0-9]+]] @p(%[[VALUE_y_2:[0-9]+]] y: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-C17-NEXT:         return read<i32>(%[[VALUE_y_2]]);
// IR-C17-NEXT:     }
// IR-C17-NEXT: }
// SLATE-FILECHECK-END IR-C17
