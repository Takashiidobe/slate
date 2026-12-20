#pragma pack(push, 1)
struct flags { unsigned bits : 3; };
#pragma pack(pop)

static unsigned bump(struct flags *f, unsigned *p) {
    f->bits += __atomic_fetch_add(p, 1, __ATOMIC_RELAXED);
    return f->bits ?: sizeof(*f);
}

#pragma weak spare
#pragma GCC visibility push(hidden)
struct cell { int lanes[4]; int tail; };
int combine(int, int);
int spare(void) { return 0; }
#pragma GCC visibility pop

float reduce(int *p, struct cell *c, int n) {
    const char *label = "sum\n";
    float scale = 1.5f;
    double bias = 0.1;
    for (int i = 0; i < n; i++)
        p[i] += combine(i, n);
    asm volatile("" : [out] "=r"(n) : "0"(n) : "memory");
    int line = __builtin_LINE();
    (void)__builtin_offsetof(struct cell, lanes[n]);
    return n ? scale : (float)bias + c->lanes[1];
}

// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-ARGS -std=gnu17 --dump-hir

// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     pragma pack push [align=1];
// HIR-NEXT:     decl [tag=!0] [definition];
// HIR-NEXT:     pragma pack pop;
// HIR-NEXT:     fn %1 @bump(%2 f: "struct flags *", %3 p: "unsigned int *"): "unsigned int(struct flags *, unsigned int *)" [class=static] [linkage=internal] {
// HIR-NEXT:         update<"unsigned int", op="+", computation="unsigned int">(
// HIR-NEXT:             field<"unsigned int", lvalue, path=[0]>(
// HIR-NEXT:                 deref<"struct flags", lvalue>(
// HIR-NEXT:                     load<"struct flags *">(var<"struct flags *", lvalue>(%2))
// HIR-NEXT:                 )
// HIR-NEXT:             ) [width=3],
// HIR-NEXT:             builtin<"unsigned int">(
// HIR-NEXT:                 @atomic.fetch_add.bytes,
// HIR-NEXT:                 var<"unsigned int *", lvalue>(%3),
// HIR-NEXT:                 convert<"unsigned int", kind=cast.arithmetic, reason=arg>(const<"int">(1)),
// HIR-NEXT:                 const<"int">(0)
// HIR-NEXT:             ) [c_builtin="__atomic_fetch_add"]
// HIR-NEXT:         ) [stored_bits=3] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=promotion>, arithmetic<"unsigned int", reason=usual_arith>] [right=arithmetic<"unsigned int", reason=promotion>, arithmetic<"unsigned int", reason=usual_arith>] [back=cast.identity<"unsigned int", reason=assign>];
// HIR-NEXT:         return convert<"unsigned int", kind=cast.arithmetic, reason=return>(
// HIR-NEXT:             select<"__size_t" aka "unsigned long">(
// HIR-NEXT:                 load<"int">(
// HIR-NEXT:                     field<"unsigned int", lvalue, path=[0]>(
// HIR-NEXT:                         deref<"struct flags", lvalue>(
// HIR-NEXT:                             load<"struct flags *">(var<"struct flags *", lvalue>(%2))
// HIR-NEXT:                         )
// HIR-NEXT:                     ) [width=3]
// HIR-NEXT:                 ),
// HIR-NEXT:                 shared [steps=arithmetic<"int", reason=promotion>, arithmetic<"__size_t" aka "unsigned long", reason=usual_arith>],
// HIR-NEXT:                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         layout<"__size_t" aka "unsigned long">(sizeof("struct flags") = 1)
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     pragma weak "spare";
// HIR-NEXT:     pragma visibility push [value="hidden"];
// HIR-NEXT:     decl [tag=!1] [definition];
// HIR-NEXT:     decl {
// HIR-NEXT:         fn %5 @combine(_: "int", _: "int"): "int(int, int)" [linkage=external];
// HIR-NEXT:     }
// HIR-NEXT:     fn %6 @spare(): "int(void)" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(const<"int">(0));
// HIR-NEXT:     }
// HIR-NEXT:     pragma visibility pop;
// HIR-NEXT:     fn %7 @reduce(%8 p: "int *", %9 c: "struct cell *", %10 n: "int"): "float(int *, struct cell *, int)" [linkage=external] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %11 label: "const char *" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"const char *", kind=cast.pointer, reason=assign>(
// HIR-NEXT:                     decay<"char *">(string<"char[5]", lvalue>("sum\n\0"))
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %12 scale: "float" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"float", kind=cast.identity, reason=assign>(const<"float">(1.5));
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %13 bias: "double" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"double", kind=cast.identity, reason=assign>(const<"double">(0.1));
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         for %16 {
// HIR-NEXT:             init {
// HIR-NEXT:                 decl {
// HIR-NEXT:                     object %14 i: "int" [storage=automatic] [definition] = init {
// HIR-NEXT:                         write $ = convert<"int", kind=cast.identity, reason=assign>(const<"int">(0));
// HIR-NEXT:                     };
// HIR-NEXT:                 }
// HIR-NEXT:             }
// HIR-NEXT:             condition binary<"int", op="<">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         load<"int">(var<"int", lvalue>(%14))
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         load<"int">(var<"int", lvalue>(%10))
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             );
// HIR-NEXT:             increment update<"int", op="+", computation="int">(var<"int", lvalue>(%14)) [postfix] [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>];
// HIR-NEXT:             body {
// HIR-NEXT:                 update<"int", op="+", computation="int">(
// HIR-NEXT:                     deref<"int", lvalue>(
// HIR-NEXT:                         offset<"int *">(
// HIR-NEXT:                             load<"int *">(var<"int *", lvalue>(%8)),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                 load<"int">(var<"int", lvalue>(%14))
// HIR-NEXT:                             )
// HIR-NEXT:                         ) [subscript]
// HIR-NEXT:                     ),
// HIR-NEXT:                     call<"int", signature="int(int, int)">(
// HIR-NEXT:                         %5,
// HIR-NEXT:                         convert<"int", kind=cast.identity, reason=arg>(
// HIR-NEXT:                             load<"int">(var<"int", lvalue>(%14))
// HIR-NEXT:                         ),
// HIR-NEXT:                         convert<"int", kind=cast.identity, reason=arg>(
// HIR-NEXT:                             load<"int">(var<"int", lvalue>(%10))
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ) [old=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [right=arithmetic<"int", reason=promotion>, arithmetic<"int", reason=usual_arith>] [back=cast.identity<"int", reason=assign>];
// HIR-NEXT:             }
// HIR-NEXT:         }
// HIR-NEXT:         asm "" [volatile] {
// HIR-NEXT:             out "r" [name="out"] = var<"int", lvalue>(%10);
// HIR-NEXT:             in "0" [tied=0] = load<"int">(var<"int", lvalue>(%10));
// HIR-NEXT:             clobber memory;
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %15 line: "int" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     builtin<"int">(@__builtin_LINE)
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         cast<"void">(
// HIR-NEXT:             offsetof<"__size_t" aka "unsigned long">(
// HIR-NEXT:                 "@type1.lanes[n]",
// HIR-NEXT:                 0,
// HIR-NEXT:                 load<"int">(var<"int", lvalue>(%10)) * 4
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:         return convert<"float", kind=cast.identity, reason=return>(
// HIR-NEXT:             select<"float">(
// HIR-NEXT:                 load<"int">(var<"int", lvalue>(%10)),
// HIR-NEXT:                 convert<"float", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"float", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         load<"float">(var<"float", lvalue>(%12))
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"float", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"float", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"float", op="+">(
// HIR-NEXT:                             convert<"float", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"float", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     cast<"float">(
// HIR-NEXT:                                         convert<"float", kind=cast.arithmetic, reason=explicit>(
// HIR-NEXT:                                             load<"double">(var<"double", lvalue>(%13))
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"float", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     load<"int">(
// HIR-NEXT:                                         deref<"int", lvalue>(
// HIR-NEXT:                                             offset<"int *">(
// HIR-NEXT:                                                 decay<"int *">(
// HIR-NEXT:                                                     field<"int[4]", lvalue, path=[0]>(
// HIR-NEXT:                                                         deref<"struct cell", lvalue>(
// HIR-NEXT:                                                             load<"struct cell *">(
// HIR-NEXT:                                                                 var<"struct cell *", lvalue>(%9)
// HIR-NEXT:                                                             )
// HIR-NEXT:                                                         )
// HIR-NEXT:                                                     )
// HIR-NEXT:                                                 ),
// HIR-NEXT:                                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                                     const<"int">(1)
// HIR-NEXT:                                                 )
// HIR-NEXT:                                             ) [subscript]
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
