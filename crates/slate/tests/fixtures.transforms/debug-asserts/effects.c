#define NDEBUG
#include <assert.h>

#define CHECK(x) assert((x) > 0)

struct pair {
    int values[2];
};

extern int outside(int n);
extern int measured(const int *p) __attribute__((pure));
extern int (*hook)(int);
extern volatile int device;
static int calls;

static int counts(void) { return ++calls; }
static int counts_indirectly(void) { return counts() + 1; }
static int writes_argument(int *p) { return *p = 1; }
static int reads_device(void) { return device; }
static int calls_hook(int n) { return hook(n); }
static int calls_outside(int n) { return outside(n); }
static int remembers(int n) {
    static int last;
    last = n;
    return last;
}
__attribute__((weak)) int replaceable(int n) { return n; }

static int first(const int *p) { return *p; }
static int writes_locals(const int *p, int n) {
    struct pair pair = {{0, 0}};
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += p[i];
        pair.values[i & 1] = total;
    }
    return pair.values[0] + measured(p);
}
static int odd(unsigned n);
static int even(unsigned n) { return n == 0 || odd(n - 1); }
static int odd(unsigned n) { return n != 0 && even(n - 1); }

void kept(const int *p, int n) {
    assert(first(p));
    assert(p && first(p));
    assert(n ? first(p) : 1);
    assert(writes_locals(p, n));
    assert(measured(p));
    assert(even(n));
    assert(__builtin_expect(n > 0, 1));
    CHECK(first(p));
}

