typedef const int CI;
enum E : const int;
enum E : const int { A };
enum F : volatile unsigned char { B };
enum G : const volatile long { C };
enum H : CI { D };
enum I : int { X };
enum E e = A;

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu23
// SLATE-FILECHECK-WARNING DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: -Wunderlying-cv-qualifier-ignored
// DEFAULT:   ⚠ 'const' qualifier in enumeration underlying type ignored
// DEFAULT:    ╭─[tests/fixtures/clang/linux/x86_64/enum_underlying_cv_qualifier.c:2:6]
// DEFAULT:  1 │ typedef const int CI;
// DEFAULT:  2 │ enum E : const int;
// DEFAULT:    ·      ─
// DEFAULT:  3 │ enum E : const int { A };
// DEFAULT:    ╰────
// DEFAULT: -Wunderlying-cv-qualifier-ignored
// DEFAULT:   ⚠ 'const' qualifier in enumeration underlying type ignored
// DEFAULT:    ╭─[tests/fixtures/clang/linux/x86_64/enum_underlying_cv_qualifier.c:3:1]
// DEFAULT:  2 │ enum E : const int;
// DEFAULT:  3 │ enum E : const int { A };
// DEFAULT:    · ────────────────────────
// DEFAULT:  4 │ enum F : volatile unsigned char { B };
// DEFAULT:    ╰────
// DEFAULT: -Wunderlying-cv-qualifier-ignored
// DEFAULT:   ⚠ 'volatile' qualifier in enumeration underlying type ignored
// DEFAULT:    ╭─[tests/fixtures/clang/linux/x86_64/enum_underlying_cv_qualifier.c:4:1]
// DEFAULT:  3 │ enum E : const int { A };
// DEFAULT:  4 │ enum F : volatile unsigned char { B };
// DEFAULT:    · ─────────────────────────────────────
// DEFAULT:  5 │ enum G : const volatile long { C };
// DEFAULT:    ╰────
// DEFAULT: -Wunderlying-cv-qualifier-ignored
// DEFAULT:   ⚠ 'const' and 'volatile' qualifiers in enumeration underlying type ignored
// DEFAULT:    ╭─[tests/fixtures/clang/linux/x86_64/enum_underlying_cv_qualifier.c:5:1]
// DEFAULT:  4 │ enum F : volatile unsigned char { B };
// DEFAULT:  5 │ enum G : const volatile long { C };
// DEFAULT:    · ──────────────────────────────────
// DEFAULT:  6 │ enum H : CI { D };
// DEFAULT:    ╰────
// DEFAULT: -Wunderlying-cv-qualifier-ignored
// DEFAULT:   ⚠ 'const' qualifier in enumeration underlying type ignored
// DEFAULT:    ╭─[tests/fixtures/clang/linux/x86_64/enum_underlying_cv_qualifier.c:6:1]
// DEFAULT:  5 │ enum G : const volatile long { C };
// DEFAULT:  6 │ enum H : CI { D };
// DEFAULT:    · ─────────────────
// DEFAULT:  7 │ enum I : int { X };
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
// IR-DEFAULT-NEXT:     atomic_layout = promote;
// IR-DEFAULT-NEXT:     type @type[[TYPE_CI:[0-9]+]] CI = i32;
// IR-DEFAULT-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : i32 {
// IR-DEFAULT-NEXT:         %[[VALUE_A:[0-9]+]] A = const<@type[[TYPE_E]]>(0);
// IR-DEFAULT-NEXT:     } [size=4, align=4];
// IR-DEFAULT-NEXT:     type @type[[TYPE_F:[0-9]+]] F = enum : u8 {
// IR-DEFAULT-NEXT:         %[[VALUE_B:[0-9]+]] B = const<@type[[TYPE_F]]>(0);
// IR-DEFAULT-NEXT:     } [size=1, align=1];
// IR-DEFAULT-NEXT:     type @type[[TYPE_G:[0-9]+]] G = enum : i64 {
// IR-DEFAULT-NEXT:         %[[VALUE_C:[0-9]+]] C = const<@type[[TYPE_G]]>(0);
// IR-DEFAULT-NEXT:     } [size=8, align=8];
// IR-DEFAULT-NEXT:     type @type[[TYPE_H:[0-9]+]] H = enum : i32 {
// IR-DEFAULT-NEXT:         %[[VALUE_D:[0-9]+]] D = const<@type[[TYPE_H]]>(0);
// IR-DEFAULT-NEXT:     } [size=4, align=4];
// IR-DEFAULT-NEXT:     type @type[[TYPE_I:[0-9]+]] I = enum : i32 {
// IR-DEFAULT-NEXT:         %[[VALUE_X:[0-9]+]] X = const<@type[[TYPE_I]]>(0);
// IR-DEFAULT-NEXT:     } [size=4, align=4];
// IR-DEFAULT-NEXT:     global %[[VALUE_e:[0-9]+]] e: @type[[TYPE_E]] [storage=static] = const<@type[[TYPE_E]]>(0) [linkage=external];
// IR-DEFAULT-NEXT: }
// SLATE-FILECHECK-END IR-DEFAULT
