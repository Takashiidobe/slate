#line 1 "library_assert_ndebug.c"
#define NDEBUG
#include <assert.h>
#include <stddef.h>

#define CHECK(x) assert((x) > 0)
#define TWO(x, y) do { assert(x); assert(y); } while (0)
#define LIMIT 10
#define NEXT_ID __COUNTER__

typedef struct node { int count; struct node *next; } node;

int next(void);
int square(int n) __attribute__((const));
volatile int device;

#ifndef NDEBUG
static int debug_only;
#endif

void kept(int n, const node *list, double d) {
  int only = n * 2;
  assert(n);
  assert(n > 0 && "message {n}");
  assert(list != NULL && list->count < LIMIT);
  assert(d);
  assert(!"always fails");
  assert(0);
  assert((size_t)n < sizeof(node));
  assert(only);
  n ? assert(n > 1) : (void)0;
  assert(__builtin_expect(n > 0, 1));
  assert(list && next());
  assert(n ? next() : 1);
}

void missing_names(int n) {
  assert(debug_only == n);
  assert(undeclared(n));
  assert(__builtin_undeclared(n));
  assert(((node *)0)->missing);
  assert((unknown_type)n);
  assert(n +);
}

void effects(int n) {
  assert(n++);
  assert(n = 2);
  assert(next());
  assert(square(n));
  assert(device);
  assert(({ n; }));
}

void macros(int n, int m) {
  CHECK(n);
  CHECK(n + m);
  TWO(n, m > n);
}

int scoped(int n) {
  typedef int node;
  assert((node)n);
  assert(sizeof(struct fresh { int x; }) == 4);
  return n;
}

