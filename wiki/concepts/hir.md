# Typed HIR

<!-- toc -->
- [Why](#why)
- [Goals and measures](#goals-and-measures)
- [The rule: HIR is desugared](#the-rule-hir-is-desugared)
  - [Decisions that stay in lowering](#decisions-that-stay-in-lowering)
- [Pipeline position](#pipeline-position)
- [Arena and ids](#arena-and-ids)
- [Expression nodes](#expression-nodes)
- [Statements and declarations](#statements-and-declarations)
  - [Phase 4 transition (as built)](#phase-4-transition-as-built)
- [Variably modified types](#variably-modified-types)
- [Unevaluated operands](#unevaluated-operands)
- [Errors](#errors)
- [What stays on `TypeResolver`](#what-stays-on-typeresolver)
- [Shared rules and the constant
  folder](#shared-rules-and-the-constant-folder)
- [Migration](#migration)
  - [Phase 3 transition (as built)](#phase-3-transition-as-built)
- [Open questions](#open-questions)
<!-- /toc -->

The HIR rewrite is tracked by slate-5exy.29. The migration notes below
describe individual phases. [Sema passes](sema-passes.md) describes the
current pipeline. See the [HIR grammar](hir-grammar.md) for the checked tree printed by
`slate-parser parse source.c --dump-hir`.

The typed HIR is the tree sema's checker builds and lowering consumes. It
replaces the untyped AST plus the `NodeId`-keyed `TypeResolver` side tables as
the interface between checking and lowering.

## Why

Before the rewrite, the typer and checker recorded decisions in side
tables such as `operand_conversions`. Lowering walked the AST again and
looked up each decision by `NodeId`. If the walks disagreed about which
nodes to visit, a missing entry caused an `Internal` error.

With HIR the elaborator decides once and writes the decision into the node it
returns. Lowering matches on that node. A missing fact cannot be represented.

The end state is AST → HIR → IR: the HIR holds everything needed to lower to
IR, and lowering never reads the AST or an AST-keyed table. Checker work that
lowering also needs runs over HIR too, so both see the same nodes, as the
constant folder does (slate-5exy.29.3.5.6.4). Lowering calls such work when it
needs the answer; a node never caches a result computed speculatively for it.

The HIR plays the role of clang's typed AST or rustc's THIR: typed, with
conversions as explicit nodes. Constant folding follows clang's split. The
value is computed over HIR, so the folder applies the same `Convert` steps
lowering does instead of asking the typer's tables for them. Whether an
expression has an allowed constant form (C 6.6p6 `integer_constant_expression`,
`gcc_comma_operand`) is a syntactic check and stays on the AST, so the HIR need
not keep parens for it. Folding is lazy: lowering folds a node when it needs the
value, and a result is stored on a node only where a constant is required (as
clang's `ConstantExpr` does), never speculatively. rustc's MIR-level constant
evaluation does not apply: C constant expressions are expression trees, not
programs.

## Goals and measures

The rewrite exists to simplify sema. It does not change slate-ir or the
backend. Measure once, when the rewrite is done, against these baselines:

| Measure | Baseline (2026-12-18, after 3.5.3) | Direction |
| --- | --- | --- |
| Translate time, sqlite3 amalgamation, `slate` release | existing corpus benchmark | roughly unchanged (no regression) |
| `TypeResolver` fields keyed by AST `NodeId` | 27 | down, target 0 |
| Missing-fact `Internal`s in lowering ("not recorded", "without a", "missing", "unresolved") | 31 of 181 `Internal`s | down, target 0 |
| Checker/lowering disagreement bugs found | 1 (parameter alignment, 3.5.2) | found and fixed |

Simpler means fewer side tables, fewer missing-fact errors and fewer lines in
lowering. A phase that adds structure without moving these numbers needs a
reason. Translation time must stay roughly the same: HIR building must not add
noticeable cost over the AST-keyed tables it replaces. Measure with the corpus
harness and compare against native compile time ([perf parity](c-corpus.md)).

## The rule: HIR is desugared

HIR is not the AST with a type per node. Every decision the checker makes is
explicit in the tree, so lowering is a near-mechanical match from node to IR
emitter:

- Implicit conversions are `Convert` nodes (one per recorded `Step`).
  Lvalue-to-rvalue is `Load`. Array and function decay are `Decay`.
- Bit-field promotion is a `Convert` above the `Load` of a bit-field `Field`,
  or above an assignment to one (today `Typed.source_bits`, applied in
  `finish_expr`), so HIR has no bit-field category.
- Operands are already converted: a `Binary` node's children have the
  computation type, and compound assignment carries its computation type and its
  conversion back.
- Selections are resolved away: `_Generic` and `__builtin_choose_expr` become
  the selected operand. Vector swizzles carry their lanes and a cast to union
  carries its member.
- Sugar is erased: parentheses, typedef names, `typeof`, `_Static_assert` in an
  expression, and `[[fallthrough]]`.
- Names are bindings: identifiers are `BindingId`s, members are resolved field
  indices, `goto`, `break`, `continue`, named jumps and `case` labels point at
  their targets.
- Constants are values: enumerators, folded `constexpr` reads, `sizeof` /
  `_Alignof` / `offsetof` / `__builtin_types_compatible_p` /
  `__builtin_classify_type` of non-VM operands, decoded character constants.
- Initializers are the ordered write plan (`InitializerPlan`), whose elements
  are HIR expressions.
- Callees are resolved: a direct function, an indirect pointer, or a classified
  builtin with its derived signature.

When adding a node, ask: does lowering still have to look at a child's shape or
type to choose what to emit? If yes, the decision is missing from HIR.

### Decisions that stay in lowering

These are emitter steps, not C decisions, and stay in lowering:

- Truth tests: `enum_operand` and `condition` before `&&`, `||`, `!`, `if` and
  loops. HIR keeps the operand's C type and lowering emits the test.
- IR emission of a conversion (`emit_cast`, `emit_convert_to`): HIR says
  `Convert { kind, to, reason }` and lowering picks the IR ops.
- Layout and ABI: `abi.rs` classification, `ir_type` erasure, atomic shapes per
  flavor, asm constraint lowering.
- Post-lowering passes on IR: `effects_statements::normalize`, `sequencing`.

## Pipeline position

```text
AST → names → elaborate (check + type + build HIR) → lower (HIR → ir::Module) → finish_module
```

- `Sema::analyze` calls `assertion::validate`. The checker uses an
  `Elaborator` to type expressions, build HIR and record diagnostics.
- The checker drops its elaborator before returning. Both dump views and
  lowering use the checked items, arena and shared `TypeResolver`.

## Arena and ids

- One `Hir` arena per top-level item: `exprs: Vec<ExprNode>`,
  `stmts: Vec<StmtNode>`, `decls: Vec<DeclNode>`, addressed by `ExprId`,
  `StmtId`, `DeclId` (`u32` newtypes). Children are ids, never boxes.
- Per item, because an item with errors throws its HIR away (see
  [Errors](#errors)) and because nested functions, blocks and statement
  expressions never escape their item.
- Lowering walks HIR iteratively where depth matters (the `binary_chain`
  special case becomes a post-order loop over the arena).
- Ids are dense and in build order, so a later pass can keep its own
  `Vec<T>` indexed by `ExprId` instead of a `HashMap<NodeId, T>`.

## Expression nodes

Every `ExprNode` has a header and a kind:

| Header field | Meaning                                                                                   |
| ------------ | ----------------------------------------------------------------------------------------- |
| `ty`         | `QualType` of the result (an lvalue's object type, an rvalue's unqualified type)          |
| `category`   | `RValue` or `LValue`                                                                      |
| `site`       | `Site` with spelling, expansion, provenance, macro origin and nesting                       |
| `macros`     | macro value expansions and holes opened at this node, from `MacroStructure`               |

`Site::new` copies source information from an AST span without allocating a
`NodeId` or retaining lexer flags. HIR nodes have their own arena IDs. Lowering
keeps the `ExprId` for builtin arguments and asm operands and reads the site
from the arena when needed. `Site::derive` allocates a fresh ID for the IR span.

HIR has no AST back-pointer, and lowering never sees an AST `NodeId`. The
pre-sema syntactic analyses are applied by the elaborator as it builds each
node:

- `MacroStructure` regions, holes and value-expansion ids are copied into the
  `macros` header (and the statement equivalent). Lowering emits `macro_values`
  from the header instead of looking them up by `NodeId`.
- Macro type arguments (`MacroStructure::type_arguments`, AST `TypeName`s) are
  resolved by the elaborator, not by `resolve_macro_type_arguments` in
  lowering.
- `LibraryAsserts` and `LibraryCalls` store cloned AST `Expr`s that lowering
  lowers itself today. The elaborator elaborates those expressions and emits
  `LibraryAssert` and `LibraryCall` nodes (below).

| HIR kind                                           | From AST                                    | Replaces                                       |
| -------------------------------------------------- | ------------------------------------------- | ---------------------------------------------- |
| `Var(BindingId)`, `Function(BindingId)`            | `Identifier`                                | `references`, `entities.ty`                    |
| `Constant { value: Operand, spelling }`            | literals, enumerators, folded reads, ICEs   | `constexpr_values`, `constants`, `integer_limits`, enumerator spellings |
| `Null`                                             | `nullptr`; a converted null pointer constant is `Convert` with `NullPointer` | |
| `StringLiteral`                                    | `StringLiteral`                             |                                                |
| `Convert { kind, reason, operand }`                | implicit                                    | `operand_conversions`, `conversions`           |
| `Load(place)`                                      | implicit                                    | `lvalue_conversion` in `read`                  |
| `Decay { array \| function, operand }`             | implicit                                    |                                                |
| `Unary` / `Binary` / `Logical` / `Compare`         | `Unary`, `Binary`                           | `computation_types`                            |
| `Assign { target, value }`                         | `=`                                         | `conversions` of the assigned value            |
| `Update { op, target, value, old, right, computation, back }` | compound `=`, `++`, `--` (`value: None`) | `computation_types`, Left/Right/Result steps |
| `Conditional { cond, then, shared, else }`         | `Conditional` (GNU `?:`: `then: None`, `shared` converts the condition's value) |       |
| `Comma`                                            | `Comma`                                     |                                                |
| `Call { callee, args, signature }`                 | `Call`                                      | `derived_signatures`, `transparent_arguments`, `overload_candidates` |
| `Builtin { builtin, args, signature }`             | builtin `Call`                              | `builtin_callee` classification in lowering    |
| `Deref`, `AddressOf`                               | `*`, `&`                                    |                                                |
| `Field { base, path, bit_width }`                  | `Member` (`->` is `Deref` + `Field`; `path` steps through anonymous members) | field lookup in lowering, `Typed.bits` |
| `Offset { pointer, index, index_first, negate }`   | `Index` (as `Deref(Offset)`), pointer `+`/`-` (`index_first` keeps source order) | `pointer_offset`, subscript `computation_types` |
| `VectorElement`, `Swizzle { lanes }`               | `Index`/`Member` on vectors                 | `Choice::Lanes`                                |
| `Cast(operand)`, `UnionCast { member, operand }`   | `Cast` (the operand carries the `Explicit` `Convert`; none for `(void)`) | `conversions`, `Choice::Member` |
| `CompoundLiteral { storage, init }`                | `CompoundLiteral`                           | `compound_storage`, `initializer_plans`        |
| `VlaSize { ty, operand: Option }`                  | `sizeof`/`_Countof` of a VM type            | VLA `sizeof` re-lowering                       |
| `OffsetOf { base, runtime_indices }`               | `OffsetOf` with runtime indices             | `OffsetOfPath`                                 |
| `VaArg { list, ty, convention }`                   | `VaArg`                                     |                                                |
| `BitCast`, `ConvertVector`                         | same                                        |                                                |
| `LabelAddress(BindingId)`                          | `LabelAddress`                              | the `names.references` scan in lowering        |
| `StatementExpression { body, result }`             | `StatementExpression`                       | `locals` (removed in 5.9)                      |
| `BlockLiteral { signature, outer, body }`          | `Block`                                     | `block_signatures`                             |
| `LibraryAssert { assert, expansion }`, `DiscardedAssert { assert, expansion }` | `assert` macro expansions | `LibraryAsserts`, `checked_discarded_asserts`  |
| `LibraryCall { function, arguments, expansion }` | recognized library macro calls              | `LibraryCalls`                                 |
| (erased)                                           | `Paren`, `Generic`, `__builtin_choose_expr`, `StaticAssert` | `choices` (`Choice::Operand`)  |

## Statements and declarations

Statements are mostly one-to-one with `StmtKind`, with names resolved:

- `Goto(BindingId)`, `Break(BindingId)`, `Continue(BindingId)`: a jump names
  its target loop or switch's IR label (built in 4.2).
- `Switch { id, discriminant (converted) }` with `Case` / `Default` nodes in its
  body (built in 4.2).
- `Compound { fp_region, stmts }`: the `FloatingPragmas` state is on the node,
  so lowering does not replay pragmas.
- `If` / `While` / `For` hold a condition `ExprId` with its C type. Lowering
  emits the truth test.
- `Asm` and `MsAsm` (built in 4.3, see below).
- `SehTry`, `SehLeave`, `Defer` and `Omp` (built in 4.4, see below).
- `NestedFunction` and comments are added in phase 4 with their producer;
  `sema/hir.rs` does not have them yet.

### Phase 4 transition (as built)

- 4.1: the checker (`Checker::statement`) builds `Null`, `Expr`, `Return`,
  `Compound`, `If`, `While`, `DoWhile`, `For`, `Label`, `Goto` and
  `ComputedGoto` nodes. Return and computed-goto conversions are steps on
  the operand.
- A statement macro region is `StmtKind::MacroRegion { expansion, statements }`
  built by the checker. Lowering opens and closes the expansion around its
  list of statement IDs.
- A labeled statement-expression result is split by
  `statement_expression_parts`; the checker builds that labels-around-`;`
  shape as `Label` nodes on the original statement ids (`result_label`).
- 4.2: a loop or switch node carries its IR label (`id: BindingId`), minted by
  the checker before it builds the body. `Break(BindingId)` and
  `Continue(BindingId)` name that label directly: the checker keeps
  `break_targets` / `continue_targets` / `named_targets` stacks of labels, so
  plain and named jumps resolve at check time and lowering has no jump stacks,
  `jump_targets` or `named_jumps`. An OpenMP loop reads its innermost `For`'s
  label. (The design above said `Break(StmtId)`; the label is simpler because
  the body is built before the loop's `StmtId` exists.)
- `Switch { id, discriminant }` holds the promoted discriminant as a `Convert`
  step. `Case { switch, start, end }` holds each value as an `ExprId` with its
  conversion to the promoted switch type as steps (`Elaborator::case_steps`);
  lowering folds the unconverted value and then applies the steps, so a
  literal keeps its spelling. `Default { switch }`. The `Discriminant` slot is
  gone and case steps never reach `operand_conversions`.
- `IfDeclaration` / `SwitchDeclaration` are a `Compound` of a
  `Declaration` leaf holding the group and the `If` / `Switch`.
  One without a condition is an
  `Unimplemented` error recorded by the checker.
- The checker emits `Fallthrough` for an annotated null statement inside a
  switch. Lowering needs no switch stack.
- 4.3: `Asm(AsmStatement)` holds the qualifiers, IR template pieces, IR
  constraints, clobbers and goto labels as `BindingId`s
  (`Elaborator::asm_node`, also used for file-scope `asm`). An output is a
  place `ExprId`. An input is `Value(ExprId)` when its constraint forbids
  memory, otherwise `Memory { place, value, read }`: lowering tries the place,
  falls back to the value, and reads the place at `read`. Register-class and
  alternative selection stay in lowering because they need lowered values.
- `MsAsm(MsAsmStatement)` keeps the `__asm` instruction syntax and entry label
  bindings. The checker resolves each C name to a place `ExprId`, function or
  C-label binding, enumerator constant, typedef type, or deferred error.
  For MSVC it also resolves fallback member names in the statement's scope.
  Lowering consults those results only when the base has no record type.
- The checker owns the asm statement checks that were in validate.rs:
  output-lvalue and alternative-count errors (`asm_operand_error`), duplicate
  goto labels, and asm goto label scopes. Label definitions and asm gotos record
  their statement-expression nesting during the walk and are matched at the end
  of the function or block literal (`asm_goto_scopes`). clang reports a
  non-lvalue output at the operand, gcc at the statement.
- 4.4: `SehTry { leave, body, handler }` carries its `__leave` label, minted by
  the checker. `SehLeave(BindingId)` names it, so lowering has no
  `seh_leave_targets` stack. The `__except` filter is an `ExprId`. `Defer(body)`:
  lowering unwraps a body that is a single `Compound`, as it unwrapped the
  AST block.
- `Omp(OmpStatement)` holds the parallel clauses (`num_threads` and `if` as
  converted `ExprId`s), the private variables, and for loop directives an
  `OmpLoopNest`: the innermost `For`'s label, the schedule, `nowait`, and one
  `OmpCanonicalLoop` per collapsed loop. Each loop has its bounds and step
  converted, its step type, and a start that is the init declaration's
  `StmtId`s or an assigned lower bound. The node body is the region body, or the
  innermost loop's body for a loop directive. `openmp_step_types` is gone. The
  imperfect-nest, non-rectangular and non-integer-step `Unimplemented` errors
  come from the checker.
- Lowering still filters a parallel region's outer references down to shared
  automatic variables (`OmpParallelClauses::outer`), because entity storage
  is recorded when declarations are lowered (phase 5).
- Goto checks that use SEH, OpenMP and defer scopes no longer prewalk the AST
  (`seh_scopes::label_scopes` is gone). The checker records each label's scope
  stack when it reaches the label, and each goto with its own stack, then
  checks them at the end of the function or block literal
  (`seh_goto_scopes`). As in clang, goto-scope errors now follow the
  function's other errors.
- In 4.5 the typer records the result operand of a `StatementExpression`.
  The checker fills its body with leading statements, an optional chain of
  labels around a null statement, and trailing statements. Both lists use the
  compound statement macro walk. Lowering evaluates the result between the
  labels and the trailing statements, in the same scope. Since
  slate-5exy.29.5.9 the typer never types a statement expression's locals on
  its own (`declare_statement_locals` is gone): every path that types one first
  lets the checker walk it, which declares the locals once. Typing normally
  follows `checked_expression`'s walk. A `__auto_type` initializer is walked
  in `deduction`, and static assertion conditions (including record members
  inside a function) are walked in `Checker::assertion` and `Checker::tag`.
- The checker builds `BlockLiteral` with its final signature, body and outer
  references in first-use order. It records the block pointer in the typer
  memo. `ReferenceScan` still visits the AST to include references in
  declaration initializers. Lowering filters for local objects when storage
  is known. Block parameters are checked `Parameters` since 5.5.
- With both bodies using `StmtId`s, `ExprKind::Ast` and `Lowerer::lower_ast`
  are gone.
- Since 4.6 each definition has a checked `FunctionBody`. Since 5.10 it is
  owned by the definition's `hir::Item`. `CheckedStatements` keeps the IDs before
  the first build failure and that error. Lowering visits those IDs first so
  an earlier declaration error takes precedence over a failed use. The checker
  continues collecting diagnostics throughout the body.
  `stmt_ids`, `stmt_errors`, `StmtKind::Ast` and `Lowerer::ast_statement` are
  gone. Only the checker keeps a for-loop index for OpenMP.
- `NestedFunction` carries the declaration ID and body statement IDs.
  Name resolution records the reference range of each nested definition,
  including initializers and deeper definitions. The checker stores its
  binding, local binding range and distinct references in first-use order
  in the enclosing function's HIR. Lowering filters by storage and propagates
  captures through calls to a fixed point.
- `Comment` holds the IR comment. `Pragma` carries the directive and its
  checked placement so lowering can replay floating-point state changes.
- Phase 4.8 removed `StatementIndex` and `AstIndex`. Lowering follows statement
  and expression IDs directly, including inside statement expressions, block
  literals, library macros, asm and OpenMP. No statement walk rebuilds the
  connection to the AST.

In 5.2 the checker puts a `DeclGroup` on the corresponding file-scope
`ItemResolution` or on a local or selection `Declaration` statement. The group
keeps the original span and shared specifiers. Each declarator gets a
`DeclId`, its own span and its binding when available. Lowering follows the
group's list in source order. An initializer can itself contain a declaration,
so consecutive members need not have consecutive arena indices.

Tag-only and specifier-only declarations such as `struct S;` and `int;`
keep their position as groups with zero IDs. Their specifiers still run once.
A bare file-scope semicolon produces no item, and a bare block semicolon
remains a null statement.

In 5.3 `Decl::kind` holds the resolved declaration or its error. Objects use
`ObjectDecl { binding, ty, merged, properties }`. The declarator type `ty`
preserves the written C type for metadata. The snapshot `merged` includes
array completion and prior declarations. `ObjectProperties` holds storage,
linkage, definition status, alignment and common requests, symbol attributes,
cleanup and register information. The checker resolves these once.
Function prototypes use the temporary `Declarator` variant with a resolved
type. The `declarator_types` table is gone.

In 5.4 a typedef is `Typedef { alias, ty }`: the checker runs the typedef
attribute checks and `define_alias` once and records the alias `TypeId`, and
lowering only attaches its annotations. `DeclGroup::tag` holds the `TypeId`
the specifiers define. A tag-only group is resolved (or forward-declared) by
the checker alone, which also warns about its misplaced attributes; a failed
resolution is the group's error. An enumerator reference is built as a
`Constant` holding the enumerator's value and spelling, so
`ExprKind::Enumerator` and the lowering lookups of `constants` and
`enumerator_spellings` are gone. Shadowing is already resolved by the
binding.

The following steps replace remaining syntax on declarations:

In 5.5 a function definition (file scope or nested) carries a
`FunctionHeader`: binding, name, type with the applied and inherited calling
convention, linkage, symbol attributes after pragmas, and the specifiers and
attributes `record_function` reads. Its `Parameters` are `Unprototyped` or a
prototype with forward parameters, variadic flag and one `ParameterDecl` per
parameter: binding, resolved type, declared-array qualifiers, register,
requested alignment, attribute metadata and, for a K&R parameter whose
promoted type differs, the promoted type with its conversion step. A block
literal's `BlockBody` holds its `Parameters` and statements, and a prototype's
`Declarator` decl holds the `Parameters` of its written list. The checker
resolves parameter types once and emits the parameter alignment and function
type attribute warnings, the function attribute checks, the
deprecated-non-prototype warning (after the body, as clang does) and the
implicit function declaration diagnostic (at the first call, in source order).
`promoted_parameters` and `Slot::Parameter` are gone; lowering applies the
recorded step and computes only the IR parameter shape and ABI.

Done in slate-5exy.29.5.7: an object's initializer is the checker's
`InitializerPlan` on `ObjectDecl.initializer` (a scalar initializer is a plan
with one element write), and a compound literal's plan is on its node. Each
element is a converted `ExprId`, so folding and emission share the plan and
`initializer_plans`, `Lowerer::root`, `convert_recorded` and the AST element
lookup are gone.

Compound literals have two stages (slate-5exy.29.5.8 and slate-5exy.29.6.1).
The typer builds `PendingCompoundLiteral` with type evaluations and the
initializer plan (or its error). The checker completes the same `ExprId` as
`CompoundLiteral` with evaluations, `register`, storage, requested alignment
and a plan or its diagnostic. Only this form is a lowerable place. The
constant-address rule reads the checked node's storage.

Completion invariant (slate-5exy.29.7.3): folding must not depend on whether
the checker has reached a node yet, and lowering sees only completed nodes.

- The plan is built with the node, so the folder gives the same answer before
  and after completion. Integer constant expressions fold during type
  resolution (enumerators, bit-field widths) before the checker walks them,
  so a plan built only for constexpr and vector literals made
  `enum { E = (int){3} }` fail in the clang flavor while `case (int){3}:`
  (folded after completion) passed.
- Storage, `register` and alignment stay pending: storage depends on the
  checker's function scope, which `Elaborator` does not track. Folding never
  reads them.
- The checker leaves a node pending only after reporting an error: the
  literal failed to type, or it has a variably modified type. Its expression
  never lowers. Lowering reports `compound literal lowered before the checker
  completed it` if that ever breaks.
- `StatementExpression` is the other two-stage node. The typer stores an
  `Internal` body that the checker replaces. The folder rejects statement
  expressions in both states. Probes of unevaluated and constant contexts
  (`sizeof`, `typeof`, `_Generic` arms, VLA bounds, case labels, static
  locals, attributes, OpenMP clauses, asm operands) found no lowered
  placeholder. `BlockLiteral` is built complete by the checker.

Moving pending data off the arena onto `Elaborator` would not remove the
two stages: enumerator folding needs a node, and the `ExprId` handed out
during typing must stay stable for parents that already point at it.

Done in slate-5exy.29.5.10: the checker leaves one `hir::Item` on each
`ItemResolution` (`checked`). An item has its node, site, comment, the name it
defines (used to place a redefinition's comments), its forward tag name, and
an `ItemKind`: `Empty`, `Pragma`, `Asm` (the node built by `asm_node`),
`Declaration(CheckedGroup)` or `Function(FunctionBody)`. The definition owns
its body, so `TypeResolver::function_bodies` is gone. Lowering walks the items
in order. It never reads `unit.decls`, and only the checker computes
`defined_symbols` (now on `TypeResolver`). The checker also warns about
file-scope attribute declarations. `DeclGroup` keeps `storage` and the
tag-definition anchor instead of the specifiers. `Decl` keeps the declarator
name instead of the syntax, and `ObjectDecl.initialized` records whether an
initializer was written.

Done in slate-5exy.29.5.11: a prototype is `DeclKind::Function(FunctionDeclaration)`.
It holds the node, binding, type with the inherited convention, checked
`Parameters` and a `DeclaredFunction` with linkage, symbol after pragmas, bare
weakref flag and `FunctionFacts`. A gcc `auto` forward declaration of a nested
function has no `DeclaredFunction` and only redeclares. `FunctionHeader`
carries the same `FunctionFacts` and the storage class instead of specifiers
and attributes. The checker builds the facts (`Elaborator::function_facts`):
specifier flags, requested alignment, malloc deallocators (a binding, or a
builtin that lowering declares at that point so binding numbering is kept),
the semantic attributes in order, and the `c_attributes` rendering of each
attribute the function was not already declared with. The attributes are
deduplicated by AST equality in `Checker::declared_attributes`. A
definition's facts are built before its body is walked, so they come in
lowering's order. The prototype attribute checks (`check_attributes`,
`check_function_type_attributes`) and the binding fallback run in the
checker. `Lowerer::record_function` still accumulates `FunctionDeclarations`
in source order, because `declared_target` and `is_naked` read the state as of
each declaration and the alignment request goes into lowering's entities.
Lowering no longer reads declaration syntax: `Lowerer::declaration_id` and
`Lowerer::reference` are gone.

## Variably modified types

Done in slate-5exy.29.5.1: the elaborator binds every evaluated extent when it
first meets the size expression, and types are `Extent::Variable(Some(id))`
from the start ([sema-passes](sema-passes.md#expression-typer) lists the
sites). `declare_provisional_alias`, `reserve_extents`, `rebind_variable_member`,
the no-memo rule for unbound extents, the memo drops in `operand_steps` and
`computation`, and lowering's re-resolution of declarators and re-planning of
initializers are gone. `provisional_extents` stays only for sizes that are never
evaluated (prototype scope, forward parameters, `_Generic` associations).

Done in slate-5exy.29.5.6: whatever introduces extents carries
`evaluations: Vec<TypeEvaluation>` in evaluation order, built by the checker
(`Elaborator::declaration_evaluations`). `DeclGroup` holds the specifier's
(VM `typeof` operands, `typeof(type)` and gcc variable record member extents;
a local tag-only definition too), each `Decl` (objects and typedefs) its
declarator's, and an evaluated `ParameterDecl` (a definition's or block
literal's) its own. Casts, compound literals, layout queries and `va_arg` carry
their type name's. Lowering emits one capture per entry and never walks a
declarator: `Lowerer::extents`, `typeof_evaluations`, `type_name_extents`,
`prepare_typeof` and `typeof_operands` are gone. Block literal parameters are
bound like a definition's, so their prologue names the bound extent instead of
a lowering-minted one.

## Unevaluated operands

The elaborator builds HIR for every operand, evaluated or not, because the
operand's rules (rejections, warnings) are the same. The parent decides what
survives:

- `sizeof`, `_Alignof`, `_Countof` of a non-VM operand: the node becomes a
  `Constant` and the operand subtree is unreachable.
- `sizeof` of a VM operand: `VlaSize { operand: Some(id) }`, lowered only when
  it has effects, as today.
- `typeof` of a VM expression: its extents are captured where the type is used,
  only if the operand has effects (`TypeEvaluation::Operand`).
- `_Generic` control and `__builtin_choose_expr`'s unselected arm are built and
  dropped.

## Errors

- The elaborator returns `Result<ExprId, ResolveError>` per node, keeps the
  `rejected_at` innermost-rejection rule, and keeps visiting after an error so
  later statements are still diagnosed.
- An item with any error keeps its diagnostics and drops its HIR, so HIR has
  no error nodes and lowering never sees a partial item.
- `Unimplemented` and `UnsupportedBuiltin` become elaboration results too. The
  item's slot holds the error, and lowering reports it when it reaches the item,
  so items keep being reported in order.
- All warnings move to the elaborator. Lowering-time diagnostics today (for
  example `warn_arguments_without_prototype`) move with their rule.
- Lowering's remaining errors are `Internal` guards on emitter shapes. The
  "missing fact" family (`typer memo miss`, "unresolved enumerator constant",
  "missing label address binding", …) cannot happen and is deleted.

## What stays on `TypeResolver`

The resolver owns the HIR arena, C types, layouts, entity and tag facts,
pragmas and diagnostics. It carries no AST-`NodeId` tables into lowering.
`IrNodes` collects C types and literal spellings for **IR** spans. Freshening
asm operands copies both annotations together. Module completion transfers
them to `Module::c_types.nodes` and `Module::literal_spellings` before effects
normalization.

`Elaborator` borrows the resolver during `assertion::validate`. Its tables
cover name lookup, overload resolution, VLA extents, alias definitions,
expression typing, conversions and discarded assertions. It also owns pending
operands and the library macro recognizers. Methods that depend on these
tables require an `Elaborator`. Lowering cannot call them through its
`TypeResolver`.

## Shared rules and the constant folder

- `numeric::binary_rule` / `unary_rule`, `atomic::fetch_rule` and
  `asm_operand_rule` take typed operands (`QualType` plus category), so they
  work on HIR without knowing about AST.
- `Elaborator::constant_value` types an AST root and calls
  `TypeResolver::fold` on its HIR node. The expression dump and lowering
  call the folder directly. ICE and GCC comma checks still inspect syntax.

## Migration

Each phase deletes its old path before the next starts. IR changes in the same
commit are allowed; regenerate FileChecks with the phase.

| Phase | Bead                     | Scope                                                                                 |
| ----- | ------------------------ | ------------------------------------------------------------------------------------- |
| 1     | slate-5exy.29.1          | this page                                                                             |
| 2     | slate-5exy.29.2          | `sema/hir.rs`: arena, ids, node types; no producers                                   |
| 3     | slate-5exy.29.3 (.1–.5)  | expressions per family; `Lowerer::expr`/`place` take `ExprId`                         |
| 4     | slate-5exy.29.4          | statements                                                                            |
| 5     | slate-5exy.29.5          | declarations, initializer plans, bound VLA extents; checker and `validate::analyze` become one walk |
| 6     | slate-5exy.29.6          | delete leftover tables and missing-fact `Internal`s, port dump paths, update docs     |

Phase 3 used a temporary expression root table. Phase 4.8 removed it.
Declaration initializers, array sizes and evaluated `typeof` operands still
enter through `Lowerer::root` until phase 5.

### Phase 3 transition (as built)

- `Elaborator::typed_expr` returns the type facts and HIR ID together.
  `finish_hir` memoizes the pair after the node and its macro wrappers have
  been built. This replaces the separate `expression_types` and `hir_ids` maps.
- While `typed(e)` runs, steps and the computation type recorded for `e` go to
  `Elaborator::pending`, not to the tables. Every kind consumes them into
  `Convert` wrappers or node fields. A step left over after building is an
  `Internal` error (since 3.5.5; the flush into `operand_conversions` is gone).
  Phase 4 moved the switch discriminant and case steps onto the operands.
- Since 3.5.4 lowering recurses over HIR (`lower_hir.rs`). `Lowerer::expr` and
  `place` take an `ExprId`. Inside a constant initializer lowering calls the HIR
  folder (`TypeResolver::fold`) itself (3.5.6.4.7).
- The `Expr` header is `ty`, `category`, `site`, `macros`, `kind` (since 3.5.3).
  `build_hir` derives `site` from the AST node it builds (`add_node`).
  Wrappers derive it from the AST node they wrap: `Load`, `Decay` and the slot
  `Convert`s from the operand, the `->` `Deref` and subscript `Offset` from the
  member or subscript, and a transparent `UnionCast` from the argument. `macros`
  is one `wraps: Vec<MacroWrap>`, innermost first: each AST layer appends its
  value expansions (innermost first), then its argument holes. An erased `Paren`
  or selection appends after the aliased node's wraps, so one node can hold
  several layers in nesting order (since 3.5.4). A library wrapper carries its
  root's macros, and its `expansion` child carries none. An MSVC lvalue cast's
  `Cast` read form copies the place form's header. Lowering does not read the
  header until 3.5.4.
- 3.1 migrated: unary `+ - ~ !`, binary operators, `=` (its value conversion
  moved from the checker to the typer, `record_assignment`), compound
  assignment, `++`/`--`, comma and `?:`. `__real__`/`__imag__` stay `Ast`.
- 3.2 migrated: explicit casts (classification moved from the checker to the
  typer, `record_explicit_cast`; a union cast is `UnionCast`), integer, `bool`
  and character literals (`Constant`) and `nullptr` (`Null`). These stay `Ast`: an MSVC lvalue
  cast, imaginary integer literals and floating literals. An MSVC lvalue cast
  converts when read and reinterprets its operand's storage when assigned
  (`*(T *)&value`), so one node cannot hold both. In 3.5 the parent decides:
  `place_id` builds `Deref(Convert(Pointer, AddressOf(place)))` and
  `operand_id` builds `Cast`. Both literal kinds move in 3.5: an imaginary `Constant`
  needs fresh nested IR nodes when instantiated, and a floating `Constant`
  carries what `x87_literal` needs so lowering keeps the excess-precision
  decision, which depends on its context (`module.rs` changes it inside constant
  initializers).
- 3.3 migrated: members (`Field` with the field path through anonymous members,
  resolved by the typer's `member_path`; lowering's name search in `project` is
  gone; `->` is `Deref` + `Field`), vector swizzles (`Swizzle`, replacing
  `Choice::Lanes`), vector subscripts (`VectorElement`), subscripts
  (`Deref(Offset)`, which takes the subscript's steps and computation type off
  the tables), pointer `+`/`-` with an integer (`Offset`), unary `*` and `&`.
  `__builtin_counted_by_ref` passes the counter's path (`CountedMember.counter`)
  to `member` instead of a name.
- 3.4 migrated: calls, builtins and selections. `_Generic` and
  `__builtin_choose_expr` reuse the selected operand's ID. A call is
  `Call { callee, arguments, signature }`. Each argument
  carries its `Argument(i)` conversion, and a transparent union argument is a
  `UnionCast` over the member conversion (`transparent_arguments` is gone). The
  typer now classifies prototyped argument conversions (`record_argument`, was
  the checker's `arguments`) and atomic value operands. A builtin is
  `Builtin { builtin, arguments, signature }`: `BuiltinCallee` is `Clang`
  (declared or derived signature, which replaces `derived_signatures`),
  `Custom`, `Atomic`, `Va`, `SourceLocation` or `ConstantP`. Its arguments are
  `None` when not typed, and a raw node unless the slot has a conversion. A
  callee is `Indirect` until identifiers become `Function` nodes. These stay
  `Ast`: statement expressions and block literals, which get nodes with their
  statements in phase 4, and compound literals, which get them with their
  initializer plans in phase 5.
- 3.6 migrated: library macros and macro type arguments. `LibraryAsserts`,
  `LibraryCalls` and `MacroStructure` are built in `Sema::new` /
  `with_macro_structure` and live on `TypeResolver`. `build_hir` wraps a library
  root's node in `LibraryAssert { assert, expansion }`,
  `DiscardedAssert { assert: Option, expansion }` or
  `LibraryCall { function, arguments, expansion }`. The typer decides the
  assert's condition and message split (`elaborated_assert`, including the
  constant-false check), whether a discarded assert is kept
  (`checked_discarded_asserts`), and whether a library call is valid along with
  its argument conversions (`library_call_arguments`). Lowering only emits what
  the node says. It finds the AST condition from the node's shape: the split's
  rest when there is a message, otherwise the whole condition. `expansion` keeps
  the macro body's own node, because the constant folder and the AST lowering
  arms still read that body's operands by AST id. `slot_steps`, `computation`
  and `hir_node` look through the wrapper to it until 3.5. Macro type arguments
  are resolved into `TypeResolver::macro_type_arguments`: by `build_hir` for
  the value expansions at a node, and by the checker for statement regions at
  their first statement. Lowering copies them into
  `c_types.macro_type_arguments`.
- 3.5.1 migrated the leaves. An identifier is `Var` or `Function`, chosen by
  whether its type is a function type, and lowering's identifier place takes
  the binding from the node (`identifier_binding`). An enumerator is a
  `Constant` with its spelling. String literals and `__func__`-style names
  carry their execution code units and terminator. Lowering emits the `.str`
  global from them. Floating, imaginary and
  fixed-point literals are `Constant`. A floating `Constant` also carries
  `x87_extended`, the literal decoded as `long double`. It is set only on
  targets with x87 excess precision, and its value is decoded without excess
  precision. `TypeResolver::fold` applies `Context::x87_literal` using
  the caller's numeric context. It
  re-derives nested node ids (the real and imaginary members of an imaginary
  literal). `Paren` is erased like `_Generic`: its memo entry names the
  operand's node. The library-root wrap still applies to it, because `assert`
  bodies are parenthesized. `_Static_assert` in an expression is a void
  `Constant`. A call whose callee is `Decay(Function)` is `Callee::Direct`.
  These stay `Ast`: an undeclared library function used as a value (no
  reference; lowering mints its binding in `builtin_declaration`). A folded
  `constexpr` root is also not a `Constant` node yet: `constexpr_values` is
  keyed by the root, and aliasing the root's memo entry would hide the
  `Cast`/`Binary` node that the AST-keyed lookups still read. It moves when
  lowering recurses over HIR (3.5.4), where the parent can choose.
- 3.5.2 migrated the remaining operators:
  - `__real__` and `__imag__` are `Unary { Real | Imag }`. The operand is a place
    when the result is an lvalue, otherwise it carries its `Operand` steps.
  - `__builtin_*_MAX`/`MIN` limits are `Constant`. The typer pends the value
    (`pend_constant`), so `integer_limits` is gone.
  - Label addresses are `LabelAddress`, and lowering's `names.references` scan is
    gone.
  - `BitCast`, `ConvertVector` and `VaArg { list, convention, extents }` hold their
    operands.
  - `sizeof`, `_Alignof`, `_Countof`, `offsetof` and
    `__builtin_types_compatible_p` are decided by the typer (`hir_layout.rs`). A
    constant answer is `Layout { value, annotation }`. `value` is the IR
    `ValueKind`: a `LayoutQuery` when declared and measured storage agree,
    otherwise a `Constant`. `annotation` is the `size_of`/`align_of`/`count_of`/
    `offset_of`/`types_compatible` key and detail. Lowering emits it
    (`layout_node`). `types_compatible` uses the same node, with `int` as the
    node's `ty`. A runtime answer is
    `VlaSize { of, measure: Size | Count, operand, extents }` or
    `OffsetOf { offset, runtime_indices }`. Lowering still computes those from
    the AST; since slate-5exy.29.5.1 the typed facts already carry bound VLA
    types.
  - VLA extents in the type names of `sizeof`, `_Alignof`, `_Countof` and
    `va_arg` are bound at elaboration (`bound_type_name`). `TypeResolver` mints
    the `BindingId`s (`next_binding`, which starts after the name bindings;
    `Lowerer::next_id` starts after it). It records them in `extents` and
    `bound_extents`. slate-5exy.29.5.1 extends this to every evaluated extent,
    and since 5.6 lowering reads the binding from a `TypeEvaluation`.
  - `object_alignment` now answers in the typer for parameters, because the
    checker records a parameter's requested alignment (`declare_parameters`).
    `_Alignof` of an expression whose type carries a cast's VLA extent prints
    `vla<T, *>`. It used to name a binding that lowering minted and never
    captured.
  - An MSVC lvalue cast is `LvalueCast { source, read }` (since 3.5.5; it was
    `Deref(Convert(Pointer, AddressOf(place)))`, matched by shape in lowering).
    As a place it reinterprets `source`'s storage (`*(T *)&source`, with the
    source's access qualifiers). `operand_id` builds the read form
    `Cast(operand)` from `read`, the cast's `Operand` steps, so the parent
    decides.
- 3.5.4 moved lowering onto HIR:
  - Each node lowers from its kind and header. A `Convert` applies its step,
    `Load` and `Decay` lower their operand, an lvalue or member node lowers as a
    place and is read. The result type is the header's `ty` as an rvalue.
  - Header wraps open around the node and are emitted in list order. A hole is
    kept only when its expansion was opened by an enclosing node or by a value
    later in the list (an outer layer), as when each layer was lowered on its own.
  - A `Load` of an lvalue with an argument hole, and a subscript base's
    `Decay`, lower as a place and then read (`Lowerer::read_argument_place`),
    so the hole sits on the place and the read belongs to the macro body; value
    wraps of the same node stay on the read value (slate-5exy.29.3.5.8). Two
    cases keep the hole on the value (`holes_whole_arguments`): an argument
    with a call-list cover (`f args` with `args` = `(i, j)`), because a place
    hole binds one place and the backend would print `f(i, i)`; and any other
    array decay, because a place parameter for a decayed array makes the
    template hoist a temporary its sites do not (slate-5exy.29.4.9).
  - A folded `constexpr` operand is a `Constant` built by `operand_id`, so the
    parent's AST lookups keep the original node. A comma's left side is built
    with `operand_id`.
  - `Update` records `postfix` and `stored_bits`, `Assign` `stored_bits`, and
    `OffsetOf` its `detail`. `computation_of`, the shape-based assert condition
    pick, `selected_operand`, `library_call_conversions` and the id-keyed
    `string_units`/`label_address`/`member_field_path`/`swizzle_lanes`
    lookups are gone.
  - Library assert conditions and call arguments are built from
    `LibraryAsserts` and `LibraryCalls` during elaboration. Since 4.8 lowering
    needs only their HIR IDs.
  - A kept discarded assert (the checker accepted its condition) propagates
    elaboration and lowering errors; only a rejection while elaborating drops it
    to `(void)0`. Its diagnostics are still discarded (slate-5exy.29.3.5.6.1).
- 3.5.5: a call is always `Call` or `Builtin`, so lowering's AST call path is
  gone. A GNU library builtin used as a value with no declaration in scope
  (`__builtin_strlen` as a pointer) is `Function(binding)`. The typer mints the
  binding with `TypeResolver::library_binding`, keyed by name and declared
  signature and recorded in `library_functions`. Lowering's place for it emits the
  declaration (`builtin_declaration`), which reuses that binding. The typer and
  `Lowerer::fresh` share one counter, `TypeResolver::next_binding`
  (`Lowerer::next_id` is gone), because the typer still mints during lowering.
- 3.5.6.2: builtins lower from `HirKind::Builtin`. Every argument has a node
  (one the checker never typed, such as an atomic order, is elaborated plainly),
  and lowering reads it by `ExprId`. `arg` is the value before the slot
  conversion, `arg_converted` applies the recorded `Convert` steps, `arg_place`
  takes the place under a `Load`/`Decay`. What the arms read from argument
  shapes is in `BuiltinFacts`, decided at elaboration: the `nan` string literal
  and declaration binding (`Clang`), the CFString literal, the object-size kind
  and `counted_by` member, the shuffle result type and lanes, the
  `__builtin_constant_p` comma and constant answers, the atomic builtin's
  `c_builtin`/`c_macro` metadata, and the source-location callee site. A
  recognized builtin without a signature is a `Builtin` with `signature: None`
  and lowers to `UnsupportedBuiltin`, so `call_node` never falls back to the AST;
  its prototype warning names the callee binding.
- 3.5.6.3 recorded constant-initializer folds on nodes when they were built;
  3.5.6.4.7 removed those caches. Inside a constant initializer lowering now
  folds lazily with its own `Context`: `Lowerer::initializer_constant` for bit,
  constant and shufflevector builtins and `__builtin_convertvector`, and
  `TypeResolver::folded_condition` for a `?:` condition's truth.
  `BuiltinCallee::initializer_fold_name` selects eligible builtin calls and
  supplies the name for the folded value's `c_builtin` annotation.
  `Hir::slot_steps`
  no longer answers `Deref(Offset)` for a subscript and `expansion_of` is gone:
  nothing asked either.
- 3.5.6.4 (in progress): `TypeResolver::fold(context, id)` in `hir_fold.rs`
  evaluates HIR directly. A known condition lets `?:` ignore a folding
  error in the untaken arm. Library wrappers fold their expansion.
  The folder handles `Constant`, `Enumerator`, `Var` and `Load(Var)` of a
  constant object, `Convert`, arithmetic `Unary`, `Not`, `Binary`, `Offset`,
  `Cast`, `Conditional`, `Comma`, `Builtin` and `ConvertVector`.
  `AddressOf` walks places through `Deref`, `Field` and subscript `Offset`.
  An array subscript follows `Decay` back to the array place. Both address
  calculation and constant member reads use the resolved field indices,
  including anonymous members. A numeric address never implies a constant
  read through that address.
  `CompoundLiteral` holds a shared checked plan for constexpr and vector
  literals. Folding replays it with HIR operands and `StringLiteral` code
  units. `PredefinedName` keeps the identifier semantics of `__func__`.
  `Layout` folds the measured amount of a `LayoutQuery` to an integer.
  Ordinary lowering retains the query. Annotated layout constants already
  have their final value, including the signed result of
  `__builtin_types_compatible_p`. `VlaSize` and runtime `OffsetOf` reject
  constant evaluation without evaluating the bound or index.
  `__real__` and `__imag__` select components of constant complex aggregates.
  For a real scalar the imaginary part is zero in the operand's type.
  Pointer operations fold the operands before their slot conversions.
  `Offset` preserves source order through `index_first`. The operand's
  `Convert` performs the explicit conversion once, using the recorded
  `CastKind` for pointers including the checker's null classification.
  `Cast` rejects void and places the result at the cast site. The
  constant folder rejects `UnionCast`, even when ordinary initializer
  lowering can build the aggregate. Elaboration records
  bit and constant builtin recognition in `BuiltinFacts::Clang`, including
  whether a string argument was a narrow literal. A synthesized string such
  as `__func__` also has code units in HIR. The folder reads converted
  arguments for bit and numeric calls, the recorded answer for
  `__builtin_constant_p` and the lane mask for shuffles with explicit indices.
  Since 5.4 an rvalue enumerator is a snapshot `Constant`. The checker
  declares an enumerator's constant provisionally and `Checker::tag` resolves
  the enum right away, so a reference outside the body is built after the
  enum pass redeclared the final value. A reference inside the body is folded
  only by the enum pass, which reads the provisional values either way.
- 3.5.7: a type name's runtime work is a `Vec<TypeEvaluation>` on `Cast`,
  `UnionCast`, `VaArg` and `VlaSize`, built by `type_evaluations` in
  evaluation order: variably modified `typeof` operands, then bound extents
  (through `typeof(type)` and tag members). A `TypeEvaluation::Extent` names the
  binding minted at elaboration; a `TypeEvaluation::Operand` is lowered and kept
  only if it has effects, with a binding minted by lowering. `bound_type_name`
  also binds extents inside `typeof(type)`, so the node's `ty` already names
  them and lowering never re-resolves a type name.

## Open questions

- Diagnostic order: reporting `Unimplemented` per item is the same as today.
  Moving lowering-time warnings into the elaborator can reorder warnings inside
  an item. That is accepted, but check it against the clang oracle fixtures.
