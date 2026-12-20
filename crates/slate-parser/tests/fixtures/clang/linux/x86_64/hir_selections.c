#define PICK(x) _Generic((x), short: (x), default: 42)
long selected(short x) {
    if (x)
        return PICK(x);
    return __builtin_choose_expr(1, x + 3, 99);
}

// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-ARGS --dump-hir --show-spans

// SLATE-FILECHECK-BEGIN HIR
// HIR: hir
// HIR-NEXT:   Function @7:55+109
// HIR-NEXT:     Header %0 selected "long(short)" redeclared="long(short)" None External
// HIR-NEXT:       Facts inline=false noreturn=false extern=false align=None attributes=[]
// HIR-NEXT:       Prototype variadic=false
// HIR-NEXT:         Parameter %1 x "short" register=false @7:69+7
// HIR-NEXT:     Body local_types=0..0
// HIR-NEXT:       If @7:84+30
// HIR-NEXT:         Load : "short" RValue @7:88+1
// HIR-NEXT:           Var %1 : "short" LValue @7:88+1
// HIR-NEXT:         Then
// HIR-NEXT:           Return @7:99+15
// HIR-NEXT:             Convert Cast(Arithmetic) Return -> "long" : "long" RValue @7:16+38 expanded@7:106+6
// HIR-NEXT:               Load : "short" RValue @7:16+38 expanded@7:106+6
// HIR-NEXT:                 Var %1 : "short" LValue @7:111+1
// HIR-NEXT:       Return @7:119+43
// HIR-NEXT:         Convert Cast(Arithmetic) Return -> "long" : "long" RValue @7:126+35
// HIR-NEXT:           Binary Add : "int" RValue @7:151+5
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue @7:151+1
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue @7:151+1
// HIR-NEXT:                 Load : "short" RValue @7:151+1
// HIR-NEXT:                   Var %1 : "short" LValue @7:151+1
// HIR-NEXT:             Convert Arithmetic UsualArith -> "int" : "int" RValue @7:155+1
// HIR-NEXT:               Convert Arithmetic Promotion -> "int" : "int" RValue @7:155+1
// HIR-NEXT:                 Constant const<i32>(3) : "int" RValue @7:155+1
// SLATE-FILECHECK-END HIR
