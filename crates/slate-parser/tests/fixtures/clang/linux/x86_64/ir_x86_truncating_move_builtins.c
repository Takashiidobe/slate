// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

typedef int v16si __attribute__((vector_size(64)));
typedef short v16hi __attribute__((vector_size(32)));
typedef long long v2di __attribute__((vector_size(16)));
typedef char v16qi __attribute__((vector_size(16)));

v16hi full_width(v16si source, v16hi passthrough, unsigned short k) {
  return __builtin_ia32_pmovdw512_mask(source, passthrough, k);
}

v16qi partial_width(v2di source, v16qi passthrough, unsigned char k) {
  return __builtin_ia32_pmovqb128_mask(source, passthrough, k);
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
// IR-NEXT:     type @type[[TYPE_v16si:[0-9]+]] v16si = vector<i32, 16>;
// IR-NEXT:     type @type[[TYPE_v16hi:[0-9]+]] v16hi = vector<i16, 16>;
// IR-NEXT:     type @type[[TYPE_v2di:[0-9]+]] v2di = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE_v16qi:[0-9]+]] v16qi = vector<i8, 16>;
// IR-NEXT:     fn %[[VALUE___builtin_ia32_pmovdw512_mask:[0-9]+]] @__builtin_ia32_pmovdw512_mask(%[[VALUE0:[0-9]+]] <unnamed>: vector<i32, 16>, %[[VALUE1:[0-9]+]] <unnamed>: vector<i16, 16>, %[[VALUE2:[0-9]+]] <unnamed>: u16) -> vector<i16, 16> [linkage=external] [memory=none] [abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_full_width:[0-9]+]] @full_width(%[[VALUE_source:[0-9]+]] source: vector<i32, 16> [c="v16si"], %[[VALUE_passthrough:[0-9]+]] passthrough: vector<i16, 16> [c="v16hi"], %[[VALUE_k:[0-9]+]] k: u16) -> vector<i16, 16> [linkage=external] [abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct] [fallthrough=ub_if_used] [c="v16hi(v16si, v16hi, unsigned short)"] {
// IR-NEXT:         return call<vector<i16, 16>, abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct>(%[[VALUE___builtin_ia32_pmovdw512_mask]], read<vector<i32, 16>>(%[[VALUE_source]]), read<vector<i16, 16>>(%[[VALUE_passthrough]]), read<u16>(%[[VALUE_k]])) [c="v16hi"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_pmovqb128_mask:[0-9]+]] @__builtin_ia32_pmovqb128_mask(%[[VALUE3:[0-9]+]] <unnamed>: vector<i64, 2>, %[[VALUE4:[0-9]+]] <unnamed>: vector<i8, 16>, %[[VALUE5:[0-9]+]] <unnamed>: u8) -> vector<i8, 16> [linkage=external] [memory=none] [abi=sysv64(direct, direct, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_partial_width:[0-9]+]] @partial_width(%[[VALUE_source_2:[0-9]+]] source: vector<i64, 2> [c="v2di"], %[[VALUE_passthrough_2:[0-9]+]] passthrough: vector<i8, 16> [c="v16qi"], %[[VALUE_k_2:[0-9]+]] k: u8) -> vector<i8, 16> [linkage=external] [abi=sysv64(direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v16qi(v2di, v16qi, unsigned char)"] {
// IR-NEXT:         return call<vector<i8, 16>, abi=sysv64(direct, direct, scalar) -> direct>(%[[VALUE___builtin_ia32_pmovqb128_mask]], read<vector<i64, 2>>(%[[VALUE_source_2]]), read<vector<i8, 16>>(%[[VALUE_passthrough_2]]), read<u8>(%[[VALUE_k_2]])) [c="v16qi"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
