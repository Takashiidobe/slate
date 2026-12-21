constexpr int v51 = {};
static_assert (v51 == 0);
constexpr float v52 = {};
constexpr long double v53 = {};
constexpr int *v54 = {};
constexpr void *v55 = {};
constexpr typeof (nullptr) v56 = {};
static int v57[v51 + 2];
static_assert (sizeof (v57) == 2 * sizeof (int));

int
f (void)
{
  constexpr unsigned char fv = {};
  static_assert (fv == 0);
  return fv + v51;
}

// SLATE-FILECHECK-STD DEFAULT c23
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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     global %[[VALUE_v51:[0-9]+]] v51: i32 [storage=static] [const] [constexpr] = aggregate<i32, zero_fill=true>() [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_v52:[0-9]+]] v52: f32 [storage=static] [const] [constexpr] = aggregate<f32, zero_fill=true>() [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_v53:[0-9]+]] v53: f80 [storage=static] [const] [constexpr] = aggregate<f80, zero_fill=true>() [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_v54:[0-9]+]] v54: ptr<i32> [storage=static] [const] [constexpr] = aggregate<ptr<i32>, zero_fill=true>() [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_v55:[0-9]+]] v55: ptr<void> [storage=static] [const] [constexpr] = aggregate<ptr<void>, zero_fill=true>() [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_v56:[0-9]+]] v56: ptr<void> [storage=static] [const] [constexpr] = aggregate<ptr<void>, zero_fill=true>() [linkage=internal] [c="const typeof(nullptr)"];
// DEFAULT-NEXT:     global %[[VALUE_v57:[0-9]+]] v57: array<i32, 2> [storage=static] [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_fv:[0-9]+]] fv: u8 [storage=automatic] [const] [constexpr] = aggregate<u8, zero_fill=true>();
// DEFAULT-NEXT:         return add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(%[[VALUE_fv]]))), read<i32>(%[[VALUE_v51]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
