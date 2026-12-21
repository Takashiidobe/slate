int outer(int n) {
    int bias = 3;
    int sum(int len; int values[len], int len) {
        int total = bias;
        for (int i = 0; i < len; i++)
            total += values[i];
        return total;
    }
    int values[4] = {1, 2, 3, n};
    return sum(values, 4);
}

// SLATE-FILECHECK-DEFINES IR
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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     fn %[[VALUE_outer:[0-9]+]] @outer(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_bias:[0-9]+]] bias: i32 [storage=automatic] = const<i32>(3);
// IR-NEXT:         nested_fn %[[VALUE_sum:[0-9]+]] @sum(%[[VALUE_values:[0-9]+]] values: ptr<i32> [array=%[[VALUE0:[0-9]+]]], %[[VALUE_len:[0-9]+]] len: i32) -> i32 [captures=%[[VALUE_bias]]: i32] {
// IR-NEXT:             let %[[VALUE0]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_len]]))) [c="__size_t"];
// IR-NEXT:             let %[[VALUE_total:[0-9]+]] total: i32 [storage=automatic] = read<i32>(%[[VALUE_bias]]);
// IR-NEXT:             for %[[VALUE1:[0-9]+]]
// IR-NEXT:                 init:
// IR-NEXT:                     let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:                 condition: lt<i32>(read<i32>(%[[VALUE_i]]), read<i32>(%[[VALUE_len]]))
// IR-NEXT:                 increment: {
// IR-NEXT:                     update<i32, result=new>(%[[VALUE_i]], add<i32>(old<i32>, const<i32>(1)));
// IR-NEXT:                     yield void;
// IR-NEXT:                 }
// IR-NEXT:                 body:
// IR-NEXT:                     update<i32, result=new>(%[[VALUE_total]], add<i32>(old<i32>, read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(read<ptr<i32>>(%[[VALUE_values]]), read<i32>(%[[VALUE_i]]))))));
// IR-NEXT:             return read<i32>(%[[VALUE_total]]);
// IR-NEXT:         }
// IR-NEXT:         let %[[VALUE_values_2:[0-9]+]] values: array<i32, 4> [storage=automatic] [align=16] = aggregate<array<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = read<i32>(%[[VALUE_n]]));
// IR-NEXT:         return call<i32>(%[[VALUE_sum]], array_decay<ptr<i32>, length=Some(4)>(%[[VALUE_values_2]]), const<i32>(4));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     fn %0 @outer(%1 n: "int"): "int(int)" [linkage=external] {
// HIR-NEXT:         nested_scope %3 = %3..%8 [references=%4, %2, %7, %6, %5];
// HIR-NEXT:         decl {
// HIR-NEXT:             object %2 bias: "int" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"int", kind=cast.identity, reason=assign>(const<"int">(3));
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         nested fn %3 @sum(forward %4: "int"; %5 values: "int[*]" [extent %9 = convert<"__size_t" aka "unsigned long", kind=cast.arithmetic, reason=assign>(
// HIR-NEXT:             load<"int">(var<"int", lvalue>(%4))
// HIR-NEXT:         )], %4 len: "int"): "int(int[*], int)" aka "int(int *, int)" [linkage=internal] {
// HIR-NEXT:             decl {
// HIR-NEXT:                 object %6 total: "int" [storage=automatic] [definition] = init {
// HIR-NEXT:                     write $ = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                         load<"int">(var<"int", lvalue>(%2))
// HIR-NEXT:                     );
// HIR-NEXT:                 };
// HIR-NEXT:             }
// HIR-NEXT:             for %10 {
// HIR-NEXT:                 init {
// HIR-NEXT:                     decl {
// HIR-NEXT:                         object %7 i: "int" [storage=automatic] [definition] = init {
// HIR-NEXT:                             write $ = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                                 const<"int">(0)
// HIR-NEXT:                             );
// HIR-NEXT:                         };
// HIR-NEXT:                     }
// HIR-NEXT:                 }
// HIR-NEXT:                 condition binary<"int", op="<">(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                         convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                             load<"int">(var<"int", lvalue>(%7))
// HIR-NEXT:                         )
// HIR-NEXT:                     ),
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                         convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                             load<"int">(var<"int", lvalue>(%4))
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 );
// HIR-NEXT:                 increment update<"int", op="+", computation="int">(var<"int", lvalue>(%7)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>];
// HIR-NEXT:                 body {
// HIR-NEXT:                     update<"int", op="+", computation="int">(
// HIR-NEXT:                         var<"int", lvalue>(%6),
// HIR-NEXT:                         load<"int">(
// HIR-NEXT:                             deref<"int", lvalue>(
// HIR-NEXT:                                 offset<"int *">(
// HIR-NEXT:                                     load<"int *">(var<"int *", lvalue>(%5)),
// HIR-NEXT:                                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                         load<"int">(var<"int", lvalue>(%7))
// HIR-NEXT:                                     )
// HIR-NEXT:                                 ) [subscript]
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     ) [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>];
// HIR-NEXT:                 }
// HIR-NEXT:             }
// HIR-NEXT:             return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:                 load<"int">(var<"int", lvalue>(%6))
// HIR-NEXT:             );
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %8 values: "int[4]" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = braced<"int[4]">;
// HIR-NEXT:                 write $.index0<"int"> = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     const<"int">(1)
// HIR-NEXT:                 );
// HIR-NEXT:                 write $.index1<"int"> = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     const<"int">(2)
// HIR-NEXT:                 );
// HIR-NEXT:                 write $.index2<"int"> = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     const<"int">(3)
// HIR-NEXT:                 );
// HIR-NEXT:                 write $.index3<"int"> = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     load<"int">(var<"int", lvalue>(%1))
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             call<"int", signature="int(int[*], int)" aka "int(int *, int)">(
// HIR-NEXT:                 %3,
// HIR-NEXT:                 convert<"int *", kind=cast.identity, reason=arg>(
// HIR-NEXT:                     decay<"int *">(var<"int[4]", lvalue>(%8))
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=cast.identity, reason=arg>(const<"int">(4))
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
