/* PR middle-end/117459 */
/* { dg-do run { target bitint } } */
/* { dg-options "-std=c23" } */
/* { dg-skip-if "" { ! run_expensive_tests }  { "*" } { "-O0" "-O2" } } */
/* { dg-skip-if "" { ! run_expensive_tests } { "-flto" } { "" } } */

#if __BITINT_MAXWIDTH__ >= 255
_BitInt(255) b, c, d;

_BitInt(255)
foo ()
{
  return __builtin_assoc_barrier (b + c) + d;
}
#endif

int
main ()
{
#if __BITINT_MAXWIDTH__ >= 255
  b = 3162082328713384445049140446737468449630746270013462291267283007210433157591wb;
  c = 12998515555477887328635550261966833804427562203752161174274777867442907371807wb;
  d = 5016523343681809792116154509287659112784399275423992541459788346980443294044wb;
  if (foo () != 21177121227873081565800845217991961366842707749189616007001849221633783823442wb)
    __builtin_abort ();
#endif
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
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: i255b [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: i255b [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: i255b [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo() -> i255b [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return add<i255b, overflow=ub>(add<i255b, overflow=ub>(read<i255b>(%[[VALUE_b]]), read<i255b>(%[[VALUE_c]])), read<i255b>(%[[VALUE_d]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         write<i255b>(%[[VALUE_b]], widen<i255b, reason=assign>(const<i252b>(3162082328713384445049140446737468449630746270013462291267283007210433157591)));
// DEFAULT-NEXT:         write<i255b>(%[[VALUE_c]], widen<i255b, reason=assign>(const<i254b>(12998515555477887328635550261966833804427562203752161174274777867442907371807)));
// DEFAULT-NEXT:         write<i255b>(%[[VALUE_d]], widen<i255b, reason=assign>(const<i253b>(5016523343681809792116154509287659112784399275423992541459788346980443294044)));
// DEFAULT-NEXT:         if ne<i255b>(call<i255b, signature=fn() -> i255b>(%[[VALUE_foo]]), const<i255b>(21177121227873081565800845217991961366842707749189616007001849221633783823442))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
