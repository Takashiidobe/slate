# slate-ephyra

Differential fuzzer for slate-parser's constant evaluation. It generates integer
constant expressions under a flavor, target, `-std` and up to two flags that
change constant semantics, evaluates them in-memory with slate-parser, and
compares against the native compiler (clang, gcc, or cl.exe under wine).

Run from the workspace root after `cargo build --release -p slate-ephyra`:

```bash
target/test-cache/release/slate-ephyra fuzz --flavor clang,gcc --configs 96 --jobs 12
target/test-cache/release/slate-ephyra fuzz --flavor msvc --configs 6 --jobs 3
target/test-cache/release/slate-ephyra fuzz --pairs --flavor gcc --target i686-unknown-linux-gnu
target/test-cache/release/slate-ephyra repro target/ephyra/findings/<hash>/fixture.c
```

## How it works

1. Per config, ephyra draws batches of checks. Each check is one line:
   `v_N = (unsigned long long)(e)` and `k_N = sizeof(e) * 2 + signedness`.
   slate gets only `v_N = (e)`: `Sema::file_scope_integer_constants` (feature
   `test-hooks`, the same evaluator `_Static_assert` uses) returns its value and
   C type, and ephyra derives `v` and `k` from them, so each expression is
   parsed once. A batch with sema errors keeps the values of its clean lines,
   unless sema hit its error limit.
2. All checks of a config go to the native compiler in one `-c` compile. Values
   are read from the object file, so no target code runs.
3. A native error drops its check. A native UB diagnostic marks the check as UB:
   slate may reject it, but must not fold a different value (`ub-value`).
4. Mismatches shrink to a minimal expression and flag set, are deduplicated by
   signature, and are written to `target/ephyra/findings/<hash>/`.

## Findings

`finding.json` holds the config, the expression, the native and slate values,
and whether the result depends on the target and `-std`. `fixture.c` carries
dejagnu directives (`dg-do`, `dg-options`, `dg-slate-flavor`) and asserts with
the native values. Convert the directives to `SLATE-FILECHECK-*` when a fixture
is promoted into `crates/slate-parser/tests/fixtures/`. For `ub-value` the
fixture is an initializer, because natives reject UB in an assert.

Categories: `value`, `kind` (size or signedness), `slate-rejects` (native
folds, slate says not constant), `ub-value`.

## Knobs

- `--cases` and `--checks` set the batch size per config (default 20 × 100).
- `--pairs` runs every flag pair once for each flavor and target.
- `SLATE_EPHYRA_DUMP=<dir>` keeps each native batch and its stderr.
- `SLATE_EPHYRA_DEBUG=1` prints every mismatch and slate rejection.
- Add flags to `WEIRD_FLAGS` and targets to `TARGETS` in `src/config.rs`.

## Integer IR generator

```sh
target/test-cache/release/slate-ephyra fuzz-ir --seed 999 --cases 100000
target/test-cache/release/slate-ephyra fuzz-ir --seed 42 --depth 5 --dump > /tmp/case.ir
```

Each case builds one x86_64 Linux function directly in memory, validates it and
interprets it once. The seed advances by one per case. Replay a case with its
seed and depth (1–5, default 5). `--dump` prints a single module to stdout and
its arguments and outcome to stderr.

The function takes one or two signed or unsigned 8-, 16-, 32- or 64-bit
parameters. Constants and arguments come exclusively from integer boundaries,
powers of two and their neighbors, and alternating bit patterns. Shifts use
0, 1, width − 1, width and width + 1. The generator varies arithmetic,
overflow policy, casts, comparisons and conditionals. It reports returns,
undefined behavior and traps separately. Invalid IR and unsupported outcomes
stop the run with the replay command. The combination count covers operations
and their input and output types.

This is a generator and interpreter smoke test. It does not compare transform
passes, invoke a C compiler or build Rust.

## Static IR validation

`slate-ephyra validate FILE.c|FILE.ir [COMPILER ARGS..]` prints `valid` or
the first violation and exits nonzero on failure. Use
`slate_ephyra::validate(&module)` (re-exported from `slate_ir::validate`) in-process before interpreting generated IR.
The diagnostic identifies the function, node when available, and broken rule.
The checks cover expression and place types, binding scope, node identity,
macro regions and basic layout consistency. They do not prove that execution
is free of undefined behavior.

The ephyra profile checks fixture modules from both `slate-parser/tests/fixtures`
and `slate/tests/fixtures` on either side of both transform slots. Parser jobs
that expect errors or only check preprocessing or the AST are excluded.
The gate caps existing duplicate-ID counts and recognizes specific producer
bugs tracked under `slate-xw0x.22.23.16` through `.20`. The library and CLI
apply every check, including on those inputs.

