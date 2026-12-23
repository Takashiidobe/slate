# slate-fuzz

Build with `cargo build --release -p slate-fuzz` from the workspace root.
Run the crate's tests with `cargo nextest r --release --profile fuzz`.

## Target a transformation

Start with a small run and inspect which IR nodes the generator produced.
Use the same mode, depth and seed range to check a pass on those modules.

```sh
target/test-cache/release/slate-fuzz fuzz-ir --mode cast-i64-i8 --depth 4 --seed 27 --cases 1000 --coverage-json > /tmp/coverage.json
target/test-cache/release/slate-fuzz fuzz-passes --mode cast-i64-i8 --depth 4 --seed 27 --cases 1000 --passes const-fold
target/test-cache/release/slate-fuzz fuzz-ir --mode cast-i64-i8 --depth 4 --seed 27 --dump > /tmp/case.ir
```

The `coverage` array groups generated nodes by `family`, `operation`, `input`
and `output`. For binary operations, `input` refers to the left operand.
Each row includes the total `nodes` and the `first_seed` to replay with
`--dump`. Counts include nodes in branches the interpreter never takes.
The top level reports interpreter outcomes across the run. For counts of
which transforms changed a module, use `fuzz-passes`.

`fuzz-ir`, `fuzz-passes`, `fuzz-facts` and `fuzz-lowering` share these modes.

| Mode | Generated code |
| --- | --- |
| `expr` | Small integer expression trees (default) |
| `expressions` | Integer and Boolean expressions with varied conversion semantics |
| `locals` | Local bindings, copies, temporaries and branches |
| `control-flow` | Loops, blocks, switches and jumps |
| `cast-FROM-TO` | An expression converted to FROM and then TO |

Use distinct types from `i8`, `i16`, `i32`, `i64` and their unsigned
counterparts. A change of signedness inserts a reinterpretation before any
width change. The cast mode applies these conversions after generating the
expression at the requested depth.

Replay seeds with the same generator revision. The switch from Ephyra to
`fastrand` changes the seed sequence. Keep dumped IR or C fixtures for
long-lived regressions.

## Constant evaluation

The `fuzz` command generates integer
constant expressions under a flavor, target, `-std` and up to two flags that
change constant semantics, evaluates them in-memory with slate-parser, and
compares against the native compiler (clang, gcc, or cl.exe under wine).

```bash
target/test-cache/release/slate-fuzz fuzz --flavor clang,gcc --configs 96 --jobs 12
target/test-cache/release/slate-fuzz fuzz --flavor msvc --configs 6 --jobs 3
target/test-cache/release/slate-fuzz fuzz --pairs --flavor gcc --target i686-unknown-linux-gnu
target/test-cache/release/slate-fuzz repro target/slate-fuzz/findings/<hash>/fixture.c
```

## How it works

1. For each configuration the fuzzer draws batches of checks. Each check is one line:
   `v_N = (unsigned long long)(e)` and `k_N = sizeof(e) * 2 + signedness`.
   slate gets only `v_N = (e)`: `Sema::file_scope_integer_constants` (feature
   `test-hooks`, the same evaluator `_Static_assert` uses) returns its value and
   C type, and the fuzzer derives `v` and `k` from them, so each expression is
   parsed once. A batch with sema errors keeps the values of its clean lines,
   unless sema hit its error limit.
2. All checks of a config go to the native compiler in one `-c` compile. Values
   are read from the object file, so no target code runs.
3. A native error drops its check. A native UB diagnostic marks the check as UB:
   slate may reject it, but must not fold a different value (`ub-value`).
4. Mismatches shrink to a minimal expression and flag set, are deduplicated by
   signature, and are written to `target/slate-fuzz/findings/<hash>/`.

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
- `SLATE_FUZZ_DUMP=<dir>` keeps each native batch and its stderr.
- `SLATE_FUZZ_DEBUG=1` prints every mismatch and slate rejection.
- Add flags to `WEIRD_FLAGS` and targets to `TARGETS` in `src/config.rs`.

## Integer IR generator

```sh
target/test-cache/release/slate-fuzz fuzz-ir --seed 999 --cases 100000
target/test-cache/release/slate-fuzz fuzz-ir --seed 42 --depth 5 --dump > /tmp/case.ir
```

Each case builds one x86_64 Linux function directly in memory, validates it and
interprets it once. The seed advances by one per case. Replay a case with its
mode, seed and depth (1–5, default 5). `--dump` prints a single module to stdout and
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

`slate-fuzz validate FILE.c|FILE.ir [COMPILER ARGS..]` prints `valid` or
the first violation and exits nonzero on failure. Use
`slate_fuzz::validate(&module)` (re-exported from `slate_ir::validate`) in-process before interpreting generated IR.
The diagnostic identifies the function, node when available, and broken rule.
The checks cover expression and place types, binding scope, node identity,
macro regions and basic layout consistency. They do not prove that execution
is free of undefined behavior.

