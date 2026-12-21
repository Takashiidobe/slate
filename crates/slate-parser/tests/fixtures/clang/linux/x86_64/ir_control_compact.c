// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
#include "ir_control_switch.c"
#include "ir_control_indirect.c"
#include "ir_control_loops.c"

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
// IR-NEXT:     fn %[[VALUE_switches:[0-9]+]] @switches(%[[VALUE_x:[0-9]+]] x: i16) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         while %[[VALUE0:[0-9]+]] ne<i16>(read<i16>(%[[VALUE_x]]), const<i16>(0))
// IR-NEXT:             {
// IR-NEXT:                 switch %[[VALUE1:[0-9]+]] widen<i32>(read<i16>(%[[VALUE_x]]))
// IR-NEXT:                     {
// IR-NEXT:                         case %[[VALUE1]] const<i32>(0):
// IR-NEXT:                             case %[[VALUE1]] const<i32>(1):
// IR-NEXT:                                 update<i16, result=new>(%[[VALUE_x]], truncate<i16>(add<i32>(widen<i32>(old<i16>), const<i32>(1))));
// IR-NEXT:                         case %[[VALUE1]] const<i32>(2) ... const<i32>(4):
// IR-NEXT:                             continue %[[VALUE0]];
// IR-NEXT:                         default %[[VALUE1]]:
// IR-NEXT:                             break %[[VALUE1]];
// IR-NEXT:                     }
// IR-NEXT:                 break %[[VALUE0]];
// IR-NEXT:             }
// IR-NEXT:         switch %[[VALUE2:[0-9]+]] widen<i32>(read<i16>(%[[VALUE_x]]))
// IR-NEXT:             {
// IR-NEXT:                 case %[[VALUE2]] const<i32>(2):
// IR-NEXT:                     do %[[VALUE3:[0-9]+]]
// IR-NEXT:                         {
// IR-NEXT:                             update<i16, result=new>(%[[VALUE_x]], truncate<i16>(sub<i32>(widen<i32>(old<i16>), const<i32>(1))));
// IR-NEXT:                             case %[[VALUE2]] const<i32>(5):
// IR-NEXT:                                 update<i16, result=new>(%[[VALUE_x]], truncate<i16>(sub<i32>(widen<i32>(old<i16>), const<i32>(1))));
// IR-NEXT:                         }
// IR-NEXT:                     while ne<i16>(read<i16>(%[[VALUE_x]]), const<i16>(0));
// IR-NEXT:                 default %[[VALUE2]]:
// IR-NEXT:                     switch %[[VALUE4:[0-9]+]] widen<i32>(read<i16>(%[[VALUE_x]]))
// IR-NEXT:                         {
// IR-NEXT:                             case %[[VALUE4]] const<i32>(2):
// IR-NEXT:                                 break %[[VALUE4]];
// IR-NEXT:                             default %[[VALUE4]]:
// IR-NEXT:                                 break %[[VALUE4]];
// IR-NEXT:                         }
// IR-NEXT:             }
// IR-NEXT:         return widen<i32>(read<i16>(%[[VALUE_x]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_indirect:[0-9]+]] @indirect(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_target:[0-9]+]] target: ptr<void> [storage=automatic] = conditional<ptr<void>>(ne<i32>(read<i32>(%[[VALUE_x_2]]), const<i32>(0)), label_addr<ptr<void>>(%[[VALUE_yes:[0-9]+]]), label_addr<ptr<void>>(%[[VALUE_no:[0-9]+]]));
// IR-NEXT:         goto *read<ptr<void>>(%[[VALUE_target]]);
// IR-NEXT:         label %[[VALUE_yes]] yes:
// IR-NEXT:             return const<i32>(1);
// IR-NEXT:         label %[[VALUE_no]] no:
// IR-NEXT:             return const<i32>(0);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_direct_address:[0-9]+]] @direct_address() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         goto *label_addr<ptr<void>>(%[[VALUE_done:[0-9]+]]);
// IR-NEXT:         label %[[VALUE_done]] done:
// IR-NEXT:             return;
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_loops:[0-9]+]] @loops(%[[VALUE_x_3:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(0))
// IR-NEXT:             update<i32, result=new>(%[[VALUE_x_3]], sub<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:         else
// IR-NEXT:             {
// IR-NEXT:                 update<i32, result=new>(%[[VALUE_x_3]], add<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:             }
// IR-NEXT:         while %[[VALUE5:[0-9]+]] ne<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(0))
// IR-NEXT:             {
// IR-NEXT:                 if eq<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(2))
// IR-NEXT:                     break %[[VALUE5]];
// IR-NEXT:                 update<i32, result=new>(%[[VALUE_x_3]], sub<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:                 continue %[[VALUE5]];
// IR-NEXT:             }
// IR-NEXT:         do %[[VALUE6:[0-9]+]]
// IR-NEXT:             update<i32, result=new>(%[[VALUE_x_3]], add<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:         while lt<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(3));
// IR-NEXT:         for %[[VALUE7:[0-9]+]]
// IR-NEXT:             init:
// IR-NEXT:                 let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:                 let %[[VALUE_j:[0-9]+]] j: i32 [storage=automatic] = const<i32>(2);
// IR-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), read<i32>(%[[VALUE_j]]))
// IR-NEXT:             increment: {
// IR-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:                 yield void;
// IR-NEXT:             }
// IR-NEXT:             body:
// IR-NEXT:                 {
// IR-NEXT:                     if ne<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(0))
// IR-NEXT:                         continue %[[VALUE7]];
// IR-NEXT:                     break %[[VALUE7]];
// IR-NEXT:                 }
// IR-NEXT:         for %[[VALUE8:[0-9]+]]
// IR-NEXT:             init:
// IR-NEXT:             condition: omitted
// IR-NEXT:             increment: omitted
// IR-NEXT:             body:
// IR-NEXT:                 ;
// IR-NEXT:         return conditional<i32>(ne<i32>(read<i32>(%[[VALUE_x_3]]), const<i32>(0)), read<i32>(%[[VALUE_x_3]]), const<i32>(1));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
