# SQLite differential fuzzing

Run from the workspace root. Requires the SQLite corpus at `~/c-corpus/sqlite`
with its Clang compilation database, Clang with libFuzzer, and the Rust toolchain.

```bash
python3 tools/fuzz/sqlite.py libraries   # native + translated libsqlite3 with extensions
python3 tools/fuzz/sqlite.py build       # instrumented native SQLite + harness
python3 tools/fuzz/sqlite.py seeds       # seeds from test/fuzzdata*.db
python3 tools/fuzz/sqlite.py fuzz --seconds 600
python3 tools/fuzz/sqlite.py fuzz target/sqlite-fuzz/divergences/<file>   # replay one input
```

- `libraries` builds `target/sqlite-benchmark/fuzz/` through
  `tools/benchmark/sqlite.py --build-only`, adding FTS3/4/5, RTREE, geopoly,
  dbstat, dbpage, bytecode/stmt vtabs, carray, STAT4, and ordered-set aggregates.
- The fuzzer links native SQLite, compiled with `-fsanitize=fuzzer-no-link`, and
  `dlopen`s the translated `rust/libsqlite3.so` with `RTLD_LOCAL|RTLD_DEEPBIND`.
  Coverage feedback comes from the native side only.
- An input is SQL, or a dbsqlfuzz input: a hex database image, a `\n--\n`
  divider, then SQL. Images load with `sqlite3_deserialize`; header bytes 72..79
  toggle db_config settings and optimizations, as in `test/fuzzcheck.c`.
- Both libraries run each input on an in-memory database. The harness compares
  a trace of open, prepare, step, finalize, and close codes, error messages, change
  counts, and typed column values (doubles as `%a`, text and blobs as hex).
- Determinism: a fixed PRNG seed per input, a VFS with a fixed clock and
  randomness that refuses named files, a step-count progress limit, heap limits
  reset per input, zero-filled allocations, and an authorizer that denies global
  pragmas and `compile_options` (slate-parser reports its own clang version).
- `fuzz` runs `-jobs`/`-workers` with one per CPU, writing `fuzz-N.log` under
  `target/sqlite-fuzz/`. Divergent inputs go to `target/sqlite-fuzz/divergences/`
  and fuzzing continues. Without `SLATE_SQLITE_DIVERGENCES` set, a divergence aborts.

## Known noise

- Corrupt database images occasionally diverge even native against native
  (point `SLATE_SQLITE_TRANSLATED` at `target/sqlite-benchmark/fuzz/clang/libsqlite3.so`).
  About one in 46k seeds per replay, never the same input twice, and none
  reproduce when replayed alone: SQLite's results there depend on state left by
  earlier inputs, likely uninitialized stack reads. Replay a divergence on its
  own before treating it as a translation bug.
- Unnamed temp files use the shared temp directory, and both libraries draw the
  same names from the fixed PRNG seed, so parallel jobs can collide on them.

# ABI Cafe differential

`abi-cafe.py` checks C-to-C, C-to-slate, slate-to-C and slate-to-slate calls on
one target. `--tests custom` runs `abi-cafe-tests/*.kdl`; `--tests pressure`
runs `abi-cafe-shapes/*.shape` (one C type plus `dg-slate-fields`);
`--tests probes` runs standalone C probes in `abi-cafe-probes/*.c` using
`#ifdef ABI_CALLER` / `ABI_CALLEE` / `ABI_LAYOUT` and `ABI_CONV`.

```bash
python3 tools/fuzz/abi-cafe.py --tests custom
python3 tools/fuzz/abi-cafe.py --tests CallConv --target i686-unknown-linux-gnu
python3 tools/fuzz/abi-cafe.py --tests pressure --shapes packed2,hva
python3 tools/fuzz/abi-cafe.py --tests probes
```

`--target x86_64-apple-darwin` and `--target aarch64-apple-darwin` run under
Darling with the registered macOS SDK (see `docs/src/setup.md`). The driver
picks the compiler, SDK, linker and runner, so no `--cc` or `--runner` is
needed. `f128` fails its native compile there because Apple Clang targets have
no `_Float128`.

```bash
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 40 --count 200 --target aarch64-apple-darwin
```

## Directives

Both file kinds take dejagnu-style comments. A selector is `{ target <globs> }`,
matched against the Rust target triple.

