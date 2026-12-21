#include <assert.h>
#include <limits.h>

#if __INT_MAX__ > 2147483647L
#if __INT_MAX__ >= 9223372036854775807L
#define BITSIZEOF_INT 64
#else
#define BITSIZEOF_INT 32
#endif
#else
#if __INT_MAX__ >= 2147483647L
#define BITSIZEOF_INT 32
#else
#define BITSIZEOF_INT 16
#endif
#endif

#if __LONG_MAX__ > 2147483647L
#if __LONG_MAX__ >= 9223372036854775807L
#define BITSIZEOF_LONG 64
#else
#define BITSIZEOF_LONG 32
#endif
#else
#define BITSIZEOF_LONG 32
#endif

#if __LONG_LONG_MAX__ > 2147483647L
#if __LONG_LONG_MAX__ >= 9223372036854775807L
#define BITSIZEOF_LONG_LONG 64
#else
#define BITSIZEOF_LONG_LONG 32
#endif
#else
#define BITSIZEOF_LONG_LONG 32
#endif

#define MAKE_FUNS(suffix, type)                                                \
  int my_ffs##suffix(type x) {                                                 \
    int i;                                                                     \
    if (x == 0)                                                                \
      return 0;                                                                \
    for (i = 0; i < CHAR_BIT * sizeof(type); i++)                              \
      if (x & ((type)1 << i))                                                  \
        break;                                                                 \
    return i + 1;                                                              \
  }                                                                            \
                                                                               \
  int my_ctz##suffix(type x) {                                                 \
    int i;                                                                     \
    for (i = 0; i < CHAR_BIT * sizeof(type); i++)                              \
      if (x & ((type)1 << i))                                                  \
        break;                                                                 \
    return i;                                                                  \
  }                                                                            \
                                                                               \
  int my_clz##suffix(type x) {                                                 \
    int i;                                                                     \
    for (i = 0; i < CHAR_BIT * sizeof(type); i++)                              \
      if (x & ((type)1 << ((CHAR_BIT * sizeof(type)) - i - 1)))                \
        break;                                                                 \
    return i;                                                                  \
  }                                                                            \
                                                                               \
  int my_clrsb##suffix(type x) {                                               \
    int i;                                                                     \
    int leading = (x >> CHAR_BIT * sizeof(type) - 1) & 1;                      \
    for (i = 1; i < CHAR_BIT * sizeof(type); i++)                              \
      if (((x >> ((CHAR_BIT * sizeof(type)) - i - 1)) & 1) != leading)         \
        break;                                                                 \
    return i - 1;                                                              \
  }                                                                            \
                                                                               \
  int my_popcount##suffix(type x) {                                            \
    int i;                                                                     \
    int count = 0;                                                             \
    for (i = 0; i < CHAR_BIT * sizeof(type); i++)                              \
      if (x & ((type)1 << i))                                                  \
        count++;                                                               \
    return count;                                                              \
  }                                                                            \
                                                                               \
  int my_parity##suffix(type x) {                                              \
    int i;                                                                     \
    int count = 0;                                                             \
    for (i = 0; i < CHAR_BIT * sizeof(type); i++)                              \
      if (x & ((type)1 << i))                                                  \
        count++;                                                               \
    return count & 1;                                                          \
  }

MAKE_FUNS(, unsigned);
MAKE_FUNS(l, unsigned long);
MAKE_FUNS(ll, unsigned long long);

extern void abort(void);
extern void exit(int);

#define NUMS16                                                                 \
  {0x0000U, 0x0001U, 0x8000U, 0x0002U, 0x4000U, 0x0100U,                       \
   0x0080U, 0xa5a5U, 0x5a5aU, 0xcafeU, 0xffffU}

#define NUMS32                                                                 \
  {0x00000000UL, 0x00000001UL, 0x80000000UL, 0x00000002UL, 0x40000000UL,       \
   0x00010000UL, 0x00008000UL, 0xa5a5a5a5UL, 0x5a5a5a5aUL, 0xcafe0000UL,       \
   0x00cafe00UL, 0x0000cafeUL, 0xffffffffUL}

