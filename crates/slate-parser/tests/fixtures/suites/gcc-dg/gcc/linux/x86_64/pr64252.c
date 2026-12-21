/* PR target/64252 */
/* { dg-do run } */
/* { dg-options "-O2" } */
/* { dg-require-effective-target int32plus } */

typedef unsigned int V __attribute__((vector_size (32)));

__attribute__((noinline, noclone)) void
foo (V *a, V *b, V *c, V *d, V *e)
{
  V t = __builtin_shuffle (*a, *b, *c);
  V v = __builtin_shuffle (t, (V) { ~0U, ~0U, ~0U, ~0U, ~0U, ~0U, ~0U, ~0U }, (V) { 0, 1, 8, 3, 4, 5, 9, 7 });
  v = v + *d;
  *e = v;
}

int
main ()
{
  V a, b, c, d, e;
  int i;
  a = (V) { 1, 2, 3, 4, 5, 6, 7, 8 };
  b = (V) { 9, 10, 11, 12, 13, 14, 15, 16 };
  c = (V) { 1, 3, 5, 7, 9, 11, 13, 15 };
  d = (V) { 0, 0, 0, 0, 0, 0, 0, 0 };
  foo (&a, &b, &c, &d, &e);
  for (i = 0; i < 8; i++)
    if (e[i] != ((i == 2 || i == 6) ? ~0U : 2 + 2 * i))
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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<u32, 8>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_a:[0-9]+]] a: ptr<vector<u32, 8>> [c="V *"], %[[VALUE_b:[0-9]+]] b: ptr<vector<u32, 8>> [c="V *"], %[[VALUE_c:[0-9]+]] c: ptr<vector<u32, 8>> [c="V *"], %[[VALUE_d:[0-9]+]] d: ptr<vector<u32, 8>> [c="V *"], %[[VALUE_e:[0-9]+]] e: ptr<vector<u32, 8>> [c="V *"]) -> void [linkage=external] [inline=never] [definition=emitted] [fallthrough=ret_void] [c="void(V *, V *, V *, V *, V *)"] {
// DEFAULT-NEXT:         let %[[VALUE_t:[0-9]+]] t: vector<u32, 8> [storage=automatic] = shuffle<vector<u32, 8>, mask=dynamic(read<vector<u32, 8>>(deref(read<ptr<vector<u32, 8>>>(%[[VALUE_c]]))) [c="V"])>(read<vector<u32, 8>>(deref(read<ptr<vector<u32, 8>>>(%[[VALUE_a]]))) [c="V"], read<vector<u32, 8>>(deref(read<ptr<vector<u32, 8>>>(%[[VALUE_b]]))) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_v:[0-9]+]] v: vector<u32, 8> [storage=automatic] = shuffle<vector<u32, 8>, mask=dynamic(read<vector<u32, 8>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(1)), index2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(8)), index3 = reinterpret<u32, reason=assign, fits=always>(const<i32>(3)), index4 = reinterpret<u32, reason=assign, fits=always>(const<i32>(4)), index5 = reinterpret<u32, reason=assign, fits=always>(const<i32>(5)), index6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(9)), index7 = reinterpret<u32, reason=assign, fits=always>(const<i32>(7)))) [c="V"])>(read<vector<u32, 8>>(%[[VALUE_t]]) [c="V"], read<vector<u32, 8>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = not<u32>(const<u32>(0)), index1 = not<u32>(const<u32>(0)), index2 = not<u32>(const<u32>(0)), index3 = not<u32>(const<u32>(0)), index4 = not<u32>(const<u32>(0)), index5 = not<u32>(const<u32>(0)), index6 = not<u32>(const<u32>(0)), index7 = not<u32>(const<u32>(0)))) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         write<vector<u32, 8>>(%[[VALUE_v]], add<vector<u32, 8>, elementwise=true, overflow=wrap>(read<vector<u32, 8>>(%[[VALUE_v]]) [c="V"], read<vector<u32, 8>>(deref(read<ptr<vector<u32, 8>>>(%[[VALUE_d]]))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:         write<vector<u32, 8>>(deref(read<ptr<vector<u32, 8>>>(%[[VALUE_e]])), read<vector<u32, 8>>(%[[VALUE_v]]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: vector<u32, 8> [storage=automatic] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: vector<u32, 8> [storage=automatic] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_c_2:[0-9]+]] c: vector<u32, 8> [storage=automatic] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_d_2:[0-9]+]] d: vector<u32, 8> [storage=automatic] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_e_2:[0-9]+]] e: vector<u32, 8> [storage=automatic] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         write<vector<u32, 8>>(%[[VALUE_a_2]], read<vector<u32, 8>>(compound_literal %[[VALUE2:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = reinterpret<u32, reason=assign, fits=always>(const<i32>(1)), index1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(2)), index2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(3)), index3 = reinterpret<u32, reason=assign, fits=always>(const<i32>(4)), index4 = reinterpret<u32, reason=assign, fits=always>(const<i32>(5)), index5 = reinterpret<u32, reason=assign, fits=always>(const<i32>(6)), index6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(7)), index7 = reinterpret<u32, reason=assign, fits=always>(const<i32>(8)))) [c="V"]) [c="V"];
// DEFAULT-NEXT:         write<vector<u32, 8>>(%[[VALUE_b_2]], read<vector<u32, 8>>(compound_literal %[[VALUE3:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = reinterpret<u32, reason=assign, fits=always>(const<i32>(9)), index1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(10)), index2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(11)), index3 = reinterpret<u32, reason=assign, fits=always>(const<i32>(12)), index4 = reinterpret<u32, reason=assign, fits=always>(const<i32>(13)), index5 = reinterpret<u32, reason=assign, fits=always>(const<i32>(14)), index6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(15)), index7 = reinterpret<u32, reason=assign, fits=always>(const<i32>(16)))) [c="V"]) [c="V"];
// DEFAULT-NEXT:         write<vector<u32, 8>>(%[[VALUE_c_2]], read<vector<u32, 8>>(compound_literal %[[VALUE4:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = reinterpret<u32, reason=assign, fits=always>(const<i32>(1)), index1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(3)), index2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(5)), index3 = reinterpret<u32, reason=assign, fits=always>(const<i32>(7)), index4 = reinterpret<u32, reason=assign, fits=always>(const<i32>(9)), index5 = reinterpret<u32, reason=assign, fits=always>(const<i32>(11)), index6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(13)), index7 = reinterpret<u32, reason=assign, fits=always>(const<i32>(15)))) [c="V"]) [c="V"];
// DEFAULT-NEXT:         write<vector<u32, 8>>(%[[VALUE_d_2]], read<vector<u32, 8>>(compound_literal %[[VALUE5:[0-9]+]] [storage=automatic] = aggregate<vector<u32, 8>, zero_fill=false>(index0 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index3 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index4 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index5 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)), index7 = reinterpret<u32, reason=assign, fits=always>(const<i32>(0)))) [c="V"]) [c="V"];
// DEFAULT-NEXT:         call<void, signature=fn(ptr<vector<u32, 8>>, ptr<vector<u32, 8>>, ptr<vector<u32, 8>>, ptr<vector<u32, 8>>, ptr<vector<u32, 8>>) -> void>(%[[VALUE_foo]], addr_of<ptr<vector<u32, 8>>>(%[[VALUE_a_2]]) [c="V *"], addr_of<ptr<vector<u32, 8>>>(%[[VALUE_b_2]]) [c="V *"], addr_of<ptr<vector<u32, 8>>>(%[[VALUE_c_2]]) [c="V *"], addr_of<ptr<vector<u32, 8>>>(%[[VALUE_d_2]]) [c="V *"], addr_of<ptr<vector<u32, 8>>>(%[[VALUE_e_2]]) [c="V *"]);
// DEFAULT-NEXT:         for %[[VALUE6:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), const<i32>(8))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(read<u32>(lane(%[[VALUE_e_2]], read<i32>(%[[VALUE_i]]))), conditional<u32>(logical_or<bool>(eq<i32>(read<i32>(%[[VALUE_i]]), const<i32>(2)), eq<i32>(read<i32>(%[[VALUE_i]]), const<i32>(6))), not<u32>(const<u32>(0)), reinterpret<u32, reason=usual_arith, fits=unknown>(add<i32, overflow=ub>(const<i32>(2), mul<i32, overflow=ub>(const<i32>(2), read<i32>(%[[VALUE_i]]))))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
