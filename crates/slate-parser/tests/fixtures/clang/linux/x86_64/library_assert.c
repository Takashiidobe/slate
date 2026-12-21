#line 1 "library_assert.c"
#include <assert.h>

#define CHECK(x) assert((x) > 0)
#define FORWARD(x) assert(x)
#define WITH_MESSAGE(x, message) assert((x) && message)

int next(void);

void conditions(int n, const char *text, double d) {
  assert(n);
  assert(text);
  assert(d);
  assert(n++ > 0);
  assert(next() && next());
  assert(sizeof(int[n++]) > 4);
}

void messages(int n) {
  assert(n && "message {n}");
  assert("first" && n);
  assert(n && L"wide");
  assert((n > 1) && ("parenthesized " "pieces"));
}

int never_returns(int n) {
  if (n)
    assert(!"not a kind");
  if (n > 1)
    assert(0 && "unknown kind");
  assert(0);
}

void operands(int n) {
  n ? assert(n > 1) : (void)0;
  (void)(assert(n), n);
  for (; n; assert(n))
    n--;
}

void macros(int n) {
  CHECK(n);
  FORWARD(n > 1);
  FORWARD(n && "forwarded");
  FORWARD(0);
  WITH_MESSAGE(n, "argument");
}

#undef assert
#define assert(x) ((x) ? (void)0 : (void)next())

void project(int n) { assert(n); }

// SLATE-FILECHECK-DEFINES GNU
// SLATE-FILECHECK-DEFINES MACROS
// SLATE-FILECHECK-DEFINES STRICT
// SLATE-FILECHECK-DEFINES C23
// SLATE-FILECHECK-DEFINES NDEBUG -DNDEBUG
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-PREFIX-ARGS MACROS --show-macros
// SLATE-FILECHECK-STD STRICT c11
// SLATE-FILECHECK-STD C23 c23

