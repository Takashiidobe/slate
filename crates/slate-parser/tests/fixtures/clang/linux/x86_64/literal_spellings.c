// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir --show-literals -std=c23
#define MASK 0x10
#define LETTER 'm'
#define TWICE(x) ((x) + (x))

enum { KIND = 0x7 };

int global_hex = 0x1F;
char global_char = 'a';
unsigned char table[] = {'x', 0x7f, 010, 12};

int characters(void) {
  char plain = 'a';
  int escaped = '\n';
  int quote = '\'';
  int hex_escape = '\x41';
  int multi = 'ab';
  int wide = L'w';
  int utf16 = u'x';
  int utf32 = U'y';
  int utf8 = u8'z';
  return plain + escaped + quote + hex_escape + multi + wide + utf16 + utf32 +
         utf8;
}

long long integers(void) {
  int decimal = 16;
  int hex = 0x10;
  int octal = 017;
  int zero = 0;
  int binary = 0b11;
  int separated = 0xFF'FF;
  unsigned suffixed = 0X10u;
  long size = 1L;
  long long wide = 0x10LL;
  return decimal + hex + octal + zero + binary + separated + suffixed + size +
         wide - 0x20;
}

double floats(void) {
  float single = 1.5f;
  double exponent = 1e10;
  double hex = 0x1p3;
  return single + exponent + hex;
}

int macros(int x) { return (x & MASK) + LETTER + TWICE(0x3); }

