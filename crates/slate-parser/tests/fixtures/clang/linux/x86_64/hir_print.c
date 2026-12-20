#pragma pack(push, 1)
struct flags { unsigned bits : 3; };
#pragma pack(pop)

static unsigned bump(struct flags *f, unsigned *p) {
    f->bits += __atomic_fetch_add(p, 1, __ATOMIC_RELAXED);
    return f->bits ?: sizeof(*f);
}

// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-ARGS -std=gnu17 --dump-hir

// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     pragma pack push [align=1];
// HIR-NEXT:     decl [tag=!0] [definition];
// HIR-NEXT:     pragma pack pop;
// HIR-NEXT:     fn %1 @bump(%2 f: "struct flags *", %3 p: "unsigned int *"): "unsigned int(struct flags *, unsigned int *)" [class=static] [linkage=internal] {
// HIR-NEXT:         update<"unsigned int", op="+", computation="unsigned int">(field<"unsigned int", lvalue, path=[0]>(
// HIR-NEXT:             deref<"struct flags", lvalue>(load<"struct flags *">(var<"struct flags *", lvalue>(%2)))
// HIR-NEXT:         ) [width=3], builtin<"unsigned int">(@atomic.fetch_add.bytes, var<"unsigned int *", lvalue>(%3), convert<"unsigned int", kind=cast.arithmetic, reason=arg>(
// HIR-NEXT:             const<"int">(1)
// HIR-NEXT:         ), const<"int">(0)) [c_builtin="__atomic_fetch_add"]) [stored_bits=3] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=promotion>, arithmetic<"unsigned int", reason=usual_arith>] [right=arithmetic<"unsigned int", reason=promotion>, arithmetic<"unsigned int", reason=usual_arith>] [back=cast.identity<"unsigned int", reason=assign>];
// HIR-NEXT:         return convert<"unsigned int", kind=cast.arithmetic, reason=return>(select<"__size_t" aka "unsigned long">(load<"int">(
// HIR-NEXT:             field<"unsigned int", lvalue, path=[0]>(deref<"struct flags", lvalue>(load<"struct flags *">(
// HIR-NEXT:                 var<"struct flags *", lvalue>(%2)
// HIR-NEXT:             ))) [width=3]
// HIR-NEXT:         ), shared [steps=arithmetic<"int", reason=promotion>, arithmetic<"__size_t" aka "unsigned long", reason=usual_arith>], convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:             convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(layout<"__size_t" aka "unsigned long">(sizeof("struct flags") = 1))
// HIR-NEXT:         )));
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
