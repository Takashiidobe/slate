// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
typedef char v16c __attribute__((vector_size(16)));
typedef short v8s __attribute__((vector_size(16)));
typedef int v4i __attribute__((vector_size(16)));
typedef long long v2l __attribute__((vector_size(16)));
typedef int v16i __attribute__((vector_size(64)));
typedef long long v4l __attribute__((vector_size(32)));

__attribute__((target("xop"))) v16c rotate_bytes(v16c a) { return __builtin_ia32_vprotbi(a, -3); }
__attribute__((target("xop"))) v2l rotate_quads(v2l a) { return __builtin_ia32_vprotqi(a, 63); }
__attribute__((target("avx512f"))) v16i rotate_left_dwords(v16i a) { return __builtin_ia32_prold512(a, 33); }
__attribute__((target("avx512f,avx512vl"))) v4l rotate_right_quads(v4l a) { return __builtin_ia32_prorq256(a, 70); }
__attribute__((target("xop"))) v8s compare_lt_unsigned(v8s a, v8s b) { return __builtin_ia32_vpcomuw(a, b, 0); }
__attribute__((target("xop"))) v4i compare_ge_signed(v4i a, v4i b) { return __builtin_ia32_vpcomd(a, b, 3); }
__attribute__((target("xop"))) v16c compare_false(v16c a, v16c b) { return __builtin_ia32_vpcomb(a, b, 6); }
__attribute__((target("xop"))) v2l compare_true(v2l a, v2l b) { return __builtin_ia32_vpcomuq(a, b, 7); }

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
// IR-NEXT:     type @type[[TYPE_v16c:[0-9]+]] v16c = vector<i8, 16>;
// IR-NEXT:     type @type[[TYPE_v8s:[0-9]+]] v8s = vector<i16, 8>;
// IR-NEXT:     type @type[[TYPE_v4i:[0-9]+]] v4i = vector<i32, 4>;
// IR-NEXT:     type @type[[TYPE_v2l:[0-9]+]] v2l = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE_v16i:[0-9]+]] v16i = vector<i32, 16>;
// IR-NEXT:     type @type[[TYPE_v4l:[0-9]+]] v4l = vector<i64, 4>;
// IR-NEXT:     fn %[[VALUE_rotate_bytes:[0-9]+]] @rotate_bytes(%[[VALUE_a:[0-9]+]] a: vector<i8, 16> [c="v16c"]) -> vector<i8, 16> [linkage=external] [target=+xop] [abi=sysv64(direct) -> direct] [fallthrough=ub_if_used] [c="v16c(v16c)"] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: vector<i8, 16> [synthetic] = read<vector<i8, 16>>(%[[VALUE_a]]);
// IR-NEXT:         return intrinsic<vector<i8, 16>, llvm.fshl>(read<vector<i8, 16>>(%[[VALUE0]]), read<vector<i8, 16>>(%[[VALUE0]]), vector_splat<vector<i8, 16>>(const<i8>(253)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_rotate_quads:[0-9]+]] @rotate_quads(%[[VALUE_a_2:[0-9]+]] a: vector<i64, 2> [c="v2l"]) -> vector<i64, 2> [linkage=external] [target=+xop] [abi=sysv64(direct) -> direct] [fallthrough=ub_if_used] [c="v2l(v2l)"] {
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: vector<i64, 2> [synthetic] = read<vector<i64, 2>>(%[[VALUE_a_2]]);
// IR-NEXT:         return intrinsic<vector<i64, 2>, llvm.fshl>(read<vector<i64, 2>>(%[[VALUE1]]), read<vector<i64, 2>>(%[[VALUE1]]), vector_splat<vector<i64, 2>>(const<i64>(63)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_prold512:[0-9]+]] @__builtin_ia32_prold512(%[[VALUE2:[0-9]+]] <unnamed>: vector<i32, 16>, %[[VALUE3:[0-9]+]] <unnamed>: i32) -> vector<i32, 16> [linkage=external] [memory=none] [abi=sysv64(byval<align=64>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_rotate_left_dwords:[0-9]+]] @rotate_left_dwords(%[[VALUE_a_3:[0-9]+]] a: vector<i32, 16> [c="v16i"]) -> vector<i32, 16> [linkage=external] [target=+avx512f] [abi=sysv64(direct) -> direct] [fallthrough=ub_if_used] [c="v16i(v16i)"] {
// IR-NEXT:         return call<vector<i32, 16>, abi=sysv64(byval<align=64>, scalar) -> direct>(%[[VALUE___builtin_ia32_prold512]], read<vector<i32, 16>>(%[[VALUE_a_3]]), const<i32>(33)) [c="v16i"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_prorq256:[0-9]+]] @__builtin_ia32_prorq256(%[[VALUE4:[0-9]+]] <unnamed>: vector<i64, 4>, %[[VALUE5:[0-9]+]] <unnamed>: i32) -> vector<i64, 4> [linkage=external] [memory=none] [abi=sysv64(byval<align=32>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_rotate_right_quads:[0-9]+]] @rotate_right_quads(%[[VALUE_a_4:[0-9]+]] a: vector<i64, 4> [c="v4l"]) -> vector<i64, 4> [linkage=external] [target=+avx512f,+avx512vl] [abi=sysv64(direct) -> direct] [fallthrough=ub_if_used] [c="v4l(v4l)"] {
// IR-NEXT:         return call<vector<i64, 4>, abi=sysv64(byval<align=32>, scalar) -> direct>(%[[VALUE___builtin_ia32_prorq256]], read<vector<i64, 4>>(%[[VALUE_a_4]]), const<i32>(70)) [c="v4l"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compare_lt_unsigned:[0-9]+]] @compare_lt_unsigned(%[[VALUE_a_5:[0-9]+]] a: vector<i16, 8> [c="v8s"], %[[VALUE_b:[0-9]+]] b: vector<i16, 8> [c="v8s"]) -> vector<i16, 8> [linkage=external] [target=+xop] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="v8s(v8s, v8s)"] {
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: vector<i16, 8> [synthetic] = read<vector<i16, 8>>(%[[VALUE_a_5]]);
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: vector<i16, 8> [synthetic] = read<vector<i16, 8>>(%[[VALUE_b]]);
// IR-NEXT:         return lt<vector<u16, 8>, result=vector<i16, 8>>(vector_bit_cast<vector<u16, 8>>(read<vector<i16, 8>>(%[[VALUE6]])), vector_bit_cast<vector<u16, 8>>(read<vector<i16, 8>>(%[[VALUE7]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compare_ge_signed:[0-9]+]] @compare_ge_signed(%[[VALUE_a_6:[0-9]+]] a: vector<i32, 4> [c="v4i"], %[[VALUE_b_2:[0-9]+]] b: vector<i32, 4> [c="v4i"]) -> vector<i32, 4> [linkage=external] [target=+xop] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="v4i(v4i, v4i)"] {
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: vector<i32, 4> [synthetic] = read<vector<i32, 4>>(%[[VALUE_a_6]]);
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: vector<i32, 4> [synthetic] = read<vector<i32, 4>>(%[[VALUE_b_2]]);
// IR-NEXT:         return ge<vector<i32, 4>, result=vector<i32, 4>>(read<vector<i32, 4>>(%[[VALUE8]]), read<vector<i32, 4>>(%[[VALUE9]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compare_false:[0-9]+]] @compare_false(%[[VALUE_a_7:[0-9]+]] a: vector<i8, 16> [c="v16c"], %[[VALUE_b_3:[0-9]+]] b: vector<i8, 16> [c="v16c"]) -> vector<i8, 16> [linkage=external] [target=+xop] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="v16c(v16c, v16c)"] {
// IR-NEXT:         return vector_splat<vector<i8, 16>>(const<i8>(0)) [c="v16c"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compare_true:[0-9]+]] @compare_true(%[[VALUE_a_8:[0-9]+]] a: vector<i64, 2> [c="v2l"], %[[VALUE_b_4:[0-9]+]] b: vector<i64, 2> [c="v2l"]) -> vector<i64, 2> [linkage=external] [target=+xop] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="v2l(v2l, v2l)"] {
// IR-NEXT:         return not<vector<i64, 2>>(vector_splat<vector<i64, 2>>(const<i64>(0))) [c="v2l"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
