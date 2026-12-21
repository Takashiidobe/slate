/* Contributed by Kris Van Hees <kris.van.hees@oracle.com> */
/* Test incremental initializers for char16_t/char32_t arrays. */
/* { dg-do run { target int32plus } } */
/* { dg-options "-std=gnu99" } */

typedef __SIZE_TYPE__ size_t;
typedef __CHAR16_TYPE__ char16_t;
typedef __CHAR32_TYPE__ char32_t;

extern int memcmp (const void *, const void *, size_t);
extern void abort (void);
extern void exit (int);

struct A {
  char16_t S[6];
  int M;
} a[] = { { { u"foo" }, 1 }, [0].S[2] = u'x', [0].S[4] = u'y' };
struct A b[] = { { { u"foo" }, 1 }, [0] = { .S[0] = u'b' } };
struct A c[] = { { { u"foo" }, 1 }, [0].S = { u"a" }, [0].M = 2 };

struct B {
  char32_t S[6];
  int M;
} d[] = { { { U"foo" }, 1 }, [0].S[2] = U'x', [0].S[4] = U'y' };
struct B e[] = { { { U"foo" }, 1 }, [0] = { .S[0] = U'b' } };
struct B f[] = { { { U"foo" }, 1 }, [0].S = { U"a" }, [0].M = 2 };

int main (void)
{
  if (memcmp (a[0].S, u"fox\0y", 6 * sizeof(char16_t)) || a[0].M != 1)
    abort ();
  if (memcmp (b[0].S, u"b\0\0\0\0", 6) || b[0].M)
    abort ();
  if (memcmp (c[0].S, u"a\0\0\0\0", 6) || c[0].M != 2)
    abort ();

  if (memcmp (d[0].S, U"fox\0y", 6 * sizeof(char32_t)) || d[0].M != 1)
    abort ();
  if (memcmp (e[0].S, U"b\0\0\0\0", 6) || e[0].M)
    abort ();
  if (memcmp (f[0].S, U"a\0\0\0\0", 6) || f[0].M != 2)
    abort ();

  exit(0);
}

