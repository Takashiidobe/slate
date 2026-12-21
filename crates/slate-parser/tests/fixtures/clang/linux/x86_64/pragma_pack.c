#include <stddef.h>
#include <stdio.h>

struct NaturalBefore {
  unsigned char tag;
  unsigned int  value;
};

#pragma pack(push, 2)
struct PackedTwo {
  unsigned char tag;
  unsigned int  value;
};

#pragma pack(push, 1)
struct PackedOne {
  unsigned char tag;
  unsigned int  value;
};
#pragma pack(pop)

struct PackedTwoAgain {
  unsigned char tag;
  unsigned int  value;
};
#pragma pack(pop)

struct NaturalAfter {
  unsigned char tag;
  unsigned int  value;
};

int main(void) {
  struct PackedOne packed = {29, 31};
  printf(
      "%d %d %d %d %d %d %d %d %d %d %d\n", (int)sizeof(struct NaturalBefore),
      (int)offsetof(struct NaturalBefore, value), (int)sizeof(struct PackedTwo),
      (int)_Alignof(struct PackedTwo), (int)offsetof(struct PackedTwo, value),
      (int)sizeof(packed), (int)_Alignof(struct PackedOne),
      (int)offsetof(struct PackedOne, value),
      (int)sizeof(struct PackedTwoAgain),
      (int)offsetof(struct PackedTwoAgain, value),
      (int)offsetof(struct NaturalAfter, value));
  return packed.tag == 29 && packed.value == 31 ? 0 : 1;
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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_NaturalBefore:[0-9]+]] NaturalBefore = struct {
// DEFAULT-NEXT:         field0 tag: u8;
// DEFAULT-NEXT:         field1 value: u32;
// DEFAULT-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// DEFAULT-NEXT:     type @type[[TYPE_PackedTwo:[0-9]+]] PackedTwo = struct {
// DEFAULT-NEXT:         field0 tag: u8;
// DEFAULT-NEXT:         field1 value: u32;
// DEFAULT-NEXT:     } [size=6, align=2, offsets=[0, 2], underaligned=[1]];
// DEFAULT-NEXT:     type @type[[TYPE_PackedOne:[0-9]+]] PackedOne = struct {
// DEFAULT-NEXT:         field0 tag: u8;
// DEFAULT-NEXT:         field1 value: u32;
// DEFAULT-NEXT:     } [size=5, align=1, offsets=[0, 1], underaligned=[1]];
// DEFAULT-NEXT:     type @type[[TYPE_PackedTwoAgain:[0-9]+]] PackedTwoAgain = struct {
// DEFAULT-NEXT:         field0 tag: u8;
// DEFAULT-NEXT:         field1 value: u32;
// DEFAULT-NEXT:     } [size=6, align=2, offsets=[0, 2], underaligned=[1]];
// DEFAULT-NEXT:     type @type[[TYPE_NaturalAfter:[0-9]+]] NaturalAfter = struct {
// DEFAULT-NEXT:         field0 tag: u8;
// DEFAULT-NEXT:         field1 value: u32;
// DEFAULT-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 34> [storage=static] = code_units<array<i8, 34>>([37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 10, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_printf:[0-9]+]] @printf(%[[VALUE___format:[0-9]+]] __format: ptr<const i8> [restrict], ...) -> i32 [linkage=external] [c="int(const char *restrict, ...)"];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_packed:[0-9]+]] packed: @type[[TYPE_PackedOne]] [storage=automatic] = aggregate<@type[[TYPE_PackedOne]], zero_fill=false>(field0 = reinterpret<u8, reason=assign, fits=unknown>(truncate<i8, reason=assign, fits=always>(const<i32>(29))), field1 = reinterpret<u32, reason=assign, fits=always>(const<i32>(31)));
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<const i8>, ...) -> i32>(%[[VALUE_printf]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(34)>(%[[VALUE_str]])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(size_of<u64, @type[[TYPE_NaturalBefore]]>(8) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(offset_of<u64, @type[[TYPE_NaturalBefore]], value>(4) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(size_of<u64, @type[[TYPE_PackedTwo]]>(6) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(align_of<u64, @type[[TYPE_PackedTwo]]>(2) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(offset_of<u64, @type[[TYPE_PackedTwo]], value>(2) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(size_of<u64, @type[[TYPE_PackedOne]]>(5) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(align_of<u64, @type[[TYPE_PackedOne]]>(1) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(offset_of<u64, @type[[TYPE_PackedOne]], value>(1) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(size_of<u64, @type[[TYPE_PackedTwoAgain]]>(6) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(offset_of<u64, @type[[TYPE_PackedTwoAgain]], value>(2) [c="__size_t"])), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(offset_of<u64, @type[[TYPE_NaturalAfter]], value>(4) [c="__size_t"])));
// DEFAULT-NEXT:         return conditional<i32>(logical_and<bool>(eq<i32>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(field0(%[[VALUE_packed]])))), const<i32>(29)), eq<u32>(read<u32>(field1(%[[VALUE_packed]])), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(31)))), const<i32>(0), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
