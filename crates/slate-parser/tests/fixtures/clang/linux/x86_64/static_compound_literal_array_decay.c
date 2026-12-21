#include <stdio.h>

struct fifo { unsigned in, out, mask; void *data; int buf[4]; };
static struct fifo queue = (struct fifo){ .mask = 3, .data = queue.buf };
static struct fifo shifted = (struct fifo){ .mask = 3, .data = (shifted).buf + 1 };

static const int parents[][2] = { {1, 2}, {3, 4} };
struct init_data { const int *parent; };
static struct init_data *selected = &(struct init_data){ .parent = parents[1] };

struct outer { struct fifo inner; };
static struct outer nested;
static struct init_data *member = &(struct init_data){ .parent = nested.inner.buf };

int main(void) {
    queue.buf[2] = 7;
    nested.inner.buf[0] = 9;
    printf("%d %d %d %d %d\n", queue.data == queue.buf, ((int *)queue.data)[2],
           shifted.data == shifted.buf + 1, selected->parent[1], *member->parent);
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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_fifo:[0-9]+]] fifo = struct {
// DEFAULT-NEXT:         field0 in: u32;
// DEFAULT-NEXT:         field1 out: u32;
// DEFAULT-NEXT:         field2 mask: u32;
// DEFAULT-NEXT:         field3 data: ptr<void>;
// DEFAULT-NEXT:         field4 buf: array<i32, 4>;
// DEFAULT-NEXT:     } [size=40, align=8, offsets=[0, 4, 8, 16, 24]];
// DEFAULT-NEXT:     type @type[[TYPE_init_data:[0-9]+]] init_data = struct {
// DEFAULT-NEXT:         field0 parent: ptr<const i32>;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0]];
// DEFAULT-NEXT:     type @type[[TYPE_outer:[0-9]+]] outer = struct {
// DEFAULT-NEXT:         field0 inner: @type[[TYPE_fifo]];
// DEFAULT-NEXT:     } [size=40, align=8, offsets=[0]];
// DEFAULT-NEXT:     global %[[VALUE_queue:[0-9]+]] queue: @type[[TYPE_fifo]] [storage=static] = copy<@type[[TYPE_fifo]], reason=assign>(read<@type[[TYPE_fifo]]>(compound_literal %[[VALUE0:[0-9]+]] [storage=static] = aggregate<@type[[TYPE_fifo]], zero_fill=true>(field2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(3)), field3 = pointer_cast<ptr<void>, reason=assign>(array_decay<ptr<i32>, length=Some(4)>(field4(%[[VALUE_queue]])))))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_shifted:[0-9]+]] shifted: @type[[TYPE_fifo]] [storage=static] = copy<@type[[TYPE_fifo]], reason=assign>(read<@type[[TYPE_fifo]]>(compound_literal %[[VALUE1:[0-9]+]] [storage=static] = aggregate<@type[[TYPE_fifo]], zero_fill=true>(field2 = reinterpret<u32, reason=assign, fits=always>(const<i32>(3)), field3 = pointer_cast<ptr<void>, reason=assign>(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(4)>(field4(%[[VALUE_shifted]])), const<i32>(1)))))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_parents:[0-9]+]] parents: array<array<i32, 2>, 2> [storage=static] [const] [align=16] = aggregate<array<array<i32, 2>, 2>, zero_fill=false>(index0 = aggregate<array<i32, 2>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2)), index1 = aggregate<array<i32, 2>, zero_fill=false>(index0 = const<i32>(3), index1 = const<i32>(4))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_selected:[0-9]+]] selected: ptr<@type[[TYPE_init_data]]> [storage=static] = addr_of<ptr<@type[[TYPE_init_data]]>>(compound_literal %[[VALUE2:[0-9]+]] [storage=static] = aggregate<@type[[TYPE_init_data]], zero_fill=false>(field0 = array_decay<ptr<const i32>, length=Some(2)>(deref(ptr_offset<ptr<const array<i32, 2>>, subtract=false, element=array<i32, 2>, overflow=ub>(array_decay<ptr<const array<i32, 2>>, length=Some(2)>(%[[VALUE_parents]]), const<i32>(1)))))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_nested:[0-9]+]] nested: @type[[TYPE_outer]] [storage=static] [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_member:[0-9]+]] member: ptr<@type[[TYPE_init_data]]> [storage=static] = addr_of<ptr<@type[[TYPE_init_data]]>>(compound_literal %[[VALUE3:[0-9]+]] [storage=static] = aggregate<@type[[TYPE_init_data]], zero_fill=false>(field0 = pointer_cast<ptr<const i32>, reason=assign>(array_decay<ptr<i32>, length=Some(4)>(field4(field0(%[[VALUE_nested]])))))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 16> [storage=static] = code_units<array<i8, 16>>([37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 32, 37, 100, 10, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_printf:[0-9]+]] @printf(%[[VALUE___format:[0-9]+]] __format: ptr<const i8> [restrict], ...) -> i32 [linkage=external] [c="int(const char *restrict, ...)"];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(4)>(field4(%[[VALUE_queue]])), const<i32>(2))), const<i32>(7));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(4)>(field4(field0(%[[VALUE_nested]]))), const<i32>(0))), const<i32>(9));
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<const i8>, ...) -> i32>(%[[VALUE_printf]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(16)>(%[[VALUE_str]])), from_bool<i32, reason=vararg>(eq<ptr<void>>(read<ptr<void>>(field3(%[[VALUE_queue]])), pointer_cast<ptr<void>, reason=usual_arith>(array_decay<ptr<i32>, length=Some(4)>(field4(%[[VALUE_queue]]))))), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(pointer_cast<ptr<i32>, reason=explicit>(read<ptr<void>>(field3(%[[VALUE_queue]]))), const<i32>(2)))), from_bool<i32, reason=vararg>(eq<ptr<void>>(read<ptr<void>>(field3(%[[VALUE_shifted]])), pointer_cast<ptr<void>, reason=usual_arith>(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(4)>(field4(%[[VALUE_shifted]])), const<i32>(1))))), read<i32>(deref(ptr_offset<ptr<const i32>, subtract=false, element=i32, overflow=ub>(read<ptr<const i32>>(field0(deref(read<ptr<@type[[TYPE_init_data]]>>(%[[VALUE_selected]])))), const<i32>(1)))), read<i32>(deref(read<ptr<const i32>>(field0(deref(read<ptr<@type[[TYPE_init_data]]>>(%[[VALUE_member]])))))));
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
