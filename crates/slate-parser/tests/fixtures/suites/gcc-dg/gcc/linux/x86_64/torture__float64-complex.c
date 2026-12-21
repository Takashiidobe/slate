/* Test _Float64 complex arithmetic.  */
/* { dg-do run } */
/* { dg-options "" } */
/* { dg-add-options float64 } */
/* { dg-require-effective-target float64_runtime } */

#define WIDTH 64
#define EXT 0
#include "floatn-complex.h"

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
// DEFAULT-NEXT:     global %[[VALUE_a:[0-9]+]] a: volatile f64 [storage=static] = const<f64>(1.0) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: volatile complex<f64> [storage=static] = add<complex<f64>, complex=true, rounding=nearest_even, exceptions=ignore, range=full>(const<f64>(2.0), aggregate<complex<f64>, zero_fill=false>(index0 = const<f64>(0.0), index1 = const<f64>(3.0))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: volatile complex<f64> [storage=static] = add<complex<f64>, complex=true, rounding=nearest_even, exceptions=ignore, range=full>(const<f64>(2.0), aggregate<complex<f64>, zero_fill=false>(index0 = const<f64>(0.0), index1 = const<f64>(3.0))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: volatile complex<f64> [storage=static] = aggregate<complex<f64>, zero_fill=false>(index0 = const<f64>(2.0), index1 = const<f64>(3.0)) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_fn:[0-9]+]] @fn(%[[VALUE_arg:[0-9]+]] arg: complex<f64>) -> complex<f64> [linkage=external] [abi=sysv64(native_c) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return div<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(read<complex<f64>>(%[[VALUE_arg]]), int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(4)));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_r:[0-9]+]] r: volatile complex<f64> [storage=automatic];
// DEFAULT-NEXT:         if ne<complex<f64>, exceptions=observable>(read<complex<f64>, volatile>(%[[VALUE_b]]), read<complex<f64>, volatile>(%[[VALUE_c]]))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<complex<f64>, exceptions=observable>(read<complex<f64>, volatile>(%[[VALUE_b]]), read<complex<f64>, volatile>(%[[VALUE_d]]))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<complex<f64>, volatile>(%[[VALUE_r]], add<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(read<f64, volatile>(%[[VALUE_a]]), read<complex<f64>, volatile>(%[[VALUE_b]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(3.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(3.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], add<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, read<complex<f64>, volatile>(%[[VALUE_d]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(5.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(6.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], sub<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, read<f64, volatile>(%[[VALUE_a]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(4.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(6.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], div<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(read<f64, volatile>(%[[VALUE_a]]), read<f64, volatile>(%[[VALUE_a]]))));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(2.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(3.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], mul<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(read<f64, volatile>(%[[VALUE_a]]), read<f64, volatile>(%[[VALUE_a]]))));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(4.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(6.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], sub<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, read<complex<f64>, volatile>(%[[VALUE_b]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(2.0)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(3.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], mul<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, read<complex<f64>, volatile>(%[[VALUE_r]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), neg<f64>(const<f64>(5.0))), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(12.0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], div<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, read<complex<f64>, volatile>(%[[VALUE_b]])));
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], add<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, aggregate<complex<f64>, zero_fill=false>(index0 = const<f64>(100.0), index1 = const<f64>(100.0))));
// DEFAULT-NEXT:         update<complex<f64>, result=new, volatile>(%[[VALUE_r]], sub<complex<f64>, complex=true, rounding=nearest_even, exceptions=observable, range=full>(old<complex<f64>>, aggregate<complex<f64>, zero_fill=false>(index0 = const<f64>(100.0), index1 = const<f64>(100.0))));
// DEFAULT-NEXT:         if ne<complex<f64>, exceptions=observable>(read<complex<f64>, volatile>(%[[VALUE_r]]), read<complex<f64>, volatile>(%[[VALUE_b]]))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         write<complex<f64>, volatile>(%[[VALUE_r]], call<complex<f64>, signature=fn(complex<f64>) -> complex<f64>, abi=sysv64(native_c) -> native_c>(%[[VALUE_fn]], read<complex<f64>, volatile>(%[[VALUE_r]])));
// DEFAULT-NEXT:         if logical_or<bool>(ne<f64, exceptions=observable>(read<f64, volatile>(real(%[[VALUE_r]])), const<f64>(0.5)), ne<f64, exceptions=observable>(read<f64, volatile>(imag(%[[VALUE_r]])), const<f64>(0.75)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
