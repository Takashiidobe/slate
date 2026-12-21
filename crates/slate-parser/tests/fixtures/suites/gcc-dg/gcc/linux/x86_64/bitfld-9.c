/* Test -funsigned-bitfields works.  */
/* Origin: Joseph Myers <jsm@polyomino.org.uk> */
/* { dg-do run } */
/* { dg-options "-funsigned-bitfields -fsigned-char -std=gnu89" } */

typedef char c;
typedef signed char sc;
typedef unsigned char uc;
typedef short s;
typedef signed short ss;
typedef unsigned short us;
typedef n;
typedef int i;
typedef signed int si;
typedef unsigned int ui;
typedef long l;
typedef signed long sl;
typedef unsigned long ul;
typedef long long ll;
typedef signed long long sll;
typedef unsigned long long ull;

typedef c ct;
typedef sc sct;
typedef uc uct;
typedef s st;
typedef ss sst;
typedef us ust;
typedef n nt;
typedef i it;
typedef si sit;
typedef ui uit;
typedef l lt;
typedef sl slt;
typedef ul ult;
typedef ll llt;
typedef sll sllt;
typedef ull ullt;

struct foo {
  char char0 : 1;
  c char1 : 1;
  ct char2 : 1;
  signed char schar0 : 1;
  sc schar1 : 1;
  sct schar2 : 1;
  unsigned char uchar0 : 1;
  uc uchar1 : 1;
  uct uchar2 : 1;
  short short0 : 1;
  s short1 : 1;
  st short2 : 1;
  signed short sshort0 : 1;
  ss sshort1 : 1;
  sst sshort2 : 1;
  unsigned short ushort0 : 1;
  us ushort1 : 1;
  ust ushort2 : 1;
  __attribute__((dummy)) int0 : 1; /* { dg-warning "attribute directive ignored" } */
  n int1 : 1;
  nt int2 : 1;
  int int3 : 1;
  i int4 : 1;
  it int5 : 1;
  signed int sint0 : 1;
  si sint1 : 1;
  sit sint2 : 1;
  unsigned int uint0 : 1;
  ui uint1 : 1;
  uit uint2 : 1;
  long long0 : 1;
  l long1 : 1;
  lt long2 : 1;
  signed long slong0 : 1;
  sl slong1 : 1;
  slt slong2 : 1;
  unsigned long ulong0 : 1;
  ul ulong1 : 1;
  ult ulong2 : 1;
  long long llong0 : 1;
  ll llong1 : 1;
  llt llong2 : 1;
  signed long long sllong0 : 1;
  sll sllong1 : 1;
  sllt sllong2 : 1;
  unsigned long long ullong0 : 1;
  ull ullong1 : 1;
  ullt ullong2 : 1;
};

struct foo x;

extern void abort (void);
extern void exit (int);
extern void *memset (void *, int, __SIZE_TYPE__);

