/* { dg-do compile } */
/* { dg-require-effective-target double64 } */
/* { dg-options "-O -fdump-tree-forwprop1" }  */

#include <stdint.h>

/* All of these optimizations happen for unsupported vector modes as a
   consequence of the lowering pass. We need to test with a vector mode
   that is supported by default on at least some architectures, or make
   the test target specific so we can pass a flag like -mavx.  */

typedef double vecf __attribute__ ((vector_size (2 * sizeof (double))));
typedef int64_t veci __attribute__ ((vector_size (2 * sizeof (int64_t))));

void f (double d, vecf* r)
{
  vecf x = { -d, 5 };
  vecf y = {  1, 4 };
  veci m = {  2, 0 };
  *r = __builtin_shuffle (x, y, m); // { 1, -d }
}

void g (float d, vecf* r)
{
  vecf x = { d, 5 };
  vecf y = { 1, 4 };
  veci m = { 2, 1 };
  *r = __builtin_shuffle (x, y, m); // { 1, 5 }
}

void h (double d, vecf* r)
{
  vecf x = { d + 1, 5 };
  vecf y = {   1  , 4 };
  veci m = {   2  , 0 };
  *r = __builtin_shuffle (y, x, m); // { d + 1, 1 }
}

void i (float d, vecf* r)
{
  vecf x = { d, 5 };
  veci m = { 1, 0 };
  *r = __builtin_shuffle (x, m); // { 5, d }
}

void j (vecf* r)
{
  vecf y = {  1, 2 };
  veci m = {  0, 0 };
  *r = __builtin_shuffle (y, m); // { 1, 1 }
}

void k (vecf* r)
{
  vecf x = {  3, 4 };
  vecf y = {  1, 2 };
  veci m = {  3, 0 };
  *r = __builtin_shuffle (x, y, m); // { 2, 3 }
}

void l (double d, vecf* r)
{
  vecf x = { -d, 5 };
  vecf y = {  d, 4 };
  veci m = {  2, 0 };
  *r = __builtin_shuffle (x, y, m); // { d, -d }
}

/* { dg-final { scan-tree-dump-not "VEC_PERM_EXPR" "forwprop1" } } */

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
// DEFAULT-NEXT:     type @type[[TYPE___int64_t:[0-9]+]] __int64_t = i64;
// DEFAULT-NEXT:     type @type[[TYPE_int64_t:[0-9]+]] int64_t = i64 [c="__int64_t"];
// DEFAULT-NEXT:     type @type[[TYPE_vecf:[0-9]+]] vecf = vector<f64, 2>;
// DEFAULT-NEXT:     type @type[[TYPE_veci:[0-9]+]] veci = vector<i64, 2>;
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_d:[0-9]+]] d: f64, %[[VALUE_r:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(double, vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = neg<f64>(read<f64>(%[[VALUE_d]])), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(5))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_y:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(2)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_x]]) [c="vecf"], read<vector<f64, 2>>(%[[VALUE_y]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_g:[0-9]+]] @g(%[[VALUE_d_2:[0-9]+]] d: f32, %[[VALUE_r_2:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(float, vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x_2:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = float_widen<f64, reason=assign>(read<f32>(%[[VALUE_d_2]])), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(5))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_y_2:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_2:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(2)), index1 = widen<i64, reason=assign>(const<i32>(1))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_2]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_2]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_x_2]]) [c="vecf"], read<vector<f64, 2>>(%[[VALUE_y_2]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_h:[0-9]+]] @h(%[[VALUE_d_3:[0-9]+]] d: f64, %[[VALUE_r_3:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(double, vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x_3:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(read<f64>(%[[VALUE_d_3]]), int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(5))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_y_3:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_3:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(2)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_3]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_3]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_y_3]]) [c="vecf"], read<vector<f64, 2>>(%[[VALUE_x_3]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_i:[0-9]+]] @i(%[[VALUE_d_4:[0-9]+]] d: f32, %[[VALUE_r_4:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(float, vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x_4:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = float_widen<f64, reason=assign>(read<f32>(%[[VALUE_d_4]])), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(5))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_4:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(1)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_4]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_4]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_x_4]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_j:[0-9]+]] @j(%[[VALUE_r_5:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_y_4:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(2))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_5:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(0)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_5]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_5]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_y_4]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_k:[0-9]+]] @k(%[[VALUE_r_6:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x_5:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(3)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_y_5:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1)), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(2))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_6:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(3)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_6]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_6]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_x_5]]) [c="vecf"], read<vector<f64, 2>>(%[[VALUE_y_5]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_l:[0-9]+]] @l(%[[VALUE_d_5:[0-9]+]] d: f64, %[[VALUE_r_7:[0-9]+]] r: ptr<vector<f64, 2>> [c="vecf *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(double, vecf *)"] {
// DEFAULT-NEXT:         let %[[VALUE_x_6:[0-9]+]] x: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = neg<f64>(read<f64>(%[[VALUE_d_5]])), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(5))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_y_6:[0-9]+]] y: vector<f64, 2> [storage=automatic] = aggregate<vector<f64, 2>, zero_fill=false>(index0 = read<f64>(%[[VALUE_d_5]]), index1 = int_to_float<f64, reason=assign, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4))) [c="vecf"];
// DEFAULT-NEXT:         let %[[VALUE_m_7:[0-9]+]] m: vector<i64, 2> [storage=automatic] = aggregate<vector<i64, 2>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(2)), index1 = widen<i64, reason=assign>(const<i32>(0))) [c="veci"];
// DEFAULT-NEXT:         write<vector<f64, 2>>(deref(read<ptr<vector<f64, 2>>>(%[[VALUE_r_7]])), shuffle<vector<f64, 2>, mask=dynamic(read<vector<i64, 2>>(%[[VALUE_m_7]]) [c="veci"])>(read<vector<f64, 2>>(%[[VALUE_x_6]]) [c="vecf"], read<vector<f64, 2>>(%[[VALUE_y_6]]) [c="vecf"]) [c="vecf"]) [c="vecf"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
