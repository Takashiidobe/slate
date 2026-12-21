#define NDEBUG
#include <assert.h>

#define CHECK(x) assert((x) > 0)

int checked(int n, const int *p) {
  assert(n > 0 && "positive");
  assert(p && *p);
  assert(undeclared == n);
  CHECK(n);
  n ? assert(n > 1) : (void)0;
  return n;
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-musl" {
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
// DEFAULT-NEXT:     fn %[[VALUE_checked:[0-9]+]] @checked(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_p:[0-9]+]] p: ptr<const i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)), "positive");
// DEFAULT-NEXT:         debug_assert(logical_and<bool>(ne<ptr<const i32>>(read<ptr<const i32>>(%[[VALUE_p]]), null<ptr<const i32>>), ne<i32>(read<i32>(deref(read<ptr<const i32>>(%[[VALUE_p]]))), const<i32>(0))));
// DEFAULT-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// DEFAULT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0))
// DEFAULT-NEXT:             debug_assert(gt<i32>(read<i32>(%[[VALUE_n]]), const<i32>(1)));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             const<i32>(0);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_n]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
