# slate-analysis

<!-- toc -->
- [Boundary](#boundary)
- [Where a rewrite belongs](#where-a-rewrite-belongs)
  - [Dead code](#dead-code)
- [Transform stage](#transform-stage)
  - [Pass scopes](#pass-scopes)
  - [Debug asserts](#debug-asserts)
  - [Storage order](#storage-order)
  - [Const-fold](#const-fold)
  - [Truth canonicalization](#truth-canonicalization)
  - [Truth locals](#truth-locals)
  - [Labeled blocks](#labeled-blocks)
  - [Casts are lowering, not a
    transform](#casts-are-lowering-not-a-transform)
- [Keys](#keys)
- [Call resolution](#call-resolution)
- [Scaling rule](#scaling-rule)
- [Pointer capabilities](#pointer-capabilities)
- [String views and libc calls](#string-views-and-libc-calls)
- [Byte buffers and mem\* calls](#byte-buffers-and-mem-calls)
- [C-string arrays](#c-string-arrays)
- [VLA elements](#vla-elements)
- [Heap buffers](#heap-buffers)
  - [Byte-buffer control flow](#byte-buffer-control-flow)
  - [Guarded typed allocations](#guarded-typed-allocations)
- [Effect summaries](#effect-summaries)
- [Stdarch representation](#stdarch-representation)
- [Padding observation](#padding-observation)
- [Def-use](#def-use)
  - [Binding mutability](#binding-mutability)
  - [Counted loops](#counted-loops)
  - [Implicit-return captures](#implicit-return-captures)
  - [Inline temporaries](#inline-temporaries)
  - [Unused extents](#unused-extents)
- [temp-copies](#temp-copies)
- [Shadow mode](#shadow-mode)
- [Related](#related)
<!-- /toc -->

`crates/slate-analysis` runs whole-program analyses over slate-parser's
`ir::Module`s and hands their results to `crates/slate`'s lowering as read-only
facts. It replaces analyses that today re-derive C meaning from Rust spellings
after lowering (`backend/interproc`; the per-function `backend/engine/rules`
were all ported and deleted in `slate-8ge7.24.37`). Tracked by
`slate-8ge7`.

```text
ir::Module per unit -> Program (one target) -> analyze -> Facts
  -> lowerer::lower(module, ..., facts.unit(id)) per unit, in parallel
```

## Boundary

- Input is one target's program: every unit of one configuration, after
  `project::merge::without_definitions` has dropped definitions owned by other
  units. Multi-target `--merge` joins per-target translations after lowering;
  the analysis never sees two targets at once.
- Analyses read the IR only. They never read `rust_ast`, spellings, or another
  analysis's output from the Rust side.
- A fact is a statement about a C entity that holds for the whole program and
  that lowering needs to choose a Rust form: a binding's pointer capability, a
  value's proven length. A fact never names a Rust type or rewrite; lowering
  decides the representation from it.
- Facts are computed once by `analyze` and are immutable afterwards. Nothing
  mutates the store during lowering, and lowering never feeds facts back.
- A missing fact means "unknown" and must lower to the transliterated form.
  An analysis that cannot see a callee or a use gives up for that entity, not
  for the program.
- C semantics the checker needs stay in slate-parser's sema. Facts that only
  idiomization needs move here (`slate-8ge7.8`): `counted_loops` was the first.

## Where a rewrite belongs

The transform stage (`slate-8ge7.24`) puts IR -> IR canonicalizations ahead of
the facts: analyses the transforms need, then transforms, then the fact
analyses once, then lowering. The goal is a simpler lowerer, not optimization:
every transform leaves IR a C programmer could have written. Decide by what
the rewrite's precondition reads:

| Precondition | Place | Examples |
| --- | --- | --- |
| C meaning only, and the result is still C | IR transform | const-fold, truth canonicalization, dead code, decl-init |
| C meaning, but the result is a Rust form | fact; lowering picks the form | pointer capability, counted loops, `mut`, libc callees |
| One IR node already decides the spelling | lowering emits it directly | `+=`, `while`, `.add()`, `.is_null()`, `c""` |
| The Rust form the lowerer chose | Rust rule after lowering | `unsafe` scoping, `MaybeUninit` slots, Rust scopes |

A rule never sits half in each layer: port it whole or leave it. The
2026-11-21 triage of `backend/engine/rules` (`slate-8ge7.24.3`) assigns each
rule a place and a port bead.

### Dead code

Generated Rust stays close to 1:1 with the C (`slate-8ge7.24.25`):

- Dead code the programmer wrote stays: statements after a `return`, discarded
  expressions, and empty branches (`if (x) ; else g();` becomes
  `if x != 0 {} else { g() }`). No pass or rule removes them.
- Slate never adds dead code of its own. Fix it where it is made, in the
  transform or lowering, instead of adding a Rust rule. Lowering emits nothing
  for a statement with no Rust form (an empty block or `va_end`), and adds a
  final return only if `structure::always_returns` is false.
- Code that empties a `then` branch flips the condition in the same step:
  `truth_canonicalize::invert_emptied_then` in the IR (structure-goto,
  labeled-blocks, dead-temporaries), and `structure::settle_breaks` in lowering
  for the breaks it removes. A `then` that was empty in the C is never flipped.
- dead-temporaries drops a removed write's value if it contains only constants
  and synthetic temporaries. Anything that reads a C variable or may have an
  effect stays as a statement, so `g && (q = 1);` becomes `if g { q = 1 }`.
- A Rust rule may only clean up generated code, and only for something lowering
  can't know yet. No Rust rule removes unused `let`s: the sites that made them
  were fixed and `dead_store::eliminate` was deleted (`slate-8ge7.24.38`).

`(void)0` has no marker in the IR and prints as `0i32;`. C `assert` is handled
separately: it becomes `assert!`, or `debug_assert!` under `NDEBUG`
([library asserts](ir/control-flow.md#library-asserts)).

Fixtures: `fixtures/dead_code_preserved.c` and
`fixtures.transforms/dead-temporaries/discard.c`.

## Transform stage

`slate_analysis::transform` (`slate-8ge7.24.1`) holds the IR -> IR passes.
`PASSES` lists each pass with its name and the slots it runs in, and
`Passes::run(module, slot)` runs the selected passes of one slot in list
order. `frontend::lower_parsed` calls two slots per unit:

- `Slot::BeforeMacroKeep`, after `sema.lower` and before
  `macro_keep::kept_expansions`. Every `Statement::MacroExpansion` and wrapped
  value (`Module::macro_values`) is still present and a pass must not move
  anything into, out of, or across one. Passes here change what macro_keep
  surveys (temporaries are gone before its `local_used_after_macro` and
  `argument_reads_macro_local` checks).
- `Slot::AfterMacroStrip`, after `strip_macro_structure` and
  `pass_caller_locals`. Only kept expansions remain; the code of dropped ones
  is ordinary statements now.

Every pass follows [macro provenance in IR
transforms](macro-provenance-transforms.md): stop at macro boundaries, keep
`NodeId`s, and record a `macro_rejections` reason when a region must change.

A pass that needs callee summaries from other units would run at a
whole-target slot after `project::merge::without_definitions`; none does yet.

### Pass scopes

A `Pass` declares `decls: fn(&mut Module)` for globals and types, `function:
fn(&mut Function, &mut PassContext)`, or both (`slate-8ge7.24.17.1`). The
runner iterates; a pass never loops over `module.functions` itself.

- Each top-level function runs first, then each inner function (a `^{}` block
  literal or a GNU nested function) runs as a function of its own, with its
  parameters, and its captures as names it does not own. The runner recurses,
  so a block inside a block runs after its enclosing block.
- Inside a function, passes walk with `walk_function_body` /
  `walk_function_value` (and the `_with_macros` forms). These stop at an inner
  function and call `Visitor::capture(binding, kind)` once per captured outer
  binding at the literal: `CaptureKind::Escape` for a `__block` capture and
  every GNU nested-function capture, `CaptureKind::Read` for a by-value block
  capture. The plain `walk_body` still descends into inner bodies, because
  sema, macro strip and the lowerer need that.
- `PassContext` carries the module (with `functions` taken out), `captured`
  (bindings a record field type, a typedef or a macro hidden argument names), `visible`
  (names visible from enclosing scopes: globals, function names, and for an
  inner function its enclosing functions' parameters and locals), and
  `retire(nodes)`, which drops removed nodes' entries from the remaining
  `NodeId`-keyed maps (side-table debt, [IR rule 7](ir-spec.md#rules)).
- Passes treat a capture conservatively: truth-locals keeps any captured local
  `int`, because `BlockCapture::ty` and the inner body keep its type.
  inline-temps rejects a captured temporary. Nested-function captures are
  always `Escape` until nested functions lower (`slate-8ge7.24.17`); then a
  capture never written after the definition could become `Read`.

Fixtures: `fixtures.transforms/{truth-locals,decl-init,structure-goto}/block.c`.

Invariants: a pass moves nodes and never clones or rebuilds them, so every
surviving node keeps its `NodeId`; a new node gets a fresh id. This exists only
because facts such as `macro_written_casts` are still keyed by `NodeId`
(side-table debt, [IR rule 7](ir-spec.md#rules)) and goes away with them.
slate-parser's printed IR is unchanged, since the passes run in `crates/slate`'s
pipeline only. Fact analyses read the transformed IR and never see a removed
node.

`slate emit-slate-ir --passes=<a,b|all> <file.c>` prints the IR after the named
passes (no flag: none, which is sema's output after the macro strip). Fixtures
live in `crates/slate/tests/fixtures.transforms/<passes>/*.c`: the directory
names the passes, the C is the input, and the generated block checks every
function body with `CHECK-LABEL`. Test: `transform_filecheck` in the `slate`
profile; regenerate with `crates/slate/tools/update_filecheck.py`, which turns
binding and type numbers into FileCheck variables.

For IR shapes that C cannot express directly (for example, a `volatile` or
`atomic` access on a plain automatic local), add an IR -> IR FileCheck fixture
under `crates/slate-analysis/tests/fixtures/transforms/<passes>/*.ir` (with an
optional `// SLOT: before|after` header) instead of an inline Rust unit test.
Test: `cargo test --release -p slate-analysis --test transform_ir_filecheck`
(supports `SLATE_DIFF_FIXTURE=<stem>`).

### Debug asserts

`debug-asserts` (`transform/debug_asserts.rs`, `slate-gbgp.20`) runs first in
`Slot::BeforeMacroKeep` and removes each `NDEBUG` assert whose condition may
have an effect. The C build never evaluates that condition. It uses the `decls`
hook because it reads callee bodies, which `PassContext` does not have.

- A condition has an effect if it has a volatile or atomic access, an indirect
  call, an intrinsic, or a call to a function not shown to be effect-free.
- A function is effect-free if it is marked `[memory=none]` or `[memory=read]`,
  or if its body in this unit (`program::has_known_body`) writes only its own
  automatic locals, has none of the above, and has no asm, fence, enabled assert,
  inner function, OpenMP or SEH. Every function it calls must be effect-free
  too. Recursion is allowed. A `noreturn` function never qualifies.
- Bodies in other units are not read, so a call to one is an effect.
- An expansion that loses a wrapped node, or whose body becomes empty, gets the
  `effectful_debug_assert` rejection.
- An effect-free condition can still fail or read invalid memory in a debug
  build.

Fixture: `fixtures.transforms/debug-asserts/effects.c`.

### Storage order

`storage-order` (`transform/storage_order.rs`, `slate-78pa.14`) runs in
`Slot::BeforeMacroKeep`. For records with `RecordLayout::reverse_order` it makes
every byte swap an explicit `bswap<T>`, so no later pass, fact, or lowering has
to know the order of a scalar member:

- `read<T>(p)` becomes `bswap<T>(read<T>(p))`, `write<T>(p, v)` becomes
  `write<T>(p, bswap<T>(v))`. In an `update`, `old<T>` and the computation are
  each swapped, and so is a result that is used.
- Members of a record aggregate are swapped, through nested arrays, and so are the units of a
  wide string literal. A zero is left as it is.
- `complex` swaps as one `bswap<complex<T>>`; lowering swaps each part.
- One-byte scalars, pointers, vectors, and records are not swapped.
- The value in C's terms keeps its `NodeId` and the swapped one gets a new id, so
  macro wraps and `Module::c_types` still describe the C value.
- Bit-fields are not rewritten. `lower_byte_bit_unit` reads `reverse_order` and
  emits accessors over `bitint::load_bits_be` and `store_bits_be`.
- Lowering spells `bswap` as `swap_bytes`, through `to_bits` and `from_bits` for
  floats. `f80`, decimal, `bf16`, and `_BitInt` types whose width is not their
  storage size are barriers, and so are bit-fields wider than 64 bits.
- The record is left as `ReverseOrder::BitFields`, so running the pass again
  changes nothing and an interpreter does not swap twice.

Fixtures: `fixtures.transforms/storage-order/`,
`fixtures/gcc/scalar_storage_order*.c`.

### Const-fold

`const-fold` (`transform/const_fold.rs`, `slate-8ge7.24.4`) runs in
`Slot::AfterMacroStrip` only. It folds the conversions the C source does not
spell and nothing else:

- `widen`, `truncate` or `reinterpret` with any reason but `explicit`, over an
  integer constant, becomes `const<T>` with C's conversion (wrap to `T`'s width,
  two's complement for signed `T`); `char c = 200` is `const<i8>(-56)`.
- `neg` of a constant with a signed type becomes a negative constant, since C
  has no negative literal; `-1` is `const<i32>(-1)`.
- A comparison of two integer constants becomes `const<bool>` unless it is an
  explicit `(_Bool)` conversion (`slate-8ge7.24.6`); `_Bool f = 1` is
  `const<bool>(true)`, and lowering spells a bool constant without a cast.
- Arithmetic and shifts on constants stay as written (`60 * 60`, `1 << 18`,
  `FE_ALL_EXCEPT`'s `|` chain): rustc folds them, and the output keeps the C's
  meaning. Explicit casts stay, no-op ones included (see
  [Casts are lowering](#casts-are-lowering-not-a-transform)).
- Values inside a kept expansion or a `Module::macro_values` region, and
  conversions of a macro-valued constant, are left alone.

The folded node keeps the conversion's `NodeId`, so a conversion that keeps the
value moves the operand's `Module::literal_spellings` entry to it, and so does a
folded `neg` (the sign comes from the constant). One that changes the value
(`unsigned char c = 0x1FF`) drops the entry and prints in decimal.

`FunctionLowerer::spell_literal` picks the Rust form from the entry's kind and
prints the IR value, never the source text: hex, octal and binary integers keep
their radix (`RustValue::Radix`, under a `Neg` when negative), and an ASCII
plain or `u8` character constant is a byte literal (`RustValue::Byte`: `b'a'`
for `u8`, `b'a' as i32` otherwise). Constant indices, pointer offsets and case
labels (`PatternInt`) keep a radix too. Character ones stay decimal, since a
pattern cannot cast `b'a'` to the promoted type. An `f32` or `f64` literal keeps
its exponent (`1e10`) if it is finite and parses to the same bits. Everything
else is decimal. Rules treat `Radix` like `U128`; `Byte` is always `u8`, so
`literal_suffixes` keeps the cast around it.

Lowering spells `const<T>` as `Cast(literal, T)`, and codegen prints a literal
cast to a plain integer type it fits as a suffixed literal (`97i8`).
`literal_suffixes::drop_suffixes` then drops the suffix where the context types
it (`let c: i8 = 97`, or a static declared as `T`). It is one walk after the
rules, not a rule: whether Rust can infer a type depends on where the literal
ends up, so it must run after anything that moves one. It only strips a cast
directly around a bare literal. An operand lets its neighbour lose a suffix only
if `fixed` lists its shape and it pins its own type. Unlisted shapes and
arithmetic on literals alone do not count, or both sides of
`1i64 + 2i64 == 3i64` would become `i32`. A constant array index or lane is
written bare by `FunctionLowerer::lower_index` when it fits the target's
`usize`.

### Truth canonicalization

`truth-canonicalize` (`transform/truth_canonicalize.rs`, `slate-8ge7.24.6`)
runs first in `Slot::AfterMacroStrip`, before `inline-temps`, and replaced the
Rust rules `bool_simplify` and `bool_ternary`. Sema already types every
condition, `&&`, `||` and `!` operand as `bool` and spells C's int round trips
as `from_bool` and `ne(_, 0)`, so each rewrite keeps the value in any context,
not only a truth context:

- `ne(from_bool(b), 0)` is `b`; `eq(from_bool(b), 0)` is `not(b)`.
- `not(not(b))` is `b`; `not(const<bool>)` folds.
- `not` of `eq`/`ne` inverts the comparison for any operand type (exact under
  NaN); `not` of `lt`/`le`/`gt`/`ge` inverts only for integer, bool or pointer
  operands, so `!(a < b)` on doubles stays.
- `conditional<int>(c, 1, 0)` is `from_bool(c)`, `(c, 0, 1)` is
  `from_bool(not(c))`, `(c, 1, from_bool(y))` is `from_bool(c || y)` and
  `(c, from_bool(y), 0)` is `from_bool(c && y)`; the same shapes with `bool`
  arms drop the `from_bool`.
- Sema lowers `a || f()` as `let t: bool; if a { t = true } else { t = f() != 0 }`.
  When both arms use plain writes to the same `bool` temporary this becomes
  `let t = a || f() != 0`, which `inline-temps` then moves into its use.
  Only a plain write can become the temporary's initializer. A user variable
  written that way stays an `if`.

Nothing is rewritten that removes an `explicit` conversion or comparison, a
`Module::macro_values` node, or a node inside a kept expansion.

Lowering uses the same rules through `transform::negation` for loop exit tests
(`if !c { break }`) of a `do`/`while` and of a `while`/`for` whose condition
has hoisted statements; a head test with none lowers to `while c` directly. A
`break` the C source wrote at the loop head folds through
`structure::loop_or_while` (`if c { break }` first, or `if c { .. } else {
break }` alone, becomes `while`) when it is the plain first statement of a
`while (1)`, a headless `for`, or a `do` body; `block-flatten` and the
lowering's `push_scoped` keep scopes that bind nothing from hiding it.
Negations that the backend's goto structuring builds
(`if !(i < 5) { break }` from `if (i < 5) goto top`) are not canonicalized.

### Truth locals

`truth-locals` (`transform/truth_locals.rs`, `slate-8ge7.24.15`) runs last in
`Slot::AfterMacroStrip`, after `decl-init`, and retypes an automatic integer
`let` to `bool` when C only ever stores 0 or 1 in it (`int found = 0; ...
found = 1;`, `int lt = a < b;`). The retyped local is declared `bool`, each
`ne(read, 0)` becomes `read<bool>`, each `eq(read, 0)` becomes `not`, and any
other read becomes `from_bool<int>(read<bool>)`.

- Every definition (initializer, `auto_init` zero, or a plain `write`) must be
  `const` 0 or 1, a `from_bool`, a `conditional` whose arms all qualify, or a
  read of another truth local. Locals that read each other are solved with an
  optimistic fixpoint. Anything else keeps the local `int`, so calls
  (`int r = rand()`), arithmetic, `++`, a stored 2, or a missing initializer
  all do.
- Every reference has to be a plain read or write. Address-taken, `Store`
  (`if ((x = a < b))`), `Update`, atomic access, `volatile`, `register`,
  `cleanup`, `__block`, statics, a capture by a block literal or nested
  function, and any reference inside a macro region or an OpenMP region keep
  the local `int`. A definition whose
  node is a `Module::macro_values` key does not count as proven.
- Truth uses must strictly outnumber integer reads, because a tie only moves
  the cast. A copy into another truth local (`int same = lt;`) counts as a
  truth use.

Fixtures: `fixtures.transforms/truth-locals/`, `fixtures/int_truth_locals.c`.

### Labeled blocks

`block-flatten` (`transform/block_flatten.rs`, `slate-8ge7.24.23.1`) runs
between `do-while-zero` and `labeled-blocks`: a C block whose top level has no
`Let`, `Temporary` or nested function splices into its parent, so no consumer
sees `{ goto done; }` or a loop body's braces as a scope. A block that declares
keeps its scope (shadowing, cleanup, VLA dealloc).

`do-while-zero`, `block-flatten` and `labeled-blocks` run in both
`Slot::BeforeMacroKeep` and `Slot::AfterMacroStrip` and enter
`Statement::MacroExpansion` bodies (`children_and_expansions`), so a kept
statement macro `do { if (c) break; X } while (0)` templates as
`if !c { X }` (`slate-8ge7.24.23.3`). A `break` inside a nested expansion is
counted by the visitor, so a block whose break sits there is not sunk or
dissolved.

`labeled-blocks` (`transform/labeled_blocks.rs`, `slate-8ge7.24.10.7`) runs
after `block-flatten`. It recovers if/else and `match` arms from the labeled
blocks that `structure-goto` and `do-while-zero` build:

- sink: a `block L { ... }` whose body ends in a jump and has exactly one
  `break L` takes the statements after it, up to the first jump (or up to the
  end of an enclosing block or loop body, plus that exit's jump), in place of
  that break. The block itself disappears. It is skipped when the block has a
  cleanup or VLA `Let` or a `__try`, or declares a C name that is also used
  outside the block, since lowering keeps C names and the moved code could
  read the wrong one.
- else arm: `if c { A; break X } B...` becomes `if c { A } else { B... }` when
  falling off the list also reaches `X`, or when the list ends in `break X`.
  A then arm left empty is swapped with the else arm under
  `transform::negation`. `continue` exits are left alone, so `if (c) continue;`
  keeps its early `continue`.
- a trailing `break` to the enclosing block is dropped, a block with no breaks
  left is removed, a block whose only statement is a loop dissolves with its
  breaks retargeted to the loop (`block %B { for { .. break %B } }` from
  `structure-goto`), a switch's case siblings move into the `Case` body, and
  after sinking finishes, case arms that end in `break L` with the switch at
  `L`'s end switch to `break switch`.

The tail moves and is never duplicated, so a label reached by two gotos stays
a block, and a `--merge` variant with a different goto count gets a different
shape (`fixtures.merge/splice_statements.c`). Fixture:
`fixtures.transforms/structure-goto,labeled-blocks/diamonds.c`.

### Casts are lowering, not a transform

`slate-8ge7.24.5` planned a `cast-canonicalize` transform to replace the Rust
rule `peel_casts`. Measured on the 3067-fixture corpus it has nothing to do:

- An implicit `pointer_cast` of an implicit `pointer_cast` never occurs; sema
  emits one conversion per C conversion. 5.7k of `peel_casts`' ~7k fires were
  casts the lowerer itself added (`b"x".as_ptr() as *mut i8` under a C
  `const char *` conversion, `buf.as_mut_ptr() as *mut i8`).
- Whether an implicit same-type conversion can go depends on its Rust
  spelling. `long f(int v) { return v; }` is `i32 -> i32` on LLP64, but under
  `--merge` the result lowers as `c_long`, and dropping the cast on one target
  splits the function per target. Only the lowerer sees that, so the
  implicit same-type `reinterpret` arm in `lower_value_node` stays, keyed on
  the lowered types.

Lowering emits each cast once instead: array decay is `buf.as_mut_ptr()` with
no `as *mut T` when the method already returns the C pointer type; a C pointer
conversion of an array decay retargets the decay's cast (`b"x".as_ptr() as
*const i8`); an integer conversion of a layout query retargets the query's cast
(`size_of::<T>() as i32`, exact for any `usize`), and a query of type `usize`
has no cast. An implicit integer conversion of a typed literal, or an integer
cast lowering adds itself (shift amounts, `_BitInt` and `mem*` arguments,
pointer offsets), retypes the literal when the value fits (`cast_integer`,
`untyped_literal`). Explicit conversions stay, same-type ones included, and
nothing after lowering folds them (`(char)127` is `127i32 as i8`): `(size_t)n` is
`u64 -> u64` on LP64 but not on i686 or LLP64, and `--merge` lifts one spelling
across targets. `(int *)(char *)v` keeps both casts, and float or
narrow-then-widen pairs were never collapsed.

A cast lowering adds on top of an implicit conversion's cast retargets it
instead of stacking (`slate-gbgp.30`). The generic `Convert` arm and
`support_argument` build their casts with `Expr::implicit_cast`, which tags
`Expr::Cast` with `CastOrigin::Implicit`: the operand's spelled Rust type
(`lower_value_type`, so `c_long` stays `c_long` under `--merge`) and an
`ImplicitConversion` from the IR (thin data pointer, or integer widths).
`Expr::cast`, the one constructor every lowering-added cast goes through,
replaces a tagged inner cast's target when the composition is exact: thin
pointer to thin pointer, or an integer conversion that keeps every value or
whose final width is at most the intermediate width (Rust integer `as`
depends only on the value). It drops the cast when the operand already has
the target type. So `memcpy(buf, state->next, n)` lowers to
`copy_nonoverlapping((*state).next as *const u8, buf as *mut u8, n as usize)`.
Explicit conversions and macro values are never tagged, and `CastOrigin` is
ignored by equality and hashing, so it never splits `--merge`. Support
signature spellings are parsed into typed `rust::Type`s (`catalog_type`) so
the rule sees pointers and primitives.

## Keys

| Entity                          | Key                                    | Why                                                                                |
| ------------------------------- | -------------------------------------- | ---------------------------------------------------------------------------------- |
| Parameter, local, global, temp  | `ProgramBinding { unit, binding }`     | `BindingId` is a dense counter per unit's resolver, so it repeats across units     |
| Value or statement node         | `NodeId`                               | allocated from one process-wide counter, unique across units and targets           |
| Place                           | the enclosing value or statement's `NodeId` plus its root binding | places carry no id; locals and params are keyed by their root binding  |
| Defined function                | `FunctionId`                           | dense index into `Program::functions`, for per-function tables in `Vec`s           |

`UnitFacts` is one unit's view of the store, so lowering looks facts up by the
`BindingId`s and `NodeId`s it already holds.

## Call resolution

`Program::callee(unit, &Callee)` returns the `FunctionId` whose body the call
runs, or `None` when the callee is opaque:

- A direct call to a function defined in the same unit resolves to it.
- A direct call to an external declaration resolves to the external
  definition with the same link name (`asm_name`, else the C name) in another
  unit.
- Weak, `alias`, `weakref`, `ifunc` and `inline_only` definitions are opaque:
  the linker or another unit may replace the body the analysis would see.
- Indirect calls are opaque. Address-taken functions are an analysis input,
  not a resolution.

`None` is always sound: the analysis treats the call as escaping its pointer
arguments.

A declaration's libc identity (`Known`, `FunctionIdentity`) is also a fact:
`analyze` classifies each function once from its declaration provenance (the
system header it came from, resolved through the unit's `Files`) and
`module.hosted`, and lowering reads `UnitFacts::identity` instead of
classifying. The catalog lives in `slate-analysis/src/identity.rs`; slate
re-exports it from `function_identity`, where `CallBinding` (a Rust-AST
concept) stays.

## Scaling rule

Analyses here must stay near-linear (`n` or `n log n` in IR size) on
`tools/benchmark/interproc_scaling.py`, including the adversarial shapes:

- Per-function summaries, computed once and in parallel.
- Propagation over the call graph or over alias classes (union-find), with
  finite-height lattices; no per-call-site re-analysis of a callee.
- One summary per function, not per calling context: a C function gets one
  Rust signature, so context sensitivity buys nothing for representation.
- Flow-sensitive facts (`&mut` exclusivity, nullness, lengths at a point) come
  from a per-function CFG that is built and dropped per function.

Precision is measured by the benchmark's `output #lifted` column and the
give-up fixtures `pointer_lift_local_copy_chain.c` and
`pointer_lift_reassigned_local.c`.

## Pointer capabilities

`pointer::analyze` (`slate-8ge7.6`) gives every pointer parameter of a
candidate function and every named pointer local a `PointerCapability`
(write, unique, free, offset, escape, nullable, string, raw, byte elements).
The capabilities are `pointer-capability-lattice`'s flags and stay internal to
the analysis. `BindingFacts::pointer` carries the representation lowering
emits: `borrow` (`&T`, `&mut T`, or a slice when `many`) and `length` (a
companion integer parameter that is dropped and rebuilt from `len()`).
Lowering always reads them; the Rust-side `pointer_lattice`, `length_lattice`
and `string_params` passes and the `SLATE_IR_POINTERS` gate were deleted in
`slate-8ge7.7`.

- Per-function summaries, built in parallel (rayon): one node per pointer
  parameter, local, temporary, call result and return value. Statement order
  is ignored: a C binding becomes one Rust binding, so its type must fit every
  use.
- Inside a function, copies unify nodes into classes (union-find). A class
  collects use flags from its members: write through `*p`, `p[i]` and
  `p->f = ..`; offset from `p[i]`, `p + n`, `p - q`; escape from stores into
  memory or globals, aggregates, pointer-to-integer conversions, `&p`, opaque
  calls, intrinsics, atomics, anything inside OpenMP, and every capture of a
  block literal or nested function (a by-value block capture copies the
  pointer into the block, which can write through it later); nullable only
  from null sources: a null assignment or return, and a null argument at a call
  site.
- Nullability comes from sources, never from checks (`slate-8ge7.24.20`). A
  borrow whose class is nullable lowers as `Option<&T>`, `Option<&mut T>` or
  `Option<&[T]>`; null is `None`, `p == NULL` is `p.is_none()`, a deref is
  `p.unwrap()`. A check on a class with no null source folds to a constant
  (`if (!p)` becomes `if false`), so a defensive check in a static function
  whose callers never pass null leaves `p: &T`. `&p->f` on a nullable class
  keeps the pointer raw: C computes the address without a deref
  (`if (&a->b)` with `a == NULL`), and `unwrap` would panic.
- Presence checks unwrap (`slate-8ge7.24.22`). On a nullable borrow whose
  mutability fact says it is never written and never passed to a writing
  callee, `if (p)` / `if (p && x)` / `p ? a : b` lower to
  `if let Some(p) = p [&& x]`, and `if (!p) <return|break|continue>` with no
  else lowers to `let Some(p) = p else { .. };`. Inside the then-branch, or
  for the rest of the statement list after a let-else, `p` reads as `&T`
  with no `unwrap`; an else branch keeps the Option. `&mut` matches on
  `p.as_deref_mut()`. A binding written after the check (`if (!p) p = q;`)
  keeps `is_none()` / `unwrap()`. Rules that negate a condition or use it as a
  `bool` must skip `Expr::is_let_condition()`.
- Return lifting: a candidate's pointer return becomes `&T` / `Option<&T>`
  under lifetime elision only. The function has exactly one tracked pointer
  parameter P, every returned value is in P's class (P itself, `&P[i]`,
  `P + i`) or null, P and the return are never written through, and at every
  call site the argument's object is not stored to and not passed to a callee
  that writes it (the caller holds a shared borrow while the result lives).
  The returned class does not pin a lifted function's arguments. Results of a
  non-liftable callee stay raw.
- An `asm` statement is an opaque call over its operands, the bound gcc, clang
  and Rust's `asm!` all assume. A pointer value as an operand (`"r"(p)`,
  `"D"(dst)`) escapes, unless the template is empty (the barrier idiom
  `"" : : "r"(p) : "memory"` executes nothing, so it only reads `p`). A pointee
  lvalue operand (`"+m"(*p)`, `"=b"(*out)`, `"r"(*p)`) is a place use: input
  reads, output writes, in-out does both. An operand whose object is itself a
  tracked pointer escapes when read and becomes `raw` when written. The
  `"memory"` clobber, symbol operands and goto labels change no parameter that
  is not an operand. Lowering passes a borrowed param to a memory operand as
  `p as *mut T` (or `as_ptr()` for a slice).
- A call-site proof from `&x` or a decayed automatic array holds only if no
  other pointer to `x` can be live: `x`'s address must not leak anywhere in the
  caller (a copy into a pointer variable, a store, an escaping use, an asm
  operand, or another call whose parameter escapes or is returned). Leaks are
  flow-insensitive, so `int *q = &x;` anywhere in the caller pins every
  `f(&x)`. A static array is a length proof only when it is `const`; a mutable
  static can be reached by name during the call (`slate-8ge7.16`).
- `&x.a.b` and `&__real__ x` prove a borrow like `&x` when every field on the
  path is a non-bit-field member that the IR layout does not mark
  `underaligned` ([ir/types](ir/types.md#records)); the leak check
  uses the root object `x`; the alias check compares byte ranges (below). A
  `char` in a packed record lifts; an `int` under `packed` or
  `#pragma pack(2)` stays raw. An in-bounds constant element of an automatic
  array (`&a[1]`, `a + 1`) is also a part proof, unless a length parameter
  already covers the argument. So is the decay of a non-empty array field
  (`x.buf`), which borrows element 0. The path may also start at a tracked
  pointer (`&p->f`, `p->buf`, `slate-8ge7.26.15`): `p` is an ordinary argument
  source, so `raw_argument` and the argument edges keep the parameter raw
  unless `p` lifts. A `Vec`-owned `p` is refused, because two borrows through
  `IndexMut` conflict. Fixture: `pointer_lift_part_args`. A
  part proof also needs the parameter's class to have no `offset`: C lets a
  field pointer reach its enclosing object (`container_of`), which a Rust
  borrow of the field cannot. Union fields borrow inside `unsafe`.
- A byte pointer with `STRING` is emitted raw or as `&CStr`, never as a
  reference. A proof that asks whether such a node is borrowed must use its real
  `byte_elements`, because `capability` ignores `STRING` without it. A string
  argument keeps a param with `OFFSET` raw, since it has no length for the
  slice; a return does not borrow from a string param (`slate-8ge7.26.26`).
  Fixture: `pointer_lift_string_to_slice`.
- Taking the address of a flexible or zero-length array member escapes the
  struct pointer it was reached through (`escape.flexible_array`), so neither
  it nor the callers' pointers become references: a Rust reference to the
  struct, or a slice of it, ends before the array's elements. `addr_of!` on a
  lifted pointer would compile but still go outside the reference. A function
  that never touches the array still lifts (`slate-8ge7.26.19`).
- String literals are constant objects although their IR type is not const. A
  constant object proves a length only for a parameter that is never written
  through: `&mut [T]` to read-only data is invalid even if no write runs
  (`slate-8ge7.26.20`).
- Decay of a const array proves a borrow of the whole array, slices included,
  for a parameter that is never written through (`CallSite::read_only`). The
  array must be a defined, static, non-volatile const object with internal or
  external linkage; string literals are left to `c_string`. A mutable global
  never proves one, because the callee can reach it by name.
- `raw` is per binding and flows forward along copies: a binding assigned a
  moved pointer (`p + 1`, `&p->f`), an opaque value (call to an unresolved
  function, a load from memory), or a non-candidate parameter cannot be a
  reference, but its source can still be.
- Across functions, values flow from arguments to parameters and from return
  values to call results. Use flags (write, offset, free, string, shared,
  escape) propagate against the flow, so a caller learns what its callees do
  through its pointer; nullable propagates with the flow. Each flag is one
  reachability pass, so the join is linear. Unifying across calls instead
  merged every caller of a helper such as `sqlite3Malloc` into one class.
- Candidates (functions whose signature may change): defined, not `main`, not
  variadic, address never taken, and not fixed. A function is fixed when
  `lowerer::exports_symbol` (passed to `Program::new`) exports it, except in a
  closed program (an executable project, `liftable_root`), where an export is
  fixed only if its symbol is pinned: defined twice, the target of an
  `alias`/`weakref`/`ifunc`, named in global asm, declared elsewhere with a
  different name, arity or pointer-ness, or carrying `section`, `used`,
  constructor/destructor, target features or a non-C calling convention.
  Arguments to any other callee escape.
- Cross-unit callers are ordinary call sites: a declaration resolved to a
  candidate gets the definition's parameter facts, so its extern declaration
  and its call sites lower with the same borrow and dropped length. Link must
  then bind those calls through a Rust path; an extern declaration left with a
  slice or `&CStr` parameter is a panic, because neither has a C ABI.
- `path_callable` (`path_calls.rs`, closed programs only) decides before
  lowering whether link can do that. It reads every bodyless declaration
  resolved to a function and checks its name, symbol attributes and ABI, and
  that both signatures have the same types and shareable records. Records are
  classed as link classes shared types; a repeated tag, or a record that
  reaches a `va_list` or vector, is not shareable. An x87 `long double` is
  shareable if every unit gives it the same alignment (`-m128bit-long-double`
  can differ per unit), but a signature that passes one by value, also inside
  a record or as `_Complex`, is refused because it needs the C bridge. A
  function that fails gets no slice or `&CStr` parameter (reason
  `not_path_callable`) but keeps `&T`/`&mut T`, which have a C ABI. This is a
  fact, not a transform: it picks the Rust form and leaves the IR unchanged.
  Every signature it accepts must be one link can bind, so a new reason for
  link to refuse a call needs a check here. Fixtures:
  `cross_unit_unbindable_signatures`, `cross_unit_option_signature`,
  `cross_unit_shared_long_double`.
- Link (`SharedTypes::plan`) and `path_calls` match opaque records to complete
  ones the same way: redirect every opaque record to a complete copy of its
  name, refine, remove the redirects of names whose complete copies are in
  different classes, and repeat until none are removed. Adding redirects one
  round at a time instead cannot share records that point to each other.
  Change both together. Fixture: `cross_unit_nested_opaque`
  (`slate-8ge7.26.11`).
- A pointer named in a macro argument can still become a borrow
  (`slate-8ge7.26.4`). The argument is lowered to a raw pointer view
  (`GET!(r as *const R)`), so the macro body keeps its raw dereference and
  lifted and raw callers share it. Lowering must not look through a value that
  still has a macro wrap: `borrowed_binding` and `borrowed_place` check
  `inside_macro_wrap`. A dereference that is itself a place argument also uses
  the raw view (`is_macro_place`: `CLEAR!(*(r as *mut R))`). Borrowed as
  `a[n]`, `ADDR(a[n])` would panic one past the end. The raw view covers every
  direct read of an argument that is a place anywhere in the same expansion
  (`macro_place_reads`: both uses in `INC(*out)`), because the macro call passes
  one place for all uses (`slate-8ge7.24.32`, fixture
  `fixtures.merge/macro_places`). Where a reference is required (`plain(ID(r))`),
  `with_inlined_macros` expands the macro in place instead. A pointer stays raw
  when it is itself a macro place (`raw.macro_place`: `NEXT(p)`, `AT(a, i)`).
  `raw.macro_argument` keeps the destination or the return raw, not the
  source, when a macro body assigns or returns an argument, or when a function
  returns an offset from one (`return ID(a) + 1`). `MACRO` itself only blocks
  `&CStr` and heap lifts. Fixture: `pointer_lift_macro_argument`.
- A call inside a macro expansion can pass a borrow (`slate-8ge7.26.22`). The
  argument hole stays a raw pointer and the body reborrows it
  (`set(&mut (*$p), __t)`, or `(($p) as *mut R).as_mut()` for `Option`).
  Lowering a borrow must check `inside_macro_wrap` before matching the value's
  shape (`borrow_raw`), or the body names the caller's variable. A hole has no
  length, so a param with `OFFSET` stays raw (`unproven.macro_call_site`), and
  such a call never proves a length or a `&CStr`. Functions named in a template
  keep the C ABI in closed projects. Fixtures: `pointer_lift_macro_call`,
  `cross_unit_macro_call`.
- `&T` covers only `size_of::<T>()` bytes, so the analysis tracks how many bytes
  each pointer needs (`Node::span`, `slate-8ge7.26.23`). Each dereference counts
  its whole pointee. `mem*` calls count a constant length; any other length, and
  every `str*` call, counts as unknown. A field address adds its offset. The
  largest span flows through a class and from callee to caller. If it exceeds
  the pointee size of a node that is not already raw, the class gets `OFFSET` and
  becomes a slice or stays raw. Compare sizes, not casts: `R * -> void * -> R *`
  is safe. A new access that does not go through `Deref` must call
  `Walker::access`. Fixture: `pointer_lift_wide_access`.
- Two arguments of one call that share a class or the same `&local` object
  alias; if either parameter is written, both escape. They do not alias when
  their byte ranges are disjoint (`slate-8ge7.26.14`): both have a constant
  offset (`CallSite::positions`) from the same object or the same pointer
  binding, and the lower parameter's extent, the larger of its pointee size
  and `class_span`, ends at or before the higher offset. Neither parameter may
  have `OFFSET`, `FREE` or `ESCAPE`, since each can reach outside its range
  (`container_of`, freeing the whole object). Flags grow as alias edges are
  added, so `propagate_uses` repeats until no pair changes. A path through a
  union has no offset, because rustc rejects borrows of two union members, and
  no argument of the call may have side effects. A parameter that depends on
  disjointness never pairs with a length: its slice would cover `count`
  elements, not its extent. rustc treats `&mut a[0]` and `&mut a[1]` as
  overlapping, so `separate_elements` borrows both through
  `&mut *addr_of_mut!(a[i])`; `as_mut_ptr()` would reborrow the whole array.
  Fixture: `pointer_lift_disjoint_args`.
- Libc calls use the declaration's identity: `free` frees, `mem*`/`str*cpy`
  write argument 0, `str*` reads mark string and offset, other known
  functions escape.
- `c_string` (`slate-8ge7.7`, replacing the Rust-side `string_params`): a
  candidate's byte-pointer parameter becomes `&core::ffi::CStr` when its class
  is string-marked, never written, freed, escaped, nullable, returned, raw or
  in a macro, and every call site (none pinned) passes a NUL-terminated
  literal with no interior NUL or an unwritten `c_string` parameter of the
  caller (a shrinking fixpoint). Reads lower to `s.as_ptr()`, so `strlen`,
  `p[i]` and `memcpy` stay inside the `CStr`'s provenance, terminator
  included; call sites pass `c"..."` or the caller's `&CStr`. Not `&str`: a
  Rust `"abc"` has no NUL, so `strlen(s.as_ptr())` would read past it.

Measured (`SLATE_INTERPROC_TIMING`, pass `ir_pointer`): N=800 on every
`interproc_scaling.py` shape at most 1 ms (Rust-side `pointer_lattice`
extract 2-4 ms); sqlite 10.9 ms for 17,957 nodes (Rust-side extract 144 ms,
validate 245 ms).

## String views and libc calls

Libc idioms lift to Rust methods on a string view; they never fold to the
result. `strlen(s)` becomes `s.len()`, not `7u64`. The plan for byte buffers in
general is `slate-8ge7.24.19`; stage 1 (`slate-8ge7.24.19.1`) covers borrowed,
static strings.

`constant_strings::analyze` gives a pointer local
`BindingFacts::constant_string` when it is a plain automatic local, DefUse sees
exactly one write (its initializer) and only reads besides, and the initializer
resolves through pointer casts and other such locals to a decayed string
literal, with no macro wrap on the way. The fact carries:

- `bytes`: the literal, terminator dropped (interior NULs kept).
- `readers`: the string functions (`Known::string_arguments`: `strlen`,
  `strnlen`, `strcmp`, `strncmp`, `strspn`, `strcspn`, `ato*`, `atof`) the local
  is passed to outside a macro expansion, where every other string argument of
  that call also has a view (a literal, a constant-string local, or a
  `c_string` parameter). A local with no such reader gets no fact.
- `only_read_as_string`: every read is one of those arguments.

A `printf` or `puts` argument that a print macro will show (`PrintfFormat`) also
counts as a string read, with `Known::Printf` as its reader. Lowering keeps such a
local a `&CStr` where it cannot print from Rust (`no_std`), since the C
call still needs a pointer. Locals declared by a switch or dispatch region stay raw
pointers and get no view.

A local whose literal has an interior NUL keeps the fact only when it is only
read as a string, since nothing else could observe the bytes after the NUL;
partners settle by fixpoint.

`constant_strings::analyze_globals` gives the same fact to a global
`static const char name[] = "text";` (internal linkage, plain `char`, one NUL
at the end, no explicit alignment or symbol attributes; static locals are such
globals). Every reference must be a decay at top level that is a call argument,
a returned value, or a stored or `let` value, possibly through `?:`. A decay
offset, indexed, compared, cast to an integer, passed to a parameter lowering
lifts to a borrow, used inside a macro expansion, or referenced from another
global's initializer keeps the array. Lowering declares the global
`static name: &CStr = c"text"` (or `&str` when it is only read as a string and
is UTF-8), decays become `name.as_ptr()`, and string calls treat it as a view.
`c"..."` has the same spelling on signed- and unsigned-char targets, so
`--merge` keeps one definition. Rust may merge identical `c"..."` literals,
which C would give distinct addresses; only an escaped pointer compared
elsewhere can observe that, and direct comparisons keep the array.

Lowering (`frontend/lowerer/string_views.rs`) picks the local's type from the
fact and declares it from the bytes:

- `&str` when only read as a string, the content (up to the first NUL) is
  UTF-8, and every `ato*` reader's content parses cleanly as that type.
- `&CStr` when some reader is not `ato*` and the literal has no interior NUL
  (or the local is only read as a string). Every other read lowers to
  `s.as_ptr()`.
- otherwise the raw pointer, as before.

A call to a string function whose string arguments all have views lowers by
mode: all `&str` or UTF-8 literals use `str` methods, all `&CStr` or literals
use `CStr` (`count_bytes`, `c"..."`), a mix compares bytes
(`as_bytes`/`to_bytes`). `strcmp(a, b) <op> 0` fuses to `a <op> b`; a bare
`strcmp` is `a.cmp(b) as i32`. `strncmp(a, lit, n) == 0` with a constant `n`
becomes `a.starts_with(&lit[..n])` (or `a == lit` when `n` passes the
terminator), else `a.bytes().take(n).eq(..)`. `strspn`/`strcspn` call
`slate_support::__slate_strspn`/`__slate_strcspn`, and `ato*` on a clean
literal or `&str` is `s.parse::<T>().unwrap()`.

Other libc lowering stays in `frontend/lowerer/libc_calls.rs`: `exit`/`abort`
become `std::process` calls, remaining `ato*` call
`slate_support::__slate_ato*` (core-only, ungated in `slate_support`; the
per-file prelude is gone), and `mem*` calls lower on byte buffers (below).

## Byte buffers and mem* calls

`libc_calls::buffer` resolves a `mem*` pointer argument to a buffer: a root
binding, its Rust base, element type, a constant byte offset and the known
length. Roots are a decayed local byte array (not static, not a literal), a
lifted `&[u8]`/`&mut [u8]` parameter (`borrow.many`, length unknown), or an
`ArrayAlias` local. Constant `PointerOffset`s on 8-bit elements add to the
offset.

The overlap fact is the root: `memcpy`/`memmove` with one root become
`base.copy_within(s..s+n, d)`, with two roots `d[..].copy_from_slice(&s[..])`
(two lifted references are already disjoint), and anything else stays
`ptr::copy`/`copy_nonoverlapping`. `memset` becomes `fill`; `memcmp` becomes a
slice `cmp` only on `u8` elements (C compares unsigned bytes). A constant `n`
must fit the known length; a runtime `n` is allowed, evaluated once or
duplicable, and a slice index panics where C was undefined.

`byte_buffers::ArrayAlias { array, offset }` (`BindingFacts::array_alias`) marks
a plain, written-once, non-escaping pointer local whose initializer is a
decayed local byte array plus a constant offset, when every read of it is a
`mem*` buffer argument outside a macro expansion and the array's name is not
redeclared in the function. Lowering drops its `let`, and any read lowers to
the initializer, so no raw pointer from `as_mut_ptr()` outlives a slice borrow
of the array (that would be UB under Stacked and Tree Borrows). A pointer local
with other reads (`char *p = buf; memset(p, 0, 8); return p[0];`) gets no fact
and stays raw.

Freestanding units (`slate-3amj.56`) give plain libc names no identity, so only
`__builtin_*` forms reach these lowerings; every form above needs only `core`.

## C-string arrays

`c_string_arrays::analyze` sets `BindingFacts::c_string_array` on a plain local
`char buf[N]` (unique name in the function) when it holds a terminator after
every write, in any order (no CFG). Its initializer is none (lowering zeroes
it), a string literal shorter than `N` or containing a NUL, or a zero-filled
aggregate. Every place naming it, outside macro expansions, is modeled:

- writes that terminate: `strcpy`/`strcat` destination, `fgets`, `snprintf`
  destination, and an element store of constant `0`;
- reads: `Known::string_arguments` positions, `strcpy`/`strcat` sources,
  `printf`/`fprintf`/`snprintf`/`puts`/`fputs` arguments, element reads.

Anything else (memcpy into it, a non-zero element store, `&buf`, an opaque
callee) leaves it raw. The fact also makes the array a viewed partner for
`constant_string` readers.

Lowering (`string_views.rs`) gives such an array, when its element is the
target's `c_char`, a `&CStr` view `slate_support::__slate_c_str(&buf)`, so the
string peepholes above apply (`.count_bytes()`, `== c"x"`, `<`, `.cmp()`). A
discarded `strcpy`/`strcat` into it becomes
`slate_support::__slate_strcpy`/`__slate_strcat(&mut buf, src)`, with `src`
as a `&str` or byte slice from its view; they panic where C would overflow.
Storage stays `[c_char; N]`: retyping to `[u8; N]` would cast every other use.

## VLA elements

`vla_elements::analyze` sets `BindingFacts::element_accesses_only` on a plain
local 1-D VLA when every mention of it is the array of a plain element read,
write, store or update, so no pointer into it exists. `sizeof` reads the extent,
not the array. Lowering then indexes the full-length `Vec`
(`vla_element_access.c`).

- Elements are 8 to 64-bit standard integers, `float` or `double`, without
  pattern init. This must stay a subset of what `vla_buffer` declares as
  `vec![0; n]`, because any other VLA's `Vec` has length 0.
- A write whose index mentions the same VLA (`v[v[0]] = x`) does not count:
  `IndexMut` borrows the `Vec` before the index is read. A read does.
- Decay, `&v[i]`, volatile or atomic access, an element address inside a macro
  wrap, any use inside a kept expansion, inner-function captures, OpenMP sharing
  and macro hidden arguments all leave every access raw. One raw use is enough:
  indexing reborrows the buffer and would invalidate the raw pointer.

## Heap buffers

`pointer::analyze` sets `PointerFact::owner = Some(Owner::Vec)` on a local
8-bit pointer that owns its allocation. Lowering declares it `Vec<T>`
(`vec![0; n]`), lowers `p = realloc(p, n)` to `resize(n, 0)`, and a null
compare on it to a constant (the allocation aborts instead of returning NULL).
An `if` directly testing that comparison keeps only the selected arm.

`free(p)` is elided (`ValueFacts::elided_release`) when only other frees
follow it and then a `return`, or the end of the block that declares `p`: the
scope's own drop releases it there. Any other free is an early release the
programmer placed on purpose and stays `drop(p)`. The fact also carries a `many` borrow, so indexing,
`mem*` buffers and raw libc arguments (`p.as_mut_ptr()`) reuse the slice-view
paths, and callees it is passed to can lift to `&[T]`/`&mut [T]`.

Ownership needs no CFG. Dropping where C leaks is unobservable, so "freed once
on every path" is not required; the conditions are no alias, no escape, no use
after free:

- the `let` initializer is `malloc`/`calloc` in a unit with std (hosted, no
  `-nostdinc`), and every other write is a statement `p = realloc(p, n)`;
- the function has no goto, label, label address, computed goto or SEH;
- each `free(p)` is the last read of `p` in walk order at the `let`'s loop
  depth, or is terminal: in a run of frees directly before a `return` that does
  not mention `p`;
- the copy class is the node alone, not ESCAPE/MACRO, not returned, and no
  callee parameter it reaches has FREE.

A null check never sets NULLABLE, so an owned buffer's checks do not make a
callee's parameter nullable. `Owner` is the
extension point for `Box<T>`, `Vec<T>`, `CString` and `String`.

### Byte-buffer control flow

- `q = realloc(p, n); if (!q) { ... return ...; } p = q;` lowers to
  `p.try_resize(n, 0)` and a failure branch. The size must be provably
  positive. The result binding may only be tested and assigned back to `p`.
  Failure arms that call into other code or inspect `errno` stay raw.
  A failed resize leaves the old vector available to the failure arm.
  An adjacent initial `malloc` null guard with an early return also keeps its
  failure arm through `Vec::try_filled`.
- A release followed by `p = NULL` can drop the dead reset. An immediately
  following null test folds to the cleared state. Other pointer uses after
  release still block ownership.
- A terminal `free(p)` in each arm of the same `if` counts as one final
  release for ownership eligibility. Keep both generated drops when work
  follows the join.

### Guarded typed allocations

- `guarded_heap::analyze` lifts a null-initialized integer pointer with one
  conditional `malloc` or `calloc` and a following presence check. The
  allocation must have a positive constant element count from `sizeof(T)` or
  `sizeof(T) * count`.
- In the success arm, track the cursor's constant offset from the allocation
  base. Dereferences must be in bounds, reads must follow a write to that
  element or a zeroed allocation, and the final `free` must resolve to offset
  zero. Every pointer use must be accounted for by the local def-use proof.
- Track the initialized prefix separately from the allocation extent.
  `malloc` reserves with `Vec::try_alloc`. Sequential stores and simple
  counted fill loops append with `push`. A whole-buffer zero `memset` fills
  at its original position. `calloc` initializes the prefix with
  `Vec::try_filled(count, 0)`.
- Use `Vec<MaybeUninit<T>>` when stores leave holes. Lower loads only at
  proven initialized slots. A guarded, increasing `realloc` reserves more
  capacity for a prefix vector or adds uninitialized slots for a sparse one.
  The old extent and contents remain available on the failure path.
- A skipped or failed allocation gives `None`. The shared release rule
  elides scope-exit drops and keeps explicit drops before later work.

## Effect summaries

`effects::Effects` (`slate-8ge7.16`) answers "can this call reach object S
while it runs?" for the pointer analysis, and is the place to extend for later
questions of the same shape (`slate-8ge7.17`, purity for `slate-8ge7.9`).

- Per function, from the pointer summary walk: the mutable internal statics it
  names (`Summary.reads` and `written`), its direct callees, and `opaque`.
  `opaque` is set by an indirect call, a call to an undefined function without
  a libc identity, an undefined call passing a function pointer (a callback),
  asm with a non-empty template, and OpenMP bodies. A nested function or block
  literal only marks its captures; calling it is an unresolved call, which is
  opaque.
- `opaque` closes over callers in one reverse pass. Who reaches S is a reverse
  search from S's direct namers, run once per static that appears as a proof,
  so cost is linear per queried static.
- Consumer: a mutable `static` array (internal linkage, not volatile or atomic)
  decayed at a call with its full extent proves a pointer+length pair when S's
  address never leaks, the callee is not opaque, and the callee does not reach
  S. S leaks when a global initializer names it, an escaping or unknown use
  takes its address, an escaping or returned callee parameter receives it, or
  a local copy of its address escapes, is returned or is passed to any call. A
  local copy that stays local (the `ptr_offset` temporary of `s[0] += 1`) does
  not leak. Another argument of the same call naming S or containing a call
  also blocks the proof, because Rust evaluates it while the slice is live.

Limits: a static whose address is stored anywhere (a `static int *tail =
&values[2]` initializer) never proves, even when the callee cannot load that
pointer; that needs points-to for the holders.

## Stdarch representation

`stdarch/` classifies functions and vector values for intrinsic lowering
(`slate-yar4.87.5.8`). `header_intrinsic` matches a system-header (or aarch64
`c_builtin`) function to the generated stdarch table by name and signature;
`UnitFacts::stdarch` exposes the match. The table uses neutral `Lane` and
`Gate` enums; lowering maps them to Rust types and crate features.

`representation::analyze` gives a vector binding a core::arch type
(`UnitFacts::representation`) when that saves conversions:

- Nodes: vector locals, temporaries and parameters, and a vector return slot
  keyed by the function's binding. Value flow unions them: a plain read used
  as a `let`/temporary initializer, written to a binding, returned, or passed
  to a parameter of a participating function (defined with a known body, not
  `main`, prototyped and not variadic, address never taken, not itself a
  stdarch function). Exported functions participate: a core::arch vector has
  the same C ABI as `core::simd`.
- Votes: a member passed to a stdarch parameter, or defined by a stdarch call,
  votes for that arch type. Any other read (operator, lane, ordinary call) or
  any other definition (literal, operator result) votes `Simd`. A class takes
  the arch type T with the most votes when the conversions it would cost (Simd
  votes plus other arch votes) do not exceed the arch votes. Ties go to the
  arch type.
- Pinned to `Simd`: a binding that appears in any place other than a plain
  read or a plain write target (address taken, lane write, compound update,
  `Store` in value position, atomics, asm operands), static/thread/byref/
  register/cleanup variables, block, nested-function and OpenMP captures,
  reads that are a macro argument hole (the hole and its template are lowered
  separately), parameters and returns of non-participating functions, and
  every node of a function containing an inner function.
- A declaration resolved to a participating definition gets the
  definition's parameter and return facts, so extern declarations and call
  sites agree with it.

- NEON tuple records (`slate-yar4.87.5.9`): a struct whose only field is
  `array<vector, 2..4>` (`int32x4x2_t`, `Program::vector_tuple_length`) is a
  node like a vector, and its arch type is the xN tuple
  (`core::arch::aarch64::int32x4x2_t`). A constant element access `r.val[k]`
  (`stdarch::tuple_element_place`) is a plain use, and lowers to `r.k`, which
  has the arch element type. An element read passed to a stdarch parameter
  votes for the tuple (`tuple_of`). An element written from a stdarch call
  votes the same way. Copies from an element of another tuple of the same
  length union the two tuples. A full aggregate `{ {a, b} }`
  (`tuple_aggregate`) counts as element writes and lowers to the tuple
  constructor `int32x4x2_t(a, b)`. A variable index, an element address, a
  lane write or an element inside a macro hole pins the tuple to the C record.
  An arch tuple with no initializer is `zeroed()`.

Fixtures: `tests/fixtures/aarch64/neon_stdarch_boundaries.c`,
`tests/fixtures/aarch64/neon_stdarch_tuples.c`.

Limits: pointers, arrays, fields and globals stay `Simd`, so a vector loaded
or stored through memory converts at the access (`slate-yar4.87.5.17`).

## Padding observation

`padding::unobserved_objects` (`slate-o3gw.28`, statics `slate-o3gw.32.2`)
sets `BindingFacts::padding_unobserved` on a plain automatic local, a plain
static local, or an internal-linkage static definition without section, used,
retain, alias or asm name, when its type may have padding (any record:
`Program::never_padded` is false) and no use can read its padding bytes. A
value with undefined padding (`T::ZERO`, a struct literal) may then replace
bytes C zeroed with `memset`, static storage or `= {0}`. Records count as
padded on every target so the fact, and the output, agree across `--merge`
targets. Global initializers of the unit are scanned like function bodies.

- Allowed: reads, writes and address-of of padding-free sub-objects (fields,
  elements through a decay); whole or padded writes; the destination of
  `memset`/`memcpy`/`memmove`; its address passed uncast to a resolved
  callee's parameter that is itself unobserved.
- Observed: a whole or padded sub-object read (a struct copy), a pointer cast
  of its address (`(void *)&x`, `(char *)&x`), an address passed to an
  unresolved, variadic or unprototyped callee, a padded atomic exchange, any
  asm statement or nested function in the body.
- A pointer-to-padded-record parameter is unobserved when every read of it is
  a dereference base, a comparison, a `mem*` destination or an uncast argument
  to another unobserved parameter, and its address is never taken. Parameters
  form a graph over call edges; observation propagates backwards over it once,
  so recursion and pass-through chains resolve linearly.

Consumers:

- A discarded full-size `memset(&x, 0, sizeof x)` becomes `x = T::ZERO`;
  declaration sinking then folds a leading reset into the `let`.
- The aggregate initializer of a local or static with the fact lowers to a
  struct literal (`T { a, b }`, or `T { a, ..T::ZERO }` when partial) instead
  of a zeroed temporary filled field by field; nested aggregate members inherit
  it, compound literals inside it do not. A static with no initializer is
  `T::ZERO`. External statics keep `zeroed()`.
- `ZERO` exists for a struct whose fields all have a const zero, and for a
  union with a member that covers every byte (member size equals the union's
  and the member has no padding, union or bit-field): `U { m: ZERO }` is then
  byte-identical to `zeroed()`. A union with no covering member has none
  (`slate-o3gw.32.3.1`).

Limits: an object handed to a callback-driven iterator as `(void *)&ctx` is
always observed, because the cast hides which parameter type reads it.

## Def-use

`def_use::DefUse::of(body)` (`slate-8ge7.5`) is one function's def-use, built
in one walk over the IR. It is the base for local facts that need "who reads or
writes this binding, and where", in place of each analysis keeping its own
walker. No SSA: one C variable keeps one Rust binding, and the `slate-8ge7.1`
benchmark showed no analysis that SSA would make asymptotically cheaper.

- Positions number statements in pre-order, so a statement's subtree is a
  contiguous range. Each use records its binding, its position, and its access:
  `Read`, `ReadProjection`, `Initialize`, `Write` (assignment or update),
  `Argument` (direct address or fixed-array argument), `Escape` (other address
  uses, place operand, asm operand, OpenMP clause, nested-function or
  `__block` capture, `cleanup`), or `Capture` (a VLA extent named by a type, or
  a by-value block capture: a read with no value site, so it cannot
  be substituted). DefUse stops at inner functions; it sees their captures at
  the literal, not their bodies. An update (`x += 1`,
  compare-exchange) is both a read and a write. `only_plain_reads(b)` requires at
  least one use, all direct reads with plain access and no atomic ordering.
  Qualified reads still count as reads for other analyses.
- Each loop and switch records its body's range, so "inside this loop" is a
  range test. Labels, asm, SEH `__try` and OpenMP regions, and every `case` with
  its switch's position, are recorded to reject unstructured regions.
- Position order is execution order only within a range with no label, case,
  or jump in it. There is no function-wide order or CFG (`slate-8ge7.22`): an
  ordering query proves its range is straight-line (`structured`, or a sibling
  scan that rejects labels, cases and jumps), so gotos elsewhere in the
  function cannot enter or leave it.

### Binding mutability

- `BindingFacts::mutability` records writes after initialization, opaque
  place uses, and direct address or array arguments that may become borrows.
  Lowering resolves those arguments against the selected parameter
  representation. A shared borrow can use an immutable binding, and a write
  through a pointer can leave the pointer binding immutable.
- `BindingMutability::exposed` is set when the binding has an opaque place use
  or a direct address or array argument, so a write through a pointer may reach
  it. Plain writes do not set it. Asm outputs count as opaque uses.
- Mutability collection uses `for_each_function_ref` to build one `DefUse`
  per scope. By-value block captures get facts scoped to their invoke function.
  A by-reference capture loads an immutable pointer binding to writable storage.
  Aligned array field reads are projections. Packed or underaligned fields
  retain the conservative address-use classification.
- Lowering marks Rust-created writes where it emits them, including aggregate
  fills, dispatch slots, and OpenMP firstprivate copies. Kept macro places
  retain conservative mutability.
- `decl-init` also folds an adjacent uninitialized scalar or pointer
  declaration and two branches ending in a single write into a conditional initializer.
  The condition and the branch prefixes must leave the binding untouched.
  Asserts that don't use the binding may come between the declaration and its
  first write or the `if`, and asserts and comments may be in branch prefixes.
  Branch prefixes stay inside their arm's statement expression. The pointer
  analysis looks inside statement expressions, so `lower_borrow` and
  `lower_optional` must too: borrowing the raw result instead turns a null
  arm into `Some(&*null)` (`slate-8ge7.26.12`).

### Counted loops

`counted_loops::analyze` is the first consumer. It produces
`UnitFacts::counted_loop(for_id) -> CountedLoop { index, start, end, inclusive }`
for a `for` whose index provably runs over `start..end`. The conditions are in
[ir/control-flow](ir/control-flow.md#counted-loops). It used to be a sema pass
that wrote `counted:` into the IR; the IR no longer carries it.

Lowering reads `start` and `end` from the fact, not from the `for`. They are
clones of IR values, so a macro body keeps its `macro_arg` holes; the
`SLATE_CHECK_MACRO_TEMPLATES` self-check strips them before lowering.

### Implicit-return captures

`implicit_return::unread_captures` handles functions with
`Fallthrough::Return` (i686 MS `__asm`). When control cannot reach the end, it
sets `unreachable_end` on the function and `unread_capture` on each binding the
fallthrough value reads. The check may only overestimate what is reachable:
every label, case and asm entry label counts as reachable, asm that control
reaches always completes, and any `break` in the function counts, even inside a
statement expression. Keep new statement kinds on the reachable side.

### Inline temporaries

The `inline-temps` transform (`transform/inline_temporaries.rs`,
`slate-8ge7.9.1`, a transform since `slate-8ge7.24.1`) deletes an IR
`Statement::Temporary` (printed `let %n: T [synthetic]`, lowered as `__v<n>`)
and moves its initializer, same `NodeId`, into its one read. It runs in both
slots: before macro_keep, so macro_keep surveys IR without those temporaries,
and after the strip, for temporaries inside expansions macro_keep dropped. A
temporary qualifies when all of these hold:

- the temporary has an initializer, is not
  `unsequenced`, has the initializer's type, has exactly one plain read, and no
  record field type captures it;
- the read is in one of the next 32 sibling statements (or the list's tail
  value), in that sibling's own values (not a nested body), and not inside a
  macro argument, statement expression, or address-of;
- no sibling in between is control flow or opaque (labels, cases,
  break/continue/goto, asm, SEH, OpenMP, fences), and the producer's effect
  summary does not conflict with what runs between it and the read, or with
  what runs before the read inside the consuming statement. A call, intrinsic
  or compare-exchange that contains the read counts as running after it.
- an effectful producer is never moved under a `&&`/`||` rhs or a `?:` arm;
- the initializer is not the address of an automatic compound literal, which
  sema saves so its initializer runs once.

Each statement list is processed in order and each move happens before the
next temporary is decided, so a chain (`t1 = a; t2 = t1 + b; use(t2)`)
collapses in one pass and `t2`'s producer summary already includes `a`. The
lowerer sees no inlinable temporary, so the goto state machine needs no special
case. The lowering-side gates (`element_view`, `borrow_of`, `c_string_of`)
were dropped: across 3067 fixtures none ever blocked a candidate. Temporaries
the lowerer itself makes (`__t<n>`) are not covered (`slate-8ge7.24.2`). No
engine rule folds temporaries afterwards: `inline_temps::late` was deleted
because it moved a saved read of a static past a call. What it still tidied is
in `slate-gbgp.15` to `.17`; `unused-extents` covers the VLA sizes.

### Unused extents

`unused-extents` (`transform/unused_extents.rs`, `slate-8ge7.24.30`) runs in
`Slot::AfterMacroStrip`, before `inline-temps`. A VLA extent that only names a
type keeps its bound's temporaries alive: in `(int (*)[++i])p`, the `++i` result
is read by both the write and the extent. The pass deletes such an extent,
rewrites `vla<T, %e>` to `vla<T, *>` (and a parameter's `[array=%e]` to
`[array=*]`), and `inline-temps` then folds the bound into its write.

The temporary's initializer must be free of effects (constants, plain binding
reads, conversions, arithmetic). An extent is kept when any of these names it:

- a read, write, address or inner-function capture (`sizeof` reads it);
- the size of the `element` of a pointer offset or difference (the stride), of
  a layout query's type, or of a local or parameter (VLA storage);
- a call signature or return type;
- a record field or typedef in the type table (`PassContext::captured`);
- anything in a kept macro region.

A pointer's size does not depend on its pointee, so an extent inside a pointer
type (`int (*values)[n]`, `sizeof` of a pointer to a VLA) is not a size use.

Functions with OpenMP regions are skipped. Fixture:
`fixtures.transforms/unused-extents,inline-temps/`.

## temp-copies

`temp-copies` (`transform/temp_copies.rs`, `slate-8ge7.24.16`,
`slate-8ge7.24.38`) runs in `Slot::AfterMacroStrip`, after `inline-temps`. Sema
binds an operand it reads more than once (`*p += 1`, the x86 header builtins,
`a = b = x`), and `inline-temps` moves only single-read temporaries. When such
a temporary is a plain copy of a parameter, local or other temporary, this pass
replaces its reads with reads of the source and deletes it. The initializer
must be exactly a plain read of the source with the same type, and the
temporary must not be `unsequenced` and must have only plain reads
(`only_plain_reads`). A volatile or atomic read must keep its original binding.
Neither may be captured by a record field type, and the copy and its uses must
be outside kept macro regions. The source must also be one of:

- a parameter whose every use in the function is a read (`never_changes`), so
  no ordering check is needed;
- a parameter, temporary or plain automatic non-`__block` local that is only
  read and written by name (`private`: no address, capture or argument borrow).
  All reads of the copy must be in the next 32 statements of the list that
  declares it. No statement up to and including the one with the last read may
  write the source or contain a label, asm, OpenMP or SEH, or a case of an
  outer switch. Checking whole statements covers a write later in a loop body,
  and running the declaration again gives the copy a new value before it is
  read again.

One round never removes a copy whose source is also being removed. The next
round checks it against the new source, because the new source may change
sooner.

A copy of a global or address-taken local stays, because a call or a store
through a pointer may change it. So does a copy that saves an old value (`n++`),
or one read in a loop condition's tail value unless its source is a parameter
that never changes.

The pointer analysis then sees the source used directly, so `*p += 1` on a
lifted `p: &mut i32` needs no `unsafe`. No Rust rule removes copies:
`raw_ptr_alias::elide` was deleted in `slate-8ge7.24.38`. Its check of the
source missed changes made through calls and pointers.

## Shadow mode

A port runs next to the Rust-side pass it replaces until every difference is
triaged as an improvement (with a fixture) or a bug (`slate-8ge7.4`). Only then
does lowering read the fact, and the Rust-side pass is deleted.

The harness (`SLATE_SHADOW`, `backend::shadow_diff`, `Program.shadow`,
`tools/shadow_report.py`) was deleted with `pointer_lattice`, its only user,
in `slate-8ge7.7`. It compared decisions per binding keyed by `(unit, Rust fn
name, binding name)` and printed one `slate-shadow` line per difference. The
next port restores it from the commit before that deletion.

## Related

- [pointer-capability-lattice](pointer-capability-lattice.md): the lattice the
  first port reimplements on the IR.
- [ir/pipeline](ir/pipeline.md#node-identity-and-metadata): how `NodeId`s are
  allocated and preserved.
- [entity-model](entity-model.md): `BindingId`s and redeclaration merging.