#define NUMS64                                                                 \
  {0x0000000000000000ULL, 0x0000000000000001ULL, 0x8000000000000000ULL,        \
   0x0000000000000002ULL, 0x4000000000000000ULL, 0x0000000100000000ULL,        \
   0x0000000080000000ULL, 0xa5a5a5a5a5a5a5a5ULL, 0x5a5a5a5a5a5a5a5aULL,        \
   0xcafecafe00000000ULL, 0x0000cafecafe0000ULL, 0x00000000cafecafeULL,        \
   0xffffffffffffffffULL}

unsigned int ints[] =
#if BITSIZEOF_INT == 64
    NUMS64;
#elif BITSIZEOF_INT == 32
    NUMS32;
#else
    NUMS16;
#endif

unsigned long longs[] =
#if BITSIZEOF_LONG == 64
    NUMS64;
#else
    NUMS32;
#endif

unsigned long long longlongs[] =
#if BITSIZEOF_LONG_LONG == 64
    NUMS64;
#else
    NUMS32;
#endif

#define N(table) (sizeof(table) / sizeof(table[0]))

int main(void) {
  int i;

  for (i = 0; i < N(ints); i++) {
    if (__builtin_ffs(ints[i]) != my_ffs(ints[i]))
      abort();
    if (ints[i] != 0 && __builtin_clz(ints[i]) != my_clz(ints[i]))
      abort();
    if (ints[i] != 0 && __builtin_ctz(ints[i]) != my_ctz(ints[i]))
      abort();
    if (__builtin_clrsb(ints[i]) != my_clrsb(ints[i]))
      abort();
    if (__builtin_popcount(ints[i]) != my_popcount(ints[i]))
      abort();
    if (__builtin_parity(ints[i]) != my_parity(ints[i]))
      abort();
  }

  for (i = 0; i < N(longs); i++) {
    if (__builtin_ffsl(longs[i]) != my_ffsl(longs[i]))
      abort();
    if (longs[i] != 0 && __builtin_clzl(longs[i]) != my_clzl(longs[i]))
      abort();
    if (longs[i] != 0 && __builtin_ctzl(longs[i]) != my_ctzl(longs[i]))
      abort();
    if (__builtin_clrsbl(longs[i]) != my_clrsbl(longs[i]))
      abort();
    if (__builtin_popcountl(longs[i]) != my_popcountl(longs[i]))
      abort();
    if (__builtin_parityl(longs[i]) != my_parityl(longs[i]))
      abort();
  }

  for (i = 0; i < N(longlongs); i++) {
    if (__builtin_ffsll(longlongs[i]) != my_ffsll(longlongs[i]))
      abort();
    if (longlongs[i] != 0 &&
        __builtin_clzll(longlongs[i]) != my_clzll(longlongs[i]))
      abort();
    if (longlongs[i] != 0 &&
        __builtin_ctzll(longlongs[i]) != my_ctzll(longlongs[i]))
      abort();
    if (__builtin_clrsbll(longlongs[i]) != my_clrsbll(longlongs[i]))
      abort();
    if (__builtin_popcountll(longlongs[i]) != my_popcountll(longlongs[i]))
      abort();
    if (__builtin_parityll(longlongs[i]) != my_parityll(longlongs[i]))
      abort();
  }

  /* Test constant folding.  */

#define TEST(x, suffix)                                                        \
  if (__builtin_ffs##suffix(x) != my_ffs##suffix(x))                           \
    abort();                                                                   \
  if (x != 0 && __builtin_clz##suffix(x) != my_clz##suffix(x))                 \
    abort();                                                                   \
  if (x != 0 && __builtin_ctz##suffix(x) != my_ctz##suffix(x))                 \
    abort();                                                                   \
  if (__builtin_clrsb##suffix(x) != my_clrsb##suffix(x))                       \
    abort();                                                                   \
  if (__builtin_popcount##suffix(x) != my_popcount##suffix(x))                 \
    abort();                                                                   \
  if (__builtin_parity##suffix(x) != my_parity##suffix(x))                     \
    abort();

#if BITSIZEOF_INT == 32
  TEST(0x00000000UL, );
  TEST(0x00000001UL, );
  TEST(0x80000000UL, );
  TEST(0x40000000UL, );
  TEST(0x00010000UL, );
  TEST(0x00008000UL, );
  TEST(0xa5a5a5a5UL, );
  TEST(0x5a5a5a5aUL, );
  TEST(0xcafe0000UL, );
  TEST(0x00cafe00UL, );
  TEST(0x0000cafeUL, );
  TEST(0xffffffffUL, );
#endif

#if BITSIZEOF_LONG_LONG == 64
  TEST(0x0000000000000000ULL, ll);
  TEST(0x0000000000000001ULL, ll);
  TEST(0x8000000000000000ULL, ll);
  TEST(0x0000000000000002ULL, ll);
  TEST(0x4000000000000000ULL, ll);
  TEST(0x0000000100000000ULL, ll);
  TEST(0x0000000080000000ULL, ll);
  TEST(0xa5a5a5a5a5a5a5a5ULL, ll);
  TEST(0x5a5a5a5a5a5a5a5aULL, ll);
  TEST(0xcafecafe00000000ULL, ll);
  TEST(0x0000cafecafe0000ULL, ll);
  TEST(0x00000000cafecafeULL, ll);
  TEST(0xffffffffffffffffULL, ll);
#endif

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
// DEFAULT-NEXT:     global %[[VALUE_ints:[0-9]+]] ints: array<u32, 13> [storage=static] [align=16] = aggregate<array<u32, 13>, zero_fill=false>(index0 = truncate<u32, reason=assign, fits=always>(const<u64>(0)), index1 = truncate<u32, reason=assign, fits=always>(const<u64>(1)), index2 = truncate<u32, reason=assign, fits=always>(const<u64>(2147483648)), index3 = truncate<u32, reason=assign, fits=always>(const<u64>(2)), index4 = truncate<u32, reason=assign, fits=always>(const<u64>(1073741824)), index5 = truncate<u32, reason=assign, fits=always>(const<u64>(65536)), index6 = truncate<u32, reason=assign, fits=always>(const<u64>(32768)), index7 = truncate<u32, reason=assign, fits=always>(const<u64>(2779096485)), index8 = truncate<u32, reason=assign, fits=always>(const<u64>(1515870810)), index9 = truncate<u32, reason=assign, fits=always>(const<u64>(3405643776)), index10 = truncate<u32, reason=assign, fits=always>(const<u64>(13303296)), index11 = truncate<u32, reason=assign, fits=always>(const<u64>(51966)), index12 = truncate<u32, reason=assign, fits=always>(const<u64>(4294967295))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_longs:[0-9]+]] longs: array<u64, 13> [storage=static] [align=16] = aggregate<array<u64, 13>, zero_fill=false>(index0 = reinterpret<u64, reason=assign>(const<u64>(0)), index1 = reinterpret<u64, reason=assign>(const<u64>(1)), index2 = reinterpret<u64, reason=assign>(const<u64>(9223372036854775808)), index3 = reinterpret<u64, reason=assign>(const<u64>(2)), index4 = reinterpret<u64, reason=assign>(const<u64>(4611686018427387904)), index5 = reinterpret<u64, reason=assign>(const<u64>(4294967296)), index6 = reinterpret<u64, reason=assign>(const<u64>(2147483648)), index7 = reinterpret<u64, reason=assign>(const<u64>(11936128518282651045)), index8 = reinterpret<u64, reason=assign>(const<u64>(6510615555426900570)), index9 = reinterpret<u64, reason=assign>(const<u64>(14627351832016453632)), index10 = reinterpret<u64, reason=assign>(const<u64>(223195676147712)), index11 = reinterpret<u64, reason=assign>(const<u64>(3405695742)), index12 = reinterpret<u64, reason=assign>(const<u64>(18446744073709551615))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_longlongs:[0-9]+]] longlongs: array<u64, 13> [storage=static] [align=16] = aggregate<array<u64, 13>, zero_fill=false>(index0 = const<u64>(0), index1 = const<u64>(1), index2 = const<u64>(9223372036854775808), index3 = const<u64>(2), index4 = const<u64>(4611686018427387904), index5 = const<u64>(4294967296), index6 = const<u64>(2147483648), index7 = const<u64>(11936128518282651045), index8 = const<u64>(6510615555426900570), index9 = const<u64>(14627351832016453632), index10 = const<u64>(223195676147712), index11 = const<u64>(3405695742), index12 = const<u64>(18446744073709551615)) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_my_ffs:[0-9]+]] @my_ffs(%[[VALUE_x:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         if eq<u32>(read<u32>(%[[VALUE_x]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(0)))
// DEFAULT-NEXT:             return const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE0:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(read<u32>(%[[VALUE_x]]), shl<u32, overflow=wrap, amount_out_of_range=ub>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1)), read<i32>(%[[VALUE_i]]))), const<u32>(0))
// DEFAULT-NEXT:                     break %[[VALUE0]];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_i]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_ctz:[0-9]+]] @my_ctz(%[[VALUE_x_2:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_2:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE1:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_2]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_2]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_2]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(read<u32>(%[[VALUE_x_2]]), shl<u32, overflow=wrap, amount_out_of_range=ub>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1)), read<i32>(%[[VALUE_i_2]]))), const<u32>(0))
// DEFAULT-NEXT:                     break %[[VALUE1]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_2]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clz:[0-9]+]] @my_clz(%[[VALUE_x_3:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_3:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE2:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_3]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_3]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(read<u32>(%[[VALUE_x_3]]), shl<u32, overflow=wrap, amount_out_of_range=ub>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1)), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_3]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"])), const<u32>(0))
// DEFAULT-NEXT:                     break %[[VALUE2]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_3]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clrsb:[0-9]+]] @my_clrsb(%[[VALUE_x_4:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_4:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_leading:[0-9]+]] leading: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(and<u32>(shr<u32, amount_out_of_range=ub, fill=zero_extend>(read<u32>(%[[VALUE_x_4]]), sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(1))));
// DEFAULT-NEXT:         for %[[VALUE3:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_4]], const<i32>(1));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_4]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_4]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(shr<u32, amount_out_of_range=ub, fill=zero_extend>(read<u32>(%[[VALUE_x_4]]), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_4]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(1))), reinterpret<u32, reason=usual_arith, fits=unknown>(read<i32>(%[[VALUE_leading]])))
// DEFAULT-NEXT:                     break %[[VALUE3]];
// DEFAULT-NEXT:         return sub<i32, overflow=ub>(read<i32>(%[[VALUE_i_4]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_popcount:[0-9]+]] @my_popcount(%[[VALUE_x_5:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_5:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE4:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_5]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_5]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_5]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(read<u32>(%[[VALUE_x_5]]), shl<u32, overflow=wrap, amount_out_of_range=ub>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1)), read<i32>(%[[VALUE_i_5]]))), const<u32>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_count]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_parity:[0-9]+]] @my_parity(%[[VALUE_x_6:[0-9]+]] x: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_6:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count_2:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE5:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_6]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_6]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_6]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u32>(and<u32>(read<u32>(%[[VALUE_x_6]]), shl<u32, overflow=wrap, amount_out_of_range=ub>(reinterpret<u32, reason=explicit, fits=always>(const<i32>(1)), read<i32>(%[[VALUE_i_6]]))), const<u32>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count_2]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return and<i32>(read<i32>(%[[VALUE_count_2]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_ffsl:[0-9]+]] @my_ffsl(%[[VALUE_x_7:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_7:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         if eq<u64>(read<u64>(%[[VALUE_x_7]]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             return const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE6:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_7]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_7]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_7]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_7]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_7]]))), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE6]];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_i_7]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_ctzl:[0-9]+]] @my_ctzl(%[[VALUE_x_8:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_8:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE7:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_8]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_8]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_8]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_8]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_8]]))), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE7]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_8]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clzl:[0-9]+]] @my_clzl(%[[VALUE_x_9:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_9:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE8:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_9]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_9]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_9]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_9]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_9]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"])), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE8]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_9]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clrsbl:[0-9]+]] @my_clrsbl(%[[VALUE_x_10:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_10:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_leading_2:[0-9]+]] leading: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(and<u64>(shr<u64, amount_out_of_range=ub, fill=zero_extend>(read<u64>(%[[VALUE_x_10]]), sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))))));
// DEFAULT-NEXT:         for %[[VALUE9:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_10]], const<i32>(1));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_10]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_10]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(shr<u64, amount_out_of_range=ub, fill=zero_extend>(read<u64>(%[[VALUE_x_10]]), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_10]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1)))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_leading_2]]))))
// DEFAULT-NEXT:                     break %[[VALUE9]];
// DEFAULT-NEXT:         return sub<i32, overflow=ub>(read<i32>(%[[VALUE_i_10]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_popcountl:[0-9]+]] @my_popcountl(%[[VALUE_x_11:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_11:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count_3:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE10:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_11]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_11]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_11]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_11]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_11]]))), const<u64>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_count_3]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_parityl:[0-9]+]] @my_parityl(%[[VALUE_x_12:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_12:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count_4:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE11:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_12]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_12]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_12]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_12]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_12]]))), const<u64>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count_4]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return and<i32>(read<i32>(%[[VALUE_count_4]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_ffsll:[0-9]+]] @my_ffsll(%[[VALUE_x_13:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_13:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         if eq<u64>(read<u64>(%[[VALUE_x_13]]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             return const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE12:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_13]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_13]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_13]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_13]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_13]]))), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE12]];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_i_13]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_ctzll:[0-9]+]] @my_ctzll(%[[VALUE_x_14:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_14:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE13:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_14]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_14]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_14]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_14]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_14]]))), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE13]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_14]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clzll:[0-9]+]] @my_clzll(%[[VALUE_x_15:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_15:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE14:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_15]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_15]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_15]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_15]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_15]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"])), const<u64>(0))
// DEFAULT-NEXT:                     break %[[VALUE14]];
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_i_15]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_clrsbll:[0-9]+]] @my_clrsbll(%[[VALUE_x_16:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_16:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_leading_3:[0-9]+]] leading: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(and<u64>(shr<u64, amount_out_of_range=ub, fill=zero_extend>(read<u64>(%[[VALUE_x_16]]), sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))))));
// DEFAULT-NEXT:         for %[[VALUE15:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_16]], const<i32>(1));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_16]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_16]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(shr<u64, amount_out_of_range=ub, fill=zero_extend>(read<u64>(%[[VALUE_x_16]]), sub<u64, overflow=wrap>(sub<u64, overflow=wrap>(mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_16]]))) [c="__size_t"]) [c="__size_t"], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1))) [c="__size_t"]) [c="__size_t"]), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1)))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_leading_3]]))))
// DEFAULT-NEXT:                     break %[[VALUE15]];
// DEFAULT-NEXT:         return sub<i32, overflow=ub>(read<i32>(%[[VALUE_i_16]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_popcountll:[0-9]+]] @my_popcountll(%[[VALUE_x_17:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_17:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count_5:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE16:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_17]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_17]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_17]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_17]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_17]]))), const<u64>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count_5]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_count_5]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_my_parityll:[0-9]+]] @my_parityll(%[[VALUE_x_18:[0-9]+]] x: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_i_18:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_count_6:[0-9]+]] count: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         for %[[VALUE17:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_18]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_18]]))) [c="__size_t"], mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(8))) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_18]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<u64>(and<u64>(read<u64>(%[[VALUE_x_18]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(const<i32>(1))), read<i32>(%[[VALUE_i_18]]))), const<u64>(0))
// DEFAULT-NEXT:                     update<i32, result=new>(%[[VALUE_count_6]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return and<i32>(read<i32>(%[[VALUE_count_6]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE18:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ffs:[0-9]+]] @__builtin_ffs(%[[VALUE19:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clz:[0-9]+]] @__builtin_clz(%[[VALUE20:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ctz:[0-9]+]] @__builtin_ctz(%[[VALUE21:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clrsb:[0-9]+]] @__builtin_clrsb(%[[VALUE22:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_popcount:[0-9]+]] @__builtin_popcount(%[[VALUE23:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parity:[0-9]+]] @__builtin_parity(%[[VALUE24:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ffsl:[0-9]+]] @__builtin_ffsl(%[[VALUE25:[0-9]+]] <unnamed>: i64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clzl:[0-9]+]] @__builtin_clzl(%[[VALUE26:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ctzl:[0-9]+]] @__builtin_ctzl(%[[VALUE27:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clrsbl:[0-9]+]] @__builtin_clrsbl(%[[VALUE28:[0-9]+]] <unnamed>: i64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_popcountl:[0-9]+]] @__builtin_popcountl(%[[VALUE29:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityl:[0-9]+]] @__builtin_parityl(%[[VALUE30:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ffsll:[0-9]+]] @__builtin_ffsll(%[[VALUE31:[0-9]+]] <unnamed>: i64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clzll:[0-9]+]] @__builtin_clzll(%[[VALUE32:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ctzll:[0-9]+]] @__builtin_ctzll(%[[VALUE33:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_clrsbll:[0-9]+]] @__builtin_clrsbll(%[[VALUE34:[0-9]+]] <unnamed>: i64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_popcountll:[0-9]+]] @__builtin_popcountll(%[[VALUE35:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_parityll:[0-9]+]] @__builtin_parityll(%[[VALUE36:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_i_19:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE37:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_19]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_19]]))) [c="__size_t"], div<u64, by_zero=ub>(size_of<u64, array<u32, 13>>(52) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_19]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE38:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u32>(read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(0)))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE38]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE38]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE38]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE39:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u32>(read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(0)))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE39]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE39]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE39]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], read<u32>(deref(ptr_offset<ptr<u32>, subtract=false, element=u32, overflow=ub>(array_decay<ptr<u32>, length=Some(13)>(%[[VALUE_ints]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:         for %[[VALUE40:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_19]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_19]]))) [c="__size_t"], div<u64, by_zero=ub>(size_of<u64, array<u64, 13>>(104) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_19]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsl]], reinterpret<i64, reason=arg, fits=unknown>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE41:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u64>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE41]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE41]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE41]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE42:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u64>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE42]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE42]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE42]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbl]], reinterpret<i64, reason=arg, fits=unknown>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityl]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:         for %[[VALUE43:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i_19]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<u64>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_i_19]]))) [c="__size_t"], div<u64, by_zero=ub>(size_of<u64, array<u64, 13>>(104) [c="__size_t"], size_of<u64, u64>(8) [c="__size_t"]) [c="__size_t"])
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i_19]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=unknown>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE44:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u64>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE44]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE44]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE44]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     let %[[VALUE45:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:                     if ne<u64>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:                         write<bool>(%[[VALUE45]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))))));
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<bool>(%[[VALUE45]], const<bool>(false));
// DEFAULT-NEXT:                     if read<bool>(%[[VALUE45]])
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=unknown>(read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]])))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                     if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], read<u64>(deref(ptr_offset<ptr<u64>, subtract=false, element=u64, overflow=ub>(array_decay<ptr<u64>, length=Some(13)>(%[[VALUE_longlongs]]), read<i32>(%[[VALUE_i_19]]))))))
// DEFAULT-NEXT:                         call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(0)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(0))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE46:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(0), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE46]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(0)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE46]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE46]]) [folded=false]
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE47:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(0), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE47]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(0)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE47]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE47]]) [folded=false]
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(0)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(0))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(0))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(0))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(1))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE48:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE48]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE48]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE48]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE49:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE49]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE49]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE49]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(1))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(2147483648)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE50:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2147483648), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE50]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE50]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE50]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE51:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2147483648), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE51]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE51]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE51]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(2147483648)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(2147483648))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1073741824)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE52:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1073741824), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE52]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE52]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE52]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE53:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1073741824), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE53]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE53]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE53]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1073741824)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1073741824))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(65536)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE54:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(65536), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE54]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(65536)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE54]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE54]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE55:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(65536), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE55]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(65536)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE55]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE55]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(65536)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(65536))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(32768)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE56:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(32768), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE56]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(32768)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE56]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE56]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE57:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(32768), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE57]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(32768)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE57]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE57]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(32768)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(32768))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(2779096485)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE58:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2779096485), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE58]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE58]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE58]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE59:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2779096485), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE59]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE59]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE59]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(2779096485)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(2779096485))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1515870810)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE60:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1515870810), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE60]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE60]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE60]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE61:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1515870810), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE61]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE61]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE61]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(1515870810)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(1515870810))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(3405643776)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE62:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(3405643776), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE62]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE62]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE62]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE63:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(3405643776), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE63]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE63]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE63]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(3405643776)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(3405643776))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(13303296)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE64:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(13303296), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE64]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE64]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE64]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE65:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(13303296), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE65]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE65]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE65]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(13303296)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(13303296))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(51966)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE66:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(51966), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE66]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(51966)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE66]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE66]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE67:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(51966), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE67]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(51966)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE67]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE67]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(51966)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(51966))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_ffs]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(4294967295)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ffs]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE68:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4294967295), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE68]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clz]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE68]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE68]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE69:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4294967295), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE69]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_ctz]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295)))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE69]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE69]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i32) -> i32>(%[[VALUE___builtin_clrsb]], reinterpret<i32, reason=arg, fits=unknown>(truncate<u32, reason=arg, fits=always>(const<u64>(4294967295)))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_clrsb]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_popcount]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[VALUE___builtin_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))), call<i32, signature=fn(u32) -> i32>(%[[VALUE_my_parity]], truncate<u32, reason=arg, fits=always>(const<u64>(4294967295))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE70:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(0), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE70]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(0)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(0))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE70]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE70]]) [folded=false]
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE71:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(0), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE71]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(0)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(0))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE71]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE71]]) [folded=false]
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(0))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(0)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(0)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE72:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE72]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(1)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(1))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE72]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE72]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE73:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(1), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE73]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(1)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(1))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE73]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE73]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(1))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(1)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(1)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(9223372036854775808))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(9223372036854775808)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE74:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(9223372036854775808), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE74]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(9223372036854775808)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(9223372036854775808))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE74]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE74]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE75:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(9223372036854775808), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE75]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(9223372036854775808)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(9223372036854775808))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE75]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE75]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(9223372036854775808))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(9223372036854775808)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(9223372036854775808)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(9223372036854775808)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(9223372036854775808)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(9223372036854775808)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(2))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE76:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE76]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(2)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(2))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE76]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE76]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE77:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE77]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(2)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(2))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE77]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE77]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(2))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(2)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(2)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(4611686018427387904))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(4611686018427387904)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE78:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4611686018427387904), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE78]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(4611686018427387904)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(4611686018427387904))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE78]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE78]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE79:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4611686018427387904), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE79]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(4611686018427387904)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(4611686018427387904))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE79]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE79]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(4611686018427387904))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(4611686018427387904)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(4611686018427387904)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(4611686018427387904)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(4611686018427387904)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(4611686018427387904)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(4294967296))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(4294967296)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE80:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4294967296), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE80]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(4294967296)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(4294967296))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE80]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE80]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE81:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(4294967296), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE81]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(4294967296)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(4294967296))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE81]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE81]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(4294967296))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(4294967296)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(4294967296)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(4294967296)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(4294967296)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(4294967296)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(2147483648)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE82:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2147483648), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE82]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(2147483648)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(2147483648))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE82]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE82]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE83:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(2147483648), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE83]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(2147483648)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(2147483648))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE83]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE83]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(2147483648))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(2147483648)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(2147483648)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(2147483648)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(2147483648)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(2147483648)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(11936128518282651045))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(11936128518282651045)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE84:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(11936128518282651045), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE84]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(11936128518282651045)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(11936128518282651045))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE84]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE84]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE85:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(11936128518282651045), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE85]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(11936128518282651045)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(11936128518282651045))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE85]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE85]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(11936128518282651045))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(11936128518282651045)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(11936128518282651045)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(11936128518282651045)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(11936128518282651045)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(11936128518282651045)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(6510615555426900570))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(6510615555426900570)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE86:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(6510615555426900570), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE86]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(6510615555426900570)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(6510615555426900570))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE86]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE86]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE87:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(6510615555426900570), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE87]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(6510615555426900570)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(6510615555426900570))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE87]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE87]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(6510615555426900570))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(6510615555426900570)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(6510615555426900570)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(6510615555426900570)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(6510615555426900570)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(6510615555426900570)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(14627351832016453632))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(14627351832016453632)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE88:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(14627351832016453632), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE88]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(14627351832016453632)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(14627351832016453632))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE88]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE88]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE89:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(14627351832016453632), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE89]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(14627351832016453632)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(14627351832016453632))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE89]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE89]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(14627351832016453632))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(14627351832016453632)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(14627351832016453632)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(14627351832016453632)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(14627351832016453632)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(14627351832016453632)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(223195676147712))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(223195676147712)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE90:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(223195676147712), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE90]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(223195676147712)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(223195676147712))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE90]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE90]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE91:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(223195676147712), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE91]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(223195676147712)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(223195676147712))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE91]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE91]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(223195676147712))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(223195676147712)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(223195676147712)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(223195676147712)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(223195676147712)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(223195676147712)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(3405695742))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(3405695742)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE92:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(3405695742), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE92]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(3405695742)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(3405695742))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE92]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE92]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE93:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(3405695742), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE93]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(3405695742)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(3405695742))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE93]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE93]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=always>(const<u64>(3405695742))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(3405695742)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(3405695742)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(3405695742)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(3405695742)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(3405695742)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_ffsll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(18446744073709551615))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ffsll]], const<u64>(18446744073709551615)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE94:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(18446744073709551615), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE94]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_clzll]], const<u64>(18446744073709551615)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clzll]], const<u64>(18446744073709551615))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE94]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE94]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         let %[[VALUE95:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<u64>(const<u64>(18446744073709551615), reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))))
// DEFAULT-NEXT:             write<bool>(%[[VALUE95]], ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_ctzll]], const<u64>(18446744073709551615)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_ctzll]], const<u64>(18446744073709551615))));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE95]], const<bool>(false));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE95]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(i64) -> i32>(%[[VALUE___builtin_clrsbll]], reinterpret<i64, reason=arg, fits=unknown>(const<u64>(18446744073709551615))), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_clrsbll]], const<u64>(18446744073709551615)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_popcountll]], const<u64>(18446744073709551615)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_popcountll]], const<u64>(18446744073709551615)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(u64) -> i32>(%[[VALUE___builtin_parityll]], const<u64>(18446744073709551615)), call<i32, signature=fn(u64) -> i32>(%[[VALUE_my_parityll]], const<u64>(18446744073709551615)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         ;
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