int
main (void)
{
  memset (&x, (unsigned char)-1, sizeof(x));
  if (x.char0 != 1 || x.char1 != 1 || x.char2 != 1
      || x.schar0 != -1 || x.schar1 != -1 || x.schar2 != -1
      || x.uchar0 != 1 || x.uchar1 != 1 || x.uchar2 != 1
      || x.short0 != 1 || x.short1 != 1 || x.short2 != 1
      || x.sshort0 != -1 || x.sshort1 != -1 || x.sshort2 != -1
      || x.ushort0 != 1 || x.ushort1 != 1 || x.ushort2 != 1
      || x.int0 != 1 || x.int1 != 1 || x.int2 != 1
      || x.int3 != 1 || x.int4 != 1 || x.int5 != 1
      || x.sint0 != -1 || x.sint1 != -1 || x.sint2 != -1
      || x.uint0 != 1 || x.uint1 != 1 || x.uint2 != 1
      || x.long0 != 1 || x.long1 != 1 || x.long2 != 1
      || x.slong0 != -1 || x.slong1 != -1 || x.slong2 != -1
      || x.ulong0 != 1 || x.ulong1 != 1 || x.ulong2 != 1
      || x.llong0 != 1 || x.llong1 != 1 || x.llong2 != 1
      || x.sllong0 != -1 || x.sllong1 != -1 || x.sllong2 != -1
      || x.ullong0 != 1 || x.ullong1 != 1 || x.ullong2 != 1)
    abort ();
  exit (0);
}

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-ARGS -funsigned-bitfields -fsigned-char
// SLATE-FILECHECK-STD DEFAULT gnu89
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
// DEFAULT-NEXT:     type @type[[TYPE_c:[0-9]+]] c = i8;
// DEFAULT-NEXT:     type @type[[TYPE_sc:[0-9]+]] sc = i8;
// DEFAULT-NEXT:     type @type[[TYPE_uc:[0-9]+]] uc = u8;
// DEFAULT-NEXT:     type @type[[TYPE_s:[0-9]+]] s = i16;
// DEFAULT-NEXT:     type @type[[TYPE_ss:[0-9]+]] ss = i16;
// DEFAULT-NEXT:     type @type[[TYPE_us:[0-9]+]] us = u16;
// DEFAULT-NEXT:     type @type[[TYPE_n:[0-9]+]] n = i32;
// DEFAULT-NEXT:     type @type[[TYPE_i:[0-9]+]] i = i32;
// DEFAULT-NEXT:     type @type[[TYPE_si:[0-9]+]] si = i32;
// DEFAULT-NEXT:     type @type[[TYPE_ui:[0-9]+]] ui = u32;
// DEFAULT-NEXT:     type @type[[TYPE_l:[0-9]+]] l = i64;
// DEFAULT-NEXT:     type @type[[TYPE_sl:[0-9]+]] sl = i64;
// DEFAULT-NEXT:     type @type[[TYPE_ul:[0-9]+]] ul = u64;
// DEFAULT-NEXT:     type @type[[TYPE_ll:[0-9]+]] ll = i64;
// DEFAULT-NEXT:     type @type[[TYPE_sll:[0-9]+]] sll = i64;
// DEFAULT-NEXT:     type @type[[TYPE_ull:[0-9]+]] ull = u64;
// DEFAULT-NEXT:     type @type[[TYPE_ct:[0-9]+]] ct = i8 [c="c"];
// DEFAULT-NEXT:     type @type[[TYPE_sct:[0-9]+]] sct = i8 [c="sc"];
// DEFAULT-NEXT:     type @type[[TYPE_uct:[0-9]+]] uct = u8 [c="uc"];
// DEFAULT-NEXT:     type @type[[TYPE_st:[0-9]+]] st = i16 [c="s"];
// DEFAULT-NEXT:     type @type[[TYPE_sst:[0-9]+]] sst = i16 [c="ss"];
// DEFAULT-NEXT:     type @type[[TYPE_ust:[0-9]+]] ust = u16 [c="us"];
// DEFAULT-NEXT:     type @type[[TYPE_nt:[0-9]+]] nt = i32 [c="n"];
// DEFAULT-NEXT:     type @type[[TYPE_it:[0-9]+]] it = i32 [c="i"];
// DEFAULT-NEXT:     type @type[[TYPE_sit:[0-9]+]] sit = i32 [c="si"];
// DEFAULT-NEXT:     type @type[[TYPE_uit:[0-9]+]] uit = u32 [c="ui"];
// DEFAULT-NEXT:     type @type[[TYPE_lt:[0-9]+]] lt = i64 [c="l"];
// DEFAULT-NEXT:     type @type[[TYPE_slt:[0-9]+]] slt = i64 [c="sl"];
// DEFAULT-NEXT:     type @type[[TYPE_ult:[0-9]+]] ult = u64 [c="ul"];
// DEFAULT-NEXT:     type @type[[TYPE_llt:[0-9]+]] llt = i64 [c="ll"];
// DEFAULT-NEXT:     type @type[[TYPE_sllt:[0-9]+]] sllt = i64 [c="sll"];
// DEFAULT-NEXT:     type @type[[TYPE_ullt:[0-9]+]] ullt = u64 [c="ull"];
// DEFAULT-NEXT:     type @type[[TYPE_foo:[0-9]+]] foo = struct {
// DEFAULT-NEXT:         field0 char0: u8 : 1;
// DEFAULT-NEXT:         field1 char1: u8 : 1;
// DEFAULT-NEXT:         field2 char2: u8 : 1;
// DEFAULT-NEXT:         field3 schar0: i8 : 1;
// DEFAULT-NEXT:         field4 schar1: i8 : 1 [c="sc"];
// DEFAULT-NEXT:         field5 schar2: i8 : 1 [c="sct"];
// DEFAULT-NEXT:         field6 uchar0: u8 : 1;
// DEFAULT-NEXT:         field7 uchar1: u8 : 1 [c="uc"];
// DEFAULT-NEXT:         field8 uchar2: u8 : 1 [c="uct"];
// DEFAULT-NEXT:         field9 short0: u16 : 1;
// DEFAULT-NEXT:         field10 short1: u16 : 1;
// DEFAULT-NEXT:         field11 short2: u16 : 1;
// DEFAULT-NEXT:         field12 sshort0: i16 : 1;
// DEFAULT-NEXT:         field13 sshort1: i16 : 1 [c="ss"];
// DEFAULT-NEXT:         field14 sshort2: i16 : 1 [c="sst"];
// DEFAULT-NEXT:         field15 ushort0: u16 : 1;
// DEFAULT-NEXT:         field16 ushort1: u16 : 1 [c="us"];
// DEFAULT-NEXT:         field17 ushort2: u16 : 1 [c="ust"];
// DEFAULT-NEXT:         field18 int0: u32 : 1;
// DEFAULT-NEXT:         field19 int1: u32 : 1;
// DEFAULT-NEXT:         field20 int2: u32 : 1;
// DEFAULT-NEXT:         field21 int3: u32 : 1;
// DEFAULT-NEXT:         field22 int4: u32 : 1;
// DEFAULT-NEXT:         field23 int5: u32 : 1;
// DEFAULT-NEXT:         field24 sint0: i32 : 1;
// DEFAULT-NEXT:         field25 sint1: i32 : 1 [c="si"];
// DEFAULT-NEXT:         field26 sint2: i32 : 1 [c="sit"];
// DEFAULT-NEXT:         field27 uint0: u32 : 1;
// DEFAULT-NEXT:         field28 uint1: u32 : 1 [c="ui"];
// DEFAULT-NEXT:         field29 uint2: u32 : 1 [c="uit"];
// DEFAULT-NEXT:         field30 long0: u64 : 1;
// DEFAULT-NEXT:         field31 long1: u64 : 1;
// DEFAULT-NEXT:         field32 long2: u64 : 1;
// DEFAULT-NEXT:         field33 slong0: i64 : 1;
// DEFAULT-NEXT:         field34 slong1: i64 : 1 [c="sl"];
// DEFAULT-NEXT:         field35 slong2: i64 : 1 [c="slt"];
// DEFAULT-NEXT:         field36 ulong0: u64 : 1;
// DEFAULT-NEXT:         field37 ulong1: u64 : 1 [c="ul"];
// DEFAULT-NEXT:         field38 ulong2: u64 : 1 [c="ult"];
// DEFAULT-NEXT:         field39 llong0: u64 : 1;
// DEFAULT-NEXT:         field40 llong1: u64 : 1;
// DEFAULT-NEXT:         field41 llong2: u64 : 1;
// DEFAULT-NEXT:         field42 sllong0: i64 : 1;
// DEFAULT-NEXT:         field43 sllong1: i64 : 1 [c="sll"];
// DEFAULT-NEXT:         field44 sllong2: i64 : 1 [c="sllt"];
// DEFAULT-NEXT:         field45 ullong0: u64 : 1;
// DEFAULT-NEXT:         field46 ullong1: u64 : 1 [c="ull"];
// DEFAULT-NEXT:         field47 ullong2: u64 : 1 [c="ullt"];
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5], bit_offsets=[Some(0), Some(1), Some(2), Some(3), Some(4), Some(5), Some(6), Some(7), Some(8), Some(9), Some(10), Some(11), Some(12), Some(13), Some(14), Some(15), Some(16), Some(17), Some(18), Some(19), Some(20), Some(21), Some(22), Some(23), Some(24), Some(25), Some(26), Some(27), Some(28), Some(29), Some(30), Some(31), Some(32), Some(33), Some(34), Some(35), Some(36), Some(37), Some(38), Some(39), Some(40), Some(41), Some(42), Some(43), Some(44), Some(45), Some(46), Some(47)], bit_units=[(0, 6)], field_units=[Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0), Some(0)]];
// DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: @type[[TYPE_foo]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_memset:[0-9]+]] @memset(%[[VALUE1:[0-9]+]] <unnamed>: ptr<void>, %[[VALUE2:[0-9]+]] <unnamed>: i32, %[[VALUE3:[0-9]+]] <unnamed>: u64) -> ptr<void> [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(ptr<void>, i32, u64) -> ptr<void>>(%[[VALUE_memset]], pointer_cast<ptr<void>, reason=arg>(addr_of<ptr<@type[[TYPE_foo]]>>(%[[VALUE_x]])), reinterpret<i32, reason=arg, fits=unknown>(widen<u32, reason=arg>(reinterpret<u8, reason=explicit, fits=unknown>(truncate<i8, reason=explicit, fits=unknown>(neg<i32, overflow=ub>(const<i32>(1)))))), size_of<u64, @type[[TYPE_foo]]>(8) [c="__size_t"]);
// DEFAULT-NEXT:         if logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield0<unit=0, bytes=0..6, bits=0..1>(%[[VALUE_x]])))), const<i32>(1)), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield1<unit=0, bytes=0..6, bits=1..2>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield2<unit=0, bytes=0..6, bits=2..3>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(widen<i32, reason=promotion>(read<i8>(bitfield3<unit=0, bytes=0..6, bits=3..4>(%[[VALUE_x]]))), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(widen<i32, reason=promotion>(read<i8>(bitfield4<unit=0, bytes=0..6, bits=4..5>(%[[VALUE_x]])) [c="sc"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(widen<i32, reason=promotion>(read<i8>(bitfield5<unit=0, bytes=0..6, bits=5..6>(%[[VALUE_x]])) [c="sct"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield6<unit=0, bytes=0..6, bits=6..7>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield7<unit=0, bytes=0..6, bits=7..8>(%[[VALUE_x]])) [c="uc"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(bitfield8<unit=0, bytes=0..6, bits=8..9>(%[[VALUE_x]])) [c="uct"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield9<unit=0, bytes=0..6, bits=9..10>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield10<unit=0, bytes=0..6, bits=10..11>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield11<unit=0, bytes=0..6, bits=11..12>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(widen<i32, reason=promotion>(read<i16>(bitfield12<unit=0, bytes=0..6, bits=12..13>(%[[VALUE_x]]))), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(widen<i32, reason=promotion>(read<i16>(bitfield13<unit=0, bytes=0..6, bits=13..14>(%[[VALUE_x]])) [c="ss"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(widen<i32, reason=promotion>(read<i16>(bitfield14<unit=0, bytes=0..6, bits=14..15>(%[[VALUE_x]])) [c="sst"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield15<unit=0, bytes=0..6, bits=15..16>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield16<unit=0, bytes=0..6, bits=16..17>(%[[VALUE_x]])) [c="us"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u16>(bitfield17<unit=0, bytes=0..6, bits=17..18>(%[[VALUE_x]])) [c="ust"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield18<unit=0, bytes=0..6, bits=18..19>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield19<unit=0, bytes=0..6, bits=19..20>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield20<unit=0, bytes=0..6, bits=20..21>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield21<unit=0, bytes=0..6, bits=21..22>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield22<unit=0, bytes=0..6, bits=22..23>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield23<unit=0, bytes=0..6, bits=23..24>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(read<i32>(bitfield24<unit=0, bytes=0..6, bits=24..25>(%[[VALUE_x]])), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion>(read<i32>(bitfield25<unit=0, bytes=0..6, bits=25..26>(%[[VALUE_x]])) [c="si"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion>(read<i32>(bitfield26<unit=0, bytes=0..6, bits=26..27>(%[[VALUE_x]])) [c="sit"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield27<unit=0, bytes=0..6, bits=27..28>(%[[VALUE_x]]))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield28<unit=0, bytes=0..6, bits=28..29>(%[[VALUE_x]])) [c="ui"]), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield29<unit=0, bytes=0..6, bits=29..30>(%[[VALUE_x]])) [c="uit"]), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield30<unit=0, bytes=0..6, bits=30..31>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield31<unit=0, bytes=0..6, bits=31..32>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield32<unit=0, bytes=0..6, bits=32..33>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield33<unit=0, bytes=0..6, bits=33..34>(%[[VALUE_x]]))), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield34<unit=0, bytes=0..6, bits=34..35>(%[[VALUE_x]])) [c="sl"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield35<unit=0, bytes=0..6, bits=35..36>(%[[VALUE_x]])) [c="slt"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield36<unit=0, bytes=0..6, bits=36..37>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield37<unit=0, bytes=0..6, bits=37..38>(%[[VALUE_x]])) [c="ul"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield38<unit=0, bytes=0..6, bits=38..39>(%[[VALUE_x]])) [c="ult"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield39<unit=0, bytes=0..6, bits=39..40>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield40<unit=0, bytes=0..6, bits=40..41>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield41<unit=0, bytes=0..6, bits=41..42>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield42<unit=0, bytes=0..6, bits=42..43>(%[[VALUE_x]]))), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield43<unit=0, bytes=0..6, bits=43..44>(%[[VALUE_x]])) [c="sll"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(truncate<i32, reason=promotion, fits=unknown>(read<i64>(bitfield44<unit=0, bytes=0..6, bits=44..45>(%[[VALUE_x]])) [c="sllt"]), neg<i32, overflow=ub>(const<i32>(1)))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield45<unit=0, bytes=0..6, bits=45..46>(%[[VALUE_x]])))), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield46<unit=0, bytes=0..6, bits=46..47>(%[[VALUE_x]])) [c="ull"])), const<i32>(1))), ne<i32>(reinterpret<i32, reason=promotion, fits=unknown>(truncate<u32, reason=promotion, fits=unknown>(read<u64>(bitfield47<unit=0, bytes=0..6, bits=47..48>(%[[VALUE_x]])) [c="ullt"])), const<i32>(1)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
