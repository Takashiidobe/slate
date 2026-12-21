#ifdef __INT16_TYPE__
typedef __INT16_TYPE__ int16_t;
#else
typedef short int16_t;
#endif

#ifdef __UINT32_TYPE__
typedef __UINT32_TYPE__ uint32_t;
#else
typedef unsigned uint32_t;
#endif

#define __fake_const_swab32(x)                                                 \
  ((uint32_t)((((uint32_t)(x) & (uint32_t)0x000000ffUL) << 24) |               \
              (((uint32_t)(int16_t)(x) & (uint32_t)0x00ffff00UL) << 8) |       \
              (((uint32_t)(x) & (uint32_t)0x00ff0000UL) >> 8) |                \
              (((uint32_t)(x) & (uint32_t)0xff000000UL) >> 24)))

/* Previous version of bswap optimization failed to consider sign extension
   and as a result would replace an expression *not* doing a bswap by a
   bswap.  */

__attribute__((noinline, noclone)) uint32_t fake_bswap32(uint32_t in) {
  return __fake_const_swab32(in);
}

int main(void) {
  if (sizeof(uint32_t) * __CHAR_BIT__ != 32)
    return 0;
  if (sizeof(int16_t) * __CHAR_BIT__ != 16)
    return 0;
  if (fake_bswap32(0x81828384) != 0xff838281)
    __builtin_abort();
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
// DEFAULT-NEXT:     type @type[[TYPE_int16_t:[0-9]+]] int16_t = i16;
// DEFAULT-NEXT:     type @type[[TYPE_uint32_t:[0-9]+]] uint32_t = u32;
// DEFAULT-NEXT:     fn %[[VALUE_fake_bswap32:[0-9]+]] @fake_bswap32(%[[VALUE_in:[0-9]+]] in: u32 [c="uint32_t"]) -> u32 [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] [c="uint32_t(uint32_t)"] {
// DEFAULT-NEXT:         return or<u32>(or<u32>(or<u32>(shl<u32, overflow=wrap, amount_out_of_range=ub>(and<u32>(read<u32>(%[[VALUE_in]]) [c="uint32_t"], truncate<u32, reason=explicit, fits=always>(const<u64>(255)) [c="uint32_t"]) [c="uint32_t"], const<i32>(24)) [c="uint32_t"], shl<u32, overflow=wrap, amount_out_of_range=ub>(and<u32>(reinterpret<u32, reason=explicit, fits=unknown>(widen<i32, reason=explicit>(reinterpret<i16, reason=explicit, fits=unknown>(truncate<u16, reason=explicit, fits=unknown>(read<u32>(%[[VALUE_in]]) [c="uint32_t"])) [c="int16_t"])) [c="uint32_t"], truncate<u32, reason=explicit, fits=always>(const<u64>(16776960)) [c="uint32_t"]) [c="uint32_t"], const<i32>(8)) [c="uint32_t"]) [c="uint32_t"], shr<u32, amount_out_of_range=ub, fill=zero_extend>(and<u32>(read<u32>(%[[VALUE_in]]) [c="uint32_t"], truncate<u32, reason=explicit, fits=always>(const<u64>(16711680)) [c="uint32_t"]) [c="uint32_t"], const<i32>(8)) [c="uint32_t"]) [c="uint32_t"], shr<u32, amount_out_of_range=ub, fill=zero_extend>(and<u32>(read<u32>(%[[VALUE_in]]) [c="uint32_t"], truncate<u32, reason=explicit, fits=always>(const<u64>(4278190080)) [c="uint32_t"]) [c="uint32_t"], const<i32>(24)) [c="uint32_t"]) [c="uint32_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         if ne<u64>(mul<u64, overflow=wrap>(size_of<u64, u32>(4) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(32))) [c="__size_t"]) [folded=false]
// DEFAULT-NEXT:             return const<i32>(0);
// DEFAULT-NEXT:         if ne<u64>(mul<u64, overflow=wrap>(size_of<u64, i16>(2) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(16))) [c="__size_t"]) [folded=false]
// DEFAULT-NEXT:             return const<i32>(0);
// DEFAULT-NEXT:         if ne<u32>(call<u32, signature=fn(u32) -> u32>(%[[VALUE_fake_bswap32]], reinterpret<u32, reason=arg>(const<u32>(2172814212)) [c="uint32_t"]) [c="uint32_t"], reinterpret<u32, reason=usual_arith>(const<u32>(4286808705)) [c="uint32_t"])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
