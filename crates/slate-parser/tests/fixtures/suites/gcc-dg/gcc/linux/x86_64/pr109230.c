/* PR tree-optimization/109230 */
/* { dg-do run } */
/* { dg-options "-O2 -Wno-psabi" } */

#if __SIZEOF_FLOAT__ == __SIZEOF_INT__
typedef float V __attribute__((vector_size (4 * sizeof (float))));
typedef int VI __attribute__((vector_size (4 * sizeof (float))));

__attribute__((noipa)) V
foo (V x, V y)
{
  V a = x - y;
  V b = y + x;
  return __builtin_shuffle (b, a, (VI) { 0, 5, 2, 3 });
}

int
main ()
{
  V a = (V) { 1.0f, 2.0f, 3.0f, 4.0f };
  V b = (V) { 8.0f, 9.0f, 10.0f, 11.0f };
  V c = foo (a, b);
  if (c[0] != 9.0f || c[1] != -7.0f || c[2] != 13.0f || c[3] != 15.0f)
    __builtin_abort ();
}
#else
int
main ()
{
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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<f32, 4>;
// DEFAULT-NEXT:     type @type[[TYPE_VI:[0-9]+]] VI = vector<i32, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: vector<f32, 4> [c="V"], %[[VALUE_y:[0-9]+]] y: vector<f32, 4> [c="V"]) -> vector<f32, 4> [linkage=external] [abi=sysv64(direct, direct) -> direct] [fallthrough=ub_if_used] [c="V(V, V)"] {
// DEFAULT-NEXT:         let %[[VALUE_a:[0-9]+]] a: vector<f32, 4> [storage=automatic] = sub<vector<f32, 4>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 4>>(%[[VALUE_x]]) [c="V"], read<vector<f32, 4>>(%[[VALUE_y]]) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: vector<f32, 4> [storage=automatic] = add<vector<f32, 4>, elementwise=true, rounding=nearest_even, exceptions=observable, contract=fast>(read<vector<f32, 4>>(%[[VALUE_y]]) [c="V"], read<vector<f32, 4>>(%[[VALUE_x]]) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         return shuffle<vector<f32, 4>, mask=dynamic(read<vector<i32, 4>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(5), index2 = const<i32>(2), index3 = const<i32>(3))) [c="VI"])>(read<vector<f32, 4>>(%[[VALUE_b]]) [c="V"], read<vector<f32, 4>>(%[[VALUE_a]]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: vector<f32, 4> [storage=automatic] = read<vector<f32, 4>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<f32, 4>, zero_fill=false>(index0 = const<f32>(1.0), index1 = const<f32>(2.0), index2 = const<f32>(3.0), index3 = const<f32>(4.0))) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: vector<f32, 4> [storage=automatic] = read<vector<f32, 4>>(compound_literal %[[VALUE2:[0-9]+]] [storage=automatic] = aggregate<vector<f32, 4>, zero_fill=false>(index0 = const<f32>(8.0), index1 = const<f32>(9.0), index2 = const<f32>(10.0), index3 = const<f32>(11.0))) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_c:[0-9]+]] c: vector<f32, 4> [storage=automatic] = call<vector<f32, 4>, signature=fn(vector<f32, 4>, vector<f32, 4>) -> vector<f32, 4>, abi=sysv64(direct, direct) -> direct>(%[[VALUE_foo]], read<vector<f32, 4>>(%[[VALUE_a_2]]) [c="V"], read<vector<f32, 4>>(%[[VALUE_b_2]]) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f32, exceptions=observable>(read<f32>(lane(%[[VALUE_c]], const<i32>(0))), const<f32>(9.0)), ne<f32, exceptions=observable>(read<f32>(lane(%[[VALUE_c]], const<i32>(1))), neg<f32>(const<f32>(7.0)))), ne<f32, exceptions=observable>(read<f32>(lane(%[[VALUE_c]], const<i32>(2))), const<f32>(13.0))), ne<f32, exceptions=observable>(read<f32>(lane(%[[VALUE_c]], const<i32>(3))), const<f32>(15.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
