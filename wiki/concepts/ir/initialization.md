# Objects, initialization, and VLAs

<!-- toc -->
- [Principles](#principles)
- [Automatic variable fill](#automatic-variable-fill)
- [Aggregate initializers](#aggregate-initializers)
- [String literals](#string-literals)
- [Compound literals and
  temporaries](#compound-literals-and-temporaries)
- [Record copies](#record-copies)
- [Flexible array members](#flexible-array-members)
- [Variable-length arrays](#variable-length-arrays)
<!-- /toc -->

Part of the [IR spec](../ir-spec.md). Object identity, storage duration, and
initialization are required semantics, not optional metadata.

## Principles

- Uninitialized storage differs from zero initialization. Semantic zero
  initialization (omitted subobjects, static storage) is explicit; it is never
  an assumed all-zero byte pattern, and an uninitialized automatic object never
  gets a synthesized zero. The one exception is
  `-ftrivial-auto-var-init=zero|pattern`, recorded as `Variable::auto_init`
  (below), never as an initializer.
- Aggregate initialization stays structured, with designators resolved to field
  indices and element indices or ranges, not expanded into stores. Brace and
  designator spelling is source context.
- `int b = a` initializes from `a`'s current value; later writes are `write`
  statements, not changes to the initializer.
- Clang static initializers drop a comma operand when constant evaluation can
  discard its value. A sequence with an evaluated call or load remains in the
  IR.
- Compound literals and string literals have their own object identity.

## Automatic variable fill

`-ftrivial-auto-var-init=zero|pattern` sets `Variable::auto_init` on an
automatic `let` that has no initializer and no `uninitialized` attribute
(`__attribute__((uninitialized))` for both flavors, `[[gnu::uninitialized]]` for
gcc only; elsewhere the attribute warns under `-Wignored-attributes`).
Parameters, statics, and `-ftrivial-auto-var-init=uninitialized` leave it
`None`. It is separate from `zero_fill`, which is what C requires of omitted
subobjects in a partial initializer and never changes.

Sema resolves flavor and target, so a consumer needs no flavor rules. Every byte
of the object is written:

| `AutoInit`                             | Printed                                               | Bytes                                                                                                                                                                                                                                                                                                            |
| -------------------------------------- | ----------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Zero`                                 | `[auto_init=zero]`                                    | all zero, padding included                                                                                                                                                                                                                                                                                       |
| `Pattern(Typed { integer, floating })` | `[auto_init=pattern(typed, integer=.., floating=..)]` | `integer` everywhere, padding and bit-fields included; `floating` over each floating scalar's value bytes; x87 tail bytes zero. A union fills only its storage member: highest alignment, then largest size, then first declared, a bit-field counting as its width rounded up to a power-of-two number of bytes |
| `Pattern(ValueBits(byte))`             | `[auto_init=pattern(value_bits=..)]`                  | each value bit takes `byte`'s bit at the same position; every other bit is zero: padding, x87 tails, `_BitInt` bits above its width, and bits outside a bit-field. A `_Bool` member has 8 value bits. A union's value bits are those of any member, and a bit-field directly in a union covers whole bytes       |

clang is `Typed { integer: 0xAA, floating: 0xFF }`, with `integer: 0xFF` when
pointers are narrower than 64 bits. gcc is `ValueBits(0xFE)`, except that a
local whose type is `_Bool`, `_Complex long double`, or an x87 `long double` not
stored in 16 bytes is `Zero`: gcc zero-fills a scalar whose repeated `0xFE`
bytes are not a value of its type.

Slate lowers a scalar or a fixed array of scalars whose fill is a valid Rust
value to a typed initializer (`i32` `-1431655766i32`, `f32::from_bits(..)`,
`[..; N]`). Anything else gets in-place `write_bytes` after the `let`: the
background byte over the whole object, then the differing runs, with a loop per
element for arrays of records. A typed move does not preserve Rust padding.

## Aggregate initializers

Braced and string initializers lower to
`ValueKind::Aggregate { members, zero_fill }` (`sema/initializer.rs`), printed
`aggregate<T, zero_fill=..>(field0 = v, index2 = v, index3..=5 = v)`.

- Members are sorted by target: `Field(index)`, `Index(i)`, or
  `Range { start, end }` (inclusive, GNU `[a ... b]`). Designators, brace
  elision, anonymous-member paths, and `.a.x = 1, .a.y = 2` merging are
  resolved; nested subobjects are nested aggregates.
- `zero_fill` is true when any initializable member (named fields and anonymous
  records; unnamed bit-fields skipped) or element was omitted. Unions carry only
  the selected member and never `zero_fill`.
- Current object, as clang: a designation moves into the named subobject;
  following undesignated items continue inside it, then walk back out one level
  at a time (`{[1][0] = 1, 2, 3}` on `int[3][2]` fills `[1][0]`, `[1][1]`,
  `[2][0]`). A designator whose value is a bare expression continues brace
  elision (`.a = 1, 2, 3` fills `a[0..3]`).
- A range replays the remaining designator path over every part of the range,
  each merging with what it holds; the continuation lands only in the range's
  last element.
- A later initializer for the same target replaces the earlier one; a partially
  overlapping range is split so members stay disjoint. Only the scalars an
  initializer reaches are overwritten: `{[2 ... 4] = .., [2] = 2}` keeps the
  rest of `[2]`, while a braced `[2] = {2}` replaces it whole.
- The checker walks once and records a plan of path writes
  ([sema-passes](../sema-passes.md#checker-owned-rules)); lowering executes it.
  An element range with nested designators stays one `Range` member unless a
  later write splits it.
- Excess items are dropped with a warning, as gcc and clang do. An unbraced item
  aimed at a zero-length aggregate is consumed as its whole initializer
  (`int a[][0] = {1, 2}` is `array<array<i32, 0>, 2>`). gcc's quirks for
  zero-size element types (`int[][0][2]`) are not reproduced.
- A braced scalar uses its first item; `{}` is `aggregate<T, zero_fill=true>()`
  on the scalar.
- `T a[] = ...` takes its length from the last initialized element; `T a[] = {}`
  is GNU `array<T, 0>`. `sizeof` in `static_assert` uses
  `Elaborator::inferred_array_length`, the same walk without checking.
- `char`-like arrays from a string (or `{"..."}`) stay `code_units` on the
  declared array type, zero-padded or truncated. The node's C type is the
  completed declared array (`byte_t[4]`, `char[3]`), not the literal's
  `char[N]`, so lowering can tell plain `char` from `signed char` and
  `unsigned char`.
- GNU cast to union `(union U)x` is `aggregate<@U>(fieldN = x)` with no
  conversion node; `N` is the first named member whose unqualified type is
  exactly `x`'s after lvalue conversion (so `long` doesn't match `int`). A
  bit-field member can match, as in clang (gcc rejects).

## String literals

A string literal is an internal `.strN` global holding
`code_units<array<i8, N>>(..)`, used through
`array_decay<ptr<i8>, length=Some(N)>`. `char s[] = "abc"` is a separate
writable array initialized from the units, not a pointer to the literal. The
richer three-view design is in
[open design](open-design.md#string-literal-views).

## Compound literals and temporaries

- `PlaceKind::CompoundLiteral { object, storage, alignment, initializer }`,
  printed `compound_literal %id [storage=..] [align=N] = <init>`. Each has a
  fresh `BindingId`; its type is the initializer's (`(int[]){1,2}` is
  `array<i32, 2>`). Without explicit specifiers, storage is static outside
  functions and parameter lists, automatic inside them.
- C23 compound literals accept `constexpr`, `register`, `static`, and
  `thread_local`. The checker records storage duration per expression; lowering
  consumes that fact. Explicit `static` gives static duration even inside a
  function, and `thread_local` gives thread duration. A block-scope thread-local
  literal requires `static`; thread storage cannot combine with `register` or
  `constexpr`, and file-scope literals cannot use `register`.
- Static and thread literals require constant initializers. Each source
  occurrence has its own binding; static initialization runs once, while
  automatic initialization runs whenever the expression is evaluated. Thread
  literals designate one object per thread. Rust consumption of thread compound
  literals is tracked in `slate-pljq`.
- `constexpr` implies const qualification, including inferred arrays. Scalar
  literals and scalar members can participate in constant expressions using the
  recorded initializer plan. Volatile, atomic, and restrict-qualified object
  types are rejected. Address-taking is rejected for register literals, their
  members, and their array elements; direct element access is preserved.
- `alignment` comes from `_Alignas` in the type name (DR 444, accepted by gcc;
  clang rejects it, slate accepts it in every flavor). It is resolved like a
  local's `_Alignas` from the `_Alignas` request and the literal's type, so an
  aligned typedef (or, under gcc, an `aligned` type name) also aligns it; it is
  `None` when it equals the natural alignment. Like declarations, a request
  below the natural alignment is not rejected. Casts, `sizeof`, and `_Alignof`
  still reject a type name that starts with `_Alignas`, as gcc and clang do.
- `PlaceKind::Temporary` materializes a record rvalue for member access
  ([places](places-pointers.md#members-and-bit-fields)).

## Record copies

Struct and union copies on initialize, assign, pass, and return are
`copy<T, reason=...>` around the source. Under C23 the source may be a different
but compatible record type (same tag and members, another scope).

## Flexible array members

Omitted, a flexible array member is skipped by `zero_fill` and absent from the
members. Initialized (`{1, {2, 3}}`, elided `{1, 2, 3}`, or `.d = {..}`), it is
an ordinary `Field` member whose value is a sized `array<T, N>`. The variable
keeps the declared record type; the object's extent is the record size plus that
member (struct) or the larger of the two (union), so read it from the
initializer, not the type.

## Variable-length arrays

- Declaration: each non-constant bound is captured left to right as a synthetic
  `size_t` `Statement::Temporary`, and the type is `vla<T, %extent>`
  (`int (*p)[m]` is `ptr<vla<i32, %m>>`). It decays like an array with
  `length=None`. `sizeof` is a runtime `mul` of the captured extents, never a
  re-evaluation of the bound.
- A fixed bound around a VLA stays an `array<T, N>`. Its size and pointer
  stride include both fixed and captured extents. Its natural alignment
  comes from its element type.
- Parameters: a definition captures each non-constant bound once at entry, in
  parameter order (C11 6.9.1p10), including the outermost one that the pointer
  adjustment drops (`int a[n][m]` is `ptr<vla<i32, %m>>`). Prototype scope has
  no extents, so `[*]` and bounds in non-defining prototypes or function types
  are `vla<T, *>` (`variable_length_array_parameters.c`).
- Type names in expressions (`sizeof(int[n])`, `(int (*)[n])p`) wrap the
  expression in `capture<%id>(extent, value)`, one per bound, outermost first;
  hoisting turns each into a temporary at that point, so a capture under `?:`
  runs only in its arm. `sizeof` captures only when the named type is itself a
  VLA (`sizeof(int (*)[n])` is constant). Casts capture every bound before the
  operand. `_Alignof` evaluates nothing (`variable_length_array_type_names.c`).
  A static-storage initializer captures nothing: gcc and clang never run its
  type-name bounds, so `(int (*)[n])sa` there is a bare `pointer_cast` whose
  type names an extent no statement binds, and a runtime `sizeof` or
  `_Countof` in it is rejected (gcc-dg `c99-const-expr-11.c`,
  `error/clang/linux/x86_64/static_initializer_vla_size.c`).
  `_Countof` is a constant unless the outermost bound is variable; only then
  does it capture the type name's bounds or evaluate its operand, and the count
  reads the outer extent (`int [7][n]` is 7, `*p++` on `int (*)[n]` increments
  `p`).
- `typedef int T[n];` captures `n` once; every later `T` shares the extent even
  if `n` changes. The alias sits in the flat type table and may name a
  function-local extent (`variable_length_array_typedefs.c`).
- GNU records with a VLA member are in
  [types](types.md#variably-modified-members).
- The only valid VLA initializer is C23 `{}`, lowering to
  `aggregate<vla<T, %e>, zero_fill=true>()`. Static VLAs are invalid.
- VLA types are compatible with each other and with fixed arrays of compatible
  elements (C11 6.7.6.2p6), so assignment between them is a `pointer_cast`.
