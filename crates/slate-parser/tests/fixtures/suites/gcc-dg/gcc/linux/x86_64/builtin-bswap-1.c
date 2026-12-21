/* { dg-do compile } */
/* { dg-require-effective-target stdint_types } */
/* { dg-options "" } */
/* { dg-final { scan-assembler-not "__builtin_" } } */

#include <stdint.h>

uint16_t foo16 (uint16_t a)
{
  uint16_t b;

  b = __builtin_bswap16 (a);

  return b;
}

uint32_t foo32 (uint32_t a)
{
  uint32_t b;

  b = __builtin_bswap32 (a);

  return b;
}

uint64_t foo64 (uint64_t a)
{
  uint64_t b;

  b = __builtin_bswap64 (a);

  return b;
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
// DEFAULT-NEXT:     type @type[[TYPE___uint16_t:[0-9]+]] __uint16_t = u16;
// DEFAULT-NEXT:     type @type[[TYPE___uint32_t:[0-9]+]] __uint32_t = u32;
// DEFAULT-NEXT:     type @type[[TYPE___uint64_t:[0-9]+]] __uint64_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_uint16_t:[0-9]+]] uint16_t = u16 [c="__uint16_t"];
// DEFAULT-NEXT:     type @type[[TYPE_uint32_t:[0-9]+]] uint32_t = u32 [c="__uint32_t"];
// DEFAULT-NEXT:     type @type[[TYPE_uint64_t:[0-9]+]] uint64_t = u64 [c="__uint64_t"];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_bswap16:[0-9]+]] @__builtin_bswap16(%[[VALUE0:[0-9]+]] <unnamed>: u16) -> u16 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_foo16:[0-9]+]] @foo16(%[[VALUE_a:[0-9]+]] a: u16 [c="uint16_t"]) -> u16 [linkage=external] [fallthrough=ub_if_used] [c="uint16_t(uint16_t)"] {
// DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: u16 [storage=automatic] [c="uint16_t"];
// DEFAULT-NEXT:         write<u16>(%[[VALUE_b]], reinterpret<u16, reason=assign>(call<u16, signature=fn(u16) -> u16>(%[[VALUE___builtin_bswap16]], reinterpret<u16, reason=arg>(read<u16>(%[[VALUE_a]]) [c="uint16_t"]))) [c="uint16_t"]) [c="uint16_t"];
// DEFAULT-NEXT:         return read<u16>(%[[VALUE_b]]) [c="uint16_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_bswap32:[0-9]+]] @__builtin_bswap32(%[[VALUE1:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_foo32:[0-9]+]] @foo32(%[[VALUE_a_2:[0-9]+]] a: u32 [c="uint32_t"]) -> u32 [linkage=external] [fallthrough=ub_if_used] [c="uint32_t(uint32_t)"] {
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: u32 [storage=automatic] [c="uint32_t"];
// DEFAULT-NEXT:         write<u32>(%[[VALUE_b_2]], reinterpret<u32, reason=assign>(call<u32, signature=fn(u32) -> u32>(%[[VALUE___builtin_bswap32]], reinterpret<u32, reason=arg>(read<u32>(%[[VALUE_a_2]]) [c="uint32_t"]))) [c="uint32_t"]) [c="uint32_t"];
// DEFAULT-NEXT:         return read<u32>(%[[VALUE_b_2]]) [c="uint32_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_bswap64:[0-9]+]] @__builtin_bswap64(%[[VALUE2:[0-9]+]] <unnamed>: u64) -> u64 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_foo64:[0-9]+]] @foo64(%[[VALUE_a_3:[0-9]+]] a: u64 [c="uint64_t"]) -> u64 [linkage=external] [fallthrough=ub_if_used] [c="uint64_t(uint64_t)"] {
// DEFAULT-NEXT:         let %[[VALUE_b_3:[0-9]+]] b: u64 [storage=automatic] [c="uint64_t"];
// DEFAULT-NEXT:         write<u64>(%[[VALUE_b_3]], reinterpret<u64, reason=assign>(call<u64, signature=fn(u64) -> u64>(%[[VALUE___builtin_bswap64]], reinterpret<u64, reason=arg>(read<u64>(%[[VALUE_a_3]]) [c="uint64_t"]))) [c="uint64_t"]) [c="uint64_t"];
// DEFAULT-NEXT:         return read<u64>(%[[VALUE_b_3]]) [c="uint64_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
