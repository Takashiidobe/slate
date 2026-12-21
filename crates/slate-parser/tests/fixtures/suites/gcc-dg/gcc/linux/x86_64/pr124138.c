/* PR target/124138 */
/* { dg-do run } */
/* { dg-options "-Wno-psabi" } */

typedef __attribute__((__vector_size__ (8 * sizeof (unsigned long long)))) unsigned long long V;

[[gnu::noipa]] V
foo (V x)
{
  return __builtin_shuffle (x, (V) { 0, 1, 2, 5, 4, 5, 6, 7 });
}

int
main ()
{
  V x = foo ((V) { 1, 2, 3, 4, 5, 6, 7, 8 });
  if (x[0] != 1 || x[1] != 2 || x[2] != 3 || x[3] != 6
      || x[4] != 5 || x[5] != 6 || x[6] != 7 || x[7] != 8)
    __builtin_abort ();
}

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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<u64, 8>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: vector<u64, 8> [c="V"]) -> vector<u64, 8> [linkage=external] [abi=sysv64(byval<align=64>) -> direct] [fallthrough=ub_if_used] [c="V(V)"] {
// DEFAULT-NEXT:         return shuffle<vector<u64, 8>, mask=dynamic(read<vector<u64, 8>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<u64, 8>, zero_fill=false>(index0 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(0))), index1 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(1))), index2 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(2))), index3 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(5))), index4 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(4))), index5 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(5))), index6 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(6))), index7 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(7))))) [c="V"])>(read<vector<u64, 8>>(%[[VALUE_x]]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_x_2:[0-9]+]] x: vector<u64, 8> [storage=automatic] = call<vector<u64, 8>, signature=fn(vector<u64, 8>) -> vector<u64, 8>, abi=sysv64(byval<align=64>) -> direct>(%[[VALUE_foo]], read<vector<u64, 8>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<u64, 8>, zero_fill=false>(index0 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(1))), index1 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(2))), index2 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(3))), index3 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(4))), index4 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(5))), index5 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(6))), index6 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(7))), index7 = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(8))))) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(0))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1)))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(1))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(2))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(2))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(3))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(3))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(6))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(4))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(5))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(5))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(6))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(6))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(7))))), ne<u64>(read<u64>(lane(%[[VALUE_x_2]], const<i32>(7))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8)))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
