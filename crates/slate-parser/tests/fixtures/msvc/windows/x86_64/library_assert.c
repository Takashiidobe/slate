#line 1 "library_assert.c"
#include <assert.h>

#define CHECK(x) assert((x) > 0)

int conditions(int n) {
  assert(n > 1);
  assert(n && "message");
  n ? assert(n++ > 2) : (void)0;
  CHECK(n);
  assert(0);
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-pc-windows-msvc" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f64;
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
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = lock_prefix;
// DEFAULT-NEXT:     type @type[[TYPE_wchar_t:[0-9]+]] wchar_t = u16;
// DEFAULT-NEXT:     fn %[[VALUE__wassert:[0-9]+]] @_wassert(%[[VALUE__Message:[0-9]+]] _Message: ptr<const u16> [c="const wchar_t *"], %[[VALUE__File:[0-9]+]] _File: ptr<const u16> [c="const wchar_t *"], %[[VALUE__Line:[0-9]+]] _Line: u32) -> void [linkage=external] [c="void(const wchar_t *, const wchar_t *, unsigned int)"];
// DEFAULT-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n]]), const<i32>(1)));
// DEFAULT-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)), "message");
// DEFAULT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0))
// DEFAULT-NEXT:             let %[[VALUE0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE0]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE1]]));
// DEFAULT-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE0]]), const<i32>(2)));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             const<i32>(0);
// DEFAULT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// DEFAULT-NEXT:         assert(false, "assertion failed: 0");
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
