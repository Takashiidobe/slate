/* { dg-do run } */
/* { dg-options "-std=gnu11" } */
/* { dg-require-effective-target double64 } */

typedef double v2df __attribute__((vector_size(2 * sizeof (double))));
typedef __INT64_TYPE__ v2di __attribute__((vector_size(2 * sizeof (__INT64_TYPE__))));

void foo (v2df *res, v2df *src)
{
  v2df x = *src;
  *res = __builtin_shuffle ((v2df) { 1.0, 0.0 }, x, (v2di) { 1, 3 });
}

int main()
{
  v2df x = (v2df) { 0.0, 2.0 };
  foo (&x, &x);
  if (x[0] != 0.0 || x[1] != 2.0)
    __builtin_abort ();
  return 0;
}

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu11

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
// DEFAULT-NEXT:     type @type[[TYPE_v2df:[0-9]+]] v2df = vector<f64, 2>;
// DEFAULT-NEXT:     type @type[[TYPE_v2di:[0-9]+]] v2di = vector<i64, 2>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_res:[0-9]+]] res: ptr<vector<f64, 2>> [c="v2df *"], %[[VALUE_src:[0-9]+]] src: ptr<vector<f64, 2>> [c="v2df *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(v2df *, v2df *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x:[0-9]+]] x: vector<f64, 2> [storage=automatic] = read<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_src]]))) [c="v2df"] [c="v2df"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_res]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(1)), index1 = widen<i64, reason=assign>(const<i32>(3)))) [c="v2di"])>(read<vector<f64, 2>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = const<f64>(1.0), index1 = const<f64>(0.0))) [c="v2df"], read<vector<f64, 2>>(%[[VALUE_x]]) [c="v2df"]) [c="v2df"]) [c="v2df"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main(unprototyped) -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_x_2:[0-9]+]] x: vector<f64, 2> [storage=automatic] = read<vector<f64, 2>>(compound_literal %[[VALUE2:[0-9]+]] [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = const<f64>(0.0), index1 = const<f64>(2.0))) [c="v2df"] [c="v2df"];
// DEFAULT-NEXT:         call<void, signature=fn(ptr<vector<f64, 2>>, ptr<vector<f64, 2>>) -> void>(%[[VALUE_foo]], addr_of<ptr<vector<f64, 2>>>(%[[VALUE_x_2]]) [c="v2df *"], addr_of<ptr<vector<f64, 2>>>(%[[VALUE_x_2]]) [c="v2df *"]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(lane(%[[VALUE_x_2]], const<i32>(0))), const<f64>(0.0)), ne<f64, exceptions=observable>(read<f64>(lane(%[[VALUE_x_2]], const<i32>(1))), const<f64>(2.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