## IR interpreter

`slate-fuzz interp FILE.c|FILE.ir [COMPILER ARGS..]` lowers the file to slate
IR (or parses printed IR) and runs every defined zero-parameter function,
reporting the return value, undefined behavior, a trap, an unsupported
operation, or exhaustion of interpreter fuel. Pointer results show their
target and offset. Aggregate results show bytes in memory order, including
uninitialized bits and pointer provenance. Executing an IR statement marked
`unsequenced` produces an `unsequenced-access` UB outcome.

An undefined shuffle lane (`-1`) prints as `undefined` or `**` while the program
only copies or returns it. When an operation needs its value, the function runs
once for each choice and prints `unspecified: A | B`. A trailing `...` means the
choices were sampled: only values up to 8 bits and comparisons are enumerated.
`refine` requires each target behaviour to match some source behaviour. It is
`inconclusive` instead of a violation when the source was sampled.

The module runs as a complete program: constructors run first, and an undefined
weak symbol is null. Compiler builtins and the C library functions for memory,
strings, allocation, `ctype.h`, exact math and process exit are built in. A call
to any other function without a body is `unsupported`. `abort()` and `exit(3)`
print `abort` and `exit 3`; `refine` compares the status and the trace of
volatile, atomic and external events before it.

`RaiseException` is the only source of structured exceptions. A null dereference
or a division by zero inside `__try` is still `ub`, and no filter sees it. An
exception that no filter accepts prints `unhandled exception 0x...`. The
`CONTEXT` record and `ExceptionAddress` are uninitialized.

After `longjmp`, a non-volatile local that changed since `setjmp` is
uninitialized. A jump to a function that has returned is `ub invalid-jump`. A
`setjmp` that follows a call or another effect in the same expression is
`unsupported` when it returns for the second time.

An OpenMP parallel region runs its threads one at a time and tries each order in
which they can continue after a barrier, an atomic access or the end of a
thread. A team has two threads unless `num_threads` or `omp_set_num_threads`
says otherwise. `dynamic`, `guided`, `auto` and `runtime` schedules try
different assignments of chunks to threads. Two threads that use the same bytes
between barriers, at least one of them writing and not both atomic, are
`ub data-race`. Results of regions with atomics are always marked as sampled.
Locks and `omp_get_wtime` are not supported.

## Refinement checker

`slate-fuzz refine SOURCE TARGET [--inputs N] [--seed N] [COMPILER ARGS..]`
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
source or target on any input. For successful executions the checker compares
return values, final global memory, and the volatile, atomic, and fence trace.

## IR -> C

`slate-fuzz lift FILE.c|FILE.ir [COMPILER ARGS..]` prints standalone C for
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
`refine ... --emit-c target/slate-fuzz/refine`.

## Lowering fuzz

`slate-fuzz fuzz-lowering [--target T] [--object-only] [--seed N] [--cases N] [--mode M] [--inputs N] [--pack N]`
generates integer IR for `--target`, runs the
interpreter on edge and random inputs, and lowers each case to Rust with
`lower_module_entry`. It then builds `--pack` cases per crate with rustc against
prebuilt runtime rlibs. On Linux (x86_64, i686, aarch64 or armv7),
Windows MSVC (x86_64 or i686) with Wine, and macOS (x86_64 or aarch64) with Darling, each
binary runs once for all its cases:
`BINARY multi <case> <count> <args..> ..` prints `#<case>` and then one `{:?}`
result per input. Any case that is not clean in that run (a mismatch, a missing
section, a bad exit, a timeout) is rerun alone as `BINARY <case> <args..>`, and
only that solo run is reported. On both Arm targets this cuts QEMU process starts from
one per case to one per crate. Inputs on which
the interpreter stops (UB, trap, unsupported, out of fuel) are dropped, and so
is a case with no defined input left. Findings, each with a `fuzz-ir` replay
line, are lowering errors, Rust that rustc rejects (attributed per case by
`pack::build`), a nonzero exit or timeout, and a printed value that differs from
the interpreter's. Each finding's replay line is the `fuzz-lowering --seed S --cases 1`
command that rebuilds that case.

