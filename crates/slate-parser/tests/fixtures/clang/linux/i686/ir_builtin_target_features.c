// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir --show-metadata
typedef int v4si __attribute__((vector_size(16)));
typedef char v16qi __attribute__((vector_size(16)));

unsigned bmi(unsigned a, unsigned b) { return __builtin_ia32_bextr_u32(a, b); }
v4si either(v4si a, v16qi b, v16qi c) { return __builtin_ia32_vpdpbusd128(a, (v4si)b, (v4si)c); }
unsigned long long none(void) { return __builtin_ia32_rdtsc(); }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "i686-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=4];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=4];
// IR-NEXT:         storage f80 [size=12, align=4];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_v4si:[0-9]+]] v4si = vector<i32, 4> [c="int __attribute__((vector_size(16)))"];
// IR-NEXT:     type @type[[TYPE_v16qi:[0-9]+]] v16qi = vector<i8, 16> [c="char __attribute__((vector_size(16)))"];
// IR-NEXT:     fn %[[VALUE___builtin_ia32_bextr_u32:[0-9]+]] @__builtin_ia32_bextr_u32(%[[VALUE0:[0-9]+]] <unnamed>: u32, %[[VALUE1:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none] [c_builtin="__builtin_ia32_bextr_u32"] [c_builtin_kind="builtin"] [c_builtin_features="bmi"];
// IR-NEXT:     fn %[[VALUE_bmi:[0-9]+]] @bmi(%[[VALUE_a:[0-9]+]] a: u32 [c="unsigned int"], %[[VALUE_b:[0-9]+]] b: u32 [c="unsigned int"]) -> u32 [linkage=external] [fallthrough=ub_if_used] [c_storage="none"] [c_return="unsigned int"] [c="unsigned int(unsigned int, unsigned int)"] {
// IR-NEXT:         return call<u32>(%[[VALUE___builtin_ia32_bextr_u32]], read<u32>(%[[VALUE_a]]), read<u32>(%[[VALUE_b]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vpdpbusd128:[0-9]+]] @__builtin_ia32_vpdpbusd128(%[[VALUE2:[0-9]+]] <unnamed>: vector<i32, 4>, %[[VALUE3:[0-9]+]] <unnamed>: vector<u8, 16>, %[[VALUE4:[0-9]+]] <unnamed>: vector<i8, 16>) -> vector<i32, 4> [linkage=external] [memory=none] [abi=x86_cdecl(direct, direct, direct) -> direct] [c_builtin="__builtin_ia32_vpdpbusd128"] [c_builtin_kind="builtin"] [c_builtin_features="avx512vl,avx512vnni|avxvnni"];
// IR-NEXT:     fn %[[VALUE_either:[0-9]+]] @either(%[[VALUE_a_2:[0-9]+]] a: vector<i32, 4> [c="v4si"] [c_canon="int __attribute__((vector_size(16)))"] [typedef_chain="v4si"], %[[VALUE_b_2:[0-9]+]] b: vector<i8, 16> [c="v16qi"] [c_canon="char __attribute__((vector_size(16)))"] [typedef_chain="v16qi"], %[[VALUE_c:[0-9]+]] c: vector<i8, 16> [c="v16qi"] [c_canon="char __attribute__((vector_size(16)))"] [typedef_chain="v16qi"]) -> vector<i32, 4> [linkage=external] [abi=x86_cdecl(direct, direct, direct) -> direct] [fallthrough=ub_if_used] [c_storage="none"] [c_return="v4si"] [c="v4si(v4si, v16qi, v16qi)"] [c_canon="int __attribute__((vector_size(16)))(int __attribute__((vector_size(16))), char __attribute__((vector_size(16))), char __attribute__((vector_size(16))))"] [typedef_chain="v4si"] {
// IR-NEXT:         return call<vector<i32, 4>, abi=x86_cdecl(direct, direct, direct) -> direct>(%[[VALUE___builtin_ia32_vpdpbusd128]], read<vector<i32, 4>>(%[[VALUE_a_2]]), vector_bit_cast<vector<u8, 16>>(vector_bit_cast<vector<i32, 4>>(read<vector<i8, 16>>(%[[VALUE_b_2]]) [c="v16qi"]) [c="v4si"]), vector_bit_cast<vector<i8, 16>>(vector_bit_cast<vector<i32, 4>>(read<vector<i8, 16>>(%[[VALUE_c]]) [c="v16qi"]) [c="v4si"])) [c="v4si"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_rdtsc:[0-9]+]] @__builtin_ia32_rdtsc() -> u64 [linkage=external] [c_builtin="__builtin_ia32_rdtsc"] [c_builtin_kind="builtin"];
// IR-NEXT:     fn %[[VALUE_none:[0-9]+]] @none() -> u64 [linkage=external] [fallthrough=ub_if_used] [c_storage="none"] [c_return="unsigned long long"] [c="unsigned long long(void)"] {
// IR-NEXT:         return call<u64>(%[[VALUE___builtin_ia32_rdtsc]]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
