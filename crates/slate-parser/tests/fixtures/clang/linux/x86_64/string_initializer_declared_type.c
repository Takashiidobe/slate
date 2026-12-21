typedef char text_t;
typedef unsigned char byte_t;

static const text_t name[] = "abc";
static const byte_t tag[4] = "ab";
static const char plain[3] = "xy";

struct record {
  byte_t label[4];
  text_t rows[2][3];
};

static const struct record entry = {"id", {"ab", "cd"}};

int main(void) {
  byte_t local[] = "zz";
  return name[0] + tag[1] + plain[0] + entry.label[0] + entry.rows[1][0] + local[1];
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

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
// DEFAULT-NEXT:     type @type[[TYPE_text_t:[0-9]+]] text_t = i8;
// DEFAULT-NEXT:     type @type[[TYPE_byte_t:[0-9]+]] byte_t = u8;
// DEFAULT-NEXT:     type @type[[TYPE_record:[0-9]+]] record = struct {
// DEFAULT-NEXT:         field0 label: array<u8, 4> [c="byte_t[4]"];
// DEFAULT-NEXT:         field1 rows: array<array<i8, 3>, 2> [c="text_t[2][3]"];
// DEFAULT-NEXT:     } [size=10, align=1, offsets=[0, 4]];
// DEFAULT-NEXT:     global %[[VALUE_name:[0-9]+]] name: array<i8, 4> [storage=static] [const] = code_units<array<i8, 4>>([97, 98, 99, 0]) [c="const text_t[4]"] [linkage=internal] [c="const text_t[]"];
// DEFAULT-NEXT:     global %[[VALUE_tag:[0-9]+]] tag: array<u8, 4> [storage=static] [const] = code_units<array<u8, 4>>([97, 98, 0, 0]) [c="const byte_t[4]"] [linkage=internal] [c="const byte_t[4]"];
// DEFAULT-NEXT:     global %[[VALUE_plain:[0-9]+]] plain: array<i8, 3> [storage=static] [const] = code_units<array<i8, 3>>([120, 121, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_entry:[0-9]+]] entry: @type[[TYPE_record]] [storage=static] [const] = aggregate<@type[[TYPE_record]], zero_fill=false>(field0 = code_units<array<u8, 4>>([105, 100, 0, 0]) [c="byte_t[4]"], field1 = aggregate<array<array<i8, 3>, 2>, zero_fill=false>(index0 = code_units<array<i8, 3>>([97, 98, 0]) [c="text_t[3]"], index1 = code_units<array<i8, 3>>([99, 100, 0]) [c="text_t[3]"])) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_local:[0-9]+]] local: array<u8, 3> [storage=automatic] = code_units<array<u8, 3>>([122, 122, 0]) [c="byte_t[3]"] [c="byte_t[]"];
// DEFAULT-NEXT:         return add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(widen<i32>(read<i8>(deref(ptr_offset<ptr<const i8>, subtract=false>(array_decay<ptr<const i8>, length=Some(4)>(%[[VALUE_name]]), const<i32>(0)))) [c="text_t"]), reinterpret<i32>(widen<u32>(read<u8>(deref(ptr_offset<ptr<const u8>, subtract=false>(array_decay<ptr<const u8>, length=Some(4)>(%[[VALUE_tag]]), const<i32>(1)))) [c="byte_t"]))), widen<i32>(read<i8>(deref(ptr_offset<ptr<const i8>, subtract=false>(array_decay<ptr<const i8>, length=Some(3)>(%[[VALUE_plain]]), const<i32>(0)))))), reinterpret<i32>(widen<u32>(read<u8>(deref(ptr_offset<ptr<const u8>, subtract=false>(array_decay<ptr<const u8>, length=Some(4)>(field0(%[[VALUE_entry]])), const<i32>(0)))) [c="byte_t"]))), widen<i32>(read<i8>(deref(ptr_offset<ptr<const i8>, subtract=false>(array_decay<ptr<const i8>, length=Some(3)>(deref(ptr_offset<ptr<const array<i8, 3>>, subtract=false>(array_decay<ptr<const array<i8, 3>>, length=Some(2)>(field1(%[[VALUE_entry]])), const<i32>(1)))), const<i32>(0)))) [c="text_t"])), reinterpret<i32>(widen<u32>(read<u8>(deref(ptr_offset<ptr<u8>, subtract=false>(array_decay<ptr<u8>, length=Some(3)>(%[[VALUE_local]]), const<i32>(1)))) [c="byte_t"])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
