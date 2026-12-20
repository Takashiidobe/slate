# Checked HIR grammar

<!-- toc -->
- [Lines and blocks](#lines-and-blocks)
- [Types, steps and spans](#types-steps-and-spans)
- [Items and declarations](#items-and-declarations)
- [Initializer plans](#initializer-plans)
- [Statements](#statements)
- [Expressions](#expressions)
<!-- /toc -->

`slate-parser parse source.c --dump-hir` prints the [typed HIR](hir.md) after
checking and before lowering. `--show-spans` adds source sites. Compare with
`slate-parser ir source.c` for the [lowered IR](ir-grammar.md). The printer is
`crates/slate-parser/src/sema/dump/checked.rs` and its `checked/` modules.

```text
hir {
    fn %0 @f(%1 x: "short"): "long(short)" [linkage=external] {
        return convert<"long", kind=cast.arithmetic, reason=return>(
            load<"short">(var<"short", lvalue>(%1))
        );
    }
}
```

## Lines and blocks

- Nesting is four spaces per level. Children print in stored order. Only
  nodes reachable from checked items appear. A node with several parents
  prints at each use.
- A line ends with `;` unless it ends with its own block. A block is
  `{`, one line per child, `}`. An empty block prints `{}`.
- An expression prints inline when the whole call fits in 100 columns.
  Otherwise each argument goes on its own line, one level deeper, and the
  closing `)` gets its own line. The rule is the same for every operation.
- `[name]` is a flag and `[name=value]` an attribute. Both follow the node they
  describe. An attribute can hold an expression (`[condition=...]`).
- `%N` is a binding (object, function, label, loop or switch label, extent),
  `!N` a C type id, `#N` a macro expansion or MS asm name, `@name` a function
  or builtin name.
- An embedded error prints `error("message")` where the checked result would
  be.

## Types, steps and spans

- A type is its quoted C spelling. When the canonical spelling differs it
  follows as `"size_t" aka "unsigned long"`. Inside an attribute value the pair
  is parenthesized: `[redeclared=("T" aka "int")]`.
- A conversion step is `kind<"to", reason=r>`. Kinds are `arithmetic` and
  `cast.<kind>` (`cast.identity`, `cast.pointer`, `cast.enum_to_int.vector`,
  ...). Step lists are attributes such as `[old=...]`, `[right=...]`,
  `[read=...]` and `[steps=...]`.
- With `--show-spans` a site is `@file:offset+length` in bytes, plus
  `expanded@file:offset+length` when the macro expansion range differs. File
  numbers are local to the translation unit. An expression's site ends the
  expression. A statement's site follows its header, before its first `{`, or
  ends the line after its expression's site.

## Items and declarations

```text
unit       = "hir" "{" item* "}"
item       = "empty" | pragma | asm | group | function | error
function   = "fn" %N "@"name params ":" type [redeclared] [class] [linkage] facts
             [local_types=a..b] "{" ("nested_scope" %N "=" %a..%b [references])* stmt* "}"
params     = "(?)" | "(" ("forward" %N ":" type ";")* param,* ["..."] ")"
param      = [%N] name ":" type [register] [align] [promoted steps] evaluation*
facts      = [inline] [noreturn] [extern] [align] [attribute="..."]*
group      = "decl" [class] [tag=!N [definition]] evaluation* ["{" declarator* "}"]
declarator = "typedef" !N name "=" type
           | "fn" %N "@"name [params] ":" type [redeclared] [linkage facts]
           | "object" %N name ":" type [merged] [storage] [linkage] [definition]
             [constexpr] [register] evaluation* ["=" ("zero_fill" | plan)]
           | name "=" error
evaluation = "[extent" %N "=" expr "]" | "[evaluate" expr "]"
```

`redeclared` and `merged` appear only when they differ from the written type.
An `[extent %N = ...]` binds an evaluated VLA bound. `[evaluate ...]` is a
variably modified `typeof` operand kept for its effects. Nested scopes list a
nested function's binding range and the outer bindings it references.

## Initializer plans

```text
plan  = "init" "{" ("write" "$" segment* "=" value ";")* "}"
value = expr | code_units<type>(expr) | braced<type> | open<type> | complex<type>(expr, expr)
```

Each segment is a field, index or inclusive index range with its type, as in
`$.field0<"struct P[2]">.index0..=2<"int">`. `braced` starts a braced
aggregate, which resets it. `open` enters one through brace elision, which
keeps what was already written. Complex parts are real then imaginary.

## Statements

```text
stmt = group | "nested" function | "comment" text | pragma [placement]
     | "fallthrough" | "nop" | expr | "return" [expr]
     | "scope" block | "macro" #N block
     | "if" expr block ["else" block]
     | "while" %N expr block | "do" %N block "while" expr
     | "for" %N "{" "init" block ["condition" expr ";"] ["increment" expr ";"] "body" block "}"
     | "switch" %N expr block | "case" %N expr ["..=" expr] block | "default" %N block
     | "break" %N | "continue" %N | "label" %N name block | "goto" %N | "goto" "*" expr
     | asm | ms_asm
     | "seh_try" %N block ("except" expr block | "finally" block) | "seh_leave" %N
     | "defer" block | omp
asm  = "asm" "..." [volatile] [inline] [goto] [basic] [labels] ["{" operand* "}"]
operand = "out" constraint [name="..."] [read_write] [early_clobber] "=" expr
        | "in" constraint [name="..."] [tied=N] "=" (expr | memory<type>(expr, expr))
        | "clobber" name
ms_asm = "ms_asm" [instructions=N] ["{" ("name" #N "=" ms_name ";")* "}"]
omp  = "omp" ["parallel" [outer] [num_threads=expr] [if=expr]]
       ["for" %N [nowait] [schedule=k [modifier=m] [chunk=expr]]]
       "{" (("private" | "firstprivate") %orig "->" %copy name ":" type ";")*
       ("loop" %N name ":" type [compare] [step_type] [decrement] "{" start "upper" expr ";" ["step" expr ";"] "}")*
       "body" block "}"
pragma = "pragma" ("pack" action [label="..."] [align=N] | "weak" "..." [alias="..."]
       | "visibility" action [value="..."] | "STDC" option value | "float_control" ...
       | "ms_struct" action | "...")
```

Jumps, cases and `__leave` name the label binding of their target. A loop's
`%N` is its label. A label's name is the C identifier. `case` values are
printed before their conversion steps are applied, so a literal keeps its
spelling. An OpenMP loop's start is its declaration statements or
`start expr;`.

## Expressions

```text
expr = name "<" type ["," "lvalue"] ("," detail)* ">" ["(" arg,* ")"] flag* attr* [site]
```

Most nodes print their kind in snake case with their operands as arguments,
for example `load`, `decay`, `deref`, `address_of`, `binary<..., op="+">`,
`assign`, `comma`, `field<..., path=[0, 1]>`, `offset`, `cast`, `bit_cast`.
The irregular forms:

| Form | Meaning |
| --- | --- |
| `var<T>(%N)`, `fn_ref<T>(%N)`, `label_address<T>(%N)` | binding references |
| `const<T>(value)` | integers, booleans, floats (decoded; `bits=0x...` for NaN payloads) and other constants; `[x87=0x...]` holds the extended literal |
| `string<T>("...")`, `predefined_name<T>("...")` | code units, quoted when all are ASCII, otherwise a list |
| `convert<T, kind=k, reason=r>(x)` | one conversion step; `[to=...]` when the step's target differs from `T` |
| `neg`, `plus`, `bit_not`, `real`, `imag`, `not` | unary operators |
| `update<T, op="+", computation=C>(target[, value])` | compound assignment and `++`/`--`, with `[postfix]`, `[stored_bits=N]` and its steps |
| `select<T>(cond, then, else)` | `?:`; a GNU `x ?: y` prints `shared [steps=...]` as the then arm |
| `call<T, signature=S>(callee, args...)` | `%N` for a direct callee |
| `builtin<T[, signature=S]>(@name, args...)` | builtin calls, named as written in C (`@__builtin_LINE`, `@__builtin_ms_va_start`), followed by their facts |
| `offset<T>(pointer, index)` | with `[index_first]`, `[negate]`, `[subscript]` |
| `lvalue_cast<T>(source) [read=...]` | MSVC cast used as an lvalue |
| `pending_compound_literal<T> plan`, `compound_literal<T> [storage=...] plan` | the two stages of a compound literal |
| `layout<T>(sizeof("T") = N)` | a constant layout query, or its value with an annotation |
| `vla_size<T, of=U>(...)`, `vla_count<T, of=U>(...)` | runtime `sizeof` and `_Countof` |
| `offsetof<T>("path", offset, index * stride...)` | runtime `offsetof` |
| `va_arg<T, abi=target>(list)` | `abi=win64` for the Microsoft convention |
| `statement_expr<T> { stmts; yield expr; stmts }` | statement expression |
| `block<T, signature=S> [outer=...] (params) { ... }` | block literal |
| `library_assert`, `discarded_assert`, `library_call` | recognized library macros, with their expansion |

Builtin facts follow the call: `[declaration=%N]`, `[fold=bit]`, `[literal]`
for catalog builtins; `[object_size=K]` and `[counter=...]` with `[member=...]`,
`[base=...]` and `[index=...]` for object size and `counted_by_ref`;
`[shuffle=T] [lanes=[...]]`; `[comma] [constant=...]` for
`__builtin_constant_p`; `c_builtin` and `c_macro` attributes for atomics.
