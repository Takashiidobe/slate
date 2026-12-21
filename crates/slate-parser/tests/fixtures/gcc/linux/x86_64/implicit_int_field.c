// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu89
// SLATE-FILECHECK-ARGS --compact-ir

struct implicit {
  int plain : 1;
  const qualified : 3;
  __attribute__((unused)) attributed : 2;
  volatile whole;
};
struct implicit x;
int read_qualified(void) { return x.qualified + x.attributed + x.whole; }

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE_implicit:[0-9]+]] implicit = struct {
// DEFAULT-NEXT:         field0 plain: i32 : 1;
// DEFAULT-NEXT:         field1 qualified: const i32 : 3;
// DEFAULT-NEXT:         field2 attributed: i32 : 2;
// DEFAULT-NEXT:         field3 whole: volatile i32;
// DEFAULT-NEXT:     } [size=8, align=4, offsets=[0, 0, 0, 4], bit_offsets=[Some(0), Some(1), Some(4), None], bit_units=[(0, 1)], field_units=[Some(0), Some(0), Some(0), None]];
// DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: @type[[TYPE_implicit]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_read_qualified:[0-9]+]] @read_qualified() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return add<i32>(add<i32>(read<i32>(bitfield1<unit=0, bytes=0..1, bits=1..4>(%[[VALUE_x]])), read<i32>(bitfield2<unit=0, bytes=0..1, bits=4..6>(%[[VALUE_x]]))), read<i32, volatile>(field3(%[[VALUE_x]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
