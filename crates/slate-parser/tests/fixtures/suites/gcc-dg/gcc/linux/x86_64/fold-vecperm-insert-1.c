/* { dg-do compile { target aarch64*-*-* arm*-*-* x86_64-*-* } } */
/* { dg-require-effective-target arm_neon_ok { target arm*-*-* } } */
/* { dg-options "-O2 -fdump-tree-forwprop3" } */
/* { dg-add-options arm_neon } */

typedef int __attribute__((vector_size(16))) v4si;

/* Shift vector v by one element and insert the value val.  The vector shift
   typically requires a zero vector operand in VEC_PERM_EXPR, but it can be
   optimized away in this case.  */

v4si shift_and_insert (v4si v, int val)
{
  v4si zero = { 0, 0, 0, 0 };
  v4si sel = { 1, 2, 3, 4 };
  v4si shifted = __builtin_shuffle (v, zero, sel);
  shifted[3] = val;
  return shifted;
}

/* { dg-final { scan-tree-dump-times "VEC_PERM_EXPR.*v_\[0-9\]+.*v_\[0-9\]+" 1 "forwprop3" } } */

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu23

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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE_v4si:[0-9]+]] v4si = vector<i32, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_shift_and_insert:[0-9]+]] @shift_and_insert(%[[VALUE_v:[0-9]+]] v: vector<i32, 4> [c="v4si"], %[[VALUE_val:[0-9]+]] val: i32) -> vector<i32, 4> [linkage=external] [abi=sysv64(direct, scalar) -> direct] [fallthrough=ub_if_used] [c="v4si(v4si, int)"] {
// DEFAULT-NEXT:         let %[[VALUE_zero:[0-9]+]] zero: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(0), index2 = const<i32>(0), index3 = const<i32>(0)) [c="v4si"];
// DEFAULT-NEXT:         let %[[VALUE_sel:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(4)) [c="v4si"];
// DEFAULT-NEXT:         let %[[VALUE_shifted:[0-9]+]] shifted: vector<i32, 4> [storage=automatic] = shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="v4si"])>(read<vector<i32, 4>>(%[[VALUE_v]]) [c="v4si"], read<vector<i32, 4>>(%[[VALUE_zero]]) [c="v4si"]) [c="v4si"] [c="v4si"];
// DEFAULT-NEXT:         write<i32>(lane(%[[VALUE_shifted]], const<i32>(3)), read<i32>(%[[VALUE_val]]));
// DEFAULT-NEXT:         return read<vector<i32, 4>>(%[[VALUE_shifted]]) [c="v4si"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
