#include <stddefer.h>

#if !defined(__STDC_DEFER_TS25755__) || __STDC_DEFER_TS25755__ != 1
#error "expected __STDC_DEFER_TS25755__ == 1"
#endif

#if !defined(__STDC_VERSION_STDDEFER_H__) || __STDC_VERSION_STDDEFER_H__ != 202602L
#error "expected __STDC_VERSION_STDDEFER_H__ == 202602L"
#endif

void f(void) {
  int x = 0;
  _Defer {
    x += 1;
  }
  defer x += 2;
  _Defer int y = 10;
  int y = 20;
  (void)y;
}

// SLATE-FILECHECK-AST
// SLATE-FILECHECK-DEFINES DEFER
// SLATE-FILECHECK-ARGS DEFER -fdefer-ts

// SLATE-FILECHECK-BEGIN DEFER
// DEFER: decl[{{[0-9]+}}]: Function(
// DEFER-NEXT:       FunctionDefinition {
// DEFER-NEXT:           specifiers: DeclarationSpecifiers {
// DEFER-NEXT:               ty: Void,
// DEFER-NEXT:           },
// DEFER-NEXT:           declarator: Function {
// DEFER-NEXT:               inner: Name(
// DEFER-NEXT:                   "f",
// DEFER-NEXT:               ),
// DEFER-NEXT:               parameters: Void,
// DEFER-NEXT:           },
// DEFER-NEXT:           body: [
// DEFER-NEXT:               Decl(
// DEFER-NEXT:                   Declaration {
// DEFER-NEXT:                       specifiers: DeclarationSpecifiers {
// DEFER-NEXT:                           ty: Integer(
// DEFER-NEXT:                               Ranked {
// DEFER-NEXT:                                   rank: Int,
// DEFER-NEXT:                                   signed: None,
// DEFER-NEXT:                               },
// DEFER-NEXT:                           ),
// DEFER-NEXT:                       },
// DEFER-NEXT:                       declarators: [
// DEFER-NEXT:                           InitDeclaratorKind {
// DEFER-NEXT:                               declarator: Name(
// DEFER-NEXT:                                   "x",
// DEFER-NEXT:                               ),
// DEFER-NEXT:                               initializer: Some(
// DEFER-NEXT:                                   Expr(
// DEFER-NEXT:                                       IntegerLiteral(
// DEFER-NEXT:                                           IntegerLiteral {
// DEFER-NEXT:                                               value: 0,
// DEFER-NEXT:                                               radix: Decimal,
// DEFER-NEXT:                                               suffix: IntegerSuffix {
// DEFER-NEXT:                                                   unsigned: false,
// DEFER-NEXT:                                                   size: None,
// DEFER-NEXT:                                               },
// DEFER-NEXT:                                               spelling: "0",
// DEFER-NEXT:                                           },
// DEFER-NEXT:                                       ),
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                               ),
// DEFER-NEXT:                           },
// DEFER-NEXT:                       ],
// DEFER-NEXT:                   },
// DEFER-NEXT:               ),
// DEFER-NEXT:               Defer(
// DEFER-NEXT:                   Block(
// DEFER-NEXT:                       [
// DEFER-NEXT:                           Expr(
// DEFER-NEXT:                               Assign {
// DEFER-NEXT:                                   op: AddAssign,
// DEFER-NEXT:                                   target: Identifier(
// DEFER-NEXT:                                       "x",
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                                   value: IntegerLiteral(
// DEFER-NEXT:                                       IntegerLiteral {
// DEFER-NEXT:                                           value: 1,
// DEFER-NEXT:                                           radix: Decimal,
// DEFER-NEXT:                                           suffix: IntegerSuffix {
// DEFER-NEXT:                                               unsigned: false,
// DEFER-NEXT:                                               size: None,
// DEFER-NEXT:                                           },
// DEFER-NEXT:                                           spelling: "1",
// DEFER-NEXT:                                       },
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                               },
// DEFER-NEXT:                           ),
// DEFER-NEXT:                       ],
// DEFER-NEXT:                   ),
// DEFER-NEXT:               ),
// DEFER-NEXT:               Defer(
// DEFER-NEXT:                   Expr(
// DEFER-NEXT:                       Assign {
// DEFER-NEXT:                           op: AddAssign,
// DEFER-NEXT:                           target: Identifier(
// DEFER-NEXT:                               "x",
// DEFER-NEXT:                           ),
// DEFER-NEXT:                           value: IntegerLiteral(
// DEFER-NEXT:                               IntegerLiteral {
// DEFER-NEXT:                                   value: 2,
// DEFER-NEXT:                                   radix: Decimal,
// DEFER-NEXT:                                   suffix: IntegerSuffix {
// DEFER-NEXT:                                       unsigned: false,
// DEFER-NEXT:                                       size: None,
// DEFER-NEXT:                                   },
// DEFER-NEXT:                                   spelling: "2",
// DEFER-NEXT:                               },
// DEFER-NEXT:                           ),
// DEFER-NEXT:                       },
// DEFER-NEXT:                   ),
// DEFER-NEXT:               ),
// DEFER-NEXT:               Defer(
// DEFER-NEXT:                   Decl(
// DEFER-NEXT:                       Declaration {
// DEFER-NEXT:                           specifiers: DeclarationSpecifiers {
// DEFER-NEXT:                               ty: Integer(
// DEFER-NEXT:                                   Ranked {
// DEFER-NEXT:                                       rank: Int,
// DEFER-NEXT:                                       signed: None,
// DEFER-NEXT:                                   },
// DEFER-NEXT:                               ),
// DEFER-NEXT:                           },
// DEFER-NEXT:                           declarators: [
// DEFER-NEXT:                               InitDeclaratorKind {
// DEFER-NEXT:                                   declarator: Name(
// DEFER-NEXT:                                       "y",
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                                   initializer: Some(
// DEFER-NEXT:                                       Expr(
// DEFER-NEXT:                                           IntegerLiteral(
// DEFER-NEXT:                                               IntegerLiteral {
// DEFER-NEXT:                                                   value: 10,
// DEFER-NEXT:                                                   radix: Decimal,
// DEFER-NEXT:                                                   suffix: IntegerSuffix {
// DEFER-NEXT:                                                       unsigned: false,
// DEFER-NEXT:                                                       size: None,
// DEFER-NEXT:                                                   },
// DEFER-NEXT:                                                   spelling: "10",
// DEFER-NEXT:                                               },
// DEFER-NEXT:                                           ),
// DEFER-NEXT:                                       ),
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                               },
// DEFER-NEXT:                           ],
// DEFER-NEXT:                       },
// DEFER-NEXT:                   ),
// DEFER-NEXT:               ),
// DEFER-NEXT:               Decl(
// DEFER-NEXT:                   Declaration {
// DEFER-NEXT:                       specifiers: DeclarationSpecifiers {
// DEFER-NEXT:                           ty: Integer(
// DEFER-NEXT:                               Ranked {
// DEFER-NEXT:                                   rank: Int,
// DEFER-NEXT:                                   signed: None,
// DEFER-NEXT:                               },
// DEFER-NEXT:                           ),
// DEFER-NEXT:                       },
// DEFER-NEXT:                       declarators: [
// DEFER-NEXT:                           InitDeclaratorKind {
// DEFER-NEXT:                               declarator: Name(
// DEFER-NEXT:                                   "y",
// DEFER-NEXT:                               ),
// DEFER-NEXT:                               initializer: Some(
// DEFER-NEXT:                                   Expr(
// DEFER-NEXT:                                       IntegerLiteral(
// DEFER-NEXT:                                           IntegerLiteral {
// DEFER-NEXT:                                               value: 20,
// DEFER-NEXT:                                               radix: Decimal,
// DEFER-NEXT:                                               suffix: IntegerSuffix {
// DEFER-NEXT:                                                   unsigned: false,
// DEFER-NEXT:                                                   size: None,
// DEFER-NEXT:                                               },
// DEFER-NEXT:                                               spelling: "20",
// DEFER-NEXT:                                           },
// DEFER-NEXT:                                       ),
// DEFER-NEXT:                                   ),
// DEFER-NEXT:                               ),
// DEFER-NEXT:                           },
// DEFER-NEXT:                       ],
// DEFER-NEXT:                   },
// DEFER-NEXT:               ),
// DEFER-NEXT:               Expr(
// DEFER-NEXT:                   Cast {
// DEFER-NEXT:                       ty: TypeName {
// DEFER-NEXT:                           specifiers: DeclarationSpecifiers {
// DEFER-NEXT:                               ty: Void,
// DEFER-NEXT:                           },
// DEFER-NEXT:                           declarator: Abstract,
// DEFER-NEXT:                       },
// DEFER-NEXT:                       value: Identifier(
// DEFER-NEXT:                           "y",
// DEFER-NEXT:                       ),
// DEFER-NEXT:                   },
// DEFER-NEXT:               ),
// DEFER-NEXT:           ],
// DEFER-NEXT:       },
// DEFER-NEXT:   )
// SLATE-FILECHECK-END DEFER
