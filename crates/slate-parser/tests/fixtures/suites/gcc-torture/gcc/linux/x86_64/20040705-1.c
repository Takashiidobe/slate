/* { dg-require-effective-target int32plus } */

#define FIELDS1 long long l;
#include "20040629-1.c"

#if 0
// SLATE-FILECHECK-DEFINES DEFAULT
#endif

#if 0
#endif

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
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 l: i64;
// DEFAULT-NEXT:         field1 i: u32 : 6;
// DEFAULT-NEXT:         field2 j: u32 : 11;
// DEFAULT-NEXT:         field3 k: u32 : 15;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8, 8, 10], bit_offsets=[None, Some(64), Some(70), Some(81)], bit_units=[(8, 4)], field_units=[None, Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     type @type[[TYPE1:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 l: i64;
// DEFAULT-NEXT:         field1 i: u32 : 5;
// DEFAULT-NEXT:         field2 j: u32 : 1;
// DEFAULT-NEXT:         field3 k: u32 : 26;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8, 8, 8], bit_offsets=[None, Some(64), Some(69), Some(70)], bit_units=[(8, 4)], field_units=[None, Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     type @type[[TYPE2:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 l: i64;
// DEFAULT-NEXT:         field1 i: u32 : 16;
// DEFAULT-NEXT:         field2 j: u32 : 8;
// DEFAULT-NEXT:         field3 k: u32 : 8;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8, 10, 11], bit_offsets=[None, Some(64), Some(80), Some(88)], bit_units=[(8, 4)], field_units=[None, Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: @type[[TYPE0]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: @type[[TYPE1]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: @type[[TYPE2]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_ret1:[0-9]+]] @ret1() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret2:[0-9]+]] @ret2() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret3:[0-9]+]] @ret3() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret4:[0-9]+]] @ret4() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret5:[0-9]+]] @ret5() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret6:[0-9]+]] @ret6() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret7:[0-9]+]] @ret7() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret8:[0-9]+]] @ret8() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_ret9:[0-9]+]] @ret9() -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_1:[0-9]+]] @fn1_1(%[[VALUE_x:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_1:[0-9]+]] @fn2_1(%[[VALUE_x_2:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_2]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_1:[0-9]+]] @fn3_1(%[[VALUE_x_3:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_3]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_1:[0-9]+]] @fn4_1(%[[VALUE_x_4:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_4]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_1:[0-9]+]] @fn5_1(%[[VALUE_x_5:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_5]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_1:[0-9]+]] @fn6_1(%[[VALUE_x_6:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_6]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_1:[0-9]+]] @fn7_1(%[[VALUE_x_7:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_7]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_1:[0-9]+]] @fn8_1(%[[VALUE_x_8:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_8]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_1:[0-9]+]] @fn9_1(%[[VALUE_x_9:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_9]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_2:[0-9]+]] @fn1_2(%[[VALUE_x_10:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_2:[0-9]+]] @fn2_2(%[[VALUE_x_11:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_2:[0-9]+]] @fn3_2(%[[VALUE_x_12:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_2:[0-9]+]] @fn4_2(%[[VALUE_x_13:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_2:[0-9]+]] @fn5_2(%[[VALUE_x_14:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_2:[0-9]+]] @fn6_2(%[[VALUE_x_15:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_2:[0-9]+]] @fn7_2(%[[VALUE_x_16:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_2:[0-9]+]] @fn8_2(%[[VALUE_x_17:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_2:[0-9]+]] @fn9_2(%[[VALUE_x_18:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_3:[0-9]+]] @fn1_3(%[[VALUE_x_19:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_3:[0-9]+]] @fn2_3(%[[VALUE_x_20:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_3:[0-9]+]] @fn3_3(%[[VALUE_x_21:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_3:[0-9]+]] @fn4_3(%[[VALUE_x_22:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_3:[0-9]+]] @fn5_3(%[[VALUE_x_23:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_3:[0-9]+]] @fn6_3(%[[VALUE_x_24:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_3:[0-9]+]] @fn7_3(%[[VALUE_x_25:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_3:[0-9]+]] @fn8_3(%[[VALUE_x_26:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_3:[0-9]+]] @fn9_3(%[[VALUE_x_27:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_4:[0-9]+]] @fn1_4(%[[VALUE_x_28:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_28]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_4:[0-9]+]] @fn2_4(%[[VALUE_x_29:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_29]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_4:[0-9]+]] @fn3_4(%[[VALUE_x_30:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_30]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_4:[0-9]+]] @fn4_4(%[[VALUE_x_31:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_31]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_4:[0-9]+]] @fn5_4(%[[VALUE_x_32:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_32]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_4:[0-9]+]] @fn6_4(%[[VALUE_x_33:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_33]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_4:[0-9]+]] @fn7_4(%[[VALUE_x_34:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_34]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_4:[0-9]+]] @fn8_4(%[[VALUE_x_35:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_35]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_4:[0-9]+]] @fn9_4(%[[VALUE_x_36:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), sub<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_36]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_5:[0-9]+]] @fn1_5(%[[VALUE_x_37:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_5:[0-9]+]] @fn2_5(%[[VALUE_x_38:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_5:[0-9]+]] @fn3_5(%[[VALUE_x_39:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_5:[0-9]+]] @fn4_5(%[[VALUE_x_40:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_5:[0-9]+]] @fn5_5(%[[VALUE_x_41:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_5:[0-9]+]] @fn6_5(%[[VALUE_x_42:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_5:[0-9]+]] @fn7_5(%[[VALUE_x_43:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_5:[0-9]+]] @fn8_5(%[[VALUE_x_44:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_5:[0-9]+]] @fn9_5(%[[VALUE_x_45:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_6:[0-9]+]] @fn1_6(%[[VALUE_x_46:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_6:[0-9]+]] @fn2_6(%[[VALUE_x_47:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_6:[0-9]+]] @fn3_6(%[[VALUE_x_48:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_6:[0-9]+]] @fn4_6(%[[VALUE_x_49:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_6:[0-9]+]] @fn5_6(%[[VALUE_x_50:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_6:[0-9]+]] @fn6_6(%[[VALUE_x_51:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_6:[0-9]+]] @fn7_6(%[[VALUE_x_52:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_6:[0-9]+]] @fn8_6(%[[VALUE_x_53:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_6:[0-9]+]] @fn9_6(%[[VALUE_x_54:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_7:[0-9]+]] @fn1_7(%[[VALUE_x_55:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_55]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_7:[0-9]+]] @fn2_7(%[[VALUE_x_56:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_56]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_7:[0-9]+]] @fn3_7(%[[VALUE_x_57:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_57]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_7:[0-9]+]] @fn4_7(%[[VALUE_x_58:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_58]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_7:[0-9]+]] @fn5_7(%[[VALUE_x_59:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_59]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_7:[0-9]+]] @fn6_7(%[[VALUE_x_60:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_60]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_7:[0-9]+]] @fn7_7(%[[VALUE_x_61:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_61]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_7:[0-9]+]] @fn8_7(%[[VALUE_x_62:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_62]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_7:[0-9]+]] @fn9_7(%[[VALUE_x_63:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), and<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_63]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_8:[0-9]+]] @fn1_8(%[[VALUE_x_64:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_64]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_8:[0-9]+]] @fn2_8(%[[VALUE_x_65:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_65]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_8:[0-9]+]] @fn3_8(%[[VALUE_x_66:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_66]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_8:[0-9]+]] @fn4_8(%[[VALUE_x_67:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_67]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_8:[0-9]+]] @fn5_8(%[[VALUE_x_68:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_68]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_8:[0-9]+]] @fn6_8(%[[VALUE_x_69:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_69]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_8:[0-9]+]] @fn7_8(%[[VALUE_x_70:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_70]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_8:[0-9]+]] @fn8_8(%[[VALUE_x_71:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_71]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_8:[0-9]+]] @fn9_8(%[[VALUE_x_72:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), or<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_72]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_9:[0-9]+]] @fn1_9(%[[VALUE_x_73:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_73]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_9:[0-9]+]] @fn2_9(%[[VALUE_x_74:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_74]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_9:[0-9]+]] @fn3_9(%[[VALUE_x_75:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_75]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_9:[0-9]+]] @fn4_9(%[[VALUE_x_76:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_76]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_9:[0-9]+]] @fn5_9(%[[VALUE_x_77:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_77]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_9:[0-9]+]] @fn6_9(%[[VALUE_x_78:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_78]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_9:[0-9]+]] @fn7_9(%[[VALUE_x_79:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_79]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_9:[0-9]+]] @fn8_9(%[[VALUE_x_80:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_80]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_9:[0-9]+]] @fn9_9(%[[VALUE_x_81:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), xor<u32>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_81]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_a:[0-9]+]] @fn1_a(%[[VALUE_x_82:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_82]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_a:[0-9]+]] @fn2_a(%[[VALUE_x_83:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_83]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_a:[0-9]+]] @fn3_a(%[[VALUE_x_84:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_84]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_a:[0-9]+]] @fn4_a(%[[VALUE_x_85:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_85]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_a:[0-9]+]] @fn5_a(%[[VALUE_x_86:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_86]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_a:[0-9]+]] @fn6_a(%[[VALUE_x_87:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_87]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_a:[0-9]+]] @fn7_a(%[[VALUE_x_88:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_88]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_a:[0-9]+]] @fn8_a(%[[VALUE_x_89:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_89]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_a:[0-9]+]] @fn9_a(%[[VALUE_x_90:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), div<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_90]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_b:[0-9]+]] @fn1_b(%[[VALUE_x_91:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_91]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_b:[0-9]+]] @fn2_b(%[[VALUE_x_92:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_92]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_b:[0-9]+]] @fn3_b(%[[VALUE_x_93:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_93]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_b:[0-9]+]] @fn4_b(%[[VALUE_x_94:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_94]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_b:[0-9]+]] @fn5_b(%[[VALUE_x_95:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_95]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_b:[0-9]+]] @fn6_b(%[[VALUE_x_96:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_96]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_b:[0-9]+]] @fn7_b(%[[VALUE_x_97:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_97]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_b:[0-9]+]] @fn8_b(%[[VALUE_x_98:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_98]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_b:[0-9]+]] @fn9_b(%[[VALUE_x_99:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), rem<u32, by_zero=ub>(reinterpret<u32, reason=usual_arith, fits=unknown>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>)), read<u32>(%[[VALUE_x_99]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_c:[0-9]+]] @fn1_c(%[[VALUE_x_100:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_c:[0-9]+]] @fn2_c(%[[VALUE_x_101:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_c:[0-9]+]] @fn3_c(%[[VALUE_x_102:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_c:[0-9]+]] @fn4_c(%[[VALUE_x_103:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_c:[0-9]+]] @fn5_c(%[[VALUE_x_104:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_c:[0-9]+]] @fn6_c(%[[VALUE_x_105:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_c:[0-9]+]] @fn7_c(%[[VALUE_x_106:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_c:[0-9]+]] @fn8_c(%[[VALUE_x_107:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_c:[0-9]+]] @fn9_c(%[[VALUE_x_108:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(3))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_d:[0-9]+]] @fn1_d(%[[VALUE_x_109:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_d:[0-9]+]] @fn2_d(%[[VALUE_x_110:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_d:[0-9]+]] @fn3_d(%[[VALUE_x_111:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_d:[0-9]+]] @fn4_d(%[[VALUE_x_112:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_d:[0-9]+]] @fn5_d(%[[VALUE_x_113:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_d:[0-9]+]] @fn6_d(%[[VALUE_x_114:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_d:[0-9]+]] @fn7_d(%[[VALUE_x_115:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_d:[0-9]+]] @fn8_d(%[[VALUE_x_116:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_d:[0-9]+]] @fn9_d(%[[VALUE_x_117:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(sub<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(7))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_e:[0-9]+]] @fn1_e(%[[VALUE_x_118:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_e:[0-9]+]] @fn2_e(%[[VALUE_x_119:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_e:[0-9]+]] @fn3_e(%[[VALUE_x_120:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_e:[0-9]+]] @fn4_e(%[[VALUE_x_121:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_e:[0-9]+]] @fn5_e(%[[VALUE_x_122:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_e:[0-9]+]] @fn6_e(%[[VALUE_x_123:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_e:[0-9]+]] @fn7_e(%[[VALUE_x_124:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_e:[0-9]+]] @fn8_e(%[[VALUE_x_125:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_e:[0-9]+]] @fn9_e(%[[VALUE_x_126:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(and<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(21))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_f:[0-9]+]] @fn1_f(%[[VALUE_x_127:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_f:[0-9]+]] @fn2_f(%[[VALUE_x_128:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_f:[0-9]+]] @fn3_f(%[[VALUE_x_129:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_f:[0-9]+]] @fn4_f(%[[VALUE_x_130:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_f:[0-9]+]] @fn5_f(%[[VALUE_x_131:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_f:[0-9]+]] @fn6_f(%[[VALUE_x_132:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_f:[0-9]+]] @fn7_f(%[[VALUE_x_133:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_f:[0-9]+]] @fn8_f(%[[VALUE_x_134:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_f:[0-9]+]] @fn9_f(%[[VALUE_x_135:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(or<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_g:[0-9]+]] @fn1_g(%[[VALUE_x_136:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_g:[0-9]+]] @fn2_g(%[[VALUE_x_137:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_g:[0-9]+]] @fn3_g(%[[VALUE_x_138:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_g:[0-9]+]] @fn4_g(%[[VALUE_x_139:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_g:[0-9]+]] @fn5_g(%[[VALUE_x_140:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_g:[0-9]+]] @fn6_g(%[[VALUE_x_141:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_g:[0-9]+]] @fn7_g(%[[VALUE_x_142:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_g:[0-9]+]] @fn8_g(%[[VALUE_x_143:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_g:[0-9]+]] @fn9_g(%[[VALUE_x_144:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(xor<i32>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(37))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_h:[0-9]+]] @fn1_h(%[[VALUE_x_145:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_h:[0-9]+]] @fn2_h(%[[VALUE_x_146:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_h:[0-9]+]] @fn3_h(%[[VALUE_x_147:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_h:[0-9]+]] @fn4_h(%[[VALUE_x_148:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_h:[0-9]+]] @fn5_h(%[[VALUE_x_149:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_h:[0-9]+]] @fn6_h(%[[VALUE_x_150:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_h:[0-9]+]] @fn7_h(%[[VALUE_x_151:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_h:[0-9]+]] @fn8_h(%[[VALUE_x_152:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_h:[0-9]+]] @fn9_h(%[[VALUE_x_153:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(div<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(17))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn1_i:[0-9]+]] @fn1_i(%[[VALUE_x_154:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn2_i:[0-9]+]] @fn2_i(%[[VALUE_x_155:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn3_i:[0-9]+]] @fn3_i(%[[VALUE_x_156:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn4_i:[0-9]+]] @fn4_i(%[[VALUE_x_157:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn5_i:[0-9]+]] @fn5_i(%[[VALUE_x_158:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn6_i:[0-9]+]] @fn6_i(%[[VALUE_x_159:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn7_i:[0-9]+]] @fn7_i(%[[VALUE_x_160:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn8_i:[0-9]+]] @fn8_i(%[[VALUE_x_161:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_fn9_i:[0-9]+]] @fn9_i(%[[VALUE_x_162:[0-9]+]] x: u32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u32, result=new>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=unknown>(rem<i32, by_zero=ub, min_by_neg_one=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(19))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_1]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(51), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(636), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(31278), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(21), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(33554432), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(26812), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(156), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_2]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(187), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(51), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(636), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(31278), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(21), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(33554432), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(26812), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(156), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_3]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(187), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_4]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(51), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(636), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(31278), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(21), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(33554432), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(26812), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(156), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_5]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(187), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(51), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(636), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(31278), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(21), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(33554432), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(26812), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(156), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_6]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(187), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_7]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_8]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_9]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_a]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(636), const<i32>(251)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(31278), const<i32>(13279)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(21), const<i32>(24)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(1), const<i32>(1)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(33554432), const<i32>(264151)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(26812), const<i32>(713)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_b]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(187), const<i32>(199)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(51), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(636), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(31278), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(21), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(1), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(33554432), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(26812), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(156), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_c]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(add<i32, overflow=ub>(const<i32>(187), const<i32>(3)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(51), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(636), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(31278), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(21), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(1), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(33554432), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(26812), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(156), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_d]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(sub<i32, overflow=ub>(const<i32>(187), const<i32>(7)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(51), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(636), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(31278), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(21), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(1), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(33554432), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(26812), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(156), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_e]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(and<i32>(const<i32>(187), const<i32>(21)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(51), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(636), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(31278), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(21), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(1), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(33554432), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(26812), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(156), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_f]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(or<i32>(const<i32>(187), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(51), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(636), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(31278), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(21), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(1), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(33554432), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(26812), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(156), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_g]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(xor<i32>(const<i32>(187), const<i32>(37)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(51), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(636), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(31278), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(21), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(1), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(33554432), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(26812), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(156), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_h]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(div<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(187), const<i32>(17)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=17..32>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn1_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(3)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret1]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(51), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(6)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..6>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(51)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn2_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(251)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret2]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(636), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(11)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(636)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn3_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(13279)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret3]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(31278), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(15)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=6..17>(%[[VALUE_b]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(31278)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn4_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(24)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret4]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(21), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(5)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..5>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn5_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret5]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(1), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(1)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=5..6>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn6_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(264151)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret6]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(33554432), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(26)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=6..32>(%[[VALUE_c]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(33554432)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn7_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(713)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret7]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(26812), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(16)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield1<unit=0, bytes=8..12, bits=0..16>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(26812)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn8_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(17)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret8]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(156), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield2<unit=0, bytes=8..12, bits=16..24>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(156)));
// DEFAULT-NEXT:         call<void, signature=fn(u32) -> void>(%[[VALUE_fn9_i]], reinterpret<u32, reason=arg, fits=always>(const<i32>(199)));
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn() -> u32>(%[[VALUE_ret9]]), reinterpret<u32, reason=usual_arith, fits=unknown>(and<i32>(rem<i32, by_zero=ub, min_by_neg_one=ub>(const<i32>(187), const<i32>(19)), sub<i32, overflow=ub>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(8)), const<i32>(1)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<u32>(bitfield3<unit=0, bytes=8..12, bits=24..32>(%[[VALUE_d]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(187)));
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
