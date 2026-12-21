/* Make sure that we don't free any temp stack slots associated with
   initializing marker before we're finished with them.  */

extern void abort();

typedef struct {
  short v16;
} __attribute__((packed)) jint16_t;

struct node {
  jint16_t magic;
  jint16_t nodetype;
  int      totlen;
} __attribute__((packed));

struct node node, *node_p = &node;

int main() {
  struct node marker = {.magic    = (jint16_t){0x1985},
                        .nodetype = (jint16_t){0x2003},
                        .totlen   = node_p->totlen};
  if (marker.magic.v16 != 0x1985)
    abort();
  if (marker.nodetype.v16 != 0x2003)
    abort();
  return 0;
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
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 v16: i16;
// DEFAULT-NEXT:     } [size=2, align=1, offsets=[0], underaligned=[0]];
// DEFAULT-NEXT:     type @type[[TYPE_jint16_t:[0-9]+]] jint16_t = @type[[TYPE0]];
// DEFAULT-NEXT:     type @type[[TYPE_node:[0-9]+]] node = struct {
// DEFAULT-NEXT:         field0 magic: @type[[TYPE0]] [c="jint16_t"];
// DEFAULT-NEXT:         field1 nodetype: @type[[TYPE0]] [c="jint16_t"];
// DEFAULT-NEXT:         field2 totlen: i32;
// DEFAULT-NEXT:     } [size=8, align=1, offsets=[0, 2, 4], underaligned=[2]];
// DEFAULT-NEXT:     global %[[VALUE_node:[0-9]+]] node: @type[[TYPE_node]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_node_p:[0-9]+]] node_p: ptr<@type[[TYPE_node]]> [storage=static] = addr_of<ptr<@type[[TYPE_node]]>>(%[[VALUE_node]]) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_marker:[0-9]+]] marker: @type[[TYPE_node]] [storage=automatic] = aggregate<@type[[TYPE_node]], zero_fill=false>(field0 = copy<@type[[TYPE0]], reason=assign>(read<@type[[TYPE0]]>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<@type[[TYPE0]], zero_fill=false>(field0 = truncate<i16, reason=assign, fits=always>(const<i32>(6533)))) [c="jint16_t"]) [c="jint16_t"], field1 = copy<@type[[TYPE0]], reason=assign>(read<@type[[TYPE0]]>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<@type[[TYPE0]], zero_fill=false>(field0 = truncate<i16, reason=assign, fits=always>(const<i32>(8195)))) [c="jint16_t"]) [c="jint16_t"], field2 = read<i32>(field2(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE_node_p]])))));
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(field0(field0(%[[VALUE_marker]])))), const<i32>(6533))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(field0(field1(%[[VALUE_marker]])))), const<i32>(8195))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
