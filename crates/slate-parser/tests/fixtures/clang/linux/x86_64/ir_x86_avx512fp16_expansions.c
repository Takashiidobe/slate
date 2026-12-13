// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
typedef _Float16 v8h __attribute__((vector_size(16)));
typedef _Float16 v32h __attribute__((vector_size(64)));
typedef float v4f __attribute__((vector_size(16)));
typedef float v16f __attribute__((vector_size(64)));
typedef int v16i __attribute__((vector_size(64)));

__attribute__((target("avx512fp16"))) v32h select_lanes(unsigned k, v32h a, v32h b) { return __builtin_ia32_selectph_512(k, a, b); }

__attribute__((target("avx512fp16,avx512vl"))) _Float16 reduce(v8h a) {
  return __builtin_ia32_reduce_fadd_ph128(-0.0f16, a) + __builtin_ia32_reduce_fmax_ph128(a);
}

__attribute__((target("avx512fp16"))) v32h fma_current(v32h a, v32h b, v32h c, unsigned k) {
  return __builtin_ia32_vfmsubph512_mask3(a, b, c, k, 4);
}

__attribute__((target("avx512fp16"))) v32h fma_rounded(v32h a, v32h b, v32h c, unsigned k) {
  return __builtin_ia32_vfmaddph512_maskz(a, b, c, k, 11);
}

__attribute__((target("avx512f"))) v16f fma_rounded_ps(v16f a, v16f b, v16f c, unsigned short k) {
  return __builtin_ia32_vfmaddps512_mask(a, b, c, k, 9);
}

__attribute__((target("avx512fp16"))) v16f complex_fma(v16f a, v16f b, v16f c, unsigned short k) {
  return __builtin_ia32_vfcmaddcph512_mask(a, b, c, k, 4);
}

__attribute__((target("avx512fp16"))) v4f complex_low(v4f a, v4f b, v4f c, unsigned char k) {
  return __builtin_ia32_vfmaddcsh_round_mask3(a, b, c, k, 8);
}

__attribute__((target("avx512fp16"))) v8h scalar_fma(v8h a, v8h b, v8h c, unsigned char k) {
  return __builtin_ia32_vfmaddsh3_maskz(a, b, c, k, 4);
}