For Windows, install the matching Rust targets and follow the
[MSVC and Windows SDK setup](../../docs/src/setup.md#install-msvc-and-the-windows-sdk).
The harness uses `lld-link`, `clang-cl` and `llvm-lib` with the cl.exe
installation under `MSVC_WINE_ROOT` (default `~/.local/share/msvc-wine/opt/msvc`).
Wine runs x86_64 and i686 batches with inputs on stdin. AArch64 links
executables and skips execution. Use `--out` to keep the executables or
`--object-only` to skip linking and execution.

```bash
target/test-cache/release/slate-fuzz fuzz-lowering --target x86_64-pc-windows-msvc --mode expr --cases 100
target/test-cache/release/slate-fuzz fuzz-lowering --target i686-pc-windows-msvc --mode expr --cases 100
target/test-cache/release/slate-fuzz fuzz-lowering --target aarch64-pc-windows-msvc --mode expr --cases 100 --out /tmp/slate-win-arm64
```

For macOS, install the matching Rust target and use `--out` to keep the
generated Rust and Mach-O outputs:

```bash
target/test-cache/release/slate-fuzz fuzz-lowering --target aarch64-apple-darwin --mode expr --cases 100 --out /tmp/slate-arm64
target/test-cache/release/slate-fuzz fuzz-lowering --target x86_64-apple-darwin --mode expr --cases 100 --out /tmp/slate-x64
```

On Linux, x86_64 macOS runs automatically when `darling` is on PATH and
the SDK contains `usr/lib/libSystem.tbd`. Set `SDKROOT` to the macOS SDK
or use Slate's registered `slate/sysroots/<triple>/SDK` under the XDG data
directory. Linking uses clang and ld64.lld. The runner uses Darling's
guest Perl to set a timeout before executing each binary. Tested with
AUR `darling-bin` 0.1.20260608-3. A failed startup probe stops the run
before fuzzing so setup errors are reported once.

The [developer setup](../../docs/src/setup.md#run-macos-lowering-fuzz)
installs a pinned rootless nightly for both architectures with
`python3 tools/bootstrap_nix.py --darling-only`. The Nix shell selects
this launcher and supplies the QEMU command in `SLATE_DARLING_QEMU`.
For aarch64 macOS on x86_64 Linux, use matching [Darling nightly archives](https://downloads.darlinghq.org/#/nightly/)
for the x86_64 host, universal Mach-O image and ARM64 host. Extract the
ARM64 host separately for its Linux loader. Tested with 20261221
(`a187a99405`). The Intel-only AUR release lacks the ARM64 libraries.

Execution is automatic when `darling status --json` lists `arm64` in
`image.slices` and the emulator and loader are available. Slate sets
[Darling's emulator variables](https://docs.darlinghq.org/external-emulators.html)
on ARM64 child processes. To override either default, prefix a single run:

```bash
DARLING_EMULATOR_ARM64="/usr/bin/qemu-aarch64 -L /usr/aarch64-linux-gnu" \
DARLING_EMULATOR_ARM64_LOADER="$HOME/.local/opt/darling-arm64/libexec/darling/bin/mldr" \
target/test-cache/release/slate-fuzz fuzz-lowering --target aarch64-apple-darwin --mode expr --cases 1000
```

An explicit emulator command overrides the Nix setting. The loader search
checks the sibling `darling-arm64` installation beside the active host
first, then `~/.local/opt/darling-arm64` and `/opt/darling-arm64/libexec/darling/bin/mldr`.
Large argument lists can cause dyld failures under QEMU. The ARM64 runner
passes the same numeric arguments as whitespace-separated text through
standard input to `BINARY stdin` for both batches and solo retries.

Without the runner prerequisites or SDK, the default is object
compilation only. Use `fuzz-lowering --object-only` to force this mode.
It skips linking, execution and comparison with interpreter results.
`rustc-bench` accepts `--check` for metadata only and `--run` when a
runner is available.

Run either Linux Arm differential with the matching Rust target installed:

```bash
target/test-cache/release/slate-fuzz fuzz-lowering --target aarch64-unknown-linux-gnu --mode expr --cases 100
target/test-cache/release/slate-fuzz fuzz-lowering --target armv7-unknown-linux-gnueabihf --mode expr --cases 100
```

AArch64 uses `aarch64-linux-gnu-gcc`, `aarch64-linux-gnu-ar` and
`qemu-aarch64-static -L /usr/aarch64-linux-gnu`. ARMv7 uses
`arm-linux-gnueabihf-gcc`, `llvm-ar` and `qemu-arm-static`. Its QEMU prefix
comes from `arm-linux-gnueabihf-gcc -print-sysroot`. When GCC reports `/`,
the runner uses `/usr/arm-linux-gnueabihf`.

## Fixtures

`tests/fixtures/interp/*.c` (`// INTERP-ARGS:`) and `tests/fixtures/refine/*.c`
(`// REFINE-ARGS:`) are run by `tests/filecheck.rs`, under
`cargo nextest r --release --profile fuzz`. Each refine fixture is the
source and holds the CHECK lines, next to its target `NAME.tgt.c` or
`NAME.tgt.ir`. The `.ir` targets are printed IR, edited by hand to get
semantics C cannot spell, like `overflow=ub` under `-fwrapv`. Regenerate CHECK
lines with `python3 crates/slate-fuzz/tools/update_checks.py [FIXTURE..]`.

`lift_native` lifts every interp fixture and checks the C against the fixture's
CHECK lines. It runs the C natively (clang and gcc, x86_64 and `-m32`, under
`-fsanitize=undefined`; `-m32` skips files that need `__int128`), and through
slate-parser and the interpreter again.
