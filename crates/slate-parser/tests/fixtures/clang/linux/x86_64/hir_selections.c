#define PICK(x) _Generic((x), short: (x), default: 42)
long selected(short x) {
    if (x)
        return PICK(x);
    return __builtin_choose_expr(1, x + 3, 99);
}

// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-ARGS --dump-hir --show-spans

// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     fn %0 @selected(%1 x: "short" @7:69+7): "long(short)" [linkage=external] @7:55+109 {
// HIR-NEXT:         if load<"short">(var<"short", lvalue>(%1) @7:88+1) @7:88+1 @7:84+30 {
// HIR-NEXT:             return convert<"long", kind=cast.arithmetic, reason=return>(
// HIR-NEXT:                 load<"short">(var<"short", lvalue>(%1) @7:111+1) @7:16+38 expanded@7:106+6
// HIR-NEXT:             ) @7:16+38 expanded@7:106+6 @7:99+15;
// HIR-NEXT:         }
// HIR-NEXT:         return convert<"long", kind=cast.arithmetic, reason=return>(
// HIR-NEXT:             binary<"int", op="+">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         load<"short">(var<"short", lvalue>(%1) @7:151+1) @7:151+1
// HIR-NEXT:                     ) @7:151+1
// HIR-NEXT:                 ) @7:151+1,
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(const<"int">(3) @7:155+1) @7:155+1
// HIR-NEXT:                 ) @7:155+1
// HIR-NEXT:             ) @7:151+5
// HIR-NEXT:         ) @7:126+35 @7:119+43;
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
