extern void abort();

#define HOST_WIDE_INT          long
#define HOST_BITS_PER_WIDE_INT (sizeof(long) * 8)

struct tree_type {
  unsigned int precision : 9;
};

int sign_bit_p(struct tree_type *t, HOST_WIDE_INT val_hi,
               unsigned HOST_WIDE_INT val_lo) {
  unsigned HOST_WIDE_INT mask_lo, lo;
  HOST_WIDE_INT          mask_hi, hi;
  int                    width = t->precision;

  if (width > HOST_BITS_PER_WIDE_INT) {
    hi = (unsigned HOST_WIDE_INT)1 << (width - HOST_BITS_PER_WIDE_INT - 1);
    lo = 0;

    mask_hi =
        ((unsigned HOST_WIDE_INT) - 1 >> (2 * HOST_BITS_PER_WIDE_INT - width));
    mask_lo = -1;
  } else {
    hi = 0;
    lo = (unsigned HOST_WIDE_INT)1 << (width - 1);

    mask_hi = 0;
    mask_lo =
        ((unsigned HOST_WIDE_INT) - 1 >> (HOST_BITS_PER_WIDE_INT - width));
  }

  if ((val_hi & mask_hi) == hi && (val_lo & mask_lo) == lo)
    return 1;

  return 0;
}

int main() {
  struct tree_type t;
  t.precision = 1;
  if (!sign_bit_p(&t, 0, -1))
    abort();
  return 0;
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
// DEFAULT-NEXT:     type @type[[TYPE_tree_type:[0-9]+]] tree_type = struct {
// DEFAULT-NEXT:         field0 precision: u32 : 9;
// DEFAULT-NEXT:     } [size=4, align=4, offsets=[0], bit_offsets=[Some(0)], bit_units=[(0, 2)], field_units=[Some(0)]];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_sign_bit_p:[0-9]+]] @sign_bit_p(%[[VALUE_t:[0-9]+]] t: ptr<@type[[TYPE_tree_type]]>, %[[VALUE_val_hi:[0-9]+]] val_hi: i64, %[[VALUE_val_lo:[0-9]+]] val_lo: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_mask_lo:[0-9]+]] mask_lo: u64 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_lo:[0-9]+]] lo: u64 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_mask_hi:[0-9]+]] mask_hi: i64 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_hi:[0-9]+]] hi: i64 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_width:[0-9]+]] width: i32 [storage=automatic] = reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield0<unit=0, bytes=0..2, bits=0..9>(deref(read<ptr<@type[[TYPE_tree_type]]>>(%[[VALUE_t]])))));
// DEFAULT-NEXT:         if gt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_width]]))) [c="__size_t"], mul<u64, overflow=wrap>(size_of<u64, i64>(8) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 write<i64>(%[[VALUE_hi]], reinterpret<i64, reason=assign, fits=unknown>(shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_width]]))) [c="__size_t"], mul<u64, overflow=wrap>(size_of<u64, i64>(8) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"])));
// DEFAULT-NEXT:                 write<u64>(%[[VALUE_lo]], reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(0))));
// DEFAULT-NEXT:                 write<i64>(%[[VALUE_mask_hi]], reinterpret<i64, reason=assign, fits=unknown>(shr<u64, amount_out_of_range=ub, fill=zero_extend>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(neg<i32, overflow=ub>(const<i32>(1)))), sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(2))) [c="__size_t"], mul<u64, overflow=wrap>(size_of<u64, i64>(8) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_width]]))) [c="__size_t"]) [c="__size_t"])));
// DEFAULT-NEXT:                 write<u64>(%[[VALUE_mask_lo]], reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(neg<i32, overflow=ub>(const<i32>(1)))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 write<i64>(%[[VALUE_hi]], widen<i64, reason=assign>(const<i32>(0)));
// DEFAULT-NEXT:                 write<u64>(%[[VALUE_lo]], shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), sub<i32, overflow=ub>(read<i32>(%[[VALUE_width]]), const<i32>(1))));
// DEFAULT-NEXT:                 write<i64>(%[[VALUE_mask_hi]], widen<i64, reason=assign>(const<i32>(0)));
// DEFAULT-NEXT:                 write<u64>(%[[VALUE_mask_lo]], shr<u64, amount_out_of_range=ub, fill=zero_extend>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(neg<i32, overflow=ub>(const<i32>(1)))), sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(size_of<u64, i64>(8) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_width]]))) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         if logical_and<bool>(eq<i64>(and<i64>(read<i64>(%[[VALUE_val_hi]]), read<i64>(%[[VALUE_mask_hi]])), read<i64>(%[[VALUE_hi]])), eq<u64>(and<u64>(read<u64>(%[[VALUE_val_lo]]), read<u64>(%[[VALUE_mask_lo]])), read<u64>(%[[VALUE_lo]])))
// DEFAULT-NEXT:             return const<i32>(1);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_t_2:[0-9]+]] t: @type[[TYPE_tree_type]] [storage=automatic];
// DEFAULT-NEXT:         write<u32>(bitfield0<unit=0, bytes=0..2, bits=0..9>(%[[VALUE_t_2]]), reinterpret<u32, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:         if not<bool>(ne<i32>(call<i32, signature=fn(ptr<@type[[TYPE_tree_type]]>, i64, u64) -> i32>(%[[VALUE_sign_bit_p]], addr_of<ptr<@type[[TYPE_tree_type]]>>(%[[VALUE_t_2]]), widen<i64, reason=arg>(const<i32>(0)), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(neg<i32, overflow=ub>(const<i32>(1))))), const<i32>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