int cases(int x) {
  switch (x) {
  case 'z':
    return 0x7f;
  case 0x20:
    return 1;
  case -0x30:
    return 2;
  case MASK:
    return 3;
  case KIND:
    return 4;
  case 0x40 ... 0x4f:
    return 5;
  case 0x50 + 1:
    return 6;
  case (int)0x100000060LL:
    return 7;
  case 100:
    return 8;
  }
  return 0;
}

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_KIND:[0-9]+]] KIND = const<i32>(7);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     global %[[VALUE_global_hex:[0-9]+]] global_hex: i32 [storage=static] = const<i32>(31) [literal="0x1F"] [linkage=external];
// IR-NEXT:     global %[[VALUE_global_char:[0-9]+]] global_char: i8 [storage=static] = truncate<i8>(const<i32>(97) [literal="'a'"]) [linkage=external];
// IR-NEXT:     global %[[VALUE_table:[0-9]+]] table: array<u8, 4> [storage=static] = aggregate<array<u8, 4>, zero_fill=false>(index0 = reinterpret<u8>(truncate<i8>(const<i32>(120) [literal="'x'"])), index1 = reinterpret<u8>(truncate<i8>(const<i32>(127) [literal="0x7f"])), index2 = reinterpret<u8>(truncate<i8>(const<i32>(8) [literal="010"])), index3 = reinterpret<u8>(truncate<i8>(const<i32>(12)))) [linkage=external];
// IR-NEXT:     fn %[[VALUE_characters:[0-9]+]] @characters() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_plain:[0-9]+]] plain: i8 [storage=automatic] = truncate<i8>(const<i32>(97) [literal="'a'"]);
// IR-NEXT:         let %[[VALUE_escaped:[0-9]+]] escaped: i32 [storage=automatic] = const<i32>(10) [literal="'\\n'"];
// IR-NEXT:         let %[[VALUE_quote:[0-9]+]] quote: i32 [storage=automatic] = const<i32>(39) [literal="'\\''"];
// IR-NEXT:         let %[[VALUE_hex_escape:[0-9]+]] hex_escape: i32 [storage=automatic] = const<i32>(65) [literal="'\\x41'"];
// IR-NEXT:         let %[[VALUE_multi:[0-9]+]] multi: i32 [storage=automatic] = const<i32>(24930) [literal="'ab'"];
// IR-NEXT:         let %[[VALUE_wide:[0-9]+]] wide: i32 [storage=automatic] = const<i32>(119) [literal="L'w'"];
// IR-NEXT:         let %[[VALUE_utf16:[0-9]+]] utf16: i32 [storage=automatic] = reinterpret<i32>(widen<u32>(const<u16>(120) [literal="u'x'"]));
// IR-NEXT:         let %[[VALUE_utf32:[0-9]+]] utf32: i32 [storage=automatic] = reinterpret<i32>(const<u32>(121) [literal="U'y'"]);
// IR-NEXT:         let %[[VALUE_utf8:[0-9]+]] utf8: i32 [storage=automatic] = reinterpret<i32>(widen<u32>(const<u8>(122) [literal="u8'z'"]));
// IR-NEXT:         return add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(widen<i32>(read<i8>(%[[VALUE_plain]])), read<i32>(%[[VALUE_escaped]])), read<i32>(%[[VALUE_quote]])), read<i32>(%[[VALUE_hex_escape]])), read<i32>(%[[VALUE_multi]])), read<i32>(%[[VALUE_wide]])), read<i32>(%[[VALUE_utf16]])), read<i32>(%[[VALUE_utf32]])), read<i32>(%[[VALUE_utf8]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_integers:[0-9]+]] @integers() -> i64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_decimal:[0-9]+]] decimal: i32 [storage=automatic] = const<i32>(16);
// IR-NEXT:         let %[[VALUE_hex:[0-9]+]] hex: i32 [storage=automatic] = const<i32>(16) [literal="0x10"];
// IR-NEXT:         let %[[VALUE_octal:[0-9]+]] octal: i32 [storage=automatic] = const<i32>(15) [literal="017"];
// IR-NEXT:         let %[[VALUE_zero:[0-9]+]] zero: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:         let %[[VALUE_binary:[0-9]+]] binary: i32 [storage=automatic] = const<i32>(3) [literal="0b11"];
// IR-NEXT:         let %[[VALUE_separated:[0-9]+]] separated: i32 [storage=automatic] = const<i32>(65535) [literal="0xFF'FF"];
// IR-NEXT:         let %[[VALUE_suffixed:[0-9]+]] suffixed: u32 [storage=automatic] = const<u32>(16) [literal="0X10u"];
// IR-NEXT:         let %[[VALUE_size:[0-9]+]] size: i64 [storage=automatic] = const<i64>(1) [literal="1L"];
// IR-NEXT:         let %[[VALUE_wide_2:[0-9]+]] wide: i64 [storage=automatic] = const<i64>(16) [literal="0x10LL"];
// IR-NEXT:         return sub<i64>(add<i64>(reinterpret<i64>(add<i64>(reinterpret<i64>(widen<u64>(add<u32>(reinterpret<u32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(read<i32>(%[[VALUE_decimal]]), read<i32>(%[[VALUE_hex]])), read<i32>(%[[VALUE_octal]])), read<i32>(%[[VALUE_zero]])), read<i32>(%[[VALUE_binary]])), read<i32>(%[[VALUE_separated]]))), read<u32>(%[[VALUE_suffixed]])))), read<i64>(%[[VALUE_size]]))), read<i64>(%[[VALUE_wide_2]])), widen<i64>(const<i32>(32) [literal="0x20"]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_floats:[0-9]+]] @floats() -> f64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_single:[0-9]+]] single: f32 [storage=automatic] = const<f32>(1.5) [literal="1.5f"];
// IR-NEXT:         let %[[VALUE_exponent:[0-9]+]] exponent: f64 [storage=automatic] = const<f64>(10000000000.0) [literal="1e10"];
// IR-NEXT:         let %[[VALUE_hex_2:[0-9]+]] hex: f64 [storage=automatic] = const<f64>(8.0) [literal="0x1p3"];
// IR-NEXT:         return add<f64>(add<f64>(float_widen<f64>(read<f32>(%[[VALUE_single]])), read<f64>(%[[VALUE_exponent]])), read<f64>(%[[VALUE_hex_2]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(add<i32>(and<i32>(read<i32>(%[[VALUE_x]]), const<i32>(16) [literal="0x10"]), const<i32>(109) [literal="'m'"]), add<i32>(const<i32>(3) [literal="0x3"], const<i32>(3) [literal="0x3"]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_cases:[0-9]+]] @cases(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         switch %[[VALUE0:[0-9]+]] read<i32>(%[[VALUE_x_2]])
// IR-NEXT:             {
// IR-NEXT:                 case %[[VALUE0]] const<i32>(122) [literal="'z'"]:
// IR-NEXT:                     return const<i32>(127) [literal="0x7f"];
// IR-NEXT:                 case %[[VALUE0]] const<i32>(32) [literal="0x20"]:
// IR-NEXT:                     return const<i32>(1);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(-48) [literal="0x30"]:
// IR-NEXT:                     return const<i32>(2);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(16) [literal="0x10"]:
// IR-NEXT:                     return const<i32>(3);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(7) [literal="KIND"]:
// IR-NEXT:                     return const<i32>(4);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(64) [literal="0x40"] ... const<i32>(79) [literal="0x4f"]:
// IR-NEXT:                     return const<i32>(5);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(81):
// IR-NEXT:                     return const<i32>(6);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(96):
// IR-NEXT:                     return const<i32>(7);
// IR-NEXT:                 case %[[VALUE0]] const<i32>(100):
// IR-NEXT:                     return const<i32>(8);
// IR-NEXT:             }
// IR-NEXT:         return const<i32>(0);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
