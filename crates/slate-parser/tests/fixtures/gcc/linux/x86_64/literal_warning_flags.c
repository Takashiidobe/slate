int c = '\x400';
int d = u'ab';

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-WARNING DEFAULT
// SLATE-FILECHECK-DEFINES NO-ESCAPE
// SLATE-FILECHECK-WARNING NO-ESCAPE
// SLATE-FILECHECK-PREFIX-ARGS NO-ESCAPE -Wno-escape-out-of-range
// SLATE-FILECHECK-DEFINES NO-PREFIXED
// SLATE-FILECHECK-WARNING NO-PREFIXED
// SLATE-FILECHECK-PREFIX-ARGS NO-PREFIXED -Wno-prefixed-character-constant
// SLATE-FILECHECK-DEFINES ERROR-ESCAPE
// SLATE-FILECHECK-ERROR ERROR-ESCAPE
// SLATE-FILECHECK-PREFIX-ARGS ERROR-ESCAPE -Werror=escape-out-of-range

// SLATE-FILECHECK-BEGIN ERROR-ESCAPE
// ERROR-ESCAPE: Error:   × semantic analysis failed
// ERROR-ESCAPE: Error: -Wescape-out-of-range
// ERROR-ESCAPE:   × hex escape sequence out of range
// ERROR-ESCAPE:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:1:9]
// ERROR-ESCAPE:  1 │ int c = '\x400';
// ERROR-ESCAPE:    ·         ───────
// ERROR-ESCAPE:  2 │ int d = u'ab';
// ERROR-ESCAPE:    ╰────
// ERROR-ESCAPE:   ⚠ multi-character literal cannot have an encoding prefix
// ERROR-ESCAPE:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:2:9]
// ERROR-ESCAPE:  1 │ int c = '\x400';
// ERROR-ESCAPE:  2 │ int d = u'ab';
// ERROR-ESCAPE:    ·         ─────
// ERROR-ESCAPE:  3 │
// ERROR-ESCAPE:    ╰────
// SLATE-FILECHECK-END ERROR-ESCAPE
// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: -Wescape-out-of-range
// DEFAULT:   ⚠ hex escape sequence out of range
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:1:9]
// DEFAULT:  1 │ int c = '\x400';
// DEFAULT:    ·         ───────
// DEFAULT:  2 │ int d = u'ab';
// DEFAULT:    ╰────
// DEFAULT: -Wprefixed-character-constant
// DEFAULT:   ⚠ multi-character literal cannot have an encoding prefix
// DEFAULT:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:2:9]
// DEFAULT:  1 │ int c = '\x400';
// DEFAULT:  2 │ int d = u'ab';
// DEFAULT:    ·         ─────
// DEFAULT:  3 │
// DEFAULT:    ╰────
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN NO-ESCAPE
// NO-ESCAPE: -Wprefixed-character-constant
// NO-ESCAPE:   ⚠ multi-character literal cannot have an encoding prefix
// NO-ESCAPE:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:2:9]
// NO-ESCAPE:  1 │ int c = '\x400';
// NO-ESCAPE:  2 │ int d = u'ab';
// NO-ESCAPE:    ·         ─────
// NO-ESCAPE:  3 │
// NO-ESCAPE:    ╰────
// SLATE-FILECHECK-END NO-ESCAPE
// SLATE-FILECHECK-BEGIN NO-PREFIXED
// NO-PREFIXED: -Wescape-out-of-range
// NO-PREFIXED:   ⚠ hex escape sequence out of range
// NO-PREFIXED:    ╭─[tests/fixtures/gcc/linux/x86_64/literal_warning_flags.c:1:9]
// NO-PREFIXED:  1 │ int c = '\x400';
// NO-PREFIXED:    ·         ───────
// NO-PREFIXED:  2 │ int d = u'ab';
// NO-PREFIXED:    ╰────
// SLATE-FILECHECK-END NO-PREFIXED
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
// IR-DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: i32 [storage=static] = const<i32>(0) [linkage=external];
// IR-DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: i32 [storage=static] = reinterpret<i32, reason=assign, fits=unknown>(widen<u32, reason=assign>(const<u16>(98))) [linkage=external];
// IR-DEFAULT-NEXT: }
// SLATE-FILECHECK-END IR-DEFAULT
// SLATE-FILECHECK-BEGIN IR-NO-ESCAPE
// IR-NO-ESCAPE: module {
// IR-NO-ESCAPE-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NO-ESCAPE-NEXT:         endian = little;
// IR-NO-ESCAPE-NEXT:         pointer [size=8, align=8];
// IR-NO-ESCAPE-NEXT:         stack_alignment = 16;
// IR-NO-ESCAPE-NEXT:         long_double = f80;
// IR-NO-ESCAPE-NEXT:         storage bool [size=1, align=1];
// IR-NO-ESCAPE-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NO-ESCAPE-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NO-ESCAPE-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NO-ESCAPE-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NO-ESCAPE-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NO-ESCAPE-NEXT:         storage bf16 [size=2, align=2];
// IR-NO-ESCAPE-NEXT:         storage f16 [size=2, align=2];
// IR-NO-ESCAPE-NEXT:         storage f32 [size=4, align=4];
// IR-NO-ESCAPE-NEXT:         storage f64 [size=8, align=8];
// IR-NO-ESCAPE-NEXT:         storage f80 [size=16, align=16];
// IR-NO-ESCAPE-NEXT:         storage f128 [size=16, align=16];
// IR-NO-ESCAPE-NEXT:         storage d32 [size=4, align=4];
// IR-NO-ESCAPE-NEXT:         storage d64 [size=8, align=8];
// IR-NO-ESCAPE-NEXT:         storage d128 [size=16, align=16];
// IR-NO-ESCAPE-NEXT:     }
// IR-NO-ESCAPE-NEXT:     atomic_layout = unchanged;
// IR-NO-ESCAPE-NEXT:     alloca [padding=8, align=16];
// IR-NO-ESCAPE-NEXT:     global %[[VALUE_c:[0-9]+]] c: i32 [storage=static] = const<i32>(0) [linkage=external];
// IR-NO-ESCAPE-NEXT:     global %[[VALUE_d:[0-9]+]] d: i32 [storage=static] = reinterpret<i32, reason=assign, fits=unknown>(widen<u32, reason=assign>(const<u16>(98))) [linkage=external];
// IR-NO-ESCAPE-NEXT: }
// SLATE-FILECHECK-END IR-NO-ESCAPE
// SLATE-FILECHECK-BEGIN IR-NO-PREFIXED
// IR-NO-PREFIXED: module {
// IR-NO-PREFIXED-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NO-PREFIXED-NEXT:         endian = little;
// IR-NO-PREFIXED-NEXT:         pointer [size=8, align=8];
// IR-NO-PREFIXED-NEXT:         stack_alignment = 16;
// IR-NO-PREFIXED-NEXT:         long_double = f80;
// IR-NO-PREFIXED-NEXT:         storage bool [size=1, align=1];
// IR-NO-PREFIXED-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NO-PREFIXED-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NO-PREFIXED-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NO-PREFIXED-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NO-PREFIXED-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NO-PREFIXED-NEXT:         storage bf16 [size=2, align=2];
// IR-NO-PREFIXED-NEXT:         storage f16 [size=2, align=2];
// IR-NO-PREFIXED-NEXT:         storage f32 [size=4, align=4];
// IR-NO-PREFIXED-NEXT:         storage f64 [size=8, align=8];
// IR-NO-PREFIXED-NEXT:         storage f80 [size=16, align=16];
// IR-NO-PREFIXED-NEXT:         storage f128 [size=16, align=16];
// IR-NO-PREFIXED-NEXT:         storage d32 [size=4, align=4];
// IR-NO-PREFIXED-NEXT:         storage d64 [size=8, align=8];
// IR-NO-PREFIXED-NEXT:         storage d128 [size=16, align=16];
// IR-NO-PREFIXED-NEXT:     }
// IR-NO-PREFIXED-NEXT:     atomic_layout = unchanged;
// IR-NO-PREFIXED-NEXT:     alloca [padding=8, align=16];
// IR-NO-PREFIXED-NEXT:     global %[[VALUE_c:[0-9]+]] c: i32 [storage=static] = const<i32>(0) [linkage=external];
// IR-NO-PREFIXED-NEXT:     global %[[VALUE_d:[0-9]+]] d: i32 [storage=static] = reinterpret<i32, reason=assign, fits=unknown>(widen<u32, reason=assign>(const<u16>(98))) [linkage=external];
// IR-NO-PREFIXED-NEXT: }
// SLATE-FILECHECK-END IR-NO-PREFIXED
