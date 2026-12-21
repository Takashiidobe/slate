// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir
int f(void);

struct pair {
  int left;
  int right : 4;
};

void discarded(int x) {
  (int){f()} += 1;
  (char){x}++;
  (struct pair){f(), 1}.right += 2;
}

int result(void) { return (int){f()}++; }

int assigned(void) { return (int){f()} = 3; }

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
// IR-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = struct {
// IR-NEXT:         field0 left: i32;
// IR-NEXT:         field1 right: i32 : 4;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4], bit_offsets=[None, Some(32)], bit_units=[(4, 1)], field_units=[None, Some(0)]];
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_discarded:[0-9]+]] @discarded(%[[VALUE_x:[0-9]+]] x: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: ptr<i32> [synthetic] = addr_of<ptr<i32>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = call<i32, signature=fn() -> i32>(%[[VALUE_f]]));
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE0]])), add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: ptr<i8> [synthetic] = addr_of<ptr<i8>>(compound_literal %[[VALUE3:[0-9]+]] [storage=automatic] = truncate<i8, reason=assign, fits=unknown>(read<i32>(%[[VALUE_x]])));
// IR-NEXT:         update<i8, result=new>(deref(read<ptr<i8>>(%[[VALUE2]])), truncate<i8, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i8>), const<i32>(1))));
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: ptr<@type[[TYPE_pair]]> [synthetic] = addr_of<ptr<@type[[TYPE_pair]]>>(compound_literal %[[VALUE5:[0-9]+]] [storage=automatic] = aggregate<@type[[TYPE_pair]], zero_fill=false>(field0 = call<i32, signature=fn() -> i32>(%[[VALUE_f]]), field1 = const<i32>(1)));
// IR-NEXT:         update<i32, result=new>(bitfield1<unit=0, bytes=4..5, bits=0..4>(deref(read<ptr<@type[[TYPE_pair]]>>(%[[VALUE4]]))), add<i32, overflow=ub>(old<i32>, const<i32>(2)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_result:[0-9]+]] @result() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: ptr<i32> [synthetic] = addr_of<ptr<i32>>(compound_literal %[[VALUE7:[0-9]+]] [storage=automatic] = call<i32, signature=fn() -> i32>(%[[VALUE_f]]));
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE6]])));
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE8]]), const<i32>(1));
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE6]])), read<i32>(%[[VALUE9]]));
// IR-NEXT:         return read<i32>(%[[VALUE8]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_assigned:[0-9]+]] @assigned() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         write<i32>(compound_literal %[[VALUE10:[0-9]+]] [storage=automatic] = call<i32, signature=fn() -> i32>(%[[VALUE_f]]), const<i32>(3));
// IR-NEXT:         return const<i32>(3);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
