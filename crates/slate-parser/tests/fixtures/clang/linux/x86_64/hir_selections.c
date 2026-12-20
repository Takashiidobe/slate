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
// HIR-NEXT:     fn %0 @selected(%1 x: "short" [spelling=[[#FILE0:]]:69+7, expansion={{[0-9]+}}:69+7]): "long(short)" [linkage=external] [spelling={{[0-9]+}}:55+109, expansion={{[0-9]+}}:55+109] {
// HIR-NEXT:         if load<"short">(var<"short", lvalue>(%1) [spelling=[[#FILE0]]:88+1, expansion=[[#FILE0]]:88+1]) [spelling=[[#FILE0]]:88+1, expansion=[[#FILE0]]:88+1] {
// HIR-NEXT:             return convert<"long", kind=cast.arithmetic, reason=return>(load<"short">(var<"short", lvalue>(%1) [spelling=[[#FILE0]]:111+1, expansion=[[#FILE0]]:111+1]) [spelling=[[#FILE0]]:16+38, expansion=[[#FILE0]]:106+6]) [spelling=[[#FILE0]]:16+38, expansion=[[#FILE0]]:106+6] [spelling=[[#FILE0]]:99+15, expansion=[[#FILE0]]:99+15];
// HIR-NEXT:         } [spelling=[[#FILE0]]:84+30, expansion=[[#FILE0]]:84+30];
// HIR-NEXT:         return convert<"long", kind=cast.arithmetic, reason=return>(binary<"int", op="+">(
// HIR-NEXT:             convert<"int", kind=arithmetic, reason=usual_arith>(convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                 load<"short">(var<"short", lvalue>(%1) [spelling=[[#FILE0]]:151+1, expansion=[[#FILE0]]:151+1]) [spelling=[[#FILE0]]:151+1, expansion=[[#FILE0]]:151+1]
// HIR-NEXT:             ) [spelling=[[#FILE0]]:151+1, expansion=[[#FILE0]]:151+1]) [spelling=[[#FILE0]]:151+1, expansion=[[#FILE0]]:151+1],
// HIR-NEXT:             convert<"int", kind=arithmetic, reason=usual_arith>(convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                 const<"int">(3) [spelling=[[#FILE0]]:155+1, expansion=[[#FILE0]]:155+1]
// HIR-NEXT:             ) [spelling=[[#FILE0]]:155+1, expansion=[[#FILE0]]:155+1]) [spelling=[[#FILE0]]:155+1, expansion=[[#FILE0]]:155+1]
// HIR-NEXT:         ) [spelling=[[#FILE0]]:151+5, expansion=[[#FILE0]]:151+5]) [spelling=[[#FILE0]]:126+35, expansion=[[#FILE0]]:126+35] [spelling=[[#FILE0]]:119+43, expansion=[[#FILE0]]:119+43];
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
