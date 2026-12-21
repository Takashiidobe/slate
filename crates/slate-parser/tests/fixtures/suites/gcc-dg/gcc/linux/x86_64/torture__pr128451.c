/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi" } */

typedef signed char V __attribute__((vector_size (256)));
V x, y, r, m;

__attribute__((noipa)) void
f (void)
{
  r = __builtin_shuffle (x, m);
}

__attribute__((noipa)) void
g (void)
{
  r = __builtin_shuffle (x, y, (V) { -1, -128, 2 });
}

int
main ()
{
  for (int i = 0; i < 256; i++)
    {
      x[i] = i & 0x7f;
      y[i] = -1;
      m[i] = i;
    }
  m[0] = -1;
  m[1] = -128;
  f ();
  if (r[0] != x[255] || r[1] != x[128] || r[2] != x[2])
    __builtin_abort ();
  g ();
  if (r[0] != x[255] || r[1] != x[128] || r[2] != x[2])
    __builtin_abort ();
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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<i8, 256>;
// DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_y:[0-9]+]] y: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_r:[0-9]+]] r: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_m:[0-9]+]] m: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         write<vector<i8, 256>>(%[[VALUE_r]], shuffle<vector<i8, 256>, mask=dynamic(read<vector<i8, 256>>(%[[VALUE_m]]) [c="V"])>(read<vector<i8, 256>>(%[[VALUE_x]]) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_g:[0-9]+]] @g() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         write<vector<i8, 256>>(%[[VALUE_r]], shuffle<vector<i8, 256>, mask=dynamic(read<vector<i8, 256>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i8, 256>, zero_fill=true>(index0 = truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(1))), index1 = truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(128))), index2 = truncate<i8, reason=assign, fits=always>(const<i32>(2)))) [c="V"])>(read<vector<i8, 256>>(%[[VALUE_x]]) [c="V"], read<vector<i8, 256>>(%[[VALUE_y]]) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         for %[[VALUE1:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), const<i32>(256))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     write<i8>(lane(%[[VALUE_x]], read<i32>(%[[VALUE_i]])), truncate<i8, reason=assign, fits=unknown>(and<i32>(read<i32>(%[[VALUE_i]]), const<i32>(127))));
// DEFAULT-NEXT:                     write<i8>(lane(%[[VALUE_y]], read<i32>(%[[VALUE_i]])), truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(1))));
// DEFAULT-NEXT:                     write<i8>(lane(%[[VALUE_m]], read<i32>(%[[VALUE_i]])), truncate<i8, reason=assign, fits=unknown>(read<i32>(%[[VALUE_i]])));
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:         write<i8>(lane(%[[VALUE_m]], const<i32>(0)), truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(1))));
// DEFAULT-NEXT:         write<i8>(lane(%[[VALUE_m]], const<i32>(1)), truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(128))));
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_f]]);
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(0)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(255))))), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(1)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(128)))))), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(2)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(2))))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_g]]);
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(0)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(255))))), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(1)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(128)))))), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(2)))), widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_x]], const<i32>(2))))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
