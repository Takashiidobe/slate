/* Test that DFP constants are accepted in C23 mode.  */
/* { dg-do run } */
/* { dg-options "-std=c23 -pedantic-errors" } */

int a = (int) 1.1D32;
int b = (int) 2.d32;
int c = (int) .33D64;
int d = (int) 2e1d64;
int e = (int) .3e2D128;
int f = (int) 4.5e3d128;
int g = (int) 5.e0D32;
int h = (int) 1e+2d32;
int i = (int) 1000e-3D128;

#define expr_has_type(e, t) _Generic (e, default : 0, t : 1)
static_assert (expr_has_type (1.1D32, _Decimal32));
static_assert (expr_has_type (2.d32, _Decimal32));
static_assert (expr_has_type (.33D64, _Decimal64));
static_assert (expr_has_type (2e1d64, _Decimal64));
static_assert (expr_has_type (.3e2D128, _Decimal128));
static_assert (expr_has_type (4.5e3d128, _Decimal128));
static_assert (expr_has_type (5.e0D32, _Decimal32));
static_assert (expr_has_type (1e+2d32, _Decimal32));
static_assert (expr_has_type (1000e-3D128, _Decimal128));

int
main ()
{
  if (1.1D32 != 1.1df
      || 2.d32 != 2.df
      || .33D64 != .33dd
      || 2e1d64 != 2e1dd
      || .3e2D128 != .3e2dl
      || 4.5e3d128 != 4.5e3dl
      || 5.e0D32 != 5.e0df
      || 1e+2d32 != 1e+2df
      || 1000e-3D128 != 1000e-3dl)
    __builtin_abort ();
}

// SLATE-FILECHECK-STD DEFAULT c23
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
// DEFAULT-NEXT:     global %[[VALUE_a:[0-9]+]] a: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d32>(1.1)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d32>(2.)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d64>(.33)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d64>(2e1)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_e:[0-9]+]] e: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d128>(.3e2)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_f:[0-9]+]] f: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d128>(4.5e3)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_g:[0-9]+]] g: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d32>(5.e0)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_h:[0-9]+]] h: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d32>(1e+2)) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_i:[0-9]+]] i: i32 [storage=static] = float_to_int<i32, reason=explicit, out_of_range=ub, exceptions=ignore>(const<d128>(1000e-3)) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<d32, exceptions=observable>(const<d32>(1.1), const<d32>(1.1)), ne<d32, exceptions=observable>(const<d32>(2.), const<d32>(2.))), ne<d64, exceptions=observable>(const<d64>(.33), const<d64>(.33))), ne<d64, exceptions=observable>(const<d64>(2e1), const<d64>(2e1))), ne<d128, exceptions=observable>(const<d128>(.3e2), const<d128>(.3e2))), ne<d128, exceptions=observable>(const<d128>(4.5e3), const<d128>(4.5e3))), ne<d32, exceptions=observable>(const<d32>(5.e0), const<d32>(5.e0))), ne<d32, exceptions=observable>(const<d32>(1e+2), const<d32>(1e+2))), ne<d128, exceptions=observable>(const<d128>(1000e-3), const<d128>(1000e-3)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
