// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu17 -fno-asm
// SLATE-FILECHECK-DEFINES IR

#if __is_identifier(asm) && __is_identifier(typeof) && !__is_identifier(inline)
int identifiers;
#endif

int keywords(void) {
  int asm = 1;
  int typeof = 2;
  __asm__ volatile("" : : "r"(asm));
  __typeof__(typeof) copy = typeof;
  return asm + copy;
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
// IR-NEXT:     global %[[VALUE_identifiers:[0-9]+]] identifiers: i32 [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_keywords:[0-9]+]] @keywords() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_asm:[0-9]+]] asm: i32 [storage=automatic] = const<i32>(1);
// IR-NEXT:         let %[[VALUE_typeof:[0-9]+]] typeof: i32 [storage=automatic] = const<i32>(2);
// IR-NEXT:         asm volatile "" [dialect=att] [options=nostack] {
// IR-NEXT:             in 0 "r" [reg] width 32 read<i32>(%[[VALUE_asm]]);
// IR-NEXT:         }
// IR-NEXT:         let %[[VALUE_copy:[0-9]+]] copy: i32 [storage=automatic] = reinterpret<i32>(read<i32>(%[[VALUE_typeof]])) [c="typeof(typeof)"] [c="typeof(typeof)"];
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_asm]]), reinterpret<i32>(read<i32>(%[[VALUE_copy]]) [c="typeof(typeof)"]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
