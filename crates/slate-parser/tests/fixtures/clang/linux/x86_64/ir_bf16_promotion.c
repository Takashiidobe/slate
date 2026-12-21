// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
#include <immintrin.h>

typedef __bf16 v8bf __attribute__((vector_size(16)));

__bf16 fused(__bf16 a, __bf16 b, __bf16 c) { return a + b * c; }

int less(__bf16 a, __bf16 b) { return a < b; }

__bf16 negate(__bf16 a) { return -a; }

v8bf lanes(v8bf a, v8bf b) { return a * b + a; }

__attribute__((target("avx512bf16,avx512vl"))) __m256bh mask512(__m256bh pass, __mmask16 k, __m512 a) {
  return _mm512_mask_cvtneps_pbh(pass, k, a);
}

__attribute__((target("avx512bf16,avx512vl"))) __m128bh maskz256(__mmask8 k, __m256 a) {
  return _mm256_maskz_cvtneps_pbh(k, a);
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
// IR-NEXT:     type @type[[TYPE___m128i:[0-9]+]] __m128i = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE___v2di:[0-9]+]] __v2di = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE___v8bf:[0-9]+]] __v8bf = vector<bf16, 8>;
// IR-NEXT:     type @type[[TYPE___m128bh:[0-9]+]] __m128bh = vector<bf16, 8>;
// IR-NEXT:     type @type[[TYPE___v8sf:[0-9]+]] __v8sf = vector<f32, 8>;
// IR-NEXT:     type @type[[TYPE___m256:[0-9]+]] __m256 = vector<f32, 8>;
// IR-NEXT:     type @type[[TYPE___v16bf:[0-9]+]] __v16bf = vector<bf16, 16>;
// IR-NEXT:     type @type[[TYPE___m256bh:[0-9]+]] __m256bh = vector<bf16, 16>;
// IR-NEXT:     type @type[[TYPE___v16sf:[0-9]+]] __v16sf = vector<f32, 16>;
// IR-NEXT:     type @type[[TYPE___m512:[0-9]+]] __m512 = vector<f32, 16>;
// IR-NEXT:     type @type[[TYPE___mmask8:[0-9]+]] __mmask8 = u8;
// IR-NEXT:     type @type[[TYPE___mmask16:[0-9]+]] __mmask16 = u16;
// IR-NEXT:     type @type[[TYPE_v8bf:[0-9]+]] v8bf = vector<bf16, 8>;
// IR-NEXT:     fn %[[VALUE__mm_setzero_si128:[0-9]+]] @_mm_setzero_si128() -> vector<i64, 2> [linkage=internal] [inline=always] [definition=emitted] [target=+sse2] [abi=sysv64() -> direct] [fallthrough=ub_if_used] [c="__m128i(void)"] {
// IR-NEXT:         return read<vector<i64, 2>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = const<i64>(0), index1 = const<i64>(0))) [c="__m128i"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_cvtneps2bf16_512_mask:[0-9]+]] @__builtin_ia32_cvtneps2bf16_512_mask(%[[VALUE1:[0-9]+]] <unnamed>: vector<f32, 16>, %[[VALUE2:[0-9]+]] <unnamed>: vector<bf16, 16>, %[[VALUE3:[0-9]+]] <unnamed>: u16) -> vector<bf16, 16> [linkage=external] [memory=none] [abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE__mm512_mask_cvtneps_pbh:[0-9]+]] @_mm512_mask_cvtneps_pbh(%[[VALUE___W:[0-9]+]] __W: vector<bf16, 16> [c="__m256bh"], %[[VALUE___U:[0-9]+]] __U: u16 [c="__mmask16"], %[[VALUE___A:[0-9]+]] __A: vector<f32, 16> [c="__m512"]) -> vector<bf16, 16> [linkage=internal] [inline=always] [definition=emitted] [target=+avx512bf16] [abi=sysv64(direct, scalar, direct) -> direct] [fallthrough=ub_if_used] [c="__m256bh(__m256bh, __mmask16, __m512)"] {
// IR-NEXT:         return call<vector<bf16, 16>, abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct>(%[[VALUE___builtin_ia32_cvtneps2bf16_512_mask]], read<vector<f32, 16>>(%[[VALUE___A]]), read<vector<bf16, 16>>(%[[VALUE___W]]), reinterpret<u16>(read<u16>(%[[VALUE___U]]) [c="__mmask16"])) [c="__m256bh"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_cvtneps2bf16_256_mask:[0-9]+]] @__builtin_ia32_cvtneps2bf16_256_mask(%[[VALUE4:[0-9]+]] <unnamed>: vector<f32, 8>, %[[VALUE5:[0-9]+]] <unnamed>: vector<bf16, 8>, %[[VALUE6:[0-9]+]] <unnamed>: u8) -> vector<bf16, 8> [linkage=external] [memory=none] [abi=sysv64(byval<align=32>, direct, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE__mm256_maskz_cvtneps_pbh:[0-9]+]] @_mm256_maskz_cvtneps_pbh(%[[VALUE___U_2:[0-9]+]] __U: u8 [c="__mmask8"], %[[VALUE___A_2:[0-9]+]] __A: vector<f32, 8> [c="__m256"]) -> vector<bf16, 8> [linkage=internal] [inline=always] [definition=emitted] [target=+avx512vl,+avx512bf16] [abi=sysv64(scalar, direct) -> direct] [fallthrough=ub_if_used] [c="__m128bh(__mmask8, __m256)"] {
// IR-NEXT:         return call<vector<bf16, 8>, abi=sysv64(byval<align=32>, direct, scalar) -> direct>(%[[VALUE___builtin_ia32_cvtneps2bf16_256_mask]], read<vector<f32, 8>>(%[[VALUE___A_2]]), vector_bit_cast<vector<bf16, 8>>(call<vector<i64, 2>, abi=sysv64() -> direct>(%[[VALUE__mm_setzero_si128]]) [c="__m128i"]), reinterpret<u8>(read<u8>(%[[VALUE___U_2]]) [c="__mmask8"])) [c="__m128bh"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_fused:[0-9]+]] @fused(%[[VALUE_a:[0-9]+]] a: bf16, %[[VALUE_b:[0-9]+]] b: bf16, %[[VALUE_c:[0-9]+]] c: bf16) -> bf16 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return float_narrow<bf16>(add<f32>(float_widen<f32>(read<bf16>(%[[VALUE_a]])), mul<f32>(float_widen<f32>(read<bf16>(%[[VALUE_b]])), float_widen<f32>(read<bf16>(%[[VALUE_c]])))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_less:[0-9]+]] @less(%[[VALUE_a_2:[0-9]+]] a: bf16, %[[VALUE_b_2:[0-9]+]] b: bf16) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return from_bool<i32>(lt<bf16>(read<bf16>(%[[VALUE_a_2]]), read<bf16>(%[[VALUE_b_2]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_negate:[0-9]+]] @negate(%[[VALUE_a_3:[0-9]+]] a: bf16) -> bf16 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return neg<bf16>(read<bf16>(%[[VALUE_a_3]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_lanes:[0-9]+]] @lanes(%[[VALUE_a_4:[0-9]+]] a: vector<bf16, 8> [c="v8bf"], %[[VALUE_b_3:[0-9]+]] b: vector<bf16, 8> [c="v8bf"]) -> vector<bf16, 8> [linkage=external] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="v8bf(v8bf, v8bf)"] {
// IR-NEXT:         return add<vector<bf16, 8>>(mul<vector<bf16, 8>>(read<vector<bf16, 8>>(%[[VALUE_a_4]]) [c="v8bf"], read<vector<bf16, 8>>(%[[VALUE_b_3]]) [c="v8bf"]) [c="v8bf"], read<vector<bf16, 8>>(%[[VALUE_a_4]]) [c="v8bf"]) [c="v8bf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_mask512:[0-9]+]] @mask512(%[[VALUE_pass:[0-9]+]] pass: vector<bf16, 16> [c="__m256bh"], %[[VALUE_k:[0-9]+]] k: u16 [c="__mmask16"], %[[VALUE_a_5:[0-9]+]] a: vector<f32, 16> [c="__m512"]) -> vector<bf16, 16> [linkage=external] [target=+avx512bf16,+avx512vl] [abi=sysv64(direct, scalar, direct) -> direct] [fallthrough=ub_if_used] [c="__m256bh(__m256bh, __mmask16, __m512)"] {
// IR-NEXT:         return call<vector<bf16, 16>, abi=sysv64(direct, scalar, direct) -> direct>(%[[VALUE__mm512_mask_cvtneps_pbh]], read<vector<bf16, 16>>(%[[VALUE_pass]]) [c="__m256bh"], read<u16>(%[[VALUE_k]]) [c="__mmask16"], read<vector<f32, 16>>(%[[VALUE_a_5]]) [c="__m512"]) [c="__m256bh"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_maskz256:[0-9]+]] @maskz256(%[[VALUE_k_2:[0-9]+]] k: u8 [c="__mmask8"], %[[VALUE_a_6:[0-9]+]] a: vector<f32, 8> [c="__m256"]) -> vector<bf16, 8> [linkage=external] [target=+avx512bf16,+avx512vl] [abi=sysv64(scalar, direct) -> direct] [fallthrough=ub_if_used] [c="__m128bh(__mmask8, __m256)"] {
// IR-NEXT:         return call<vector<bf16, 8>, abi=sysv64(scalar, direct) -> direct>(%[[VALUE__mm256_maskz_cvtneps_pbh]], read<u8>(%[[VALUE_k_2]]) [c="__mmask8"], read<vector<f32, 8>>(%[[VALUE_a_6]]) [c="__m256"]) [c="__m128bh"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
