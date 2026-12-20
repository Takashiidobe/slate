# Checked HIR grammar

<!-- toc -->
- [Reading the tree](#reading-the-tree)
- [Items and declarations](#items-and-declarations)
- [Statements](#statements)
- [Expressions](#expressions)
<!-- /toc -->

Run `slate-parser parse source.c --dump-hir` to see the [typed HIR](hir.md)
after checking and before lowering. Compare the same source with
`slate-parser ir source.c` to see the [lowered IR](ir-grammar.md).
The printer lives in `crates/slate-parser/src/sema/dump/checked.rs`.

## Reading the tree

Each line describes one node. Two spaces add one level of nesting. Children
appear in stored order. A shared operand prints at each use. Only nodes
reachable from checked items appear. For example, the return in
`long f(short x) { return x; }` includes the implicit conversion.

```text
Return
  Convert Cast(Arithmetic) Return -> "long" : "long" RValue
    Load : "short" RValue
      Var %1 : "short" LValue
```

The productions below describe line prefixes and child order. Parentheses
after a node name group its children, brackets mark optional children and
`*` means repetition. Scalar details follow the node name on the same line.
`%N` refers to a binding. Types use quoted C spelling followed by
`="canonical spelling"` when the two differ. With `--show-spans`, a site
adds `@file:offset+length` in bytes and `expanded@file:offset+length` when
macro expansion differs from spelling. File numbers are translation-unit local.
An embedded checker error prints as an `Error` child where the checked result
would appear. Analysis diagnostics still stop the CLI before dumping.

## Items and declarations

```text
unit       = hir(item*)
item       = Empty | Pragma | Asm(template) | Declaration(group)
           | Function(header body NestedScope*)
header     = Header(Facts parameters)
parameters = Unprototyped | Prototype(Forward* Parameter*)
Parameter  = Parameter(evaluation* [Promoted(step*)])
body       = Body(stmt*)
group      = DeclGroup(evaluation* decl*)
decl       = Decl(evaluation* kind)
kind       = Typedef | Function([Declared(Facts)] [parameters])
           | Object(NoInitializer | ZeroFill | plan)
evaluation = Extent(expr) | Operand(expr)
plan       = InitializerPlan(Write(value)*)
value      = Element(expr) | CodeUnits(expr) | Braced | Open | Complex(expr expr)
```

Headers and functions show the checked and redeclared types. Objects show
the declared and merged types. An `Extent` binds the result of evaluating a
VLA bound. Each write starts at `$` and appends typed field, index or
inclusive range segments, for example `$.field0:"int[4]".index0..=2:"int"`.
Complex parts appear in real, imaginary order.

## Statements

```text
stmt = Declaration(group) | NestedFunction(header body)
     | Comment | Pragma | Fallthrough | Null | Expr(expr) | Return([expr])
     | Compound(stmt*) | MacroRegion(stmt*) | Defer(stmt*)
     | If(expr Then(stmt*) [Else(stmt*)])
     | While(expr Body(stmt*)) | DoWhile(Body(stmt*) expr)
     | For(Init(stmt*) [Condition(expr)] [Increment(expr)] Body(stmt*))
     | Switch(expr Body(stmt*)) | Case(expr [End(expr)] Body(stmt*))
     | Default(stmt*) | Break | Continue | Label(stmt*) | Goto | ComputedGoto(expr)
     | Asm(template) | MsAsm(name*)
     | SehTry(Body(stmt*) (Filter(expr) Except(stmt*) | Finally(stmt*))) | SehLeave
     | Omp([Parallel] Private* [For] Body(stmt*))
template = Template Output(expr)* Input(expr | Memory(expr expr))*
name = CLabel | Object(expr) | Function | Constant | Type
```

Jump targets use the corresponding loop, switch or label binding. OpenMP
parallel clauses can contain `NumThreads` and `Condition` expressions. A loop
nest lists an optional `Schedule` with optional `Chunk`, then each `Loop`
with its `Declared` or `Assigned` start, `Upper` and optional `Step`.

## Expressions

Every expression line ends with `: type LValue` or `: type RValue` before
the optional site. A conversion step shows its kind, reason and destination,
as in `Arithmetic Promotion -> "int"`. The expression type is printed
independently. Selections such as `_Generic` and `__builtin_choose_expr`
leave just the selected expression. A GNU omitted middle operand uses
`Shared` and the recorded steps for reusing the condition.

```text
expr = Var | Function | Constant | Null | StringLiteral | PredefinedName
     | Convert(expr) | Load(expr) | Decay(expr) | Unary(expr) | Not(expr)
     | Binary(expr expr) | Assign(expr expr) | Comma(expr expr)
     | Update(expr old* [expr] right* back)
     | Conditional(expr (Then(expr) | Shared(step*)) Else(expr))
     | Call([Callee(expr)] expr*) | Builtin([facts] expr*)
     | Deref(expr) | AddressOf(expr) | LvalueCast(expr read*) | Field(expr)
     | Offset(expr expr) | VectorElement(expr expr) | Swizzle(expr)
     | Cast(evaluation* expr) | UnionCast(evaluation* expr)
     | PendingCompoundLiteral(evaluation* [plan]) | CompoundLiteral(evaluation* plan)
     | Layout | VlaSize(evaluation* [expr]) | OffsetOf(Index(expr)*)
     | VaArg(evaluation* expr) | BitCast(expr) | ConvertVector(expr) | LabelAddress
     | StatementExpression(Leading(stmt*) [stmt] [Result(expr)] Trailing(stmt*))
     | BlockLiteral(parameters Body(stmt*))
     | LibraryAssert(Assert Expansion(expr)) | DiscardedAssert([Assert] Expansion(expr))
     | LibraryCall(expr* Expansion(expr))
facts = Clang | CfString | ObjectSize([counter]) | CountedByRef([counter])
      | Shuffle | ConstantP | Atomic | SourceLocation
counter = Counter(Member(expr) Base(expr) [Index(expr)])
```

An indirect call puts the callee before its arguments. Offset operands are
pointer then index, with `index_first` recording source order. An `Assert`
can have a condition expression. Extended constants can have an `x87` child
with the exact bits.
