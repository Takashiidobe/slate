// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir /std:c17

int x;
int *p;
_Bool b;
_Static_assert(sizeof(!0) == 1, "cl types !x as bool");
_Static_assert(sizeof(!p) == 1, "for pointers too");
_Static_assert(_Generic(!x, _Bool: 1, default: 0), "selects _Bool");
_Static_assert(sizeof(-!x) == 4 && sizeof(!x + 0) == 4, "promotes to int");
_Static_assert(sizeof(x ? !x : !x) == 4, "the conditional promotes");
_Static_assert(sizeof(x == 1) == 4 && sizeof(x && 1) == 4, "other truth operators stay int");
_Static_assert((!0 - 2) < 0, "promoted value is signed");

int negated(void) { return -!x; }
unsigned long long wide(void) { return !p; }
_Bool stored(void) { return b = !x; }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-pc-windows-msvc" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f64;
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
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = lock_prefix;
// IR-NEXT:     global %[[VALUE_x:[0-9]+]] x: i32 [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_p:[0-9]+]] p: ptr<i32> [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_b:[0-9]+]] b: bool [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_negated:[0-9]+]] @negated() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return neg<i32, overflow=ub>(from_bool<i32, reason=promotion>(not<bool>(ne<i32>(read<i32>(%[[VALUE_x]]), const<i32>(0)))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_wide:[0-9]+]] @wide() -> u64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return from_bool<u64, reason=return>(not<bool>(ne<ptr<i32>>(read<ptr<i32>>(%[[VALUE_p]]), null<ptr<i32>>)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_stored:[0-9]+]] @stored() -> bool [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: bool [synthetic] = not<bool>(ne<i32>(read<i32>(%[[VALUE_x]]), const<i32>(0)));
// IR-NEXT:         write<bool>(%[[VALUE_b]], read<bool>(%[[VALUE0]]));
// IR-NEXT:         return read<bool>(%[[VALUE0]]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