int before = NEXT_ID;
void counter(void) { assert(NEXT_ID); }
int after = NEXT_ID;

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-DEFINES MACROS
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-PREFIX-ARGS MACROS --show-macros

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
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_node:[0-9]+]] node = struct {
// DEFAULT-NEXT:         field0 count: i32;
// DEFAULT-NEXT:         field1 next: ptr<@type[[TYPE_node]]>;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_node_2:[0-9]+]] node = @type[[TYPE_node]];
// DEFAULT-NEXT:     type @type[[TYPE_node_3:[0-9]+]] node = i32;
// DEFAULT-NEXT:     global %[[VALUE_device:[0-9]+]] device: volatile i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_before:[0-9]+]] before: i32 [storage=static] = const<i32>(0) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_after:[0-9]+]] after: i32 [storage=static] = const<i32>(1) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_square:[0-9]+]] @square(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_expect:[0-9]+]] @__builtin_expect(%[[VALUE0:[0-9]+]] <unnamed>: i64, %[[VALUE1:[0-9]+]] <unnamed>: i64) -> i64 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_kept:[0-9]+]] @kept(%[[VALUE_n_2:[0-9]+]] n: i32, %[[VALUE_list:[0-9]+]] list: ptr<const @type[[TYPE_node]]> [c="const node *"], %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] [c="void(int, const node *, double)"] {
// DEFAULT-NEXT:         let %[[VALUE_only:[0-9]+]] only: i32 [storage=automatic] = mul<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(2));
// DEFAULT-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)));
// DEFAULT-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}");
// DEFAULT-NEXT:         debug_assert(logical_and<bool>(ne<ptr<const @type[[TYPE_node]]>>(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]]) [c="const node *"], null<ptr<const @type[[TYPE_node]]>> [c="const node *"]), lt<i32>(read<i32>(field0(deref(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]])))), const<i32>(10))));
// DEFAULT-NEXT:         debug_assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0)));
// DEFAULT-NEXT:         debug_assert(false, "always fails");
// DEFAULT-NEXT:         debug_assert(false, "assertion failed: 0");
// DEFAULT-NEXT:         debug_assert(lt<u64>(reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n_2]]))) [c="size_t"], reinterpret<u64>(size_of<u64, @type[[TYPE_node]]>(16) [c="__size_t"]) [c="size_t"]));
// DEFAULT-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_only]]), const<i32>(0)));
// DEFAULT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0))
// DEFAULT-NEXT:             debug_assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1)));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             const<i32>(0);
// DEFAULT-NEXT:         debug_assert(ne<i64>(call<i64>(%[[VALUE___builtin_expect]], from_bool<i64>(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0))), widen<i64>(const<i32>(1))), const<i64>(0)));
// DEFAULT-NEXT:         debug_assert(logical_and<bool>(ne<ptr<const @type[[TYPE_node]]>>(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]]) [c="const node *"], null<ptr<const @type[[TYPE_node]]>>), ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))));
// DEFAULT-NEXT:         debug_assert(ne<i32>(conditional<i32>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), call<i32>(%[[VALUE_next]]), const<i32>(1)), const<i32>(0)));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_missing_names:[0-9]+]] @missing_names(%[[VALUE_n_3:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_effects:[0-9]+]] @effects(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         debug_assert(ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)));
// DEFAULT-NEXT:         debug_assert(ne<i32>(call<i32>(%[[VALUE_square]], read<i32>(%[[VALUE_n_4]])), const<i32>(0)));
// DEFAULT-NEXT:         debug_assert(ne<i32>(read<i32, volatile>(%[[VALUE_device]]), const<i32>(0)));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32, %[[VALUE_m:[0-9]+]] m: i32) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// DEFAULT-NEXT:         debug_assert(gt<i32>(add<i32>(read<i32>(%[[VALUE_n_5]]), read<i32>(%[[VALUE_m]])), const<i32>(0)));
// DEFAULT-NEXT:         do %[[VALUE2:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 debug_assert(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// DEFAULT-NEXT:                 debug_assert(gt<i32>(read<i32>(%[[VALUE_m]]), read<i32>(%[[VALUE_n_5]])));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_scoped:[0-9]+]] @scoped(%[[VALUE_n_6:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         debug_assert(ne<i32>(reinterpret<i32>(read<i32>(%[[VALUE_n_6]])) [c="node"], const<i32>(0)));
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_n_6]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_counter:[0-9]+]] @counter() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN MACROS
// MACROS: module {
// MACROS-NEXT:     target "x86_64-unknown-linux-gnu" {
// MACROS-NEXT:         endian = little;
// MACROS-NEXT:         pointer [size=8, align=8];
// MACROS-NEXT:         stack_alignment = 16;
// MACROS-NEXT:         long_double = f80;
// MACROS-NEXT:         storage bool [size=1, align=1];
// MACROS-NEXT:         storage i8, u8 [size=1, align=1];
// MACROS-NEXT:         storage i16, u16 [size=2, align=2];
// MACROS-NEXT:         storage i32, u32 [size=4, align=4];
// MACROS-NEXT:         storage i64, u64 [size=8, align=8];
// MACROS-NEXT:         storage i128, u128 [size=16, align=16];
// MACROS-NEXT:         storage bf16 [size=2, align=2];
// MACROS-NEXT:         storage f16 [size=2, align=2];
// MACROS-NEXT:         storage f32 [size=4, align=4];
// MACROS-NEXT:         storage f64 [size=8, align=8];
// MACROS-NEXT:         storage f80 [size=16, align=16];
// MACROS-NEXT:         storage f128 [size=16, align=16];
// MACROS-NEXT:         storage d32 [size=4, align=4];
// MACROS-NEXT:         storage d64 [size=8, align=8];
// MACROS-NEXT:         storage d128 [size=16, align=16];
// MACROS-NEXT:     }
// MACROS-NEXT:     atomic_layout = promote;
// MACROS-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// MACROS-NEXT:     type @type[[TYPE_node:[0-9]+]] node = struct {
// MACROS-NEXT:         field0 count: i32;
// MACROS-NEXT:         field1 next: ptr<@type[[TYPE_node]]>;
// MACROS-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// MACROS-NEXT:     type @type[[TYPE_node_2:[0-9]+]] node = @type[[TYPE_node]];
// MACROS-NEXT:     type @type[[TYPE_node_3:[0-9]+]] node = i32;
// MACROS-NEXT:     global %[[VALUE_device:[0-9]+]] device: volatile i32 [storage=static] [linkage=external];
// MACROS-NEXT:     global %[[VALUE_before:[0-9]+]] before: i32 [storage=static] = const<i32>(0) [macro=NEXT_ID#33 body] [linkage=external];
// MACROS-NEXT:     global %[[VALUE_after:[0-9]+]] after: i32 [storage=static] = const<i32>(1) [macro=NEXT_ID#35 body] [linkage=external];
// MACROS-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// MACROS-NEXT:     fn %[[VALUE_square:[0-9]+]] @square(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [memory=none];
// MACROS-NEXT:     fn %[[VALUE___builtin_expect:[0-9]+]] @__builtin_expect(%[[VALUE0:[0-9]+]] <unnamed>: i64, %[[VALUE1:[0-9]+]] <unnamed>: i64) -> i64 [linkage=external] [memory=none];
// MACROS-NEXT:     fn %[[VALUE_kept:[0-9]+]] @kept(%[[VALUE_n_2:[0-9]+]] n: i32, %[[VALUE_list:[0-9]+]] list: ptr<const @type[[TYPE_node]]> [c="const node *"], %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] [c="void(int, const node *, double)"] {
// MACROS-NEXT:         let %[[VALUE_only:[0-9]+]] only: i32 [storage=automatic] = mul<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(2));
// MACROS-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0))) [macro=assert#0 body];
// MACROS-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}") [macro=assert#1 body];
// MACROS-NEXT:         debug_assert(logical_and<bool>(ne<ptr<const @type[[TYPE_node]]>>(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]]) [c="const node *"], null<ptr<const @type[[TYPE_node]]>> [c="const node *"]), lt<i32>(read<i32>(field0(deref(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]])))), const<i32>(10)))) [macro=assert#2 body];
// MACROS-NEXT:         debug_assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0))) [macro=assert#3 body];
// MACROS-NEXT:         debug_assert(false, "always fails") [macro=assert#4 body];
// MACROS-NEXT:         debug_assert(false, "assertion failed: 0") [macro=assert#5 body];
// MACROS-NEXT:         debug_assert(lt<u64>(reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n_2]]))) [c="size_t"], reinterpret<u64>(size_of<u64, @type[[TYPE_node]]>(16) [c="__size_t"]) [c="size_t"])) [macro=assert#6 body];
// MACROS-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_only]]), const<i32>(0))) [macro=assert#7 body];
// MACROS-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0))
// MACROS-NEXT:             debug_assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1))) [macro=assert#8 body];
// MACROS-NEXT:         else
// MACROS-NEXT:             const<i32>(0);
// MACROS-NEXT:         debug_assert(ne<i64>(call<i64>(%[[VALUE___builtin_expect]], from_bool<i64>(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0))), widen<i64>(const<i32>(1))), const<i64>(0))) [macro=assert#9 body];
// MACROS-NEXT:         debug_assert(logical_and<bool>(ne<ptr<const @type[[TYPE_node]]>>(read<ptr<const @type[[TYPE_node]]>>(%[[VALUE_list]]) [c="const node *"], null<ptr<const @type[[TYPE_node]]>>), ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)))) [macro=assert#10 body];
// MACROS-NEXT:         debug_assert(ne<i32>(conditional<i32>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), call<i32>(%[[VALUE_next]]), const<i32>(1)), const<i32>(0))) [macro=assert#11 body];
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_missing_names:[0-9]+]] @missing_names(%[[VALUE_n_3:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_effects:[0-9]+]] @effects(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         debug_assert(ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))) [macro=assert#20 body];
// MACROS-NEXT:         debug_assert(ne<i32>(call<i32>(%[[VALUE_square]], read<i32>(%[[VALUE_n_4]])), const<i32>(0))) [macro=assert#21 body];
// MACROS-NEXT:         debug_assert(ne<i32>(read<i32, volatile>(%[[VALUE_device]]), const<i32>(0))) [macro=assert#22 body];
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32, %[[VALUE_m:[0-9]+]] m: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         macro_body #[[#NODE0:]] {
// MACROS-NEXT:             debug_assert(gt<i32>(read<i32>(%[[VALUE_n_5]] [macro_arg="#[[#NODE0]].0"]) [macro=CHECK#24 arg0], const<i32>(0) [macro=CHECK#24 body]) [macro=CHECK#24 body]) [macro=assert#25 body] [macro=CHECK#24 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE1:]] {
// MACROS-NEXT:             debug_assert(gt<i32>(add<i32>(read<i32>(%[[VALUE_n_5]]) [macro=CHECK#26 arg0], read<i32>(%[[VALUE_m]]) [macro=CHECK#26 arg0]) [macro_arg="#[[#NODE1]].0"] [macro=CHECK#26 arg0], const<i32>(0) [macro=CHECK#26 body]) [macro=CHECK#26 body]) [macro=assert#27 body] [macro=CHECK#26 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE2:]] {
// MACROS-NEXT:             do %[[VALUE2:[0-9]+]]
// MACROS-NEXT:                 { [macro=TWO#28 body]
// MACROS-NEXT:                     debug_assert(ne<i32>(read<i32>(%[[VALUE_n_5]] [macro_arg="#[[#NODE2]].0"]) [macro=TWO#28 arg0], const<i32>(0) [macro=TWO#28 arg0]) [macro=TWO#28 arg0]) [macro=assert#29 body] [macro=TWO#28 body];
// MACROS-NEXT:                     debug_assert(gt<i32>(read<i32>(%[[VALUE_m]]) [macro=TWO#28 arg1], read<i32>(%[[VALUE_n_5]]) [macro=TWO#28 arg1]) [macro_arg="#[[#NODE2]].1"] [macro=TWO#28 arg1]) [macro=assert#30 body] [macro=TWO#28 body];
// MACROS-NEXT:                 }
// MACROS-NEXT:             while ne<i32>(const<i32>(0) [macro=TWO#28 body], const<i32>(0) [macro=TWO#28 body]) [macro=TWO#28 body];
// MACROS-NEXT:         }
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_scoped:[0-9]+]] @scoped(%[[VALUE_n_6:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// MACROS-NEXT:         debug_assert(ne<i32>(reinterpret<i32>(read<i32>(%[[VALUE_n_6]])) [c="node"], const<i32>(0))) [macro=assert#31 body];
// MACROS-NEXT:         return read<i32>(%[[VALUE_n_6]]);
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_counter:[0-9]+]] @counter() -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:     }
// MACROS-NEXT:     macro_definition #[[#NODE3:]] assert(expr) [defined=8:76] = "( __ASSERT_VOID_CAST ( 0 ) )";
// MACROS-NEXT:     macro_definition #[[#NODE4:]] CHECK(x) [defined=7:5] = "assert ( ( x ) > 0 )";
// MACROS-NEXT:     macro_definition #[[#NODE5:]] TWO(x, y) [defined=7:6] = "do { assert ( x ) ; assert ( y ) ; } while ( 0 )";
// MACROS-NEXT:     macro_definition #[[#NODE6:]] NEXT_ID [defined=7:8] = "__COUNTER__";
// MACROS-NEXT:     macro_expansion #[[#NODE3]] assert [definition=#[[#NODE3]]] [site=7:482+9] [arguments=489+1] [asserts="n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE4]] assert [definition=#[[#NODE3]]] [site=7:495+30] [arguments=502+22] [asserts="n > 0 && \\\"message {n}\\\""] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE5]] assert [definition=#[[#NODE3]]] [site=7:529+43] [arguments=536+35] [asserts="list != NULL && list->count < LIMIT"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE6]] assert [definition=#[[#NODE3]]] [site=7:576+9] [arguments=583+1] [asserts="d"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE7:]] assert [definition=#[[#NODE3]]] [site=7:589+23] [arguments=596+15] [asserts="!\\\"always fails\\\""] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE8:]] assert [definition=#[[#NODE3]]] [site=7:616+9] [arguments=623+1] [asserts="0"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE9:]] assert [definition=#[[#NODE3]]] [site=7:629+32] [arguments=636+24] [asserts="(size_t)n < sizeof(node)"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE10:]] assert [definition=#[[#NODE3]]] [site=7:665+12] [arguments=672+4] [asserts="only"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE11:]] assert [definition=#[[#NODE3]]] [site=7:685+13] [arguments=692+5] [asserts="n > 1"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE12:]] assert [definition=#[[#NODE3]]] [site=7:712+34] [arguments=719+26] [asserts="__builtin_expect(n > 0, 1)"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE13:]] assert [definition=#[[#NODE3]]] [site=7:750+22] [arguments=757+14] [asserts="list && next()"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE14:]] assert [definition=#[[#NODE3]]] [site=7:776+22] [arguments=783+14] [asserts="n ? next() : 1"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE15:]] assert [definition=#[[#NODE3]]] [site=7:833+23] [arguments=840+15] [asserts="debug_only == n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE16:]] assert [definition=#[[#NODE3]]] [site=7:860+21] [arguments=867+13] [asserts="undeclared(n)"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE17:]] assert [definition=#[[#NODE3]]] [site=7:885+31] [arguments=892+23] [asserts="__builtin_undeclared(n)"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE18:]] assert [definition=#[[#NODE3]]] [site=7:920+28] [arguments=927+20] [asserts="((node *)0)->missing"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE19:]] assert [definition=#[[#NODE3]]] [site=7:952+23] [arguments=959+15] [asserts="(unknown_type)n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE20:]] assert [definition=#[[#NODE3]]] [site=7:979+11] [arguments=986+3] [asserts="n +"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE21:]] assert [definition=#[[#NODE3]]] [site=7:1019+11] [arguments=1026+3] [asserts="n++"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE22:]] assert [definition=#[[#NODE3]]] [site=7:1034+13] [arguments=1041+5] [asserts="n = 2"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE23:]] assert [definition=#[[#NODE3]]] [site=7:1051+14] [arguments=1058+6] [asserts="next()"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE24:]] assert [definition=#[[#NODE3]]] [site=7:1069+17] [arguments=1076+9] [asserts="square(n)"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE25:]] assert [definition=#[[#NODE3]]] [site=7:1090+14] [arguments=1097+6] [asserts="device"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE26:]] assert [definition=#[[#NODE3]]] [site=7:1108+16] [arguments=1115+8] [asserts="({ n; })"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE0]] CHECK [definition=#[[#NODE4]]] [site=7:1159+8] [arguments=1165+1] [covers=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE27:]] assert [definition=#[[#NODE3]]] [parent=#[[#NODE0]]] [asserts="(n) > 0"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE1]] CHECK [definition=#[[#NODE4]]] [site=7:1171+12] [arguments=1177+5] [covers=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE28:]] assert [definition=#[[#NODE3]]] [parent=#[[#NODE1]]] [asserts="(n + m) > 0"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE2]] TWO [definition=#[[#NODE5]]] [site=7:1187+13] [arguments=1191+1, 1194+5] [covers=statements] [arg0=expr] [arg1=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE29:]] assert [definition=#[[#NODE3]]] [parent=#[[#NODE2]]] [asserts="n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE30:]] assert [definition=#[[#NODE3]]] [parent=#[[#NODE2]]] [asserts="m > n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE31:]] assert [definition=#[[#NODE3]]] [site=7:1247+15] [arguments=1254+7] [asserts="(node)n"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE32:]] assert [definition=#[[#NODE3]]] [site=7:1266+44] [arguments=1273+36] [asserts="sizeof(struct fresh { int x; }) == 4"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE33:]] NEXT_ID [definition=#[[#NODE6]]] [site=7:1340+7] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE34:]] assert [definition=#[[#NODE3]]] [site=7:1370+15] [arguments=1377+7] [asserts="NEXT_ID"] [covers=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE35:]] NEXT_ID [definition=#[[#NODE6]]] [site=7:1401+7] [covers=expr];
// MACROS-NEXT: }
// SLATE-FILECHECK-END MACROS
