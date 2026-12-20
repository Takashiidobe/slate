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
// HIR: hir
// HIR-NEXT:   Declaration
// HIR-NEXT:     DeclGroup None
// HIR-NEXT:       Decl unevaluated
// HIR-NEXT:         Function %2 "int(int, int (*)[*])" redeclared="int(int, int (*)[*])"
// HIR-NEXT:           Declared External
// HIR-NEXT:             Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:           Prototype variadic=false
// HIR-NEXT:             Parameter %0 n "int" register=false
// HIR-NEXT:             Parameter %1 a "int (*)[*]" register=false
// HIR-NEXT:   Function
// HIR-NEXT:     Header %3 evaluated "int(int, int (*)[*])" redeclared="int(int, int (*)[*])" None External
// HIR-NEXT:       Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:       Prototype variadic=false
// HIR-NEXT:         Parameter %4 n "int" register=false
// HIR-NEXT:         Parameter %5 a "int (*)[*]" register=false
// HIR-NEXT:           Extent %17
// HIR-NEXT:             Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:               Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                 Var %4 : "int" LValue
// HIR-NEXT:                 old Arithmetic Promotion -> "int"
// HIR-NEXT:                 old Arithmetic UsualArith -> "int"
// HIR-NEXT:                 right Arithmetic Promotion -> "int"
// HIR-NEXT:                 right Arithmetic UsualArith -> "int"
// HIR-NEXT:                 back Cast(Identity) Assign -> "int"
// HIR-NEXT:     Body local_types=0..0
// HIR-NEXT:       Return
// HIR-NEXT:         Convert Cast(Identity) Return -> "int" : "int" RValue
// HIR-NEXT:           Binary Add : "int" RValue
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                 Load : "int" RValue
// HIR-NEXT:                   Var %4 : "int" LValue
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                 Cast : "int" RValue
// HIR-NEXT:                   Convert Cast(Arithmetic) Explicit -> "int" : "int" RValue
// HIR-NEXT:                     VlaSize Size "int[*]" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                       Deref : "int[*]" LValue
// HIR-NEXT:                         Load : "int (*)[*]" RValue
// HIR-NEXT:                           Var %5 : "int (*)[*]" LValue
// HIR-NEXT:   Function
// HIR-NEXT:     Header %6 locals "int(int)" redeclared="int(int)" None External
// HIR-NEXT:       Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:       Prototype variadic=false
// HIR-NEXT:         Parameter %7 n "int" register=false
// HIR-NEXT:     Body local_types=0..1
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl first
// HIR-NEXT:             Extent %18
// HIR-NEXT:               Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                 Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                   Var %7 : "int" LValue
// HIR-NEXT:                   old Arithmetic Promotion -> "int"
// HIR-NEXT:                   old Arithmetic UsualArith -> "int"
// HIR-NEXT:                   right Arithmetic Promotion -> "int"
// HIR-NEXT:                   right Arithmetic UsualArith -> "int"
// HIR-NEXT:                   back Cast(Identity) Assign -> "int"
// HIR-NEXT:             Object %8 "int[*]" merged="int[*]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               NoInitializer
// HIR-NEXT:           Decl second
// HIR-NEXT:             Extent %19
// HIR-NEXT:               Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                 Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                   Var %7 : "int" LValue
// HIR-NEXT:                   old Arithmetic Promotion -> "int"
// HIR-NEXT:                   old Arithmetic UsualArith -> "int"
// HIR-NEXT:                   right Arithmetic Promotion -> "int"
// HIR-NEXT:                   right Arithmetic UsualArith -> "int"
// HIR-NEXT:                   back Cast(Identity) Assign -> "int"
// HIR-NEXT:             Object %9 "int[*]" merged="int[*]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               NoInitializer
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup Typedef
// HIR-NEXT:           Decl row
// HIR-NEXT:             Extent %20
// HIR-NEXT:               Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                 Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                   Var %7 : "int" LValue
// HIR-NEXT:                   old Arithmetic Promotion -> "int"
// HIR-NEXT:                   old Arithmetic UsualArith -> "int"
// HIR-NEXT:                   right Arithmetic Promotion -> "int"
// HIR-NEXT:                   right Arithmetic UsualArith -> "int"
// HIR-NEXT:                   back Cast(Identity) Assign -> "int"
// HIR-NEXT:             Typedef 0 "int[*]"
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl r
// HIR-NEXT:             Object %11 "row"="int[*]" merged="row"="int[*]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               NoInitializer
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Operand
// HIR-NEXT:             Cast : "int (*)[*]" RValue
// HIR-NEXT:               Extent %21
// HIR-NEXT:                 Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                   Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                     Var %7 : "int" LValue
// HIR-NEXT:                     old Arithmetic Promotion -> "int"
// HIR-NEXT:                     old Arithmetic UsualArith -> "int"
// HIR-NEXT:                     right Arithmetic Promotion -> "int"
// HIR-NEXT:                     right Arithmetic UsualArith -> "int"
// HIR-NEXT:                     back Cast(Identity) Assign -> "int"
// HIR-NEXT:               Convert Cast(NullPointer) Explicit -> "int (*)[*]" : "int (*)[*]" RValue
// HIR-NEXT:                 Constant const<i32>(0) : "int" RValue
// HIR-NEXT:           Decl p
// HIR-NEXT:             Object %12 "typeof((cast)0)"="int (*)[*]" merged="typeof((cast)0)"="int (*)[*]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               InitializerPlan
// HIR-NEXT:                 Write $
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(NullPointer) Assign -> "typeof((cast)0)"="int (*)[*]" : "typeof((cast)0)"="int (*)[*]" RValue
// HIR-NEXT:                       Constant const<i32>(0) : "int" RValue
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl q
// HIR-NEXT:             Extent %22
// HIR-NEXT:               Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                 Load : "int" RValue
// HIR-NEXT:                   Var %7 : "int" LValue
// HIR-NEXT:             Object %13 "int (*)[*]" merged="int (*)[*]" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               InitializerPlan
// HIR-NEXT:                 Write $
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Pointer) Assign -> "int (*)[*]" : "int (*)[*]" RValue
// HIR-NEXT:                       Load : "int (*)[*]" RValue
// HIR-NEXT:                         CompoundLiteral Automatic register=false align=None : "int (*)[*]" LValue
// HIR-NEXT:                           Extent %23
// HIR-NEXT:                             Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                               Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                                 Var %7 : "int" LValue
// HIR-NEXT:                                 old Arithmetic Promotion -> "int"
// HIR-NEXT:                                 old Arithmetic UsualArith -> "int"
// HIR-NEXT:                                 right Arithmetic Promotion -> "int"
// HIR-NEXT:                                 right Arithmetic UsualArith -> "int"
// HIR-NEXT:                                 back Cast(Identity) Assign -> "int"
// HIR-NEXT:                           InitializerPlan
// HIR-NEXT:                             Write $
// HIR-NEXT:                               Element
// HIR-NEXT:                                 Convert Cast(NullPointer) Assign -> "int (*)[*]" : "int (*)[*]" RValue
// HIR-NEXT:                                   Constant const<i32>(0) : "int" RValue
// HIR-NEXT:       Declaration
// HIR-NEXT:         DeclGroup None
// HIR-NEXT:           Decl block
// HIR-NEXT:             Object %14 "int (^)(int, int (*)[])" merged="int (^)(int, int (*)[])" Automatic linkage=None definition=true constexpr=false register=false
// HIR-NEXT:               InitializerPlan
// HIR-NEXT:                 Write $
// HIR-NEXT:                   Element
// HIR-NEXT:                     Convert Cast(Pointer) Assign -> "int (^)(int, int (*)[])" : "int (^)(int, int (*)[])" RValue
// HIR-NEXT:                       BlockLiteral "int(int, int (*)[*])" outer=[] : "int (^)(int, int (*)[*])" RValue
// HIR-NEXT:                         Prototype variadic=false
// HIR-NEXT:                           Parameter %15 m "int" register=false
// HIR-NEXT:                           Parameter %16 b "int (*)[*]" register=false
// HIR-NEXT:                             Extent %24
// HIR-NEXT:                               Convert Cast(Arithmetic) Assign -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                 Update Add postfix=true computation="int" stored_bits=None : "int" RValue
// HIR-NEXT:                                   Var %15 : "int" LValue
// HIR-NEXT:                                   old Arithmetic Promotion -> "int"
// HIR-NEXT:                                   old Arithmetic UsualArith -> "int"
// HIR-NEXT:                                   right Arithmetic Promotion -> "int"
// HIR-NEXT:                                   right Arithmetic UsualArith -> "int"
// HIR-NEXT:                                   back Cast(Identity) Assign -> "int"
// HIR-NEXT:                         Body
// HIR-NEXT:                           Return
// HIR-NEXT:                             Convert Cast(Identity) Return -> "int" : "int" RValue
// HIR-NEXT:                               Load : "int" RValue
// HIR-NEXT:                                 Var %15 : "int" LValue
// HIR-NEXT:       Return
// HIR-NEXT:         Convert Cast(Identity) Return -> "int" : "int" RValue
// HIR-NEXT:           Binary Add : "int" RValue
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                 Binary Add : "int" RValue
// HIR-NEXT:                   Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:                     Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                       Cast : "int" RValue
// HIR-NEXT:                         Convert Cast(Arithmetic) Explicit -> "int" : "int" RValue
// HIR-NEXT:                           Binary Add : "__size_t"="unsigned long" RValue
// HIR-NEXT:                             Convert Arithmetic UsualArith -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                               Convert Arithmetic Promotion -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                 Binary Add : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                   Convert Arithmetic UsualArith -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                     Convert Arithmetic Promotion -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                       VlaSize Size "int[*]" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                         Var %8 : "int[*]" LValue
// HIR-NEXT:                                   Convert Arithmetic UsualArith -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                     Convert Arithmetic Promotion -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                       VlaSize Size "int[*]" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                         Var %9 : "int[*]" LValue
// HIR-NEXT:                             Convert Arithmetic UsualArith -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                               Convert Arithmetic Promotion -> "__size_t"="unsigned long" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                 VlaSize Size "row"="int[*]" : "__size_t"="unsigned long" RValue
// HIR-NEXT:                                   Var %11 : "row"="int[*]" LValue
// HIR-NEXT:                   Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:                     Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                       Call indirect "int(int, int (*)[])" : "int" RValue
// HIR-NEXT:                         Callee
// HIR-NEXT:                           Load : "int (^)(int, int (*)[])" RValue
// HIR-NEXT:                             Var %14 : "int (^)(int, int (*)[])" LValue
// HIR-NEXT:                         Convert Cast(Identity) Arg -> "int" : "int" RValue
// HIR-NEXT:                           Load : "int" RValue
// HIR-NEXT:                             Var %7 : "int" LValue
// HIR-NEXT:                         Convert Cast(Pointer) Arg -> "int (*)[]" : "int (*)[]" RValue
// HIR-NEXT:                           Load : "typeof((cast)0)"="int (*)[*]" RValue
// HIR-NEXT:                             Var %12 : "typeof((cast)0)"="int (*)[*]" LValue
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue
// HIR-NEXT:                 Binary NotEqual : "int" RValue
// HIR-NEXT:                   Convert Cast(Pointer) UsualArith -> "int (*)[*]" : "int (*)[*]" RValue
// HIR-NEXT:                     Load : "int (*)[*]" RValue
// HIR-NEXT:                       Var %13 : "int (*)[*]" LValue
// HIR-NEXT:                   Convert Cast(NullPointer) UsualArith -> "int (*)[*]" : "int (*)[*]" RValue
// HIR-NEXT:                     Constant const<i32>(0) : "int" RValue
// SLATE-FILECHECK-END HIR
