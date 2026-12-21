/* PR tree-optimization/100239 */
/* { dg-do compile } */
/* { dg-options "-O0" } */

typedef short __attribute__((__vector_size__ (8 * sizeof (short)))) V;
V v, w;

void
foo (void)
{
  w = __builtin_shuffle (v != v, 0 < (V) {}, (V) {192} >> 5);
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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<i16, 8>;
// DEFAULT-NEXT:     global %[[VALUE_v:[0-9]+]] v: vector<i16, 8> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_w:[0-9]+]] w: vector<i16, 8> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         write<vector<i16, 8>>(%[[VALUE_w]], shuffle<vector<i16, 8>, mask=dynamic(shr<vector<i16, 8>, elementwise=true, amount_out_of_range=ub, fill=sign_extend>(read<vector<i16, 8>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i16, 8>, zero_fill=true>(index0 = truncate<i16, reason=assign, fits=always>(const<i32>(192)))) [c="V"], vector_splat<vector<i16, 8>, reason=usual_arith>(truncate<i16, reason=usual_arith, fits=always>(const<i32>(5)))) [c="V"])>(ne<vector<i16, 8>, result=vector<i16, 8>>(read<vector<i16, 8>>(%[[VALUE_v]]) [c="V"], read<vector<i16, 8>>(%[[VALUE_v]]) [c="V"]), lt<vector<i16, 8>, result=vector<i16, 8>>(vector_splat<vector<i16, 8>, reason=usual_arith>(truncate<i16, reason=usual_arith, fits=always>(const<i32>(0))), read<vector<i16, 8>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<i16, 8>, zero_fill=true>()) [c="V"])) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
