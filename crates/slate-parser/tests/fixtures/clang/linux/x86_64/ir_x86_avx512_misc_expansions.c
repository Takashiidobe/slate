// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

typedef float v4sf __attribute__((vector_size(16)));
typedef float v8sf __attribute__((vector_size(32)));
typedef double v8df __attribute__((vector_size(64)));
typedef long long v8di __attribute__((vector_size(64)));
typedef short v8hi __attribute__((vector_size(16)));
typedef long long v2di __attribute__((vector_size(16)));
typedef char v16qi __attribute__((vector_size(16)));

v4sf scalar_fma(v4sf a, v4sf b, v4sf c, unsigned char k) {
  return __builtin_ia32_vfmaddss3_maskz(a, b, c, k, 4);
}

v4sf scalar_fmsub(v4sf a, v4sf b, v4sf c, unsigned char k) {
  return __builtin_ia32_vfmsubss3_mask3(a, b, c, k, 4);
}

v4sf scalar_select(unsigned char k, v4sf a, v4sf w) {
  return __builtin_ia32_selectss_128(k, a, w);
}

v8df fmsubadd(v8df a, v8df b, v8df c, unsigned char k) {
  return __builtin_ia32_vfmsubaddpd512_mask3(a, b, c, k, 4);
}

v8sf unsigned_to_float(v8di a, v8sf w, unsigned char k) {
  return __builtin_ia32_cvtuqq2ps512_mask(a, w, k, 4);
}

v8sf half_to_float(v8hi a, v8sf w, unsigned char k) {
  return __builtin_ia32_vcvtph2ps256_mask(a, w, k);
}

unsigned short bitshuffle(v16qi a, v16qi b, unsigned short k) {
  return __builtin_ia32_vpshufbitqmb128_mask(a, b, k);
}

