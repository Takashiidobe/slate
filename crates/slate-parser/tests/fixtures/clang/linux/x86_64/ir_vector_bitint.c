// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir

typedef _BitInt(4) nibbles __attribute__((ext_vector_type(4)));
typedef _BitInt(32) lanes32 __attribute__((vector_size(16)));
typedef unsigned _BitInt(64) ulanes64 __attribute__((ext_vector_type(2)));
typedef _BitInt(128) lanes128 __attribute__((ext_vector_type(2)));

int sizes[] = {sizeof(nibbles), sizeof(lanes32), sizeof(ulanes64), sizeof(lanes128)};

nibbles add(nibbles left, nibbles right) { return left + right; }

lanes32 maximum(lanes32 left, lanes32 right) {
    return __builtin_elementwise_max(left, right);
}

ulanes64 minimum(ulanes64 left, ulanes64 right) {
    return __builtin_elementwise_min(left, right);
}

lanes128 negate(lanes128 value) { return -value; }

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
// IR-NEXT:     type @type[[TYPE_nibbles:[0-9]+]] nibbles = vector<i4b, 4>;
// IR-NEXT:     type @type[[TYPE_lanes32:[0-9]+]] lanes32 = vector<i32b, 4>;
// IR-NEXT:     type @type[[TYPE_ulanes64:[0-9]+]] ulanes64 = vector<u64b, 2>;
// IR-NEXT:     type @type[[TYPE_lanes128:[0-9]+]] lanes128 = vector<i128b, 2>;
// IR-NEXT:     global %[[VALUE_sizes:[0-9]+]] sizes: array<i32, 4> [storage=static] [align=16] = aggregate<array<i32, 4>, zero_fill=false>(index0 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, vector<i4b, 4>>(4) [c="__size_t"])), index1 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, vector<i32b, 4>>(16) [c="__size_t"])), index2 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, vector<u64b, 2>>(16) [c="__size_t"])), index3 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, vector<i128b, 2>>(32) [c="__size_t"]))) [linkage=external];
// IR-NEXT:     fn %[[VALUE_add:[0-9]+]] @add(%[[VALUE_left:[0-9]+]] left: vector<i4b, 4> [c="nibbles"], %[[VALUE_right:[0-9]+]] right: vector<i4b, 4> [c="nibbles"]) -> vector<i4b, 4> [linkage=external] [abi=sysv64(coerce<i32>, coerce<i32>) -> coerce<i32>] [fallthrough=ub_if_used] [c="nibbles(nibbles, nibbles)"] {
// IR-NEXT:         return add<vector<i4b, 4>, elementwise=true, overflow=wrap>(read<vector<i4b, 4>>(%[[VALUE_left]]) [c="nibbles"], read<vector<i4b, 4>>(%[[VALUE_right]]) [c="nibbles"]) [c="nibbles"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_maximum:[0-9]+]] @maximum(%[[VALUE_left_2:[0-9]+]] left: vector<i32b, 4> [c="lanes32"], %[[VALUE_right_2:[0-9]+]] right: vector<i32b, 4> [c="lanes32"]) -> vector<i32b, 4> [linkage=external] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="lanes32(lanes32, lanes32)"] {
// IR-NEXT:         return intrinsic<vector<i32b, 4>, llvm.smax>(read<vector<i32b, 4>>(%[[VALUE_left_2]]) [c="lanes32"], read<vector<i32b, 4>>(%[[VALUE_right_2]]) [c="lanes32"]) [c="lanes32"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_minimum:[0-9]+]] @minimum(%[[VALUE_left_3:[0-9]+]] left: vector<u64b, 2> [c="ulanes64"], %[[VALUE_right_3:[0-9]+]] right: vector<u64b, 2> [c="ulanes64"]) -> vector<u64b, 2> [linkage=external] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="ulanes64(ulanes64, ulanes64)"] {
// IR-NEXT:         return intrinsic<vector<u64b, 2>, llvm.umin>(read<vector<u64b, 2>>(%[[VALUE_left_3]]) [c="ulanes64"], read<vector<u64b, 2>>(%[[VALUE_right_3]]) [c="ulanes64"]) [c="ulanes64"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_negate:[0-9]+]] @negate(%[[VALUE_value:[0-9]+]] value: vector<i128b, 2> [c="lanes128"]) -> vector<i128b, 2> [linkage=external] [abi=sysv64(byval<align=32>) -> direct] [fallthrough=ub_if_used] [c="lanes128(lanes128)"] {
// IR-NEXT:         return neg<vector<i128b, 2>, elementwise=true, overflow=wrap>(read<vector<i128b, 2>>(%[[VALUE_value]]) [c="lanes128"]) [c="lanes128"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