__attribute__((target("avx512fp16"))) v32h convert(v16i a, v32h pass, unsigned k) {
  typedef unsigned short v32u __attribute__((vector_size(64)));
  return __builtin_ia32_vcvtuw2ph512_mask((v32u)a, pass, k, 4);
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
// IR-NEXT:     type @type[[TYPE_v8h:[0-9]+]] v8h = vector<f16, 8>;
// IR-NEXT:     type @type[[TYPE_v32h:[0-9]+]] v32h = vector<f16, 32>;
// IR-NEXT:     type @type[[TYPE_v4f:[0-9]+]] v4f = vector<f32, 4>;
// IR-NEXT:     type @type[[TYPE_v16f:[0-9]+]] v16f = vector<f32, 16>;
// IR-NEXT:     type @type[[TYPE_v16i:[0-9]+]] v16i = vector<i32, 16>;
// IR-NEXT:     type @type[[TYPE_v32u:[0-9]+]] v32u = vector<u16, 32>;
// IR-NEXT:     fn %[[VALUE_select_lanes:[0-9]+]] @select_lanes(%[[VALUE_k:[0-9]+]] k: u32, %[[VALUE_a:[0-9]+]] a: vector<f16, 32> [c="v32h"], %[[VALUE_b:[0-9]+]] b: vector<f16, 32> [c="v32h"]) -> vector<f16, 32> [linkage=external] [target=+avx512fp16] [abi=sysv64(scalar, direct, direct) -> direct] [fallthrough=ub_if_used] [c="v32h(unsigned int, v32h, v32h)"] {
// IR-NEXT:         return intrinsic<vector<f16, 32>, slate.vector_select>(read<u32>(%[[VALUE_k]]), read<vector<f16, 32>>(%[[VALUE_a]]), read<vector<f16, 32>>(%[[VALUE_b]])) [c="v32h"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_reduce:[0-9]+]] @reduce(%[[VALUE_a_2:[0-9]+]] a: vector<f16, 8> [c="v8h"]) -> f16 [linkage=external] [target=+avx512fp16,+avx512vl] [abi=sysv64(direct) -> scalar] [fallthrough=ub_if_used] [c="_Float16(v8h)"] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: vector<f16, 8> [synthetic] = read<vector<f16, 8>>(%[[VALUE_a_2]]);
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: vector<f16, 4> [synthetic] = add<vector<f16, 4>>(shuffle<vector<f16, 4>, mask=[0, 1, 2, 3]>(read<vector<f16, 8>>(%[[VALUE0]])), shuffle<vector<f16, 4>, mask=[4, 5, 6, 7]>(read<vector<f16, 8>>(%[[VALUE0]])));
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: vector<f16, 2> [synthetic] = add<vector<f16, 2>>(shuffle<vector<f16, 2>, mask=[0, 1]>(read<vector<f16, 4>>(%[[VALUE1]])), shuffle<vector<f16, 2>, mask=[2, 3]>(read<vector<f16, 4>>(%[[VALUE1]])));
// IR-NEXT:         return float_narrow<f16>(add<f32>(float_widen<f32>(add<f16>(neg<f16>(const<f16>(0)), lane<f16>(add<vector<f16, 1>>(shuffle<vector<f16, 1>, mask=[0]>(read<vector<f16, 2>>(%[[VALUE2]])), shuffle<vector<f16, 1>, mask=[1]>(read<vector<f16, 2>>(%[[VALUE2]]))), const<i32>(0)))), float_widen<f32>(intrinsic<f16, llvm.vector.reduce.fmax>(read<vector<f16, 8>>(%[[VALUE_a_2]])))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_fma_current:[0-9]+]] @fma_current(%[[VALUE_a_3:[0-9]+]] a: vector<f16, 32> [c="v32h"], %[[VALUE_b_2:[0-9]+]] b: vector<f16, 32> [c="v32h"], %[[VALUE_c:[0-9]+]] c: vector<f16, 32> [c="v32h"], %[[VALUE_k_2:[0-9]+]] k: u32) -> vector<f16, 32> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v32h(v32h, v32h, v32h, unsigned int)"] {
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_a_3]]);
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_b_2]]);
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_c]]);
// IR-NEXT:         return intrinsic<vector<f16, 32>, slate.vector_select>(read<u32>(%[[VALUE_k_2]]), intrinsic<vector<f16, 32>, llvm.fma>(read<vector<f16, 32>>(%[[VALUE3]]), read<vector<f16, 32>>(%[[VALUE4]]), neg<vector<f16, 32>>(read<vector<f16, 32>>(%[[VALUE5]]))), read<vector<f16, 32>>(%[[VALUE5]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_fma_rounded:[0-9]+]] @fma_rounded(%[[VALUE_a_4:[0-9]+]] a: vector<f16, 32> [c="v32h"], %[[VALUE_b_3:[0-9]+]] b: vector<f16, 32> [c="v32h"], %[[VALUE_c_2:[0-9]+]] c: vector<f16, 32> [c="v32h"], %[[VALUE_k_3:[0-9]+]] k: u32) -> vector<f16, 32> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v32h(v32h, v32h, v32h, unsigned int)"] {
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_a_4]]);
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_b_3]]);
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: vector<f16, 32> [synthetic] = read<vector<f16, 32>>(%[[VALUE_c_2]]);
// IR-NEXT:         return intrinsic<vector<f16, 32>, slate.vector_select>(read<u32>(%[[VALUE_k_3]]), intrinsic<vector<f16, 32>, llvm.x86.avx512fp16.vfmadd.ph.512>(read<vector<f16, 32>>(%[[VALUE6]]), read<vector<f16, 32>>(%[[VALUE7]]), read<vector<f16, 32>>(%[[VALUE8]]), const<i32>(11)), vector_splat<vector<f16, 32>>(const<f16>(0)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_fma_rounded_ps:[0-9]+]] @fma_rounded_ps(%[[VALUE_a_5:[0-9]+]] a: vector<f32, 16> [c="v16f"], %[[VALUE_b_4:[0-9]+]] b: vector<f32, 16> [c="v16f"], %[[VALUE_c_3:[0-9]+]] c: vector<f32, 16> [c="v16f"], %[[VALUE_k_4:[0-9]+]] k: u16) -> vector<f32, 16> [linkage=external] [target=+avx512f] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v16f(v16f, v16f, v16f, unsigned short)"] {
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_a_5]]);
// IR-NEXT:         let %[[VALUE10:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_b_4]]);
// IR-NEXT:         let %[[VALUE11:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_c_3]]);
// IR-NEXT:         return intrinsic<vector<f32, 16>, slate.vector_select>(read<u16>(%[[VALUE_k_4]]), intrinsic<vector<f32, 16>, llvm.x86.avx512.vfmadd.ps.512>(read<vector<f32, 16>>(%[[VALUE9]]), read<vector<f32, 16>>(%[[VALUE10]]), read<vector<f32, 16>>(%[[VALUE11]]), const<i32>(9)), read<vector<f32, 16>>(%[[VALUE9]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_fma:[0-9]+]] @complex_fma(%[[VALUE_a_6:[0-9]+]] a: vector<f32, 16> [c="v16f"], %[[VALUE_b_5:[0-9]+]] b: vector<f32, 16> [c="v16f"], %[[VALUE_c_4:[0-9]+]] c: vector<f32, 16> [c="v16f"], %[[VALUE_k_5:[0-9]+]] k: u16) -> vector<f32, 16> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v16f(v16f, v16f, v16f, unsigned short)"] {
// IR-NEXT:         let %[[VALUE12:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_a_6]]);
// IR-NEXT:         let %[[VALUE13:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_b_5]]);
// IR-NEXT:         let %[[VALUE14:[0-9]+]]: vector<f32, 16> [synthetic] = read<vector<f32, 16>>(%[[VALUE_c_4]]);
// IR-NEXT:         let %[[VALUE15:[0-9]+]]: u16 [synthetic] = read<u16>(%[[VALUE_k_5]]);
// IR-NEXT:         return intrinsic<vector<f32, 16>, slate.vector_select>(read<u16>(%[[VALUE15]]), intrinsic<vector<f32, 16>, llvm.x86.avx512fp16.mask.vfcmadd.cph.512>(read<vector<f32, 16>>(%[[VALUE12]]), read<vector<f32, 16>>(%[[VALUE13]]), read<vector<f32, 16>>(%[[VALUE14]]), read<u16>(%[[VALUE15]]), const<i32>(4)), read<vector<f32, 16>>(%[[VALUE12]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_low:[0-9]+]] @complex_low(%[[VALUE_a_7:[0-9]+]] a: vector<f32, 4> [c="v4f"], %[[VALUE_b_6:[0-9]+]] b: vector<f32, 4> [c="v4f"], %[[VALUE_c_5:[0-9]+]] c: vector<f32, 4> [c="v4f"], %[[VALUE_k_6:[0-9]+]] k: u8) -> vector<f32, 4> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4f(v4f, v4f, v4f, unsigned char)"] {
// IR-NEXT:         let %[[VALUE16:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_a_7]]);
// IR-NEXT:         let %[[VALUE17:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_b_6]]);
// IR-NEXT:         let %[[VALUE18:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_c_5]]);
// IR-NEXT:         let %[[VALUE19:[0-9]+]]: u8 [synthetic] = read<u8>(%[[VALUE_k_6]]);
// IR-NEXT:         return shuffle<vector<f32, 4>, mask=[0, 5, 6, 7]>(intrinsic<vector<f32, 4>, llvm.x86.avx512fp16.mask.vfmadd.csh>(read<vector<f32, 4>>(%[[VALUE16]]), read<vector<f32, 4>>(%[[VALUE17]]), read<vector<f32, 4>>(%[[VALUE18]]), read<u8>(%[[VALUE19]]), const<i32>(8)), read<vector<f32, 4>>(%[[VALUE18]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_scalar_fma:[0-9]+]] @scalar_fma(%[[VALUE_a_8:[0-9]+]] a: vector<f16, 8> [c="v8h"], %[[VALUE_b_7:[0-9]+]] b: vector<f16, 8> [c="v8h"], %[[VALUE_c_6:[0-9]+]] c: vector<f16, 8> [c="v8h"], %[[VALUE_k_7:[0-9]+]] k: u8) -> vector<f16, 8> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v8h(v8h, v8h, v8h, unsigned char)"] {
// IR-NEXT:         let %[[VALUE20:[0-9]+]]: vector<f16, 8> [synthetic] = read<vector<f16, 8>>(%[[VALUE_a_8]]);
// IR-NEXT:         let %[[VALUE21:[0-9]+]]: vector<f16, 8> [synthetic] = read<vector<f16, 8>>(%[[VALUE_b_7]]);
// IR-NEXT:         let %[[VALUE22:[0-9]+]]: vector<f16, 8> [synthetic] = read<vector<f16, 8>>(%[[VALUE_c_6]]);
// IR-NEXT:         return intrinsic<vector<f16, 8>, slate.vector_select>(const<u8>(1), intrinsic<vector<f16, 8>, slate.vector_select>(and<u8>(read<u8>(%[[VALUE_k_7]]), const<u8>(1)), intrinsic<vector<f16, 8>, llvm.fma>(read<vector<f16, 8>>(%[[VALUE20]]), read<vector<f16, 8>>(%[[VALUE21]]), read<vector<f16, 8>>(%[[VALUE22]])), vector_splat<vector<f16, 8>>(const<f16>(0))), read<vector<f16, 8>>(%[[VALUE20]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_convert:[0-9]+]] @convert(%[[VALUE_a_9:[0-9]+]] a: vector<i32, 16> [c="v16i"], %[[VALUE_pass:[0-9]+]] pass: vector<f16, 32> [c="v32h"], %[[VALUE_k_8:[0-9]+]] k: u32) -> vector<f16, 32> [linkage=external] [target=+avx512fp16] [abi=sysv64(direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v32h(v16i, v32h, unsigned int)"] {
// IR-NEXT:         return intrinsic<vector<f16, 32>, slate.vector_select>(read<u32>(%[[VALUE_k_8]]), int_to_float<vector<f16, 32>>(vector_bit_cast<vector<u16, 32>>(read<vector<i32, 16>>(%[[VALUE_a_9]]) [c="v16i"])), read<vector<f16, 32>>(%[[VALUE_pass]])) [c="v32h"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
