// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

typedef float v4sf __attribute__((vector_size(16)));
typedef double v2df __attribute__((vector_size(16)));
typedef int v16si __attribute__((vector_size(64)));

v16si aligned_load(const v16si *p, v16si src, unsigned short k) {
  return __builtin_ia32_movdqa32load512_mask(p, src, k);
}

void scalar_store(v2df *p, v2df v, unsigned char k) {
  __builtin_ia32_storesd128_mask(p, v, k & 1);
}

void stream(float *p, v4sf v) {
  __builtin_ia32_movntss(p, v);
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
// IR-NEXT:     type @type[[TYPE_v2df:[0-9]+]] v2df = vector<f64, 2>;
// IR-NEXT:     type @type[[TYPE_v16si:[0-9]+]] v16si = vector<i32, 16>;
// IR-NEXT:     fn %[[VALUE___builtin_ia32_movdqa32load512_mask:[0-9]+]] @__builtin_ia32_movdqa32load512_mask(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const vector<i32, 16>>, %[[VALUE1:[0-9]+]] <unnamed>: vector<i32, 16>, %[[VALUE2:[0-9]+]] <unnamed>: u16) -> vector<i32, 16> [linkage=external] [abi=sysv64(scalar, byval<align=64>, scalar) -> direct];
// IR-NEXT:     fn %[[VALUE_aligned_load:[0-9]+]] @aligned_load(%[[VALUE_p:[0-9]+]] p: ptr<const vector<i32, 16>> [c="const v16si *"], %[[VALUE_src:[0-9]+]] src: vector<i32, 16> [c="v16si"], %[[VALUE_k:[0-9]+]] k: u16) -> vector<i32, 16> [linkage=external] [abi=sysv64(scalar, byval<align=64>, scalar) -> direct] [fallthrough=ub_if_used] [c="v16si(const v16si *, v16si, unsigned short)"] {
// IR-NEXT:         return call<vector<i32, 16>, abi=sysv64(scalar, byval<align=64>, scalar) -> direct>(%[[VALUE___builtin_ia32_movdqa32load512_mask]], read<ptr<const vector<i32, 16>>>(%[[VALUE_p]]), read<vector<i32, 16>>(%[[VALUE_src]]), read<u16>(%[[VALUE_k]])) [c="v16si"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_storesd128_mask:[0-9]+]] @__builtin_ia32_storesd128_mask(%[[VALUE3:[0-9]+]] <unnamed>: ptr<vector<f64, 2>>, %[[VALUE4:[0-9]+]] <unnamed>: vector<f64, 2>, %[[VALUE5:[0-9]+]] <unnamed>: u8) -> void [linkage=external] [abi=sysv64(scalar, direct, scalar) -> void];
// IR-NEXT:     fn %[[VALUE_scalar_store:[0-9]+]] @scalar_store(%[[VALUE_p_2:[0-9]+]] p: ptr<vector<f64, 2>> [c="v2df *"], %[[VALUE_v:[0-9]+]] v: vector<f64, 2> [c="v2df"], %[[VALUE_k_2:[0-9]+]] k: u8) -> void [linkage=external] [abi=sysv64(scalar, direct, scalar) -> void] [fallthrough=ret_void] [c="void(v2df *, v2df, unsigned char)"] {
// IR-NEXT:         call<void, abi=sysv64(scalar, direct, scalar) -> void>(%[[VALUE___builtin_ia32_storesd128_mask]], read<ptr<vector<f64, 2>>>(%[[VALUE_p_2]]), read<vector<f64, 2>>(%[[VALUE_v]]), reinterpret<u8>(truncate<i8>(and<i32>(reinterpret<i32>(widen<u32>(read<u8>(%[[VALUE_k_2]]))), const<i32>(1)))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_movntss:[0-9]+]] @__builtin_ia32_movntss(%[[VALUE6:[0-9]+]] <unnamed>: ptr<f32>, %[[VALUE7:[0-9]+]] <unnamed>: vector<f32, 4>) -> void [linkage=external] [abi=sysv64(scalar, direct) -> void];
// IR-NEXT:     fn %[[VALUE_stream:[0-9]+]] @stream(%[[VALUE_p_3:[0-9]+]] p: ptr<f32>, %[[VALUE_v_2:[0-9]+]] v: vector<f32, 4> [c="v4sf"]) -> void [linkage=external] [abi=sysv64(scalar, direct) -> void] [fallthrough=ret_void] [c="void(float *, v4sf)"] {
// IR-NEXT:         call<void, abi=sysv64(scalar, direct) -> void>(%[[VALUE___builtin_ia32_movntss]], read<ptr<f32>>(%[[VALUE_p_3]]), read<vector<f32, 4>>(%[[VALUE_v_2]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
