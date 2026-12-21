// leading comment
[[gnu::unused]];
__asm__(".globl marker\nmarker:");
#pragma STDC FP_CONTRACT OFF
struct fwd;
int defined = 1;
int defined;
static int f(void) { return defined; }
int g(void) { return f(); }

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -std=gnu23 --dump-ir --compact-ir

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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     asm ".globl marker\nmarker:" [dialect=att];
// IR-NEXT:     type @type[[TYPE_fwd:[0-9]+]] fwd = struct incomplete;
// IR-NEXT:     global %[[VALUE_defined:[0-9]+]] defined: i32 [storage=static] = const<i32>(1) [linkage=external];
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<i32>(%[[VALUE_defined]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_g:[0-9]+]] @g() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i32>(%[[VALUE_f]]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
