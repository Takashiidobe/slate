int f(int x) { return x + 1; }

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES KEEP
// SLATE-FILECHECK-PREFIX-ARGS KEEP -fno-omit-frame-pointer
// SLATE-FILECHECK-DEFINES OMIT
// SLATE-FILECHECK-PREFIX-ARGS OMIT -fno-omit-frame-pointer -fomit-frame-pointer
// SLATE-FILECHECK-DEFINES UNSET

// SLATE-FILECHECK-BEGIN KEEP
// KEEP: module {
// KEEP-NEXT:     target "x86_64-unknown-linux-gnu" {
// KEEP-NEXT:         endian = little;
// KEEP-NEXT:         pointer [size=8, align=8];
// KEEP-NEXT:         stack_alignment = 16;
// KEEP-NEXT:         long_double = f80;
// KEEP-NEXT:         storage bool [size=1, align=1];
// KEEP-NEXT:         storage i8, u8 [size=1, align=1];
// KEEP-NEXT:         storage i16, u16 [size=2, align=2];
// KEEP-NEXT:         storage i32, u32 [size=4, align=4];
// KEEP-NEXT:         storage i64, u64 [size=8, align=8];
// KEEP-NEXT:         storage i128, u128 [size=16, align=16];
// KEEP-NEXT:         storage bf16 [size=2, align=2];
// KEEP-NEXT:         storage f16 [size=2, align=2];
// KEEP-NEXT:         storage f32 [size=4, align=4];
// KEEP-NEXT:         storage f64 [size=8, align=8];
// KEEP-NEXT:         storage f80 [size=16, align=16];
// KEEP-NEXT:         storage f128 [size=16, align=16];
// KEEP-NEXT:         storage d32 [size=4, align=4];
// KEEP-NEXT:         storage d64 [size=8, align=8];
// KEEP-NEXT:         storage d128 [size=16, align=16];
// KEEP-NEXT:     }
// KEEP-NEXT:     atomic_layout = promote;
// KEEP-NEXT:     machine [frame_pointer=keep];
// KEEP-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// KEEP-NEXT:         return add<i32>(read<i32>(%[[VALUE_x]]), const<i32>(1));
// KEEP-NEXT:     }
// KEEP-NEXT: }
// SLATE-FILECHECK-END KEEP
// SLATE-FILECHECK-BEGIN OMIT
// OMIT: module {
// OMIT-NEXT:     target "x86_64-unknown-linux-gnu" {
// OMIT-NEXT:         endian = little;
// OMIT-NEXT:         pointer [size=8, align=8];
// OMIT-NEXT:         stack_alignment = 16;
// OMIT-NEXT:         long_double = f80;
// OMIT-NEXT:         storage bool [size=1, align=1];
// OMIT-NEXT:         storage i8, u8 [size=1, align=1];
// OMIT-NEXT:         storage i16, u16 [size=2, align=2];
// OMIT-NEXT:         storage i32, u32 [size=4, align=4];
// OMIT-NEXT:         storage i64, u64 [size=8, align=8];
// OMIT-NEXT:         storage i128, u128 [size=16, align=16];
// OMIT-NEXT:         storage bf16 [size=2, align=2];
// OMIT-NEXT:         storage f16 [size=2, align=2];
// OMIT-NEXT:         storage f32 [size=4, align=4];
// OMIT-NEXT:         storage f64 [size=8, align=8];
// OMIT-NEXT:         storage f80 [size=16, align=16];
// OMIT-NEXT:         storage f128 [size=16, align=16];
// OMIT-NEXT:         storage d32 [size=4, align=4];
// OMIT-NEXT:         storage d64 [size=8, align=8];
// OMIT-NEXT:         storage d128 [size=16, align=16];
// OMIT-NEXT:     }
// OMIT-NEXT:     atomic_layout = promote;
// OMIT-NEXT:     machine [frame_pointer=omit];
// OMIT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// OMIT-NEXT:         return add<i32>(read<i32>(%[[VALUE_x]]), const<i32>(1));
// OMIT-NEXT:     }
// OMIT-NEXT: }
// SLATE-FILECHECK-END OMIT
// SLATE-FILECHECK-BEGIN UNSET
// UNSET: module {
// UNSET-NEXT:     target "x86_64-unknown-linux-gnu" {
// UNSET-NEXT:         endian = little;
// UNSET-NEXT:         pointer [size=8, align=8];
// UNSET-NEXT:         stack_alignment = 16;
// UNSET-NEXT:         long_double = f80;
// UNSET-NEXT:         storage bool [size=1, align=1];
// UNSET-NEXT:         storage i8, u8 [size=1, align=1];
// UNSET-NEXT:         storage i16, u16 [size=2, align=2];
// UNSET-NEXT:         storage i32, u32 [size=4, align=4];
// UNSET-NEXT:         storage i64, u64 [size=8, align=8];
// UNSET-NEXT:         storage i128, u128 [size=16, align=16];
// UNSET-NEXT:         storage bf16 [size=2, align=2];
// UNSET-NEXT:         storage f16 [size=2, align=2];
// UNSET-NEXT:         storage f32 [size=4, align=4];
// UNSET-NEXT:         storage f64 [size=8, align=8];
// UNSET-NEXT:         storage f80 [size=16, align=16];
// UNSET-NEXT:         storage f128 [size=16, align=16];
// UNSET-NEXT:         storage d32 [size=4, align=4];
// UNSET-NEXT:         storage d64 [size=8, align=8];
// UNSET-NEXT:         storage d128 [size=16, align=16];
// UNSET-NEXT:     }
// UNSET-NEXT:     atomic_layout = promote;
// UNSET-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// UNSET-NEXT:         return add<i32>(read<i32>(%[[VALUE_x]]), const<i32>(1));
// UNSET-NEXT:     }
// UNSET-NEXT: }
// SLATE-FILECHECK-END UNSET
