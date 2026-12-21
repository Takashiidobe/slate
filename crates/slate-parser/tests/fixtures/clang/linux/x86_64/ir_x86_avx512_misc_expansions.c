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
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_v4sf:[0-9]+]] v4sf = vector<f32, 4>;
// IR-NEXT:     type @type[[TYPE_v8sf:[0-9]+]] v8sf = vector<f32, 8>;
// IR-NEXT:     type @type[[TYPE_v8df:[0-9]+]] v8df = vector<f64, 8>;
// IR-NEXT:     type @type[[TYPE_v8di:[0-9]+]] v8di = vector<i64, 8>;
// IR-NEXT:     type @type[[TYPE_v8hi:[0-9]+]] v8hi = vector<i16, 8>;
// IR-NEXT:     type @type[[TYPE_v2di:[0-9]+]] v2di = vector<i64, 2>;
// IR-NEXT:     type @type[[TYPE_v16qi:[0-9]+]] v16qi = vector<i8, 16>;
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vfmaddss3_maskz:[0-9]+]] @__builtin_ia32_vfmaddss3_maskz(%[[VALUE0:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE1:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE2:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE3:[0-9]+]] <unnamed>: u8, %[[VALUE4:[0-9]+]] <unnamed>: i32) -> vector<f32, 4> [linkage=external] [memory=none] [abi=sysv64(direct, direct, direct, scalar, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_scalar_fma:[0-9]+]] @scalar_fma(%[[VALUE_a:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_b:[0-9]+]] b: vector<f32, 4> [c="v4sf"], %[[VALUE_c:[0-9]+]] c: vector<f32, 4> [c="v4sf"], %[[VALUE_k:[0-9]+]] k: u8) -> vector<f32, 4> [linkage=external] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4sf(v4sf, v4sf, v4sf, unsigned char)"] {
// IR-NEXT:         return call<vector<f32, 4>, abi=sysv64(direct, direct, direct, scalar, scalar) -> direct>(%[[VALUE___builtin_ia32_vfmaddss3_maskz]], read<vector<f32, 4>>(%[[VALUE_a]]), read<vector<f32, 4>>(%[[VALUE_b]]), read<vector<f32, 4>>(%[[VALUE_c]]), read<u8>(%[[VALUE_k]]), const<i32>(4)) [c="v4sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vfmsubss3_mask3:[0-9]+]] @__builtin_ia32_vfmsubss3_mask3(%[[VALUE5:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE6:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE7:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE8:[0-9]+]] <unnamed>: u8, %[[VALUE9:[0-9]+]] <unnamed>: i32) -> vector<f32, 4> [linkage=external] [memory=none] [abi=sysv64(direct, direct, direct, scalar, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_scalar_fmsub:[0-9]+]] @scalar_fmsub(%[[VALUE_a_2:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_b_2:[0-9]+]] b: vector<f32, 4> [c="v4sf"], %[[VALUE_c_2:[0-9]+]] c: vector<f32, 4> [c="v4sf"], %[[VALUE_k_2:[0-9]+]] k: u8) -> vector<f32, 4> [linkage=external] [abi=sysv64(direct, direct, direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4sf(v4sf, v4sf, v4sf, unsigned char)"] {
// IR-NEXT:         return call<vector<f32, 4>, abi=sysv64(direct, direct, direct, scalar, scalar) -> direct>(%[[VALUE___builtin_ia32_vfmsubss3_mask3]], read<vector<f32, 4>>(%[[VALUE_a_2]]), read<vector<f32, 4>>(%[[VALUE_b_2]]), read<vector<f32, 4>>(%[[VALUE_c_2]]), read<u8>(%[[VALUE_k_2]]), const<i32>(4)) [c="v4sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_selectss_128:[0-9]+]] @__builtin_ia32_selectss_128(%[[VALUE10:[0-9]+]] <unnamed>: u8, %[[VALUE11:[0-9]+]] <unnamed>: vector<f32, 4>, %[[VALUE12:[0-9]+]] <unnamed>: vector<f32, 4>) -> vector<f32, 4> [linkage=external] [memory=none] [abi=sysv64(scalar, direct, direct) -> direct];
// IR-NEXT:     fn %[[VALUE_scalar_select:[0-9]+]] @scalar_select(%[[VALUE_k_3:[0-9]+]] k: u8, %[[VALUE_a_3:[0-9]+]] a: vector<f32, 4> [c="v4sf"], %[[VALUE_w:[0-9]+]] w: vector<f32, 4> [c="v4sf"]) -> vector<f32, 4> [linkage=external] [abi=sysv64(scalar, direct, direct) -> direct] [fallthrough=ub_if_used] [c="v4sf(unsigned char, v4sf, v4sf)"] {
// IR-NEXT:         return call<vector<f32, 4>, abi=sysv64(scalar, direct, direct) -> direct>(%[[VALUE___builtin_ia32_selectss_128]], read<u8>(%[[VALUE_k_3]]), read<vector<f32, 4>>(%[[VALUE_a_3]]), read<vector<f32, 4>>(%[[VALUE_w]])) [c="v4sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vfmsubaddpd512_mask3:[0-9]+]] @__builtin_ia32_vfmsubaddpd512_mask3(%[[VALUE13:[0-9]+]] <unnamed>: vector<f64, 8>, %[[VALUE14:[0-9]+]] <unnamed>: vector<f64, 8>, %[[VALUE15:[0-9]+]] <unnamed>: vector<f64, 8>, %[[VALUE16:[0-9]+]] <unnamed>: u8, %[[VALUE17:[0-9]+]] <unnamed>: i32) -> vector<f64, 8> [linkage=external] [memory=none] [abi=sysv64(byval<align=64>, byval<align=64>, byval<align=64>, scalar, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_fmsubadd:[0-9]+]] @fmsubadd(%[[VALUE_a_4:[0-9]+]] a: vector<f64, 8> [c="v8df"], %[[VALUE_b_3:[0-9]+]] b: vector<f64, 8> [c="v8df"], %[[VALUE_c_3:[0-9]+]] c: vector<f64, 8> [c="v8df"], %[[VALUE_k_4:[0-9]+]] k: u8) -> vector<f64, 8> [linkage=external] [abi=sysv64(byval<align=64>, byval<align=64>, byval<align=64>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8df(v8df, v8df, v8df, unsigned char)"] {
// IR-NEXT:         return call<vector<f64, 8>, abi=sysv64(byval<align=64>, byval<align=64>, byval<align=64>, scalar, scalar) -> direct>(%[[VALUE___builtin_ia32_vfmsubaddpd512_mask3]], read<vector<f64, 8>>(%[[VALUE_a_4]]), read<vector<f64, 8>>(%[[VALUE_b_3]]), read<vector<f64, 8>>(%[[VALUE_c_3]]), read<u8>(%[[VALUE_k_4]]), const<i32>(4)) [c="v8df"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_cvtuqq2ps512_mask:[0-9]+]] @__builtin_ia32_cvtuqq2ps512_mask(%[[VALUE18:[0-9]+]] <unnamed>: vector<i64, 8>, %[[VALUE19:[0-9]+]] <unnamed>: vector<f32, 8>, %[[VALUE20:[0-9]+]] <unnamed>: u8, %[[VALUE21:[0-9]+]] <unnamed>: i32) -> vector<f32, 8> [linkage=external] [memory=none] [abi=sysv64(byval<align=64>, byval<align=32>, scalar, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_unsigned_to_float:[0-9]+]] @unsigned_to_float(%[[VALUE_a_5:[0-9]+]] a: vector<i64, 8> [c="v8di"], %[[VALUE_w_2:[0-9]+]] w: vector<f32, 8> [c="v8sf"], %[[VALUE_k_5:[0-9]+]] k: u8) -> vector<f32, 8> [linkage=external] [abi=sysv64(byval<align=64>, byval<align=32>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8di, v8sf, unsigned char)"] {
// IR-NEXT:         return call<vector<f32, 8>, abi=sysv64(byval<align=64>, byval<align=32>, scalar, scalar) -> direct>(%[[VALUE___builtin_ia32_cvtuqq2ps512_mask]], read<vector<i64, 8>>(%[[VALUE_a_5]]), read<vector<f32, 8>>(%[[VALUE_w_2]]), read<u8>(%[[VALUE_k_5]]), const<i32>(4)) [c="v8sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vcvtph2ps256_mask:[0-9]+]] @__builtin_ia32_vcvtph2ps256_mask(%[[VALUE22:[0-9]+]] <unnamed>: vector<i16, 8>, %[[VALUE23:[0-9]+]] <unnamed>: vector<f32, 8>, %[[VALUE24:[0-9]+]] <unnamed>: u8) -> vector<f32, 8> [linkage=external] [memory=none] [abi=sysv64(direct, byval<align=32>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_half_to_float:[0-9]+]] @half_to_float(%[[VALUE_a_6:[0-9]+]] a: vector<i16, 8> [c="v8hi"], %[[VALUE_w_3:[0-9]+]] w: vector<f32, 8> [c="v8sf"], %[[VALUE_k_6:[0-9]+]] k: u8) -> vector<f32, 8> [linkage=external] [abi=sysv64(direct, byval<align=32>, scalar) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8hi, v8sf, unsigned char)"] {
// IR-NEXT:         return call<vector<f32, 8>, abi=sysv64(direct, byval<align=32>, scalar) -> direct>(%[[VALUE___builtin_ia32_vcvtph2ps256_mask]], read<vector<i16, 8>>(%[[VALUE_a_6]]), read<vector<f32, 8>>(%[[VALUE_w_3]]), read<u8>(%[[VALUE_k_6]])) [c="v8sf"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vpshufbitqmb128_mask:[0-9]+]] @__builtin_ia32_vpshufbitqmb128_mask(%[[VALUE25:[0-9]+]] <unnamed>: vector<i8, 16>, %[[VALUE26:[0-9]+]] <unnamed>: vector<i8, 16>, %[[VALUE27:[0-9]+]] <unnamed>: u16) -> u16 [linkage=external] [memory=none] [abi=sysv64(direct, direct, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_bitshuffle:[0-9]+]] @bitshuffle(%[[VALUE_a_7:[0-9]+]] a: vector<i8, 16> [c="v16qi"], %[[VALUE_b_4:[0-9]+]] b: vector<i8, 16> [c="v16qi"], %[[VALUE_k_7:[0-9]+]] k: u16) -> u16 [linkage=external] [abi=sysv64(direct, direct, scalar) -> scalar] [fallthrough=ub_if_used] [c="unsigned short(v16qi, v16qi, unsigned short)"] {
// IR-NEXT:         return call<u16, abi=sysv64(direct, direct, scalar) -> scalar>(%[[VALUE___builtin_ia32_vpshufbitqmb128_mask]], read<vector<i8, 16>>(%[[VALUE_a_7]]), read<vector<i8, 16>>(%[[VALUE_b_4]]), read<u16>(%[[VALUE_k_7]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_vp2intersect_q_128:[0-9]+]] @__builtin_ia32_vp2intersect_q_128(%[[VALUE28:[0-9]+]] <unnamed>: vector<i64, 2>, %[[VALUE29:[0-9]+]] <unnamed>: vector<i64, 2>, %[[VALUE30:[0-9]+]] <unnamed>: ptr<u8>, %[[VALUE31:[0-9]+]] <unnamed>: ptr<u8>) -> void [linkage=external] [abi=sysv64(direct, direct, scalar, scalar) -> void];
// IR-NEXT:     fn %[[VALUE_intersect:[0-9]+]] @intersect(%[[VALUE_a_8:[0-9]+]] a: vector<i64, 2> [c="v2di"], %[[VALUE_b_5:[0-9]+]] b: vector<i64, 2> [c="v2di"], %[[VALUE_first:[0-9]+]] first: ptr<u8>, %[[VALUE_second:[0-9]+]] second: ptr<u8>) -> void [linkage=external] [abi=sysv64(direct, direct, scalar, scalar) -> void] [fallthrough=ret_void] [c="void(v2di, v2di, unsigned char *, unsigned char *)"] {
// IR-NEXT:         call<void, abi=sysv64(direct, direct, scalar, scalar) -> void>(%[[VALUE___builtin_ia32_vp2intersect_q_128]], read<vector<i64, 2>>(%[[VALUE_a_8]]), read<vector<i64, 2>>(%[[VALUE_b_5]]), read<ptr<u8>>(%[[VALUE_first]]), read<ptr<u8>>(%[[VALUE_second]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
