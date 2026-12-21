// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir --show-macros

#define TIMES2(x) x * 2
#define ADD_ONE(x) ((x) + 1)
#define PLUS(a, b) a + b
#define SET(p, v) *(p) = (v)
#define SETS(a, b) a = 1; b = 2
#define BOTH(a, b) a = 1; b = 2;
#define WRAP(x) do { x = 1; } while (0)
#define CAST(T, x) ((T)(x))
#define LOCAL(T, a, b) do { T t = a; a = b; b = t; } while (0)
#define CONST_LOCAL(T, a) do { const T t = a; (void)t; } while (0)
#define FIELD(p, name) ((p)->name)
#define CALL(f, x) f(x)
#define STATEMENT(s) s
#define TWICE(x) ((x) + (x))
#define OUTER(x) ADD_ONE(x)
#define COUNT 3
#define TRACE(x) callee x
#define SET_DOUBLE(p, x) { *(p) = x * 2; }
#define DECLARE(name) int name
#define VCALL(...) add3(__VA_ARGS__)
#define VTAIL(a, ...) add3(a, __VA_ARGS__)
#define VMID(...) add3(__VA_ARGS__, 0)
#define VNONE(a, ...) callee(a, ##__VA_ARGS__)

struct pair {
  int first;
};

DECLARE(global);

int callee(int value);
int add3(int a, int b, int c);

