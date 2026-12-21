/* PR54219 */
/* { dg-do run } */

extern void abort (void);

typedef int v2si __attribute__((vector_size(2*sizeof(int))));

void f(v2si *x)
{
  /* This requires canonicalization of the mask to { 1, 0 }.  */
  *x = __builtin_shuffle(*x, *x, (v2si) { 5, 0 });
}

int main()
{
  v2si y = { 1, 2 };
  f(&y);
  if (y[0] != 2 || y[1] != 1)
    abort ();
  return 0;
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
// DEFAULT-NEXT:     type @type[[TYPE_v2si:[0-9]+]] v2si = vector<i32, 2>;
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: ptr<vector<i32, 2>> [c="v2si *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(v2si *)"] {
// DEFAULT-NEXT:         write<vector<i32, 2>>(deref(read<ptr<vector<i32, 2>>>(%[[VALUE_x]])), shuffle<vector<i32, 2>, mask=dynamic(read<vector<i32, 2>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i32, 2>, zero_fill=false>(index0 = const<i32>(5), index1 = const<i32>(0))) [c="v2si"])>(read<vector<i32, 2>>(deref(read<ptr<vector<i32, 2>>>(%[[VALUE_x]]))) [c="v2si"], read<vector<i32, 2>>(deref(read<ptr<vector<i32, 2>>>(%[[VALUE_x]]))) [c="v2si"]) [c="v2si"]) [c="v2si"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_y:[0-9]+]] y: vector<i32, 2> [storage=automatic] = aggregate<vector<i32, 2>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2)) [c="v2si"];
// DEFAULT-NEXT:         call<void, signature=fn(ptr<vector<i32, 2>>) -> void>(%[[VALUE_f]], addr_of<ptr<vector<i32, 2>>>(%[[VALUE_y]]) [c="v2si *"]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(read<i32>(lane(%[[VALUE_y]], const<i32>(0))), const<i32>(2)), ne<i32>(read<i32>(lane(%[[VALUE_y]], const<i32>(1))), const<i32>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
