// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir

int jump(int x) {
    goto done;
    done: return x;
}
void local_labels(void) {
    { __label__ done; goto done; done: ; }
    { __label__ done; goto done; done: {} }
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
// IR-NEXT:     fn %[[VALUE_jump:[0-9]+]] @jump(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         goto %[[VALUE_done:[0-9]+]];
// IR-NEXT:         label %[[VALUE_done]] done:
// IR-NEXT:             return read<i32>(%[[VALUE_x]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_local_labels:[0-9]+]] @local_labels() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         {
// IR-NEXT:             goto %[[VALUE_done_2:[0-9]+]];
// IR-NEXT:             label %[[VALUE_done_2]] done:
// IR-NEXT:                 ;
// IR-NEXT:         }
// IR-NEXT:         {
// IR-NEXT:             goto %[[VALUE_done_3:[0-9]+]];
// IR-NEXT:             label %[[VALUE_done_3]] done:
// IR-NEXT:                 {
// IR-NEXT:                 }
// IR-NEXT:         }
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