int use(struct pair *pair, int i, int j) {
  int results = TIMES2(i);
  results += TIMES2(i + j);
  results += 3 * PLUS(i, j);
  results += ADD_ONE(i + j);
  SET(&results, i);
  SETS(i, j);
  BOTH(i, j);
  if (i)
    SETS(i, j);
  WRAP(results);
  results += CAST(long, i);
  results += CAST(char *, i) != 0;
  LOCAL(int, i, j);
  LOCAL(unsigned long, i, j);
  CONST_LOCAL(int, i);
  results += FIELD(pair, first);
  results += CALL(callee, i);
  STATEMENT(results = 1;);
  results += TWICE(i);
  results += OUTER(i + j);
  results += TRACE((i));
  SET_DOUBLE(&results, i);
  SET_DOUBLE(&results, i + j);
  results += VCALL(i, j, 1);
  results += VTAIL(i, j, 2);
  results += VTAIL(i, j + 1, 3) + VMID(i, j);
  results += VNONE(i);
  return results + COUNT;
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
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = struct {
// IR-NEXT:         field0 first: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     global %[[VALUE_global:[0-9]+]] global: i32 [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_callee:[0-9]+]] @callee(%[[VALUE_value:[0-9]+]] value: i32) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_add3:[0-9]+]] @add3(%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i32, %[[VALUE_c:[0-9]+]] c: i32) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_use:[0-9]+]] @use(%[[VALUE_pair:[0-9]+]] pair: ptr<@type[[TYPE_pair]]>, %[[VALUE_i:[0-9]+]] i: i32, %[[VALUE_j:[0-9]+]] j: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_results:[0-9]+]] results: i32 [storage=automatic] = mul<i32>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE0:]].0"]) [macro=TIMES2#1 arg0], const<i32>(2) [macro=TIMES2#1 body]) [macro_value="#{{[0-9]+}}"] [macro=TIMES2#1 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, add<i32>(read<i32>(%[[VALUE_i]]) [macro=TIMES2#2 arg0], mul<i32>(read<i32>(%[[VALUE_j]]) [macro=TIMES2#2 arg0], const<i32>(2) [macro=TIMES2#2 body]) [macro=TIMES2#2 body]) [macro=TIMES2#2 body]));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, add<i32>(mul<i32>(const<i32>(3), read<i32>(%[[VALUE_i]]) [macro=PLUS#3 arg0]), read<i32>(%[[VALUE_j]]) [macro=PLUS#3 arg1])));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, add<i32>(add<i32>(read<i32>(%[[VALUE_i]]) [macro=ADD_ONE#4 arg0], read<i32>(%[[VALUE_j]]) [macro=ADD_ONE#4 arg0]) [macro_arg="#[[#NODE1:]].0"] [macro=ADD_ONE#4 arg0], const<i32>(1) [macro=ADD_ONE#4 body]) [macro_value="#{{[0-9]+}}"] [macro=ADD_ONE#4 body]));
// IR-NEXT:         macro_body #[[#NODE2:]] {
// IR-NEXT:             write<i32>(deref(addr_of<ptr<i32>>(%[[VALUE_results]])), read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE2]].1"]) [macro=SET#5 arg1]) [macro=SET#5 body];
// IR-NEXT:         }
// IR-NEXT:         macro_body #[[#NODE3:]] { [macro=SETS#6 body]
// IR-NEXT:             write<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE3]].0"], const<i32>(1) [macro=SETS#6 body]) [macro=SETS#6 body];
// IR-NEXT:             write<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE3]].1"], const<i32>(2) [macro=SETS#6 body]) [macro=SETS#6 body];
// IR-NEXT:         }
// IR-NEXT:         macro_body #[[#NODE4:]] { [macro=BOTH#7 body]
// IR-NEXT:             write<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE4]].0"], const<i32>(1) [macro=BOTH#7 body]) [macro=BOTH#7 body];
// IR-NEXT:             write<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE4]].1"], const<i32>(2) [macro=BOTH#7 body]) [macro=BOTH#7 body];
// IR-NEXT:         }
// IR-NEXT:         ;
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_i]]), const<i32>(0))
// IR-NEXT:             write<i32>(%[[VALUE_i]], const<i32>(1) [macro=SETS#8 body]) [macro=SETS#8 body];
// IR-NEXT:         write<i32>(%[[VALUE_j]], const<i32>(2) [macro=SETS#8 body]) [macro=SETS#8 body];
// IR-NEXT:         macro_body #[[#NODE5:]] {
// IR-NEXT:             do %[[VALUE0:[0-9]+]]
// IR-NEXT:                 { [macro=WRAP#9 body]
// IR-NEXT:                     write<i32>(%[[VALUE_results]] [macro_arg="#[[#NODE5]].0"], const<i32>(1) [macro=WRAP#9 body]) [macro=WRAP#9 body];
// IR-NEXT:                 }
// IR-NEXT:             while ne<i32>(const<i32>(0) [macro=WRAP#9 body], const<i32>(0) [macro=WRAP#9 body]) [macro=WRAP#9 body];
// IR-NEXT:         }
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], truncate<i32>(add<i64>(widen<i64>(old<i32>), widen<i64>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE6:]].1"]) [macro=CAST#10 arg1]) [macro_cast="i64"] [macro_value="#{{[0-9]+}}"] [macro=CAST#10 body])));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, from_bool<i32>(ne<ptr<i8>>(int_to_ptr<ptr<i8>>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE7:]].1"]) [macro=CAST#11 arg1]) [macro_value="#{{[0-9]+}}"] [macro=CAST#11 body], null<ptr<i8>>))));
// IR-NEXT:         macro_body #[[#NODE8:]] {
// IR-NEXT:             do %[[VALUE1:[0-9]+]]
// IR-NEXT:                 { [macro=LOCAL#12 body]
// IR-NEXT:                     let %[[VALUE_t:[0-9]+]] t: i32 [storage=automatic] = read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE8]].1"]) [macro=LOCAL#12 arg1] [macro=LOCAL#12 body];
// IR-NEXT:                     write<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE8]].1"], read<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE8]].2"]) [macro=LOCAL#12 arg2]) [macro=LOCAL#12 body];
// IR-NEXT:                     write<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE8]].2"], read<i32>(%[[VALUE_t]]) [macro=LOCAL#12 body]) [macro=LOCAL#12 body];
// IR-NEXT:                 }
// IR-NEXT:             while ne<i32>(const<i32>(0) [macro=LOCAL#12 body], const<i32>(0) [macro=LOCAL#12 body]) [macro=LOCAL#12 body];
// IR-NEXT:         }
// IR-NEXT:         macro_body #[[#NODE9:]] {
// IR-NEXT:             do %[[VALUE2:[0-9]+]]
// IR-NEXT:                 { [macro=LOCAL#13 body]
// IR-NEXT:                     let %[[VALUE_t_2:[0-9]+]] t: u64 [storage=automatic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE9]].1"]) [macro=LOCAL#13 arg1]) [macro=LOCAL#13 arg1]) [macro=LOCAL#13 arg1] [macro=LOCAL#13 body];
// IR-NEXT:                     write<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE9]].1"], read<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE9]].2"]) [macro=LOCAL#13 arg2]) [macro=LOCAL#13 body];
// IR-NEXT:                     write<i32>(%[[VALUE_j]] [macro_arg="#[[#NODE9]].2"], reinterpret<i32>(truncate<u32>(read<u64>(%[[VALUE_t_2]]) [macro=LOCAL#13 body]) [macro=LOCAL#13 body]) [macro=LOCAL#13 body]) [macro=LOCAL#13 body];
// IR-NEXT:                 }
// IR-NEXT:             while ne<i32>(const<i32>(0) [macro=LOCAL#13 body], const<i32>(0) [macro=LOCAL#13 body]) [macro=LOCAL#13 body];
// IR-NEXT:         }
// IR-NEXT:         macro_body #[[#NODE10:]] {
// IR-NEXT:             do %[[VALUE3:[0-9]+]]
// IR-NEXT:                 { [macro=CONST_LOCAL#14 body]
// IR-NEXT:                     let %[[VALUE_t_3:[0-9]+]] t: i32 [storage=automatic] [const] = read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE10]].1"]) [macro=CONST_LOCAL#14 arg1] [macro=CONST_LOCAL#14 body];
// IR-NEXT:                     read<i32>(%[[VALUE_t_3]]) [macro=CONST_LOCAL#14 body] [macro=CONST_LOCAL#14 body];
// IR-NEXT:                 }
// IR-NEXT:             while ne<i32>(const<i32>(0) [macro=CONST_LOCAL#14 body], const<i32>(0) [macro=CONST_LOCAL#14 body]) [macro=CONST_LOCAL#14 body];
// IR-NEXT:         }
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(field0(deref(read<ptr<@type[[TYPE_pair]]>>(%[[VALUE_pair]])))) [macro_value="#[[#NODE11:]]"] [macro=FIELD#15 body]));
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_callee]], read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE12:]].1"]) [macro=CALL#16 arg1]) [macro_value="#{{[0-9]+}}"] [macro=CALL#16 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE4]])));
// IR-NEXT:         write<i32>(%[[VALUE_results]], const<i32>(1) [macro=STATEMENT#17 arg0]) [macro=STATEMENT#17 arg0];
// IR-NEXT:         ;
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, add<i32>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE13:]].0"]) [macro=TWICE#18 arg0], read<i32>(%[[VALUE_i]] [macro_arg="#{{[0-9]+}}.0"]) [macro=TWICE#18 arg0]) [macro_value="#{{[0-9]+}}"] [macro=TWICE#18 body]));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, add<i32>(add<i32>(read<i32>(%[[VALUE_i]]) [macro=ADD_ONE#20 arg0] [macro=OUTER#19 arg0], read<i32>(%[[VALUE_j]]) [macro=ADD_ONE#20 arg0] [macro=OUTER#19 arg0]) [macro_arg="#[[#NODE14:]].0"] [macro_arg="#[[#NODE15:]].0"] [macro=ADD_ONE#20 arg0] [macro=OUTER#19 arg0], const<i32>(1) [macro=ADD_ONE#20 body] [macro=OUTER#19 body]) [macro_value="#{{[0-9]+}}"] [macro_value="#{{[0-9]+}}"] [macro=ADD_ONE#20 body] [macro=OUTER#19 body]));
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_callee]], read<i32>(%[[VALUE_i]]) [macro_arg="#[[#NODE16:]].0"] [macro=TRACE#21 arg0]) [macro_value="#{{[0-9]+}}"] [macro=TRACE#21 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE5]])));
// IR-NEXT:         macro_body #[[#NODE17:]] { [macro=SET_DOUBLE#22 body]
// IR-NEXT:             { [macro=SET_DOUBLE#22 body]
// IR-NEXT:                 write<i32>(deref(addr_of<ptr<i32>>(%[[VALUE_results]])), mul<i32>(read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE17]].1"]) [macro=SET_DOUBLE#22 arg1], const<i32>(2) [macro=SET_DOUBLE#22 body]) [macro=SET_DOUBLE#22 body]) [macro=SET_DOUBLE#22 body];
// IR-NEXT:             }
// IR-NEXT:         }
// IR-NEXT:         ;
// IR-NEXT:         { [macro=SET_DOUBLE#23 body]
// IR-NEXT:             write<i32>(deref(addr_of<ptr<i32>>(%[[VALUE_results]])), add<i32>(read<i32>(%[[VALUE_i]]) [macro=SET_DOUBLE#23 arg1], mul<i32>(read<i32>(%[[VALUE_j]]) [macro=SET_DOUBLE#23 arg1], const<i32>(2) [macro=SET_DOUBLE#23 body]) [macro=SET_DOUBLE#23 body]) [macro=SET_DOUBLE#23 body]) [macro=SET_DOUBLE#23 body];
// IR-NEXT:         }
// IR-NEXT:         ;
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_add3]], read<i32>(%[[VALUE_i]]) [macro_arg="#[[#NODE18:]].0"] [macro=VCALL#24 arg0], read<i32>(%[[VALUE_j]]) [macro_arg="#{{[0-9]+}}.0"] [macro=VCALL#24 arg0], const<i32>(1) [macro_arg="#{{[0-9]+}}.0"] [macro=VCALL#24 arg0]) [macro_value="#{{[0-9]+}}"] [macro=VCALL#24 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE6]])));
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_add3]], read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE19:]].0"]) [macro=VTAIL#25 arg0], read<i32>(%[[VALUE_j]]) [macro_arg="#{{[0-9]+}}.1"] [macro=VTAIL#25 arg1], const<i32>(2) [macro_arg="#{{[0-9]+}}.1"] [macro=VTAIL#25 arg1]) [macro_value="#{{[0-9]+}}"] [macro=VTAIL#25 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE7]])));
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: i32 [synthetic] = add<i32>(call<i32>(%[[VALUE_add3]], read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE20:]].0"]) [macro=VTAIL#26 arg0], add<i32>(read<i32>(%[[VALUE_j]]) [macro=VTAIL#26 arg1], const<i32>(1) [macro=VTAIL#26 arg1]) [macro_arg="#{{[0-9]+}}.1"] [macro=VTAIL#26 arg1], const<i32>(3) [macro_arg="#{{[0-9]+}}.1"] [macro=VTAIL#26 arg1]) [macro_value="#{{[0-9]+}}"] [macro=VTAIL#26 body], call<i32>(%[[VALUE_add3]], read<i32>(%[[VALUE_i]]) [macro_arg="#[[#NODE21:]].0"] [macro=VMID#27 arg0], read<i32>(%[[VALUE_j]]) [macro_arg="#{{[0-9]+}}.0"] [macro=VMID#27 arg0], const<i32>(0) [macro=VMID#27 body]) [macro_value="#{{[0-9]+}}"] [macro=VMID#27 body]);
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE8]])));
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_callee]], read<i32>(%[[VALUE_i]] [macro_arg="#[[#NODE22:]].0"]) [macro=VNONE#28 arg0]) [macro_value="#{{[0-9]+}}"] [macro=VNONE#28 body];
// IR-NEXT:         update<i32, result=new>(%[[VALUE_results]], add<i32>(old<i32>, read<i32>(%[[VALUE9]])));
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_results]]), const<i32>(3) [macro_value="#[[#NODE23:]]"] [macro=COUNT#29 body]);
// IR-NEXT:     }
// IR-NEXT:     macro_definition #[[#NODE24:]] DECLARE(name) [defined=7:19] = "int name";
// IR-NEXT:     macro_definition #[[#NODE0]] TIMES2(x) [defined=7:1] = "x * 2";
// IR-NEXT:     macro_definition #[[#NODE25:]] PLUS(a, b) [defined=7:3] = "a + b";
// IR-NEXT:     macro_definition #[[#NODE26:]] ADD_ONE(x) [defined=7:2] = "( ( x ) + 1 )";
// IR-NEXT:     macro_definition #[[#NODE1]] SET(p, v) [defined=7:4] = "* ( p ) = ( v )";
// IR-NEXT:     macro_definition #[[#NODE2]] SETS(a, b) [defined=7:5] = "a = 1 ; b = 2";
// IR-NEXT:     macro_definition #[[#NODE3]] BOTH(a, b) [defined=7:6] = "a = 1 ; b = 2 ;";
// IR-NEXT:     macro_definition #[[#NODE4]] WRAP(x) [defined=7:7] = "do { x = 1 ; } while ( 0 )";
// IR-NEXT:     macro_definition #[[#NODE27:]] CAST(T, x) [defined=7:8] = "( ( T ) ( x ) )";
// IR-NEXT:     macro_definition #[[#NODE5]] LOCAL(T, a, b) [defined=7:9] = "do { T t = a ; a = b ; b = t ; } while ( 0 )";
// IR-NEXT:     macro_definition #[[#NODE6]] CONST_LOCAL(T, a) [defined=7:10] = "do { const T t = a ; ( void ) t ; } while ( 0 )";
// IR-NEXT:     macro_definition #[[#NODE7]] FIELD(p, name) [defined=7:11] = "( ( p ) -> name )";
// IR-NEXT:     macro_definition #[[#NODE8]] CALL(f, x) [defined=7:12] = "f ( x )";
// IR-NEXT:     macro_definition #[[#NODE9]] STATEMENT(s) [defined=7:13] = "s";
// IR-NEXT:     macro_definition #[[#NODE10]] TWICE(x) [defined=7:14] = "( ( x ) + ( x ) )";
// IR-NEXT:     macro_definition #[[#NODE11]] OUTER(x) [defined=7:15] = "ADD_ONE ( x )";
// IR-NEXT:     macro_definition #[[#NODE12]] TRACE(x) [defined=7:17] = "callee x";
// IR-NEXT:     macro_definition #[[#NODE28:]] SET_DOUBLE(p, x) [defined=7:18] = "{ * ( p ) = x * 2 ; }";
// IR-NEXT:     macro_definition #[[#NODE13]] VCALL() [variadic] [defined=7:20] = "add3 ( __VA_ARGS__ )";
// IR-NEXT:     macro_definition #[[#NODE14]] VTAIL(a) [variadic] [defined=7:21] = "add3 ( a , __VA_ARGS__ )";
// IR-NEXT:     macro_definition #[[#NODE15]] VMID() [variadic] [defined=7:22] = "add3 ( __VA_ARGS__ , 0 )";
// IR-NEXT:     macro_definition #[[#NODE16]] VNONE(a) [variadic] [defined=7:23] = "callee ( a , ## __VA_ARGS__ )";
// IR-NEXT:     macro_definition #[[#NODE17]] COUNT [defined=7:16] = "3";
// IR-NEXT:     macro_expansion #[[#NODE24]] DECLARE [definition=#[[#NODE24]]] [site=7:824+15] [arguments=832+6] [covers=decl] [arg0=name];
// IR-NEXT:     macro_expansion #[[#NODE0]] TIMES2 [definition=#[[#NODE0]]] [site=7:956+9] [arguments=963+1] [covers=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE25]] TIMES2 [definition=#[[#NODE0]]] [site=7:980+13] [arguments=987+5] [covers=expr] [arg0=split];
// IR-NEXT:     macro_expansion #[[#NODE26]] PLUS [definition=#[[#NODE25]]] [site=7:1012+10] [arguments=1017+1, 1020+1] [covers=split] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE1]] ADD_ONE [definition=#[[#NODE26]]] [site=7:1037+14] [arguments=1045+5] [covers=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE2]] SET [definition=#[[#NODE1]]] [site=7:1055+16] [arguments=1059+8, 1069+1] [covers=expr] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE3]] SETS [definition=#[[#NODE2]]] [site=7:1075+10] [arguments=1080+1, 1083+1] [covers=statements] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE4]] BOTH [definition=#[[#NODE3]]] [site=7:1089+10] [arguments=1094+1, 1097+1] [covers=statements] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE27]] SETS [definition=#[[#NODE2]]] [site=7:1114+10] [arguments=1119+1, 1122+1] [covers=split] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE5]] WRAP [definition=#[[#NODE4]]] [site=7:1128+13] [arguments=1133+7] [covers=statements] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE6]] CAST [definition=#[[#NODE27]]] [site=7:1156+13] [arguments=1161+4, 1167+1] [covers=expr] [arg0=type] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE7]] CAST [definition=#[[#NODE27]]] [site=7:1184+15] [arguments=1189+6, 1197+1] [covers=expr] [arg0=type] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE8]] LOCAL [definition=#[[#NODE5]]] [site=7:1208+16] [arguments=1214+3, 1219+1, 1222+1] [covers=statements] [arg0=type] [arg1=expr] [arg1=expr] [arg2=expr] [arg2=expr];
// IR-NEXT:     macro_expansion #[[#NODE9]] LOCAL [definition=#[[#NODE5]]] [site=7:1228+26] [arguments=1234+13, 1249+1, 1252+1] [covers=statements] [arg0=type] [arg1=expr] [arg1=expr] [arg2=expr] [arg2=expr];
// IR-NEXT:     macro_expansion #[[#NODE10]] CONST_LOCAL [definition=#[[#NODE6]]] [site=7:1258+19] [arguments=1270+3, 1275+1] [covers=statements] [arg0=type] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE11]] FIELD [definition=#[[#NODE7]]] [site=7:1292+18] [arguments=1298+4, 1304+5] [covers=expr] [arg0=expr] [arg1=name];
// IR-NEXT:     macro_expansion #[[#NODE12]] CALL [definition=#[[#NODE8]]] [site=7:1325+15] [arguments=1330+6, 1338+1] [covers=expr] [arg0=callee] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE28]] STATEMENT [definition=#[[#NODE9]]] [site=7:1344+23] [arguments=1354+12] [covers=statements] [arg0=statements];
// IR-NEXT:     macro_expansion #[[#NODE13]] TWICE [definition=#[[#NODE10]]] [site=7:1382+8] [arguments=1388+1] [covers=expr] [arg0=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE14]] OUTER [definition=#[[#NODE11]]] [site=7:1405+12] [arguments=1411+5] [covers=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE15]] ADD_ONE [definition=#[[#NODE26]]] [parent=#[[#NODE14]]] [covers=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE16]] TRACE [definition=#[[#NODE12]]] [site=7:1432+10] [arguments=1438+3] [covers=expr] [arg0=call_arguments];
// IR-NEXT:     macro_expansion #[[#NODE17]] SET_DOUBLE [definition=#[[#NODE28]]] [site=7:1446+23] [arguments=1457+8, 1467+1] [covers=statements] [arg0=expr] [arg1=expr];
// IR-NEXT:     macro_expansion #[[#NODE29:]] SET_DOUBLE [definition=#[[#NODE28]]] [site=7:1473+27] [arguments=1484+8, 1494+5] [covers=statements] [arg0=expr] [arg1=split];
// IR-NEXT:     macro_expansion #[[#NODE18]] VCALL [definition=#[[#NODE13]]] [site=7:1515+14] [arguments=1521+1, 1524+1, 1527+1] [covers=expr] [arg0=call_argument_run];
// IR-NEXT:     macro_expansion #[[#NODE19]] VTAIL [definition=#[[#NODE14]]] [site=7:1544+14] [arguments=1550+1, 1553+1, 1556+1] [covers=expr] [arg0=expr] [arg1=call_argument_run];
// IR-NEXT:     macro_expansion #[[#NODE20]] VTAIL [definition=#[[#NODE14]]] [site=7:1573+18] [arguments=1579+1, 1582+5, 1589+1] [covers=expr] [arg0=expr] [arg1=call_argument_run];
// IR-NEXT:     macro_expansion #[[#NODE21]] VMID [definition=#[[#NODE15]]] [site=7:1594+10] [arguments=1599+1, 1602+1] [covers=expr] [arg0=call_argument_run];
// IR-NEXT:     macro_expansion #[[#NODE22]] VNONE [definition=#[[#NODE16]]] [site=7:1619+8] [arguments=1625+1] [covers=expr] [arg0=expr];
// IR-NEXT:     macro_expansion #[[#NODE23]] COUNT [definition=#[[#NODE17]]] [site=7:1648+5] [covers=expr];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
