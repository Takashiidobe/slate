// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

typedef int (*init_fn)(int);

int strong(int x) { return x; }
int other(int x) { return -x; }

const void *eq_strong = (strong == (init_fn)0) ? strong : strong;
const void *ne_strong = (strong != (init_fn)0) ? strong : other;

struct ops { int a; };
static const struct ops dma_ops = { 1 };
struct ops extern_ops;
int array[4];

const void *eq_object = (&dma_ops == (const struct ops *)0) ? &dma_ops : &dma_ops;
const void *ne_field = (&extern_ops.a != (int *)0) ? &extern_ops.a : 0;
const void *eq_array = (array == (int *)0) ? array : array;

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
// IR-NEXT:     type @type[[TYPE_init_fn:[0-9]+]] init_fn = ptr<fn(i32) -> i32>;
// IR-NEXT:     type @type[[TYPE_ops:[0-9]+]] ops = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     global %[[VALUE_eq_strong:[0-9]+]] eq_strong: ptr<const void> [storage=static] = pointer_cast<ptr<const void>>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_strong:[0-9]+]])) [linkage=external];
// IR-NEXT:     global %[[VALUE_ne_strong:[0-9]+]] ne_strong: ptr<const void> [storage=static] = pointer_cast<ptr<const void>>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_strong]])) [linkage=external];
// IR-NEXT:     global %[[VALUE_dma_ops:[0-9]+]] dma_ops: @type[[TYPE_ops]] [storage=static] [const] = aggregate<@type[[TYPE_ops]], zero_fill=false>(field0 = const<i32>(1)) [linkage=internal];
// IR-NEXT:     global %[[VALUE_extern_ops:[0-9]+]] extern_ops: @type[[TYPE_ops]] [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_array:[0-9]+]] array: array<i32, 4> [storage=static] [align=16] [linkage=external];
// IR-NEXT:     global %[[VALUE_eq_object:[0-9]+]] eq_object: ptr<const void> [storage=static] = pointer_cast<ptr<const void>>(addr_of<ptr<const @type[[TYPE_ops]]>>(%[[VALUE_dma_ops]])) [linkage=external];
// IR-NEXT:     global %[[VALUE_ne_field:[0-9]+]] ne_field: ptr<const void> [storage=static] = pointer_cast<ptr<const void>>(addr_of<ptr<i32>>(field0(%[[VALUE_extern_ops]]))) [linkage=external];
// IR-NEXT:     global %[[VALUE_eq_array:[0-9]+]] eq_array: ptr<const void> [storage=static] = pointer_cast<ptr<const void>>(array_decay<ptr<i32>, length=Some(4)>(%[[VALUE_array]])) [linkage=external];
// IR-NEXT:     fn %[[VALUE_strong]] @strong(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<i32>(%[[VALUE_x]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_other:[0-9]+]] @other(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return neg<i32>(read<i32>(%[[VALUE_x_2]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
