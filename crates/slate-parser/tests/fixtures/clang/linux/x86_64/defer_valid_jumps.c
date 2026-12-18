#include <stddefer.h>

void f(int c) {
  defer {
    goto inside;
    inside: ;
  }
  defer for (int i = 0; i < 3; i++) {
    if (i == 0) continue;
    if (i == 2) break;
  }
  defer switch (c) {
    case 1: break;
    default: break;
  }
}

// SLATE-FILECHECK-AST
// SLATE-FILECHECK-DEFINES VALID
// SLATE-FILECHECK-ARGS VALID -fdefer-ts

// SLATE-FILECHECK-BEGIN VALID
// VALID: decl[{{[0-9]+}}]: Function(
// VALID-NEXT:       FunctionDefinition {
// VALID-NEXT:           specifiers: DeclarationSpecifiers {
// VALID-NEXT:               ty: Void,
// VALID-NEXT:           },
// VALID-NEXT:           declarator: Function {
// VALID-NEXT:               inner: Name(
// VALID-NEXT:                   "f",
// VALID-NEXT:               ),
// VALID-NEXT:               parameters: Prototype {
// VALID-NEXT:                   parameters: [
// VALID-NEXT:                       ParameterDeclarationKind {
// VALID-NEXT:                           specifiers: DeclarationSpecifiers {
// VALID-NEXT:                               ty: Integer(
// VALID-NEXT:                                   Ranked {
// VALID-NEXT:                                       rank: Int,
// VALID-NEXT:                                       signed: None,
// VALID-NEXT:                                   },
// VALID-NEXT:                               ),
// VALID-NEXT:                           },
// VALID-NEXT:                           declarator: Name(
// VALID-NEXT:                               "c",
// VALID-NEXT:                           ),
// VALID-NEXT:                       },
// VALID-NEXT:                   ],
// VALID-NEXT:               },
// VALID-NEXT:           },
// VALID-NEXT:           body: [
// VALID-NEXT:               Defer(
// VALID-NEXT:                   Block(
// VALID-NEXT:                       [
// VALID-NEXT:                           Goto(
// VALID-NEXT:                               "inside",
// VALID-NEXT:                           ),
// VALID-NEXT:                           Labeled {
// VALID-NEXT:                               label: "inside",
// VALID-NEXT:                               body: Null,
// VALID-NEXT:                           },
// VALID-NEXT:                       ],
// VALID-NEXT:                   ),
// VALID-NEXT:               ),
// VALID-NEXT:               Defer(
// VALID-NEXT:                   For {
// VALID-NEXT:                       init: Some(
// VALID-NEXT:                           Decl(
// VALID-NEXT:                               Declaration {
// VALID-NEXT:                                   specifiers: DeclarationSpecifiers {
// VALID-NEXT:                                       ty: Integer(
// VALID-NEXT:                                           Ranked {
// VALID-NEXT:                                               rank: Int,
// VALID-NEXT:                                               signed: None,
// VALID-NEXT:                                           },
// VALID-NEXT:                                       ),
// VALID-NEXT:                                   },
// VALID-NEXT:                                   declarators: [
// VALID-NEXT:                                       InitDeclaratorKind {
// VALID-NEXT:                                           declarator: Name(
// VALID-NEXT:                                               "i",
// VALID-NEXT:                                           ),
// VALID-NEXT:                                           initializer: Some(
// VALID-NEXT:                                               Expr(
// VALID-NEXT:                                                   IntegerLiteral(
// VALID-NEXT:                                                       IntegerLiteral {
// VALID-NEXT:                                                           value: 0,
// VALID-NEXT:                                                           radix: Decimal,
// VALID-NEXT:                                                           suffix: IntegerSuffix {
// VALID-NEXT:                                                               unsigned: false,
// VALID-NEXT:                                                               size: None,
// VALID-NEXT:                                                           },
// VALID-NEXT:                                                           spelling: "0",
// VALID-NEXT:                                                       },
// VALID-NEXT:                                                   ),
// VALID-NEXT:                                               ),
// VALID-NEXT:                                           ),
// VALID-NEXT:                                       },
// VALID-NEXT:                                   ],
// VALID-NEXT:                               },
// VALID-NEXT:                           ),
// VALID-NEXT:                       ),
// VALID-NEXT:                       condition: Some(
// VALID-NEXT:                           Binary {
// VALID-NEXT:                               op: Less,
// VALID-NEXT:                               left: Identifier(
// VALID-NEXT:                                   "i",
// VALID-NEXT:                               ),
// VALID-NEXT:                               right: IntegerLiteral(
// VALID-NEXT:                                   IntegerLiteral {
// VALID-NEXT:                                       value: 3,
// VALID-NEXT:                                       radix: Decimal,
// VALID-NEXT:                                       suffix: IntegerSuffix {
// VALID-NEXT:                                           unsigned: false,
// VALID-NEXT:                                           size: None,
// VALID-NEXT:                                       },
// VALID-NEXT:                                       spelling: "3",
// VALID-NEXT:                                   },
// VALID-NEXT:                               ),
// VALID-NEXT:                           },
// VALID-NEXT:                       ),
// VALID-NEXT:                       increment: Some(
// VALID-NEXT:                           Postfix {
// VALID-NEXT:                               op: Increment,
// VALID-NEXT:                               operand: Identifier(
// VALID-NEXT:                                   "i",
// VALID-NEXT:                               ),
// VALID-NEXT:                           },
// VALID-NEXT:                       ),
// VALID-NEXT:                       body: Block(
// VALID-NEXT:                           [
// VALID-NEXT:                               If {
// VALID-NEXT:                                   condition: Binary {
// VALID-NEXT:                                       op: Equal,
// VALID-NEXT:                                       left: Identifier(
// VALID-NEXT:                                           "i",
// VALID-NEXT:                                       ),
// VALID-NEXT:                                       right: IntegerLiteral(
// VALID-NEXT:                                           IntegerLiteral {
// VALID-NEXT:                                               value: 0,
// VALID-NEXT:                                               radix: Decimal,
// VALID-NEXT:                                               suffix: IntegerSuffix {
// VALID-NEXT:                                                   unsigned: false,
// VALID-NEXT:                                                   size: None,
// VALID-NEXT:                                               },
// VALID-NEXT:                                               spelling: "0",
// VALID-NEXT:                                           },
// VALID-NEXT:                                       ),
// VALID-NEXT:                                   },
// VALID-NEXT:                                   then_branch: Continue,
// VALID-NEXT:                                   else_branch: None,
// VALID-NEXT:                               },
// VALID-NEXT:                               If {
// VALID-NEXT:                                   condition: Binary {
// VALID-NEXT:                                       op: Equal,
// VALID-NEXT:                                       left: Identifier(
// VALID-NEXT:                                           "i",
// VALID-NEXT:                                       ),
// VALID-NEXT:                                       right: IntegerLiteral(
// VALID-NEXT:                                           IntegerLiteral {
// VALID-NEXT:                                               value: 2,
// VALID-NEXT:                                               radix: Decimal,
// VALID-NEXT:                                               suffix: IntegerSuffix {
// VALID-NEXT:                                                   unsigned: false,
// VALID-NEXT:                                                   size: None,
// VALID-NEXT:                                               },
// VALID-NEXT:                                               spelling: "2",
// VALID-NEXT:                                           },
// VALID-NEXT:                                       ),
// VALID-NEXT:                                   },
// VALID-NEXT:                                   then_branch: Break,
// VALID-NEXT:                                   else_branch: None,
// VALID-NEXT:                               },
// VALID-NEXT:                           ],
// VALID-NEXT:                       ),
// VALID-NEXT:                   },
// VALID-NEXT:               ),
// VALID-NEXT:               Defer(
// VALID-NEXT:                   Switch {
// VALID-NEXT:                       discriminant: Identifier(
// VALID-NEXT:                           "c",
// VALID-NEXT:                       ),
// VALID-NEXT:                       body: Block(
// VALID-NEXT:                           [
// VALID-NEXT:                               SwitchLabel {
// VALID-NEXT:                                   label: Case(
// VALID-NEXT:                                       IntegerLiteral(
// VALID-NEXT:                                           IntegerLiteral {
// VALID-NEXT:                                               value: 1,
// VALID-NEXT:                                               radix: Decimal,
// VALID-NEXT:                                               suffix: IntegerSuffix {
// VALID-NEXT:                                                   unsigned: false,
// VALID-NEXT:                                                   size: None,
// VALID-NEXT:                                               },
// VALID-NEXT:                                               spelling: "1",
// VALID-NEXT:                                           },
// VALID-NEXT:                                       ),
// VALID-NEXT:                                   ),
// VALID-NEXT:                                   body: Break,
// VALID-NEXT:                               },
// VALID-NEXT:                               SwitchLabel {
// VALID-NEXT:                                   label: Default,
// VALID-NEXT:                                   body: Break,
// VALID-NEXT:                               },
// VALID-NEXT:                           ],
// VALID-NEXT:                       ),
// VALID-NEXT:                   },
// VALID-NEXT:               ),
// VALID-NEXT:           ],
// VALID-NEXT:       },
// VALID-NEXT:   )
// SLATE-FILECHECK-END VALID
