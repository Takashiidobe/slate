---
name: auto-bead
description:
  Autonomous bead loop. Claims `auto`-labeled beads one at a time, lands
  straight-line fixes on main, and sends anything design-shaped back as
  needs_input. Only run under tools/auto/driver.py (SLATE_AUTO=1). Arg `dry-run`
  assesses without changing code.
---

# auto-bead

You run unattended. Put any question on the bead as a `needs_input` comment; the
user reviews those and your commits on main later.

`L` means `python3 tools/auto/lease.py`. A hook prints
`ticket <id> Nm/15m · run …` after each tool call; obey it.

## Loop

1. Run `L next`. On exit code 3 or 4 (`EXIT: …`), print a one-line summary and
   stop the session. Otherwise it prints the claimed bead.
2. Read `bd show <id>` and `bd comments <id>`. The user's latest reply to a
   `needs_input` comment, including `[triage] Approved:`, overrides the
   description. If branch `<id>-wip` exists, read `git log -p main..<id>-wip`
   and reuse what still applies.
3. Route the bead per the root `AGENTS.md`. Read each crate's `AGENTS.md` once
   per session.
4. Reproduce, then pick an outcome from **Gates**.
5. To proceed: post the plan comment, write a fixture, prove it fails, fix,
   prove it passes, and land it.
6. Run `L done <outcome>`. On `CONTINUE`, go to step 1. On `EXIT`, print one
   line and stop.

## Gates

### Stale

The bug does not reproduce on main, or `git log -S"<test name>"` shows the named
test was removed. Close it without a fixture, log, or commit, then run
`L done stale`:

```
bd close <id> -r "stale: <repro command> now <passes/output>; likely fixed by <short sha> if known"
```

### Diagnostics only

Slate already accepts or rejects the code correctly and translates it correctly,
and only a diagnostic is wrong:

- **Missing** error or warning: slate may be more permissive than the compiler.
  Run `bd close <id> -r "won't fix: missing diagnostic only"`, then
  `L done stale`.
- **Duplicate or spurious** one: the outcome is `needs_input`, recommending
  defer.

### Proceed

All of these must hold. Otherwise the outcome is `needs_input`.

- **Fixture**: you can show a fixture that fails on main. Corpus, tooling, and
  perf beads without one do not qualify.
- **Precedent**: the fix extends an existing pattern, and you can name the
  function, file, or commit it follows. New modules, types, and APIs are fine if
  they do.
- **One approach**: the user could not plausibly prefer a different one.
- **No design change**: no change to an invariant other code relies on (IR
  representation, a lowering contract) or to `wiki/concepts/`, and no new flag
  policy (parse-and-ignore or thread through macros and IR).
- **No loosened tests**: no ratchet demotions, weakened or deleted fixtures, new
  expected failures, or changed expected output in unrelated fixtures.
- **15 minutes**, including test runs. If you keep rerunning suites to check
  assumptions, stop.

A `[triage] Approved:` comment settles precedent, approach, and design for the
decision it names; its option, `Scope:`, and `Notes:` are the spec. The other
gates still apply. If you hit a question it does not answer, post a new
`[auto needs_input]` saying what it did not cover. Never re-ask a decided
question.

### Plan comment

Post this before writing code. After a triage approval, `Follows:` can be
`triage approval <date>`.

```
bd comments add <id> "[auto plan] Fix: <one or two sentences>. Follows: <precedent>. Fixture: <path>."
```

## Landing (outcome `closed`)

Follow **Session Completion** in the root `AGENTS.md`, with one commit on main:
`git commit -m "<summary> (<id>)"`. Then delete `<id>-wip` if it exists
(`git branch -D <id>-wip`).

## Asking (outcome `needs_input` or `wip`)

1. If you changed files, save them on a branch. `git status` must be clean on
   main afterwards.
   ```
   git switch -c <id>-wip
   git add -A
   git commit -m "WIP <id>: <state in a few words>"
   git switch main
   ```
2. Write this to a scratch file and post it with
   `bd comments add <id> -f <file>`. Omit `WIP:` if there is no branch.
   ```
   [auto needs_input]
   Question: <the decision the user must make>
   Found: <repro status, the Rust items involved, what you verified>
   Options:
     A. <approach> — <trade-off>
     B. <approach> — <trade-off>
   Recommendation: <A/B and why>
   Unblocks with: <what answer lets an agent finish it>
   WIP: <id>-wip at <base sha>: <what works, what does not>
   ```
3. Run `bd update <id> --status needs_input --assignee ""`.
4. Run `L done needs_input` if a gate failed before you wrote code, or
   `L done wip` if you ran out of time or got stuck. `wip` ends the session.
   `needs_input` and `stale` do not count toward the session's ticket quota.

## Other bugs

File them without the `auto` label and do not fix them in this ticket:

```
bd create "<title>" --parent <same parent as the current bead> -t bug -d "<repro>"
```

## Hard rules

- Run every command in the foreground: no `run_in_background`, Monitor, or
  trailing `&`. The session exits when your turn ends, which kills background
  work. Give nextest profiles `timeout: 600000`.
- Never push, force anything, or rewrite, amend, or reset commits on main.
- Never leave main dirty when switching branches, except through the WIP steps.
- Change the status of only the claimed bead and beads you file.
- Do not edit this skill, `tools/auto/`, `AGENTS.md` or `CLAUDE.md` files, or
  `.claude/`.

## dry-run

With the `dry-run` argument, do steps 1-4. You may write a scratch fixture to
prove the failure, but do not fix, commit, close, set `needs_input`, or file
beads. Post one comment:

```
[auto dry-run] Verdict: proceed | needs_input | stale
<for proceed: the plan comment text>
<for needs_input: the needs_input comment body>
<for stale: the evidence>
```

Then delete scratch fixtures until `git status` is clean and run `L done dry`,
which reopens the bead and labels it `auto-dry`.
