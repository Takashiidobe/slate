/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-forwprop1-details" } */
/* { dg-additional-options "-msse2" { target i?86-*-* x86_64-*-* } } */

typedef int vec __attribute__((vector_size (4 * sizeof (int))));

void f (vec *p_v_in_1, vec *p_v_in_2, vec *p_v_out_1, vec *p_v_out_2)
{
  vec sel0 = { 0, 2, 0, 2 };
  vec sel1 = { 1, 3, 1, 3 };
  vec sel = { 0, 1, 6, 7 };
  vec v_1, v_2, v_x, v_y, v_out_1, v_out_2;
  vec v_in_1 = *p_v_in_1;
  vec v_in_2 = *p_v_in_2;

  /* First vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_1, v_in_1, sel0);
  v_2 = __builtin_shuffle (v_in_1, v_in_1, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_1 = __builtin_shuffle (v_x, v_y, sel);

  /* Second vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_2, v_in_2, sel0);
  v_2 = __builtin_shuffle (v_in_2, v_in_2, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_2 = __builtin_shuffle (v_x, v_y, sel);

  *p_v_out_1 = v_out_1;
  *p_v_out_2 = v_out_2;
}

/* { dg-final { scan-tree-dump "Vec perm simplify sequences have been blended" "forwprop1" { target { aarch64*-*-* i?86-*-* x86_64-*-* } } } } */
/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 2, 3, 6, 7 }" "forwprop1" { target { aarch64*-*-* i?86-*-* x86_64-*-* } } } } */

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
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_p_v_in_1:[0-9]+]] p_v_in_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_in_2:[0-9]+]] p_v_in_2: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_sel0:[0-9]+]] sel0: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2), index2 = const<i32>(0), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel1:[0-9]+]] sel1: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(3), index2 = const<i32>(1), index3 = const<i32>(3)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(6), index3 = const<i32>(7)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_1:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_1:[0-9]+]] v_out_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_2:[0-9]+]] v_out_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_1:[0-9]+]] v_in_1: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_1]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_2:[0-9]+]] v_in_2: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_2]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1]])), read<vector<i32, 4>>(%[[VALUE_v_out_1]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2]])), read<vector<i32, 4>>(%[[VALUE_v_out_2]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
