# SQLite runtime benchmarks

Run from the workspace root. Requires the SQLite corpus's Clang compilation
database, Clang, the Rust toolchain, zlib, readline, and ncurses. `--profile`
also requires permission to collect `perf` counters.

Capture `before`, apply the optimization, then run `after`:

```bash
python3 tools/benchmark/sqlite.py --label before
python3 tools/benchmark/sqlite.py --label after --compare before
```

Build a historical translator in an isolated worktree, keeping results in this workspace:

```bash
git worktree add --detach target/worktrees/sqlite-1a5e11f 1a5e11ffeea2f459aa1f0d7a13709d2986535676
python3 tools/benchmark/sqlite.py --slate-root target/worktrees/sqlite-1a5e11f \
  --label historical-1a5e11f --testsets cte
```

`--slate-root` defaults to this workspace. Cargo builds and translation run from
that source workspace; `build.json` and `source.patch` identify its revision and
changes. Historical default translation behavior comes from that revision;
use `--raw` only with revisions that support it.

- [CTE progression](../../wiki/concepts/sqlite-runtime-performance.md) explains the measured lowering changes; [saved evidence](results/sqlite-cte-2026-10-02.json) retains samples and counters.

- Corpus defaults to `~/c-corpus/sqlite`; pass another directory as the positional argument.
- Compilation database defaults to `<corpus>/build-clang/compile_commands.json`;
  override with `--compile-commands`.
- Builds matching Clang `-O2` and Rust release libraries and translated shells
  under `target/sqlite-benchmark/<label>/`. Slate is rebuilt before translation.
- Project translation applies control-flow rewrites; `--raw` builds the raw baseline.
  `build.json` records whether `--raw` was requested.
- Retains per-unit defines/includes. Clang uses PIC; translation receives the
  matching `__PIC__`/`__pic__` defines because slate-parser rejects `-fPIC`.
- Runs SQL, error, persistence, CSV, C API, WAL concurrency, and interrupt checks.
- Benchmarks `speedtest1` main, CTE, and JSON: in-memory, size 50, one warmup,
  five alternating native/generated samples; verification hashes must match.
- `--size`, `--runs`, and `--testsets` select workloads. Avoid overlapping
  benchmarks with builds, tests, or other CPU workloads.
- `build.json` records compilers, CPU, source/driver hashes, flags, build timings, VDBE
  state/transfer counts, and optimized VDBE code sizes. `source.patch` records
  uncommitted translator changes.
- Each build retains VDBE disassembly as `clang/vdbe.asm` and `rust/vdbe.asm`.
- `runtime/runtime.json` retains samples, medians, spread, and hashes.
  `--compare` checks configuration parity and writes `comparison.json` and
  `comparison.md`. The table uses one Clang median from the baseline run,
  alongside Rust before/after, optimization speedup, and the remaining Clang gap.
- Report saved results without rebuilding or benchmarking:
  `python3 tools/benchmark/sqlite.py --label after --compare before --compare-only`.
- `--build-only` builds without timing workloads; `--skip-build` reruns existing
  artifacts. `--profile` collects verified CPU profiles and hardware counters.

# Interprocedural pass scaling

`SLATE_INTERPROC_TIMING=1` makes `slate translate` and `translate-project`
print per-phase times to stderr: `ir_pointer` (slate-analysis `summarize` and
`join`) and `interproc` (`pinned` and `link`), plus node and lift counts.

```bash
python3 tools/benchmark/interproc_scaling.py
python3 tools/benchmark/interproc_scaling.py --shapes fanout,scc_ring --sizes 200,400,800,1600,3200
python3 tools/benchmark/interproc_scaling.py --shapes "" --sqlite
```

- Each shape is generated C that grows one axis (call chains, recursive rings,
  fan-in, string and buffer params, local pointer copies, struct fields).
- `exp` is the log-log slope over the four largest sizes: 1 is linear.
- `--sqlite` also times `translate-project` on `~/c-corpus/sqlite`.
- Baseline: [synthetic](results/interproc-scaling-2026-11-20.json),
  [sqlite](results/interproc-sqlite-2026-11-20.txt) (Rust-side passes).
  [After their deletion](results/interproc-scaling-2026-11-21.json): IR-only,
  N=800 wall time unchanged from the IR default; the Rust-side interproc phases
  (2.4-18 ms at N=800) are gone.

# Corpus lift coverage

Runs `translate-project` on corpus projects with `SLATE_INTERPROC_TIMING=1` and
`SLATE_LIFT_REASONS=1` and reports how many pointer params lift, by kind, and why
the rest stay raw.

```bash
python3 tools/benchmark/lift_coverage.py
python3 tools/benchmark/lift_coverage.py lua redis --json target/lua-redis.json \
  --compare tools/benchmark/results/lift-coverage-2026-11-28.json
```

- Default projects: lua, redis, jq, quickjs, curl, nginx. Each needs
  `target/corpus/<p>/clang/compile_commands.json`, which
  `tools/corpus/e2e.py <p> --until native` writes.
- `open` is the e2e.py translation (`--export-dynamic` when the native link
  uses `-rdynamic`); `closed` drops it. Library projects (curl) and projects
  without `-rdynamic` (jq) have only `closed`.
- Lift counts come from the `lift-reason` counter, not from the Rust output.
  `functions`, `no_mangle` and `cross-unit bindings` (the `use
  crate::__slate_unit_*` imports that `bind_calls` adds) are `interproc-count`
  lines from the link step.
- `--compare` adds count deltas against an earlier report; `--report-only`
  prints `--json` without translating.
- [Baseline](results/lift-coverage-2026-11-28.json).
