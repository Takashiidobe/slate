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

## IR interpreter

`slate-ephyra interp FILE.c|FILE.ir [COMPILER ARGS..]` lowers the file to slate
IR (or parses printed IR) and runs every defined zero-parameter function,
printing one line each: `return <type> <value>`, `ub <kind> in <op>`, `trap in
<op>`, `unsupported: <what>`, or `out of fuel`. It covers integers and bools in
scalar locals, integer conversions, arithmetic per each node's `ArithSema`,
structured control flow and direct calls. It follows the IR's semantics only:
it does not detect unsequenced modifications.

Fixtures live in `tests/fixtures/interp/` (`// INTERP-ARGS:` sets compiler
arguments) and run under `cargo nextest r --release --profile ephyra`.
Regenerate their CHECK lines with
`python3 crates/slate-ephyra/tools/update_interp_checks.py [FIXTURE..]`.
