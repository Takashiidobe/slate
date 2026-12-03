# Porting a backend pass

<!-- toc -->
- [Choose and implement](#choose-and-implement)
- [Verify](#verify)
- [Measure](#measure)
<!-- /toc -->

## Choose and implement

- The per-function rule registry is gone (`slate-8ge7.24.37`); port new
  rewrites as slate-analysis facts read by lowering. Track work with `bd`.
- Read the nearest sibling fact in `crates/slate-analysis` before adapting an
  algorithm, and keep its conservative preconditions.
- [Rewrite engine](rewrite-engine-v2.md) defines the current boundary; the
  [historical index](../historical/index.md) preserves earlier implementations
  and rationale.

## Verify

- Start changed behavior with a failing C differential fixture.
- Exercise `translate` for backend work. The Slate profile runs every fixture
  through `translate`, so rewrites are always on.
- Run `cargo clippy -p slate-c2rust --allow-dirty --fix`, `cargo fmt` and
  `cargo nextest r --release --profile slate` from the workspace root.
- Judge semantic correctness by executed C/Rust parity. To check that a rewrite
  fires, regenerate the fixture's checks with
  `crates/slate/tools/update_filecheck.py` and read the diff
  ([FileCheck](differential-fixtures.md#filecheck)).

## Measure

- Compare binaries with and without the rule on the same input and flags.
- Use isolated worktrees when both implementations need to remain available.
- Project benchmarks must use a supported executable, unique module stems and
  one configuration per translation unit.
- Historical timings and pass cost tables are context, not a baseline for the
  current frontend.
