typedef int v4i __attribute__((ext_vector_type(4)));
typedef unsigned v4u __attribute__((ext_vector_type(4)));
typedef float v4f __attribute__((ext_vector_type(4)));

static v4i shuffled = __builtin_shufflevector((v4i){1, 2, 3, 4}, (v4i){5, 6, 7, 8}, 7, 0, -1, 2);
static v4f converted = __builtin_convertvector((v4i){1, -2, 3, 4}, v4f);
static v4u reversed = __builtin_elementwise_bitreverse(__builtin_convertvector((v4i){1, -2, 3, 4}, v4u));

v4i use(void) { return shuffled + __builtin_convertvector(converted, v4i) + (v4i)reversed; }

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
// DEFAULT-NEXT:     type @type[[TYPE_v4i:[0-9]+]] v4i = vector<i32, 4>;
// DEFAULT-NEXT:     type @type[[TYPE_v4u:[0-9]+]] v4u = vector<u32, 4>;
// DEFAULT-NEXT:     type @type[[TYPE_v4f:[0-9]+]] v4f = vector<f32, 4>;
// DEFAULT-NEXT:     global %[[VALUE_shuffled:[0-9]+]] shuffled: vector<i32, 4> [storage=static] = aggregate<vector<i32, 4>, zero_fill=true>(index0 = const<i32>(8), index1 = const<i32>(1), index3 = const<i32>(3)) [c="v4i"] [linkage=internal] [c="v4i"];
// DEFAULT-NEXT:     global %[[VALUE_converted:[0-9]+]] converted: vector<f32, 4> [storage=static] = aggregate<vector<f32, 4>, zero_fill=false>(index0 = int_to_float<f32, reason=explicit, exact=false, rounding=nearest_even, exceptions=ignore>(const<i32>(1)), index1 = int_to_float<f32, reason=explicit, exact=false, rounding=nearest_even, exceptions=ignore>(neg<i32, overflow=ub>(const<i32>(2))), index2 = int_to_float<f32, reason=explicit, exact=false, rounding=nearest_even, exceptions=ignore>(const<i32>(3)), index3 = int_to_float<f32, reason=explicit, exact=false, rounding=nearest_even, exceptions=ignore>(const<i32>(4))) [c="v4f"] [linkage=internal] [c="v4f"];
// DEFAULT-NEXT:     global %[[VALUE_reversed:[0-9]+]] reversed: vector<u32, 4> [storage=static] = aggregate<vector<u32, 4>, zero_fill=false>(index0 = const<u32>(2147483648), index1 = const<u32>(2147483647), index2 = const<u32>(3221225472), index3 = const<u32>(536870912)) [c="v4u"] [linkage=internal] [c="v4u"];
// DEFAULT-NEXT:     fn %[[VALUE_use:[0-9]+]] @use() -> vector<i32, 4> [linkage=external] [abi=sysv64() -> direct] [fallthrough=ub_if_used] [c="v4i(void)"] {
// DEFAULT-NEXT:         return add<vector<i32, 4>, elementwise=true, overflow=wrap>(add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_shuffled]]) [c="v4i"], float_to_int<vector<i32, 4>, reason=explicit, out_of_range=ub, exceptions=ignore>(read<vector<f32, 4>>(%[[VALUE_converted]]) [c="v4f"]) [c="v4i"]) [c="v4i"], vector_bit_cast<vector<i32, 4>, reason=explicit>(read<vector<u32, 4>>(%[[VALUE_reversed]]) [c="v4u"]) [c="v4i"]) [c="v4i"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
