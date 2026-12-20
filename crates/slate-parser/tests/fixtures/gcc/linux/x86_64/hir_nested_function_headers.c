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
// HIR: hir
// HIR-NEXT:   Function
// HIR-NEXT:     Header %0 outer "int(int)" redeclared="int(int)" None External
// HIR-NEXT:       Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:       Prototype variadic=false
// HIR-NEXT:         Parameter %1 n "int" register=false
// HIR-NEXT:     Body local_types=0..0
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl bias
// HIR-NEXT:             Object %2 "int" merged="int" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               InitializerPlan
// HIR-NEXT:                 Write $
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                       Constant const<i32>(3) : "int" RValue
// HIR-NEXT:       NestedFunction
// HIR-NEXT:         Header %3 sum "int(int[*], int)"="int(int *, int)" redeclared="int(int[*], int)"="int(int *, int)" None Internal
// HIR-NEXT:           Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:           Prototype variadic=false
// HIR-NEXT:             Forward %4 "int"
// HIR-NEXT:             Parameter %5 values "int[*]" register=false
// HIR-NEXT:               Extent %9
// HIR-NEXT:                 Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                   Load : "int" RValue
// HIR-NEXT:                     Var %4 : "int" LValue
// HIR-NEXT:             Parameter %4 len "int" register=false
// HIR-NEXT:         Body local_types=0..0
// HIR-NEXT:           Declaration
// HIR-NEXT:             DeclGroup None
// HIR-NEXT:               Decl total
// HIR-NEXT:                 Object %6 "int" merged="int" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:                   InitializerPlan
// HIR-NEXT:                     Write $
// HIR-NEXT:                       Element
// HIR-NEXT:                         Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                           Load : "int" RValue
// HIR-NEXT:                             Var %2 : "int" LValue
// HIR-NEXT:           For %10
// HIR-NEXT:             Init
// HIR-NEXT:               Declaration
// HIR-NEXT:                 DeclGroup None
// HIR-NEXT:                   Decl i
// HIR-NEXT:                     Object %7 "int" merged="int" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:                       InitializerPlan
// HIR-NEXT:                         Write $
// HIR-NEXT:                           Element
// HIR-NEXT:                             Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                               Constant const<i32>(0) : "int" RValue
// HIR-NEXT:             Condition
// HIR-NEXT:               Binary Less : "int" RValue
// HIR-NEXT:                 Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:                   Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                     Load : "int" RValue
// HIR-NEXT:                       Var %7 : "int" LValue
// HIR-NEXT:                 Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:                   Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                     Load : "int" RValue
// HIR-NEXT:                       Var %4 : "int" LValue
// HIR-NEXT:             Increment
// HIR-NEXT:               Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                 Var %7 : "int" LValue
// HIR-NEXT:                 old Arithmetic Promotion -> "int"
// HIR-NEXT:                 old Arithmetic UsualArith -> "int"
// HIR-NEXT:                 right Arithmetic Promotion -> "int"
// HIR-NEXT:                 right Arithmetic UsualArith -> "int"
// HIR-NEXT:                 back Cast(Identity) Assign -> "int"
// HIR-NEXT:             Body
// HIR-NEXT:               Expr
// HIR-NEXT:                 Update Add postfix=false computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                   Var %6 : "int" LValue
// HIR-NEXT:                   old Arithmetic Promotion -> "int"
// HIR-NEXT:                   old Arithmetic UsualArith -> "int"
// HIR-NEXT:                   Load : "int" RValue
// HIR-NEXT:                     Deref : "int" LValue
// HIR-NEXT:                       Offset index_first=false negate=false subscript=true : "int *" RValue
// HIR-NEXT:                         Load : "int *" RValue
// HIR-NEXT:                           Var %5 : "int *" LValue
// HIR-NEXT:                         Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                           Load : "int" RValue
// HIR-NEXT:                             Var %7 : "int" LValue
// HIR-NEXT:                   right Arithmetic Promotion -> "int"
// HIR-NEXT:                   right Arithmetic UsualArith -> "int"
// HIR-NEXT:                   back Cast(Identity) Assign -> "int"
// HIR-NEXT:           Return
// HIR-NEXT:             Convert Cast(Identity) Return -> "int" : "int" RValue
// HIR-NEXT:               Load : "int" RValue
// HIR-NEXT:                 Var %6 : "int" LValue
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl values
// HIR-NEXT:             Object %8 "int[4]" merged="int[4]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               InitializerPlan
// HIR-NEXT:                 Write $
// HIR-NEXT:                   Braced "int[4]"
// HIR-NEXT:                 Write $.index0:"int"
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                       Constant const<i32>(1) : "int" RValue
// HIR-NEXT:                 Write $.index1:"int"
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                       Constant const<i32>(2) : "int" RValue
// HIR-NEXT:                 Write $.index2:"int"
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                       Constant const<i32>(3) : "int" RValue
// HIR-NEXT:                 Write $.index3:"int"
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Identity) Assign -> "int" : "int" RValue
// HIR-NEXT:                       Load : "int" RValue
// HIR-NEXT:                         Var %1 : "int" LValue
// HIR-NEXT:       Return
// HIR-NEXT:         Convert Cast(Identity) Return -> "int" : "int" RValue
// HIR-NEXT:           Call %3 "int(int[*], int)"="int(int *, int)" : "int" RValue
// HIR-NEXT:             Convert Cast(Identity) Arg -> "int *" : "int *" RValue
// HIR-NEXT:               Decay : "int *" RValue
// HIR-NEXT:                 Var %8 : "int[4]" LValue
// HIR-NEXT:             Convert Cast(Identity) Arg -> "int" : "int" RValue
// HIR-NEXT:               Constant const<i32>(4) : "int" RValue
// HIR-NEXT:     NestedScope %3 3..8 references=[BindingId(4), BindingId(2), BindingId(7), BindingId(6), BindingId(5)]
// SLATE-FILECHECK-END HIR