| Directive | Effect |
| --- | --- |
| `dg-do run [selector]` | Run only on matching targets. |
| `dg-skip-if "why" { <globs> }` | Report `skipped` on matching targets. |
| `dg-options` / `dg-additional-options "flags" [selector]` | Add flags to every run, both native and slate. |
| `dg-slate-flag-sets { "" "-fflag" ... } [selector]` | One run per set. |
| `dg-slate-conventions { c stdcall regparm(3) } [selector]` | One run per convention, added as `__attribute__((...))` to every test function. |
| `dg-slate-attr Name "attrs" [selector]` | Add `__attribute__((attrs))` to a named struct, union, enum or function on both sides. Use `T` for a shape's record or enum. |
| `dg-slate-reject "why" [selector]` | Slate must reject: a passing slate leg reports `accepted`. |
| `dg-slate-fields "a b[0] __real__($.c)"` | Shape files only: fields to check. |
| `dg-slate-compiler clang [gcc]` | Run only with the named native compiler flavor. |

Each run lands in `target/abi-cafe/<target>-<hash>/<test>[__<convention>__<n>]/`.
Translated staticlibs are about 20 MB each because they bundle Rust std. Each case
is its own cargo package, so its outputs are removed from the shared `build-N`
dirs once linked, and a passing case drops its `lib*.a` after its result is
cached. Failing cases keep them for relinking. A changed case rebuilds its
crates from scratch.
abi-cafe's C backend skips every convention but `c` on Linux, so the driver
adds the convention attribute itself.

For example, `// { dg-slate-attr AttrPair "packed, aligned(2)" }` changes
the generated C after ABI Cafe runs. See `abi-cafe-tests/AttrLayout.kdl`.

Before calls, the driver compares `layout-native.trace` and `layout-slate.trace`
for generated records and enums. Each trace includes size, alignment, array
stride, placement after a char and field offsets. Pressure shapes use the
bytes changed by each field store so bit-fields and vector elements work too,
and whether the field reads back negative after storing `-1` (signedness).
A layout mismatch, rejection or build/run failure stops that variant before
calls. Cases without a probed type go straight to calls.

## Shallow fuzzing

`--tests fuzz` generates `--count` seeded cases. Each case has one struct or
union with at most 3 fields and one level of nesting, at most one type
attribute, one flag set and one convention, and one call taking at most 4
arguments that also returns the type. Every pool in `abi-cafe.py` (`SCALARS`,
`ATTRS`, `FLAGS`, `CONVENTIONS`, `BITFIELDS`, `ZERO_WIDTH`) lists the targets
each entry is valid on, then the native compilers that accept it (`clang`,
`gcc` or both). The native compiler is gcc when `--cc` names gcc, otherwise
clang. A bit-field field is 1 to 3 bit-fields of plain, `signed` or `unsigned`
integer bases, sometimes with an unnamed `: 0`. Widths are at least 7, so the
probe values fit a signed field. A field can also be an empty struct
(`struct {} a`) or a zero-length array (`int a[0]`), and a struct with a named
field sometimes ends in a flexible array member. These have no value to probe,
so layout.c records their offsets only. A record with a flexible array member
cannot be passed by value, so its case writes no caller.c or callee.c and runs
only the layout legs. Initializers are designated (`{.a = 21, .b[0] = 22}`),
so empty members take no value. Scalars include `__WCHAR_TYPE__` (16 bits
under `-fshort-wchar`, which is in `FLAGS`), `_Bool` and `void *`. A `_Bool`
stores and compares `!!21`, and a pointer stores and compares
`(void *)(__UINTPTR_TYPE__)21`. layout.c records a pointer's offset instead of
its byte mask.

```bash
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 9 --count 200 --cc gcc
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 9 --count 200 --cc 'gcc -m32' --target i686-unknown-linux-gnu
```

```bash
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 2 --count 80
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 2 --case 69   # one case
python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 2 --file-beads
```

A case with a flag or a convention other than `c` first links the native caller
with a native callee built without the flag and the convention, and builds
layout.c without the flag. It reports `sensitivity: insensitive` and stops if
both traces match the native ones. Register-preservation conventions such as
`preserve_most` or `aarch64_sve_pcs` look insensitive, since the trace only
sees values.

Conventions in `MUST_REJECT` (`preserve_none`, `regcall`, `swiftcall` on every
slate leg; `preserve_most` and `preserve_all` only where slate defines the
callee, since calling them as C is sound) always run the slate legs. A passing
slate leg there reports `accepted` and is triaged as a finding.

