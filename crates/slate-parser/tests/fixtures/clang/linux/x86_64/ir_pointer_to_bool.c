// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

int n;
static _Bool from_address = &n;
_Bool cast_address = (_Bool)&n;
_Bool from_null_pointer = (int *)0;
struct { _Bool b; } member = { &n };

void take(_Bool);

_Bool convert(int *p) {
  _Bool b = p;
  b = p;
  take(p);
  return p && b;
}

_Bool returned(int *p) { return p; }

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
// IR-NEXT:         field0 b: bool;
// IR-NEXT:     } [size=1, align=1, offsets=[0]];
// IR-NEXT:     global %[[VALUE_n:[0-9]+]] n: i32 [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_from_address:[0-9]+]] from_address: bool [storage=static] = ne<ptr<i32>>(addr_of<ptr<i32>>(%[[VALUE_n]]), null<ptr<i32>>) [linkage=internal];
// IR-NEXT:     global %[[VALUE_cast_address:[0-9]+]] cast_address: bool [storage=static] = ne<ptr<i32>>(addr_of<ptr<i32>>(%[[VALUE_n]]), null<ptr<i32>>) [linkage=external];
// IR-NEXT:     global %[[VALUE_from_null_pointer:[0-9]+]] from_null_pointer: bool [storage=static] = ne<ptr<i32>>(null<ptr<i32>>, null<ptr<i32>>) [linkage=external];
// IR-NEXT:     global %[[VALUE_member:[0-9]+]] member: @type[[TYPE0]] [storage=static] = aggregate<@type[[TYPE0]], zero_fill=false>(field0 = ne<ptr<i32>>(addr_of<ptr<i32>>(%[[VALUE_n]]), null<ptr<i32>>)) [linkage=external];
// IR-NEXT:     fn %[[VALUE_take:[0-9]+]] @take(%[[VALUE0:[0-9]+]] <unnamed>: bool) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_convert:[0-9]+]] @convert(%[[VALUE_p:[0-9]+]] p: ptr<i32>) -> bool [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_b:[0-9]+]] b: bool [storage=automatic] = ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p]]), null<ptr<i32>>);
// IR-NEXT:         write<bool>(%[[VALUE_b]], ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p]]), null<ptr<i32>>));
// IR-NEXT:         call<void>(%[[VALUE_take]], ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p]]), null<ptr<i32>>));
// IR-NEXT:         return logical_and<bool>(ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p]]), null<ptr<i32>>), read<bool>(%[[VALUE_b]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_returned:[0-9]+]] @returned(%[[VALUE_p_2:[0-9]+]] p: ptr<i32>) -> bool [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p_2]]), null<ptr<i32>>);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
