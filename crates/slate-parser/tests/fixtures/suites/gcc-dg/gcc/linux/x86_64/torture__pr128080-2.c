/* PR tree-optimization/128080 */
/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi" } */

typedef signed char V __attribute__((vector_size (256)));

/* 0, 257, 258, ..., 511.  */
#define M1(n) ((n) == 0 ? 0 : 256 + (n))
#define M4(n) M1 (n), M1 (n + 1), M1 (n + 2), M1 (n + 3)
#define M16(n) M4 (n), M4 (n + 4), M4 (n + 8), M4 (n + 12)
#define M64(n) M16 (n), M16 (n + 16), M16 (n + 32), M16 (n + 48)

V x, b, r;

__attribute__((noipa)) void
f (void)
{
  /* c = { x[0], b[1], b[2], ..., b[255] }.  */
  V c = __builtin_shufflevector (x, b, M64 (0), M64 (64), M64 (128), M64 (192));
  /* d = { c[1], c[0], ... } = { b[1], x[0], ... }.  */
  V m = { 1, 0 };
  r = __builtin_shuffle (c, m);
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
  if (r[0] != 2 || r[1] != 1)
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
// DEFAULT-NEXT:         let %[[VALUE_c:[0-9]+]] c: vector<i8, 256> [storage=automatic] = shuffle<vector<i8, 256>, mask=[0, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408, 409, 410, 411, 412, 413, 414, 415, 416, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 444, 445, 446, 447, 448, 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 467, 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511]>(read<vector<i8, 256>>(%[[VALUE_x]]) [c="V"], read<vector<i8, 256>>(%[[VALUE_b]]) [c="V"]) [c="V"] [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_m:[0-9]+]] m: vector<i8, 256> [storage=automatic] = aggregate<vector<i8, 256>, zero_fill=true>(index0 = truncate<i8, reason=assign, fits=always>(const<i32>(1)), index1 = truncate<i8, reason=assign, fits=always>(const<i32>(0))) [c="V"];
// DEFAULT-NEXT:         write<vector<i8, 256>>(%[[VALUE_r]], shuffle<vector<i8, 256>, mask=dynamic(read<vector<i8, 256>>(%[[VALUE_m]]) [c="V"])>(read<vector<i8, 256>>(%[[VALUE_c]]) [c="V"]) [c="V"]) [c="V"];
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
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(0)))), const<i32>(2)), ne<i32>(widen<i32, reason=promotion>(read<i8>(lane(%[[VALUE_r]], const<i32>(1)))), const<i32>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