Every run then triages failing slate legs (the epic's rules, using slate's
`⚠` lines saved in `<side>.slate.log`): a mismatch with no diagnostic is P1 for
default flags and convention on x86_64/aarch64, P2 otherwise. A mismatch
despite a warning is P3. A translate, build or run failure, or an `accepted`
leg, is P2 (`accepted` groups ignore the shape class). Rejections are not
filed. A convention bug usually fails most of its cases with a different
shape each, so file one bead by hand instead of `--file-beads`. Failures are grouped by target, native compiler, flag,
convention, first failing leg, layout or call, and shape class. gcc and clang
lay out some records differently (slate follows the native compiler's flavor),
so the same shape found with each is filed as two beads. The groups are printed and written to
`triage.json`. `--file-beads` files each new group under its target's ABI Cafe bead
(`TARGET_BEADS`, falling back to `slate-yar4.100.29`)
with its repro command. It skips groups that already have a bead whose
description has the same `abi-cafe-key:`.

## Reducing a fuzz bead

1. Reproduce with the command in the bead. `--keep` keeps every reduction
   trial directory, not just the final one.

   ```bash
   python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 2 --case 69 --target x86_64-unknown-linux-gnu
   ```

2. Read the result row. A failing `layout-slate` means slate lays the type out
   differently, so diff `layout-native.trace` against `layout-slate.trace`.
   Otherwise the call ABI is wrong. The first failing leg names the direction:
   `native-slate` is a C caller with a slate callee, `slate-native` the
   reverse. If only `slate-slate` passes, the two sides agree with each other
   but not with C.

3. Shrink it. Add `--reduce`:

   ```bash
   python3 tools/fuzz/abi-cafe.py --tests fuzz --seed 2 --case 69 --reduce
   ```

   This is one bounded greedy pass over the case's `spec.json`. Each step
   runs once, in this order: drop the flags, set the convention to `c`, drop
   the scalar arguments, drop each field, simplify each field within its
   class (array to scalar, `long long`/`short` to `int`, `double` to `float`,
   one nested member; for bit-fields, drop the zero-width field, keep one
   bit-field, make the bases `unsigned`), drop the attribute. A step is kept when the first
   failing slate leg and its outcome stay the same. The output names the
   reduced case directory and writes a bidirectional fixture skeleton to its
   `fixture/<name>/`.

4. Diagnose. Compare clang's lowering with slate's:

   ```bash
   clang --target=<triple> <flags> -O0 -S -emit-llvm -o - callee.c
   target/test-cache/release/slate emit-slate-ir -- <flags> callee.c
   target/test-cache/release/slate translate -- <flags> callee.c
   ```

   Look at how `T` is passed: byval, a register coercion such as `i64` or
   `{ double, i64 }`, or `sret`. A wrong IR fact is a parser bug, otherwise it
   is a lowering bug (see the root routing rules).

5. Promote. Copy the skeleton to
   `crates/slate/tests/fixtures.bidirectional.unsupported/` while it fails
   (the ratchet), or to `fixtures.bidirectional/` once fixed. Flags go in
   `bidirectional.json` `args`, the target in `platforms`. Use
   `fixtures.dylink/` when the bug needs a shared-library boundary. Run it
   alone with
   `SLATE_DIFF_FIXTURE=<name> cargo nextest r --release --profile slate --test bidirectional`.

6. Close the bead with an `llog` entry that names the fixture.

If the native legs fail against each other, the bug is in the C compiler. Don't
file a slate bead. Save one standalone `.c` repro in
`~/Projects/rust-improvements/clang-bugs`, ending in a comment with the variants
tried, the LLVM IR evidence, and how slate found it.

Results per leg: `pass`, `mismatch` (values differ), `rejected` (slate printed
an unsupported diagnostic: expected, no bead), `accepted`, `skipped`, or the
failed stage (`compile`, `translate/build`, `link`, `run`).

Whole-TU ABI flags (`-mregparm=N`, `-mrtd`, `-mabi=ms|sysv`) also change
libc's calling convention in every TU built with them. Only `abi-cafe-shim.c`
calls libc. It is built without those flags, and the harness reaches it through
`cdecl, regparm(0)` (i686) or `sysv_abi` (x86_64) declarations in
`abi-cafe-shim.h`; `main` is `sysv_abi` too, since crt calls it. Shape
layouts clear records with `layout_clear`, not `memset`. Generated code calls
only the harness. A large struct copy that LLVM turns into a `memcpy` libcall
would still use the flagged convention. CallConv's `-mregparm=3` variants fail
`native-slate` and `slate-native` until slate-3amj.36.3, because rustc's
`-Zregparm` does not pass the sret pointer in `%eax`.
