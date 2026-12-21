int unevaluated(int n, int (*a)[n++]);

int evaluated(int n, int (*a)[n++]) {
    return n + (int)sizeof(*a);
}

int locals(int n) {
    int first[n++], second[n++];
    typedef int row[n++];
    row r;
    typeof((int (*)[n++])0) p = 0;
    int (*q)[n] = (int (*)[n++]){0};
    int (^block)(int, int (*)[]) = ^(int m, int (*b)[m++]) { return m; };
    return (int)(sizeof first + sizeof second + sizeof r) + block(n, p) + (q != 0);
}

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -fblocks -std=gnu17
// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-PREFIX-ARGS IR --dump-ir --compact-ir
// SLATE-FILECHECK-PREFIX-ARGS HIR --dump-hir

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
// IR-NEXT:     type @type[[TYPE_row:[0-9]+]] row = vla<i32, %[[VALUE0:[0-9]+]]>;
// IR-NEXT:     fn %[[VALUE_unevaluated:[0-9]+]] @unevaluated(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_a:[0-9]+]] a: ptr<vla<i32, *>>) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_evaluated:[0-9]+]] @evaluated(%[[VALUE_n_2:[0-9]+]] n: i32, %[[VALUE_a_2:[0-9]+]] a: ptr<vla<i32, %[[VALUE1:[0-9]+]]>>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_2]]);
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE2]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_2]], read<i32>(%[[VALUE3]]));
// IR-NEXT:         let %[[VALUE1]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE2]]))) [c="__size_t"];
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_n_2]]), reinterpret<i32>(truncate<u32>(mul<u64>(read<u64>(%[[VALUE1]]) [c="__size_t"], const<u64>(4) [c="__size_t"]) [c="__size_t"])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_locals:[0-9]+]] @locals(%[[VALUE_n_3:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_3]]);
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE4]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_3]], read<i32>(%[[VALUE5]]));
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE4]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_first:[0-9]+]] first: vla<i32, %[[VALUE6]]> [storage=automatic];
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_3]]);
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE7]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_3]], read<i32>(%[[VALUE8]]));
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE7]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_second:[0-9]+]] second: vla<i32, %[[VALUE9]]> [storage=automatic];
// IR-NEXT:         let %[[VALUE10:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_3]]);
// IR-NEXT:         let %[[VALUE11:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE10]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_3]], read<i32>(%[[VALUE11]]));
// IR-NEXT:         let %[[VALUE0]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE10]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_r:[0-9]+]] r: vla<i32, %[[VALUE0]]> [storage=automatic] [c="row"];
// IR-NEXT:         let %[[VALUE12:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_3]]);
// IR-NEXT:         let %[[VALUE13:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE12]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_3]], read<i32>(%[[VALUE13]]));
// IR-NEXT:         let %[[VALUE14:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE12]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE15:[0-9]+]]: ptr<vla<i32, %[[VALUE14]]>> [synthetic] = null<ptr<vla<i32, %[[VALUE14]]>>>;
// IR-NEXT:         let %[[VALUE_p:[0-9]+]] p: ptr<vla<i32, %[[VALUE14]]>> [storage=automatic] = null<ptr<vla<i32, %[[VALUE14]]>>> [c="typeof((cast)0)"] [c="typeof((cast)0)"];
// IR-NEXT:         let %[[VALUE16:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n_3]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_q:[0-9]+]] q: ptr<vla<i32, %[[VALUE16]]>> [storage=automatic];
// IR-NEXT:         let %[[VALUE17:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n_3]]);
// IR-NEXT:         let %[[VALUE18:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE17]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_n_3]], read<i32>(%[[VALUE18]]));
// IR-NEXT:         let %[[VALUE19:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE17]]))) [c="__size_t"];
// IR-NEXT:         write<ptr<vla<i32, %[[VALUE16]]>>>(%[[VALUE_q]], pointer_cast<ptr<vla<i32, %[[VALUE16]]>>>(read<ptr<vla<i32, %[[VALUE19]]>>>(compound_literal %[[VALUE20:[0-9]+]] [storage=automatic] = null<ptr<vla<i32, %[[VALUE19]]>>>)));
// IR-NEXT:         let %[[VALUE_block:[0-9]+]] block: block<fn(i32, ptr<array<i32, incomplete>>) -> i32> [storage=automatic] = pointer_cast<block<fn(i32, ptr<array<i32, incomplete>>) -> i32>>(block_literal<block<fn(i32, ptr<vla<i32, *>>) -> i32>, %[[VALUE21:[0-9]+]], captures=[]>);
// IR-NEXT:         block_fn %[[VALUE21]](%[[VALUE_m:[0-9]+]] m: i32, %[[VALUE_b:[0-9]+]] b: ptr<vla<i32, %[[VALUE22:[0-9]+]]>>) -> i32 {
// IR-NEXT:             let %[[VALUE23:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_m]]);
// IR-NEXT:             let %[[VALUE24:[0-9]+]]: i32 [synthetic] = add<i32>(read<i32>(%[[VALUE23]]), const<i32>(1));
// IR-NEXT:             write<i32>(%[[VALUE_m]], read<i32>(%[[VALUE24]]));
// IR-NEXT:             let %[[VALUE22]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE23]]))) [c="__size_t"];
// IR-NEXT:             return read<i32>(%[[VALUE_m]]);
// IR-NEXT:         }
// IR-NEXT:         return add<i32>(add<i32>(reinterpret<i32>(truncate<u32>(add<u64>(add<u64>(mul<u64>(read<u64>(%[[VALUE6]]) [c="__size_t"], const<u64>(4) [c="__size_t"]) [c="__size_t"], mul<u64>(read<u64>(%[[VALUE9]]) [c="__size_t"], const<u64>(4) [c="__size_t"]) [c="__size_t"]) [c="__size_t"], mul<u64>(read<u64>(%[[VALUE0]]) [c="__size_t"], const<u64>(4) [c="__size_t"]) [c="__size_t"]) [c="__size_t"])), call<i32>(read<block<fn(i32, ptr<array<i32, incomplete>>) -> i32>>(%[[VALUE_block]]), read<i32>(%[[VALUE_n_3]]), pointer_cast<ptr<array<i32, incomplete>>>(read<ptr<vla<i32, %[[VALUE14]]>>>(%[[VALUE_p]]) [c="typeof((cast)0)"]))), from_bool<i32>(ne<ptr<vla<i32, %[[VALUE16]]>>>(read<ptr<vla<i32, %[[VALUE16]]>>>(%[[VALUE_q]]), null<ptr<vla<i32, %[[VALUE16]]>>>)));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     decl {
// HIR-NEXT:         fn %2 @unevaluated(%0 n: "int", %1 a: "int (*)[*]"): "int(int, int (*)[*])" [linkage=external];
// HIR-NEXT:     }
// HIR-NEXT:     fn %3 @evaluated(%4 n: "int", %5 a: "int (*)[*]" [extent %17 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:         update<"int", op="+", computation="int">(var<"int", lvalue>(%4)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:     )]): "int(int, int (*)[*])" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"int", op="+">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         load<"int">(var<"int", lvalue>(%4))
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         cast<"int">(
// HIR-NEXT:                             convert<"int", kind=cast.arithmetic, reason=explicit>(
// HIR-NEXT:                                 vla_size<"__size_t" aka "unsigned long", of="int[*]">(
// HIR-NEXT:                                     deref<"int[*]", lvalue>(
// HIR-NEXT:                                         load<"int (*)[*]">(var<"int (*)[*]", lvalue>(%5))
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %6 @locals(%7 n: "int"): "int(int)" [linkage=external] [local_types=0..1] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %8 first: "int[*]" [storage=automatic] [definition] [extent %18 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                 update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:             )];
// HIR-NEXT:             object %9 second: "int[*]" [storage=automatic] [definition] [extent %19 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                 update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:             )];
// HIR-NEXT:         }
// HIR-NEXT:         decl [class=typedef] {
// HIR-NEXT:             typedef !0 row = "int[*]" [extent %20 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                 update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:             )];
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %11 r: "row" aka "int[*]" [storage=automatic] [definition];
// HIR-NEXT:         }
// HIR-NEXT:         decl [evaluate cast<"int (*)[*]">(
// HIR-NEXT:             convert<"int (*)[*]", kind=cast.null_pointer, reason=explicit>(const<"int">(0))
// HIR-NEXT:         ) [extent %21 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:             update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:         )]] {
// HIR-NEXT:             object %12 p: "typeof((cast)0)" aka "int (*)[*]" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"typeof((cast)0)" aka "int (*)[*]", kind=cast.null_pointer, reason=assign>(
// HIR-NEXT:                     const<"int">(0)
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %13 q: "int (*)[*]" [storage=automatic] [definition] [extent %22 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                 load<"int">(var<"int", lvalue>(%7))
// HIR-NEXT:             )] = init {
// HIR-NEXT:                 write $ = convert<"int (*)[*]", kind=cast.pointer, reason=assign>(
// HIR-NEXT:                     load<"int (*)[*]">(
// HIR-NEXT:                         compound_literal<"int (*)[*]", lvalue> [storage=automatic] [extent %23 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                             update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:                         )] init {
// HIR-NEXT:                             write $ = convert<"int (*)[*]", kind=cast.null_pointer, reason=assign>(
// HIR-NEXT:                                 const<"int">(0)
// HIR-NEXT:                             );
// HIR-NEXT:                         }
// HIR-NEXT:                     )
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %14 block: "int (^)(int, int (*)[])" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"int (^)(int, int (*)[])", kind=cast.pointer, reason=assign>(
// HIR-NEXT:                     block<"int (^)(int, int (*)[*])", signature="int(int, int (*)[*])">(%15 m: "int", %16 b: "int (*)[*]" [extent %24 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:                         update<"int", op="+", computation="int">(var<"int", lvalue>(%15)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>]
// HIR-NEXT:                     )]) {
// HIR-NEXT:                         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:                             load<"int">(var<"int", lvalue>(%15))
// HIR-NEXT:                         );
// HIR-NEXT:                     }
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"int", op="+">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="+">(
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     cast<"int">(
// HIR-NEXT:                                         convert<"int", kind=cast.arithmetic, reason=explicit>(
// HIR-NEXT:                                             binary<"__size_t" aka "unsigned long", op="+">(
// HIR-NEXT:                                                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                                         binary<"__size_t" aka "unsigned long", op="+">(
// HIR-NEXT:                                                             convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                                                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                                                     vla_size<"__size_t" aka "unsigned long", of="int[*]">(
// HIR-NEXT:                                                                         var<"int[*]", lvalue>(%8)
// HIR-NEXT:                                                                     )
// HIR-NEXT:                                                                 )
// HIR-NEXT:                                                             ),
// HIR-NEXT:                                                             convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                                                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                                                     vla_size<"__size_t" aka "unsigned long", of="int[*]">(
// HIR-NEXT:                                                                         var<"int[*]", lvalue>(%9)
// HIR-NEXT:                                                                     )
// HIR-NEXT:                                                                 )
// HIR-NEXT:                                                             )
// HIR-NEXT:                                                         )
// HIR-NEXT:                                                     )
// HIR-NEXT:                                                 ),
// HIR-NEXT:                                                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                                         vla_size<"__size_t" aka "unsigned long", of="row" aka "int[*]">(
// HIR-NEXT:                                                             var<"row" aka "int[*]", lvalue>(%11)
// HIR-NEXT:                                                         )
// HIR-NEXT:                                                     )
// HIR-NEXT:                                                 )
// HIR-NEXT:                                             )
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     call<"int", signature="int(int, int (*)[])">(
// HIR-NEXT:                                         load<"int (^)(int, int (*)[])">(
// HIR-NEXT:                                             var<"int (^)(int, int (*)[])", lvalue>(%14)
// HIR-NEXT:                                         ),
// HIR-NEXT:                                         convert<"int", kind=cast.identity, reason=arg>(
// HIR-NEXT:                                             load<"int">(var<"int", lvalue>(%7))
// HIR-NEXT:                                         ),
// HIR-NEXT:                                         convert<"int (*)[]", kind=cast.pointer, reason=arg>(
// HIR-NEXT:                                             load<"typeof((cast)0)" aka "int (*)[*]">(
// HIR-NEXT:                                                 var<"typeof((cast)0)" aka "int (*)[*]", lvalue>(%12)
// HIR-NEXT:                                             )
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="!=">(
// HIR-NEXT:                             convert<"int (*)[*]", kind=cast.pointer, reason=usual_arith>(
// HIR-NEXT:                                 load<"int (*)[*]">(var<"int (*)[*]", lvalue>(%13))
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int (*)[*]", kind=cast.null_pointer, reason=usual_arith>(
// HIR-NEXT:                                 const<"int">(0)
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
