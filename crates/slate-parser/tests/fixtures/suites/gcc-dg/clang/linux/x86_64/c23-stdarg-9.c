/* Test C23 variadic functions with no named parameters, or last named
   parameter with a declaration not allowed in C17.  Execution tests.  */
/* { dg-do run } */
/* { dg-options "-O2 -std=c23 -pedantic-errors" } */

#include <stdarg.h>

#ifdef __AVR__
/* AVR doesn't have that much stack... */
struct S { int a[500]; };
#else
struct S { int a[1024]; };
#endif

int
f1 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f2 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f3 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f4 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f5 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f6 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f7 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

int
f8 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  return r;
}

struct S
s1 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s2 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s3 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s4 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s5 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s6 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s7 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

struct S
s8 (...)
{
  int r = 0;
  va_list ap;
  va_start (ap);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  r += va_arg (ap, int);
  va_end (ap);
  struct S s = {};
  s.a[0] = r;
  return s;
}

int
b1 (void)
{
  return f8 (1, 2, 3, 4, 5, 6, 7, 8);
}

int
b2 (void)
{
  return s8 (1, 2, 3, 4, 5, 6, 7, 8).a[0];
}

int
main ()
{
  if (f1 (1) != 1 || f2 (1, 2) != 3 || f3 (1, 2, 3) != 6
      || f4 (1, 2, 3, 4) != 10 || f5 (1, 2, 3, 4, 5) != 15
      || f6 (1, 2, 3, 4, 5, 6) != 21 || f7 (1, 2, 3, 4, 5, 6, 7) != 28
      || f8 (1, 2, 3, 4, 5, 6, 7, 8) != 36)
    __builtin_abort ();
  if (s1 (1).a[0] != 1 || s2 (1, 2).a[0] != 3 || s3 (1, 2, 3).a[0] != 6
      || s4 (1, 2, 3, 4).a[0] != 10 || s5 (1, 2, 3, 4, 5).a[0] != 15
      || s6 (1, 2, 3, 4, 5, 6).a[0] != 21
      || s7 (1, 2, 3, 4, 5, 6, 7).a[0] != 28
      || s8 (1, 2, 3, 4, 5, 6, 7, 8).a[0] != 36)
    __builtin_abort ();
}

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_va_list:[0-9]+]] va_list = va_list;
// DEFAULT-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// DEFAULT-NEXT:         field0 a: array<i32, 1024>;
// DEFAULT-NEXT:     } [size=4096, align=4, offsets=[0]];
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap]]);
// DEFAULT-NEXT:         let %[[VALUE0:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE0]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_2:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_2:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_2]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE1]])));
// DEFAULT-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_2]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE2]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_2]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_3:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_3:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_3]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE3]])));
// DEFAULT-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_3]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE4]])));
// DEFAULT-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_3]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE5]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_3]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_4:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_4:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         let %[[VALUE6:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_4]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE6]])));
// DEFAULT-NEXT:         let %[[VALUE7:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_4]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE7]])));
// DEFAULT-NEXT:         let %[[VALUE8:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_4]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE8]])));
// DEFAULT-NEXT:         let %[[VALUE9:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_4]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE9]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_4]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f5:[0-9]+]] @f5(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_5:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_5:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         let %[[VALUE10:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_5]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE10]])));
// DEFAULT-NEXT:         let %[[VALUE11:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_5]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE11]])));
// DEFAULT-NEXT:         let %[[VALUE12:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_5]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE12]])));
// DEFAULT-NEXT:         let %[[VALUE13:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_5]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE13]])));
// DEFAULT-NEXT:         let %[[VALUE14:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_5]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE14]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_5]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f6:[0-9]+]] @f6(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_6:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_6:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         let %[[VALUE15:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE15]])));
// DEFAULT-NEXT:         let %[[VALUE16:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE16]])));
// DEFAULT-NEXT:         let %[[VALUE17:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE17]])));
// DEFAULT-NEXT:         let %[[VALUE18:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE18]])));
// DEFAULT-NEXT:         let %[[VALUE19:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE19]])));
// DEFAULT-NEXT:         let %[[VALUE20:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_6]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE20]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_6]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f7:[0-9]+]] @f7(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_7:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_7:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         let %[[VALUE21:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE21]])));
// DEFAULT-NEXT:         let %[[VALUE22:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE22]])));
// DEFAULT-NEXT:         let %[[VALUE23:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE23]])));
// DEFAULT-NEXT:         let %[[VALUE24:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE24]])));
// DEFAULT-NEXT:         let %[[VALUE25:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE25]])));
// DEFAULT-NEXT:         let %[[VALUE26:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE26]])));
// DEFAULT-NEXT:         let %[[VALUE27:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_7]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE27]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_7]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f8:[0-9]+]] @f8(...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_8:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_8:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         let %[[VALUE28:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE28]])));
// DEFAULT-NEXT:         let %[[VALUE29:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE29]])));
// DEFAULT-NEXT:         let %[[VALUE30:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE30]])));
// DEFAULT-NEXT:         let %[[VALUE31:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE31]])));
// DEFAULT-NEXT:         let %[[VALUE32:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE32]])));
// DEFAULT-NEXT:         let %[[VALUE33:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE33]])));
// DEFAULT-NEXT:         let %[[VALUE34:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE34]])));
// DEFAULT-NEXT:         let %[[VALUE35:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_8]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE35]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_r_8]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s1:[0-9]+]] @s1(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_9:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_9:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:         let %[[VALUE36:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_9]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE36]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s]])), const<i32>(0))), read<i32>(%[[VALUE_r_9]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s2:[0-9]+]] @s2(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_10:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_10:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         let %[[VALUE37:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_10]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE37]])));
// DEFAULT-NEXT:         let %[[VALUE38:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_10]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE38]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         let %[[VALUE_s_2:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_2]])), const<i32>(0))), read<i32>(%[[VALUE_r_10]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_2]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s3:[0-9]+]] @s3(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_11:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_11:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         let %[[VALUE39:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_11]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE39]])));
// DEFAULT-NEXT:         let %[[VALUE40:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_11]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE40]])));
// DEFAULT-NEXT:         let %[[VALUE41:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_11]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE41]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         let %[[VALUE_s_3:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_3]])), const<i32>(0))), read<i32>(%[[VALUE_r_11]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_3]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s4:[0-9]+]] @s4(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_12:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_12:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         let %[[VALUE42:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_12]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE42]])));
// DEFAULT-NEXT:         let %[[VALUE43:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_12]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE43]])));
// DEFAULT-NEXT:         let %[[VALUE44:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_12]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE44]])));
// DEFAULT-NEXT:         let %[[VALUE45:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_12]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE45]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         let %[[VALUE_s_4:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_4]])), const<i32>(0))), read<i32>(%[[VALUE_r_12]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_4]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s5:[0-9]+]] @s5(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_13:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_13:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         let %[[VALUE46:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_13]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE46]])));
// DEFAULT-NEXT:         let %[[VALUE47:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_13]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE47]])));
// DEFAULT-NEXT:         let %[[VALUE48:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_13]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE48]])));
// DEFAULT-NEXT:         let %[[VALUE49:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_13]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE49]])));
// DEFAULT-NEXT:         let %[[VALUE50:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_13]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE50]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         let %[[VALUE_s_5:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_5]])), const<i32>(0))), read<i32>(%[[VALUE_r_13]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_5]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s6:[0-9]+]] @s6(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_14:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_14:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         let %[[VALUE51:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE51]])));
// DEFAULT-NEXT:         let %[[VALUE52:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE52]])));
// DEFAULT-NEXT:         let %[[VALUE53:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE53]])));
// DEFAULT-NEXT:         let %[[VALUE54:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE54]])));
// DEFAULT-NEXT:         let %[[VALUE55:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE55]])));
// DEFAULT-NEXT:         let %[[VALUE56:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_14]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE56]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         let %[[VALUE_s_6:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_6]])), const<i32>(0))), read<i32>(%[[VALUE_r_14]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_6]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s7:[0-9]+]] @s7(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_15:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_15:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         let %[[VALUE57:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE57]])));
// DEFAULT-NEXT:         let %[[VALUE58:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE58]])));
// DEFAULT-NEXT:         let %[[VALUE59:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE59]])));
// DEFAULT-NEXT:         let %[[VALUE60:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE60]])));
// DEFAULT-NEXT:         let %[[VALUE61:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE61]])));
// DEFAULT-NEXT:         let %[[VALUE62:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE62]])));
// DEFAULT-NEXT:         let %[[VALUE63:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_15]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE63]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_15]]);
// DEFAULT-NEXT:         let %[[VALUE_s_7:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_7]])), const<i32>(0))), read<i32>(%[[VALUE_r_15]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_7]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_s8:[0-9]+]] @s8(...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_16:[0-9]+]] r: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_ap_16:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         let %[[VALUE64:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE64]])));
// DEFAULT-NEXT:         let %[[VALUE65:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE65]])));
// DEFAULT-NEXT:         let %[[VALUE66:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE66]])));
// DEFAULT-NEXT:         let %[[VALUE67:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE67]])));
// DEFAULT-NEXT:         let %[[VALUE68:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE68]])));
// DEFAULT-NEXT:         let %[[VALUE69:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE69]])));
// DEFAULT-NEXT:         let %[[VALUE70:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE70]])));
// DEFAULT-NEXT:         let %[[VALUE71:[0-9]+]]: i32 [synthetic] = va_arg<i32>(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_r_16]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE71]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_16]]);
// DEFAULT-NEXT:         let %[[VALUE_s_8:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>();
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(%[[VALUE_s_8]])), const<i32>(0))), read<i32>(%[[VALUE_r_16]]));
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_s_8]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_b1:[0-9]+]] @b1() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return call<i32, signature=fn(...) -> i32>(%[[VALUE_f8]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7), const<i32>(8));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_b2:[0-9]+]] @b2() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE72:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s8]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7), const<i32>(8)))), const<i32>(0))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE73:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f1]], const<i32>(1)), const<i32>(1))
// DEFAULT-NEXT:             write<bool>(%[[VALUE73]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE73]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f2]], const<i32>(1), const<i32>(2)), const<i32>(3)));
// DEFAULT-NEXT:         let %[[VALUE74:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE73]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE74]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE74]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f3]], const<i32>(1), const<i32>(2), const<i32>(3)), const<i32>(6)));
// DEFAULT-NEXT:         let %[[VALUE75:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE74]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE75]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE75]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f4]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4)), const<i32>(10)));
// DEFAULT-NEXT:         let %[[VALUE76:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE75]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE76]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE76]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f5]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5)), const<i32>(15)));
// DEFAULT-NEXT:         let %[[VALUE77:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE76]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE77]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE77]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f6]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6)), const<i32>(21)));
// DEFAULT-NEXT:         let %[[VALUE78:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE77]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE78]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE78]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f7]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7)), const<i32>(28)));
// DEFAULT-NEXT:         let %[[VALUE79:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE78]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE79]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE79]], ne<i32>(call<i32, signature=fn(...) -> i32>(%[[VALUE_f8]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7), const<i32>(8)), const<i32>(36)));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE79]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:         let %[[VALUE80:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE81:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar) -> native_c>(%[[VALUE_s1]], const<i32>(1)))), const<i32>(0)))), const<i32>(1))
// DEFAULT-NEXT:             write<bool>(%[[VALUE80]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE80]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE82:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar) -> native_c>(%[[VALUE_s2]], const<i32>(1), const<i32>(2)))), const<i32>(0)))), const<i32>(3)));
// DEFAULT-NEXT:         let %[[VALUE83:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE80]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE83]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE83]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE84:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar) -> native_c>(%[[VALUE_s3]], const<i32>(1), const<i32>(2), const<i32>(3)))), const<i32>(0)))), const<i32>(6)));
// DEFAULT-NEXT:         let %[[VALUE85:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE83]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE85]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE85]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE86:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s4]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4)))), const<i32>(0)))), const<i32>(10)));
// DEFAULT-NEXT:         let %[[VALUE87:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE85]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE87]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE87]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE88:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s5]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5)))), const<i32>(0)))), const<i32>(15)));
// DEFAULT-NEXT:         let %[[VALUE89:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE87]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE89]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE89]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE90:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s6]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6)))), const<i32>(0)))), const<i32>(21)));
// DEFAULT-NEXT:         let %[[VALUE91:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE89]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE91]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE91]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE92:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s7]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7)))), const<i32>(0)))), const<i32>(28)));
// DEFAULT-NEXT:         let %[[VALUE93:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if read<bool>(%[[VALUE91]])
// DEFAULT-NEXT:             write<bool>(%[[VALUE93]], const<bool>(true));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE93]], ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(1024)>(field0(temporary %[[VALUE94:[0-9]+]] = call<@type[[TYPE_S]], signature=fn(...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar) -> native_c>(%[[VALUE_s8]], const<i32>(1), const<i32>(2), const<i32>(3), const<i32>(4), const<i32>(5), const<i32>(6), const<i32>(7), const<i32>(8)))), const<i32>(0)))), const<i32>(36)));
// DEFAULT-NEXT:         if read<bool>(%[[VALUE93]])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
