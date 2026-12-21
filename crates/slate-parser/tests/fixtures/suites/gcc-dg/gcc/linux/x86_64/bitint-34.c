/* PR c/102989 */
/* Test that -funsigned-bitfields doesn't affect _BitInt bit-fields which are always signed.  */
/* { dg-do run { target bitint } } */
/* { dg-options "-std=c23 -funsigned-bitfields" } */

struct S { _BitInt(22) a : 7; signed _BitInt(22) b : 7; unsigned _BitInt(22) c : 7; } s;

int
main ()
{
  s.a = -64;
  s.b = -64;
  s.c = -64;
  if (s.a != -64 || s.b != -64 || s.c != 64)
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
// DEFAULT-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// DEFAULT-NEXT:         field0 a: i22b : 7;
// DEFAULT-NEXT:         field1 b: i22b : 7;
// DEFAULT-NEXT:         field2 c: u22b : 7;
// DEFAULT-NEXT:     } [size=4, align=4, offsets=[0, 0, 1], bit_offsets=[Some(0), Some(7), Some(14)], bit_units=[(0, 3)], field_units=[Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     global %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         write<i22b>(bitfield0<unit=0, bytes=0..3, bits=0..7>(%[[VALUE_s]]), truncate<i22b, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(64))));
// DEFAULT-NEXT:         write<i22b>(bitfield1<unit=0, bytes=0..3, bits=7..14>(%[[VALUE_s]]), truncate<i22b, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(64))));
// DEFAULT-NEXT:         write<u22b>(bitfield2<unit=0, bytes=0..3, bits=14..21>(%[[VALUE_s]]), reinterpret<u22b, reason=assign, fits=unknown>(truncate<i22b, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(64)))));
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(ne<i32>(widen<i32, reason=usual_arith>(read<i22b>(bitfield0<unit=0, bytes=0..3, bits=0..7>(%[[VALUE_s]]))), neg<i32, overflow=ub>(const<i32>(64))), ne<i32>(widen<i32, reason=usual_arith>(read<i22b>(bitfield1<unit=0, bytes=0..3, bits=7..14>(%[[VALUE_s]]))), neg<i32, overflow=ub>(const<i32>(64)))), ne<i32>(reinterpret<i32, reason=usual_arith, fits=unknown>(widen<u32, reason=usual_arith>(read<u22b>(bitfield2<unit=0, bytes=0..3, bits=14..21>(%[[VALUE_s]])))), const<i32>(64)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