// SLATE-FILECHECK-BEGIN GNU
// GNU: module {
// GNU-NEXT:     target "x86_64-unknown-linux-gnu" {
// GNU-NEXT:         endian = little;
// GNU-NEXT:         pointer [size=8, align=8];
// GNU-NEXT:         stack_alignment = 16;
// GNU-NEXT:         long_double = f80;
// GNU-NEXT:         storage bool [size=1, align=1];
// GNU-NEXT:         storage i8, u8 [size=1, align=1];
// GNU-NEXT:         storage i16, u16 [size=2, align=2];
// GNU-NEXT:         storage i32, u32 [size=4, align=4];
// GNU-NEXT:         storage i64, u64 [size=8, align=8];
// GNU-NEXT:         storage i128, u128 [size=16, align=16];
// GNU-NEXT:         storage bf16 [size=2, align=2];
// GNU-NEXT:         storage f16 [size=2, align=2];
// GNU-NEXT:         storage f32 [size=4, align=4];
// GNU-NEXT:         storage f64 [size=8, align=8];
// GNU-NEXT:         storage f80 [size=16, align=16];
// GNU-NEXT:         storage f128 [size=16, align=16];
// GNU-NEXT:         storage d32 [size=4, align=4];
// GNU-NEXT:         storage d64 [size=8, align=8];
// GNU-NEXT:         storage d128 [size=16, align=16];
// GNU-NEXT:     }
// GNU-NEXT:     atomic_layout = promote;
// GNU-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i32, 5> [storage=static] = code_units<array<i32, 5>>([119, 105, 100, 101, 0]) [linkage=internal];
// GNU-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 10> [storage=static] = code_units<array<i8, 10>>([102, 111, 114, 119, 97, 114, 100, 101, 100, 0]) [linkage=internal];
// GNU-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 9> [storage=static] = code_units<array<i8, 9>>([97, 114, 103, 117, 109, 101, 110, 116, 0]) [linkage=internal];
// GNU-NEXT:     fn %[[VALUE___assert_fail:[0-9]+]] @__assert_fail(%[[VALUE___assertion:[0-9]+]] __assertion: ptr<const i8>, %[[VALUE___file:[0-9]+]] __file: ptr<const i8>, %[[VALUE___line:[0-9]+]] __line: u32, %[[VALUE___function:[0-9]+]] __function: ptr<const i8>) -> void [linkage=external] [noreturn] [cold];
// GNU-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// GNU-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_text:[0-9]+]] text: ptr<const i8>, %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] {
// GNU-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// GNU-NEXT:         assert(ne<ptr<const i8>>(read<ptr<const i8>>(%[[VALUE_text]]), null<ptr<const i8>>));
// GNU-NEXT:         assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0)));
// GNU-NEXT:         let %[[VALUE0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// GNU-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE0]]), const<i32>(1));
// GNU-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE1]]));
// GNU-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE0]]), const<i32>(0)));
// GNU-NEXT:         let %[[VALUE2:[0-9]+]]: bool [synthetic];
// GNU-NEXT:         if ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))
// GNU-NEXT:             write<bool>(%[[VALUE2]], ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)));
// GNU-NEXT:         else
// GNU-NEXT:             write<bool>(%[[VALUE2]], const<bool>(false));
// GNU-NEXT:         assert(read<bool>(%[[VALUE2]]));
// GNU-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// GNU-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE3]]), const<i32>(1));
// GNU-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE4]]));
// GNU-NEXT:         let %[[VALUE5:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE3]]))) [c="__size_t"];
// GNU-NEXT:         assert(gt<u64>(mul<u64>(read<u64>(%[[VALUE5]]) [c="__size_t"], const<u64>(4) [c="__size_t"]), reinterpret<u64>(widen<i64>(const<i32>(4))) [c="__size_t"]));
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_messages:[0-9]+]] @messages(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// GNU-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}");
// GNU-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "first");
// GNU-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), ne<ptr<i32>>(array_decay<ptr<i32>, length=Some(5)>(%[[VALUE_str]]), null<ptr<i32>>)));
// GNU-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1)), "parenthesized pieces");
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_never_returns:[0-9]+]] @never_returns(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// GNU-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(0))
// GNU-NEXT:             assert(false, "not a kind");
// GNU-NEXT:         if gt<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(1))
// GNU-NEXT:             assert(false, "unknown kind");
// GNU-NEXT:         assert(false, "assertion failed: 0");
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_operands:[0-9]+]] @operands(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// GNU-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// GNU-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(1)));
// GNU-NEXT:         else
// GNU-NEXT:             const<i32>(0);
// GNU-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// GNU-NEXT:         for %[[VALUE6:[0-9]+]]
// GNU-NEXT:             init:
// GNU-NEXT:             condition: ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// GNU-NEXT:             increment: {
// GNU-NEXT:                 assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// GNU-NEXT:                 yield void;
// GNU-NEXT:             }
// GNU-NEXT:             body:
// GNU-NEXT:                 update<i32, result=new>(%[[VALUE_n_4]], sub<i32>(old<i32>, const<i32>(1)));
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// GNU-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// GNU-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(1)));
// GNU-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(10)>(%[[VALUE_str_2]]), null<ptr<i8>>)));
// GNU-NEXT:         assert(ne<i32>(const<i32>(0), const<i32>(0)));
// GNU-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(9)>(%[[VALUE_str_3]]), null<ptr<i8>>)));
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_project:[0-9]+]] @project(%[[VALUE_n_6:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// GNU-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_6]]), const<i32>(0))
// GNU-NEXT:             const<i32>(0);
// GNU-NEXT:         else
// GNU-NEXT:             call<i32>(%[[VALUE_next]]);
// GNU-NEXT:     }
// GNU-NEXT: }
// SLATE-FILECHECK-END GNU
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
// MACROS-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i32, 5> [storage=static] = code_units<array<i32, 5>>([119, 105, 100, 101, 0]) [macro=assert#8 arg0] [linkage=internal];
// MACROS-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 10> [storage=static] = code_units<array<i8, 10>>([102, 111, 114, 119, 97, 114, 100, 101, 100, 0]) [macro=assert#21 arg0] [macro=FORWARD#20 arg0] [linkage=internal];
// MACROS-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 9> [storage=static] = code_units<array<i8, 9>>([97, 114, 103, 117, 109, 101, 110, 116, 0]) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg1] [linkage=internal];
// MACROS-NEXT:     fn %[[VALUE___assert_fail:[0-9]+]] @__assert_fail(%[[VALUE___assertion:[0-9]+]] __assertion: ptr<const i8>, %[[VALUE___file:[0-9]+]] __file: ptr<const i8>, %[[VALUE___line:[0-9]+]] __line: u32, %[[VALUE___function:[0-9]+]] __function: ptr<const i8>) -> void [linkage=external] [noreturn] [cold];
// MACROS-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// MACROS-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_text:[0-9]+]] text: ptr<const i8>, %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n]]) [macro=assert#0 arg0], const<i32>(0) [macro=assert#0 arg0]) [macro=assert#0 arg0]) [macro=assert#0 body];
// MACROS-NEXT:         assert(ne<ptr<const i8>>(read<ptr<const i8>>(%[[VALUE_text]]) [macro=assert#1 arg0], null<ptr<const i8>> [macro=assert#1 arg0]) [macro=assert#1 arg0]) [macro=assert#1 body];
// MACROS-NEXT:         assert(ne<f64>(read<f64>(%[[VALUE_d]]) [macro=assert#2 arg0], const<f64>(0.0) [macro=assert#2 arg0]) [macro=assert#2 arg0]) [macro=assert#2 body];
// MACROS-NEXT:         let %[[VALUE0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]) [macro=assert#3 arg0] [macro=assert#3 arg0];
// MACROS-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE0]]) [macro=assert#3 arg0], const<i32>(1) [macro=assert#3 arg0]) [macro=assert#3 arg0] [macro=assert#3 arg0];
// MACROS-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE1]]) [macro=assert#3 arg0]) [macro=assert#3 arg0];
// MACROS-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE0]]) [macro=assert#3 arg0], const<i32>(0) [macro=assert#3 arg0]) [macro=assert#3 arg0]) [macro=assert#3 body];
// MACROS-NEXT:         let %[[VALUE2:[0-9]+]]: bool [synthetic] [macro=assert#4 arg0];
// MACROS-NEXT:         if ne<i32>(call<i32>(%[[VALUE_next]]) [macro=assert#4 arg0], const<i32>(0) [macro=assert#4 arg0]) [macro=assert#4 arg0] [macro=assert#4 arg0]
// MACROS-NEXT:             write<bool>(%[[VALUE2]], ne<i32>(call<i32>(%[[VALUE_next]]) [macro=assert#4 arg0], const<i32>(0) [macro=assert#4 arg0]) [macro=assert#4 arg0]) [macro=assert#4 arg0];
// MACROS-NEXT:         else
// MACROS-NEXT:             write<bool>(%[[VALUE2]], const<bool>(false) [macro=assert#4 arg0]) [macro=assert#4 arg0];
// MACROS-NEXT:         assert(read<bool>(%[[VALUE2]]) [macro=assert#4 arg0]) [macro=assert#4 body];
// MACROS-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]) [macro=assert#5 arg0] [macro=assert#5 arg0];
// MACROS-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE3]]) [macro=assert#5 arg0], const<i32>(1) [macro=assert#5 arg0]) [macro=assert#5 arg0] [macro=assert#5 arg0];
// MACROS-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE4]]) [macro=assert#5 arg0]) [macro=assert#5 arg0];
// MACROS-NEXT:         let %[[VALUE5:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE3]]) [macro=assert#5 arg0]) [macro=assert#5 arg0]) [c="__size_t"] [macro=assert#5 arg0] [macro=assert#5 arg0];
// MACROS-NEXT:         assert(gt<u64>(mul<u64>(read<u64>(%[[VALUE5]]) [c="__size_t"] [macro=assert#5 arg0], const<u64>(4) [c="__size_t"] [macro=assert#5 arg0]) [macro=assert#5 arg0], reinterpret<u64>(widen<i64>(const<i32>(4) [macro=assert#5 arg0]) [macro=assert#5 arg0]) [c="__size_t"] [macro=assert#5 arg0]) [macro=assert#5 arg0]) [macro=assert#5 body];
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_messages:[0-9]+]] @messages(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]) [macro=assert#6 arg0], const<i32>(0) [macro=assert#6 arg0]) [macro=assert#6 arg0], "message {n}") [macro=assert#6 body];
// MACROS-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]) [macro=assert#7 arg0], const<i32>(0) [macro=assert#7 arg0]) [macro=assert#7 arg0], "first") [macro=assert#7 body];
// MACROS-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_2]]) [macro=assert#8 arg0], const<i32>(0) [macro=assert#8 arg0]) [macro=assert#8 arg0], ne<ptr<i32>>(array_decay<ptr<i32>, length=Some(5)>(%[[VALUE_str]]) [macro=assert#8 arg0], null<ptr<i32>> [macro=assert#8 arg0]) [macro=assert#8 arg0]) [macro=assert#8 arg0]) [macro=assert#8 body];
// MACROS-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_2]]) [macro=assert#9 arg0], const<i32>(1) [macro=assert#9 arg0]) [macro=assert#9 arg0], "parenthesized pieces") [macro=assert#9 body];
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_never_returns:[0-9]+]] @never_returns(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// MACROS-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(0))
// MACROS-NEXT:             assert(false, "not a kind") [macro=assert#10 body];
// MACROS-NEXT:         if gt<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(1))
// MACROS-NEXT:             assert(false, "unknown kind") [macro=assert#11 body];
// MACROS-NEXT:         assert(false, "assertion failed: 0") [macro=assert#12 body];
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_operands:[0-9]+]] @operands(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// MACROS-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_4]]) [macro=assert#13 arg0], const<i32>(1) [macro=assert#13 arg0]) [macro=assert#13 arg0]) [macro=assert#13 body];
// MACROS-NEXT:         else
// MACROS-NEXT:             const<i32>(0);
// MACROS-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_4]]) [macro=assert#14 arg0], const<i32>(0) [macro=assert#14 arg0]) [macro=assert#14 arg0]) [macro=assert#14 body];
// MACROS-NEXT:         for %[[VALUE6:[0-9]+]]
// MACROS-NEXT:             init:
// MACROS-NEXT:             condition: ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// MACROS-NEXT:             increment: {
// MACROS-NEXT:                 assert(ne<i32>(read<i32>(%[[VALUE_n_4]]) [macro=assert#15 arg0], const<i32>(0) [macro=assert#15 arg0]) [macro=assert#15 arg0]) [macro=assert#15 body];
// MACROS-NEXT:                 yield void [macro=assert#15 body];
// MACROS-NEXT:             }
// MACROS-NEXT:             body:
// MACROS-NEXT:                 update<i32, result=new>(%[[VALUE_n_4]], sub<i32>(old<i32>, const<i32>(1)));
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         macro_body #[[#NODE0:]] {
// MACROS-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_5]] [macro_arg="#[[#NODE0]].0"]) [macro=assert#17 arg0] [macro=CHECK#16 arg0], const<i32>(0) [macro=assert#17 arg0] [macro=CHECK#16 body]) [macro=assert#17 arg0] [macro=CHECK#16 body]) [macro=assert#17 body] [macro=CHECK#16 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE1:]] {
// MACROS-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_5]]) [macro=assert#19 arg0] [macro=FORWARD#18 arg0], const<i32>(1) [macro=assert#19 arg0] [macro=FORWARD#18 arg0]) [macro_arg="#[[#NODE1]].0"] [macro=assert#19 arg0] [macro=FORWARD#18 arg0]) [macro=assert#19 body] [macro=FORWARD#18 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE2:]] {
// MACROS-NEXT:             assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]) [macro=assert#21 arg0] [macro=FORWARD#20 arg0], const<i32>(0) [macro=assert#21 arg0] [macro=FORWARD#20 arg0]) [macro=assert#21 arg0] [macro=FORWARD#20 arg0], ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(10)>(%[[VALUE_str_2]]) [macro=assert#21 arg0] [macro=FORWARD#20 arg0], null<ptr<i8>> [macro=assert#21 arg0] [macro=FORWARD#20 arg0]) [macro=assert#21 arg0] [macro=FORWARD#20 arg0]) [macro_arg="#[[#NODE2]].0"] [macro=assert#21 arg0] [macro=FORWARD#20 arg0]) [macro=assert#21 body] [macro=FORWARD#20 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE3:]] {
// MACROS-NEXT:             assert(ne<i32>(const<i32>(0) [macro_arg="#[[#NODE3]].0"] [macro=assert#23 arg0] [macro=FORWARD#22 arg0], const<i32>(0) [macro=assert#23 arg0] [macro=FORWARD#22 arg0]) [macro=assert#23 arg0] [macro=FORWARD#22 arg0]) [macro=assert#23 body] [macro=FORWARD#22 body];
// MACROS-NEXT:         }
// MACROS-NEXT:         macro_body #[[#NODE4:]] {
// MACROS-NEXT:             assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]] [macro_arg="#[[#NODE4]].0"]) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg0], const<i32>(0) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg0]) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg0], ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(9)>(%[[VALUE_str_3]]) [macro_arg="#[[#NODE4]].1"] [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg1], null<ptr<i8>> [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg1]) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 arg1]) [macro=assert#25 arg0] [macro=WITH_MESSAGE#24 body]) [macro=assert#25 body] [macro=WITH_MESSAGE#24 body];
// MACROS-NEXT:         }
// MACROS-NEXT:     }
// MACROS-NEXT:     fn %[[VALUE_project:[0-9]+]] @project(%[[VALUE_n_6:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// MACROS-NEXT:         macro_body #[[#NODE5:]] {
// MACROS-NEXT:             if ne<i32>(read<i32>(%[[VALUE_n_6]] [macro_arg="#[[#NODE5]].0"]) [macro=assert#26 arg0], const<i32>(0) [macro=assert#26 arg0]) [macro=assert#26 arg0] [macro=assert#26 body]
// MACROS-NEXT:                 const<i32>(0) [macro=assert#26 body] [macro=assert#26 body];
// MACROS-NEXT:             else
// MACROS-NEXT:                 call<i32>(%[[VALUE_next]]) [macro=assert#26 body] [macro=assert#26 body];
// MACROS-NEXT:         }
// MACROS-NEXT:     }
// MACROS-NEXT:     macro_definition #[[#NODE6:]] assert(expr) [defined=8:168] = "( ( void ) sizeof ( ( expr ) ? 1 : 0 ) , __extension__ ( { if ( expr ) ; else __assert_fail ( # expr , __FILE__ , __LINE__ , __ASSERT_FUNCTION ) ; } ) )";
// MACROS-NEXT:     macro_definition #[[#NODE7:]] CHECK(x) [defined=7:3] = "assert ( ( x ) > 0 )";
// MACROS-NEXT:     macro_definition #[[#NODE8:]] FORWARD(x) [defined=7:4] = "assert ( x )";
// MACROS-NEXT:     macro_definition #[[#NODE9:]] WITH_MESSAGE(x, message) [defined=7:5] = "assert ( ( x ) && message )";
// MACROS-NEXT:     macro_definition #[[#NODE10:]] assert(x) [defined=7:49] = "( ( x ) ? ( void ) 0 : ( void ) next ( ) )";
// MACROS-NEXT:     macro_expansion #[[#NODE6]] assert [definition=#[[#NODE6]]] [site=7:239+9] [arguments=246+1] [asserts="n"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE7]] assert [definition=#[[#NODE6]]] [site=7:252+12] [arguments=259+4] [asserts="text"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE8]] assert [definition=#[[#NODE6]]] [site=7:268+9] [arguments=275+1] [asserts="d"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE9]] assert [definition=#[[#NODE6]]] [site=7:281+15] [arguments=288+7] [asserts="n++ > 0"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE10]] assert [definition=#[[#NODE6]]] [site=7:300+24] [arguments=307+16] [asserts="next() && next()"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE11:]] assert [definition=#[[#NODE6]]] [site=7:328+28] [arguments=335+20] [asserts="sizeof(int[n++]) > 4"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE12:]] assert [definition=#[[#NODE6]]] [site=7:386+26] [arguments=393+18] [asserts="n && \\\"message {n}\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE13:]] assert [definition=#[[#NODE6]]] [site=7:416+20] [arguments=423+12] [asserts="\\\"first\\\" && n"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE14:]] assert [definition=#[[#NODE6]]] [site=7:440+20] [arguments=447+12] [asserts="n && L\\\"wide\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE15:]] assert [definition=#[[#NODE6]]] [site=7:464+46] [arguments=471+38] [asserts="(n > 1) && (\\\"parenthesized \\\" \\\"pieces\\\")"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE16:]] assert [definition=#[[#NODE6]]] [site=7:555+21] [arguments=562+13] [asserts="!\\\"not a kind\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE17:]] assert [definition=#[[#NODE6]]] [site=7:595+27] [arguments=602+19] [asserts="0 && \\\"unknown kind\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE18:]] assert [definition=#[[#NODE6]]] [site=7:626+9] [arguments=633+1] [asserts="0"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE19:]] assert [definition=#[[#NODE6]]] [site=7:669+13] [arguments=676+5] [asserts="n > 1"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE20:]] assert [definition=#[[#NODE6]]] [site=7:703+9] [arguments=710+1] [asserts="n"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE21:]] assert [definition=#[[#NODE6]]] [site=7:730+9] [arguments=737+1] [asserts="n"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE0]] CHECK [definition=#[[#NODE7]]] [site=7:776+8] [arguments=782+1] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE22:]] assert [definition=#[[#NODE6]]] [parent=#[[#NODE0]]] [asserts="(n) > 0"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE1]] FORWARD [definition=#[[#NODE8]]] [site=7:788+14] [arguments=796+5] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE23:]] assert [definition=#[[#NODE6]]] [parent=#[[#NODE1]]] [asserts="n > 1"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE2]] FORWARD [definition=#[[#NODE8]]] [site=7:806+25] [arguments=814+16] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE24:]] assert [definition=#[[#NODE6]]] [parent=#[[#NODE2]]] [asserts="n && \\\"forwarded\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE3]] FORWARD [definition=#[[#NODE8]]] [site=7:835+10] [arguments=843+1] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE25:]] assert [definition=#[[#NODE6]]] [parent=#[[#NODE3]]] [asserts="0"] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE4]] WITH_MESSAGE [definition=#[[#NODE9]]] [site=7:849+27] [arguments=862+1, 865+10] [covers=expr] [arg0=expr] [arg0=expr] [arg1=expr] [arg1=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE26:]] assert [definition=#[[#NODE6]]] [parent=#[[#NODE4]]] [asserts="(n) && \\\"argument\\\""] [covers=expr] [arg0=expr] [arg0=expr];
// MACROS-NEXT:     macro_expansion #[[#NODE5]] assert [definition=#[[#NODE10]]] [site=7:967+9] [arguments=974+1] [covers=expr] [arg0=expr];
// MACROS-NEXT: }
// SLATE-FILECHECK-END MACROS
// SLATE-FILECHECK-BEGIN STRICT
// STRICT: module {
// STRICT-NEXT:     target "x86_64-unknown-linux-gnu" {
// STRICT-NEXT:         endian = little;
// STRICT-NEXT:         pointer [size=8, align=8];
// STRICT-NEXT:         stack_alignment = 16;
// STRICT-NEXT:         long_double = f80;
// STRICT-NEXT:         storage bool [size=1, align=1];
// STRICT-NEXT:         storage i8, u8 [size=1, align=1];
// STRICT-NEXT:         storage i16, u16 [size=2, align=2];
// STRICT-NEXT:         storage i32, u32 [size=4, align=4];
// STRICT-NEXT:         storage i64, u64 [size=8, align=8];
// STRICT-NEXT:         storage i128, u128 [size=16, align=16];
// STRICT-NEXT:         storage bf16 [size=2, align=2];
// STRICT-NEXT:         storage f16 [size=2, align=2];
// STRICT-NEXT:         storage f32 [size=4, align=4];
// STRICT-NEXT:         storage f64 [size=8, align=8];
// STRICT-NEXT:         storage f80 [size=16, align=16];
// STRICT-NEXT:         storage f128 [size=16, align=16];
// STRICT-NEXT:         storage d32 [size=4, align=4];
// STRICT-NEXT:         storage d64 [size=8, align=8];
// STRICT-NEXT:         storage d128 [size=16, align=16];
// STRICT-NEXT:     }
// STRICT-NEXT:     atomic_layout = promote;
// STRICT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i32, 5> [storage=static] = code_units<array<i32, 5>>([119, 105, 100, 101, 0]) [linkage=internal];
// STRICT-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 10> [storage=static] = code_units<array<i8, 10>>([102, 111, 114, 119, 97, 114, 100, 101, 100, 0]) [linkage=internal];
// STRICT-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 9> [storage=static] = code_units<array<i8, 9>>([97, 114, 103, 117, 109, 101, 110, 116, 0]) [linkage=internal];
// STRICT-NEXT:     fn %[[VALUE___assert_fail:[0-9]+]] @__assert_fail(%[[VALUE___assertion:[0-9]+]] __assertion: ptr<const i8>, %[[VALUE___file:[0-9]+]] __file: ptr<const i8>, %[[VALUE___line:[0-9]+]] __line: u32, %[[VALUE___function:[0-9]+]] __function: ptr<const i8>) -> void [linkage=external] [noreturn] [cold];
// STRICT-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// STRICT-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_text:[0-9]+]] text: ptr<const i8>, %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] {
// STRICT-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// STRICT-NEXT:         assert(ne<ptr<const i8>>(read<ptr<const i8>>(%[[VALUE_text]]), null<ptr<const i8>>));
// STRICT-NEXT:         assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0)));
// STRICT-NEXT:         let %[[VALUE0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// STRICT-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE0]]), const<i32>(1));
// STRICT-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE1]]));
// STRICT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE0]]), const<i32>(0)));
// STRICT-NEXT:         let %[[VALUE2:[0-9]+]]: bool [synthetic];
// STRICT-NEXT:         if ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))
// STRICT-NEXT:             write<bool>(%[[VALUE2]], ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)));
// STRICT-NEXT:         else
// STRICT-NEXT:             write<bool>(%[[VALUE2]], const<bool>(false));
// STRICT-NEXT:         assert(read<bool>(%[[VALUE2]]));
// STRICT-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// STRICT-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE3]]), const<i32>(1));
// STRICT-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE4]]));
// STRICT-NEXT:         let %[[VALUE5:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE3]]))) [c="__size_t"];
// STRICT-NEXT:         assert(gt<u64>(mul<u64>(read<u64>(%[[VALUE5]]) [c="__size_t"], const<u64>(4) [c="__size_t"]), reinterpret<u64>(widen<i64>(const<i32>(4))) [c="__size_t"]));
// STRICT-NEXT:     }
// STRICT-NEXT:     fn %[[VALUE_messages:[0-9]+]] @messages(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// STRICT-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}");
// STRICT-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "first");
// STRICT-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), ne<ptr<i32>>(array_decay<ptr<i32>, length=Some(5)>(%[[VALUE_str]]), null<ptr<i32>>)));
// STRICT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1)), "parenthesized pieces");
// STRICT-NEXT:     }
// STRICT-NEXT:     fn %[[VALUE_never_returns:[0-9]+]] @never_returns(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// STRICT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(0))
// STRICT-NEXT:             assert(false, "not a kind");
// STRICT-NEXT:         if gt<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(1))
// STRICT-NEXT:             assert(false, "unknown kind");
// STRICT-NEXT:         assert(false, "assertion failed: 0");
// STRICT-NEXT:     }
// STRICT-NEXT:     fn %[[VALUE_operands:[0-9]+]] @operands(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// STRICT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// STRICT-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(1)));
// STRICT-NEXT:         else
// STRICT-NEXT:             const<i32>(0);
// STRICT-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// STRICT-NEXT:         for %[[VALUE6:[0-9]+]]
// STRICT-NEXT:             init:
// STRICT-NEXT:             condition: ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// STRICT-NEXT:             increment: {
// STRICT-NEXT:                 assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// STRICT-NEXT:                 yield void;
// STRICT-NEXT:             }
// STRICT-NEXT:             body:
// STRICT-NEXT:                 update<i32, result=new>(%[[VALUE_n_4]], sub<i32>(old<i32>, const<i32>(1)));
// STRICT-NEXT:     }
// STRICT-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// STRICT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// STRICT-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(1)));
// STRICT-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(10)>(%[[VALUE_str_2]]), null<ptr<i8>>)));
// STRICT-NEXT:         assert(ne<i32>(const<i32>(0), const<i32>(0)));
// STRICT-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(9)>(%[[VALUE_str_3]]), null<ptr<i8>>)));
// STRICT-NEXT:     }
// STRICT-NEXT:     fn %[[VALUE_project:[0-9]+]] @project(%[[VALUE_n_6:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// STRICT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_6]]), const<i32>(0))
// STRICT-NEXT:             const<i32>(0);
// STRICT-NEXT:         else
// STRICT-NEXT:             call<i32>(%[[VALUE_next]]);
// STRICT-NEXT:     }
// STRICT-NEXT: }
// SLATE-FILECHECK-END STRICT
// SLATE-FILECHECK-BEGIN C23
// C23: module {
// C23-NEXT:     target "x86_64-unknown-linux-gnu" {
// C23-NEXT:         endian = little;
// C23-NEXT:         pointer [size=8, align=8];
// C23-NEXT:         stack_alignment = 16;
// C23-NEXT:         long_double = f80;
// C23-NEXT:         storage bool [size=1, align=1];
// C23-NEXT:         storage i8, u8 [size=1, align=1];
// C23-NEXT:         storage i16, u16 [size=2, align=2];
// C23-NEXT:         storage i32, u32 [size=4, align=4];
// C23-NEXT:         storage i64, u64 [size=8, align=8];
// C23-NEXT:         storage i128, u128 [size=16, align=16];
// C23-NEXT:         storage bf16 [size=2, align=2];
// C23-NEXT:         storage f16 [size=2, align=2];
// C23-NEXT:         storage f32 [size=4, align=4];
// C23-NEXT:         storage f64 [size=8, align=8];
// C23-NEXT:         storage f80 [size=16, align=16];
// C23-NEXT:         storage f128 [size=16, align=16];
// C23-NEXT:         storage d32 [size=4, align=4];
// C23-NEXT:         storage d64 [size=8, align=8];
// C23-NEXT:         storage d128 [size=16, align=16];
// C23-NEXT:     }
// C23-NEXT:     atomic_layout = promote;
// C23-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i32, 5> [storage=static] = code_units<array<i32, 5>>([119, 105, 100, 101, 0]) [linkage=internal];
// C23-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 10> [storage=static] = code_units<array<i8, 10>>([102, 111, 114, 119, 97, 114, 100, 101, 100, 0]) [linkage=internal];
// C23-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 9> [storage=static] = code_units<array<i8, 9>>([97, 114, 103, 117, 109, 101, 110, 116, 0]) [linkage=internal];
// C23-NEXT:     fn %[[VALUE___assert_fail:[0-9]+]] @__assert_fail(%[[VALUE___assertion:[0-9]+]] __assertion: ptr<const i8>, %[[VALUE___file:[0-9]+]] __file: ptr<const i8>, %[[VALUE___line:[0-9]+]] __line: u32, %[[VALUE___function:[0-9]+]] __function: ptr<const i8>) -> void [linkage=external] [noreturn] [cold];
// C23-NEXT:     fn %[[VALUE___assert_single_arg:[0-9]+]] @__assert_single_arg(%[[VALUE0:[0-9]+]] <unnamed>: bool) -> bool [linkage=external];
// C23-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// C23-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_text:[0-9]+]] text: ptr<const i8>, %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] {
// C23-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// C23-NEXT:         assert(ne<ptr<const i8>>(read<ptr<const i8>>(%[[VALUE_text]]), null<ptr<const i8>>));
// C23-NEXT:         assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0)));
// C23-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// C23-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE1]]), const<i32>(1));
// C23-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE2]]));
// C23-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE1]]), const<i32>(0)));
// C23-NEXT:         let %[[VALUE3:[0-9]+]]: bool [synthetic];
// C23-NEXT:         if ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))
// C23-NEXT:             write<bool>(%[[VALUE3]], ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)));
// C23-NEXT:         else
// C23-NEXT:             write<bool>(%[[VALUE3]], const<bool>(false));
// C23-NEXT:         assert(read<bool>(%[[VALUE3]]));
// C23-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// C23-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE4]]), const<i32>(1));
// C23-NEXT:         write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE5]]));
// C23-NEXT:         let %[[VALUE6:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE4]]))) [c="__size_t"];
// C23-NEXT:         assert(gt<u64>(mul<u64>(read<u64>(%[[VALUE6]]) [c="__size_t"], const<u64>(4) [c="__size_t"]), reinterpret<u64>(widen<i64>(const<i32>(4))) [c="__size_t"]));
// C23-NEXT:     }
// C23-NEXT:     fn %[[VALUE_messages:[0-9]+]] @messages(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// C23-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}");
// C23-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "first");
// C23-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), ne<ptr<i32>>(array_decay<ptr<i32>, length=Some(5)>(%[[VALUE_str]]), null<ptr<i32>>)));
// C23-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1)), "parenthesized pieces");
// C23-NEXT:     }
// C23-NEXT:     fn %[[VALUE_never_returns:[0-9]+]] @never_returns(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// C23-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(0))
// C23-NEXT:             assert(false, "not a kind");
// C23-NEXT:         if gt<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(1))
// C23-NEXT:             assert(false, "unknown kind");
// C23-NEXT:         assert(false, "assertion failed: 0");
// C23-NEXT:     }
// C23-NEXT:     fn %[[VALUE_operands:[0-9]+]] @operands(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// C23-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// C23-NEXT:             assert(gt<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(1)));
// C23-NEXT:         else
// C23-NEXT:             const<i32>(0);
// C23-NEXT:         assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// C23-NEXT:         for %[[VALUE7:[0-9]+]]
// C23-NEXT:             init:
// C23-NEXT:             condition: ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// C23-NEXT:             increment: {
// C23-NEXT:                 assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// C23-NEXT:                 yield void;
// C23-NEXT:             }
// C23-NEXT:             body:
// C23-NEXT:                 update<i32, result=new>(%[[VALUE_n_4]], sub<i32>(old<i32>, const<i32>(1)));
// C23-NEXT:     }
// C23-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// C23-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// C23-NEXT:         assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(1)));
// C23-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(10)>(%[[VALUE_str_2]]), null<ptr<i8>>)));
// C23-NEXT:         assert(ne<i32>(const<i32>(0), const<i32>(0)));
// C23-NEXT:         assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(9)>(%[[VALUE_str_3]]), null<ptr<i8>>)));
// C23-NEXT:     }
// C23-NEXT:     fn %[[VALUE_project:[0-9]+]] @project(%[[VALUE_n_6:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// C23-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_6]]), const<i32>(0))
// C23-NEXT:             const<i32>(0);
// C23-NEXT:         else
// C23-NEXT:             call<i32>(%[[VALUE_next]]);
// C23-NEXT:     }
// C23-NEXT: }
// SLATE-FILECHECK-END C23
// SLATE-FILECHECK-BEGIN NDEBUG
// NDEBUG: module {
// NDEBUG-NEXT:     target "x86_64-unknown-linux-gnu" {
// NDEBUG-NEXT:         endian = little;
// NDEBUG-NEXT:         pointer [size=8, align=8];
// NDEBUG-NEXT:         stack_alignment = 16;
// NDEBUG-NEXT:         long_double = f80;
// NDEBUG-NEXT:         storage bool [size=1, align=1];
// NDEBUG-NEXT:         storage i8, u8 [size=1, align=1];
// NDEBUG-NEXT:         storage i16, u16 [size=2, align=2];
// NDEBUG-NEXT:         storage i32, u32 [size=4, align=4];
// NDEBUG-NEXT:         storage i64, u64 [size=8, align=8];
// NDEBUG-NEXT:         storage i128, u128 [size=16, align=16];
// NDEBUG-NEXT:         storage bf16 [size=2, align=2];
// NDEBUG-NEXT:         storage f16 [size=2, align=2];
// NDEBUG-NEXT:         storage f32 [size=4, align=4];
// NDEBUG-NEXT:         storage f64 [size=8, align=8];
// NDEBUG-NEXT:         storage f80 [size=16, align=16];
// NDEBUG-NEXT:         storage f128 [size=16, align=16];
// NDEBUG-NEXT:         storage d32 [size=4, align=4];
// NDEBUG-NEXT:         storage d64 [size=8, align=8];
// NDEBUG-NEXT:         storage d128 [size=16, align=16];
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     atomic_layout = promote;
// NDEBUG-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i32, 5> [storage=static] = code_units<array<i32, 5>>([119, 105, 100, 101, 0]) [linkage=internal];
// NDEBUG-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 10> [storage=static] = code_units<array<i8, 10>>([102, 111, 114, 119, 97, 114, 100, 101, 100, 0]) [linkage=internal];
// NDEBUG-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 9> [storage=static] = code_units<array<i8, 9>>([97, 114, 103, 117, 109, 101, 110, 116, 0]) [linkage=internal];
// NDEBUG-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// NDEBUG-NEXT:     fn %[[VALUE_conditions:[0-9]+]] @conditions(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_text:[0-9]+]] text: ptr<const i8>, %[[VALUE_d:[0-9]+]] d: f64) -> void [linkage=external] [fallthrough=ret_void] {
// NDEBUG-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n]]), const<i32>(0)));
// NDEBUG-NEXT:         debug_assert(ne<ptr<const i8>>(read<ptr<const i8>>(%[[VALUE_text]]), null<ptr<const i8>>));
// NDEBUG-NEXT:         debug_assert(ne<f64>(read<f64>(%[[VALUE_d]]), const<f64>(0.0)));
// NDEBUG-NEXT:         debug_assert(logical_and<bool>(ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0)), ne<i32>(call<i32>(%[[VALUE_next]]), const<i32>(0))));
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     fn %[[VALUE_messages:[0-9]+]] @messages(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// NDEBUG-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "message {n}");
// NDEBUG-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), "first");
// NDEBUG-NEXT:         debug_assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(0)), ne<ptr<i32>>(array_decay<ptr<i32>, length=Some(5)>(%[[VALUE_str]]), null<ptr<i32>>)));
// NDEBUG-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_2]]), const<i32>(1)), "parenthesized pieces");
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     fn %[[VALUE_never_returns:[0-9]+]] @never_returns(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// NDEBUG-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(0))
// NDEBUG-NEXT:             debug_assert(false, "not a kind");
// NDEBUG-NEXT:         if gt<i32>(read<i32>(%[[VALUE_n_3]]), const<i32>(1))
// NDEBUG-NEXT:             debug_assert(false, "unknown kind");
// NDEBUG-NEXT:         debug_assert(false, "assertion failed: 0");
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     fn %[[VALUE_operands:[0-9]+]] @operands(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// NDEBUG-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// NDEBUG-NEXT:             debug_assert(gt<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(1)));
// NDEBUG-NEXT:         else
// NDEBUG-NEXT:             const<i32>(0);
// NDEBUG-NEXT:         debug_assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// NDEBUG-NEXT:         for %[[VALUE0:[0-9]+]]
// NDEBUG-NEXT:             init:
// NDEBUG-NEXT:             condition: ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0))
// NDEBUG-NEXT:             increment: {
// NDEBUG-NEXT:                 debug_assert(ne<i32>(read<i32>(%[[VALUE_n_4]]), const<i32>(0)));
// NDEBUG-NEXT:                 yield void;
// NDEBUG-NEXT:             }
// NDEBUG-NEXT:             body:
// NDEBUG-NEXT:                 update<i32, result=new>(%[[VALUE_n_4]], sub<i32>(old<i32>, const<i32>(1)));
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     fn %[[VALUE_macros:[0-9]+]] @macros(%[[VALUE_n_5:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// NDEBUG-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)));
// NDEBUG-NEXT:         debug_assert(gt<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(1)));
// NDEBUG-NEXT:         debug_assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(10)>(%[[VALUE_str_2]]), null<ptr<i8>>)));
// NDEBUG-NEXT:         debug_assert(ne<i32>(const<i32>(0), const<i32>(0)));
// NDEBUG-NEXT:         debug_assert(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_n_5]]), const<i32>(0)), ne<ptr<i8>>(array_decay<ptr<i8>, length=Some(9)>(%[[VALUE_str_3]]), null<ptr<i8>>)));
// NDEBUG-NEXT:     }
// NDEBUG-NEXT:     fn %[[VALUE_project:[0-9]+]] @project(%[[VALUE_n_6:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// NDEBUG-NEXT:         if ne<i32>(read<i32>(%[[VALUE_n_6]]), const<i32>(0))
// NDEBUG-NEXT:             const<i32>(0);
// NDEBUG-NEXT:         else
// NDEBUG-NEXT:             call<i32>(%[[VALUE_next]]);
// NDEBUG-NEXT:     }
// NDEBUG-NEXT: }
// SLATE-FILECHECK-END NDEBUG
