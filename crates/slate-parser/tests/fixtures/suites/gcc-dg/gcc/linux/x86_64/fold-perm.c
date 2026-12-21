/* { dg-do compile } */
/* { dg-options "-O -fdump-tree-fre1" } */

typedef int veci __attribute__ ((vector_size (4 * sizeof (int))));

void fun (veci *f, veci *g, veci *h, veci *i)
{
  veci m = { 7, 7, 4, 6 };
  veci n = { 0, 1, 2, 3 };
  veci p = { 1, 1, 7, 6 };
  *i = __builtin_shuffle (*i,  p, m);
  *h = __builtin_shuffle (*h, *h, p);
  *g = __builtin_shuffle (*f, *g, m);
  *f = __builtin_shuffle (*f, *g, n);
}

/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 3, 3, 0, 2 }" "fre1" } } */
/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 1, 1, 3, 2 }" "fre1" } } */
/* { dg-final { scan-tree-dump-times "VEC_PERM_EXPR" 2 "fre1" } } */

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
// DEFAULT-NEXT:     type @type[[TYPE_veci:[0-9]+]] veci = vector<i32, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_fun:[0-9]+]] @fun(%[[VALUE_f:[0-9]+]] f: ptr<vector<i32, 4>> [c="veci *"], %[[VALUE_g:[0-9]+]] g: ptr<vector<i32, 4>> [c="veci *"], %[[VALUE_h:[0-9]+]] h: ptr<vector<i32, 4>> [c="veci *"], %[[VALUE_i:[0-9]+]] i: ptr<vector<i32, 4>> [c="veci *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(veci *, veci *, veci *, veci *)"] {
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(7), index1 = const<i32>(7), index2 = const<i32>(4), index3 = const<i32>(6)) [c="veci"];
// DEFAULT-NEXT:         let %[[VALUE_n:[0-9]+]] n: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(2), index3 = const<i32>(3)) [c="veci"];
// DEFAULT-NEXT:         let %[[VALUE_p:[0-9]+]] p: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(1), index2 = const<i32>(7), index3 = const<i32>(6)) [c="veci"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_i]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_m]]) [c="veci"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_i]]))) [c="veci"], read<vector<i32, 4>>(%[[VALUE_p]]) [c="veci"]) [c="veci"]) [c="veci"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_h]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_p]]) [c="veci"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_h]]))) [c="veci"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_h]]))) [c="veci"]) [c="veci"]) [c="veci"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_g]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_m]]) [c="veci"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_f]]))) [c="veci"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_g]]))) [c="veci"]) [c="veci"]) [c="veci"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_f]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_n]]) [c="veci"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_f]]))) [c="veci"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_g]]))) [c="veci"]) [c="veci"]) [c="veci"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
