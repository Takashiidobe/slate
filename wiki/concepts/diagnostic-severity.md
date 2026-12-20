# Diagnostic severity

<!-- toc -->

- [Severity resolution](#severity-resolution)
- [Warnings](#warnings)
- [Preprocessor warnings](#preprocessor-warnings)
- [Conversion warnings](#conversion-warnings)
- [Parameter alignment](#parameter-alignment)
- [Type-level extension warnings](#type-level-extension-warnings)
- [Unrecognized `-W` names](#unrecognized--w-names)
- [`#warning` and `#error`](#warning-and-error)
- [Testing](#testing)

<!-- /toc -->

Accepted extensions and incompatibilities carry a named `Warning` so flags can
silence or promote them. `src/diagnostics.rs` holds the `Warning` enum
(identity, default severity, pedantic membership) and `DiagnosticOptions`
(resolved map, on `CompilerOptions`, read via `unit.dialect.options()`).
Strictness policy: [architecture](parser-architecture.md#strictness-policy).
Error limit, poisoning, and locations:
[sema-passes](sema-passes.md#error-reporting). Attribute registration and
applicability: [attributes](attributes.md).

## Severity resolution

`Warning::default_severity(standard, flavor)` is `Ignored`, `Warning`, or
`Error` (clang `DefaultError`, gcc `permerror`). `DiagnosticContext` carries
options, standard, and flavor.

```
severity(w) =
  None     if -Wno-<w>
  Error    if -w, default_severity(w) is Error, and no -Wno-error=<w>
  None     if -w
  Error    if -Werror=<w>, or -Werror while enabled,
           or default_severity(w) is Error,
           or -pedantic-errors and w is pedantic
  Warning  if -W<w>, or default_severity(w) is Warning,
           or -pedantic and w is pedantic
  None     otherwise
```

- `-W<w>` keeps a default-error warning an error; only `-Wno-error=<w>` demotes,
  only `-Wno-<w>` silences.
- `-Wno-<w>` beats the pedantic group regardless of order; otherwise later flags
  win.
- `-Werror=<w>` enables a default-off warning; blanket `-Werror` does not.
- `-w` (`DiagnosticOptions::ignore_warnings`) is order independent and beats
  `-Werror`, `-Werror=<w>` and `-pedantic-errors` in both gcc and clang. Only
  default errors survive it. `#warning` does not go through `DiagnosticContext`
  yet, so neither `-w` nor `-Werror` affects it.
- Severity never changes the AST or IR. `-m32 -std=c89 -pedantic-errors` still
  types `4294967296` as `long long` and errors on the use.
  `Availability::Extension` never becomes `Rejected`; `StandardFeatures` does
  not read `DiagnosticOptions`.
- Verified against clang 22.1.8 and gcc 16.2.1.
- MSVC `cast-lvalue` (C4213) defaults on at level 4 or above, for stores and
  updates through a cast. The last `/W<n>`, `/Wall` or `/w` sets the
  diagnostic level.
- MSVC `extra-top-level-semi` (C4019) defaults on under `/Za` at level 4 or
  above. The parser reports each standalone file-scope semicolon.
- MSVC `block-scope-function` (C4210) defaults on at level 4 or above when
  extensions are enabled and a function is first declared at block scope.

## Warnings

| Warning                                          | Default                             | Pedantic               | Raised when                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| ------------------------------------------------ | ----------------------------------- | ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `long-long`                                      | off                                 | yes                    | written `long long`, or literal rank `LongLong`, while `long_long_type` is not `Standard`                                                                                                                                                                                                                                                                                                                                                        |
| `c99-compat`                                     | on in c89                           | no                     | signed-only decimal literal lands on the C89-only `(Long, unsigned)` candidate                                                                                                                                                                                                                                                                                                                                                                   |
| `implicitly-unsigned-literal`                    | on                                  | no                     | signed-only decimal literal lands on an unsigned candidate at the widest rank, or (gcc) gcc's widest literal type                                                                                                                                                                                                                                                                                                                                |
| `integer-literal-too-large`                      | on                                  | no                     | literal wider than `long long`, truncated (clang rejects, gcc warns unnamed)                                                                                                                                                                                                                                                                                                                                                                     |
| `bit-int-extension`                              | off                                 | yes                    | written `_BitInt` while `bit_int_type` is not `Standard`                                                                                                                                                                                                                                                                                                                                                                                         |
| `c23-extensions`                                 | on                                  | yes                    | unnamed parameter in a definition while `unnamed_definition_parameters` is not `Standard`                                                                                                                                                                                                                                                                                                                                                        |
| `pointer-sign`                                   | on                                  | yes                    | implicit pointer conversion whose integer pointees differ only in sign                                                                                                                                                                                                                                                                                                                                                                           |
| `incompatible-pointer-types-discards-qualifiers` | on                                  | yes                    | same conversions dropping pointee `const`/`volatile`, or differing qualifiers below the first level                                                                                                                                                                                                                                                                                                                                              |
| `incompatible-pointer-types`                     | error; warning for msvc and gcc c89 | no                     | implicit pointer conversion without composite pointee, or dropping `_Atomic`                                                                                                                                                                                                                                                                                                                                                                     |
| `pointer-type-mismatch`                          | on                                  | no                     | clang: `?:` pointers to incompatible types, result `void *`                                                                                                                                                                                                                                                                                                                                                                                      |
| `int-conversion`                                 | error; warning for msvc and gcc c89 | no                     | implicit integer↔pointer conversion                                                                                                                                                                                                                                                                                                                                                                                                              |
| `pointer-integer-compare`                        | on                                  | no                     | pointer compared with a non-null-constant integer                                                                                                                                                                                                                                                                                                                                                                                                |
| `compare-distinct-pointer-types`                 | on                                  | no                     | pointers without composite pointee, neither `void`                                                                                                                                                                                                                                                                                                                                                                                               |
| `conflicting-types`                              | on                                  | no                     | redeclaration conflict only MSVC accepts ([table](ir/declarations.md#redeclaration-conflicts))                                                                                                                                                                                                                                                                                                                                                   |
| `implicit-function-declaration`                  | off in c89 and msvc, else error     | no                     | call to an undeclared function ([implicit declarations](ir/declarations.md#implicit-declarations)); clang `__builtin_*`: error before c23                                                                                                                                                                                                                                                                                                        |
| `implicit-int`                                   | off in c89, else error              | no                     | checked once in `Dialect::new`: accepted unless error, so it never prints                                                                                                                                                                                                                                                                                                                                                                        |
| `jump-seh-finally`                               | on                                  | no                     | `return`, `break`, `continue`, `__leave` or `goto` whose target lies outside the innermost enclosing `__finally` (clang; same in the msvc flavor)                                                                                                                                                                                                                                                                                                |
| `extra-tokens`                                   | on                                  | no                     | msvc only (cl.exe C4067): tokens after a complete top-level `#if`/`#elif` expression; they are ignored. cl.exe's `#if` operands take no postfix operators, so `UNDEF(1)` is `0` followed by ignored tokens. A first leftover `)`, or leftovers inside parentheses, stay errors (C1012)                                                                                                                                                           |
| `extra-semi`                                     | off                                 | yes                    | stray `;` in a struct or union body (gcc/clang; msvc rejects it). clang: one per run of `;`, comments between them included; gcc: one per `;`, filed under its `-Wpedantic`                                                                                                                                                                                                                                                                      |
| `unrepresentable-character`                      | on                                  | no                     | msvc only (cl.exe C4566): a plain string or character literal holds a character the execution charset lacks; it becomes `?`. One per distinct character in each string token, located at that token, in order of first use. Not raised in `#if`                                                                                                                                                                                                  |
| `escape-out-of-range`                            | on                                  | yes                    | gcc only (cpplib pedwarn, no `-W` name): a hex or octal escape in a character or string literal is wider than the code unit; the value keeps its low bits. One per escape, at the literal (string piece). clang rejects these in non-plain character constants and slate's clang flavor still accepts the rest                                                                                                                                   |
| `prefixed-character-constant`                    | on                                  | no                     | gcc only (plain warning, no `-W` name): a `u''`, `U''` or `L''` constant is several characters ("multi-character literal cannot have an encoding prefix") or one character needing several code units ("character not encodable in a single code unit"); the value is the last code unit. `u8''` stays an error, as in gcc. Not raised in `#if` (slate-78pa.18)                                                                                  |
| `parameter-alignment`                            | on                                  | no                     | alignment attribute on a parameter                                                                                                                                                                                                                                                                                                                                                                                                               |
| `ignored-attributes`                             | on                                  | no                     | attribute outside clang's subject list                                                                                                                                                                                                                                                                                                                                                                                                           |
| `unknown-attributes`                             | on                                  | no                     | spelling the flavor doesn't register for the target (gcc `-Wattributes`, cl C5030)                                                                                                                                                                                                                                                                                                                                                               |
| `macro-redefined`                                | on                                  | yes                    | `#define` of a macro with a different definition (gcc: unnamed, always on; cl C4005), or a gcc always-warn name (below)                                                                                                                                                                                                                                                                                                                          |
| `builtin-macro-redefined`                        | on                                  | yes (not gcc `#undef`) | `#define`/`#undef` of a builtin (below; cl C4117, define ignored)                                                                                                                                                                                                                                                                                                                                                                                |
| `deprecated`                                     | on                                  | yes                    | gcc `#assert`, `#unassert`, and each `#pred(answer)` test in `#if`                                                                                                                                                                                                                                                                                                                                                                               |
| `traditional`                                    | off                                 | no                     | gcc only, `pp/traditional.rs`: a directive whose `#` is indented when K&R has it unindented (`#define #undef #include #if #ifdef #ifndef #else #endif #line`) or unindented when it is not (`#assert #error #pragma #warning #ident #import ...`); every `#elif`; a function-like macro name without `(`; a `U` suffix on an integer literal; a unary `+` in an evaluated part of `#if`; `\x`, `\a`, `\u`, `\U` in a string or character literal |
| `higher-precision-for-complex-division`          | on                                  | no                     | clang `range=promoted` complex division that has no wider type (double on windows-msvc, long double); falls back to improved. Once per TU at the first use, with a suffix when more uses follow                                                                                                                                                                                                                                                  |
| `underlying-cv-qualifier-ignored`                | on                                  | no                     | clang only: `const` or `volatile` on an enum's fixed underlying type (also through a typedef); the qualifier is dropped. One per definition or forward declaration that fixes the type                                                                                                                                                                                                                                                           |
| `speculation-barrier`                            | on                                  | no                     | gcc `__builtin_speculation_safe_value`: slate drops the speculation barrier on every target and returns the argument unhardened. gcc warns only on targets without a barrier and has no option name; slate files it under its own name                                                                                                                                                                                                           |
| `shift-count-overflow`                           | on                                  | no                     | a shift whose count is an integer constant expression >= the width of the promoted left operand (gcc: "left/right shift count >= width of type", clang: "shift count >= width of type", cl C4293). Not in `sizeof`, `_Alignof` or `typeof` operands; gcc and clang also skip operands a constant `?:`, `&&` or `                                                                                                                                 |     | `never evaluates, gcc skips unselected`_Generic`associations, and cl skips`<<=`/`>>=`. clang's silence in unreachable statements is not reproduced (slate-e36k.43) |
| `shift-count-negative`                           | on                                  | no                     | the same, for a negative constant count ("shift count is negative"; cl C4293)                                                                                                                                                                                                                                                                                                                                                                    |

- `-Wimplicit` is a group of `implicit-function-declaration` and `implicit-int`
  (`Warning::group`). gcc applies `-Werror=implicit` to both but its
  `-Wno-error=implicit` downgrades neither; clang's does.
- GCC enables `-Wbuiltin-declaration-mismatch` by default, independent of
  `-fpermissive`. A call through a compatible unprototyped library declaration
  with too few or too many arguments uses that declaration and default
  argument promotions. Right-arity calls continue through the existing builtin
  argument-conversion checks.
- `openmp` warns for nonpositive constant schedule chunks and MSVC `collapse`
  clauses (ignored, matching C4849). It defaults on and is not pedantic.
- `c99-compat` is not pedantic: clang keeps it a warning under
  `-pedantic-errors`.
- `c23-extensions` is clang's `ExtWarn` shape. gcc is silent, but the flavor
  doesn't change whether it's raised.
- Literal warnings come from the candidate `select_integer_candidate`
  (`sema/validate.rs`, shared with `sema/numeric.rs`) picked
  ([integer literals](ir/types.md#integer-literals)).

## Preprocessor warnings

`Preprocessor::warn` resolves a named warning through `DiagnosticContext` and
records a `DirectiveDiagnostic` carrying the `Warning` (printed as its `-W`
code), so `-Werror=` and `-w` behave as for sema warnings. Nothing is raised for
a directive in a system header, which also keeps slate's own predefine files
quiet. Redefinition rules (`redefinition_warning`, `pp/define.rs`), verified
against gcc 16.2.1, clang 22.1.8 and cl 19.51:

|                                                                             | gcc                                                       | clang                   | msvc                                                        |
| --------------------------------------------------------------------------- | --------------------------------------------------------- | ----------------------- | ----------------------------------------------------------- |
| different definition (tokens, whitespace presence, parameter names, shape)  | `'X' redefined`                                           | `'X' macro redefined`   | C4005; renaming parameters is not a difference              |
| `__TIME__ __DATE__ __FILE__ __FILE_NAME__ __BASE_FILE__ __TIMESTAMP__`      | builtin, even when identical                              | builtin                 | C4117 for its reserved builtins, `#define`/`#undef` ignored |
| other builtins (`__LINE__`, `__COUNTER__`, `__INCLUDE_LEVEL__`, `__has_*`)  | `macro-redefined`, even when identical, `#undef` included | builtin                 | —                                                           |
| `__STDC_*` (gcc: any defined one but `__STDC_FORMAT/LIMIT/CONSTANT_MACROS`) | `macro-redefined`, even when identical, `#undef` included | builtin when predefined | —                                                           |

- gcc's `#undef` warnings are plain warnings: `-pedantic-errors` leaves them
  warnings (`DiagnosticContext::severity_as` with `pedantic = false`).
- gcc's ordinary redefinition has no option name; slate files it under
  `macro-redefined`, so `-Wno-macro-redefined` silences it, which gcc cannot do.
- `deprecated` is gcc only (clang rejects assertions). gcc reports an assertion
  test only in `#if`, not in an `#elif` reached from a false group; under
  `-pedantic` gcc words them as `-Wpedantic` instead.
- `traditional` follows gcc: directive checks run for every directive, including
  those in skipped groups (`skip_group`); the `#if` unary plus check hooks the
  evaluator (`EvalContext::unary_plus_uses`), so `#if 0 && +1` is silent; the
  literal checks run on each token that reaches the output (`read_piece`) or an
  `#if`/`#elif` expression, so a macro's literal warns at each use. clang has no
  such option.

## Conversion warnings

|                              | clang 22.1.8        | gcc 16.2.1                  | MSVC 19.51    |
| ---------------------------- | ------------------- | --------------------------- | ------------- |
| `int-conversion`             | error, every `-std` | error; warning in c89/gnu89 | warning C4047 |
| `incompatible-pointer-types` | error, every `-std` | same c89/gnu89 demotion     | warning C4133 |

- gcc's demotion uses `stdc_version().is_none()`, like `c99-compat`.
- Dropping `_Atomic` from a pointee errors under clang and gcc (MSVC has no
  `_Atomic`).
- `pointer-type-mismatch`: gcc reports it as `incompatible-pointer-types`, MSVC
  as C4133 with the left operand's type.
- Raised by the checker: `Elaborator::record_conversion` warns on first
  record; compound assignment results go through `compound_conversion`
  (lowering's `update` re-classifies silently).
- An item whose stashed diagnostics (`item_diagnostics`) include an error moves
  them all into the checker's errors, so `parse` rejects `i = p`.
- `conflicting-types` comes from the checker (`declare_object`), stashed in
  `item_diagnostics` like other checker warnings, so a promoted warning is a
  checker error.
- Warnings point at the converted value's node (`take((unsigned *)p)` → `p`).
- Fixtures: `error/conversion_default_errors.c`,
  `error/conversion_default_errors_gcc.c`,
  `sema/conversion_severity_{gcc,msvc}.c`,
  `sema/conversion_no_error_downgrade.c`, `sema/conversion_suppressed.c`.

## Parameter alignment

| Written on a parameter              | clang                       | gcc   | MSVC                                           |
| ----------------------------------- | --------------------------- | ----- | ---------------------------------------------- |
| `_Alignas(N) int p`                 | error                       | error | accepted; `__alignof(p)` = N raised to natural |
| `int p __attribute__((aligned(N)))` | accepted; `_Alignof(p)` = N | error | not parsed                                     |

No rejecting majority, and every compiler that parses a spelling applies it. The
request goes on the parameter entity; `_Alignof` reads it via
`declared_alignment` (msvc raises below-natural requests). The IR has no
parameter slot, so it is only observable through `_Alignof`.

## Type-level extension warnings

- `extension_warning(ty, features)` (`sema/validate.rs`) maps a specifier to its
  warning. A new type-level warning is one match arm.
- `check_type` calls it for declarations, parameters, fields, and returns.
  Block-scope locals use `check_body_types` / `walk_type` (`check_type`'s
  `typedefs` set is file-scope only).
- One warning per specifier: `long long a, b, c;` warns once (clang warns per
  declarator; not reproduced).

## Unrecognized `-W` names

Accepted and ignored, as clang does. Only `Warning` names have effect.

## `#warning` and `#error`

- Not `Warning`s; severity is fixed. `Preprocessor::record_directive_diagnostic`
  records a `DirectiveDiagnostic`; `main.rs::report_directives` prints warnings
  and fails on errors, before the parse result is unwrapped, so both a
  `#warning` and a later error are reported in order.
- `tools/corpus_sweep.py` `DIAGNOSTIC_TIERS` picks a failure label: an indented
  `× …` first, then `Error:   × …`, then `⚠ …` only without any error.

## Testing

- `// SLATE-FILECHECK-WARNING <prefix>` checks stderr of a successful run;
  `// SLATE-FILECHECK-ERROR` covers errors. Both generated by
  `tools/update_filecheck.py`.
- A fixture with either directive generates only those blocks
  (`generated_blocks`), so checking stderr and IR needs two files
  (`sema/warning_directive_nonfatal.c`, `sema/ir_warning_directive.c`).
