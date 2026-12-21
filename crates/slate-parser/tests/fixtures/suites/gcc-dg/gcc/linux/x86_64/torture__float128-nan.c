/* Test __float128 NaN generation.  */
/* { dg-do run } */
/* { dg-require-effective-target fenv_exceptions } */
/* { dg-require-effective-target __float128 } */
/* { dg-require-effective-target base_quadfloat_support } */
/* { dg-options "" } */
/* { dg-add-options __float128 } */

#include <fenv.h>
#include <stdbool.h>
#include <stdint.h>

typedef union
{
  __float128 value;

  struct
#ifdef __MINGW32__
  /* Make sure we are using gnu-style bitfield handling.  */
  __attribute__ ((gcc_struct))
#endif
  {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    unsigned negative:1;
    unsigned exponent:15;
    unsigned quiet_nan:1;
    uint64_t mant_high:47;
    uint64_t mant_low:64;
#else
    uint64_t mant_low:64;
    uint64_t mant_high:47;
    unsigned quiet_nan:1;
    unsigned exponent:15;
    unsigned negative:1;
#endif
  } nan;

} ieee854_float128;

bool
__attribute__((noinline, noclone))
check_nan (__float128 val, bool quiet)
{
  ieee854_float128 u;
  volatile __float128 tmp;

  u.value = val;

  if (u.nan.exponent != 0x7fff
      || (u.nan.quiet_nan | u.nan.mant_high | u.nan.mant_low) == 0
      || u.nan.quiet_nan != quiet)
    return false;

  if (!__builtin_isnan (u.value))
    return false;

  feclearexcept (FE_INVALID);

  tmp = u.value + u.value;

  if ((fetestexcept (FE_INVALID) != 0) == quiet)
    return false;

  return true;
}

int
main (void)
{
  __float128 nan;

  nan = __builtin_nanq ("");

  if (!check_nan (nan, true))
    __builtin_abort ();

  nan = __builtin_nanq ("0x0");

  if (!check_nan (nan, true))
    __builtin_abort ();

  nan = __builtin_nanq ("0x1");

  if (!check_nan (nan, true))
    __builtin_abort ();

  nan = __builtin_nansq ("");

  if (!check_nan (nan, false))
    __builtin_abort ();

  nan = __builtin_nansq ("0x0");

  if (!check_nan (nan, false))
    __builtin_abort ();

  nan = __builtin_nansq ("0x1");

  if (!check_nan (nan, false))
    __builtin_abort ();

  return 0;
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
// DEFAULT-NEXT:     type @type[[TYPE___uint64_t:[0-9]+]] __uint64_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_uint64_t:[0-9]+]] uint64_t = u64 [c="__uint64_t"];
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = union {
// DEFAULT-NEXT:         field0 value: f128;
// DEFAULT-NEXT:         field1 nan: @type[[TYPE1:[0-9]+]];
// DEFAULT-NEXT:     } [size=16, align=16, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE1]] = struct {
// DEFAULT-NEXT:         field0 mant_low: u64 : 64 [c="uint64_t"];
// DEFAULT-NEXT:         field1 mant_high: u64 : 47 [c="uint64_t"];
// DEFAULT-NEXT:         field2 quiet_nan: u32 : 1;
// DEFAULT-NEXT:         field3 exponent: u32 : 15;
// DEFAULT-NEXT:         field4 negative: u32 : 1;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8, 13, 14, 15], bit_offsets=[Some(0), Some(64), Some(111), Some(112), Some(127)], bit_units=[(0, 16)], field_units=[Some(0), Some(0), Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     type @type[[TYPE_ieee854_float128:[0-9]+]] ieee854_float128 = @type[[TYPE0]];
// DEFAULT-NEXT:     fn %[[VALUE_feclearexcept:[0-9]+]] @feclearexcept(%[[VALUE___excepts:[0-9]+]] __excepts: i32) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_fetestexcept:[0-9]+]] @fetestexcept(%[[VALUE___excepts_2:[0-9]+]] __excepts: i32) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_check_nan:[0-9]+]] @check_nan(%[[VALUE_val:[0-9]+]] val: f128, %[[VALUE_quiet:[0-9]+]] quiet: bool) -> bool [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_u:[0-9]+]] u: @type[[TYPE0]] [storage=automatic] [c="ieee854_float128"];
// DEFAULT-NEXT:         let %[[VALUE_tmp:[0-9]+]] tmp: volatile f128 [storage=automatic];
// DEFAULT-NEXT:         write<f128>(field0(%[[VALUE_u]]), read<f128>(%[[VALUE_val]]));
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield3<unit=0, bytes=0..16, bits=112..127>(field1(%[[VALUE_u]])))), const<i32>(32767)), eq<u64>(or<u64>(or<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield2<unit=0, bytes=0..16, bits=111..112>(field1(%[[VALUE_u]])))))) [c="uint64_t"], read<u64>(bitfield1<unit=0, bytes=0..16, bits=64..111>(field1(%[[VALUE_u]]))) [c="uint64_t"]) [c="uint64_t"], read<u64>(bitfield0<unit=0, bytes=0..16, bits=0..64>(field1(%[[VALUE_u]]))) [c="uint64_t"]) [c="uint64_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))) [c="uint64_t"])), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield2<unit=0, bytes=0..16, bits=111..112>(field1(%[[VALUE_u]])))), from_bool<i32, reason=promotion>(read<bool>(%[[VALUE_quiet]]))))
// DEFAULT-NEXT:             return const<bool>(false);
// DEFAULT-NEXT:         if not<bool>(float_class<bool, test=nan>(read<f128>(field0(%[[VALUE_u]]))))
// DEFAULT-NEXT:             return const<bool>(false);
// DEFAULT-NEXT:         call<i32, signature=fn(i32) -> i32>(%[[VALUE_feclearexcept]], const<i32>(1));
// DEFAULT-NEXT:         write<f128, volatile>(%[[VALUE_tmp]], add<f128, rounding=nearest_even, exceptions=observable, contract=fast>(read<f128>(field0(%[[VALUE_u]])), read<f128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         if eq<i32>(from_bool<i32, reason=promotion>(ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE_fetestexcept]], const<i32>(1)), const<i32>(0))), from_bool<i32, reason=promotion>(read<bool>(%[[VALUE_quiet]])))
// DEFAULT-NEXT:             return const<bool>(false);
// DEFAULT-NEXT:         return const<bool>(true);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_nan:[0-9]+]] nan: f128 [storage=automatic];
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff8000000000000000000000000000));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(true)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff8000000000000000000000000000));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(true)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff8000000000000000000000000001));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(true)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff4000000000000000000000000000));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(false)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff4000000000000000000000000000));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(false)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         write<f128>(%[[VALUE_nan]], const<f128>(bits=0x7fff0000000000000000000000000001));
// DEFAULT-NEXT:         if not<bool>(call<bool, signature=fn(f128, bool) -> bool>(%[[VALUE_check_nan]], read<f128>(%[[VALUE_nan]]), const<bool>(false)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
