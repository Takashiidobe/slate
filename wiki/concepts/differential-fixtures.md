# Differential fixtures

<!-- toc -->
- [Suites](#suites)
  - [Build-only fixtures](#build-only-fixtures)
  - [Targets](#targets)
- [Shared vendored builds](#shared-vendored-builds)
- [Supported/unsupported ratchet](#supportedunsupported-ratchet)
- [Triage](#triage)
- [Workflow](#workflow)
- [IR mutation testing](#ir-mutation-testing)
- [Per-fixture compiler flags](#per-fixture-compiler-flags)
- [Comparing stderr](#comparing-stderr)
- [Failing asserts](#failing-asserts)
- [FileCheck](#filecheck)
<!-- /toc -->

Fixtures are C programs. Slate compiles and runs the C source with `clang` on
PATH (the oracle) and the generated Rust, then requires identical stdout and
exit status. Runtime parity is the only correctness gate.

Build-only platform fixtures check compilation and generated output when
execution is unavailable; they do not establish runtime parity.

## Suites

`generated_differential`, `gcc_torture_suite`, `gcc_dg_suite`, and
`c_testsuite_suite` translate every fixture through the slate-parser frontend
(`support::translate_slate`, i.e. `slate translate`). That runs the backend
rewrite pipeline. Headers come from slate-sysroots. Corpus suites run for the
host target only. Together with `chibicc_suite`, these suites make up the
`slate` nextest profile:

```bash
cargo nextest r --release --profile slate
```

Run it from the workspace root. `chibicc_suite` uses `translate-project` for
two-TU fixtures. Additional suite coverage is tracked for restoration in
`slate-p58o.6.7` through `slate-p58o.6.17`; the fixture directories remain.

### Build-only fixtures

- Put C fixtures in `tests/fixtures.build/<platform>/` when execution is unavailable.
- Declare targets with `// SLATE-BUILD-TARGETS: <triple> ...` and compiler flags
  with `dg-options`. Target selection is independent of the host.
- `build_filecheck` compiles C to an object and builds the generated Cargo
  library, then FileChecks its translated unit. It never executes platform code
  or requires a platform linker. Use functions and compile-time assertions;
  these fixtures have no `main`.
- An optional same-name `.rs` sidecar supplies compile-time assertions in the
  generated library root; it contains no test functions and is not executed.
- Every fixture needs a generated `SLATE-FILECHECK` block. Regenerate with
  `python3 crates/slate/tools/update_filecheck.py <fixture.c>`.
- Run all cases with
  `cargo nextest r --release --profile slate --test build_filecheck`.
  `SLATE_DIFF_FIXTURE=<stem>` selects a fixture name; `SLATE_TEST_TARGETS`
  optionally restricts its declared targets.

### Targets

`generated_differential` runs once per target in `SLATE_TEST_TARGETS`
(comma-separated, default `x86_64-unknown-linux-gnu`). Each Linux target runs the
target-independent `tests/fixtures/*.c` plus `tests/fixtures/<arch>/`, where
`<arch>` is the triple's first component (`arm` for `armv7`). Put a fixture in
an arch directory only when it cannot be target-independent (inline asm, ISA
intrinsics). `tests/fixtures/gcc/` and `tests/fixtures/gcc/<arch>/` hold
gcc-flavor fixtures: they translate with `--flavor=gcc` and the oracle is real
gcc (`gcc -m32` for i686, `aarch64-linux-gnu-gcc` for aarch64,
`arm-linux-gnueabihf-gcc` for armv7). Leave `--flavor=gcc` out of their
`dg-options`. `tests/fixtures/msvc/` and `tests/fixtures/msvc/<arch>/` translate
with `--flavor=msvc`, and the oracle is real `cl.exe` under wine
([MSVC oracle](msvc-oracle.md), `MSVC_ARCH=x64` for x86_64, `x86` for i686 and
`arm64` for aarch64). They translate for `<arch>-pc-windows-msvc`, so Windows
predefines and LLP64 layout match the oracle, and the Rust is built for that
target with lld-link, clang-cl and msvc-wine's `LIB`/`INCLUDE` and run under
wine, as a separate batch. wine on an x86_64 host cannot run ARM64 PE binaries,
so aarch64 is build-only: cl.exe compiles the C, the Rust builds and is
FileChecked, and nothing runs. `msvc/aarch64/` fixtures check at compile time
instead (`#error`, and `_Static_assert` with `/std:c11`). Without that toolchain
or rustup target they translate for the linux triple. armv7 has no MSVC target
or oracle, so it skips `msvc/`, including in the `.unsupported` tree. Each passes
`/Zc:preprocessor` in `dg-options`, because cl.exe's default is the traditional
preprocessor, which slate never emulates. They also check themselves, calling
`abort()` on a mismatch: when wine or msvc-wine is missing, the Rust must exit 0
with empty stdout. A Windows FileCheck block lists `<arch>-pc-windows-msvc`;
`update_filecheck.py` runs the matching linux target to produce it. The
`.unsupported` tree has the same `gcc/` and `msvc/` directories. Nextest
profiles pick targets through setup scripts in `.config/nextest.toml`:

```bash
cargo nextest r --release --profile i686      # natively, with -m32
cargo nextest r --release --profile aarch64   # under qemu-aarch64-static
cargo nextest r --release --profile arm       # armv7-unknown-linux-gnueabihf under qemu-arm-static
cargo nextest r --release --profile targets   # x86_64, i686, aarch64 and armv7
cargo nextest r --release --profile clang           # clang fixtures of both crates
cargo nextest r --release --profile gcc             # gcc fixtures of both crates
cargo nextest r --release --profile msvc            # msvc fixtures of both crates
cargo nextest r --release --profile darwin          # macOS fixtures under Darling
```

For `generated_differential`, Darwin targets run only
`tests/fixtures/darwin/*.c` and `tests/fixtures/darwin/<arch>/*.c`. The profile
also runs the `darwin` and `darwin-aarch64` bidirectional platforms. Install the [Darling runner and SDK](../../docs/src/setup.md#run-macos-lowering-fuzz).
The profile requires both x86_64 and aarch64. Clang uses macOS 10.4 for the
unversioned triple to match Slate's deployment predefines, including the
x86_64 inode layout. Both executables must exit successfully and agree on stdout.

Each triple has its own batch Cargo cache, C binaries and `.runtime-ok`
markers under the usual test cache and `target/difftest-generated/<triple>/`
directories. An unchanged executable pair and runner configuration reuse a
successful comparison. FileCheck reruns when its inputs change. Remove the fixture's marker to
force execution. Regenerate both architectures with
`python3 crates/slate/tools/update_filecheck.py 'crates/slate/tests/fixtures/darwin/*.c'`.
The tool includes architecture subdirectories and reruns the requested cases.

`SLATE_DIFF_FLAVOR=<clang|gcc|msvc>` limits `generated_differential` and the
unsupported ratchet to that flavor's fixtures: the root and arch directories for
`clang`, `gcc/` or `msvc/` otherwise. `gcc` and `msvc` also skip the check that
every `<triple>.txt` entry ran, since those lists name clang fixtures. Each
flavor profile sets it, adds slate-parser's fixtures of that flavor, and runs
x86_64, i686 and aarch64 (`msvc`: aarch64 build-only).

`tests/fixtures.unsupported/<triple>.txt` lists target-independent fixtures that
still fail on that target. A listed fixture that passes, or an unlisted one that
fails, fails the run. `fixtures_unsupported_tests_still_fail` and
`fixtures_unsupported_triage_report` also run once per target, over
`tests/fixtures.unsupported/*.c` plus `tests/fixtures.unsupported/<arch>/`, and
the target profiles include the ratchet. A fixture that passes on any target
prints its `git mv`, the `update_filecheck.py` command for the targets it passed
on, and a `<triple>.txt` entry for each target it still fails on. Other
environments and OSes (musl, FreeBSD, Android, macOS, Windows) are tracked in
`slate-5vj0.8`.

## Shared vendored builds

Every translated project outside the batch suites uses one copy of the vendored
crates and one build of them per target:

| Path under `target/fixture-cache/` | Holds |
| --- | --- |
| `vendored/<hash>` | The crates as slate writes them; projects symlink to it |
| `shared/<triple or host>-<hash>` | The cargo build dir those projects compile into |

`<hash>` covers `crates/slate/vendor`. `fresh_crate_dir`, `link_vendored` and
`share_vendored_builds` in `crates/slate/tests/support/mod.rs` set this up:

- Create a project directory with `fresh_crate_dir`. Writing the 600 vendored
  files per project made parallel translation several times slower on btrfs.
- Build it with one of the `build_project_*` helpers, which also cache cargo's
  output by input contents.
- Every generated package, including the shim crate, gets a per-project
  `--cfg=slate_project_<hash>`. Cargo identifies a package inside a workspace by
  name and relative path, so without it two projects named `caller` share one
  artifact and the second silently runs the first one's code.
- Vendored files and directories have a fixed mtime, because cargo rebuilds a
  path dependency that is newer than the last build.
- Builds of one project with different features need different target dirs, or
  each one invalidates the other's cached output.
- Do not use `-Zfine-grain-locking`: parallel builds hung with it on
  1.101.0-nightly (2026-10-23).

Batch crates keep their own build dir: cargo locks a build dir for the whole
build, so sharing one would run the batch suites one after another.

A passing FileCheck run is remembered in `filecheck-ok` next to its inputs,
keyed by the checks, the generated Rust and the FileCheck version.

## Supported/unsupported ratchet

Each suite has a supported and an unsupported bucket. Supported fixtures must
pass; unsupported fixtures must still fail. When an unsupported fixture starts
passing, `*_unsupported_tests_still_fail` fails and prints the `git mv` that
promotes it.

| Suite       | Supported                    | Unsupported                              | Selector                    |
| ----------- | ---------------------------- | ---------------------------------------- | --------------------------- |
| fixtures    | `tests/fixtures`             | `tests/fixtures.unsupported`             | `SLATE_DIFF_FIXTURE`        |
| gcc-torture | `tests/fixtures.gcc-torture` | `tests/fixtures.gcc-torture.unsupported` | `SLATE_GCC_TORTURE_FIXTURE` |
| gcc-dg      | `tests/fixtures.gcc-dg`      | `tests/fixtures.gcc-dg.unsupported`      | `SLATE_GCC_DG_FIXTURE`      |
| c-testsuite | `tests/fixtures.c-testsuite` | `tests/fixtures.c-testsuite.unsupported` | `SLATE_C_TESTSUITE_FIXTURE` |

Paths are relative to `crates/slate`. `tests/fixtures/<arch>/` and
`tests/fixtures.unsupported/<arch>/` run only for that architecture's targets.
`*.ignored` buckets (`tests/fixtures.ignored`, `tests/fixtures.gcc-dg.ignored`,
...) hold only features Slate will never support, each with a `SLATE:` comment
saying why; no test reads them. Selectors take a fixture stem.

## Triage

Every suite has an ignored `*_unsupported_triage_report` test. Each prints one
`PASS`/`FAIL` line per unsupported fixture, with the first barrier classified as
`parse/sema`, `unsupported lowering` (with the construct, for example
`function main: unprototyped definition`), `rustc`, or `runtime mismatch`. Run
all of them at once, or one fixture with a selector:

```bash
cargo nextest r --release --profile slate --ignore-default-filter \
  -E 'package(slate-c2rust) & test(/_unsupported_triage_report$/)' --run-ignored ignored-only --no-capture
SLATE_DIFF_FIXTURE=<stem> cargo nextest r --release -p slate-c2rust --test differential \
  -E 'test(fixtures_unsupported_triage_report)' --run-ignored ignored-only --no-capture
```

With `--profile targets`, the `tests/fixtures.unsupported` report covers
every target. Coverage beads carry the `coverage` label.

`slate lowering-barriers [compiler args] <file.c>` lists every function defined
in one translation unit with `ok` or its first lowering barrier, plus `<module>`
lines for top-level barriers (unsupported globals, top-level asm). It never
emits Rust and exits non-zero when any barrier exists. Strict translation
(`translate`) still fails on the first barrier. Record and enum definitions only
block the functions that use them; sema already resolves typedefs, so the
module's type list is not a gate.

## Workflow

1. Put the fixture in the unsupported bucket and confirm the triage report shows
   the expected barrier.
2. Implement the lowering until the report prints `PASS <stem>`.
3. `git mv` the fixture into the supported bucket.
4. Run the `slate` and `targets` profiles once and promote anything else the
   change fixed.

A fixture's result must not depend on scheduling. Prove sanitizer wiring with a
deterministic case, such as an ASan heap overflow, not a TSan race.

## IR mutation testing

```bash
SLATE_DIFF_FIXTURE=peel_casts SLATE_MUTATE_RULES=string,statement \
  cargo nextest run --release --profile mutation --no-capture
```

- Select a fixture stem with `SLATE_DIFF_FIXTURE`, pass a UTF-8 single-file
  executable with `SLATE_MUTATE_SOURCE`, or use `SLATE_MUTATE_ALL=1`.
- Set `SLATE_MUTATE_RULES` to a comma-separated list of `integer`, `operator`,
  `condition`, `statement`, `float`, `string`, `array`, `char`, and `pointer`.
  The default enables all strategies. Set `SLATE_MUTATE_SEED` to shuffle
  candidate order reproducibly and `SLATE_MUTATE_LIMIT` to cap variants per
  seed. The default limit is 16.
- Fixture directories select Clang, GCC, or MSVC. Use `SLATE_DIFF_FLAVOR` to
  override the selection and `SLATE_MUTATE_FLAGS` to append shell-quoted flags
  to the fixture's compiler flags for both Slate and the oracle.
- The strategies target observable values in `main` and check the uses of
  affected locals. Array edits stay within initialized bounds. Pointer edits
  introduce null in equality comparisons. String edits replace byte literals
  passed directly to `puts` or `printf` with a static `%s` format. Infinity
  and NaN mutations use Clang or GCC builtins and require non-finite math.
- Generated executables and Cargo build files use temporary directories.
  Failure artifacts retain sources and compiler arguments under
  `target/difftest-mutations/`. The harness skips C variants
  that fail compilation, time out, or exit by signal. Each executable has
  a five-second timeout.

## Per-fixture compiler flags

`dg-options "..."` comments in a fixture add compiler flags to both slate-parser
and the C oracle; `dg-additional-options "..."` adds them to slate-parser only.
A `{ target ... }` clause that does not match the host triple drops the
directive.

- Own fixtures (`tests/fixtures*`) keep every flag, so a fixture can test a flag
  slate does not accept yet (`fixtures.unsupported/flag_*.c`).
- Imported gcc-dg and gcc-torture tests keep only semantic flags (`-std=`,
  `-O0`..`-O3`, and `is_semantic_dg_flag` in `tests/support/mod.rs`), because
  their options are mostly warnings and codegen.
- A flag the clang oracle rejects goes in the `gcc/` or `msvc/` directory of the
  compiler that accepts it (`gcc/flag_unsigned_bitfields.c`,
  `msvc/x86_64/flag_msvc_unsigned_char.c`).

## Comparing stderr

Every differential run compares stdout, stderr and the exit status. The path of
each program is replaced with `<program>` first, for functions such as
`error(3)` that print it. If the two sides cannot match, add
`// SLATE-STDERR-DIFFERS: <reason>`. The fixture then fails once they do match.

## Failing asserts

`generated_differential` runs each program once with no arguments. A
`// SLATE-ASSERT-FAILS: <argument>: <panic message>` line adds a run with that
one argument, in which an assert must fail on both sides:

- C must print `Assertion` to stderr and die from SIGABRT.
- Rust must print `panicked at` and the panic message to stderr, then die from
  SIGABRT or exit 101. Another panic, such as a bounds check, fails the fixture
  because its message differs.
- Under wine, any nonzero exit code counts as an abort, because there is no
  signal to check. A failed `cl.exe` assert exited with 9.
- Stdout must match, so print and flush a line before the assert. The rest of
  stderr is not compared.

Runs are skipped where the oracle does not run (build-only targets, and MSVC
without wine). See `assert_fires.c` and `msvc/assert_fires.c`.

`// SLATE-DEBUG-ASSERT-FAILS: <argument>: <panic message>` does the same for an
`NDEBUG` assert, which must become a `debug_assert!` that fires. `NDEBUG` must
come from `dg-options` (`-DNDEBUG`, or `/DNDEBUG` for MSVC), not a `#define`,
and must only affect asserts:

1. With debug assertions off, each argument must exit 0 in C built with
   `NDEBUG`, and Rust must match it.
2. The same Rust is built again with `debug-assertions = true` and
   `-Zub-checks=no`, and compared with C built without `NDEBUG`. The run without
   arguments must match, and each argument must fail an assert on both sides
   under the rules above.

See `debug_assert_fires.c` and `msvc/debug_assert_fires.c`.

## FileCheck

Every `tests/fixtures/` fixture (including the arch directories) pins the Rust
that the rewrite pipeline emits in a trailing
`// SLATE-FILECHECK-BEGIN <triple>...` ... `// SLATE-FILECHECK-END` block. The
header lists the targets the block covers. Runtime parity is still the
correctness gate. A check runs only after the fixture's runtime comparison
passes. A mismatch, or a fixture with no block, fails `generated_differential`.
A run for a target the header does not list checks runtime parity only.

`update_filecheck.py --target T` narrows a block to `T`. To regenerate a block
that covers several targets, omit `--target` or repeat it for each one.

`tests/fixtures.release/` blocks are optional. A unit's `.c` file that has one
is checked by `release_build_differential` against that unit's generated file
(`src/main.rs` for the unit that defines `main` and for single-file projects,
otherwise `src/<stem>.rs`). The shared `src/__slate_types.rs` of an executable
project has no block; the release build checks it.

`tests/fixtures.dylink/<name>/host/*.c` blocks are optional too. `dylink` checks
one after the leg's runtime comparison passes, for that leg's triple
(`x86_64-unknown-linux-gnu`, `aarch64-unknown-linux-gnu`,
`x86_64-pc-windows-msvc`). `update_filecheck.py` covers all three by default.

A fixture's optional `dylink.json` sets `platforms` (leg names or target
triples, replacing the default three), `args` (passed to the native lib, native
host, and `translate`), `compiler` (argv[0] of the translated host's compile
command, default `clang`, which picks slate's flavor) and `translate_args`
(passed only to `translate`). The last two test gcc-only flags such as
`-mabi=ms`. The native side uses clang and spells the convention with attributes
under `__clang__`
(`abi_mabi_ms`). `linux-i686` (`i686-unknown-linux-gnu`, native `-m32`) is opt-in:
it runs only fixtures that list it, which is how 32-bit ABI flags such as
`-mrtd` are tested across a native/translated boundary. Native builds go
through `compile_c_cached` and the crate through `fresh_tree`, so an unchanged
fixture rebuilds nothing.

Put known translation, build, or runtime failures in
`tests/fixtures.dylink.unsupported/<name>/`, using the same `host/`,
`lib/`, and optional `dylink.json` layout. Each dylink leg requires a working
native oracle. When the translated host matches its output and exit status,
the test prints the `git mv` command to promote the fixture to
`tests/fixtures.dylink/`.

`tests/fixtures.bidirectional/<name>/` fixtures (`tests/bidirectional.rs`) test
the static-link ABI boundary in both directions, which dylink cannot: dylink
translates only the host. Each fixture has `caller.c` (defining
`int caller_main(void)`, called by the shared `driver.c`), `callee.c` and its
headers. Native caller plus native callee is the oracle and must exit 0 with
output. The legs native caller with translated callee, translated caller with
native callee, and both translated must each match its stdout and exit status.
Each translated side is a `translate-project --crate-type staticlib` crate
linked by the C compiler. Each platform has its own native oracle compiler and
translates with that flavor: `linux`, `linux-aarch64`, `linux-i686` and
`linux-armv7` use clang. `linux-gcc`, `linux-aarch64-gcc`, `linux-i686-gcc` and
`linux-armv7-gcc` use gcc. `windows` and `windows-i686` use cl.exe under wine (`/MD`, linked with
`legacy_stdio_definitions.lib` and the Rust staticlib's native libs). `darwin`
and `darwin-aarch64` use clang with the macOS SDK and run under Darling, only in
the `darwin` profile. An
optional `bidirectional.json` sets `platforms` (by default every platform but
the opt-in `linux-i686`, `linux-i686-gcc`, `linux-armv7`, `linux-armv7-gcc`, `windows-i686`,
`darwin` and `darwin-aarch64`), `args` and
`translate_args`; `args` are passed to the native compiler as written, so a
fixture listing `windows` uses cl.exe spellings. Known failures go in
`tests/fixtures.bidirectional.unsupported/`; the test prints the failing legs
and the `git mv` to promote a fixture once every leg matches. Reduce
`tools/fuzz/abi-cafe.py` findings here when they need a translated callee or
two translated sides; reduce them to dylink when a translated host repro is
enough.

`tests/fixtures.plan/` fixtures pin `translate-project --plan` output instead of
Rust. `plan_filecheck` (`tests/project_plan.rs`) treats each `.c` file as a
one-unit project, using `<stem>.json` as its matrix when present and
`matrix.json` otherwise, and runs it once per matrix target. The checked text is
stdout, stderr and the exit status, then an `exhaustive:` line comparing the
plan with every feature subset. A `// plan-args:` line replaces the arguments,
which is how usage errors are pinned. The test also requires the same output at
`SLATE_JOBS=1`. Nothing is compiled, so these fixtures have no runtime gate.

`tests/fixtures.transforms/<passes>/` fixtures pin the IR after slate-analysis
transforms ([slate-analysis](slate-analysis.md#transform-stage)).
`transform_filecheck` (`tests/transform_filecheck.rs`) runs
`emit-slate-ir --passes=<passes>` (the directory name) for each block target,
default `x86_64-unknown-linux-gnu`, keeps only the function bodies, and checks
them with the generated block: one `CHECK-LABEL` group per function, binding
and type numbers as FileCheck variables. `// SLATE-TRANSFORM-ARGS` adds parser
arguments. Output is cached under `target/difftest-generated/transforms/` by
`translation_key`, so an unchanged fixture and binary rerun nothing.

`tests/fixtures.merge/` fixtures (`project_merge`) check the `--merge` report
and every generated file, run `--check-projection all` on
`x86_64-unknown-linux-gnu`, `aarch64-apple-darwin` and `x86_64-pc-windows-msvc`
only, then build the crate for each valid feature subset and compare it with
clang on the host. Fixtures run on 4 workers, each with its own Cargo target
directory. `// merge-sources:` adds units and `// merge-linux-args:` sets the
first target's arguments. `// merge-second-target: <name> <triple> <flavor>`
replaces the second target, and `// merge-target-args: <name> <args...>` sets
any target's arguments. The check prints the non-default `[profile.*]` sections
of `Cargo.toml` with the package name replaced by `<crate>`. A crate without
`src/main.rs` (a freestanding project, whose `main` is an ordinary symbol) is
built for each feature subset and not run. `// merge-expect-exit:` sets the expected exit code;
a fixture that fails to merge skips the build and comparison.
`merge_filecheck` is not in the `slate` profile; run it with
`cargo nextest r --release --profile merge`.
`zlib_projection_sample` samples configurations of `~/c-corpus/zlib` and skips
when that checkout is not configured.

`tests/fixtures.select/` fixtures (`project_select`) translate `<stem>.json` as
a compile database and check the chosen build target, errors, exit status and
every generated file. `// select-args:` adds arguments. Nothing is compiled.

`tests/fixtures.arch-mode/` fixtures (`arch_mode_filecheck`,
`tests/arch_mode.rs`) pin the Cargo target and rustflags that architecture-mode
and freestanding flags select. Each `.c` file is a case made only of directives;
the sources live in `units/`. `// arch-mode-unit: <file> <flags...>` adds a
compile command (repeat it for multi-unit projects; `--target=x86_64-linux-gnu`
unless the flags name one), `// arch-mode-args:` adds `translate-project`
arguments, and `// arch-mode-dump:` lists the crate files to print (default
`.cargo/config.toml`). The checked text is stdout, stderr, the exit status and
the dumped files. A case that translates is then built with cargo, and
`// arch-mode-link: <cc args>` links the result, with `{archive}` standing for
the built static library. Results are cached by `translation_key` and a
`runtime-ok` marker, so an unchanged case rebuilds nothing.

`tests/fixtures.cli/` fixtures (`cli_filecheck`, `tests/cli.rs`) are
transcripts of `slate` runs: manifest and `slate project` errors, manifest
editing, and header lookup under a changed environment. Each `.c` file holds only
directives, run in order: `// cli-run: <args>` runs slate,
`// cli-dump: <path>` prints a file, `// cli-cwd: <path>` sets the working
directory for later runs, and `// cli-copy: <src> <dst>` copies a file with
placeholders substituted. `// cli-cargo-run: <crate>` builds and runs a
generated crate and `// cli-clang: <args>` builds and runs the C program in the
current directory, each printing stdout and the exit status, so a block that
shows the same output after both pins Rust to clang. `// cli-env: K=V` and `// cli-unset: K` apply to every
run. `{fixtures}`, `{matrix}` (`tests/fixtures.matrix`) and `{work}` (a fresh
scratch directory) are substituted. The checked text is each command as written,
its stdout, stderr and exit status, and each dump. Inputs live in the
subdirectories; a manifest's `compile_commands` path is relative to the project,
not the manifest. The transcript is cached by `translation_key` plus a hash of
the subdirectories and `tests/fixtures.matrix`.

`tests/fixtures.lowered-names/` fixtures pin which items change when a feature
is toggled. `lowered_names_filecheck` (`tests/lowered_names.rs`) translates each
`.c` file with and without each feature and checks the list of added and removed
items, so a name that depends on unrelated code shows up as a changed item.

Generate the block from the workspace root:

```bash
crates/slate/tools/update_filecheck.py crates/slate/tests/fixtures/<name>.c
```

The tool runs the harness, then rewrites the block. By default the block checks
the whole generated file: a `CHECK` on its first line, `CHECK-NEXT` lines for
the rest, and a final `// CHECK-NOT: {{.}}` so appended output fails too.
Generated names (`__v12`, `__slate_slot_3`) become FileCheck variables, so
renumbering does not break checks. With no arguments the tool regenerates every
fixture. `--no-run` reuses the Rust from the last test run. Fixture names, as a
failing run prints them (`<triple>/<name>`), work as arguments too.

`--target <triple>` (repeatable) sets the targets a block covers. Without it the
tool keeps the targets the header lists, or uses `x86_64-unknown-linux-gnu` (an
arch directory's own target for arch fixtures). With several targets, lines
every target emits identically get `CHECK`; lines that differ get that target's
prefix, for example:

```c
// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu aarch64-unknown-linux-gnu
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn is_negative(c: i8) -> i32 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn is_negative(c: u8) -> i32 {
// CHECK-NEXT: }
```

Each run reads only `CHECK` and its own target's lines.

When a whole-file block is a problem for a fixture, narrow it to specific C
functions:

```c
// @check-fn-begin
static int count(int n) { ... }
// @check-fn-end
```

Each marked function then gets a `CHECK-LABEL` on its Rust signature,
`CHECK-NEXT` lines for its body, and a closing `// CHECK: {{^}}}`.

Review the regenerated block: it is the claim that a rewrite fired. When a
change alters output, the `slate` profile reports `FileCheck failed` for each
affected fixture. Regenerate exactly those and read the diff.

Prefixes are `CHECK` and the upper-cased target triple. Supported directives are
`CHECK`, `-LABEL`, `-NEXT`, `-SAME`, `-EMPTY`, `-DAG` and `-NOT`. A label block
must end with `// CHECK: {{^}}}`, and generated Rust must never contain a
directive. Prefer the tool over hand-written checks. The old `@lowering`,
`@rewrite` and `@slate-lowerer` markers are gone.
