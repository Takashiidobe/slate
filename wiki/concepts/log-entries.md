# Log entries

<!-- toc -->
- [Title](#title)
- [Metadata](#metadata)
- [Body](#body)
- [Log or concept page](#log-or-concept-page)
<!-- /toc -->

How to write a `wiki/log/` entry. Write the body to a scratch file, then run:

```bash
llog new "<title>" @<file> -k bead -v <id> -k kind -v <kind> -k area -v <path>
```

Search returns only file paths, so the title, metadata, and first lines decide
whether a reader opens the entry. Write for someone who will not reread the code
or run `bd show`.

## Title

`<bead-id> <component>: <symptom or capability>`, in the words a later search
would use. Name the Rust item, flag, or construct involved:

```
slate-j3by.21 msvc merge: comdat inline defined in two units kept a body in each
```

## Metadata

- `bead` (required): the bead ID.
- `kind` (required): `bug`, `feature`, `rewrite`, `parser`, or `bookkeeping`.
- `area` (required): the path touched, such as `crates/slate/src/backend/link`.
  Repeat the pair for several paths.
- Optional keys that help a search, such as `flavor` (`msvc`) or `target`
  (`aarch64`).

## Body

Start with `Outcome: <what is true now that was not before>`. Keep the entry to
about 40 lines, not counting code. Use the sections for its kind and skip any
that do not apply:

- **bug**: Symptom, Reproducer (minimal C), Cause (verified, with the Rust
  item), Fix, Regression test (fixture path).
- **feature**: Gap and why it mattered, Before, After, Implementation, Fixture.
- **rewrite**: Before and After (generated Rust), Rule (what fires it and what
  blocks it), Fixture. Add the measured result for an optimization.
- **parser**: the wrong diagnostic or IR fact, Before and After (error or
  printed IR), Fix, Fixture.
- **bookkeeping**: a few lines, no sections.

Use the same short C program for Before and After. End with `Limits:` if the fix
leaves a known gap, and `See:` for related beads or logs.

## Log or concept page

Put durable rules, decisions, invariants, and code pointers in `wiki/concepts/`,
as bullets or tables. Link to another page instead of repeating it. Put reports,
snapshots, and one-off fixes in a log entry or a bead.

If you had to probe for a fact the wiki lacks, such as oracle behavior or a flag
default, add it to the concept page in the same change.
