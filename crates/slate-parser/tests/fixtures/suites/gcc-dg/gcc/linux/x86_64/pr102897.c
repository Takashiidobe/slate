/* { dg-do compile } */
/* Specify C99 to avoid the warning/error on compound literals.  */
/* { dg-options "-O1 -std=c99 -Wno-psabi" } */

/* Verify that there is no ICE.  */

typedef __attribute__((vector_size(8))) signed char int8x8_t;
typedef __attribute__((vector_size(8))) unsigned char uint8x8_t;

int8x8_t fn1 (int8x8_t val20, char tmp)
{
  uint8x8_t __trans_tmp_3;
  __trans_tmp_3 = (uint8x8_t){tmp};
  int8x8_t __a = (int8x8_t) __trans_tmp_3;
  return __builtin_shuffle (__a, val20, (uint8x8_t){0});
}

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT c99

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
// DEFAULT-NEXT:     type @type[[TYPE_int8x8_t:[0-9]+]] int8x8_t = vector<i8, 8>;
// DEFAULT-NEXT:     type @type[[TYPE_uint8x8_t:[0-9]+]] uint8x8_t = vector<u8, 8>;
// DEFAULT-NEXT:     fn %[[VALUE_fn1:[0-9]+]] @fn1(%[[VALUE_val20:[0-9]+]] val20: vector<i8, 8> [c="int8x8_t"], %[[VALUE_tmp:[0-9]+]] tmp: i8) -> vector<i8, 8> [linkage=external] [abi=sysv64(coerce<f64>, scalar) -> coerce<f64>] [fallthrough=ub_if_used] [c="int8x8_t(int8x8_t, char)"] {
// DEFAULT-NEXT:         let %[[VALUE___trans_tmp_3:[0-9]+]] __trans_tmp_3: vector<u8, 8> [storage=automatic] [c="uint8x8_t"];
// DEFAULT-NEXT:         write<vector<u8, 8>>(%[[VALUE___trans_tmp_3]], read<vector<u8, 8>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<u8, 8>, zero_fill=true>(index0 = reinterpret<u8, reason=assign, fits=unknown>(read<i8>(%[[VALUE_tmp]])))) [c="uint8x8_t"]) [c="uint8x8_t"];
// DEFAULT-NEXT:         let %[[VALUE___a:[0-9]+]] __a: vector<i8, 8> [storage=automatic] = vector_bit_cast<vector<i8, 8>, reason=explicit>(read<vector<u8, 8>>(%[[VALUE___trans_tmp_3]]) [c="uint8x8_t"]) [c="int8x8_t"] [c="int8x8_t"];
// DEFAULT-NEXT:         return shuffle<vector<i8, 8>, mask=dynamic(read<vector<u8, 8>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<u8, 8>, zero_fill=true>(index0 = reinterpret<u8, reason=assign, fits=unknown>(truncate<i8, reason=assign, fits=always>(const<i32>(0))))) [c="uint8x8_t"])>(read<vector<i8, 8>>(%[[VALUE___a]]) [c="int8x8_t"], read<vector<i8, 8>>(%[[VALUE_val20]]) [c="int8x8_t"]) [c="int8x8_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
