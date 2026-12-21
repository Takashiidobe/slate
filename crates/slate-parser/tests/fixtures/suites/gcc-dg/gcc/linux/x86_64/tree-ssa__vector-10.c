/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-forwprop1-details -Wno-psabi" } */
/* { dg-additional-options "-msse2" { target i?86-*-* x86_64-*-* } } */

typedef int vec __attribute__((vector_size (4 * sizeof (int))));

void f1 (vec *p_v_in_1, vec *p_v_in_2, vec *p_v_out_1, vec *p_v_out_2)
{
  vec sel0 = { 0, 2, 0, 2 };
  vec sel1 = { 1, 3, 1, 3 };
  vec sel = { 0, 1, 6, 7 };
  vec v_1, v_2, v_x, v_y, v_out_1, v_out_2;
  vec v_in_1 = *p_v_in_1;
  vec v_in_2;

  /* First vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_1, v_in_1, sel0);
  v_2 = __builtin_shuffle (v_in_1, v_in_1, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_1 = __builtin_shuffle (v_x, v_y, sel);

  /* Won't blend because v_in_2 is defined after v_1 above.  */
  v_in_2 = *p_v_in_2;
  /* Second vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_2, v_in_2, sel0);
  v_2 = __builtin_shuffle (v_in_2, v_in_2, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_2 = __builtin_shuffle (v_x, v_y, sel);

  *p_v_out_1 = v_out_1;
  *p_v_out_2 = v_out_2;
}

void f2 (vec *p_v_in_1, vec *p_v_in_2, vec *p_v_out_1, vec *p_v_out_2)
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
  /* Won't blend because of this store between the sequences.  */
  *p_v_out_1 = v_out_1;

  /* Second vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_2, v_in_2, sel0);
  v_2 = __builtin_shuffle (v_in_2, v_in_2, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_2 = __builtin_shuffle (v_x, v_y, sel);

  *p_v_out_2 = v_out_2;
}

void f3 (vec *p_v_in_1, vec *p_v_in_2, vec *p_v_out_1, vec *p_v_out_2)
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
  /* Won't blend because v_2 is RHS1 here.  */
  v_y = v_2 - v_1;
  v_out_2 = __builtin_shuffle (v_x, v_y, sel);

  *p_v_out_1 = v_out_1;
  *p_v_out_2 = v_out_2;
}

extern vec foo (vec v);
void f4 (vec *p_v_in_1, vec *p_v_out_1, vec *p_v_out_2)
{
  vec sel0 = { 0, 2, 0, 2 };
  vec sel1 = { 1, 3, 1, 3 };
  vec sel = { 0, 1, 6, 7 };
  vec v_1, v_2, v_x, v_y, v_out_1, v_out_2;
  vec v_in_1 = *p_v_in_1;
  vec v_in_2;

  /* First vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_1, v_in_1, sel0);
  v_2 = __builtin_shuffle (v_in_1, v_in_1, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_1 = __builtin_shuffle (v_x, v_y, sel);

  /* Won't blend because of dependency.  */
  v_in_2 = foo (v_out_1);

  /* Second vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in_2, v_in_2, sel0);
  v_2 = __builtin_shuffle (v_in_2, v_in_2, sel1);
  v_x = v_1 + v_2;
  v_y = v_1 - v_2;
  v_out_2 = __builtin_shuffle (v_x, v_y, sel);

  *p_v_out_1 = v_out_1;
  *p_v_out_2 = v_out_2;
}

/* { dg-final { scan-tree-dump-not "Vec perm simplify sequences have been merged" "forwprop1" } } */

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
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(%[[VALUE_p_v_in_1:[0-9]+]] p_v_in_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_in_2:[0-9]+]] p_v_in_2: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *, vec *)"] {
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
// DEFAULT-NEXT:         let %[[VALUE_v_in_2:[0-9]+]] v_in_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_in_2]], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_2]]))) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1]])), read<vector<i32, 4>>(%[[VALUE_v_out_1]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2]])), read<vector<i32, 4>>(%[[VALUE_v_out_2]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(%[[VALUE_p_v_in_1_2:[0-9]+]] p_v_in_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_in_2_2:[0-9]+]] p_v_in_2: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1_2:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2_2:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_sel0_2:[0-9]+]] sel0: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2), index2 = const<i32>(0), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel1_2:[0-9]+]] sel1: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(3), index2 = const<i32>(1), index3 = const<i32>(3)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel_2:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(6), index3 = const<i32>(7)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_1_2:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2_2:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x_2:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y_2:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_1_2:[0-9]+]] v_out_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_2_2:[0-9]+]] v_out_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_1_2:[0-9]+]] v_in_1: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_1_2]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_2_2:[0-9]+]] v_in_2: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_2_2]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_2]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_2]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1_2]])), read<vector<i32, 4>>(%[[VALUE_v_out_1_2]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_2]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_2]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_2]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2_2]])), read<vector<i32, 4>>(%[[VALUE_v_out_2_2]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE_p_v_in_1_3:[0-9]+]] p_v_in_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_in_2_3:[0-9]+]] p_v_in_2: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1_3:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2_3:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_sel0_3:[0-9]+]] sel0: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2), index2 = const<i32>(0), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel1_3:[0-9]+]] sel1: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(3), index2 = const<i32>(1), index3 = const<i32>(3)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel_3:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(6), index3 = const<i32>(7)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_1_3:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2_3:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x_3:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y_3:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_1_3:[0-9]+]] v_out_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_2_3:[0-9]+]] v_out_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_1_3:[0-9]+]] v_in_1: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_1_3]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_2_3:[0-9]+]] v_in_2: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_2_3]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_3]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_3]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_3]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_3]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_2_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_1_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2_3]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_3]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_3]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_3]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1_3]])), read<vector<i32, 4>>(%[[VALUE_v_out_1_3]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2_3]])), read<vector<i32, 4>>(%[[VALUE_v_out_2_3]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_v:[0-9]+]] v: vector<i32, 4> [c="vec"]) -> vector<i32, 4> [linkage=external] [abi=sysv64(direct) -> direct] [c="vec(vec)"];
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(%[[VALUE_p_v_in_1_4:[0-9]+]] p_v_in_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1_4:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2_4:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_sel0_4:[0-9]+]] sel0: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2), index2 = const<i32>(0), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel1_4:[0-9]+]] sel1: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(3), index2 = const<i32>(1), index3 = const<i32>(3)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel_4:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(6), index3 = const<i32>(7)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_1_4:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2_4:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x_4:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y_4:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_1_4:[0-9]+]] v_out_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_2_4:[0-9]+]] v_out_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_1_4:[0-9]+]] v_in_1: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in_1_4]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in_2_4:[0-9]+]] v_in_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_1_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_4]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_4]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_in_2_4]], call<vector<i32, 4>, signature=fn(vector<i32, 4>) -> vector<i32, 4>, abi=sysv64(direct) -> direct>(%[[VALUE_foo]], read<vector<i32, 4>>(%[[VALUE_v_out_1_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel1_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in_2_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x_4]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y_4]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2_4]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel_4]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_x_4]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_y_4]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1_4]])), read<vector<i32, 4>>(%[[VALUE_v_out_1_4]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2_4]])), read<vector<i32, 4>>(%[[VALUE_v_out_2_4]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
