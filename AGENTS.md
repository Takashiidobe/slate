# Instructions for AI Agents

Slate translates C to Rust. Run every command from the workspace root.

Builds go to `target/test-cache/`, not `target/release/`: the binaries are
`target/test-cache/release/slate` and `target/test-cache/release/slate-parser`.

## Routing work

Reproduce first, then route by where the error comes from, not by the bead's ID
or title:

- **Parser**: preprocessing, lexing, parsing, sema, wrong or missing IR, or a
  parser diagnostic. Read `crates/slate-parser/AGENTS.md`. This applies even if
  the failing test is in `crates/slate`.
- **Backend**: lowering IR to Rust, output, the CLI, differential suites. Read
  `crates/slate/AGENTS.md`.

| Crate                        | What it is                                         | Read                                     |
| ---------------------------- | -------------------------------------------------- | ---------------------------------------- |
| `crates/slate`               | Lowers IR to Rust; the package is `slate-c2rust`   | `crates/slate/AGENTS.md`                 |
| `crates/slate-parser`        | C preprocessor, parser, and sema; produces the IR  | `crates/slate-parser/AGENTS.md`          |
| `crates/slate-ir`            | The typed IR, C type table, and target description | `wiki/concepts/ir-spec.md`               |
| `crates/slate-analysis`      | Whole-program IR analyses; facts lowering reads    | `wiki/concepts/slate-analysis.md`        |
| `crates/slate-cargo-toml`    | Typed `Cargo.toml` and cargo config models         |                                          |
| `crates/slate-fuzz`          | Differential fuzzing                               | `crates/slate-fuzz/README.md`            |
| `crates/slate-mutate`        | IR mutations for differential tests                | `wiki/concepts/differential-fixtures.md` |
| `crates/slate-lints`         | The `slate::` dylint lints                         | `crates/slate-lints/README.md`           |
| `crates/slate-sysroots`      | Installs per-target C headers for slate-parser     | `crates/slate-sysroots/README.md`        |
| `crates/slate-intrinsic-gen` | Generates the frontend intrinsic catalog from LLVM | `crates/slate-intrinsic-gen/README.md`   |
| `crates/slate-stdarch-gen`   | Generates slate-analysis's stdarch tables          | `crates/slate-stdarch-gen/README.md`     |
| `crates/slate-libc-gen`      | Generates the libc tables                          | `crates/slate-libc-gen/README.md`        |

## Testing

Run one fixture while iterating; the crate instructions have the commands.
Before committing a parser, lowering, or rewrite change, run each matching
profile once:

| Change                                  | Profiles                     |
| --------------------------------------- | ---------------------------- |
| `crates/slate-parser`                   | `parser`                     |
| `crates/slate`                          | `slate`                      |
| Lowering or rewrite                     | `slate`, `targets`           |
| The IR                                  | `parser`, `slate`, `targets` |
| `--merge` only, `tests/fixtures.merge/` | `merge` (`slate` skips it)   |

```bash
cargo nextest r --release --profile <profile>
```

`slate` covers only x86_64; `targets` adds i686, aarch64, and armv7. For
flavor-specific work, iterate with `--profile clang`, `gcc`, or `msvc`, which
run both crates' fixtures for that flavor.

- Run one suite at a time. Send its output to a scratch file and search that.
- Don't rerun after fmt, clippy, renames, FileCheck regeneration, or `git mv`
  promotions. Type-only refactors need only `cargo check`.
- Verify a gap found in a corpus project with its fixture, not by rerunning the
  project.
- Say in the hand-off which profiles did not run.

If the disk fills up, run `python3 tools/prune_target.py --delete`.

## Beads

Track all work in `bd`, not in markdown or built-in todo lists. Run `bd prime`
for the command reference.

Write knowledge down where it is used: a `wiki/concepts/` page, a README, or a
skill. Use `bd remember` only for a rule that applies to any task and has no
page of its own.

Give every new bead a parent (`bd create --parent <id>`): one of these epics or
a sub-epic under one.

| Epic         | Area                                                   |
| ------------ | ------------------------------------------------------ |
| `slate-3amj` | Compiler flags that change semantics (all flavors)     |
| `slate-e36k` | Clang flavor compatibility                             |
| `slate-78pa` | GCC flavor compatibility                               |
| `slate-j3by` | MSVC flavor and Windows ABI compatibility              |
| `slate-5exy` | Standard C, preprocessor, and sema                     |
| `slate-yar4` | Rust lowering, ABI, and runtime correctness            |
| `slate-gbgp` | Rewrite correctness and Rust idioms                    |
| `slate-f2zu` | Real-world corpus: translate, build and run C projects |
| `slate-3of2` | gcc-torture and gcc.dg suites                          |
| `slate-xw0x` | Test suites and the differential harness               |
| `slate-5q63` | Tooling, performance, and project translation          |

## Navigating code

Check for earlier work before you start:

- `bd search "<query>"` finds open and closed beads.
- `llog search "<query>"` finds design pages (`wiki/concepts/`) and logs. Filter
  with `-k <key> -v <value>`, for example `-k bead -v slate-j3by.21`. Ignore
  `wiki/historical/`: those pages are superseded.
- `git log -S"<test name>"` shows whether a test named in a bead was removed,
  which makes the bead stale.

Look up Rust symbols with
`python3 tools/scip/scip.py def|hover|refs|callers|outline|search <name>`. Use
the LSP for files changed since the index was built (`scip.py status`), and grep
for string literals and non-Rust files. If the index is far behind, run
`scip.py build-background`.

Quote globs in shell commands. Write scripts in Python, not bash.

## Session Completion

The user's instructions override these steps.

1. File beads for remaining work.
2. If `.rs` files changed, run `cargo clippy -p <package> --allow-dirty --fix`
   for each changed crate, `cargo fmt`, and the profiles from
   [Testing](#testing) that have not run.
3. Close finished beads and update the rest.
4. Log every change with `llog new`; see
   [log-entries](wiki/concepts/log-entries.md). Update a `wiki/concepts/` page
   only when a durable rule or design changes.
5. Commit with a one-line message that ends with the bead ID. Never push unless
   the user asks.
6. Summarize the changes, validation, bead status, and commit.
