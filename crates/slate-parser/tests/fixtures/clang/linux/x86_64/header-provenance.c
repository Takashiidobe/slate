#include "header-provenance-headers/local.h"

outer_int from_outer;
nested_int from_nested;
local_int from_local;

int use_wrapper(void) {
    return local_wrapper(1);
}

// SLATE-FILECHECK-ISYSTEM tests/fixtures/inputs/header-provenance-headers/system

// SLATE-FILECHECK-DEFINES DEFAULT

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_local_int:[0-9]+]] local_int = i32;
// DEFAULT-NEXT:     type @type[[TYPE_nested_int:[0-9]+]] nested_int = i64;
// DEFAULT-NEXT:     type @type[[TYPE_outer_int:[0-9]+]] outer_int = i64 [c="nested_int"];
// DEFAULT-NEXT:     global %[[VALUE_from_outer:[0-9]+]] from_outer: i64 [storage=static] [linkage=external] [c="outer_int"];
// DEFAULT-NEXT:     global %[[VALUE_from_nested:[0-9]+]] from_nested: i64 [storage=static] [linkage=external] [c="nested_int"];
// DEFAULT-NEXT:     global %[[VALUE_from_local:[0-9]+]] from_local: i32 [storage=static] [linkage=external] [c="local_int"];
// DEFAULT-NEXT:     fn %[[VALUE_system_call:[0-9]+]] @system_call(%[[VALUE_value:[0-9]+]] value: i32) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_local_wrapper:[0-9]+]] @local_wrapper(%[[VALUE_value_2:[0-9]+]] value: i32) -> i32 [linkage=internal] [inline=hint] [definition=emitted] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(i32) -> i32>(%[[VALUE_system_call]], read<i32>(%[[VALUE_value_2]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_use_wrapper:[0-9]+]] @use_wrapper() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(i32) -> i32>(%[[VALUE_local_wrapper]], const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