void intersect(v2di a, v2di b, unsigned char *first, unsigned char *second) {
  __builtin_ia32_vp2intersect_q_128(a, b, first, second);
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
// IR-NEXT:     type @type[[TYPE_v4sf:[0-9]+]] v4sf = vector<f32, 4>;
// IR-NEXT:     type @type[[TYPE_v8sf:[0-9]+]] v8sf = vector<f32, 8>;
// IR-NEXT:     type @type[[TYPE_v8df:[0-9]+]] v8df = vector<f64, 8>;
// IR-NEXT:     type @type[[TYPE_v8di:[0-9]+]] v8di = vector<i64, 8>;
// IR-NEXT:     type @type[[TYPE_v8hi:[0-9]+]] v8hi = vector<i16, 8>;
// IR-NEXT:     type @type[[TYPE_v2di:[0-9]+]] v2di = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE_v16qi:[0-9]+]] v16qi = vector<i8, 16>;
// IR-NEXT:     fn %[[VALUE_scalar_fma:[0-9]+]] @scalar_fma(%[[VALUE_a:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_b:[0-9]+]] b: vector<f32, 4> [c="v4sf"], %[[VALUE_c:[0-9]+]] c: vector<f32, 4> [c="v4sf"], %[[VALUE_k:[0-9]+]] k: u8) -> vector<f32, 4> [linkage=external] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4sf(v4sf, v4sf, v4sf, unsigned char)"] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_a]]);
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_b]]);
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_c]]);
// IR-NEXT:         return intrinsic<vector<f32, 4>, slate.vector_select>(const<u8>(1), intrinsic<vector<f32, 4>, slate.vector_select>(and<u8>(read<u8>(%[[VALUE_k]]), const<u8>(1)), intrinsic<vector<f32, 4>, llvm.fma>(read<vector<f32, 4>>(%[[VALUE0]]), read<vector<f32, 4>>(%[[VALUE1]]), read<vector<f32, 4>>(%[[VALUE2]])), vector_splat<vector<f32, 4>>(const<f32>(0.0))), read<vector<f32, 4>>(%[[VALUE0]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_scalar_fmsub:[0-9]+]] @scalar_fmsub(%[[VALUE_a_2:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_b_2:[0-9]+]] b: vector<f32, 4> [c="v4sf"], %[[VALUE_c_2:[0-9]+]] c: vector<f32, 4> [c="v4sf"], %[[VALUE_k_2:[0-9]+]] k: u8) -> vector<f32, 4> [linkage=external] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4sf(v4sf, v4sf, v4sf, unsigned char)"] {
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_a_2]]);
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_b_2]]);
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: vector<f32, 4> [synthetic] = read<vector<f32, 4>>(%[[VALUE_c_2]]);
// IR-NEXT:         return intrinsic<vector<f32, 4>, slate.vector_select>(and<u8>(read<u8>(%[[VALUE_k_2]]), const<u8>(1)), intrinsic<vector<f32, 4>, llvm.fma>(read<vector<f32, 4>>(%[[VALUE3]]), read<vector<f32, 4>>(%[[VALUE4]]), neg<vector<f32, 4>>(read<vector<f32, 4>>(%[[VALUE5]]))), read<vector<f32, 4>>(%[[VALUE5]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_scalar_select:[0-9]+]] @scalar_select(%[[VALUE_k_3:[0-9]+]] k: u8, %[[VALUE_a_3:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_w:[0-9]+]] w: vector<f32, 4> [c="v4sf"]) -> vector<f32, 4> [linkage=external] [abi=sysv64(scalar, direct, direct) -> direct] [fallthrough=ub_if_used] [c="v4sf(unsigned char, v4sf, v4sf)"] {
// IR-NEXT:         return intrinsic<vector<f32, 4>, slate.vector_select>(or<u8>(read<u8>(%[[VALUE_k_3]]), const<u8>(254)), read<vector<f32, 4>>(%[[VALUE_a_3]]), read<vector<f32, 4>>(%[[VALUE_w]])) [c="v4sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_fmsubadd:[0-9]+]] @fmsubadd(%[[VALUE_a_4:[0-9]+]] a: vector<f64, 8> [c="v8df"], %[[VALUE_b_3:[0-9]+]] b: vector<f64, 8> [c="v8df"], %[[VALUE_c_3:[0-9]+]] c: vector<f64, 8> [c="v8df"], %[[VALUE_k_4:[0-9]+]] k: u8) -> vector<f64, 8> [linkage=external] [abi=sysv64(byval<align=64>, byval<align=64>, byval<align=64>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8df(v8df, v8df, v8df, unsigned char)"] {
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: vector<f64, 8> [synthetic] = read<vector<f64, 8>>(%[[VALUE_a_4]]);
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: vector<f64, 8> [synthetic] = read<vector<f64, 8>>(%[[VALUE_b_3]]);
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: vector<f64, 8> [synthetic] = read<vector<f64, 8>>(%[[VALUE_c_3]]);
// IR-NEXT:         return intrinsic<vector<f64, 8>, slate.vector_select>(read<u8>(%[[VALUE_k_4]]), intrinsic<vector<f64, 8>, llvm.x86.avx512.vfmaddsub.pd.512>(read<vector<f64, 8>>(%[[VALUE6]]), read<vector<f64, 8>>(%[[VALUE7]]), neg<vector<f64, 8>>(read<vector<f64, 8>>(%[[VALUE8]])), const<i32>(4)), read<vector<f64, 8>>(%[[VALUE8]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_unsigned_to_float:[0-9]+]] @unsigned_to_float(%[[VALUE_a_5:[0-9]+]] a: vector<i64, 8> [c="v8di"], %[[VALUE_w_2:[0-9]+]] w: vector<f32, 8> [c="v8sf"], %[[VALUE_k_5:[0-9]+]] k: u8) -> vector<f32, 8> [linkage=external] [abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8di, v8sf, unsigned char)"] {
// IR-NEXT:         return intrinsic<vector<f32, 8>, slate.vector_select>(read<u8>(%[[VALUE_k_5]]), int_to_float<vector<f32, 8>>(vector_bit_cast<vector<u64, 8>>(read<vector<i64, 8>>(%[[VALUE_a_5]]))), read<vector<f32, 8>>(%[[VALUE_w_2]])) [c="v8sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_half_to_float:[0-9]+]] @half_to_float(%[[VALUE_a_6:[0-9]+]] a: vector<i16, 8> [c="v8hi"], %[[VALUE_w_3:[0-9]+]] w: vector<f32, 8> [c="v8sf"], %[[VALUE_k_6:[0-9]+]] k: u8) -> vector<f32, 8> [linkage=external] [abi=sysv64(direct, byval<align=32>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8hi, v8sf, unsigned char)"] {
// IR-NEXT:         return intrinsic<vector<f32, 8>, slate.vector_select>(read<u8>(%[[VALUE_k_6]]), float_widen<vector<f32, 8>>(vector_bit_cast<vector<f16, 8>>(read<vector<i16, 8>>(%[[VALUE_a_6]]))), read<vector<f32, 8>>(%[[VALUE_w_3]])) [c="v8sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_bitshuffle:[0-9]+]] @bitshuffle(%[[VALUE_a_7:[0-9]+]] a: vector<i8, 16> [c="v16qi"], %[[VALUE_b_4:[0-9]+]] b: vector<i8, 16> [c="v16qi"], %[[VALUE_k_7:[0-9]+]] k: u16) -> u16 [linkage=external] [abi=sysv64(direct, direct, scalar) -> scalar] [fallthrough=ub_if_used] [c="unsigned short(v16qi, v16qi, unsigned short)"] {
// IR-NEXT:         return and<u16>(intrinsic<u16, llvm.x86.avx512.vpshufbitqmb.128>(read<vector<i8, 16>>(%[[VALUE_a_7]]), read<vector<i8, 16>>(%[[VALUE_b_4]])), read<u16>(%[[VALUE_k_7]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_intersect:[0-9]+]] @intersect(%[[VALUE_a_8:[0-9]+]] a: vector<i64, 2> [c="v2di"], %[[VALUE_b_5:[0-9]+]] b: vector<i64, 2> [c="v2di"], %[[VALUE_first:[0-9]+]] first: ptr<u8>, %[[VALUE_second:[0-9]+]] second: ptr<u8>) -> void [linkage=external] [abi=sysv64(direct, direct, scalar, scalar) -> void] [fallthrough=ret_void] [c="void(v2di, v2di, unsigned char *, unsigned char *)"] {
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: vector<i64, 2> [synthetic] = read<vector<i64, 2>>(%[[VALUE_a_8]]);
// IR-NEXT:         let %[[VALUE10:[0-9]+]]: vector<i64, 2> [synthetic] = read<vector<i64, 2>>(%[[VALUE_b_5]]);
// IR-NEXT:         write<u8>(deref(read<ptr<u8>>(%[[VALUE_first]])), or<u8>(intrinsic<u8, slate.vector_sign_bitmask>(eq<vector<i64, 2>, result=vector<i64, 2>>(read<vector<i64, 2>>(%[[VALUE9]]), shuffle<vector<i64, 2>, mask=[0, 1]>(read<vector<i64, 2>>(%[[VALUE10]])))), intrinsic<u8, slate.vector_sign_bitmask>(eq<vector<i64, 2>, result=vector<i64, 2>>(read<vector<i64, 2>>(%[[VALUE9]]), shuffle<vector<i64, 2>, mask=[1, 0]>(read<vector<i64, 2>>(%[[VALUE10]]))))));
// IR-NEXT:         write<u8>(deref(read<ptr<u8>>(%[[VALUE_second]])), or<u8>(intrinsic<u8, slate.vector_sign_bitmask>(eq<vector<i64, 2>, result=vector<i64, 2>>(read<vector<i64, 2>>(%[[VALUE10]]), shuffle<vector<i64, 2>, mask=[0, 1]>(read<vector<i64, 2>>(%[[VALUE9]])))), intrinsic<u8, slate.vector_sign_bitmask>(eq<vector<i64, 2>, result=vector<i64, 2>>(read<vector<i64, 2>>(%[[VALUE10]]), shuffle<vector<i64, 2>, mask=[1, 0]>(read<vector<i64, 2>>(%[[VALUE9]]))))));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
