// SLATE-FILECHECK-DEFINES CHECK
// SLATE-FILECHECK-ARGS --dump-ir --show-spans

int first;

struct forward;
struct completed;
int parameter(struct parameter_first *p, union inline_union { int i; } *u);
struct outer {
    struct member_first *next;
    struct nested { int n; } nested;
    struct { int anonymous; };
};
struct completed { int done; };
typedef struct aliased { struct aliased *next; } aliased_t, *aliased_ptr;
typedef struct { int unnamed; } unnamed_t;
typedef struct alias_first alias_first_t;
struct alias_first { int x; };
enum color { RED } paint;
int size = sizeof(struct in_sizeof { int s; });

int body(struct completed *c) {
    struct completed;
    struct completed *inner = 0;
    struct local { int l; } value = {1};
    typedef struct local local_t;
    return inner == 0 && c != 0 && ((local_t *)&value)->l;
}

// SLATE-FILECHECK-BEGIN CHECK
// CHECK: module {
// CHECK-NEXT:     target "x86_64-unknown-linux-gnu" {
// CHECK-NEXT:         endian = little;
// CHECK-NEXT:         pointer [size=8, align=8];
// CHECK-NEXT:         stack_alignment = 16;
// CHECK-NEXT:         long_double = f80;
// CHECK-NEXT:         storage bool [size=1, align=1];
// CHECK-NEXT:         storage i8, u8 [size=1, align=1];
// CHECK-NEXT:         storage i16, u16 [size=2, align=2];
// CHECK-NEXT:         storage i32, u32 [size=4, align=4];
// CHECK-NEXT:         storage i64, u64 [size=8, align=8];
// CHECK-NEXT:         storage i128, u128 [size=16, align=16];
// CHECK-NEXT:         storage bf16 [size=2, align=2];
// CHECK-NEXT:         storage f16 [size=2, align=2];
// CHECK-NEXT:         storage f32 [size=4, align=4];
// CHECK-NEXT:         storage f64 [size=8, align=8];
// CHECK-NEXT:         storage f80 [size=16, align=16];
// CHECK-NEXT:         storage f128 [size=16, align=16];
// CHECK-NEXT:         storage d32 [size=4, align=4];
// CHECK-NEXT:         storage d64 [size=8, align=8];
// CHECK-NEXT:         storage d128 [size=16, align=16];
// CHECK-NEXT:     }
// CHECK-NEXT:     atomic_layout = promote;
// CHECK-NEXT:     type @type[[TYPE_forward:[0-9]+]] forward = struct incomplete [spelling=[[#FILE0:]]:20+7, expansion={{[0-9]+}}:20+7];
// CHECK-NEXT:     type @type[[TYPE_completed:[0-9]+]] completed = struct {
// CHECK-NEXT:         field0 done: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:240+30, expansion=[[#FILE0]]:240+30];
// CHECK-NEXT:     type @type[[TYPE_parameter_first:[0-9]+]] parameter_first = struct incomplete [spelling=[[#FILE0]]:68+15, expansion=[[#FILE0]]:68+15];
// CHECK-NEXT:     type @type[[TYPE_inline_union:[0-9]+]] inline_union = union {
// CHECK-NEXT:         field0 i: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:88+29, expansion=[[#FILE0]]:88+29];
// CHECK-NEXT:     type @type[[TYPE_outer:[0-9]+]] outer = struct {
// CHECK-NEXT:         field0 next: ptr<@type[[TYPE_member_first:[0-9]+]]>;
// CHECK-NEXT:         field1 nested: @type[[TYPE_nested:[0-9]+]];
// CHECK-NEXT:         field2 <anonymous>: @type[[TYPE0:[0-9]+]];
// CHECK-NEXT:     } [size=16, align=8, offsets=[0, 8, 12]] [spelling=[[#FILE0]]:123+115, expansion=[[#FILE0]]:123+115];
// CHECK-NEXT:     type @type[[TYPE_member_first]] member_first = struct incomplete [spelling=[[#FILE0]]:149+12, expansion=[[#FILE0]]:149+12];
// CHECK-NEXT:     type @type[[TYPE_nested]] nested = struct {
// CHECK-NEXT:         field0 n: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:173+24, expansion=[[#FILE0]]:173+24];
// CHECK-NEXT:     type @type[[TYPE0]] = struct {
// CHECK-NEXT:         field0 anonymous: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:210+25, expansion=[[#FILE0]]:210+25];
// CHECK-NEXT:     type @type[[TYPE_aliased:[0-9]+]] aliased = struct {
// CHECK-NEXT:         field0 next: ptr<@type[[TYPE_aliased]]>;
// CHECK-NEXT:     } [size=8, align=8, offsets=[0]] [spelling=[[#FILE0]]:280+40, expansion=[[#FILE0]]:280+40];
// CHECK-NEXT:     type @type[[TYPE_aliased_t:[0-9]+]] aliased_t = @type[[TYPE_aliased]] [spelling=[[#FILE0]]:321+9, expansion=[[#FILE0]]:321+9];
// CHECK-NEXT:     type @type[[TYPE_aliased_ptr:[0-9]+]] aliased_ptr = ptr<@type[[TYPE_aliased]]> [spelling=[[#FILE0]]:332+12, expansion=[[#FILE0]]:332+12];
// CHECK-NEXT:     type @type[[TYPE1:[0-9]+]] = struct {
// CHECK-NEXT:         field0 unnamed: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:354+23, expansion=[[#FILE0]]:354+23];
// CHECK-NEXT:     type @type[[TYPE_unnamed_t:[0-9]+]] unnamed_t = @type[[TYPE1]] [spelling=[[#FILE0]]:378+9, expansion=[[#FILE0]]:378+9];
// CHECK-NEXT:     type @type[[TYPE_alias_first:[0-9]+]] alias_first = struct {
// CHECK-NEXT:         field0 x: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:431+29, expansion=[[#FILE0]]:431+29];
// CHECK-NEXT:     type @type[[TYPE_alias_first_t:[0-9]+]] alias_first_t = @type[[TYPE_alias_first]] [spelling=[[#FILE0]]:416+13, expansion=[[#FILE0]]:416+13];
// CHECK-NEXT:     type @type[[TYPE_color:[0-9]+]] color = enum : u32 {
// CHECK-NEXT:         %[[VALUE_RED:[0-9]+]] RED = const<i32>(0);
// CHECK-NEXT:     } [size=4, align=4] [spelling=[[#FILE0]]:462+18, expansion=[[#FILE0]]:462+18];
// CHECK-NEXT:     type @type[[TYPE_in_sizeof:[0-9]+]] in_sizeof = struct {
// CHECK-NEXT:         field0 s: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:506+27, expansion=[[#FILE0]]:506+27];
// CHECK-NEXT:     type @type[[TYPE_completed_2:[0-9]+]] completed = struct incomplete [spelling=[[#FILE0]]:580+9, expansion=[[#FILE0]]:580+9];
// CHECK-NEXT:     type @type[[TYPE_local:[0-9]+]] local = struct {
// CHECK-NEXT:         field0 l: i32;
// CHECK-NEXT:     } [size=4, align=4, offsets=[0]] [spelling=[[#FILE0]]:628+23, expansion=[[#FILE0]]:628+23];
// CHECK-NEXT:     type @type[[TYPE_local_t:[0-9]+]] local_t = @type[[TYPE_local]] [spelling=[[#FILE0]]:690+7, expansion=[[#FILE0]]:690+7];
// CHECK-NEXT:     global %[[VALUE_first:[0-9]+]] first: i32 [storage=static] [linkage=external] [spelling=[[#FILE0]]:5+5, expansion=[[#FILE0]]:5+5];
// CHECK-NEXT:     global %[[VALUE_paint:[0-9]+]] paint: @type[[TYPE_color]] [storage=static] [linkage=external] [spelling=[[#FILE0]]:481+5, expansion=[[#FILE0]]:481+5];
// CHECK-NEXT:     global %[[VALUE_size:[0-9]+]] size: i32 [storage=static] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, @type[[TYPE_in_sizeof]]>(4) [c="__size_t"])) [linkage=external] [spelling=[[#FILE0]]:492+42, expansion=[[#FILE0]]:492+42];
// CHECK-NEXT:     fn %[[VALUE_parameter:[0-9]+]] @parameter(%[[VALUE_p:[0-9]+]] p: ptr<@type[[TYPE_parameter_first]]>, %[[VALUE_u:[0-9]+]] u: ptr<@type[[TYPE_inline_union]]>) -> i32 [linkage=external] [spelling=[[#FILE0]]:51+70, expansion=[[#FILE0]]:51+70];
// CHECK-NEXT:     fn %[[VALUE_body:[0-9]+]] @body(%[[VALUE_c:[0-9]+]] c: ptr<@type[[TYPE_completed]]>) -> i32 [linkage=external] [fallthrough=ub_if_used] [spelling=[[#FILE0]]:537+222, expansion=[[#FILE0]]:537+222] {
// CHECK-NEXT:         let %[[VALUE_inner:[0-9]+]] inner: ptr<@type[[TYPE_completed_2]]> [storage=automatic] = null<ptr<@type[[TYPE_completed_2]]>>;
// CHECK-NEXT:         let %[[VALUE_value:[0-9]+]] value: @type[[TYPE_local]] [storage=automatic] = aggregate<@type[[TYPE_local]], zero_fill=false>(field0 = const<i32>(1));
// CHECK-NEXT:         return from_bool<i32, reason=return>(logical_and<bool>(logical_and<bool>(eq<ptr<@type[[TYPE_completed_2]]>>(read<ptr<@type[[TYPE_completed_2]]>>(%[[VALUE_inner]]), null<ptr<@type[[TYPE_completed_2]]>>), ne<ptr<@type[[TYPE_completed]]>>(read<ptr<@type[[TYPE_completed]]>>(%[[VALUE_c]]), null<ptr<@type[[TYPE_completed]]>>)), ne<i32>(read<i32>(field0(deref(addr_of<ptr<@type[[TYPE_local]]>>(%[[VALUE_value]])))), const<i32>(0))));
// CHECK-NEXT:     }
// CHECK-NEXT: }
// SLATE-FILECHECK-END CHECK
