---
name: unattended
description:
  Long unattended development run. Works through every open bead under the given
  targets, makes the design decisions itself, and commits each fix. Only run
  when the user types it, normally as `/loop /unattended <bead-id>...`. For
  small `auto`-labeled beads use tools/auto/driver.py instead.
---

# unattended

The arguments are the targets: bead or epic IDs, plus any extra instructions,
which override this file. With no target, print the usage below and stop.

The user starts a run like this:

```
caffeinate 12h    # in another terminal
claude --permission-mode bypassPermissions --disallowedTools AskUserQuestion
/loop /unattended slate-yar4.100.20 slate-yar4.100.11
```

Work through the open beads under the targets, highest priority first, until
none are left. The user is away: never ask anything or wait for approval. This
overrides "if uncertain, ask", "stop and ask", and the `auto-bead` gates.

Work on `main` unless the arguments name another branch. "The branch" below
means that one.

## Starting or resuming

Do this at the start, on every loop wakeup, and after compaction. All progress
is in `bd` and git, not in the conversation.

1. Read `bd show` and `bd comments` for each target, then `git status` and
   `git log`.
2. If the first target's latest `[unattended]` comment is not a `started` one,
   this is a new run. Add `[unattended] started at <short sha> on <branch>`.
3. Finish a bead you left in progress before claiming another.

## Decisions

- You own design decisions. The flavor's native compiler is the spec.
- If several implementations match it, pick the one that fixes the root cause
  most generally, even if it needs a refactor, an IR change, or a
  `wiki/concepts/` update.
- Record the choice and the rejected alternatives in a bead comment that starts
  with `[decision]`.
- Size or difficulty is not a reason to defer. Split large work into child beads
  and do them now.

## Per bead

1. Check disk space (see [Disk space](#disk-space)).
2. Claim it with `bd update <id> --claim`.
3. Reproduce it and write a fixture that fails. If it no longer reproduces,
   close it with the evidence and move on.
4. Fix it, then follow **Session Completion** in the root `AGENTS.md`: required
   profiles, `llog`, close, one commit on the branch.
5. Start the next bead without stopping to summarize.

Never weaken a fixture or add an expected failure to get green. If the output of
other fixtures changes, check it against the native compiler: regenerate it if
it is right, fix the code if it is not.

Never push, and never rewrite commits on the branch.

File other bugs you find as beads. Fix them in this run if they fall under a
target.

## Disk space

Run `df -h . /tmp` before each bead and before a full profile or sweep. If the
workspace has less than 30G free, or a command fails with `No space left on
device`:

1. Run `python3 tools/prune_target.py --delete`. It keeps units newer than two
   days.
2. If that is not enough, run it again with `--days 0`, which keeps only the
   newest unit of each kind. Add `--abi-cafe` only with the default `--days`,
   and only if no open bead cites an old run in `target/abi-cafe`.
3. If `/tmp` is the full one, delete scratch files this run created.

Then rerun the command that failed. A failure from a full disk is not a test
failure or a failed fix. Never free space by deleting anything else. If there is
still not enough to build, save the work as below, comment on the target, and
end the loop as in [Finishing](#finishing).

## Setting a bead aside

Only after three different fixes have failed, or when an external bug such as
one in rustc blocks it:

1. Commit the work to a `<id>-wip` branch and return to the branch with a clean
   tree.
2. Comment what you tried and why each attempt failed, starting with
   `[set aside]`.
3. Run `bd update <id> --status open --assignee ""`, and do not pick it up again
   in this run.

## Finishing

When a target's beads are done, verify any unreduced results in its notes and
rerun its sweep if it has one, such as abi-cafe. File and fix what that finds.
Close the target when the sweep is clean and nothing under it is set aside.

End the loop only when every target is closed or everything left is set aside.
Comment `[unattended] ended` on the first target, then list the commits since the
`[unattended] started` sha, the `[decision]` comments, the set-aside beads with
their branches, and any profiles that did not run.
