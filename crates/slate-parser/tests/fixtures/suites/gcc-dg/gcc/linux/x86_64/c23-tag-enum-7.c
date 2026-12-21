/* { dg-do compile }
 * { dg-options "-std=c23 -fno-short-enums" } */

#include <limits.h>

// enumerators are all representable in int
enum E { a = 1ULL, b = _Generic(a, int: 2) };
static_assert(_Generic(a, int: 1));
static_assert(_Generic(b, int: 1));
enum E { a = 1ULL, b = _Generic(a, int: 2) };
static_assert(_Generic(a, int: 1));
static_assert(_Generic(b, int: 1));

// enumerators are not representable in int
enum H { c = 1ULL << (UINT_WIDTH + 1), d = 2 };
static_assert(_Generic(c, enum H: 1));
static_assert(_Generic(d, enum H: 1));
enum H { c = 1ULL << (UINT_WIDTH + 1), d = _Generic(c, enum H: 2) };
static_assert(_Generic(c, enum H: 1));
static_assert(_Generic(d, enum H: 1));

// there is an overflow in the first declaration
enum K { e = UINT_MAX, f, g = _Generic(e, unsigned int: 0) + _Generic(f, unsigned long: 1, unsigned long long: 1) };
static_assert(_Generic(e, enum K: 1));
static_assert(_Generic(f, enum K: 1));
static_assert(_Generic(g, enum K: 1));
enum K { e = UINT_MAX, f, g = _Generic(e, enum K: 0) + _Generic(f, enum K: 1) };
static_assert(_Generic(e, enum K: 1));
static_assert(_Generic(f, enum K: 1));
static_assert(_Generic(g, enum K: 1));

// there is an overflow in the first declaration
enum U { k = INT_MAX, l, m = _Generic(k, int: 0) + _Generic(l, long: 1, long long: 1) };
static_assert(_Generic(k, enum U: 1));
static_assert(_Generic(l, enum U: 1));
static_assert(_Generic(m, enum U: 1));
enum U { k = INT_MAX, l, m = _Generic(k, enum U: 0) + _Generic(l, enum U: 1) };
static_assert(_Generic(k, enum U: 1));
static_assert(_Generic(l, enum U: 1));
static_assert(_Generic(m, enum U: 1));


// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-ARGS -fno-short-enums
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
// DEFAULT-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_a:[0-9]+]] a = const<i32>(1);
// DEFAULT-NEXT:         %[[VALUE_b:[0-9]+]] b = const<i32>(2);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_H:[0-9]+]] H = enum : u64 {
// DEFAULT-NEXT:         %[[VALUE_c:[0-9]+]] c = const<@type[[TYPE_H]]>(8589934592);
// DEFAULT-NEXT:         %[[VALUE_d:[0-9]+]] d = const<@type[[TYPE_H]]>(2);
// DEFAULT-NEXT:     } [size=8, align=8];
// DEFAULT-NEXT:     type @type[[TYPE_K:[0-9]+]] K = enum : u64 {
// DEFAULT-NEXT:         %[[VALUE_e:[0-9]+]] e = const<@type[[TYPE_K]]>(4294967295);
// DEFAULT-NEXT:         %[[VALUE_f:[0-9]+]] f = const<@type[[TYPE_K]]>(4294967296);
// DEFAULT-NEXT:         %[[VALUE_g:[0-9]+]] g = const<@type[[TYPE_K]]>(1);
// DEFAULT-NEXT:     } [size=8, align=8];
// DEFAULT-NEXT:     type @type[[TYPE_U:[0-9]+]] U = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_k:[0-9]+]] k = const<@type[[TYPE_U]]>(2147483647);
// DEFAULT-NEXT:         %[[VALUE_l:[0-9]+]] l = const<@type[[TYPE_U]]>(2147483648);
// DEFAULT-NEXT:         %[[VALUE_m:[0-9]+]] m = const<@type[[TYPE_U]]>(1);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
