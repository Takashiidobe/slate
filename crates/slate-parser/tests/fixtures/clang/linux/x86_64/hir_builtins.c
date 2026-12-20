// SLATE-FILECHECK-DEFINES HIR
// SLATE-FILECHECK-ARGS -std=gnu17 --dump-hir

typedef unsigned long size_t;
typedef int v4 __attribute__((vector_size(16)));

struct counted {
  int n;
  int items[] __attribute__((counted_by(n)));
};

int clang_builtins(unsigned x, const char *s) {
  return __builtin_popcount(x) + (int)__builtin_strlen(s) + __builtin_strlen("abc");
}

int folded_constant = __builtin_popcount(7);

int custom_builtins(double d, int a, int b, int *out) {
  return __builtin_isnan(d) + __builtin_add_overflow(a, b, out) +
         __builtin_classify_type(d);
}

int folded_class = __builtin_classify_type(1.0);

const __NSConstantString *cf_string(void) {
  return __builtin___CFStringMakeConstantString("cf");
}

size_t object_sizes(struct counted *p, int i) {
  char buffer[8];
  return __builtin_object_size(buffer, 0) +
         __builtin_dynamic_object_size(&p->items[i], 1);
}

void counted_by_ref(struct counted *p) { *__builtin_counted_by_ref(p->items) = 3; }

v4 shuffles(v4 a, v4 b, v4 mask) {
  v4 lanes = __builtin_shufflevector(a, b, 0, 5, 2, 7);
  return lanes + __builtin_shufflevector(a, mask);
}

int constant_p(int x) {
  return __builtin_constant_p(x) + __builtin_constant_p(3) +
         __builtin_constant_p((x, 1));
}

int atomics(int *p) { return __atomic_load_n(p, __ATOMIC_SEQ_CST); }

void va(int n, ...) {
  __builtin_va_list a, b;
  __builtin_va_start(a, n);
  __builtin_va_copy(b, a);
  __builtin_va_end(b);
  __builtin_va_end(a);
}

void __attribute__((ms_abi)) ms_va(int n, ...) {
  __builtin_ms_va_list a;
  __builtin_ms_va_start(a, n);
  __builtin_ms_va_end(a);
}

int source_location(void) {
  const char *file = __builtin_FILE();
  const char *function = __builtin_FUNCTION();
  return __builtin_LINE() + __builtin_COLUMN() + (file != function);
}

