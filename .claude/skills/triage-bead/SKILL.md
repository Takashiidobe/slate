---
name: triage-bead
description: Interactive triage of `needs_input` beads the auto loop bounced. Shows the agent's question, options and recommendation, takes the user's decision, and records it so tools/auto/driver.py can finish the ticket. Arg: a bead id, or none to take the next one. Never run under SLATE_AUTO=1.
---

# triage-bead

Present a bounced bead, take the user's decision, and record it. `/auto-bead`
does the fix later: never edit code or fixtures, or commit, here.

If `SLATE_AUTO=1` is set, stop.

## 1. Pick the ticket

Use the id argument if there is one. Otherwise take the oldest bead the user has
not skipped this session:

```
bd list --status needs_input --json -n 500
```

## 2. Present it

Read `bd show <id>` and `bd comments <id>`, and use the latest
`[auto needs_input]` comment. If it follows a `[triage]` comment, the bead
bounced again: say so and show what is new.

Check the claim without running suites:

- Read `git log --stat main..<id>-wip` if the branch exists.
- Confirm that named Rust items still exist with
  `python3 tools/scip/scip.py def <name>`.
- Run the repro command if the question depends on it.

If the translation is already right and only a diagnostic is wrong, suggest:

- **Missing** error or warning: close as won't fix. Slate may be more permissive
  than the compiler.
- **Duplicate or spurious** one: defer until a `-Werror` corpus build or
  diagnostic parity needs it.

Show only this block. Disagree with the recommendation when you have a reason.

```
<id> P<n> <title>
Question: <the agent's question, one or two lines>
Options:  A. …  B. …  (one line each, trade-off included)
Agent recommends: <rec>
My read: <agree / disagree, and why in one line; flag if it is really a
          split, a defer, or a re-measure rather than an option choice>
Suggested action: approve <opt> | split | defer | re-measure | close | skip
```

## 3. Take the decision

Ask one `AskUserQuestion`. The dialog can hide the block, so make the question
stand alone: `<id> <title>: <the agent's question>?`, with header `<id>` cut to
12 characters.

Give 2 to 4 options, your suggested action first with `(Recommended)` in its
label:

- **Approve**: one per agent option, labeled `Approve <letter>: <3-word gist>`.
  The description is the approach and its trade-off in one line. The preview is
  the `Scope:` line you would record plus the files or fixtures it touches. With
  more than three agent options, keep the recommended one and the two strongest,
  and name the rest in the question.
- **Split, Defer, Re-measure, or Close**: fill the remaining slots, most likely
  first.

Do not add an `Other` option; the dialog adds one. Treat text from it, or from
the selection's notes, as the decision and quote it in `Notes:`. If the user
does not answer, do nothing.

Then apply one action. Start every comment with `[triage]`: `bd` posts under the
user's identity, so the prefix is how the worker recognizes a decision.

### Approve

If the approved scope is more than one 15-minute ticket, propose a split
instead.

Write this to a scratch file and post it with `bd comments add <id> -f <file>`.
Omit `Notes:` if there are none.

```
[triage] Approved: <option letter and its one-line approach>
Scope: <what this bead now covers; what is explicitly out>
Notes: <user's amendments, verbatim where they gave wording>
```

Then run `bd update <id> --status open --assignee ""` and
`bd label add <id> auto`.

### Split

1. Propose the children (title, one-line scope, `auto` or not) with an
   `AskUserQuestion`: `Create these children`, with the list as its preview, and
   `Revise the split`.
2. After the user agrees, create each child. Always pass `-p`: the default, P2,
   can jump the queue.
   ```
   bd create "<title>" --parent <id> -t <type> -p <parent's priority> -d "<repro + approved approach>"
   ```
3. Children inherit the parent's labels. Run `bd label remove <child> auto` for
   any that is not straight-line.
4. On the parent, comment `[triage] Split into <ids>`, then run
   `bd label remove <id> auto` and `bd update <id> --status open`.

### Defer

1. Comment `[triage] Deferred: <reason>; revisit when <trigger>`.
2. Run `bd label remove <id> auto` and `bd defer <id>`. Add `--until <date>` if
   the user gives one.

### Re-measure

Use this when the bead needs a sweep rerun, not a fix.

1. Comment `[triage] Needs a re-measure before work: <what to run>`.
2. Run `bd label remove <id> auto`, `bd label add <id> sweep`, and
   `bd update <id> --status open`.

### Close

Run `bd close <id> -r "[triage] Won't fix: <reason>"`.

### Skip

Change nothing.

## 4. Continue

Print one line (`<id> → approved A, back in auto`) and present the next ticket.

When the user stops or the queue is empty, print a table of ids and actions, and
the number of beads ready for the auto loop
(`bd ready --label auto --exclude-type epic --json`). Tell the user that
`python3 tools/auto/driver.py` picks them up; do not start it unless they ask.
