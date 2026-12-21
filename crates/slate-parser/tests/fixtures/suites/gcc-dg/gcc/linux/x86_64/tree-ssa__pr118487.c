/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-forwprop1-details -Wno-psabi" } */
/* { dg-additional-options "-msse2" { target i?86-*-* x86_64-*-* } } */

typedef int vec __attribute__((vector_size(16)));
vec f1_p_v_in, f1_sel00, f1_sel11, f1_sel, f1_v_out_2;
void f1() {
  vec v_1, v_2, v_x, v_y;
  v_1 = __builtin_shuffle(f1_p_v_in, f1_sel00);
  v_2 = __builtin_shuffle(f1_p_v_in, f1_sel11);
  v_x = v_2 - v_1;
  v_y = v_1 + v_2;
  f1_v_out_2 = __builtin_shuffle(v_y, v_x, f1_sel);
}

/* Won't blend because masks (e.g. f1_sel00) are not VECTOR_CSTs.  */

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
// DEFAULT-NEXT:     global %[[VALUE_f1_p_v_in:[0-9]+]] f1_p_v_in: vector<i32, 4> [storage=static] [linkage=external] [c="vec"];
// DEFAULT-NEXT:     global %[[VALUE_f1_sel00:[0-9]+]] f1_sel00: vector<i32, 4> [storage=static] [linkage=external] [c="vec"];
// DEFAULT-NEXT:     global %[[VALUE_f1_sel11:[0-9]+]] f1_sel11: vector<i32, 4> [storage=static] [linkage=external] [c="vec"];
// DEFAULT-NEXT:     global %[[VALUE_f1_sel:[0-9]+]] f1_sel: vector<i32, 4> [storage=static] [linkage=external] [c="vec"];
// DEFAULT-NEXT:     global %[[VALUE_f1_v_out_2:[0-9]+]] f1_v_out_2: vector<i32, 4> [storage=static] [linkage=external] [c="vec"];
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_v_1:[0-9]+]] v_1: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_2:[0-9]+]] v_2: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_x:[0-9]+]] v_x: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         let %[[VALUE_v_y:[0-9]+]] v_y: vector<i32, 4> [storage=automatic] [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_1]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_f1_sel00]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_f1_p_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_f1_sel11]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_f1_p_v_in]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_x]], sub<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_v_y]], add<vector<i32, 4>, elementwise=true, overflow=wrap>(read<vector<i32, 4>>(%[[VALUE_v_1]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_2]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(%[[VALUE_f1_v_out_2]], shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_f1_sel]]) [c="vec"])>(read<vector<i32, 4>>(%[[VALUE_v_y]]) [c="vec"], read<vector<i32, 4>>(%[[VALUE_v_x]]) [c="vec"]) [c="vec"]) [c="vec"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
