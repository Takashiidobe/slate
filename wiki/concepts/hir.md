# Typed HIR

<!-- toc -->
- [Pipeline position](#pipeline-position)
- [The rule: HIR is desugared](#the-rule-hir-is-desugared)
  - [Decisions that stay in lowering](#decisions-that-stay-in-lowering)
- [Arena and ids](#arena-and-ids)
- [Expressions](#expressions)
  - [Builtins](#builtins)
- [Statements](#statements)
- [Items and declarations](#items-and-declarations)
- [Initializer plans](#initializer-plans)
- [Variably modified types](#variably-modified-types)
- [Unevaluated operands](#unevaluated-operands)
- [Two-stage nodes](#two-stage-nodes)
- [Constant folding](#constant-folding)
- [Errors](#errors)
- [Adding a node](#adding-a-node)
<!-- /toc -->

The typed HIR is the tree the checker builds and lowering consumes. It is the
only interface between checking and lowering: lowering never reads the AST or
an AST-keyed table. Every C decision is made once, during elaboration, and
written into the node it returns, so lowering is a near-mechanical match from
node to IR emitter and a missing fact cannot be represented.

The HIR plays the role of clang's typed AST or rustc's THIR: typed, with
conversions as explicit nodes. `slate-parser parse source.c --dump-hir`
prints it; the [HIR grammar](hir-grammar.md) describes that output.
[Sema passes](sema-passes.md) describes the surrounding pipeline.

## Pipeline position

```text
AST → names → checker (elaborate: check + type + build HIR) → lower (HIR → ir::Module) → finish_module
```

- `Sema::analyze` calls `checker::validate`. The checker walks each item with
  an `Elaborator`, which types expressions (`typer.rs`), builds HIR
  (`hir_build.rs`, `hir_layout.rs`) and records diagnostics.
- The elaborator and its AST-keyed tables drop when validation returns. The
  checked items, the HIR arena and the shared `TypeResolver` remain for
  lowering and the dump views.
- Lowering (`lower_hir.rs`, `module.rs`) walks the checked items in order.

## The rule: HIR is desugared

HIR is not the AST with a type per node. Every decision the checker makes is
explicit in the tree:

- Implicit conversions are `Convert` nodes, one per `Step`. Lvalue-to-rvalue is
  `Load`. Array and function decay are `Decay`.
- Bit-field promotion is a `Convert` above the `Load` of a bit-field `Field`.
  An assignment to a bit-field records `stored_bits`.
- Operands are already converted. A `Binary` node's children have the
  computation type. Compound assignment and `++`/`--` (`Update`) carry the
  steps for the old value and the right operand, the computation type and the
  conversion back.
- Selections are resolved away. `_Generic`, `__builtin_choose_expr` and
  parentheses become the selected operand's node. Vector swizzles carry their
  lanes and a cast to union carries its member.
- Sugar is erased: typedef names, `typeof` and `_Static_assert` in an
  expression (a void `Constant`). `[[fallthrough]]` is a `Fallthrough`
  statement inside a switch and is dropped elsewhere.
- Names are bindings. Identifiers are `BindingId`s, members are field index
  paths through anonymous members, and jumps and case labels name their
  target's label binding.
- Constants are values: literals, enumerators, folded `constexpr` reads,
  integer limits, and layout queries of non-VM operands.
- Callees are resolved: `Callee::Direct(binding)`, `Callee::Indirect(expr)`, or
  a classified `Builtin`.
- Initializers are ordered write plans whose elements are HIR expressions.

### Decisions that stay in lowering

These are emitter steps, not C decisions:

- Truth tests before `&&`, `||`, `!`, `?:`, `if` and loops. HIR keeps the
  operand's C type and lowering emits the test.
- The IR form of a conversion: HIR says `Convert { step }` and lowering picks
  the IR operation (`emit_cast`, `arithmetic_conversion`).
- Layout and ABI classification, `ir_type` erasure, atomic shapes per flavor,
  asm register-class and alternative selection.
- Entity storage: which outer references of a nested function, block literal
  or OpenMP region are captured depends on storage known only once
  declarations are lowered.
- Post-lowering passes on IR such as `effects_statements::normalize`.

## Arena and ids

- One `Hir` arena on `TypeResolver` holds `exprs`, `stmts` and `decls`,
  addressed by `ExprId`, `StmtId` and `DeclId` (`u32` newtypes). Children are
  ids, never boxes. More than 2^32 nodes is `Unimplemented`.
- Ids are dense and in build order. A pass can keep a `Vec<T>` indexed by id.
  Siblings need not be consecutive: an initializer can contain a declaration.
- A node can have more than one parent. The printer repeats it at each use.
  A GNU `x ?: y` does not duplicate the condition: the then arm is the
  condition's value converted by the `shared` steps.

## Expressions

Every `Expr` has a header and a kind:

| Field      | Meaning                                                                        |
| ---------- | ------------------------------------------------------------------------------ |
| `ty`       | `QualType` of the result: an lvalue's object type, an rvalue's unqualified type |
| `category` | `RValue` or `LValue`                                                           |
| `site`     | `Site`: spelling and expansion locations, provenance, macro origin and nesting |
| `macros`   | macro value expansions and argument holes opened at this node, innermost first |
| `kind`     | `ExprKind`                                                                     |

`Site::new` copies source information from an AST span without keeping its
`NodeId`. `Site::derive` makes the IR span. Erased parentheses and selections
append their macro wraps to the selected node, so one node can carry several
layers in nesting order.

| Kind | C source | Notes |
| --- | --- | --- |
| `Var`, `Function` | identifier | a function designator is `Function`; a library builtin used as a value is `Function` of a minted library binding |
| `Constant` | literals, enumerators, folded reads, limits | IR `Operand` with its literal spelling; a floating literal on an x87 target also carries `x87_extended` |
| `Null` | `nullptr` | a converted null pointer constant is a `Convert` with `NullPointer` |
| `StringLiteral`, `PredefinedName` | strings, `__func__` | execution code units including the terminator |
| `Convert`, `Load`, `Decay` | implicit | |
| `Unary`, `Not`, `Binary` | operators | `Unary` covers `+ - ~ __real__ __imag__` |
| `Assign`, `Update` | `=`, compound assignment, `++`/`--` | `Update.value` is `None` for `++`/`--` |
| `Conditional` | `?:` | `then_value: None` with `shared` steps for GNU `x ?: y` |
| `Comma` | `,` | |
| `Call` | call | callee, converted arguments, call signature; a transparent union argument is a `UnionCast` |
| `Builtin` | builtin call | see [Builtins](#builtins) |
| `Deref`, `AddressOf` | `*`, `&` | `->` is `Deref` then `Field` |
| `Field` | `.`, `->` | index path, bit width |
| `Offset` | `a[i]`, pointer `±` integer | `a[i]` is `Deref(Offset)` with `subscript`; `index_first` keeps source order |
| `VectorElement`, `Swizzle` | vector subscript and member | |
| `LvalueCast` | MSVC cast used as an lvalue | a place reinterpreting `source`; `read` holds the steps for reading it |
| `Cast`, `UnionCast` | casts | the operand carries the `Explicit` conversion; `(void)` has none |
| `PendingCompoundLiteral`, `CompoundLiteral` | compound literal | see [Two-stage nodes](#two-stage-nodes) |
| `Layout` | `sizeof`, `_Alignof`, `_Countof`, `offsetof`, `__builtin_types_compatible_p` | constant answer: an IR `LayoutQuery` or `Constant` with an annotation |
| `VlaSize` | `sizeof`/`_Countof` of a VM type | operand kept for its effects |
| `OffsetOf` | `offsetof` with runtime indices | constant offset plus index × stride terms |
| `VaArg`, `BitCast`, `ConvertVector`, `LabelAddress` | same | |
| `StatementExpression` | `({ ... })` | leading statements, optional label chain, result, trailing statements |
| `BlockLiteral` | `^{ ... }` | final signature, outer references in first-use order, parameters and body |
| `LibraryAssert`, `DiscardedAssert`, `LibraryCall` | recognized library macros | the decision plus the macro body as `expansion` |

### Builtins

`Builtin { builtin, arguments }` pairs each callee with the facts lowering and
the folder need, so a fact can never be missing for its callee:

| Variant | Callees | Facts |
| --- | --- | --- |
| `Clang` | catalog builtins | signature (none means `UnsupportedBuiltin`), declaration binding, fold class, narrow literal argument |
| `Custom` | hand-written lowering | name only |
| `Fact` | CFString, `__builtin_object_size`/`dynamic_object_size`, `__builtin_counted_by_ref`, `__builtin_shufflevector` | `FactCall`: the literal, the object-size kind and `counted_by` member, the result type and lanes |
| `Atomic` | `__atomic_*`, `__c11_atomic_*`, `__sync_*` | `c_builtin`/`c_macro` metadata |
| `Va` | `va_start`, `va_end`, `va_copy` and the `ms_` forms | |
| `SourceLocation` | `__builtin_FILE`, `LINE`, `FUNCTION`, ... | the callee site |
| `ConstantP` | `__builtin_constant_p` | the comma flag and the answer |

Every argument has a node. A signature's parameter slots carry their
conversions; other arguments are elaborated plainly. Builtins eligible for
constant initializers are selected by `Builtin::initializer_fold_name`.

## Statements

Statements map one-to-one onto `StmtKind`, with names resolved:

- Loops and switches carry their IR label (`id`), minted before the body is
  built. `Break`, `Continue`, `Case` and `Default` name it, so lowering keeps
  no jump stacks. `Goto` and `Label` use the label's binding, and `SehTry`
  carries the `__leave` target that `SehLeave` names.
- `If`, `While`, `DoWhile` and `For` hold a condition with its C type.
  `Switch` holds the promoted discriminant. `Case` holds each value with its
  conversion to the promoted type as steps, so a literal keeps its spelling.
- A declaration in an `if` or `switch` header is a `Compound` of a
  `Declaration` and the statement.
- `MacroRegion { expansion, statements }` brackets a statement macro.
- `Asm` holds qualifiers, template pieces, constraints, clobbers and goto
  labels. An output is a place. An input is `Value(expr)` when its constraint
  forbids memory, otherwise `Memory { place, value, read }`.
- `MsAsm` keeps the `__asm` instructions and resolves each C name to a place,
  function or label binding, enumerator, type, or deferred error.
- `Omp` holds the parallel clauses, private copies and, for loop directives,
  the canonical loop nest with converted bounds and steps.
- `NestedFunction` holds its header and body. The enclosing `FunctionBody`
  lists each nested scope's binding range and references.
- `Comment` holds the IR comment and `Pragma` the directive with its checked
  placement, so lowering replays floating-point state without reparsing.

Goto, SEH, OpenMP, `defer` and asm-goto scope checks run in the checker
from the scope stacks it records while walking; see
[checker modules](sema-passes.md#checker-modules).

## Items and declarations

- The checker leaves one `hir::Item` on each top-level `ItemResolution`:
  `Empty`, `Pragma`, `Asm`, `Declaration(DeclGroup)` or
  `Function(FunctionBody)`, with its site, comment, defined name and
  diagnostics. The definition owns its body.
- A `DeclGroup` keeps the storage class, the tag it defines, the specifier's
  type evaluations and one `DeclId` per declarator in source order. A
  tag-only group has no declarators.
- `Decl::kind` is the resolved declaration or its error:
  - `Object(ObjectDecl)`: binding, the written type, the merged type after
    array completion and prior declarations, `ObjectProperties` (storage,
    linkage, definition, alignment request, symbol attributes, cleanup,
    register) and the initializer.
  - `Function(FunctionDeclaration)`: binding, type with inherited calling
    convention, checked `Parameters`, and the `DeclaredFunction` linkage and
    `FunctionFacts`. A gcc `auto` nested-function forward declaration only
    redeclares.
  - `Typedef { alias, ty }`.
- A definition's `FunctionHeader` carries the binding, name, type, storage,
  linkage, symbol attributes and `FunctionFacts`: specifier flags, alignment,
  deallocators, semantic attributes and the rendering of attributes new to
  this declaration. Facts are built before the body is walked.
- `Parameters` are `Unprototyped` or a prototype with forward parameters,
  variadic flag and one `ParameterDecl` each: binding, type, register,
  alignment and, for a K&R parameter whose promoted type differs, the promoted
  type with its conversion.

## Initializer plans

An initializer is an `InitializerPlan`: ordered writes, each a path of typed
aggregate targets from the object (`$`) and a value. A value is an `Element`
expression, the `CodeUnits` of a string literal, a `Braced` or `Open`
aggregate reset, or the real and imaginary parts of a `Complex`. A scalar
initializer is one write. An empty initializer `= {}` on a variable length
array is `ZeroFill`.
Lowering and the folder replay the same plan.

## Variably modified types

Whatever introduces a type carries `evaluations: Vec<TypeEvaluation>` in
evaluation order: `DeclGroup` for its specifiers, each `Decl`, an evaluated
`ParameterDecl`, and the type names of `Cast`, `UnionCast`, compound literals,
`VlaSize` and `VaArg`.

- `TypeEvaluation::Extent` binds an evaluated array bound. The elaborator
  mints the binding when it first meets the size, so the node's `ty` already
  names it (`Extent::Variable(Some(binding))`).
- `TypeEvaluation::Operand` is a variably modified `typeof` operand, lowered
  and kept only when it has effects.
- Sizes that are never evaluated (prototype scope, forward parameters,
  `_Generic` associations) stay provisional.

Lowering emits one capture per entry and never walks a declarator.

## Unevaluated operands

The elaborator builds HIR for every operand, evaluated or not, because its
rules and diagnostics are the same. The parent decides what survives:

- `sizeof`, `_Alignof` and `_Countof` of a non-VM operand become `Layout`; the
  operand subtree is unreachable.
- `sizeof` of a VM operand is `VlaSize` with the operand, lowered only for its
  effects.
- `_Generic` controlling expressions and unselected `__builtin_choose_expr`
  arms are built and dropped.

## Two-stage nodes

Two kinds are created by the typer and completed later by the checker, on
the same `ExprId`, so parents that already point at the node stay valid.

| Pending form | Completed form | What completion adds |
| --- | --- | --- |
| `PendingCompoundLiteral { evaluations, plan }` | `CompoundLiteral` | storage duration, `register`, alignment request, the checker's plan or diagnostic |
| `StatementExpression` with an `Internal` body | `StatementExpression` with its statements | the checked body |

Invariant: folding gives the same answer before and after completion, and
lowering sees only completed nodes.

- The pending compound literal already holds its plan, so integer constant
  expressions folded during type resolution (enumerators, bit-field widths)
  agree with ones folded after checking (case labels, static assertions).
- Storage, `register` and alignment exist only after completion. They depend
  on the checker's function scope, and folding never reads them.
- A node stays pending only after the checker reported an error, so it never
  lowers. Lowering reports `compound literal lowered before the checker
  completed it` if that breaks.
- The folder rejects statement expressions in either state. `BlockLiteral` is
  built complete by the checker.

## Constant folding

`TypeResolver::fold(context, id)` (`hir_fold.rs`) evaluates HIR directly,
applying the same `Convert` steps lowering does. Folding is lazy: lowering
folds when it needs a value, and no node caches a speculative result.

- `Elaborator::constant_value` types an AST root and folds its node.
- Whether an expression has an allowed constant form (C 6.6
  `integer_constant_expression`, gcc comma operands) is a syntactic check
  and stays on the AST, so HIR need not keep parentheses for it.
- Places fold through `Deref`, `Field` and subscript `Offset`; an address
  never implies a constant read through it.
- A known `?:` condition ignores a folding error in the untaken arm.
- `VlaSize`, runtime `OffsetOf` and `UnionCast` never fold.

## Errors

Errors are embedded where the checked result would be, as `Result` fields:
an item, a declarator, a function body (the statements before the first
build failure, then the error), an initializer plan, a statement-expression
or block body, an MS asm name, an asm memory operand.

- The elaborator keeps the innermost rejection and keeps walking, so later
  statements are still diagnosed.
- `analyze` stops on any diagnostic error, so lowering runs on a clean unit
  and only meets embedded `Unimplemented`, `UnsupportedBuiltin` and
  `Internal` results. It reports them when it reaches them, in item order.
- Warnings are reported by the checker at the compiler's reporting point, not
  by lowering.
- Lowering's own errors are `Internal` guards on emitter shapes.

## Adding a node

- Ask whether lowering would still need to look at a child's shape or type to
  choose what to emit. If so, the decision belongs on the node.
- Add the kind to `hir.rs`, build it in `hir_build.rs` or the checker, lower it
  in `lower_hir.rs`, fold or reject it in `hir_fold.rs`, and print it in
  `dump/checked/`. Update the [HIR grammar](hir-grammar.md) and add a
  `--dump-hir` fixture.
- A node completed in two stages must satisfy the
  [invariant](#two-stage-nodes).