// SLATE-FILECHECK-STD DEFAULT gnu99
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
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_char16_t:[0-9]+]] char16_t = u16;
// DEFAULT-NEXT:     type @type[[TYPE_char32_t:[0-9]+]] char32_t = u32;
// DEFAULT-NEXT:     type @type[[TYPE_A:[0-9]+]] A = struct {
// DEFAULT-NEXT:         field0 S: array<u16, 6> [c="char16_t[6]"];
// DEFAULT-NEXT:         field1 M: i32;
// DEFAULT-NEXT:     } [size=16, align=4, offsets=[0, 12]];
// DEFAULT-NEXT:     type @type[[TYPE_B:[0-9]+]] B = struct {
// DEFAULT-NEXT:         field0 S: array<u32, 6> [c="char32_t[6]"];
// DEFAULT-NEXT:         field1 M: i32;
// DEFAULT-NEXT:     } [size=28, align=4, offsets=[0, 24]];
// DEFAULT-NEXT:     global %[[VALUE_a:[0-9]+]] a: array<@type[[TYPE_A]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_A]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_A]], zero_fill=false>(field0 = aggregate<array<u16, 6>, zero_fill=false>(index0 = const<u16>(102), index1 = const<u16>(111), index2 = reinterpret<u16, reason=assign>(const<u16>(120)) [c="char16_t"], index3 = const<u16>(0), index4 = reinterpret<u16, reason=assign>(const<u16>(121)) [c="char16_t"], index5 = const<u16>(0)), field1 = const<i32>(1))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: array<@type[[TYPE_A]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_A]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_A]], zero_fill=true>(field0 = aggregate<array<u16, 6>, zero_fill=true>(index0 = reinterpret<u16, reason=assign>(const<u16>(98)) [c="char16_t"]))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: array<@type[[TYPE_A]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_A]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_A]], zero_fill=false>(field0 = code_units<array<u16, 6>>([97, 0, 0, 0, 0, 0]) [c="char16_t[6]"], field1 = const<i32>(2))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: array<@type[[TYPE_B]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_B]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_B]], zero_fill=false>(field0 = aggregate<array<u32, 6>, zero_fill=false>(index0 = const<u32>(102), index1 = const<u32>(111), index2 = reinterpret<u32, reason=assign>(const<u32>(120)) [c="char32_t"], index3 = const<u32>(0), index4 = reinterpret<u32, reason=assign>(const<u32>(121)) [c="char32_t"], index5 = const<u32>(0)), field1 = const<i32>(1))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_e:[0-9]+]] e: array<@type[[TYPE_B]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_B]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_B]], zero_fill=true>(field0 = aggregate<array<u32, 6>, zero_fill=true>(index0 = reinterpret<u32, reason=assign>(const<u32>(98)) [c="char32_t"]))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_f:[0-9]+]] f: array<@type[[TYPE_B]], 1> [storage=static] [align=16] = aggregate<array<@type[[TYPE_B]], 1>, zero_fill=false>(index0 = aggregate<@type[[TYPE_B]], zero_fill=false>(field0 = code_units<array<u32, 6>>([97, 0, 0, 0, 0, 0]) [c="char32_t[6]"], field1 = const<i32>(2))) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<u16, 6> [storage=static] = code_units<array<u16, 6>>([102, 111, 120, 0, 121, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<u16, 6> [storage=static] = code_units<array<u16, 6>>([98, 0, 0, 0, 0, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<u16, 6> [storage=static] = code_units<array<u16, 6>>([97, 0, 0, 0, 0, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_4:[0-9]+]] .str[[VALUE_str_4]]: array<u32, 6> [storage=static] = code_units<array<u32, 6>>([102, 111, 120, 0, 121, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_5:[0-9]+]] .str[[VALUE_str_5]]: array<u32, 6> [storage=static] = code_units<array<u32, 6>>([98, 0, 0, 0, 0, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_6:[0-9]+]] .str[[VALUE_str_6]]: array<u32, 6> [storage=static] = code_units<array<u32, 6>>([97, 0, 0, 0, 0, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_memcmp:[0-9]+]] @memcmp(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const void>, %[[VALUE1:[0-9]+]] <unnamed>: ptr<const void>, %[[VALUE2:[0-9]+]] <unnamed>: u64 [c="size_t"]) -> i32 [linkage=external] [c="int(const void *, const void *, size_t)"];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE3:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_a]]), const<i32>(0))))) [c="char16_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(%[[VALUE_str]])), mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(6))) [c="__size_t"], size_of<u64, u16>(2) [c="__size_t"]) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_a]]), const<i32>(0))))), const<i32>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_b]]), const<i32>(0))))) [c="char16_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(%[[VALUE_str_2]])), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(6))) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_b]]), const<i32>(0))))), const<i32>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_c]]), const<i32>(0))))) [c="char16_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u16>, length=Some(6)>(%[[VALUE_str_3]])), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(6))) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_A]]>, subtract=false, element=@type[[TYPE_A]], overflow=ub>(array_decay<ptr<@type[[TYPE_A]]>, length=Some(1)>(%[[VALUE_c]]), const<i32>(0))))), const<i32>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_d]]), const<i32>(0))))) [c="char32_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(%[[VALUE_str_4]])), mul<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(6))) [c="__size_t"], size_of<u64, u32>(4) [c="__size_t"]) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_d]]), const<i32>(0))))), const<i32>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_e]]), const<i32>(0))))) [c="char32_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(%[[VALUE_str_5]])), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(6))) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_e]]), const<i32>(0))))), const<i32>(0)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(call<i32, signature=fn(ptr<const void>, ptr<const void>, u64) -> i32>(%[[VALUE_memcmp]], pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(field0(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_f]]), const<i32>(0))))) [c="char32_t *"]), pointer_cast<ptr<const void>, reason=arg>(array_decay<ptr<u32>, length=Some(6)>(%[[VALUE_str_6]])), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(6))) [c="__size_t"]), const<i32>(0)), ne<i32>(read<i32>(field1(deref(ptr_offset<ptr<@type[[TYPE_B]]>, subtract=false, element=@type[[TYPE_B]], overflow=ub>(array_decay<ptr<@type[[TYPE_B]]>, length=Some(1)>(%[[VALUE_f]]), const<i32>(0))))), const<i32>(2)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
