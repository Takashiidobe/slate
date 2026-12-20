# Sema passes

<!-- toc -->
- [Pass order](#pass-order)
- [Files by pass](#files-by-pass)
- [Checker modules](#checker-modules)
- [`ResolveError` policy](#resolveerror-policy)
- [Shared resolver](#shared-resolver)
- [Expression typer](#expression-typer)
- [Checker-owned rules](#checker-owned-rules)
- [Error reporting](#error-reporting)
<!-- /toc -->

How `src/sema/` turns a parsed `TranslationUnit` into an IR `Module`.
Principles:
[architecture](parser-architecture.md#checker-first-lowering-trusts).

## Pass order

Driven by `src/main.rs`.

| #   | Pass                 | Entry                                                                     | Output                                                                                                                               |
| --- | -------------------- | ------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------ |
| 1   | Reachability pruning | `reachability::filter_translation_unit`, called by the parser before sema | pruned `TranslationUnit` ([rules](ir/pipeline.md#reachability-pruning))                                                              |
| 2   | Name resolution      | `Sema::new` → `names::resolve_items`                                      | `NameResolution` + one `ItemResolution { errors, declared, references }` per top-level item                                          |
| 3   | Resolver setup       | `Sema::new` → `TypeResolver::with_names`                                  | shared `TypeResolver`; runs `pragmas::collect`                                                                                       |
| 4   | Checker              | `Sema::analyze` → `assertion::validate`, then `with_sources`              | one `hir::Item` per top-level item (groups, function bodies, asm, pragmas), `defined_symbols`, semantic and structural checks, errors and per-item diagnostics with sources attached |
| 5   | Lowering             | `Sema::lower` → `module::resolve_module` (walks the checked items, not `unit.decls`) | `Module` + warnings                                                                                                                  |
| 6   | Module finish        | `Lowerer::finish_module`                                                  | object requests, inline emission, declaration ABIs, then `effects_statements::normalize` (side-effect hoisting, unsequenced marking) |

- The checker calls `validate::check_item` for unresolved typedefs,
  non-declaration checks, and extra semicolons in every tag the item
  defines (reached through `Tag(Definition)` specifiers, nested tags
  included). It checks file-scope declaration specifiers once
  per group and each declarator as it builds the HIR. Structural diagnostics
  accumulate in source order and follow the semantic diagnostics.
- `analyze` returns `SemaErrors` on any error and `main` stops, so lowering only
  runs on a checker-clean unit.
- `parse` stops after step 4; `ir` / `--dump-ir` runs 5–6.
- [`--dump-hir`](hir-grammar.md) walks the checked items from step 4, including
  function bodies and implicit conversions.
- The resolver views in `sema/dump.rs` also reuse step 4. `Sema::type_module` reads
  checked declarations and function headers. `Sema::expression_roots` folds
  expression and return statement operands from the HIR arena, skipping the
  implicit return conversion. Neither view lowers function bodies.

## Files by pass

| Role                      | Files                                                                                                                                                                                                                                                                                                                                                                      |
| ------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Names                     | `names.rs`                                                                                                                                                                                                                                                                                                                                                                 |
| Checker                   | `checker.rs` and `checker/` (the `Checker`; see [Checker modules](#checker-modules)), `validate.rs` (per-item syntactic checks, `with_sources`)                                                                                                                                                                                                                        |
| Elaboration, on `Elaborator` | Declarator and tag resolution in `types.rs`, expression typing in `typer.rs`, HIR construction in `hir_build.rs` and `hir_layout.rs`, initializer planning in `initializer.rs` |
| Shared, on `TypeResolver` | Layout and attributes in `types.rs`, arithmetic in `operand.rs`, constant folding in `hir_fold.rs`, `fold.rs` and `initializer.rs`, entities and [C types](c-type-layer.md) |
| Shared rules and emitters | `numeric.rs` (`ResolveError`, `Context`, `binary_rule` / `unary_rule`, IR emission)                                                                                                                                                                                                                                                                                        |
| Lowering, on `Lowerer`    | `module.rs` (driver, declarations, statements), `function.rs`, `expression.rs`, `asm.rs`, `atomic.rs`, `abi.rs`, `ms_asm.rs`, `ms_asm_effects.rs`, `ms_asm_return.rs`; `initializer.rs` and `type_of.rs` have `Lowerer` halves                                                                                                                                             |
| After lowering            | `effects.rs`, `effects_statements.rs`, `sequencing.rs`                                                                                                                                                                                                                                                                                                                     |
| Generated                 | `clang_builtins.rs` (`tools/generate_clang_builtins.py`)                                                                                                                                                                                                                                                                                                                   |

## Checker modules

`sema/checker.rs` owns the pass: `validate` and its item order, the `Checker`
and `StatementContext` state, and the reporting helpers (`report`, `reject`,
`element`, `resolution`). Its children add `impl Checker` blocks and see the
private fields. Child methods that a sibling calls are `pub(super)`, which
keeps them inside `checker`.

| Module            | Responsibility                                                                                        | Checker state                                                                                                                                                                           |
| ----------------- | ----------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `declarations.rs` | Declarations, declaration attribute rules, function definitions and parameters, block literals, static assertions | The declaration tables (`initialized`, `inlining`, `declared_types`, `declared_attributes`, `unsupported_declarations`, `unprototyped_declarations`, `msvc_seen_functions`), `in_function`, `block_ranges`; resets `context` per body |
| `statements.rs`   | Statements, labels and jumps, `switch`, finally/defer/SEH/asm-goto exits, OpenMP regions               | `context`, `region`, `pragmas`, `compound_start`, `for_loops`                                                                                                                           |
| `expressions.rs`  | Expression walk (`subexpressions`), statement expressions, conversions and warnings, type-name walks   | `rejected`, `unpromoted_division*`, `in_function`, `undiagnosed_implicit_functions`; `context`, `region` and `compound_start` for statement expressions only                              |
| `constant.rs`     | ICE shape, static assertion evaluation, constant-initializer checks                                    | None: free functions over `Elaborator`. Exposes `is_integer_constant` and `InvalidConstantArithmetic::new`                                                                              |

Only `declarations.rs` touches the declaration tables, and only
`statements.rs` uses most of `StatementContext`.

## `ResolveError` policy

Defined in `sema/numeric.rs`.

| Variant                              | Meaning                                                                                         | Who returns it                                  |
| ------------------------------------ | ----------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| `Rejected(&str)`                     | Ill-formed C that every oracle rejects ([strictness](parser-architecture.md#strictness-policy)) | checker, typer, shared rule functions           |
| `InvalidOperands` / `InvalidOperand` | Typed rejection of arithmetic operands                                                          | `numeric::binary_rule` / `unary_rule`           |
| `Unimplemented(&str)`                | Valid C not modeled yet (LLVM NYI); not a rejection                                             | anywhere                                        |
| `UnsupportedBuiltin(String)`         | Known builtin without lowering; a kind of `Unimplemented`                                       | `expression.rs`                                 |
| `Internal(&str)`                     | An invariant the checker should guarantee; always a slate bug                                   | lowering                                        |
| `MissingExpressionBinding(String)`   | Identifier without a binding                                                                    | `expression.rs`                                 |
| `IntegerLiteral(String)`             | Literal with no target type                                                                     | `numeric.rs`, `operand.rs`                      |
| `Names`, `Literal`, `Layout`         | Wrapped `names::ResolveError`, `ConstExprError`, `LayoutError`                                  | name resolution, literal decoding, `TargetInfo` |
| `Located { loc, error }`             | Location wrapper from `ResolveError::at`                                                        | `Lowerer::expr` / `place` / `hir_statements`    |

Rules:

- A new rejection goes in the checker or in a rule function both passes call,
  and returns `Rejected` (or `InvalidOperand(s)`).
- `is_rejection()` is true for `Rejected`, `InvalidOperands`, `InvalidOperand`.
  The checker reports only rejections; other `typed` failures (`Unimplemented`,
  …) are left for lowering to report.
- Lowering never returns a rejection: `checked()` maps rejections to `Internal`.
  Lowering applies it when calling shared rules and `resolve_module` applies it
  to every item error and to `finish_module`.
- Never use `Unimplemented` for ill-formed code or `Rejected` for unmodeled
  code; sweeps triage by variant (`tools/corpus_sweep.py`).
- A lowering-side lookup of something the checker should have recorded (a
  conversion, an initializer target, a typer answer) fails `Internal`.
- `at(loc)` sets a location only if none is set, so the innermost node wins.

## Shared resolver

- `Sema::new` builds one `TypeResolver` from the one `NameResolution`. The
  checker walks the unit over it; `lower` takes it over and resets only
  `entities`, which it redeclares in order.
- `assertion::validate` creates an `Elaborator` borrowing the shared resolver.
  It indexes references and declarations by AST node, resolves overloads and
  memoizes typing results. These tables drop when validation returns.
  Lowering gets the checked HIR and binding-keyed facts such as
  `entities.ty(binding)`, `constants[binding]` and `aliases[binding]`.
- `define_tag` memoizes by `TagId`, including failures in `tag_failures`.
  `define_alias` memoizes by declarator `NodeId` during elaboration.
  The definition span comes from its owner (declarator, parameter or
  function). Ownerless tags use the body span. The module prints each
  definition's final state.
- `TypeId`s are numbered in source order (the checker also resolves type names
  inside expressions), VLA typedefs included.
- The checker declares everything lowering would before typing its uses:
  objects, parameters, and casts with bound extents
  ([below](#expression-typer)); parameter array
  qualifiers (`int a[restrict 4]`); linkage for functions and
  file-scope/`extern` objects; `extern void` objects; implicit function
  declarations (`NameResolution.implicit_functions`,
  `CTypes::implicit_function`). It walks every expression lowering evaluates
  (`case` labels, asm operands, array sizes, `typeof` operands).
- MSVC `__asm` fallback member lookup uses the tag bindings visible at the
  cutoff recorded by name resolution (`NameResolution.ms_asm_members`).
  The checker stores the lookup result on the HIR statement.

## Expression typer

`Elaborator::typed` (`typer.rs`) types an expression without lowering it. It
is the only place expression types and conversions are decided: lowering reads
its facts and derives no types
([architecture](parser-architecture.md#checker-first-lowering-trusts)).

- Used by the checker (every expression, children first), unevaluated operands
  (`sizeof`, `_Generic` control, `typeof`, `__auto_type` initializers, classify
  and derived-signature builtins), and `typeof` resolution (`expression_type`).
  Nothing is lowered speculatively.
- `PendingCompoundLiteral` supports early folding of constexpr and vector
  literals. The checker supplies storage duration, alignment and a plan
  through `complete_compound_literal`. The elaborator uses `constexpr_values`
  to build HIR constants for folded reads.
- `Elaborator::typed_expr` memoizes a `TypedExpr` containing both the type
  facts and the finished `ExprId`. Only successes are memoized because an
  enum body can be typed before its enumerators exist. The checker reuses
  the selected operand's ID for parentheses, `_Generic` and
  `__builtin_choose_expr`.
- `Lowerer::expr` and `place` take an `ExprId`. Conversions are HIR steps,
  builtins carry their signatures and statements reference their operands
  directly. HIR declarations carry initializer plans and bound extents.
- Still decided in lowering, by design: `enum_operand` before a condition (`&&`,
  `||`, `!`), since a truth test is an emitter step, not a C conversion;
  `lvalue_conversion` of the place a `read` loads; literal, character-constant,
  `__builtin_types_compatible_p` and `__builtin_classify_type` values, decoded
  from the facts. Each HIR declaration holds its resolved type or error.
  The checker stores merged types in `ObjectDecl::merged`,
  `FunctionHeader::redeclared` and `FunctionDeclaration::redeclared`.
- A typed `sizeof` operand is not lowered unless it is a VLA.
- Null pointer constants: `integer_constant_zero`, an ICE by 6.6p6 operand rules
  that folds to zero (`(void *)(1 - 1)` yes; `(void *)(0, 0)`,
  `(int)(0.0 + 0.0)`, `(size_t)(void *)0` no). Used by `null_pointer_constant`,
  pointer `?:` and `Checker::comparison_warning` (`-Wpointer-integer-compare`,
  `-Wcompare-distinct-pointer-types`, also in unevaluated operands, as clang); a
  cast of a zero ICE lowers to `null<ptr<T>>`.
- `constant_value` types the root once. The constant folder follows HIR
  operands and applies the conversions recorded in `Convert` nodes.
- `__func__` reads `function_names`. Locals declared inside a statement
  expression are declared in `entities` by the checker's walk, which runs
  before anything types the expression (see [hir](hir.md)). While `derive`
  resolves a prototype, its parameters are visible through
  `prototype_parameters`, consulted after `entities`.
- VLA extents are bound when the elaborator first meets the size expression
  inside a function (`bind_extents`, `bind_declaration_extents`,
  `bound_type_name` in `hir_layout.rs`). `TypeResolver::next_binding` mints the
  `BindingId` and records it in `extents` and `bound_extents`, so types are
  `vla<T, %id>` from the start and are memoized like any other. Bound: object
  and typedef declarators, `typeof(type)` specifiers, the parameters of a
  definition or block literal (`definition_parameters`), casts,
  compound literals, statement-expression locals, gcc variable record members
  (`define_tag`), and layout and `va_arg` type names. A function type's own
  parameters keep `vla<T, *>` (`signature_parameters`), so callers never see the
  callee's bindings.
  - `provisional_extents` is left for what is never evaluated: prototype
    scope, forward parameter declarations, `_Generic`
    associations, and size expressions that fail to type (the error is reported
    by the checker's own walk).
  - A constant `sizeof`/`_Alignof` answer unbinds the extents bound inside its
    unevaluated operand (`Type::unbind_extents`), so the annotation never names
    a binding that is not captured.
  - `sizeof` lowers a VLA operand and keeps it if it has effects (capturing an
    extent counts).
  - The owner of a type lists what it evaluates as `Vec<TypeEvaluation>` in
    evaluation order (`declaration_evaluations`): `DeclGroup` for the
    specifier, each `Decl` and evaluated `ParameterDecl` for its declarator,
    `CompoundLiteral` and the type-name nodes for their type name. Lowering
    emits one capture per bound extent and keeps a VM `typeof` operand only if
    it has effects.

## Checker-owned rules

The checker rejects and records; lowering executes the record. Lowering's
remaining guards (`Internal` on an impossible shape) are not rules.

- **Statements** (`StatementContext`, reset per function): `break` / `continue`
  / `case` / `default` / `[[fallthrough]]` outside their construct; non-integer
  switch; unfoldable case label; non-pointer computed goto; non-scalar
  condition; value `return` in a void function (a void operand is allowed and
  lowered as a statement then `return`); valueless `return` per flavor;
  fallthrough on a non-empty statement (non-gcc); nested function definitions
  (non-gcc). `constant_value` folds `?:` without requiring the unselected arm to
  be constant (`case (1 ? 1 : i)`). The checker groups statement macro
  regions and records pragma placement and fallthrough annotations.
  `Lowerer::hir_statements` consumes the checked body. Nested functions use
  the reference ranges from name resolution for capture analysis, including
  references in declaration initializers.
- **Declarations**: shared `module::linkage`, `symbol_attributes`,
  `function_symbol`, `deduced_initializer` / `inferred_base` / `check_inferred`
  (`auto`, `__auto_type`), `attribute_error` (warning-free half of
  `check_attributes`). Restated in `Checker::object_rules`: void object;
  function initializer / thread-local / block-scope `static`; thread-local
  automatic; block-scope `extern` initializer; constexpr without initializer;
  VLA initializer; static VLA; weakref / selectany linkage; multiple
  initializers (`Checker::initialized`). Arrays of `void` never resolve, so
  `validate.rs` checks them syntactically. Conversions to or from an incomplete
  enum are rejected by `classify_conversion`.
- **Conversions**: recorded per operand by `record_conversion`
  ([c-type-layer](c-type-layer.md#conversions)).
- **Initializers**: one walk, in the checker. `initializer_plan`
  (`initializer.rs`) walks the current object over types (brace elision ignores
  an already-claimed designator; a union is full once any member is written)
  and returns a `hir::InitializerPlan`: an ordered list of writes, each a path
  of `(AggregateTarget, QualType)` steps and an element, string, complex,
  braced (replace the subobject) or open (create it if absent) value. An
  element or complex part is an `ExprId` already converted to the destination
  (its operand steps plus the assignment cast, `converted_element`); a string
  names its `StringLiteral` node. The plan lives on `ObjectDecl.initializer`
  or on the `CompoundLiteral` node (`compound_literal_plan`; constexpr and
  vector literals are planned when the node is built). Designated ranges keep
  their `Range` step; the continuation after a designator uses the range's last
  element. Folding (`fold_initializer`) and emission (`Lowerer::initializer_value`)
  run the same writes through `Builder`, merging overlaps (`partitions`,
  `write`), and never look at the AST. `inferred_array_length` runs the same
  walk unchecked and reads its reach.
- **Expressions**: each rejection is reported once, at the innermost expression
  (`rejected_at`). The typer owns lvalue / const targets, `&` of bit-field /
  register / vector element / rvalue, members, `->`, callees and argument
  counts, subscripts and pointer arithmetic (`pointer_offset`,
  `require_pointer_element`), conditions, `?:` operands, `sizeof`/`_Alignof` of
  incomplete types and bit-fields, bit casts, `__builtin_convertvector`,
  `va_arg` and `va_*`, custom and atomic builtin operands. Shared with emitters:
  `numeric::binary_rule` / `unary_rule` (called by `emit_binary` /
  `emit_unary_arith`), `atomic::fetch_rule`, `AtomicBuiltin::operands`,
  `asm_operand_rule`, `typeof_expression`. `sizeof` of a record with a failed
  definition (`failed_definition`) is left to the definition's own error.
- **Type resolution**: `Checker::resolution` reports the first rejection per
  declaration. `declare_object` merges through `merge_redeclaration` after
  `inherit_convention` (and `apply_convention` for definitions), so conflicting
  types and conventions are reported at the declarator. A definition's parameters are
  declared (with bound extents, tags included) before its function type
  resolves, so `int f(int T, int a[sizeof(T)])` sees the parameter `T`.
- **FP pragmas**: the checker runs its own `FloatingPragmas` / `FloatingRegion`,
  restored at each compound; a pragma right after `({ ... })` is rejected, as
  clang does.

## Error reporting

- Up to 20 errors (clang's `-ferror-limit` default), then "too many errors
  emitted, stopping now". Any error means no IR. The limit lives in
  `with_sources`, shared by `analyze` and `lower`. `-ferror-limit` is not
  accepted.
- The checker's per-item warnings go to `item_diagnostics` and are replayed when
  lowering reaches the item, so order is unchanged. An item whose diagnostics
  include an error (default-error or `-Werror`) moves them all into the
  checker's errors.
- Lowering reports no C-rule diagnostics; every warning is emitted by the
  checker at clang's or gcc's reporting point. Lowering's one warning is
  `speculation-barrier`, which reports what slate's emitter drops.
  `-Wdeprecated-non-prototype` comes from the checker: the call warning after
  the call is typed (`call_without_prototype`), and the prototype conflict
  against the latest unprototyped, non-implicit declaration of the binding
  (`prototype_conflict`), before a prototyped definition's body and after a
  K&R definition's body. Fixture: `deprecated_non_prototype_conflicts.c`.
- Name errors: unresolved references are recorded and visiting continues
  (`int a = undeclared, b;` still binds `b`); other name errors end the item and
  reset to file scope. `analyze` reports unknown typedef names; `lower` reports
  the rest and skips items with name errors.
- Lowering errors reset per-function state (`reset_after_failed_item`) and
  continue with the next item. Locations come from `ResolveError::at`; errors
  outside any expression or statement fall back to the top-level declaration.
- Poisoning: bindings declared by a failed item are poisoned; a later item's
  lowering error is dropped if it references one. Checked before the failed
  item's own bindings are poisoned, so a recursive function still reports. Name
  errors are never dropped.
- `finish_module` runs only on an error-free unit.
- Fixtures: `sema_reports_all_errors.c`, `sema_poisoned_declaration.c`,
  `sema_error_limit.c`.
