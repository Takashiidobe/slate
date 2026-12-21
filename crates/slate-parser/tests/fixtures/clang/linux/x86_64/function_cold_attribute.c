// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

__attribute__((cold)) static int rarely(int x) { return x + 1; }

int later(int x);
__attribute__((cold)) int later(int x) { return rarely(x) * 2; }

int usual(int x) { return later(x) - 1; }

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
// IR-NEXT:     fn %[[VALUE_rarely:[0-9]+]] @rarely(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=internal] [cold] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_x]]), const<i32>(1));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_later:[0-9]+]] @later(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [cold] [fallthrough=ub_if_used] {
// IR-NEXT:         return mul<i32>(call<i32>(%[[VALUE_rarely]], read<i32>(%[[VALUE_x_2]])), const<i32>(2));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_usual:[0-9]+]] @usual(%[[VALUE_x_3:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return sub<i32>(call<i32>(%[[VALUE_later]], read<i32>(%[[VALUE_x_3]])), const<i32>(1));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
