/* { dg-do compile } */
/* { dg-options "-O -fdump-tree-dse1 -Wno-psabi" } */
/* { dg-additional-options "--param=riscv-two-source-permutes" { target riscv*-*-* } } */

typedef int veci __attribute__ ((vector_size (4 * sizeof (int))));

void fun (veci a, veci b, veci *i)
{
  veci c = __builtin_shuffle (a, b, __extension__ (veci) {1, 4, 2, 7});
  *i = __builtin_shuffle (c, __extension__ (veci) { 7, 2, 1, 5 });
}

/* { dg-final { scan-tree-dump "VEC_PERM_EXPR.*{ 3, 6, 0, 0 }" "dse1" } } */
/* { dg-final { scan-tree-dump-times "VEC_PERM_EXPR" 1 "dse1" } } */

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
// DEFAULT-NEXT:     fn %[[VALUE_fun:[0-9]+]] @fun(%[[VALUE_a:[0-9]+]] a: vector<i32, 4> [c="veci"], %[[VALUE_b:[0-9]+]] b: vector<i32, 4> [c="veci"], %[[VALUE_i:[0-9]+]] i: ptr<vector<i32, 4>> [c="veci *"]) -> void [linkage=external] [abi=sysv64(direct, direct, scalar) -> void] [fallthrough=ret_void] [c="void(veci, veci, veci *)"] {
// DEFAULT-NEXT:         let %[[VALUE_c:[0-9]+]] c: vector<i32, 4> [storage=automatic] = shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(4), index2 = const<i32>(2), index3 = const<i32>(7))) [c="veci"])>(read<vector<i32, 4>>(%[[VALUE_a]]) [c="veci"], read<vector<i32, 4>>(%[[VALUE_b]]) [c="veci"]) [c="veci"] [c="veci"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_i]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(7), index1 = const<i32>(2), index2 = const<i32>(1), index3 = const<i32>(5))) [c="veci"])>(read<vector<i32, 4>>(%[[VALUE_c]]) [c="veci"]) [c="veci"]) [c="veci"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
