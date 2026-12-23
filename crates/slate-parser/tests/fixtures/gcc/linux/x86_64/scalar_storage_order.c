// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

#define BIG __attribute__((scalar_storage_order("big-endian")))
#define LITTLE __attribute__((__scalar_storage_order__("little-endian")))

typedef int vec __attribute__((vector_size(8)));

struct nested { int own; };
struct BIG big { int a; short b[2]; struct nested n; unsigned x : 3, y : 13; };
struct LITTLE little { int a; };
union BIG both { int i; char c[4]; };
typedef struct { int a; } BIG trailing;

#pragma scalar_storage_order big-endian
struct pragma_big { int a; struct LITTLE inner { int b; } n; };
#pragma scalar_storage_order little-endian
struct pragma_little { int a; };
#pragma scalar_storage_order big-endian
#pragma scalar_storage_order default
struct pragma_default { int a; };

struct BIG others { vec v; void *p; struct nested n; int a[2]; };

struct big one;
struct little two;
union both three;
trailing four;
struct pragma_big five;
struct pragma_little six;
struct pragma_default seven;

void *addresses(struct others *o, int which) {
    void *all[] = {&o->v, &o->n, &o->n.own, &o->a, o->a, o};
    return all[which];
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
// IR-NEXT:     type @type[[TYPE_vec:[0-9]+]] vec = vector<i32, 2>;
// IR-NEXT:     type @type[[TYPE_nested:[0-9]+]] nested = struct {
// IR-NEXT:         field0 own: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_big:[0-9]+]] big = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: array<i16, 2>;
// IR-NEXT:         field2 n: @type[[TYPE_nested]];
// IR-NEXT:         field3 x: u32 : 3;
// IR-NEXT:         field4 y: u32 : 13;
// IR-NEXT:     } [size=16, align=4, offsets=[0, 4, 8, 12, 12], bit_offsets=[None, None, None, Some(96), Some(99)], bit_units=[(12, 2)], field_units=[None, None, None, Some(0), Some(0)], order=big];
// IR-NEXT:     type @type[[TYPE_little:[0-9]+]] little = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_both:[0-9]+]] both = union {
// IR-NEXT:         field0 i: i32;
// IR-NEXT:         field1 c: array<i8, 4>;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0], order=big];
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0], order=big];
// IR-NEXT:     type @type[[TYPE_trailing:[0-9]+]] trailing = @type[[TYPE0]];
// IR-NEXT:     type @type[[TYPE_pragma_big:[0-9]+]] pragma_big = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 n: @type[[TYPE_inner:[0-9]+]];
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4], order=big];
// IR-NEXT:     type @type[[TYPE_inner]] inner = struct {
// IR-NEXT:         field0 b: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_pragma_little:[0-9]+]] pragma_little = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_pragma_default:[0-9]+]] pragma_default = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_others:[0-9]+]] others = struct {
// IR-NEXT:         field0 v: vector<i32, 2> [c="vec"];
// IR-NEXT:         field1 p: ptr<void>;
// IR-NEXT:         field2 n: @type[[TYPE_nested]];
// IR-NEXT:         field3 a: array<i32, 2>;
// IR-NEXT:     } [size=32, align=8, offsets=[0, 8, 16, 20], order=big];
// IR-NEXT:     global %[[VALUE_one:[0-9]+]] one: @type[[TYPE_big]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_two:[0-9]+]] two: @type[[TYPE_little]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_three:[0-9]+]] three: @type[[TYPE_both]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_four:[0-9]+]] four: @type[[TYPE0]] [storage=static] [linkage=external] [c="trailing"];
// IR-NEXT:     global %[[VALUE_five:[0-9]+]] five: @type[[TYPE_pragma_big]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_six:[0-9]+]] six: @type[[TYPE_pragma_little]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_seven:[0-9]+]] seven: @type[[TYPE_pragma_default]] [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_addresses:[0-9]+]] @addresses(%[[VALUE_o:[0-9]+]] o: ptr<@type[[TYPE_others]]>, %[[VALUE_which:[0-9]+]] which: i32) -> ptr<void> [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_all:[0-9]+]] all: array<ptr<void>, 6> [storage=automatic] [align=16] = aggregate<array<ptr<void>, 6>, zero_fill=false>(index0 = pointer_cast<ptr<void>>(addr_of<ptr<vector<i32, 2>>>(field0(deref(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]])))) [c="vec *"]), index1 = pointer_cast<ptr<void>>(addr_of<ptr<@type[[TYPE_nested]]>>(field2(deref(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]]))))), index2 = pointer_cast<ptr<void>>(addr_of<ptr<i32>>(field0(field2(deref(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]])))))), index3 = pointer_cast<ptr<void>>(addr_of<ptr<array<i32, 2>>>(field3(deref(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]]))))), index4 = pointer_cast<ptr<void>>(array_decay<ptr<i32>, length=Some(2)>(field3(deref(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]]))))), index5 = pointer_cast<ptr<void>>(read<ptr<@type[[TYPE_others]]>>(%[[VALUE_o]])));
// IR-NEXT:         return read<ptr<void>>(deref(ptr_offset<ptr<ptr<void>>, subtract=false>(array_decay<ptr<ptr<void>>, length=Some(6)>(%[[VALUE_all]]), read<i32>(%[[VALUE_which]]))));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
