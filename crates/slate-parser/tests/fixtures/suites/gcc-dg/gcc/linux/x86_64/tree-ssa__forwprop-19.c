/* { dg-do compile } */
/* { dg-options "-O -fdump-tree-dse1" } */

typedef int vec __attribute__((vector_size (4 * sizeof (int))));
void f (vec *x1, vec *x2)
{
  vec m = { 1, 2, 3, 0 };
  vec n = { 3, 0, 1, 2 };
  vec y = __builtin_shuffle (*x1, *x2, n);
  vec z = __builtin_shuffle (y, m);
  *x1 = z;
}

/* { dg-final { scan-tree-dump-not "VEC_PERM_EXPR" "dse1" } } */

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
// DEFAULT-NEXT:     type @type[[TYPE_vec:[0-9]+]] vec = vector<i32, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x1:[0-9]+]] x1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_x2:[0-9]+]] x2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(0)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_n:[0-9]+]] n: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(3), index1 = const<i32>(0), index2 = const<i32>(1), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_y:[0-9]+]] y: vector<i32, 4> [storage=automatic] = shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_n]]) [c="vec"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_x1]]))) [c="vec"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_x2]]))) [c="vec"]) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_z:[0-9]+]] z: vector<i32, 4> [storage=automatic] = shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_m]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_y]]) [c="vec"]) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_x1]])), read<vector<i32, 4>>(%[[VALUE_z]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
