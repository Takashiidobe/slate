# Control flow and side effects

<!-- toc -->
- [Function bodies](#function-bodies)
- [Structured control flow](#structured-control-flow)
  - [Library asserts](#library-asserts)
  - [Counted loops](#counted-loops)
  - [Structured exception handling](#structured-exception-handling)
  - [OpenMP regions](#openmp-regions)
  - [Statement attributes](#statement-attributes)
  - [Nested functions](#nested-functions)
  - [Materialized function ends](#materialized-function-ends)
- [Side-effect hoisting](#side-effect-hoisting)
  - [Evaluation order per compiler](#evaluation-order-per-compiler)
  - [Statement expressions](#statement-expressions)
  - [Block literals](#block-literals)
- [Unsequenced effects follow clang](#unsequenced-effects-follow-clang)
- [Resolved away before the IR](#resolved-away-before-the-ir)
- [Pragmas](#pragmas)
<!-- /toc -->

Part of the [IR spec](../ir-spec.md). Statement forms are in the
[grammar](../ir-grammar.md#statements).

## Function bodies

- A body is a list of statements holding typed expression trees. A list (not a
  scope) so a multi-declarator declaration needs no invented C scope.
- Expressions are side-effect-free except calls. Every node has a `NodeId` and a
  concrete type.
- Locals and globals are referenced by `BindingId`, fields by index. Names like
  `c` and `c#1` are printer spellings, not identity.

## Structured control flow

Control flow keeps its source form: `if`, `while`, `do`/`while`, `for`,
`switch`, labels, `goto`, computed goto, and blocks lower as themselves, not as
`loop` + `break`. The source shape tells the Rust rewriter what the ideal form
was.

- Controlled bodies keep explicit `Block`s; `Null` differs from an empty block.
  `for` keeps its initializer list, optional condition (omitted means
  unconditional), and optional increment. `if` and `switch` also carry an
  `init` statement list for C2y selection declarations (`if (T x = e; cond)`,
  `switch (T x = e; disc)`), scoped to the selection statement and printed as
  `init:` when non-empty.
- Conditions become explicit `bool` values.
- Loops and switches have ids. `break` names the nearest loop or switch;
  `continue` the nearest loop, through a switch. C2y `break label;` and
  `continue label;` name the labeled statement's id, which may be any enclosing
  loop or switch. Rust lowering consumes these ids and never re-searches parents
  or label names.
- Continuations: `for` → increment, then condition; `while` → condition;
  `do`/`while` → trailing condition.
- Case labels keep their switch id even nested in loops (Duff's device) and stay
  nested statements, not flattened arms. Statement order and absent `break`s
  encode fallthrough. Case endpoints (and GNU ranges) fold to the promoted
  switch type.
- `[folded=V]` on `if` and `switch` (`sema/folded_branches.rs`, after
  `constant_asm_operands`) records that the condition or discriminant folds to
  `V`, as clang's `EmitIfStmt`/`EmitSwitchStmt` see it; a condition with an
  unanswered `llvm.is.constant` does not fold (see builtins). Arms are never
  removed. An `if` gets it only when its dead arm holds no label and no case of
  an enclosing switch; a `switch` only when its body holds no label and no case
  of another switch. Rust lowering keeps every arm and emits each
  `size_of`/`align_of`/`offset_of` leaf of a folded condition as
  `const { size_of::<T>() }`, so rustc's MIR drops the dead arm even at `-O0`;
  only the leaf is wrapped because `ConstBlock` is opaque to rewrites. The
  goto/asm-goto state machine jumps to the live target and drops states only the
  dead arms reached. A folded switch with fallthrough arms lowered as a case
  loop starts at the live arm and lowers only the arms it falls into. Dead arms may hold asm that is invalid for the operand
  width (`__get_user_size`) or calls to undefined functions (`__get_user_bad`),
  which C never instantiates (`ir_folded_branches.c`,
  `x86_64/asm_folded_size_dispatch.c`).
- Labels, `goto`, and `label_addr<ptr<void>>` use label `BindingId`s, distinct
  for GNU local labels. Computed goto keeps its pointer operand.
- `Statement::LabeledBlock { id, body }` (`block %N`) is a block that
  `break %N` leaves; it has no `continue`. Sema never emits it. The
  slate-analysis goto-structuring transform creates it for forward gotos and
  takes the id from `Module::fresh_binding` (`Module::next_binding` is one past
  the largest id sema allocated). Rust lowering emits a labeled block.
- `Statement::Defer(body)` (`defer { ... }`) is a TS 25755 `_Defer` statement
  under `-fdefer-ts`, executed in reverse registration order at enclosing block
  exit. Side effects in the deferred statement hoist inside `body`, not into
  the enclosing block.
- Fixtures: `ir_control_*.c`, `ir_defer.c`.

### Library asserts

A standard-library `assert` is `Statement::Assert { condition, message,
debug_only }`, whatever its libc expands to. `debug_only` is set under `NDEBUG`. `sema/library_assert.rs` builds it
from the `asserted` text of a
[macro expansion](../preprocessor.md#macro-invocations), never from the
expansion's shape. A project's own `assert` macro is ordinary code.

- The condition is the evaluated use of the macro's argument. Uses inside
  `sizeof` and similar operands are skipped. Its effects run once, before the
  statement.
- `X && "text"`, `"text" && X` and `!"text"` move the text to `message`. Only
  8-bit strings are split out. A byte that is not UTF-8 becomes U+FFFD.
- A condition that folds to false becomes `condition: None`, which never
  completes. Its message is the text, or `assertion failed: <source>`.
- A condition or message that is an argument of a macro enclosing the assert is
  not split or folded, so one macro body fits every call. The `parent` links
  decide this, not macro structure, so the IR is the same with and without
  structure (`--merge` checks that).
- A condition that folds to false under `NDEBUG` is
  `debug_assert(false, "...")`, which does complete.
- Under `NDEBUG` the expansion drops the argument. The preprocessor keeps its
  macro-expanded tokens (`pp/invocations.rs`), the parser parses them after the
  end of the file's tokens (`parser/discarded.rs`) into
  `TranslationUnit::discarded_asserts`, keyed by the `(void)0` node, and name
  resolution and the checker visit them where the assert is. Their errors and
  diagnostics are discarded.
- An `NDEBUG` assert emits nothing when its condition:
  - doesn't parse or type-check, or names something not visible there (an
    undeclared `__builtin_` function is allowed);
  - uses `__COUNTER__`, writes, declares a tag, or contains a statement
    expression, block, compound literal, `va_arg` or label address;
  - needs a hoisted statement. Direct calls don't: the hoister treats them as
    effect-free here, so `p && valid(p)` stays one expression;
  - is inside an OpenMP region.
- Sema keeps conditions whose calls or volatile reads may have effects. The
  slate-analysis [debug-asserts](../slate-analysis.md#debug-asserts) pass drops
  them.
- Reads in a kept condition are ordinary reads for every analysis.
- Fixtures: `library_assert.c` and `library_assert_ndebug.c` for Linux (glibc and musl), macOS, FreeBSD,
  Android and MSVC.

### Counted loops

`slate-analysis` (`counted_loops.rs`, on [def-use](../slate-analysis.md#def-use))
proves that a `for` index runs over a range and records it as a fact keyed by
the `for`'s id, not in the IR (`slate-8ge7.8`).
Inside the body the index holds a value in that range, only the increment writes
it, and `end` has the same value at every condition check, so the loop runs
exactly like `for i in start..end` in Rust. `start` and `end` are copies of the
index's initializer and the condition's bound. The `init`, `condition` and
`increment` stay as they are. A `for` is counted only when:

- The last init statement declares the index: an integer local with automatic
  storage, not `volatile` or `_Atomic`, no `register` asm name, no `cleanup`. A
  loop whose index is declared before the `for` is not counted, since the index
  can be read after it.
- No statement in the function takes the index's address or names it as a place
  other than a direct read or write (array decay, asm operand, OpenMP clause).
- The condition, with no hoisted statements, is `lt(read i, end)` or
  `gt(end, read i)` with the index's own type, so `char` and `short` indices
  (compared after promotion) are not counted. `le`/`ge` is counted only when
  `end` is a constant below the type's maximum: `i <= UINT_MAX` loops forever in
  C, while Rust's `0..=u32::MAX` stops.
- `end` is built from constants, conversions, arithmetic and plain reads of
  parameters or automatic locals that pass the same address and qualifier checks
  as the index. A global bound is not counted, since any call can change it.
- The increment, after substituting any hoisted temporaries, is an update of the
  index by `add(old, 1)` (`i++`, `++i`, `i += 1`) or a write of `add(read i, 1)`
  (`i = i + 1`), and does nothing else.
- The body writes neither the index nor any binding `end` reads, and contains no
  label, no `case` or `default` of a switch outside the body, no asm, no SEH
  `__try`, and no OpenMP region.
- Fixtures: `crates/slate/tests/fixtures/for_range_counted.c` and
  `for_range_rejected.c`. A `case` whose switch is outside the body cannot be
  written in defined C, since the jump skips the index's initializer, so no
  runtime fixture covers it.

Slate (`lower_counted_for` in `frontend/lowerer/statements.rs`) lowers a counted
`for` to `'__slate_break_N: for i in start..end` (`end + 1` when inclusive),
after the init statements before the index's `let`. `start` and `end` are
evaluated once, as in C, where `end` is invariant. `continue` becomes
`continue '__slate_break_N`, so no continue block is needed; `LoopLabelElide`
drops the label when nothing nested needs it. Slate keeps the `loop` lowering
when the index is over-aligned, its initializer reads the index, or its Rust
name is shared with a parameter or a local that is not a counted index. The
interprocedural passes do not track scopes, and a `for` pattern that shadows a
pointer parameter would be rewritten as that parameter. Fixture:
`crates/slate/tests/fixtures/for_range_counted.c`.

### Structured exception handling

- `Statement::SehTry { id, body, handler }` keeps MS `__try` as written;
  `SehHandler` is `Except { filter, body }` or `Finally(body)`. `SehLeave(id)`
  names the innermost `__try` whose body encloses it.
- The filter is an `evaluation` like a loop condition: its effects stay attached
  (`__except (r = f())`), since it runs once per exception. Its value is
  integer-typed (enums lowered, comparisons `bool`); consumers narrow it to 32
  bits as clang does (`long` on Windows).
- `_exception_code`, `_exception_info`, `_abnormal_termination` and their `__`
  spellings lower to `ValueKind::Seh(SehIntrinsic)`, effect-free reads of the
  active exception (`u32`, `ptr<void>`, `i32`), not calls.
- Checker (`sema/checker/statements.rs`, `sema/seh_scopes.rs`): `goto` into a `__try`
  body, `__except` block or `__finally` block is rejected with clang's "cannot
  jump from this goto statement to its label" (each of the three is its own
  protected scope; `seh_scopes::label_scopes` records each label's scope path
  per function). Leaving the innermost `__finally` by `return`,
  `break`/`continue` (named or not), `__leave` or `goto` warns
  `-Wjump-seh-finally`.
- Slate has no Rust lowering; a function with SEH is a lowering barrier.
- Fixtures: `clang/windows/x86_64/ir_seh.c`,
  `error/clang/windows/x86_64/seh_misuse.c`,
  `suites/clang-test/*/windows/*/CodeGen__exceptions-seh*.c`.

### OpenMP regions

- `Statement::OmpParallel(OmpParallel)` is `#pragma omp parallel`. `num_threads`
  is converted to `unsigned int` (libgomp's parameter) and `condition` (the `if`
  clause) to a truth value; both are hoisted before the region, so they are
  evaluated once by the encountering thread.
- `private` lists one `OmpPrivate { original, copy, firstprivate }` per
  `private`/`firstprivate` variable. `copy` is a fresh automatic `Variable` with
  the original's type and no initializer; the body refers to `copy` only (name
  resolution declares it in a scope around the body). A `firstprivate` copy
  starts as the original's value at region entry. Globals can be privatized too.
- `shared` lists, as `OmpShared { binding, ty }`, the automatic variables and
  parameters declared outside the region that the body references, explicit
  `shared` or implicit, in first-reference order. `ty` lets the backend capture
  a VLA by its element pointer. Globals and static locals are shared but not
  listed: they need no capture.
- Checker (`sema/checker/statements.rs`): clause variables must be variables, at most
  once across data-sharing clauses; a `private` variable cannot be const;
  privatized variables must be complete and not variably modified (VLA copies
  are unsupported). `num_threads` must be an integer, `if` scalar.
  `default(none)` requires every outer variable the body references, globals and
  static locals included, to be listed. `return`, `break`/`continue` (named or
  not) and `goto` that leave or enter a region are "invalid branch to/from
  OpenMP structured block" (gcc's wording; region scopes join the SEH scope
  paths for `goto`).
- Rust lowering for parallel regions: [OpenMP lowering](../openmp-lowering.md).
- `Statement::OmpFor` carries schedule, `nowait`, private copies, a vector of
  canonical `OmpLoop` descriptors, and the innermost body. Vector length is the
  effective collapse depth. Each descriptor contains the private iteration
  variable, lower/upper bounds converted to its type, comparison, step and
  add/sub direction. Pointer steps use `ptrdiff_t` in elements. Reversed
  comparisons are normalized; signed, unsigned and pointer iterators and both
  declaration/assignment initializers are supported.
- `parallel for` is an `OmpParallel` whose body is an `OmpFor`: parallel clauses
  and explicit private copies stay on the outer region, schedule and loop
  descriptors on the inner region. Schedule chunk references bind before
  privatization and participate in the parallel region captures. Iteration
  variables are implicitly private, including under `default(none)`.
- Loop checker rejects noncanonical initializers, conditions, increments,
  nonintegral/nonpointer iterators, self-dependent upper bounds and nonintegral
  chunks. GCC accepts nonpositive constant chunks with a warning; Slate emits
  `-Wopenmp` for those constants. Runtime chunks must be positive.
- MSVC ignores `collapse` (C4849), including nonconstant/repeated clauses; only
  the outer loop is distributed. It rejects schedule modifiers/auto. Oracle
  checks: clang/gcc `-fopenmp -fsyntax-only`, cl.exe `/openmp /Zs`.
- Collapse depth currently accepts literal/arithmetic expressions; semantic
  constants such as enum names/`sizeof` are tracked by `slate-3amj.24.19`.
  Nonrectangular and imperfect nests are tracked by `slate-3amj.24.20`. `OmpFor`
  is a Rust lowering barrier pending `slate-3amj.24.8`.
- Fixtures: `{gcc,clang}/linux/x86_64/openmp_parallel.c`,
  `msvc/windows/x86_64/openmp_parallel.c`, corresponding `openmp_for.c`, and
  `error/*/*/x86_64/openmp-*.c`.

### Statement attributes

- `[[fallthrough]];` is a null statement with source metadata; an attribute
  statement without it is a null statement. Outside a switch it is an error
  except under gcc, which accepts it (a pedwarn) and gets no metadata.
- `[[x]] stmt` lowers to `stmt`, dropping the attributes (clang and gcc only
  warn). `fallthrough` on a non-empty statement is an error except under gcc,
  which ignores it.
- A nested function definition is an error under clang and MSVC; under gcc it
  lowers to `Statement::NestedFunction` (see
  [Nested functions](#nested-functions)).

### Nested functions

GNU nested functions (gcc only) lower to `Statement::NestedFunction` at their
definition point: an internal-linkage `Function` plus `captures`, the enclosing
locals it uses, each with its object type. Captures are always by reference.

- Captures are transitive: a nested function that calls a sibling or an inner
  nested function also captures that callee's captures, unless they are declared
  inside the caller itself. Mutual recursion reaches a fixed point.
- Only automatic locals and parameters of enclosing functions are captured;
  statics and globals are referenced directly.
- A nested definition gets its own binding even when it shares a name with a
  global or an outer nested function. `auto int f(int);` in block scope
  forward-declares a nested function; it has no linkage and is not emitted as a
  module function.
- Taking the address of a nested function that captures locals needs a static
  chain or trampoline and is a slate barrier (`slate-parser-dyd.56.2`). A
  capture-free nested function is an ordinary internal function and may be
  address-taken.
- Non-local `goto` to a label of an enclosing function is not supported
  (`slate-parser-cxg.17`).

### Materialized function ends

| Case                                          | IR                                                                                                  |
| --------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| C99+ `main` falling off the end               | `fallthrough=ret_zero`                                                                              |
| `void` function falling off the end           | `fallthrough=ret_void`                                                                              |
| non-void function reaching the end            | `fallthrough=ub_if_used`                                                                            |
| `noreturn` or naked function reaching the end | `fallthrough=ub`                                                                                    |
| valueless `return` in a non-void function     | `return`, same meaning; accepted only under gcc C89/gnu89 and MSVC (C4033)                          |
| `return expr` in a `void` function            | `expr` evaluated as a statement, then `return`; accepted only under gcc C89/gnu89 or `-fpermissive` |

## Side-effect hoisting

Rust has no compact form for C's embedded effects, so a final sema pass
(`src/sema/effects.rs`) pulls them into statements:

- `a = b` becomes `Statement::Write` on a place. A discarded non-atomic
  compound assignment, `++` or `--` stays one `update` expression statement
  (`result=new`, the old value as `old<T>`). Its place is evaluated once: an
  address with effects, or one that is not safe to repeat, is saved first. An
  automatic compound literal is never safe to repeat, because naming it again
  runs its initializer again, so its address is saved
  (`ir_compound_literal_update.c`). It
  still expands into temporaries and a `Write` where the result is used, where
  the computation has effects, and where its effects are unsequenced
  (`ir_update_statements.c`). Where the result is used, a
  non-constant stored value is bound to a `[synthetic]` temporary first, so
  `x = y = f()` calls `f` once and `b = (i = i + 1)` does not recompute `i + 1`
  after the write; `x = y = 0` chains the constant without re-reading `y`. A
  store to a bit-field yields the value cut to the field's width (C11 6.5.16p3):
  `widen<u32>(truncate<u8b>(v))` for `unsigned bf : 8`, also for prefix
  `++`/`--` and compound assignment.
- Postfix forms snapshot the old value in a `[synthetic]` temporary; the write
  targets the once-evaluated place. `f(i++)` always snapshots; removing unneeded
  temporaries is the analysis pass's job.
- Calls stay values. When an operand hoists statements, an earlier sibling is
  first spilled to a `[synthetic]` temporary if it has effects (a call) or reads
  something those statements can change. `sema/footprint.rs` decides that from
  what each side reads and writes: a call can change pointed-to memory, globals
  and locals whose address escapes, but not private locals. So
  `plain(p) + (g = 1)` calls `plain` before the write, and clang's
  `g + (k = f())` reads `g` before calling `f`. This applies to arithmetic,
  comparisons, call arguments and indirect callees, pointer offsets and
  differences, aggregates, and intrinsics (`ir_effects_call_before_hoisted.c`).
- Operands are otherwise left to right. Where that differs from the compiler,
  `sema/evaluation_order.rs` picks the order
  ([evaluation order per compiler](#evaluation-order-per-compiler)).
- `--flavor=gcc` on x86 (x86_64, i686) evaluates call arguments right to left
  after the callee, as gcc does at every `-O` level: `pair(a(), b())` calls `b`
  first. With more than one effectful operand, all but the last one evaluated
  are spilled in that order. gcc on aarch64 and arm, clang, and MSVC keep left
  to right. `__builtin_stdc_*` calls also keep source order, because gcc
  expands them in its parser rather than emitting a call. Plain reads follow
  the same order, so `pair(f(), g)` reads `g` first. Initializers are left to
  right for every flavor
  (`gcc/linux/{x86_64,aarch64}/ir_effects_call_argument_order.c`,
  slate `fixtures/gcc/call_argument_evaluation_order.c`).
- `&&`, `||`, `?:` with effectful operands become `Statement::If` writing a
  per-branch result temporary (`void` operands discard). A direct call to a
  `[memory=none]`/`[memory=read]` function is not an effect, so `a && square(b)`
  stays `logical_and` (`ir_const_pure_calls.c`).
- Comma lowers left to right; the last operand is the value.
- Effects in a loop condition or `for` increment stay attached as an
  `evaluation` block (statements, then the value), rerun per iteration:
  `while { ch = getc(f); ch != EOF } {}` is valid Rust. The increment yields
  `void`; a `do`/`while` condition runs after the body.
- Synthetic temporaries print `let %id: ty [synthetic] = ...` and never enter
  name resolution.
- Fixtures: `ir_side_effects_hoisted.c`, `ir_effects_sequencing.c`.

### Evaluation order per compiler

C leaves most operand order unspecified. Slate uses clang's order for the clang
and MSVC flavors, and gcc's order for the gcc flavor. `EvaluationOrder` holds
the rules. A value is saved in a temporary only when the order can change the
result.

| Case | clang, MSVC flavor | gcc |
| --- | --- | --- |
| `g + f()`, `g < f()` | `g` first | `f` first |
| `g - f()` | `g` first | `g` first |
| `*p + f()` | `*p` first | `*p` first |
| `-g + f()` | `g` first | `f` first |
| `2 * g + 1 + f()` (`int`) | `g` first | `g` first |
| `*w() = g` | `g` first | `w` first |
| `*w() = f()` | `f` first | `w` first |
| `*w() += g` | `g` first | `w` first |
| `*w() += f()` | `f` first | `f` first |

- gcc swaps the operands of commutative operators and comparisons when the left
  is a variable or address and the right is neither that nor a constant. A cast
  that changes the mode blocks the swap. Integer `*` and wrapping `+` ignore a
  constant factor or term on the left, and `-a + b` runs as `b - a`.
- cl.exe's own order is deliberately not followed. It depends on operand kinds,
  embedded assignments and control flow, differs between x64 and x86, and
  changes between `/Od` and `/O1` or `/O2`, where it also depends on the
  surrounding code. No fixed rule matches every build, so code that relies on
  cl.exe's order can behave differently once translated (`slate-5exy.20`,
  `slate-5exy.21`). Runtime MSVC fixtures must not depend on unspecified order.
- clang's order did not change with the optimization level. gcc's changed only
  under `-Ofast`, through associative math.
- Known mismatches: gcc associative math and `if (g - f())` (`slate-5exy.19`).
- Fixtures: `{clang/linux,gcc/linux,msvc/windows}/x86_64/ir_evaluation_order.c`,
  slate `fixtures/evaluation_order.c`, `gcc/evaluation_order_gcc.c`.

### Statement expressions

`({ stmts; e; })` lowers to `ValueKind::StatementExpression(Evaluation)`, always
effectful and always removed by hoisting:

- value used: a synthetic `let %t: T;` then a block ending in a write to `%t`,
  and the expression reads `%t`;
- value discarded or `void`: the block alone.

The block keeps its scope; `return`, `break`, and `goto` inside it act on the
enclosing function and loops, as in gcc. Under `&&`/`||`/`?:` it goes through
the same `if` lowering (`ir_statement_expressions.c`).

### Block literals

`^ret(params){ ... }` (clang `-fblocks`) lowers to
`ValueKind::Block(BlockLiteral { function, captures })` with type
`block<fn(...) -> ret>`. `function` is a hoisted-in-place `Function` (own
parameters, body and fallthrough, linkage internal) whose `return` statements
act on the block, not the enclosing function. `captures` lists the enclosing
locals the body references, in first-use order; `by_reference` marks `__block`
variables, which the backend must keep in shared storage (their `Let` carries
`byref`, printed `[byref]`); `ty` is the captured variable's type. Everything
else is captured by value at block creation. Assigning a captured non-`__block`
variable is rejected by the checker. A call through a block pointer is a `Call`
with an indirect callee whose value has the block pointer type. The printer
shows the literal inline as `block_literal<T, %F, captures=[..]>` and its body
as a `block_fn %F` after the holding statement. Fixture: `block_literals.c`.

## Unsequenced effects follow clang

Where C leaves two effects on one object unsequenced (C11 6.5p2) there is no
order to reproduce and the oracles disagree. With `i = 1`, `f(i++, i++)` where
`f(a, b) = a * 10 + b`:

| Compiler   | Result | Arguments |
| ---------- | ------ | --------- |
| clang 22   | 12     | `f(1, 2)` |
| gcc 16     | 21     | `f(2, 1)` |
| MSVC 19.51 | 11     | `f(1, 1)` |
| slate      | 12     | `f(1, 2)`; 21 under `--flavor=gcc` on x86 |

- slate hoists left to right, like clang and like Rust's argument order, except
  where the flavor's order rules above say otherwise. Those rules are for code
  with an unspecified order, but they also decide some unsequenced cases, such as
  `f(i++, i++)` under gcc on x86. Nothing else about unsequenced code is
  emulated.
- Statements committing to the arbitrary order are marked, as other UB is:
  `let %18: i32 [synthetic, unsequenced] = ...`, `write<i32, unsequenced>(..)`.
  The interpreter reports UB when execution reaches a marked statement.
- `sema/sequencing.rs` decides it. A location is a binding (or the object a
  pointer binding points at) plus the path of members and constant subscripts,
  so `x.a++`/`x.b++` and `b[0]`/`b[1]` don't conflict. Unknown subscripts
  and optional branches within an operand are skipped by this check. A
  conflict is one location a prefix of the other with at least one write.
  Groups include a call's callee and arguments, both operands of an arithmetic
  or comparison operator, and both operands of an assignment. The assignment's
  store can conflict with right-hand writes that remain unordered with respect
  to its value computation. A comma's left operand and a call's argument
  effects complete before the assignment stores the result.
- Effect hoisting annotates the statements and remaining values of effectful
  call, arithmetic, comparison, pointer arithmetic, subscript, and intrinsic
  operand groups. The group begins before its first evaluation and retains
  operand membership when a value spills to a temporary. The interpreter
  compares executed reads and writes in different operands by frame slot or
  allocation and bit range. Each evaluation starts a fresh group, and function
  bodies run in their own frames. `--show-sequencing` prints the markers
  ([grammar](../ir-grammar.md#metadata)); without it, saved IR loses these
  checks.
- Assignments use the same groups, with the place as operand 0 and the stored
  value as operand 1. The statement holding the final store is marked
  `AssignmentStore`: it follows both value computations, so it conflicts only
  with operand writes still pending at that point. Writes that finish before the
  operand's value are marked `CompletedBeforeResult`: comma left operands, call
  arguments, `&&`/`||` left operands, `?:` conditions and statement expression
  bodies. A compound assignment's read of its target belongs to operand 0, so
  `i += (i++, 1)` is still unsequenced.
- Sema marks a builtin's lowered value `BuiltinCall`, so `x =
  __atomic_fetch_add(&x, 1, 5)` is sequenced like any other call even though it
  lowers to an `Update`.

## Resolved away before the IR

- `_Generic`: the controlling operand is typed (unevaluated: temporary bindings
  and string globals roll back) after lvalue conversion but not promotion; only
  the selected association is lowered. A selection is a place when the selected
  expression is (`_Generic(..) = v`, `&_Generic(..)`)
  (`ir_generic_selection.c`).
- `__builtin_choose_expr(c, a, b)`: `c` must be an integer constant; the
  selected operand replaces the call and supplies the type. The other is
  name-resolved and type-checked but not evaluated.

## Pragmas

Pragmas are never IR nodes. `sema::pragmas` resolves them in one ordered walk
(including `StmtKind::Pragma` in bodies) into lookups keyed by `TagId` (packs)
or symbol name, because tag bodies are laid out on demand rather than in source
order. Owners consume them: `pack` and `ms_struct` → record layout
([types](types.md#pragma-pack-and-ms_struct)); `weak`, `visibility`,
`redefine_extname` → `SymbolAttributes`; floating pragmas →
[operations](operations.md#floating-pragmas). An explicit attribute always wins,
so `apply` fills only fields the declaration left open.
