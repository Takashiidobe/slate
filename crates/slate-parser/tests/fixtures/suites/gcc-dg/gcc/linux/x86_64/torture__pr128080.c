/* PR tree-optimization/128080 */
/* { dg-do run } */
/* The permutations are merged only when optimizing.  */
/* { dg-skip-if "" { *-*-* } { "-O0" } { "" } } */
/* { dg-additional-options "-Wno-psabi" } */

typedef signed char V __attribute__((vector_size (256)));

/* 255, 254, ..., 0.  */
#define R1(n) (255 - (n))
#define R4(n) R1 (n), R1 (n + 1), R1 (n + 2), R1 (n + 3)
#define R16(n) R4 (n), R4 (n + 4), R4 (n + 8), R4 (n + 12)
#define R64(n) R16 (n), R16 (n + 16), R16 (n + 32), R16 (n + 48)

V x, b, r;

__attribute__((noipa)) void
f (void)
{
  /* c[i] = b[255 - i].  */
  V c = __builtin_shufflevector (b, b, R64 (0), R64 (64), R64 (128), R64 (192));
  /* Index -1 selects element 511 of { x, c }, i.e. c[255] = b[0].  */
  V m = { 0, -1 };
  r = __builtin_shuffle (x, c, m);
}

int
main ()
{
  for (int i = 0; i < 256; i++)
    {
      x[i] = 1;
      b[i] = 2;
    }
  f ();
  if (r[0] != 1 || r[1] != 2)
    __builtin_abort ();
  return 0;
}

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu23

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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<i8, 256>;
// DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     global %[[VALUE_r:[0-9]+]] r: vector<i8, 256> [storage=static] [linkage=external] [c="V"];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_c:[0-9]+]] c: vector<i8, 256> [storage=automatic] = shuffle<vector<i8, 256>, mask=[255, 254, 253, 252, 251, 250, 249, 248, 247, 246, 245, 244, 243, 242, 241, 240, 239, 238, 237, 236, 235, 234, 233, 232, 231, 230, 229, 228, 227, 226, 225, 224, 223, 222, 221, 220, 219, 218, 217, 216, 215, 214, 213, 212, 211, 210, 209, 208, 207, 206, 205, 204, 203, 202, 201, 200, 199, 198, 197, 196, 195, 194, 193, 192, 191, 190, 189, 188, 187, 186, 185, 184, 183, 182, 181, 180, 179, 178, 177, 176, 175, 174, 173, 172, 171, 170, 169, 168, 167, 166, 165, 164, 163, 162, 161, 160, 159, 158, 157, 156, 155, 154, 153, 152, 151, 150, 149, 148, 147, 146, 145, 144, 143, 142, 141, 140, 139, 138, 137, 136, 135, 134, 133, 132, 131, 130, 129, 128, 127, 126, 125, 124, 123, 122, 121, 120, 119, 118, 117, 116, 115, 114, 113, 112, 111, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101, 100, 99, 98, 97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66, 65, 64, 63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0]>(read<vector<i8, 256>>(%[[VALUE_b]]) [c="V"], read<vector<i8, 256>>(%[[VALUE_b]]) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i8, 256> [storage=automatic] = aggregate<vector<i8, 256>, zero_fill=true>(index0 = truncate<i8, reason=assign, fits=always>(const<i32>(0)), index1 = truncate<i8, reason=assign, fits=unknown>(neg<i32, overflow=ub>(const<i32>(1)))) [c="V"];
// DEFAULT-NEXT:         write<vector<i8, 256>>(%[[VALUE_r]], shuffle<vector<i8, 256>, mask=dynamic(read<vector<i8, 256>>(%[[VALUE_m]]) [c="V"])>(read<vector<i8, 256>>(%[[VALUE_x]]) [c="V"], read<vector<i8, 256>>(%[[VALUE_c]]) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         for %[[VALUE0:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), const<i32>(256))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     write<i8>(lane(%[[VALUE_x]], read<i32>(%[[VALUE_i]])), truncate<i8, reason=assign, fits=always>(const<i32>(1)));
// DEFAULT-NEXT:                     write<i8>(lane(%[[VALUE_b]], read<i32>(%[[VALUE_i]])), truncate<i8, reason=assign, fits=always>(const<i32>(2)));
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_f]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(0)))), const<i32>(1)), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(1)))), const<i32>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
