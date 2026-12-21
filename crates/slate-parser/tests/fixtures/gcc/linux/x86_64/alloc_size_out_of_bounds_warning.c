void *ok(int n, int k) __attribute__((alloc_size(1, 2)));
void *one(int n) __attribute__((alloc_size(3)));
void *second(int n, int k) __attribute__((alloc_size(1, 3)));
void *zero(int n) __attribute__((alloc_size(0)));
void *first_of_two(int n) __attribute__((alloc_size(2, 3)));
void *variadic(int n, ...) __attribute__((alloc_size(2)));
void *unprototyped() __attribute__((alloc_size(1)));

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-WARNING DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument value '3' exceeds the number of function
// DEFAULT:   │ parameters 1
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:2:44]
// DEFAULT:  1 │ void *ok(int n, int k) __attribute__((alloc_size(1, 2)));
// DEFAULT:  2 │ void *one(int n) __attribute__((alloc_size(3)));
// DEFAULT:    ·                                            ─
// DEFAULT:  3 │ void *second(int n, int k) __attribute__((alloc_size(1, 3)));
// DEFAULT:    ╰────
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument 2 value '3' exceeds the number of function
// DEFAULT:   │ parameters 2
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:3:57]
// DEFAULT:  2 │ void *one(int n) __attribute__((alloc_size(3)));
// DEFAULT:  3 │ void *second(int n, int k) __attribute__((alloc_size(1, 3)));
// DEFAULT:    ·                                                         ─
// DEFAULT:  4 │ void *zero(int n) __attribute__((alloc_size(0)));
// DEFAULT:    ╰────
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument value '0' does not refer to a function
// DEFAULT:   │ parameter
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:4:45]
// DEFAULT:  3 │ void *second(int n, int k) __attribute__((alloc_size(1, 3)));
// DEFAULT:  4 │ void *zero(int n) __attribute__((alloc_size(0)));
// DEFAULT:    ·                                             ─
// DEFAULT:  5 │ void *first_of_two(int n) __attribute__((alloc_size(2, 3)));
// DEFAULT:    ╰────
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument 1 value '2' exceeds the number of function
// DEFAULT:   │ parameters 1
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:5:53]
// DEFAULT:  4 │ void *zero(int n) __attribute__((alloc_size(0)));
// DEFAULT:  5 │ void *first_of_two(int n) __attribute__((alloc_size(2, 3)));
// DEFAULT:    ·                                                     ─
// DEFAULT:  6 │ void *variadic(int n, ...) __attribute__((alloc_size(2)));
// DEFAULT:    ╰────
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument value '2' exceeds the number of function
// DEFAULT:   │ parameters 1
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:6:54]
// DEFAULT:  5 │ void *first_of_two(int n) __attribute__((alloc_size(2, 3)));
// DEFAULT:  6 │ void *variadic(int n, ...) __attribute__((alloc_size(2)));
// DEFAULT:    ·                                                      ─
// DEFAULT:  7 │ void *unprototyped() __attribute__((alloc_size(1)));
// DEFAULT:    ╰────
// DEFAULT: -Wignored-attributes
// DEFAULT:   ⚠ 'alloc_size' attribute argument value '1' exceeds the number of function
// DEFAULT:   │ parameters 0
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/alloc_size_out_of_bounds_warning.c:7:48]
// DEFAULT:  6 │ void *variadic(int n, ...) __attribute__((alloc_size(2)));
// DEFAULT:  7 │ void *unprototyped() __attribute__((alloc_size(1)));
// DEFAULT:    ·                                                ─
// DEFAULT:  8 │
// DEFAULT:    ╰────
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN IR-DEFAULT
// IR-DEFAULT: module {
// IR-DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-DEFAULT-NEXT:         endian = little;
// IR-DEFAULT-NEXT:         pointer [size=8, align=8];
// IR-DEFAULT-NEXT:         stack_alignment = 16;
// IR-DEFAULT-NEXT:         long_double = f80;
// IR-DEFAULT-NEXT:         storage bool [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage f64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage f80 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage f128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage d32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage d64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage d128 [size=16, align=16];
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT:     atomic_layout = unchanged;
// IR-DEFAULT-NEXT:     alloca [padding=8, align=16];
// IR-DEFAULT-NEXT:     fn %[[VALUE_ok:[0-9]+]] @ok(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_k:[0-9]+]] k: i32) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_one:[0-9]+]] @one(%[[VALUE_n_2:[0-9]+]] n: i32) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_second:[0-9]+]] @second(%[[VALUE_n_3:[0-9]+]] n: i32, %[[VALUE_k_2:[0-9]+]] k: i32) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_zero:[0-9]+]] @zero(%[[VALUE_n_4:[0-9]+]] n: i32) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_first_of_two:[0-9]+]] @first_of_two(%[[VALUE_n_5:[0-9]+]] n: i32) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_variadic:[0-9]+]] @variadic(%[[VALUE_n_6:[0-9]+]] n: i32, ...) -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_unprototyped:[0-9]+]] @unprototyped() -> ptr<void> [linkage=external];
// IR-DEFAULT-NEXT: }
// SLATE-FILECHECK-END IR-DEFAULT
