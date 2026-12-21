/* { dg-do run } */
/* Tail call optimizations would reverse the order of multiplications
   in func().  */

void abort(void);
void exit(int);

double func(const double *array) {
  double d = *array;
  if (d == 1.0)
    return d;
  else
    return d * func(array + 1);
}

int main() {
  double values[] = {__DBL_MAX__, 2.0, 0.5, 1.0};
  if (func(values) != __DBL_MAX__)
    abort();
  exit(0);
}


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
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_func:[0-9]+]] @func(%[[VALUE_array:[0-9]+]] array: ptr<const f64>) -> f64 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_d:[0-9]+]] d: f64 [storage=automatic] = read<f64>(deref(read<ptr<const f64>>(%[[VALUE_array]])));
// DEFAULT-NEXT:         if eq<f64, exceptions=observable>(read<f64>(%[[VALUE_d]]), const<f64>(1.0))
// DEFAULT-NEXT:             return read<f64>(%[[VALUE_d]]);
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             return mul<f64, rounding=nearest_even, exceptions=observable, contract=fast>(read<f64>(%[[VALUE_d]]), call<f64, signature=fn(ptr<const f64>) -> f64>(%[[VALUE_func]], ptr_offset<ptr<const f64>, subtract=false, element=f64, overflow=ub>(read<ptr<const f64>>(%[[VALUE_array]]), const<i32>(1))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_values:[0-9]+]] values: array<f64, 4> [storage=automatic] [align=16] = aggregate<array<f64, 4>, zero_fill=false>(index0 = float_narrow<f64, reason=explicit, rounding=nearest_even, exceptions=observable>(const<f80>(1.79769313486231570815E+308)), index1 = const<f64>(2.0), index2 = const<f64>(0.5), index3 = const<f64>(1.0));
// DEFAULT-NEXT:         if ne<f64, exceptions=observable>(call<f64, signature=fn(ptr<const f64>) -> f64>(%[[VALUE_func]], pointer_cast<ptr<const f64>, reason=arg>(array_decay<ptr<f64>, length=Some(4)>(%[[VALUE_values]]))), float_narrow<f64, reason=explicit, rounding=nearest_even, exceptions=observable>(const<f80>(1.79769313486231570815E+308)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
