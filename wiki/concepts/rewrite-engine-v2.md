# Rust rewrite engine

<!-- toc -->
- [Ownership](#ownership)
- [Scheduling and facts](#scheduling-and-facts)
- [Control-flow rewrites](#control-flow-rewrites)
  - [Explicit-tail-call candidate](#explicit-tail-call-candidate)
- [Unsafe placement](#unsafe-placement)
- [Macro boundaries](#macro-boundaries)
- [Validation](#validation)
- [Design history](#design-history)
<!-- /toc -->

## Ownership

| Component under `crates/slate/src/backend` | Responsibility                                       |
| ------------------------------------------ | ---------------------------------------------------- |
| `rust_ast`, `codegen`                      | Rust representation and emission                     |
| `interproc`                                | Call-graph, pointer, length and string analyses      |
| `engine`                                   | Post-lowering finishing passes (see below)           |

The backend consumes the Rust AST and the IR module's target facts. C typing,
conversions and layout remain slate-parser responsibilities.

## Scheduling and facts

- There are no per-function Rust rewrite rules. The arena, worklist and rule
  registry were deleted in `slate-8ge7.24.37` after every rule moved to a
  slate-analysis fact read by lowering. New local rewrites go in
  `crates/slate-analysis` as facts plus lowering, not as Rust-AST rules.
- `engine::apply_local` restores the C names lowering made unique
  (`shadow::lowered`, `shadow::restore`), then runs literal suffixes, macro
  templates, printf finishing and unsafe placement.
- Recover safer representations only from conservative evidence; uncertain
  aliases or escapes retain raw pointers.
- [Pointer capability lattice](pointer-capability-lattice.md) defines the
  interprocedural representation choices.
- Comments are sibling `Comment` statements tagged leading, trailing, or
  detached ([comment-placement](comment-placement.md)).
- No pass removes dead code that came from the C
  ([dead code](slate-analysis.md#dead-code)).

- IR analysis recognizes literal `printf` formats and checks argument places for
  underalignment. Keep calls that read underaligned fields as C calls because
  Rust formatting macros borrow their arguments.
- A format converts only when every conversion prints the same bytes in Rust:
  `%%` and `d i u x X o` with any length, width, `-`, `0` and `+`. Slate checks
  each argument's IR type: a different size keeps the C call, and a value the
  conversion would reinterpret gets a cast (`%d` of an `unsigned` is `u as i32`).
  `#`, the space flag, `*`, and precision on signed values stay C calls because
  Rust formats them differently (fixture `printf_integer_conversions`).
- `%s` and `%c` convert when slate-analysis knows the bytes and they are UTF-8: a
  literal, a constant-string local or global, an ASCII character constant, or `?:`
  of those. A literal that needs no padding goes into the format string, a choice
  becomes `if c { "a" } else { "b" }`, and a named string prints through its
  `&str` or `&CStr` view. C counts bytes for width and precision and Rust counts
  chars, so both need ASCII (fixture `printf_string_literals`).
- Any other `%s` or `%c` argument prints through `slate_support::c_print!`,
  `c_println!`, `c_eprint!` or `c_eprintln!`, with the argument wrapped in
  `c_text(pointer)` or `c_byte(byte)`. They take Rust format strings, but write the
  C bytes unchanged, so text need not be UTF-8, and width and precision count bytes.
  `c_text` reads the string while printing, after every argument is evaluated, and
  no further than the precision. Each call is one write, and a failed write is
  ignored. Never use `to_string_lossy` (fixture `printf_runtime_strings`).
- Windows prints every converted call through the `c_print` macros, never
  `println!`. There they write with the C runtime's `fwrite` to its own `stdout` or
  `stderr`, so text mode turns `\n` into `\r\n`, `_setmode(_O_BINARY)` still turns
  that off, and output keeps its order with C calls (fixture
  `msvc/printf_text_mode`). Each call flushes, because `std::process::exit` calls
  `ExitProcess`, which loses the buffer of a statically linked C runtime. A `--merge` that covers Windows uses these macros on
  every target (`MergedCrate`), so print statements need no cfg split.
- `println!` borrows a variable and reads it after evaluating every argument. If a
  later argument may write it, lowering copies it in place, `{ x }`, so
  arguments keep the order the IR gives them: right to left for gcc on x86, else
  left to right (fixtures `printf_argument_order`, `printf_argument_order_gcc`).
- The `printf` lowering finishes after the Rust shape rules so it can preserve
  writer results and surround C stdio writers with a Rust stdout flush and
  `slate_support::__slate_flush_stdout()`. Every writer gets both, because any
  `FILE *` can be `stdout` (`stderr = stdout`). Never use `fflush(NULL)`: it
  flushes the program's other streams, which loses write errors and breaks
  buffering (`slate-yar4.82`, fixture `stdio_flush_only_stdout`).
  Clear the format facts before merge compares the resulting Rust bodies.
- `printf`, `fprintf(stdout | stderr)`, `fputs`, `puts` and `putchar` become print
  macros when `UnitFacts::stream_printing` allows it for the stream:
  - `Never`: the program assigns or defines the stream. For `stderr`, also when it
    may be given a buffer or reopened: `setvbuf(stderr)`, or any `setvbuf` or
    `freopen` in a program that stores `stderr` or passes it to its own function.
  - `AfterFlush`: C code outside the program may have output pending (no unit
    defines `main`, or one references a function no unit defines, system headers
    and known libc functions excepted, or `dlsym`). Lowering flushes the C stream
    before each macro, and a call whose arguments may print stays a C call
    (bidirectional `stdout_interleave`, `stderr_interleave`). For `stdout` a unit
    without flushes counts too.
  - `Always`: no flush. `stderr` is unbuffered in C and in Rust.

  A header inline that writes (glibc's `putchar` at `-O2`) is flushed at its call,
  so the C calls in its own body do not count as unflushed
  (fixture `putchar_header_inline`).

  `--merge` analyzes one unit at a time, so it combines every unit's `StdioUse`
  into `SymbolOwners`.
- A libc identity needs the known function's header to be the outermost system
  header or the declaring file. bionic's `stdlib.h` includes `stdio.h`, so the
  outermost header alone is not enough.

## Control-flow rewrites

No goto rule is left in `backend/engine/rules/` (`slate-8ge7.24.10`). C gotos
are structured before Rust exists:

| CFG shape                                   | Where                                                                                                  |
| ------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| Forward/backward goto, label in a block/arm | IR pass `structure-goto` (labeled blocks, loops, label lifting, goto forwarding)                        |
| Diamond / single-exit tail                  | IR pass `labeled-blocks` (if/else and `match` arms, [slate-analysis](slate-analysis.md#labeled-blocks)) |
| Residual region (indirect gotos, rest)      | `lower_dispatch` + `frontend/lowerer/structure.rs`: dominators, natural loops, join labels             |
| Multi-entry cyclic region                   | `structure.rs` `split_irreducible`: a `__slate_state` selector per multi-entry SCC, recursively       |
| Switch fallthrough                          | `frontend/lowerer/switch.rs`: duplicated-tail `match`, or a case loop past the budget                  |

- `structure` returning `None` (an arm shape the extractor does not parse)
  keeps the flat `'__slate_dispatch: loop { match __slate_state }`; 5 regions
  in 4 fixtures after `slate-8ge7.24.10.11`.
- No rule edits labels (`slate-8ge7.24.24`). Lowering builds every labeled block
  with `structure::labeled_block` or `push_labeled`: an early exit's tail moves
  into its `else`, breaks that already end the block are dropped, breaks in a
  final loop lose their label, and the label stays only if something jumps to
  it. `label_needed` does the same for loop labels. Both also look for jumps
  inside expression blocks. `dispatch_merge` adds labels while it splices
  states, so it calls `settle_labels` once at the end.
- A returned value stays `Stmt::Return` through every rewrite and project pass;
  `Stmt::Expr` is always a discarded value. Only `Codegen::fn_def` drops the
  final `return` (`slate-gbgp.23`).
- Reuse the retained algorithms and registry; the removed frontend was
  CIR-specific, but these passes consume Rust AST. See
  [pass porting](pass-porting-workflow.md).
- Project translation runs the interprocedural rewrites once over all units
  (extern decls link to the defining unit by symbol), then the per-function
  rules per unit in parallel. Executable projects may lift non-root exported
  functions to pointer-ABI-identical types and retype callers' extern decls;
  library projects only touch `static` functions, so exported C signatures are
  kept.
- Executable projects also link units in Rust (`backend/link/`). Before the
  interproc solve, partition refinement groups each unit's records and structs
  by shape and by the groups of the types they reference. Generated
  `__SlateRecordN` names match by shape alone, a type's bit-unit wrappers count
  as part of its shape, and an opaque `struct T {}` joins the only complete
  group named `T`. Types named in an `impl` header, along with `LongDouble` and
  `VaList`, stay unit-local. Each group that spans more than one unit moves to
  `src/__slate_types.rs`, and units import it as
  `use crate::__slate_types::S as local;`, so their bodies are unchanged. A
  liftable export whose every cross-unit decl matches its definition type for
  type under those groups is bound by path: it loses `no_mangle` and
  `extern "C-unwind"`, callers' decls become
  `use crate::__slate_unit_<stem>::f;`, and string_params and length_lattice
  treat it as a candidate like a `static` function. An export that cannot be
  lifted (address-taken, `unsafe`, or with a `link_section`) is still bound by
  path under the same decl check, but keeps `no_mangle`, `extern "C-unwind"` and
  its C params, because its address may reach C code: sqlite passes
  `&sqlite3Apis` to `dlsym`'d extension entry points, so the fn-pointer fields
  that store these functions cannot change ABI. Rewrites are always on: there is
  no raw lowering mode.
- Function identity: lowering records every function whose address it emits;
  `frontend/distinct_functions.rs` marks the address-taken definitions that LLVM
  MergeFunctions could fold into another definition with the same signature
  shape, and `backend::place_in_distinct_sections` gives each one a unique
  `.text.slate_distinct.<unit>.<name>` link section (ELF only).
- [SQLite runtime case study](sqlite-runtime-performance.md) measures the
  effects of these generic passes.

### Explicit-tail-call candidate

- Example: `entry -> A or B`, with `A -> A or B` and `B -> A or B`. Extract each
  basic block into an internal helper; successor edges become `become a(...)` /
  `become b(...)`, removing the shared state dispatcher.
- Use guaranteed tail transfers through experimental
  [`explicit_tail_calls`](https://doc.rust-lang.org/unstable-book/language-features/explicit-tail-calls.html),
  rather than assuming an ordinary call will be optimized into a jump.
- Pass required live scalar values with compatible helper signatures/ABIs;
  passing a large state aggregate can retain the original copy overhead.
- Keep address-escaping C locals in stable storage owned by the outer wrapper.
  Helpers must not tail-transfer pointers into their disappearing local frames.
- Preserve the original exported function and C ABI, evaluation order, skipped
  initializers, uninitialized storage, and all region exits.
- Helper extraction affects function items and call-graph facts; integrate it at
  that boundary and invalidate/recompute affected analyses.
- Compare against structured output and SCC-local dispatch: executed C/Rust
  parity, tail-jump assembly, bounded stack use, live-state copies, code size,
  and runtime. Keep dispatch when eligibility or profitability is not
  established.
- Work: `slate-cgqg.3.1` coalescing, `slate-cgqg.3.3` retained-pass connection,
  `slate-cgqg.3.4` tail-call evaluation; retained structuring history:
  `slate-04q.85`.

## Unsafe placement

Decided in `slate-8ge7.24.11.9` (epic `slate-8ge7.24.17`). Unsafe is a marker
on the operation that needs it, not a node in the tree. The lowerer emits no
`unsafe` blocks, rules match and rewrite an unsafe-free tree, and one placement
pass before codegen adds the blocks.

Markers. Only the lowerer knows types, so it sets them; a rule that moves or
copies an expression carries them along, and two equal operations compare equal
(`*p = *p * x` folds to `*p *= x` with no peeling).

| Operation | Marker |
| --- | --- |
| Raw-pointer deref | `UnaryOp::Deref(Pointee::Raw)`; reference deref is `Deref(Pointee::Ref)` |
| `static mut`, extern static, weak extern read | `unsafe_` flag on `Expr::Var`; `Expr::var(name)` builds the safe case |
| Unsafe callee, fn-pointer call, `zeroed`, `va_arg` | `unsafe_` on `Expr::Call` |
| `.add`, `.offset`, `.read`, `.write`, volatile access | `unsafe_` on `MethodCall` / `MethodCallGeneric` |
| Union field | `union` on `Expr::Field` (a C fact; `&raw const u.f` is safe) |
| `Transmute`, `CopyNonoverlapping`, `PtrCopy`, `WriteBytes`, `InlineAsm` | none: unsafe by variant |

A side table was rejected: Rust AST expressions have no ids and rules rebuild
them freely. A missing marker fails the fixture with E0133; a spurious one is an
`unused_unsafe` warning.

Placement runs after the rule engine and after interproc/link, so a call that
link binds to a safe Rust path (its flag cleared) gets no block. It is local to
one function and never makes a function `unsafe fn`; that stays the
`FunctionName::is_unsafe` fact (`slate-eep4.6`, `slate-eep4.11`). Per statement:

- A marked operation in an assignment target wraps the statement:
  `unsafe { *p = v; }`.
- Otherwise each expression slot (let initializer, assigned value, condition,
  return value, expression statement) wraps the lowest common ancestor of its
  marked operations: `x = unsafe { *p };`, `if unsafe { *p } != 0 {`.
- Place contexts (`&raw`, field base, method receiver) follow the rules
  `nested_unsafe` used. A closure body is placed inside the closure.
- Never a whole function body.

A separate post-pass then merges runs of adjacent whole-statement unsafe blocks
that contain no `let`. Macro bodies are placed from their own contents only.

Placement replaces `nested_unsafe` and `NodeKind::Unsafe`, and covers
`slate-o3gw.21`, `slate-o3gw.18` and `slate-y0qs.13`.

## Macro boundaries

Under `--merge`, a kept C macro expansion lowers to a template and a call, as
described in [macro templates](slate-architecture.md#macro-templates). While the
rules run, an argument is a `$a()` hole, so no rule moves, merges, or drops its
evaluation, and a shape-matching rule cannot see through it.

`finish_holes` turns holes into `$a` before `printf` lowering finishes. Unsafe
placement runs afterward, including on macro bodies.

Expansions `macro_keep.rs` rejects carry no structure and stay inline, so a
rejected lift costs readability, never correctness.

Under `--merge` the largest group of units with identical definitions shares
`src/__slate_macros.rs` through `#[macro_use]`. Other units keep their own
definition, which shadows it. A macro body resolves items at the call site, so
each unit's own declarations apply.

## Validation

```bash
cargo clippy -p slate-c2rust --allow-dirty --fix
cargo fmt
cargo nextest r --release --profile slate
```

Run from the workspace root. The Slate profile covers rewritten single-file
fixtures, optimized project fixtures, and multi-unit project linkage.
`translate` and project translation both run the full backend. FileCheck blocks
in `tests/fixtures/` show which rewrites fire, and the `slate` profile enforces
them ([FileCheck](differential-fixtures.md#filecheck)).

## Design history

- [Historical index](../historical/index.md): prior worklist, query and Salsa
  designs, pass catalogs and measurements.
- [Pass-porting workflow](pass-porting-workflow.md): current workflow for
  adapting retained algorithms.
- Earlier corpus timings used a different frontend and are not current
  performance claims.
