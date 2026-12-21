/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-forwprop1-details -Wno-psabi" } */
/* { dg-additional-options "-msse2" { target i?86-*-* x86_64-*-* } } */

typedef int vec __attribute__((vector_size (4 * sizeof (float))));

void f1 (vec *p_v_in, vec *p_v_out_1, vec *p_v_out_2)
{
  vec sel00 = { 1, 1, 3, 3 };
  vec sel01 = { 0, 0, 2, 2 };
  vec sel10 = { 3, 3, 2, 2 };
  vec sel11 = { 1, 1, 0, 0 };
  vec sel = { 0, 1, 6, 7 };
  vec v_1, v_2, v_x, v_y, v_out_1, v_out_2;
  vec v_in = *p_v_in;

  /* First vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in, v_in, sel00);
  v_2 = __builtin_shuffle (v_in, v_in, sel01);
  v_x = v_2 - v_1;
  v_y = v_1 + v_2;
  v_out_1 = __builtin_shuffle (v_y, v_x, sel);

  /* Second vec perm sequence.  */
  v_1 = __builtin_shuffle (v_in, v_in, sel10);
  v_2 = __builtin_shuffle (v_in, v_in, sel11);
  v_x = v_2 - v_1;
  v_y = v_1 + v_2;
  v_out_2 = __builtin_shuffle (v_y, v_x, sel);

  *p_v_out_1 = v_out_1;
  *p_v_out_2 = v_out_2;
}

/* { dg-final { scan-tree-dump "Vec perm simplify sequences have been blended" "forwprop1" { target { aarch64*-*-* i?86-*-* x86_64-*-* } } } } */
/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 0, 0, 6, 6 }" "forwprop1" { target { aarch64*-*-* i?86-*-* x86_64-*-* } } } } */
/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 1, 1, 7, 7 }" "forwprop1" { target { aarch64*-*-* i?86-*-* x86_64-*-* } } } } */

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
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(%[[VALUE_p_v_in:[0-9]+]] p_v_in: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_1:[0-9]+]] p_v_out_1: ptr<vector<i32, 4>> [c="vec *"], %[[VALUE_p_v_out_2:[0-9]+]] p_v_out_2: ptr<vector<i32, 4>> [c="vec *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vec *, vec *, vec *)"] {
// DEFAULT-NEXT:         let %[[VALUE_sel00:[0-9]+]] sel00: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(1), index2 = const<i32>(3), index3 = const<i32>(3)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel01:[0-9]+]] sel01: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(0), index2 = const<i32>(2), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel10:[0-9]+]] sel10: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(3), index1 = const<i32>(3), index2 = const<i32>(2), index3 = const<i32>(2)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel11:[0-9]+]] sel11: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(1), index2 = const<i32>(0), index3 = const<i32>(0)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_sel:[0-9]+]] sel: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(1), index2 = const<i32>(6), index3 = const<i32>(7)) [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_1:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_1:[0-9]+]] v_out_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_out_2:[0-9]+]] v_out_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_in:[0-9]+]] v_in: vector<i32, 4> [storage=automatic] = read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_in]]))) [c="vec"] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel00]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel01]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel10]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel11]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_out_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_1]])), read<vector<i32, 4>>(%[[VALUE_v_out_1]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_v_out_2]])), read<vector<i32, 4>>(%[[VALUE_v_out_2]]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
