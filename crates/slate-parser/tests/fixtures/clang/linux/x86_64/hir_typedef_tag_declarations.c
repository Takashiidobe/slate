struct node;
typedef struct node *link;
struct node {
    link next;
    int value;
};
enum color { RED, GREEN = 4, BLUE };
typedef enum color color_t;
typedef int handler(int) __attribute__((noreturn));
struct { int x; } anonymous;

int pick(color_t c) {
    enum color { RED = 7 };
    typedef long wide;
    struct node local = {0, RED};
    wide total = local.value + c + BLUE;
    return (int)total + (int)sizeof(link) + anonymous.x;
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir -std=c23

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
// DEFAULT-NEXT:     type @type[[TYPE_node:[0-9]+]] node = struct {
// DEFAULT-NEXT:         field0 next: ptr<@type[[TYPE_node]]> [c="link"];
// DEFAULT-NEXT:         field1 value: i32;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_link:[0-9]+]] link = ptr<@type[[TYPE_node]]>;
// DEFAULT-NEXT:     type @type[[TYPE_color:[0-9]+]] color = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_RED:[0-9]+]] RED = const<i32>(0);
// DEFAULT-NEXT:         %[[VALUE_GREEN:[0-9]+]] GREEN = const<i32>(4);
// DEFAULT-NEXT:         %[[VALUE_BLUE:[0-9]+]] BLUE = const<i32>(5);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_color_t:[0-9]+]] color_t = @type[[TYPE_color]];
// DEFAULT-NEXT:     type @type[[TYPE_handler:[0-9]+]] handler = fn(i32) -> i32;
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 x: i32;
// DEFAULT-NEXT:     } [size=4, align=4, offsets=[0]];
// DEFAULT-NEXT:     type @type[[TYPE_color_2:[0-9]+]] color = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_RED_2:[0-9]+]] RED = const<i32>(7);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = i64;
// DEFAULT-NEXT:     global %[[VALUE_anonymous:[0-9]+]] anonymous: @type[[TYPE0]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_pick:[0-9]+]] @pick(%[[VALUE_c:[0-9]+]] c: @type[[TYPE_color]] [c="color_t"]) -> i32 [linkage=external] [fallthrough=ub_if_used] [c="int(color_t)"] {
// DEFAULT-NEXT:         let %[[VALUE_local:[0-9]+]] local: @type[[TYPE_node]] [storage=automatic] = aggregate<@type[[TYPE_node]], zero_fill=false>(field0 = null<ptr<@type[[TYPE_node]]>> [c="link"], field1 = const<i32>(7));
// DEFAULT-NEXT:         let %[[VALUE_total:[0-9]+]] total: i64 [storage=automatic] = reinterpret<i64, reason=assign, fits=unknown>(widen<u64, reason=assign>(add<u32, overflow=wrap>(add<u32, overflow=wrap>(reinterpret<u32, reason=usual_arith, fits=unknown>(read<i32>(field1(%[[VALUE_local]]))), enum_to_int<u32, reason=promotion>(read<@type[[TYPE_color]]>(%[[VALUE_c]]) [c="color_t"])), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(5))))) [c="wide"] [c="wide"];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(truncate<i32, reason=explicit, fits=unknown>(read<i64>(%[[VALUE_total]]) [c="wide"]), reinterpret<i32, reason=explicit, fits=unknown>(truncate<u32, reason=explicit, fits=always>(size_of<u64, ptr<@type[[TYPE_node]]>>(8) [c="__size_t"]))), read<i32>(field0(%[[VALUE_anonymous]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
