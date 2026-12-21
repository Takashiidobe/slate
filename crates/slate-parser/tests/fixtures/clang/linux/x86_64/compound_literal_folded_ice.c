// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -std=gnu17

enum { scalar = (int){3}, member = ((struct { int w; }){4}).w };

struct packed {
  unsigned width : (int){5};
  unsigned bits : ((struct { int w; }){6}).w;
};

int folded(int x) {
  switch (x) {
  case (int){7}:
    return scalar + member;
  }
  _Static_assert((int){1}, "folded");
  return sizeof(struct packed);
}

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
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// IR-NEXT:         field0 w: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE1:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_scalar:[0-9]+]] scalar = const<i32>(3);
// IR-NEXT:         %[[VALUE_member:[0-9]+]] member = const<i32>(4);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_packed:[0-9]+]] packed = struct {
// IR-NEXT:         field0 width: u32 : 5;
// IR-NEXT:         field1 bits: u32 : 6;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0], bit_offsets=[Some(0), Some(5)], bit_units=[(0, 2)], field_units=[Some(0), Some(0)]];
// IR-NEXT:     type @type[[TYPE2:[0-9]+]] = struct {
// IR-NEXT:         field0 w: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     fn %[[VALUE_folded:[0-9]+]] @folded(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         switch %[[VALUE0:[0-9]+]] read<i32>(%[[VALUE_x]])
// IR-NEXT:             {
// IR-NEXT:                 case %[[VALUE0]] const<i32>(7):
// IR-NEXT:                     return add<i32, overflow=ub>(const<i32>(3), const<i32>(4));
// IR-NEXT:             }
// IR-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=always>(size_of<u64, @type[[TYPE_packed]]>(4) [c="__size_t"]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
