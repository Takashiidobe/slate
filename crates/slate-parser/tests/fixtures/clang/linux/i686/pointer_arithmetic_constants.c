// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu11

enum origin { START = 16 };
_Static_assert((unsigned long)(2 + (int *)START) == 24, "index first");
_Static_assert((unsigned long)((short *)16 - 3) == 10, "scaled offset");
_Static_assert(((int *)0 - (int *)8) == -2, "negative difference");
_Static_assert(!(_Bool)(char *)0, "null to bool");
_Static_assert((unsigned long)((int *)0xfffffffcU + 1) == 0, "pointer width");

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "i686-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=4];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=4];
// IR-NEXT:         storage f80 [size=12, align=4];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_origin:[0-9]+]] origin = enum : u32 {
// IR-NEXT:         %[[VALUE_START:[0-9]+]] START = const<i32>(16);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