// SLATE-FILECHECK-BEGIN HIR
// HIR: hir {
// HIR-NEXT:     decl [tag=!0] [definition];
// HIR-NEXT:     decl [class=typedef] {
// HIR-NEXT:         typedef !1 __NSConstantString = "struct __NSConstantString_tag";
// HIR-NEXT:     }
// HIR-NEXT:     decl [class=typedef] {
// HIR-NEXT:         typedef !2 size_t = "unsigned long";
// HIR-NEXT:     }
// HIR-NEXT:     decl [class=typedef] {
// HIR-NEXT:         typedef !3 v4 = "int __attribute__((vector_size(16)))";
// HIR-NEXT:     }
// HIR-NEXT:     decl [tag=!4] [definition];
// HIR-NEXT:     fn %5 @clang_builtins(%6 x: "unsigned int", %7 s: "const char *"): "int(unsigned int, const char *)" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.arithmetic, reason=return>(
// HIR-NEXT:             binary<"__size_t" aka "unsigned long", op="+">(
// HIR-NEXT:                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="+">(
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"int", signature="int(unsigned int)">(
// HIR-NEXT:                                         @__builtin_popcount,
// HIR-NEXT:                                         convert<"unsigned int", kind=cast.identity, reason=arg>(
// HIR-NEXT:                                             load<"unsigned int">(var<"unsigned int", lvalue>(%6))
// HIR-NEXT:                                         )
// HIR-NEXT:                                     ) [fold=bit]
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     cast<"int">(
// HIR-NEXT:                                         convert<"int", kind=cast.arithmetic, reason=explicit>(
// HIR-NEXT:                                             builtin<"__size_t" aka "unsigned long", signature="__size_t(const char *)" aka "unsigned long(const char *)">(
// HIR-NEXT:                                                 @__builtin_strlen,
// HIR-NEXT:                                                 convert<"const char *", kind=cast.identity, reason=arg>(
// HIR-NEXT:                                                     load<"const char *">(
// HIR-NEXT:                                                         var<"const char *", lvalue>(%7)
// HIR-NEXT:                                                     )
// HIR-NEXT:                                                 )
// HIR-NEXT:                                             ) [fold=nonliteral]
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         builtin<"__size_t" aka "unsigned long", signature="__size_t(const char *)" aka "unsigned long(const char *)">(
// HIR-NEXT:                             @__builtin_strlen,
// HIR-NEXT:                             convert<"const char *", kind=cast.pointer, reason=arg>(
// HIR-NEXT:                                 decay<"char *">(string<"char[4]", lvalue>("abc\0"))
// HIR-NEXT:                             )
// HIR-NEXT:                         ) [fold=constant] [literal]
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     decl {
// HIR-NEXT:         object %8 folded_constant: "int" [storage=static] [linkage=external] [definition] = init {
// HIR-NEXT:             write $ = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                 builtin<"int", signature="int(unsigned int)">(
// HIR-NEXT:                     @__builtin_popcount,
// HIR-NEXT:                     convert<"unsigned int", kind=cast.arithmetic, reason=arg>(const<"int">(7))
// HIR-NEXT:                 ) [fold=bit]
// HIR-NEXT:             );
// HIR-NEXT:         };
// HIR-NEXT:     }
// HIR-NEXT:     fn %9 @custom_builtins(%10 d: "double", %11 a: "int", %12 b: "int", %13 out: "int *"): "int(double, int, int, int *)" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"int", op="+">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="+">(
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"int">(
// HIR-NEXT:                                         @__builtin_isnan,
// HIR-NEXT:                                         convert<"double", kind=cast.identity, reason=usual_arith>(
// HIR-NEXT:                                             load<"double">(var<"double", lvalue>(%10))
// HIR-NEXT:                                         )
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"_Bool">(
// HIR-NEXT:                                         @__builtin_add_overflow,
// HIR-NEXT:                                         var<"int", lvalue>(%11),
// HIR-NEXT:                                         var<"int", lvalue>(%12),
// HIR-NEXT:                                         var<"int *", lvalue>(%13)
// HIR-NEXT:                                     )
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         builtin<"int">(@__builtin_classify_type, var<"double", lvalue>(%10))
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     decl {
// HIR-NEXT:         object %14 folded_class: "int" [storage=static] [linkage=external] [definition] = init {
// HIR-NEXT:             write $ = convert<"int", kind=cast.identity, reason=assign>(
// HIR-NEXT:                 builtin<"int">(@__builtin_classify_type, const<"double">(1.0))
// HIR-NEXT:             );
// HIR-NEXT:         };
// HIR-NEXT:     }
// HIR-NEXT:     fn %15 @cf_string(): "const __NSConstantString *(void)" aka "const struct __NSConstantString_tag *(void)" [linkage=external] {
// HIR-NEXT:         return convert<"const __NSConstantString *" aka "const struct __NSConstantString_tag *", kind=cast.identity, reason=return>(
// HIR-NEXT:             builtin<"const __NSConstantString *" aka "const struct __NSConstantString_tag *">(
// HIR-NEXT:                 @__builtin___CFStringMakeConstantString,
// HIR-NEXT:                 string<"char[3]", lvalue>("cf\0")
// HIR-NEXT:             ) [cf_string_literal]
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %16 @object_sizes(%17 p: "struct counted *", %18 i: "int"): "size_t(struct counted *, int)" aka "unsigned long(struct counted *, int)" [linkage=external] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %19 buffer: "char[8]" [storage=automatic] [definition];
// HIR-NEXT:         }
// HIR-NEXT:         return convert<"size_t" aka "unsigned long", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"__size_t" aka "unsigned long", op="+">(
// HIR-NEXT:                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         builtin<"__size_t" aka "unsigned long">(
// HIR-NEXT:                             @__builtin_object_size,
// HIR-NEXT:                             var<"char[8]", lvalue>(%19),
// HIR-NEXT:                             const<"int">(0)
// HIR-NEXT:                         ) [object_size=0]
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"__size_t" aka "unsigned long", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         builtin<"__size_t" aka "unsigned long">(
// HIR-NEXT:                             @__builtin_dynamic_object_size,
// HIR-NEXT:                             address_of<"int *">(
// HIR-NEXT:                                 deref<"int", lvalue>(
// HIR-NEXT:                                     offset<"int *">(
// HIR-NEXT:                                         decay<"int *">(
// HIR-NEXT:                                             field<"int[]", lvalue, path=[1]>(
// HIR-NEXT:                                                 deref<"struct counted", lvalue>(
// HIR-NEXT:                                                     load<"struct counted *">(
// HIR-NEXT:                                                         var<"struct counted *", lvalue>(%17)
// HIR-NEXT:                                                     )
// HIR-NEXT:                                                 )
// HIR-NEXT:                                             )
// HIR-NEXT:                                         ),
// HIR-NEXT:                                         convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                             load<"int">(var<"int", lvalue>(%18))
// HIR-NEXT:                                         )
// HIR-NEXT:                                     ) [subscript]
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             const<"int">(1)
// HIR-NEXT:                         ) [object_size=1] [counter=[0]] [member=field<"int[]", lvalue, path=[1]>(
// HIR-NEXT:                             deref<"struct counted", lvalue>(
// HIR-NEXT:                                 load<"struct counted *">(var<"struct counted *", lvalue>(%17))
// HIR-NEXT:                             )
// HIR-NEXT:                         )] [base=deref<"struct counted", lvalue>(
// HIR-NEXT:                             load<"struct counted *">(var<"struct counted *", lvalue>(%17))
// HIR-NEXT:                         )] [index=var<"int", lvalue>(%18)]
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %20 @counted_by_ref(%21 p: "struct counted *"): "void(struct counted *)" [linkage=external] {
// HIR-NEXT:         assign<"int">(
// HIR-NEXT:             deref<"int", lvalue>(
// HIR-NEXT:                 builtin<"int *">(
// HIR-NEXT:                     @__builtin_counted_by_ref,
// HIR-NEXT:                     field<"int[]", lvalue, path=[1]>(
// HIR-NEXT:                         deref<"struct counted", lvalue>(
// HIR-NEXT:                             load<"struct counted *">(var<"struct counted *", lvalue>(%21))
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ) [counted_by_ref] [counter=[0]] [member=field<"int[]", lvalue, path=[1]>(
// HIR-NEXT:                     deref<"struct counted", lvalue>(
// HIR-NEXT:                         load<"struct counted *">(var<"struct counted *", lvalue>(%21))
// HIR-NEXT:                     )
// HIR-NEXT:                 )] [base=deref<"struct counted", lvalue>(
// HIR-NEXT:                     load<"struct counted *">(var<"struct counted *", lvalue>(%21))
// HIR-NEXT:                 )]
// HIR-NEXT:             ),
// HIR-NEXT:             convert<"int", kind=cast.identity, reason=assign>(const<"int">(3))
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %22 @shuffles(%23 a: "v4" aka "int __attribute__((vector_size(16)))", %24 b: "v4" aka "int __attribute__((vector_size(16)))", %25 mask: "v4" aka "int __attribute__((vector_size(16)))"): "v4(v4, v4, v4)" aka "int __attribute__((vector_size(16)))(int __attribute__((vector_size(16))), int __attribute__((vector_size(16))), int __attribute__((vector_size(16))))" [linkage=external] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %26 lanes: "v4" aka "int __attribute__((vector_size(16)))" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"v4" aka "int __attribute__((vector_size(16)))", kind=cast.identity, reason=assign>(
// HIR-NEXT:                     builtin<"int __attribute__((vector_size(16)))">(
// HIR-NEXT:                         @__builtin_shufflevector,
// HIR-NEXT:                         var<"v4" aka "int __attribute__((vector_size(16)))", lvalue>(%23),
// HIR-NEXT:                         var<"v4" aka "int __attribute__((vector_size(16)))", lvalue>(%24),
// HIR-NEXT:                         const<"int">(0),
// HIR-NEXT:                         const<"int">(5),
// HIR-NEXT:                         const<"int">(2),
// HIR-NEXT:                         const<"int">(7)
// HIR-NEXT:                     ) [shuffle="int __attribute__((vector_size(16)))"] [lanes=[0, 5, 2, 7]]
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         return convert<"v4" aka "int __attribute__((vector_size(16)))", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"v4" aka "int __attribute__((vector_size(16)))", op="+">(
// HIR-NEXT:                 convert<"v4" aka "int __attribute__((vector_size(16)))", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                     load<"v4" aka "int __attribute__((vector_size(16)))">(
// HIR-NEXT:                         var<"v4" aka "int __attribute__((vector_size(16)))", lvalue>(%26)
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"v4" aka "int __attribute__((vector_size(16)))", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                     builtin<"v4" aka "int __attribute__((vector_size(16)))">(
// HIR-NEXT:                         @__builtin_shufflevector,
// HIR-NEXT:                         var<"v4" aka "int __attribute__((vector_size(16)))", lvalue>(%23),
// HIR-NEXT:                         var<"v4" aka "int __attribute__((vector_size(16)))", lvalue>(%25)
// HIR-NEXT:                     ) [shuffle=("v4" aka "int __attribute__((vector_size(16)))")]
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %27 @constant_p(%28 x: "int"): "int(int)" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             binary<"int", op="+">(
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="+">(
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"int">(@__builtin_constant_p, var<"int", lvalue>(%28)) [constant=false]
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"int">(@__builtin_constant_p, const<"int">(3)) [constant=true]
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         builtin<"int">(
// HIR-NEXT:                             @__builtin_constant_p,
// HIR-NEXT:                             comma<"int">(load<"int">(var<"int", lvalue>(%28)), const<"int">(1))
// HIR-NEXT:                         ) [constant=true]
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %29 @atomics(%30 p: "int *"): "int(int *)" [linkage=external] {
// HIR-NEXT:         return convert<"int", kind=cast.identity, reason=return>(
// HIR-NEXT:             builtin<"int">(@atomic.load, var<"int *", lvalue>(%30), const<"int">(5)) [c_builtin="__atomic_load_n"]
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT:     fn %31 @va(%32 n: "int", ...): "void(int, ...)" [linkage=external] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %33 a: "__builtin_va_list" [storage=automatic] [definition];
// HIR-NEXT:             object %34 b: "__builtin_va_list" [storage=automatic] [definition];
// HIR-NEXT:         }
// HIR-NEXT:         builtin<"void">(
// HIR-NEXT:             @__builtin_va_start,
// HIR-NEXT:             var<"__builtin_va_list", lvalue>(%33),
// HIR-NEXT:             var<"int", lvalue>(%32)
// HIR-NEXT:         );
// HIR-NEXT:         builtin<"void">(
// HIR-NEXT:             @__builtin_va_copy,
// HIR-NEXT:             var<"__builtin_va_list", lvalue>(%34),
// HIR-NEXT:             var<"__builtin_va_list", lvalue>(%33)
// HIR-NEXT:         );
// HIR-NEXT:         builtin<"void">(@__builtin_va_end, var<"__builtin_va_list", lvalue>(%34));
// HIR-NEXT:         builtin<"void">(@__builtin_va_end, var<"__builtin_va_list", lvalue>(%33));
// HIR-NEXT:     }
// HIR-NEXT:     fn %35 @ms_va(%36 n: "int", ...): "void(int, ...) __attribute__((ms_abi))" [linkage=external] [attribute="CallingConvention(MsAbi)"] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %37 a: "char *" [storage=automatic] [definition];
// HIR-NEXT:         }
// HIR-NEXT:         builtin<"void">(@__builtin_ms_va_start, var<"char *", lvalue>(%37), var<"int", lvalue>(%36));
// HIR-NEXT:         builtin<"void">(@__builtin_ms_va_end, var<"char *", lvalue>(%37));
// HIR-NEXT:     }
// HIR-NEXT:     fn %38 @source_location(): "int(void)" [linkage=external] {
// HIR-NEXT:         decl {
// HIR-NEXT:             object %39 file: "const char *" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"const char *", kind=cast.pointer, reason=assign>(
// HIR-NEXT:                     builtin<"char *">(@__builtin_FILE)
// HIR-NEXT:                 );
// HIR-NEXT:             };
// HIR-NEXT:         }
// HIR-NEXT:         decl {
// HIR-NEXT:             object %40 function: "const char *" [storage=automatic] [definition] = init {
// HIR-NEXT:                 write $ = convert<"const char *", kind=cast.pointer, reason=assign>(
// HIR-NEXT:                     builtin<"char *">(@__builtin_FUNCTION)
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
// HIR-NEXT:                                     builtin<"int">(@__builtin_LINE)
// HIR-NEXT:                                 )
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                                 convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                                     builtin<"int">(@__builtin_COLUMN)
// HIR-NEXT:                                 )
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 ),
// HIR-NEXT:                 convert<"int", kind=arithmetic, reason=usual_arith>(
// HIR-NEXT:                     convert<"int", kind=arithmetic, reason=promotion>(
// HIR-NEXT:                         binary<"int", op="!=">(
// HIR-NEXT:                             convert<"const char *", kind=cast.identity, reason=usual_arith>(
// HIR-NEXT:                                 load<"const char *">(var<"const char *", lvalue>(%39))
// HIR-NEXT:                             ),
// HIR-NEXT:                             convert<"const char *", kind=cast.identity, reason=usual_arith>(
// HIR-NEXT:                                 load<"const char *">(var<"const char *", lvalue>(%40))
// HIR-NEXT:                             )
// HIR-NEXT:                         )
// HIR-NEXT:                     )
// HIR-NEXT:                 )
// HIR-NEXT:             )
// HIR-NEXT:         );
// HIR-NEXT:     }
// HIR-NEXT: }
// SLATE-FILECHECK-END HIR
