/* { dg-do compile } */
/* { dg-options "-Wno-psabi -O" } */
/* { dg-additional-options "-mavx" { target x86_64-*-* i?86-*-* } } */
typedef unsigned long long __attribute__((__vector_size__ (16))) U;
typedef unsigned long long __attribute__((__vector_size__ (32))) V;

V
foo (U u)
{
  U x = __builtin_shuffle (u, (U) { 0xBE2ED0AB630B33FE });
  return __builtin_shufflevector (u, x, 2, 1, 0, 3);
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
// DEFAULT-NEXT:     type @type[[TYPE_U:[0-9]+]] U = vector<u64, 2>;
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<u64, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_u:[0-9]+]] u: vector<u64, 2> [c="U"]) -> vector<u64, 4> [linkage=external] [abi=sysv64(direct) -> direct] [fallthrough=ub_if_used] [c="V(U)"] {
// DEFAULT-NEXT:         let %[[VALUE_x:[0-9]+]] x: vector<u64, 2> [storage=automatic] = shuffle<vector<u64, 2>, mask=dynamic(read<vector<u64, 2>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<u64, 2>, zero_fill=true>(index0 = reinterpret<u64, reason=assign>(const<u64>(13704120150654661630)))) [c="U"])>(read<vector<u64, 2>>(%[[VALUE_u]]) [c="U"]) [c="U"] [c="U"];
// DEFAULT-NEXT:         return shuffle<vector<u64, 4>, mask=[2, 1, 0, 3]>(read<vector<u64, 2>>(%[[VALUE_u]]) [c="U"], read<vector<u64, 2>>(%[[VALUE_x]]) [c="U"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
