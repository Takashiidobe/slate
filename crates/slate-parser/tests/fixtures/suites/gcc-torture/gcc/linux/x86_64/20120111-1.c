#include <stdint.h>
#include <stdlib.h>

uint32_t f0a(uint64_t arg2) __attribute__((noinline));

uint32_t f0a(uint64_t arg) { return ~((unsigned)(arg > -3)); }

int main() {
  uint32_t r1;
  r1 = f0a(12094370573988097329ULL);
  if (r1 != ~0U)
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
// DEFAULT-NEXT:     type @type[[TYPE___uint32_t:[0-9]+]] __uint32_t = u32;
// DEFAULT-NEXT:     type @type[[TYPE___uint64_t:[0-9]+]] __uint64_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_uint32_t:[0-9]+]] uint32_t = u32 [c="__uint32_t"];
// DEFAULT-NEXT:     type @type[[TYPE_uint64_t:[0-9]+]] uint64_t = u64 [c="__uint64_t"];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn] [cold];
// DEFAULT-NEXT:     fn %[[VALUE_f0a:[0-9]+]] @f0a(%[[VALUE_arg:[0-9]+]] arg: u64 [c="uint64_t"]) -> u32 [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] [c="uint32_t(uint64_t)"] {
// DEFAULT-NEXT:         return reinterpret<u32, reason=return>(not<u32>(from_bool<u32, reason=explicit>(gt<u64>(read<u64>(%[[VALUE_arg]]) [c="uint64_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(neg<i32, overflow=ub>(const<i32>(3)))) [c="uint64_t"])))) [c="uint32_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_r1:[0-9]+]] r1: u32 [storage=automatic] [c="uint32_t"];
// DEFAULT-NEXT:         write<u32>(%[[VALUE_r1]], call<u32, signature=fn(u64) -> u32>(%[[VALUE_f0a]], reinterpret<u64, reason=arg>(const<u64>(12094370573988097329)) [c="uint64_t"]) [c="uint32_t"]) [c="uint32_t"];
// DEFAULT-NEXT:         if ne<u32>(read<u32>(%[[VALUE_r1]]) [c="uint32_t"], reinterpret<u32, reason=usual_arith>(not<u32>(const<u32>(0))) [c="uint32_t"])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
