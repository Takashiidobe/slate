/* { dg-do compile } */
/* { dg-options "-O -fdump-tree-cddce1 -fno-tree-fre" } */
typedef int v4si __attribute__ ((vector_size (4 * sizeof(int))));

int
test (v4si *x, v4si *y)
{
  v4si m = { 2, 3, 6, 5 };
  v4si z = __builtin_shuffle (*x, *y, m);
  return z[2];
}

/* Optimization in forwprop1, cleanup in cddce1.  */

/* { dg-final { scan-tree-dump-not "VEC_PERM_EXPR" "cddce1" } } */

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
// DEFAULT-NEXT:     fn %[[VALUE_test:[0-9]+]] @test(%[[VALUE_x:[0-9]+]] x: ptr<vector<i32, 4>> [c="v4si *"], %[[VALUE_y:[0-9]+]] y: ptr<vector<i32, 4>> [c="v4si *"]) -> i32 [linkage=external] [fallthrough=ub_if_used] [c="int(v4si *, v4si *)"] {
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(2), index1 = const<i32>(3), index2 = const<i32>(6), index3 = const<i32>(5)) [c="v4si"];
// DEFAULT-NEXT:         let %[[VALUE_z:[0-9]+]] z: vector<i32, 4> [storage=automatic] = shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_m]]) [c="v4si"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_x]]))) [c="v4si"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_y]]))) [c="v4si"]) [c="v4si"] [c="v4si"];
// DEFAULT-NEXT:         return read<i32>(lane(%[[VALUE_z]], const<i32>(2)));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
