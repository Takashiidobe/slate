/* PR tree-optimization/109583 */
/* { dg-do compile } */
/* { dg-options "-O1 -Wno-psabi" } */
/* { dg-additional-options "-mno-avx" { target i?86-*-* x86_64-*-* } } */

typedef float v8sf __attribute__((vector_size (8 * sizeof (float))));
typedef int v8si __attribute__((vector_size (8 * sizeof (int))));

#if __SIZEOF_INT__ == __SIZEOF_FLOAT__
v8sf
foo (v8sf x, v8sf y)
{
  v8sf a = x - y;
  v8sf b = x + y;
  return __builtin_shuffle (a, b, (v8si) { 0, 9, 2, 11, 4, 13, 6, 15 });
}

v8sf
bar (v8sf x, v8sf y)
{
  v8sf a = x + y;
  v8sf b = x - y;
  return __builtin_shuffle (a, b, (v8si) { 0, 9, 2, 11, 4, 13, 6, 15 });
}
#endif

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
// DEFAULT-NEXT:     type @type[[TYPE_v8sf:[0-9]+]] v8sf = vector<f32, 8>;
// DEFAULT-NEXT:     type @type[[TYPE_v8si:[0-9]+]] v8si = vector<i32, 8>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: vector<f32, 8> [c="v8sf"], %[[VALUE_y:[0-9]+]] y: vector<f32, 8> [c="v8sf"]) -> vector<f32, 8> [linkage=external] [abi=sysv64(byval<align=32>, byval<align=32>) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8sf, v8sf)"] {
// DEFAULT-NEXT:         let %[[VALUE_a:[0-9]+]] a: vector<f32, 8> [storage=automatic] = sub<vector<f32, 8>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 8>>(%[[VALUE_x]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_y]]) [c="v8sf"]) [c="v8sf"] [c="v8sf"];
// DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: vector<f32, 8> [storage=automatic] = add<vector<f32, 8>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 8>>(%[[VALUE_x]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_y]]) [c="v8sf"]) [c="v8sf"] [c="v8sf"];
// DEFAULT-NEXT:         return shuffle<vector<f32, 8>, mask=dynamic(read<vector<i32, 8>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 8>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(9), index2 = const<i32>(2), index3 = const<i32>(11), index4 = const<i32>(4), index5 = const<i32>(13), index6 = const<i32>(6), index7 = const<i32>(15))) [c="v8si"])>(read<vector<f32, 8>>(%[[VALUE_a]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_b]]) [c="v8sf"]) [c="v8sf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_bar:[0-9]+]] @bar(%[[VALUE_x_2:[0-9]+]] x: vector<f32, 8> [c="v8sf"], %[[VALUE_y_2:[0-9]+]] y: vector<f32, 8> [c="v8sf"]) -> vector<f32, 8> [linkage=external] [abi=sysv64(byval<align=32>, byval<align=32>) -> direct] [fallthrough=ub_if_used] [c="v8sf(v8sf, v8sf)"] {
// DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: vector<f32, 8> [storage=automatic] = add<vector<f32, 8>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 8>>(%[[VALUE_x_2]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_y_2]]) [c="v8sf"]) [c="v8sf"] [c="v8sf"];
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: vector<f32, 8> [storage=automatic] = sub<vector<f32, 8>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 8>>(%[[VALUE_x_2]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_y_2]]) [c="v8sf"]) [c="v8sf"] [c="v8sf"];
// DEFAULT-NEXT:         return shuffle<vector<f32, 8>, mask=dynamic(read<vector<i32, 8>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 8>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(9), index2 = const<i32>(2), index3 = const<i32>(11), index4 = const<i32>(4), index5 = const<i32>(13), index6 = const<i32>(6), index7 = const<i32>(15))) [c="v8si"])>(read<vector<f32, 8>>(%[[VALUE_a_2]]) [c="v8sf"], read<vector<f32, 8>>(%[[VALUE_b_2]]) [c="v8sf"]) [c="v8sf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
