/* PR tree-optimization/126471 */
/* { dg-do run { target bitint575 } } */
/* { dg-options "-O2" } */

[[gnu::noipa]] int
foo (unsigned _BitInt(129) x)
{
  return __builtin_parityg (~x);
}

[[gnu::noipa]] int
bar (unsigned _BitInt(7) x)
{
  return __builtin_parityg (~x);
}

[[gnu::noipa]] int
baz (unsigned _BitInt(256) x)
{
  return __builtin_parityg (~x);
}

int
main ()
{
  if (foo (0) != 1
      || foo (~(unsigned _BitInt(129)) 0) != 0
      || foo (1) != 0
      || bar (0) != 1
      || bar (~(unsigned _BitInt(7)) 0) != 0
      || bar (1) != 0
      || baz (0) != 0
      || baz (~(unsigned _BitInt(256)) 0) != 0
      || baz (1) != 1)
    __builtin_abort ();
}

// SLATE-FILECHECK-STD DEFAULT gnu23
// SLATE-FILECHECK-DEFINES DEFAULT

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
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityg:[0-9]+]] @__builtin_parityg(%[[VALUE0:[0-9]+]] <unnamed>: u129b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: u129b) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(u129b) -> i32>(%[[VALUE___builtin_parityg]], not<u129b>(read<u129b>(%[[VALUE_x]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityg_2:[0-9]+]] @__builtin_parityg(%[[VALUE1:[0-9]+]] <unnamed>: u7b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_bar:[0-9]+]] @bar(%[[VALUE_x_2:[0-9]+]] x: u7b) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(u7b) -> i32>(%[[VALUE___builtin_parityg_2]], not<u7b>(read<u7b>(%[[VALUE_x_2]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityg_3:[0-9]+]] @__builtin_parityg(%[[VALUE2:[0-9]+]] <unnamed>: u256b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_baz:[0-9]+]] @baz(%[[VALUE_x_3:[0-9]+]] x: u256b) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(u256b) -> i32>(%[[VALUE___builtin_parityg_3]], not<u256b>(read<u256b>(%[[VALUE_x_3]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE3:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u129b) -> i32>(%[[VALUE_foo]], reinterpret<u129b, reason=arg, fits=unknown>(widen<i129b, reason=arg>(const<i32>(0)))), const<i32>(1))
// DEFAULT-NEXT:             write<bool>(%[[VALUE3]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE3]], ne<i32>(call<i32, signature=fn(u129b) -> i32>(%[[VALUE_foo]], not<u129b>(reinterpret<u129b, reason=explicit, fits=unknown>(widen<i129b, reason=explicit>(const<i32>(0))))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE4:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE3]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE4]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE4]], ne<i32>(call<i32, signature=fn(u129b) -> i32>(%[[VALUE_foo]], reinterpret<u129b, reason=arg, fits=unknown>(widen<i129b, reason=arg>(const<i32>(1)))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE5:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE4]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE5]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE5]], ne<i32>(call<i32, signature=fn(u7b) -> i32>(%[[VALUE_bar]], reinterpret<u7b, reason=arg, fits=unknown>(truncate<i7b, reason=arg, fits=always>(const<i32>(0)))), const<i32>(1)));
// DEFAULT-NEXT:         let %[[VALUE6:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE5]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE6]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE6]], ne<i32>(call<i32, signature=fn(u7b) -> i32>(%[[VALUE_bar]], not<u7b>(reinterpret<u7b, reason=explicit, fits=unknown>(truncate<i7b, reason=explicit, fits=always>(const<i32>(0))))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE7:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE6]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE7]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE7]], ne<i32>(call<i32, signature=fn(u7b) -> i32>(%[[VALUE_bar]], reinterpret<u7b, reason=arg, fits=unknown>(truncate<i7b, reason=arg, fits=always>(const<i32>(1)))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE8:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE7]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE8]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE8]], ne<i32>(call<i32, signature=fn(u256b) -> i32>(%[[VALUE_baz]], reinterpret<u256b, reason=arg, fits=unknown>(widen<i256b, reason=arg>(const<i32>(0)))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE9:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE8]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE9]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE9]], ne<i32>(call<i32, signature=fn(u256b) -> i32>(%[[VALUE_baz]], not<u256b>(reinterpret<u256b, reason=explicit, fits=unknown>(widen<i256b, reason=explicit>(const<i32>(0))))), const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE10:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE9]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE10]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE10]], ne<i32>(call<i32, signature=fn(u256b) -> i32>(%[[VALUE_baz]], reinterpret<u256b, reason=arg, fits=unknown>(widen<i256b, reason=arg>(const<i32>(1)))), const<i32>(1)));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE10]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