void dropped(int *p, int n) {
    assert(counts());
    assert(n && counts());
    assert(counts_indirectly());
    assert(writes_argument(p));
    assert(device);
    assert(reads_device());
    assert(hook(n));
    assert(calls_hook(n));
    assert(outside(n));
    assert(calls_outside(n));
    assert(remembers(n));
    assert(replaceable(n));
    CHECK(counts());
    if (n)
        assert(counts());
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @counts() -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V1:[0-9]+]]);
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(%[[V1]], read<i32>(%[[V2]]));
// CHECK-NEXT:     return read<i32>(%[[V2]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @counts_indirectly() -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return add<i32, overflow=ub>(call<i32, signature=fn() -> i32>(%[[V0:[0-9]+]]), const<i32>(1));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @writes_argument(%{{[0-9]+}} p: ptr<i32>) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V_P:[0-9]+]])), const<i32>(1));
// CHECK-NEXT:     return const<i32>(1);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @reads_device() -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return read<i32, volatile>(%[[V0:[0-9]+]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @calls_hook(%{{[0-9]+}} n: i32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return call<i32, signature=fn(i32) -> i32>(read<ptr<fn(i32) -> i32>>(%[[V0:[0-9]+]]), read<i32>(%[[V_N:[0-9]+]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @calls_outside(%{{[0-9]+}} n: i32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return call<i32, signature=fn(i32) -> i32>(%[[V0:[0-9]+]], read<i32>(%[[V_N:[0-9]+]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @remembers(%{{[0-9]+}} n: i32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     write<i32>(%[[V0:[0-9]+]], read<i32>(%[[V_N:[0-9]+]]));
// CHECK-NEXT:     return read<i32>(%[[V0]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @replaceable(%{{[0-9]+}} n: i32) -> i32 [linkage=external] [weak] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return read<i32>(%[[V_N:[0-9]+]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @first(%{{[0-9]+}} p: ptr<const i32>) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return read<i32>(deref(read<ptr<const i32>>(%[[V_P:[0-9]+]])));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @writes_locals(%{{[0-9]+}} p: ptr<const i32>, %{{[0-9]+}} n: i32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_PAIR:[0-9]+]] pair: @type[[T0:[0-9]+]] [storage=automatic] = aggregate<@type[[T0]], zero_fill=false>(field0 = aggregate<array<i32, 2>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(0)));
// CHECK-NEXT:     let %[[V_TOTAL:[0-9]+]] total: i32 [storage=automatic] = const<i32>(0);
// CHECK-NEXT:     for %[[V1:[0-9]+]]
// CHECK-NEXT:         init:
// CHECK-NEXT:             let %[[V_I:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// CHECK-NEXT:         condition: lt<i32>(read<i32>(%[[V_I]]), read<i32>(%[[V_N:[0-9]+]]))
// CHECK-NEXT:         increment: {
// CHECK-NEXT:             update<i32, result=new>(%[[V_I]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// CHECK-NEXT:             yield void;
// CHECK-NEXT:         }
// CHECK-NEXT:         body:
// CHECK-NEXT:             {
// CHECK-NEXT:                 update<i32, result=new>(%[[V_TOTAL]], add<i32, overflow=ub>(old<i32>, read<i32>(deref(ptr_offset<ptr<const i32>, subtract=false, element=i32, overflow=ub>(read<ptr<const i32>>(%[[V_P:[0-9]+]]), read<i32>(%[[V_I]]))))));
// CHECK-NEXT:                 write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field0(%[[V_PAIR]])), and<i32>(read<i32>(%[[V_I]]), const<i32>(1)))), read<i32>(%[[V_TOTAL]]));
// CHECK-NEXT:             }
// CHECK-NEXT:     return add<i32, overflow=ub>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field0(%[[V_PAIR]])), const<i32>(0)))), call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V2:[0-9]+]], read<ptr<const i32>>(%[[V_P]])));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @odd(%{{[0-9]+}} n: u32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: bool [synthetic];
// CHECK-NEXT:     if ne<u32>(read<u32>(%[[V_N:[0-9]+]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(0)))
// CHECK-NEXT:         write<bool>(%[[V0]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[V1:[0-9]+]], sub<u32, overflow=wrap>(read<u32>(%[[V_N]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(1)))), const<i32>(0)));
// CHECK-NEXT:     else
// CHECK-NEXT:         write<bool>(%[[V0]], const<bool>(false));
// CHECK-NEXT:     return from_bool<i32, reason=return>(read<bool>(%[[V0]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @even(%{{[0-9]+}} n: u32) -> i32 [linkage=internal] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: bool [synthetic];
// CHECK-NEXT:     if eq<u32>(read<u32>(%[[V_N:[0-9]+]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(0)))
// CHECK-NEXT:         write<bool>(%[[V0]], const<bool>(true));
// CHECK-NEXT:     else
// CHECK-NEXT:         write<bool>(%[[V0]], ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[V1:[0-9]+]], sub<u32, overflow=wrap>(read<u32>(%[[V_N]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(1)))), const<i32>(0)));
// CHECK-NEXT:     return from_bool<i32, reason=return>(read<bool>(%[[V0]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @kept(%{{[0-9]+}} p: ptr<const i32>, %{{[0-9]+}} n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     debug_assert(ne<i32>(call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V0:[0-9]+]], read<ptr<const i32>>(%[[V_P:[0-9]+]])), const<i32>(0)));
// CHECK-NEXT:     debug_assert(logical_and<bool>(ne<ptr<const i32>>(read<ptr<const i32>>(%[[V_P]]), null<ptr<const i32>>), ne<i32>(call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V0]], read<ptr<const i32>>(%[[V_P]])), const<i32>(0))));
// CHECK-NEXT:     debug_assert(ne<i32>(conditional<i32>(ne<i32>(read<i32>(%[[V_N:[0-9]+]]), const<i32>(0)), call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V0]], read<ptr<const i32>>(%[[V_P]])), const<i32>(1)), const<i32>(0)));
// CHECK-NEXT:     debug_assert(ne<i32>(call<i32, signature=fn(ptr<const i32>, i32) -> i32>(%[[V1:[0-9]+]], read<ptr<const i32>>(%[[V_P]]), read<i32>(%[[V_N]])), const<i32>(0)));
// CHECK-NEXT:     debug_assert(ne<i32>(call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V2:[0-9]+]], read<ptr<const i32>>(%[[V_P]])), const<i32>(0)));
// CHECK-NEXT:     debug_assert(ne<i32>(call<i32, signature=fn(u32) -> i32>(%[[V3:[0-9]+]], reinterpret<u32, reason=arg, fits=unknown>(read<i32>(%[[V_N]]))), const<i32>(0)));
// CHECK-NEXT:     debug_assert(ne<i64>(call<i64, signature=fn(i64, i64) -> i64>(%[[V4:[0-9]+]], from_bool<i64, reason=arg>(gt<i32>(read<i32>(%[[V_N]]), const<i32>(0))), widen<i64, reason=arg>(const<i32>(1))), const<i64>(0)));
// CHECK-NEXT:     macro_body #7 {
// CHECK-NEXT:         debug_assert(gt<i32>(call<i32, signature=fn(ptr<const i32>) -> i32>(%[[V0]], read<ptr<const i32>>(%[[V_P]])), const<i32>(0)));
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @dropped(%{{[0-9]+}} p: ptr<i32>, %{{[0-9]+}} n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     if ne<i32>(read<i32>(%[[V_N:[0-9]+]]), const<i32>(0))
// CHECK: {{^}}}
// SLATE-FILECHECK-END
