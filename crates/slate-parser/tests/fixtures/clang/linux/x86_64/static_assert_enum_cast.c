// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -std=c17

enum E { A, B };
_Static_assert((enum E)1, "");
_Static_assert((enum E)1 == B, "");
_Static_assert(sizeof((enum E)1) == sizeof(int), "");
_Static_assert((enum E)-1 < 0 || (enum E)-1 > 0, "");
const unsigned long long v = (enum E)1;
int array[(enum E)2];
int f(int x) {
    switch (x) {
    case (enum E)1:
        return 1;
    }
    return 0;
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
// IR-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : u32 {
// IR-NEXT:         %[[VALUE_A:[0-9]+]] A = const<i32>(0);
// IR-NEXT:         %[[VALUE_B:[0-9]+]] B = const<i32>(1);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     global %[[VALUE_v:[0-9]+]] v: u64 [storage=static] [const] = widen<u64, reason=assign>(enum_to_int<u32, reason=promotion>(int_to_enum<@type[[TYPE_E]], reason=explicit>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1))))) [linkage=external];
// IR-NEXT:     global %[[VALUE_array:[0-9]+]] array: array<i32, 2> [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         switch %[[VALUE0:[0-9]+]] read<i32>(%[[VALUE_x]])
// IR-NEXT:             {
// IR-NEXT:                 case %[[VALUE0]] const<i32>(1):
// IR-NEXT:                     return const<i32>(1);
// IR-NEXT:             }
// IR-NEXT:         return const<i32>(0);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
