// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu11

struct record {
    char tag;
    struct { int rows[2][3]; };
};
enum {
    nested = (unsigned long)&((struct record *)16)->rows[1][2],
    reversed = (unsigned long)&2[((struct record *)16)->rows[1]],
    direct = (unsigned long)&2[(int *)16],
};
_Static_assert(nested == 40 && reversed == nested && direct == 24, "");

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_record:[0-9]+]] record = struct {
// IR-NEXT:         field0 tag: i8;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE0:[0-9]+]];
// IR-NEXT:     } [size=28, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE0]] = struct {
// IR-NEXT:         field0 rows: array<array<i32, 3>, 2>;
// IR-NEXT:     } [size=24, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE1:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_nested:[0-9]+]] nested = const<i32>(40);
// IR-NEXT:         %[[VALUE_reversed:[0-9]+]] reversed = const<i32>(40);
// IR-NEXT:         %[[VALUE_direct:[0-9]+]] direct = const<i32>(24);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
