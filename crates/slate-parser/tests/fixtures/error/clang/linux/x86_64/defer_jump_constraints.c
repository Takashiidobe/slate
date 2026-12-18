void f(int c) {
  for (int i = 0; i < 3; i++) {
    _Defer {
      if (c) break;
    }
    _Defer {
      if (c) continue;
    }
    _Defer {
      if (c) return;
    }
    _Defer {
      goto out;
    }
    goto into;
    _Defer {
      into: ;
    }
  }
  switch (c) {
    _Defer {
      case 1: ;
    }
  }
  out: ;
}

// SLATE-FILECHECK-ARGS -fdefer-ts
// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × cannot break out of a defer statement
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:4:14]
// PARSE:  3 │     _Defer {
// PARSE:  4 │       if (c) break;
// PARSE:    ·              ──────
// PARSE:  5 │     }
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × cannot continue loop outside of enclosing defer statement
// PARSE:    ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:7:14]
// PARSE:  6 │     _Defer {
// PARSE:  7 │       if (c) continue;
// PARSE:    ·              ─────────
// PARSE:  8 │     }
// PARSE:    ╰────
// PARSE: Error:
// PARSE:   × cannot return from a defer statement
// PARSE:     ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:10:14]
// PARSE:   9 │     _Defer {
// PARSE:  10 │       if (c) return;
// PARSE:     ·              ───────
// PARSE:  11 │     }
// PARSE:     ╰────
// PARSE: Error:
// PARSE:   × cannot jump from this goto statement to its label
// PARSE:     ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:13:7]
// PARSE:  12 │     _Defer {
// PARSE:  13 │       goto out;
// PARSE:     ·       ─────────
// PARSE:  14 │     }
// PARSE:     ╰────
// PARSE: Error:
// PARSE:   × cannot jump from this goto statement to its label
// PARSE:     ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:15:5]
// PARSE:  14 │     }
// PARSE:  15 │     goto into;
// PARSE:     ·     ──────────
// PARSE:  16 │     _Defer {
// PARSE:     ╰────
// PARSE: Error:
// PARSE:   × cannot jump from switch statement to this case label
// PARSE:     ╭─[tests/fixtures/error/clang/linux/x86_64/defer_jump_constraints.c:22:7]
// PARSE:  21 │     _Defer {
// PARSE:  22 │       case 1: ;
// PARSE:     ·       ─────────
// PARSE:  23 │     }
// PARSE:     ╰────
// SLATE-FILECHECK-END PARSE
