# IR types, enums, and record layout

<!-- toc -->
- [Shown type vs C type](#shown-type-vs-c-type)
- [Scalar formats](#scalar-formats)
  - [Integer type limits](#integer-type-limits)
  - [Integer literals](#integer-literals)
  - [Literal spellings](#literal-spellings)
  - [`_BitInt`](#_bitint)
- [Tags](#tags)
- [Enums](#enums)
- [Records](#records)
  - [Variably modified members](#variably-modified-members)
  - [Alignment](#alignment)
  - [`#pragma pack` and `ms_struct`](#pragma-pack-and-ms_struct)
  - [Scalar storage order](#scalar-storage-order)
  - [Microsoft record layout](#microsoft-record-layout)
- [Deduced and derived declarator
  types](#deduced-and-derived-declarator-types)
<!-- /toc -->

Part of the [IR spec](../ir-spec.md). Complex, imaginary, vector, and
fixed-point types are in [type families](type-families.md); pointers in
[places and pointers](places-pointers.md); `_Atomic` layout in
[atomics](atomics.md).

## Shown type vs C type

The shown type is concrete and target-resolved; the C type is metadata
([pipeline](pipeline.md#c-type-metadata)).

| C                                        | Shown                            | Metadata                                                                          |
| ---------------------------------------- | -------------------------------- | --------------------------------------------------------------------------------- |
| `int`                                    | `i32`                            | `c=int`                                                                           |
| `long` (LP64 / LLP64)                    | `i64` / `i32`                    | `c=long`                                                                          |
| `char` / `signed char` / `unsigned char` | `i8`/`u8` per target, `i8`, `u8` | `c=char` etc.                                                                     |
| `_Bool`                                  | `bool`                           | `c=_Bool`                                                                         |
| `size_t`                                 | `u64`                            | `c=size_t`, `c_canon=unsigned long`                                               |
| `float` / `double`                       | `f32` / `f64`                    |                                                                                   |
| `long double` (x86)                      | `f80`                            |                                                                                   |
| `__float128`                             | `f128`                           |                                                                                   |
| `_Decimal32/64/128`                      | `d32` / `d64` / `d128`           |                                                                                   |
| `_Decimal64x`                            | `d128`                           | distinct C type with decimal128 format; loses ties to `_Decimal128` in arithmetic |
| `_BitInt(128)`                           | `i128b`                          | `c=_BitInt(128)`                                                                  |
| `const char *`                           | `ptr<const i8>`                  | `c=const char *`                                                                  |
| `enum E` / `struct S`                    | `@typeN`                         | layout in the module                                                              |

- The whole typedef chain is kept (`uint32_t` → `__uint32_t` → `unsigned int`):
  it is the strongest idiomization signal.
- C-level distinctions (`char` vs `signed char`, `long` vs `long long` on LP64)
  live in sema operands and places and are erased from `ir::Type`, so `_Generic`
  still sees them and `Module::c_types` carries them to Slate
  ([pipeline](pipeline.md#c-type-metadata)). They can't be recovered from the
  width: on i686 `u32` is either `unsigned int` or `unsigned long`.
- Pointers, arrays, and function signatures print inline.
  `Type::Defined(TypeId)` references named or recursive definitions and keeps
  incomplete-type identity.

## Scalar formats

- `bool` is its own type, not a one-bit integer. Comparisons, `!`, `&&`, and
  `||` produce `bool` while their sema C type stays `int`.
- Nine float formats: binary `bf16`, `f16`, `f32`, `f64`, `f80`, `f128`, decimal
  `d32`, `d64`, `d128`. Value width is not storage size: `f80` is not a promise
  of a 10-byte object.
- `long double` resolves through `TargetInfo.long_double`
  (`-mlong-double-64/80/128`). `f64x` follows `target.float64x_format()`.
- `bf16` (`__bf16`) is a truncated f32 (8-bit exponent, 8-bit mantissa),
  incomparable with `f16`; `FloatType::widens_from` compares both widths, so a
  conversion either way is `float_narrow`. Rank is below `_Float16`
  (`__bf16 + _Float16` is `_Float16`), and neither takes default argument
  promotions. The `bf16`/`BF16` literal suffix is accepted in every flavor
  because gcc's predefines use it; in `FLOAT_SUFFIXES` it must precede `f16`
  (first `ends_with` match wins).
- Decimal floats: size and alignment 4/8/16 everywhere. Literals keep their
  digits (`const<d32>(1.5)`) and never fold. Mixing decimal and binary floats is
  rejected (C23 6.3.1.8); integers convert to the decimal format; casts between
  the families are `float_convert`.
- Float constants keep exact bits. f32/f64 print as round-trippable decimals
  (signed zero included); other formats print via `rustc_apfloat`; NaNs print as
  hex bits in every format.

### Integer type limits

- `_Maxof(T)` / `_Minof(T)` require a complete integer type, including `bool`,
  enums, and `_BitInt`. Results have the unqualified, non-atomic operand type
  without integer promotion.
- The checker records the resolved constant per expression; constant evaluation
  and lowering read that fact. Signed limits are `-(1 << (width - 1))` and
  `(1 << (width - 1)) - 1`; unsigned limits are `0` and `(1 << width) - 1`;
  `bool` limits are `false` and `true`.
- Target layout determines plain-char signedness and standard integer widths;
  enum limits use the underlying type. Arbitrary supported `_BitInt` widths use
  arbitrary-precision integers.
- Operands are unevaluated; ordinary arithmetic around the limit stays
  structured in IR. These operators are integer constant expressions, including
  zero-valued null pointer constants.

### Integer literals

- Candidate order is standard- and target-dependent; `select_integer_candidate`
  is the single selection point, shared with validation and with the literal
  warnings in [diagnostic-severity](../diagnostic-severity.md).
- `StandardFeatures::integer_literal_rules` (`Standard`, `Gcc`, `Msvc`) picks
  the flavor's rules on top of the standard's.
- C90 decimal order (C89 with `long_long_type = Extension`, and MSVC in every
  mode): an unsuffixed or `l` decimal becomes `unsigned long` before
  `long long`, and `unsigned long long` after it. C99 reaches `long long`
  first. They differ only on ILP32 and LLP64.
- A decimal that fits no signed type: clang and MSVC flavors take the unsigned
  form of the widest rank. Under gcc rules C89 does too; C99 takes gcc's
  widest type, signed unless `u`-suffixed (`__int128` on 64-bit, else
  `long long`, so `18446744073709551615` is `long long` -1 on i686 in C99).
- MSVC keeps a non-`u` `ll` literal `long long` in any radix, wrapping
  (`0x8000000000000000ll < 0`), and `#if` evaluates MSVC literals with the
  signedness of that type (`#if 0x80000000 - 0x80000001 > 0` holds).
- A literal wider than `long long` is truncated first, as cpplib does, with
  `integer-literal-too-large`; clang rejects these, so clang and gcc flavors
  take gcc's value. MSVC rejects them like cl (C2177).
- Microsoft suffixes `i8`/`i16`/`i32`/`i64` (optionally `u`, any case) skip
  candidate selection (`microsoft_literal`): the type is exactly the suffix
  type, the first rank of that width (`i8` is plain `char`, `ui8` is
  `unsigned char`). `StandardFeatures::microsoft_integer_literals` picks the
  rules. MSVC (`Wrapping`) wraps any value to the width, also in `#if`, where
  the wrapped value then promotes (`-1ui8 > 0` is false). Clang with Microsoft
  extensions (`Checked`) rejects values at or above 2^width, reinterprets the
  bits otherwise, and ignores the suffix width in `#if`; `i128` is clang-only,
  on 64-bit Windows targets. gcc and clang without Microsoft extensions lex
  these as invalid floating literals.

### Literal spellings

`Module::literal_spellings` maps a constant's `NodeId` to its
`LiteralSpelling` (side-table debt, [rule 7](../ir-spec.md#rules)): the source
token (`text`) and its parsed `LiteralKind`
(integer radix and suffix, character encoding, float radix and suffix, or
enumerator). It is source context, never semantics: the value is the constant's
`Number`.

- Covers function bodies and constant initializers. A literal that comes from a
  macro has the spelling in the macro body or argument.
- An unsuffixed decimal integer has no entry, since its value gives the
  spelling. Imaginary literals have none, because they are not one constant.
- A `case` label written as a literal keeps its entry through conversions and
  negation if the magnitude is unchanged. The token has no sign: `case -0x30` is
  `const<i32>(-48) [literal="0x30"]`. A computed label (`0x50 + 1`) has none.
- A reference to an enumerator has a `LiteralKind::Enumerator { ty, index }`
  entry, with the enumerator's name as `text`; `index` is its position in the
  enum type's `enumerators`. It covers expressions and case labels. Unlike a
  token, it stays through any conversion that const-fold folds, even one that
  changes the value; the reader compares the value with the enumerator's.
- An array size is folded to a number and has none.
- `--show-literals` prints an entry as `[literal="0x10"]`; default dumps do not.
- Fixture: `literal_spellings.c`, `enumerator_names.c` (slate).

### `_BitInt`

- Distinct from the standard integer of the same width; prints with a `b`
  suffix. On x86-64 `__int128` is `i128` (16/16) and `_BitInt(128)` is `i128b`
  (16/8). arm32 rejects `__int128` but accepts `_BitInt(128)`. Layout:
  `ScalarLayouts::bit_precise`. N <= 64 takes the smallest standard integer
  layout that holds it. N > 64 has clang's `BitIntMaxAlign`: 8 on x86-64 and
  arm32, 4 on i686, 16 on AArch64. Its size is the bytes rounded up to that
  alignment (`_BitInt(129)` is 24/8, 20/4, 32/16). clang caps AArch64 at 128
  bits; gcc does not. On i686 `-malign-double` makes 33..64 bits 8/8 (the `i64`
  layout) in both compilers; clang also raises the N > 64 alignment to 8
  (`_BitInt(65)` is 16/8, target fact `bit_precise_align = 8`), gcc keeps 4.
- GNU `__alignof__` on i686: gcc gives `_BitInt(33..64)` 8 like `long long`;
  clang never raises a bit-precise type above `_Alignof`
  (`clang|gcc/linux/i686/bitint_layout.c`).
- Rules apply in every standard mode: clang and gcc accept `_BitInt` as an
  extension before C23 with identical results.
- `wb`/`uwb` literals take the narrowest fitting width (`1wb` is `i2b`, `0uwb`
  is `u1b`, `0xffwb` is `i9b`); radix never makes them unsigned. Above 65535
  bits is an error.
- Exempt from integer promotions and default argument promotions:
  `_BitInt(8) + _BitInt(8)` stays `i8b`, and a variadic `_BitInt(8)` passes as
  `i8b`.
- At equal width the bit-precise type ranks below the standard one:
  `_BitInt(32) + int` is `int`; `_BitInt(40) + int` is `i40b`. The `i32b`↔`i32`
  change still emits an exact `reinterpret`.
- Fixtures: `ir_bitint_literals.c`, `ir_bitint_conversions.c` (clang 22 and gcc
  16 agree; MSVC has no `_BitInt`).

## Tags

- Tag identity is per scope, not per name. A block-scope `struct Local` in two
  functions is two `TypeId`s. A bare `struct S;` declares a new incomplete tag
  in the current scope (C11 6.7.2.3p8), hiding an outer one. A forward
  declaration plus a definition in the same scope completes one tag
  (`ir_tag_scopes.c`). A block-scope `enum E : T;` also shadows.
- Redefinition in the same scope is an error, except C23 compatible
  redefinitions (same members), which reuse the first definition
  (`compatible_tag_redefinitions`).
- Block-scope typedefs follow the `TypeResolver` scope stack; aliases stay in
  the module's flat type table.

## Enums

- Enumerators enter scope as soon as their value is known, so a later one sees
  an earlier one with its type (`enum { A = 1, B = sizeof(A) }`).
- While the enum is open (C23 6.7.2.2, applied by gcc and clang in every mode):
  `int` when the value fits, else the promoted type of its expression; an
  implicit `previous + 1` keeps the previous type and widens within its
  signedness on overflow (`INT_MAX, B` makes `B` a `long`).
- Fixed underlying type: every constant has the enum type (the fixed type before
  C23), must fit, and the enum is complete before its first enumerator.
- Underlying type without a fixed one: from the value range; signed if any value
  is negative, first of `int`, `long`, `long long` that fits (`enum { A, B }` is
  `u32`, `{ A = -1, B = 1ll << 40 }` is `i64`). `__attribute__((packed))` on the
  definition (after `enum` or after `}`) tries `char` and `short` first, so
  `{ A = 200 }` is `u8` and `{ A = -1, B = 200 }` is `i16`; enumerators stay
  `int`. On a later `enum E __attribute__((packed));` it does nothing
  (`ir_packed_enum.c`).
- `__attribute__((mode(M)))` on the definition replaces the underlying type and
  wins over `packed`; the flavors differ (`ir_enum_machine_mode.c`):
  - clang applies the mode to `int`, or to the fixed type if there is one, so
    `{ A } mode(QI)` is `i8`. Values may overflow it. If any value does not fit
    `int`, every enumerator takes the enum type, and clang wraps its value to
    that width (`{ A = 300, B = 0x80000000u } mode(QI)` gives 44 and 0).
  - gcc applies it to the type picked from the values, so `{ A } mode(QI)` is
    `u8`. It rejects values that don't fit ("specified mode too small for
    enumerated values") and ignores mode on a fixed type.
- Enumerator type after the enum closes (clang): `int` if no fixed type and
  every value fits `int`; otherwise the underlying type before C23 and the enum
  type from C23 (`enumerators_have_enum_type`). Known gap: clang keeps a C23
  enumerator at its own type when it equals the underlying type
  (`enum P { P0 = 0x80000000 }` stays `unsigned int`); we use the enum type.
- Enum values cross into arithmetic through `enum_to_int` and back into storage
  through `int_to_enum`, typedef chains included (`ir_enum_typing_c89.c`,
  `..._c23.c`).
- Values beyond `int`, a fixed type, and a trailing comma are only extension
  warnings before C23, so no mode rejects them.
- Enum storage keeps size and alignment separately, so alignment attributes
  don't change the underlying integer type.

## Records

- Fields keep source order and names; unnamed members and zero-width bit-fields
  stay in the list; anonymous members print `<anonymous>`.
- Layout records size, alignment, one byte offset per field, bit offsets for
  bit-fields, and byte extents of bit-field storage units.
- `underaligned` marks each non-bit-field member whose offset is not a
  multiple of its type's alignment, or whose type's alignment exceeds the
  record's final alignment: `packed`, `#pragma pack(n)` below the type's
  alignment, or a typedef with a reduced `aligned`. `struct { double a; }
  __attribute__((packed, aligned))` marks nothing, since `a` sits at offset 0
  of a 16-aligned record. An unmarked member is aligned for its type whenever
  its record is, so an aligned reference may be formed along a path of
  unmarked members. Lowering packs a record exactly when a member is
  underaligned; any other Rust/C mismatch is an invalid-IR error. x87 `long
  double` lowers to a per-unit `LongDouble` aligned to the target's C
  alignment (8 under clang `-malign-double` on x86_64), so it never forces
  packing.
  `tools/check_record_layout.py` diffs each target's layout fixture against
  clang's record-layout dump.
- ARM lets zero-width bit-fields raise record alignment, packed records
  included; x86 does not. The same target rule
  (`zero_width_bitfield_aligns_record`) applies to unnamed bit-fields of any
  width: on x86 they never raise record alignment (`struct { char c; int : 4; }`
  is size 2, align 1), on ARM their type does, and a packed one under
  `#pragma pack(n)` raises it to `min(natural, n)` like a named one.
- A union bit-field occupies its width rounded up to bytes, not its storage
  unit; record alignment pads the size from there (`union { int : 1; }` is size
  1 on x86, `#pragma pack(1) union { int x : 20; }` is size 3).
- A bit-field starts at the current bit unless `offset % align + width > size`
  (bits of its declared type's natural alignment and size), in which case it
  moves to the next `align` boundary. This is the clang and gcc rule. It differs
  from "never cross a `size` boundary" when size exceeds alignment:
  `long long b : 40` at bit 40 stays put on i686, and `_BitInt(N > 64)` fields
  pack across 64-bit words.
- A trailing flexible array member (or, GNU, an incomplete array anywhere in a
  union) has size 0 and the element's alignment. Its initialized extent lives on
  the initializer ([initialization](initialization.md#flexible-array-members)).

### Variably modified members

GNU C (gcc flavor only) accepts a block-scope record whose member is a VLA
(`struct { int h; char a[n]; } x;`). clang rejects it ("fields must have a
constant size"), and so does the clang flavor.

- Only a trailing array member of a struct, or the only member of a union, is
  supported; it may be a VLA or a fixed array of one (`int ar[1][i]` is
  `array<vla<i32, %e>, 1>`). Any other variably modified member, and a member or
  array element whose type is such a record, is `not implemented`.
- The member's bounds are captured as `size_t` temporaries where the record is
  defined (its declaration, or the type name of a cast or `sizeof`), not where
  an object is declared: in `struct D { double d[n]; }; n++; struct D v;` the
  extent is the old `n`. The checker resolves the member as `vla<T, *>`;
  lowering rebinds it to the captured extent when it reaches the definition. The
  field's type in the type table names that function-local extent, like a VLA
  typedef.
- Layout treats the member like a flexible array: size 0, the innermost
  element's alignment, so every offset stays constant. `size` and `align`
  exclude the runtime tail.
- `sizeof` is runtime: `(offset + sizeof(member) + align - 1) / align * align`,
  with `sizeof(member)` the product of its extents and element size
  (`variable_length_array_type_names.c`'s `capture` rules apply to type names).
  It is never an integer constant expression.
- A value of such a record (a read, an assignment, passing it by value) is
  `not implemented`; only places are supported: member access, address-of, and
  memory operands.
- Fixtures: `gcc/linux/x86_64/vla-record-members.c`,
  `vla-record-member-not-trailing.c`, `vla-record-value.c`.

### Alignment

- `packed`, `aligned`, and `_Alignas` apply, including local field alignment.
- An aligned typedef stays structural
  (`typedef int A __attribute__((aligned(16)))` is still `i32`). Its alignment
  lives on the sema `Typedef` C type and reaches the IR only where alignment is
  already recorded: field placement, `align_of` constants, and `[align=N]` on
  globals and locals. Unlike a declaration-site request it replaces natural
  alignment and may lower it; the outermost aligned typedef in a chain wins,
  arrays inherit it from their element, `_Atomic` drops it, and an array whose
  element size isn't a multiple of it is rejected. When the typedef lowers a
  type's natural alignment, a place reached through a pointer to it, and every
  read or write of that place, carries `align=N` (`read<i32, align=1>`);
  `Access::align` is `None` otherwise. MSVC `__unaligned` on the accessed type
  (`__unaligned int *p`, `*p`) sets `align=1` the same way, unless the type is
  already align 1 (`ms-unaligned-access.c`). So does a place whose address
  is computed from an underaligned record member (`x->a[i]` in a packed record),
  so the fact survives when the address is spilled to a temporary
  (`TypeResolver::pointed_alignment`).
- `aligned` in a type name's specifiers
  (`_Alignof(__attribute__((aligned(16))) char)`, casts, `sizeof`, `typeof`,
  `_Generic`, compound literals) is flavor-dependent. gcc makes the whole type
  name an anonymous aligned typedef (`Elaborator::resolve_type_name`), pointer
  and array declarators included:
  `_Alignof(__attribute__((aligned(16))) char *)` is 16, and it may lower
  alignment (`aligned(2) int` is 2). clang and msvc ignore it with
  `-Wignored-attributes`, emitted once per attribute by the checker.
  Declarator-position `aligned` in a type name is not handled.
- x86-64 psABI large arrays (Linux, Darwin, Windows): a declared array object of
  at least 16 bytes is 16-aligned (globals, `extern`s, static and automatic
  locals, inferred lengths). A declaration-site `aligned` or `_Alignas`
  suppresses it; a typedef's alignment does not. Not applied to records,
  incomplete arrays, VLAs, string literals, or compound literals. It is
  observable across units (clang emits `align 16` on `extern char x[32]`), so
  Rust must honor it. gcc's extra speed over-alignment is not modeled.

### `#pragma pack` and `ms_struct`

- `#pragma pack(N)` caps field alignment:
  `min(max(natural_or_packed, aligned_attr), N)`. It caps a field's `aligned`,
  not the record's, so `pack(1)` plus a record `aligned(16)` is a 16-aligned
  record of packed fields. A pack that isn't a small power of two is diagnosed
  and ignored (the previous value stays). While any pack is active, bit-fields
  stop padding to avoid straddling a unit, as `packed` does. A named packed
  bit-field under a pack still raises record alignment to `min(natural, N)` (gcc
  and clang agree; `pragma_pack_packed_bit_fields.c`).
- `-fpack-struct=N` seeds the pack, and `pack()` restores it; gcc's bare
  `-fpack-struct` makes every record `packed`
  ([compiler-flags](../compiler-flags.md)).
- `ms_struct` bit-field rules apply with `__attribute__((ms_struct))`, or under
  `#pragma ms_struct on` or `-mms-bitfields` without `gcc_struct`:
  - each bit-field allocates a whole unit of its declared type, aligned to its
    size; later same-size bit-fields fill it until one doesn't fit;
  - a non-bit-field after bit-fields starts after the whole unit;
  - a zero-width bit-field is ignored after a non-bit-field, and after a
    bit-field it ends the unit and raises record alignment to its size;
  - `packed` drops nonzero-width bit-field alignment to 1, `#pragma pack` caps it;
  - in a union, bit-fields have alignment 1 and occupy their full size;
  - scalar fields (not enums, complex, `_BitInt`, `_Atomic`) align to their size
    (i686 `long long` becomes 8); a non-power-of-two scalar such as i686
    `long double` is an error, as in clang.
  - Oracle: clang's ItaniumRecordLayoutBuilder `IsMsStruct` path.
- An `aligned` on a bit-field moves it to that boundary even when it would fit in
  the current unit, unless a smaller pack is active
  (`bit_field_explicit_alignment.c`).
- The gcc flavor doesn't use the rules above. `sema/gcc_layout.rs` ports gcc's
  stor-layout.cc (`place_field`, `place_union_field`). Differences that show:
  - `ms_struct` union bit-fields raise alignment to their type's and take only
    their own bytes; i686 `long double` is accepted;
  - i686 `long long`, `double` and integer-mode records of 8 bytes or less
    without a user alignment align to 8 as types and 4 as fields. `ms_struct`
    reads the type alignment, `_Alignof` reports the field one;
  - `-fpack-struct=N` caps zero-width bit-fields, `#pragma pack` doesn't.

### Scalar storage order

gcc only: `__attribute__((scalar_storage_order("big-endian"|"little-endian")))`
on a record definition, or `#pragma scalar_storage_order
big-endian|little-endian|default` before it (the attribute wins).

- `RecordLayout::reverse_order` (printed `order=big`) is set only when the order
  differs from the target's. A record in the target's own order is an ordinary
  record.
- `ReverseOrder::Members` (`order=big`) reverses scalar members and bit-fields.
  `ReverseOrder::BitFields` (`bit_order=big`) reverses bit-fields only: the
  `storage-order` pass sets it once the other swaps are explicit `bswap`s.
- The fact is on the record, not on places or fields. A consumer that touches
  memory derives it from the place: `fieldN`, `bitfieldN`, their `real`/`imag`
  parts, and elements reached through `array_decay` of an array member, at any
  depth.
- It covers integers, `bool`, enums, `_BitInt`, floats, and each complex part.
  Pointers, vectors, and nested records keep their own order.
- `offsets`, `bit_offsets`, `bit_units`, and field alignment do not change. In a
  reverse-order record `bit_offsets` and a place's `bits` count from the most
  significant bit of the first byte when `order=big`, and from the least
  significant when `order=little`.
- Values and initializers are in value order: `field0 = const<i32>(1)` is 1.
- Match gcc except where its result is a bug. Two known ones, measured on 16.2.1
  at `-O0` to `-O2`, are not reproduced: a wide string literal initializing an
  array member is stored unswapped, so `u"a"` reads back as `0x6100`
  ([PR 129277](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=129277)); and a
  static initializer swaps the elements of a vector member, so 1 reads back as
  `0x1000000`, while run-time stores do not.
- `slate-analysis` makes each swap an explicit `bswap<T>`
  ([storage-order](../slate-analysis.md#storage-order)). Sema never emits
  `bswap`.
- Taking the address of a scalar member or element is an error, so no
  `addr_of` names reverse-order storage. An array member still decays; gcc warns,
  and an access through the resulting pointer is not swapped.
- Limits: gcc leaves some accesses written as pointer arithmetic on the member
  unswapped (`*(s.a + i)` but not `s.a[i]`), with the same warning. The IR does
  not tell the two apart. `typeof(s.a)` drops the order that gcc keeps.
- Fixtures: `gcc/linux/x86_64/scalar_storage_order*.c`.

### Microsoft record layout

Every `*-windows-msvc` triple uses clang's `MicrosoftRecordLayoutBuilder`, under
both clang and MSVC flavors, and `ms_struct`/`gcc_struct` make no difference.
Differences from Itanium and `ms_struct`:

- Bit-fields share a unit only when their declared types have the same size and
  the next fits (`struct { char a : 4; int b : 4; }` is 8 bytes). In a union
  they take their type's size but don't raise alignment (`union { int a : 3; }`
  is 4/1).
- A zero-width bit-field matters only right after a non-zero-width one: it
  rounds to its type's alignment and raises record alignment. Elsewhere it is
  ignored (`struct { char a; int : 0; char b; }` is 2 bytes).
- Record `packed` acts like `#pragma pack(1)`, bit-fields included. A
  `#pragma pack` wider than a pointer is ignored.
- Required alignment (field `aligned`/`__declspec(align)`/`_Alignas`, an aligned
  typedef, or a nested record's own) is not capped by pack. On a bit-field it
  raises that field's alignment. It is recorded as `required_align`, which the
  Win32 argument ABI reads.
- A record with no storage (empty, only zero-width bit-fields, only zero-length
  or flexible arrays) is 4 bytes, or its alignment if required alignment is at
  least 4.
- Oracle: `clang -Xclang -fdump-record-layouts` per triple, cross-checked with
  `tools/cl.exe` (`{clang,msvc}/windows/*/ms_record_layout.c`).

## Deduced and derived declarator types

- Declarator derivation visits prefix pointers and arrays before suffix function
  and array forms: `int *f(void)` is `fn() -> ptr<i32>`, `int *a[3]` is
  `array<ptr<i32>, 3>`, and grouped `int (*f)(int)` wraps the suffix type in the
  grouped core.
- `typeof`/`typeof_unqual` resolve in sema for types and expressions. Expression
  operands keep array and function types, emit nothing, and roll back temporary
  bindings and string globals, except that a variably modified operand with
  effects is evaluated (C23 6.7.3.6) as a synthetic temporary:
  `typeof(++i, (int (*)[i])a) q` increments `i` and gives `ptr<vla<i32, %i>>`.
  `typeof_unqual` drops outer qualifiers including `_Atomic`, keeping pointee
  ones (`ir_typeof.c`, `ir_typeof_qualifiers.c`).
- `__auto_type` and C23 `auto` resolve entirely in sema through the typeof path;
  the IR sees only the deduced type.
  - The deduced type is the initializer's lvalue-converted type (arrays and
    functions decay; `const`, `volatile`, `restrict` dropped) plus the specifier
    qualifiers. `_Atomic` is kept under clang, dropped under gcc.
  - Pattern declarators as in clang: `auto *p = cip` deduces `const int`;
    `auto (*fp)(int) = g` must match exactly; a top-level array is an error.
  - Several declarators must deduce the same type. gcc flavor: one plain
    identifier only.
  - Errors: no initializer, a braced one, `typedef`, `void`, and the name in its
    own initializer. A bit-field initializer is an error, except C23 `auto`
    under gcc, which deduces the bit-field's declared type (`int` or `unsigned`
    here), the same type `_Generic` and `typeof` see (`gcc-dg/c23-auto-1.c`).
  - `auto n = nullptr` deduces `nullptr_t`; `auto *p = nullptr` is rejected as
    in clang (`c23_auto_inference.c`, `gcc_auto_inference.c`).
