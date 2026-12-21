/* PR tree-optimization/112719 */
/* { dg-do compile { target bitint } } */
/* { dg-options "-O2" } */

#if __BITINT_MAXWIDTH__ >= 252
int
foo (unsigned _BitInt(239) x, unsigned _BitInt(252) y)
{
  x &= 0x2aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaauwb;
  y &= 0x555555555555555555555555555555555555555555555555555555555555555uwb;
  return __builtin_popcountg (x) + __builtin_popcountg (y);
}

int
bar (unsigned _BitInt(239) x, unsigned _BitInt(252) y)
{
  return __builtin_parityg (x) ^ __builtin_parityg (y);
}
#endif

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
// DEFAULT-NEXT:     fn %[[VALUE___builtin_popcountg:[0-9]+]] @__builtin_popcountg(%[[VALUE0:[0-9]+]] <unnamed>: u239b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_popcountg_2:[0-9]+]] @__builtin_popcountg(%[[VALUE1:[0-9]+]] <unnamed>: u252b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: u239b, %[[VALUE_y:[0-9]+]] y: u252b) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         update<u239b, result=new>(%[[VALUE_x]], and<u239b>(old<u239b>, widen<u239b, reason=usual_arith>(const<u238b>(294474510796397388263882916790486419304580649479269826353601033548769962))));
// DEFAULT-NEXT:         update<u252b, result=new>(%[[VALUE_y]], and<u252b>(old<u252b>, widen<u252b, reason=usual_arith>(const<u251b>(2412335192444087404657728854347664746943124680534178417488699666831523534165))));
// DEFAULT-NEXT:         return add<i32, overflow=ub>(call<i32, signature=fn(u239b) -> i32>(%[[VALUE___builtin_popcountg]], read<u239b>(%[[VALUE_x]])), call<i32, signature=fn(u252b) -> i32>(%[[VALUE___builtin_popcountg_2]], read<u252b>(%[[VALUE_y]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityg:[0-9]+]] @__builtin_parityg(%[[VALUE2:[0-9]+]] <unnamed>: u239b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityg_2:[0-9]+]] @__builtin_parityg(%[[VALUE3:[0-9]+]] <unnamed>: u252b) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_bar:[0-9]+]] @bar(%[[VALUE_x_2:[0-9]+]] x: u239b, %[[VALUE_y_2:[0-9]+]] y: u252b) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return xor<i32>(call<i32, signature=fn(u239b) -> i32>(%[[VALUE___builtin_parityg]], read<u239b>(%[[VALUE_x_2]])), call<i32, signature=fn(u252b) -> i32>(%[[VALUE___builtin_parityg_2]], read<u252b>(%[[VALUE_y_2]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
