// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -std=c23

#define C(a, b) __builtin_types_compatible_p(a, b)

struct A { int a; union { int c; float d; }; } gA;
struct N { int a; struct { union { int c; float d; }; long e; }; } gN;
struct M { int a; union { int c; float d; }; } gM;
struct { int c; } ga;

int take(struct A x) { return x.c; }

void same_scope(void) {
    struct A { int a; union { int c; float d; }; } x = {1, {2}};
    struct A { int a; union { int c; float d; }; } y = x;
    (void)y;
}

int cross_scope(void) {
    struct A { int a; union { int c; float d; }; } y = {0, {3}};
    struct N { int a; struct { union { int c; float d; }; long e; }; } n;
    static_assert(C(typeof(gA), typeof(y)));
    static_assert(C(typeof(gN), typeof(n)));
    struct { int c; } la;
    static_assert(!C(typeof(la), typeof(ga)));
    return take(y);
}

void incompatible(void) {
    struct M { int a; union { int c; double d; }; } m;
    static_assert(!C(typeof(gM), typeof(m)));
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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     type @type[[TYPE_A:[0-9]+]] A = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE0:[0-9]+]];
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE0]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_N:[0-9]+]] N = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE1:[0-9]+]];
// IR-NEXT:     } [size=24, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE1]] = struct {
// IR-NEXT:         field0 <anonymous>: @type[[TYPE2:[0-9]+]];
// IR-NEXT:         field1 e: i64;
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE2]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_M:[0-9]+]] M = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE3:[0-9]+]];
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE3]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE4:[0-9]+]] = struct {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_A_2:[0-9]+]] A = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE5:[0-9]+]];
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE5]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE6:[0-9]+]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_A_3:[0-9]+]] A = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE7:[0-9]+]];
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE7]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_N_2:[0-9]+]] N = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE8:[0-9]+]];
// IR-NEXT:     } [size=24, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE8]] = struct {
// IR-NEXT:         field0 <anonymous>: @type[[TYPE9:[0-9]+]];
// IR-NEXT:         field1 e: i64;
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE9]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE10:[0-9]+]] = struct {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_M_2:[0-9]+]] M = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 <anonymous>: @type[[TYPE11:[0-9]+]];
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE11]] = union {
// IR-NEXT:         field0 c: i32;
// IR-NEXT:         field1 d: f64;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// IR-NEXT:     global %[[VALUE_gA:[0-9]+]] gA: @type[[TYPE_A]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_gN:[0-9]+]] gN: @type[[TYPE_N]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_gM:[0-9]+]] gM: @type[[TYPE_M]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_ga:[0-9]+]] ga: @type[[TYPE4]] [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_take:[0-9]+]] @take(%[[VALUE_x:[0-9]+]] x: @type[[TYPE_A]]) -> i32 [linkage=external] [abi=sysv64(native_c) -> scalar] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<i32>(field0(field1(%[[VALUE_x]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_same_scope:[0-9]+]] @same_scope() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE_x_2:[0-9]+]] x: @type[[TYPE_A_2]] [storage=automatic] = aggregate<@type[[TYPE_A_2]], zero_fill=false>(field0 = const<i32>(1), field1 = aggregate<@type[[TYPE5]], zero_fill=false>(field0 = const<i32>(2)));
// IR-NEXT:         let %[[VALUE_y:[0-9]+]] y: @type[[TYPE_A_2]] [storage=automatic] = copy<@type[[TYPE_A_2]], reason=assign>(read<@type[[TYPE_A_2]]>(%[[VALUE_x_2]]));
// IR-NEXT:         read<@type[[TYPE_A_2]]>(%[[VALUE_y]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_cross_scope:[0-9]+]] @cross_scope() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_y_2:[0-9]+]] y: @type[[TYPE_A_3]] [storage=automatic] = aggregate<@type[[TYPE_A_3]], zero_fill=false>(field0 = const<i32>(0), field1 = aggregate<@type[[TYPE7]], zero_fill=false>(field0 = const<i32>(3)));
// IR-NEXT:         let %[[VALUE_n:[0-9]+]] n: @type[[TYPE_N_2]] [storage=automatic];
// IR-NEXT:         let %[[VALUE_la:[0-9]+]] la: @type[[TYPE10]] [storage=automatic];
// IR-NEXT:         return call<i32, signature=fn(@type[[TYPE_A]]) -> i32, abi=sysv64(native_c) -> scalar>(%[[VALUE_take]], copy<@type[[TYPE_A]], reason=arg>(read<@type[[TYPE_A_3]]>(%[[VALUE_y_2]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_incompatible:[0-9]+]] @incompatible() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE_m:[0-9]+]] m: @type[[TYPE_M_2]] [storage=automatic];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