## IR interpreter

`slate-ephyra interp FILE.c|FILE.ir [COMPILER ARGS..]` lowers the file to slate
IR (or parses printed IR) and runs every defined zero-parameter function,
printing one line each: `return <type> <value>`, `ub <kind> in <op>`, `trap in
<op>`, `unsupported: <what>`, or `out of fuel`. It covers integers and bools in
scalar locals, integer conversions, arithmetic per each node's `ArithSema`,
structured control flow and direct calls. It follows the IR's semantics only:
it does not detect unsequenced modifications.

## Refinement checker

`slate-ephyra refine SOURCE TARGET [--inputs N] [--seed N] [COMPILER ARGS..]`
checks, per function defined in SOURCE, that TARGET's function of the same name
refines it (Alive-tv style, but by running the interpreter, not by proof).
Invalid source IR aborts the check. Invalid target IR is a violation even on
an unexecuted path. Where the source is defined, the target must return the
same value or trap too. Source UB allows anything. Target UB, a dropped trap or a different value
is a `violation`, printed with the input and both outcomes; `refine` then exits
nonzero. So `ub -> wrap` refines and `wrap -> ub` does not. Parameter spaces of
at most 16 bits run exhaustively. Larger ones get the per-type edge values
(including power-of-two neighbors and alternating bits) plus `--inputs` random
tuples (default 2000). `inconclusive` means the interpreter could not run the
source or target on any input. Only the return value is observed.

## IR -> C

`slate-ephyra lift FILE.c|FILE.ir [COMPILER ARGS..]` prints standalone C for
the interpreter subset. Its `main` prints each zero-parameter function's result
in `interp`'s format, or only the function named by `argv[1]`. The C is
deliberately flattened: one typed temporary per value, in the interpreter's
evaluation order, and a cast on every node. It spells the IR's semantics, so it
needs only `-std=gnu23`:

- `overflow=ub` uses the native operator on signed types of `int` rank or
  wider.
- `wrap` computes in an unsigned type.
- `trap` uses `__builtin_*_overflow` and `__builtin_trap`.
- Loop conditions are GNU statement expressions.

Functions it cannot lift (and their callers) are listed at the top as
`// @f: not lifted: ...`. clang and gcc only; MSVC is not supported.

`refine ... --emit-c DIR` writes `DIR/<source>.<function>.c` for each violation
where the source is defined. That file is the lifted source module, with a
`main` that calls the function on the counterexample. It is a
`crates/slate/tests/fixtures` differential fixture to check and promote by hand:
`refine ... --emit-c target/ephyra/refine`.

## Lowering fuzz

`slate-ephyra fuzz-lowering [--target T] [--seed N] [--cases N] [--mode M] [--inputs N] [--pack N]`
generates integer IR for `--target` (x86_64, i686 or aarch64 Linux), runs the
interpreter on edge and random inputs, and lowers each case to Rust with
`lower_module_entry`. It then builds `--pack` cases per crate with rustc against
prebuilt runtime rlibs. Each binary runs once for all its cases:
`BINARY multi <case> <count> <args..> ..` prints `#<case>` and then one `{:?}`
result per input. Any case that is not clean in that run (a mismatch, a missing
section, a bad exit, a timeout) is rerun alone as `BINARY <case> <args..>`, and
only that solo run is reported. On aarch64 this cuts qemu process starts from
one per case to one per crate. Inputs on which
the interpreter stops (UB, trap, unsupported, out of fuel) are dropped, and so
is a case with no defined input left. Findings, each with a `fuzz-ir` replay
line, are lowering errors, Rust that rustc rejects (attributed per case by
`pack::build`), a nonzero exit or timeout, and a printed value that differs from
the interpreter's. Each finding's replay line is the `fuzz-lowering --seed S --cases 1`
command that rebuilds that case.

## Fixtures

`tests/fixtures/interp/*.c` (`// INTERP-ARGS:`) and `tests/fixtures/refine/*.c`
(`// REFINE-ARGS:`) are run by `tests/filecheck.rs`, under
`cargo nextest r --release --profile ephyra`. Each refine fixture is the
source and holds the CHECK lines, next to its target `NAME.tgt.c` or
`NAME.tgt.ir`. The `.ir` targets are printed IR, edited by hand to get
semantics C cannot spell, like `overflow=ub` under `-fwrapv`. Regenerate CHECK
lines with `python3 crates/slate-ephyra/tools/update_checks.py [FIXTURE..]`.

`lift_native` lifts every interp fixture and checks the C against the fixture's
CHECK lines. It runs the C natively (clang and gcc, x86_64 and `-m32`, under
`-fsanitize=undefined`; `-m32` skips files that need `__int128`), and through
slate-parser and the interpreter again.
