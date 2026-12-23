# Calls, ABI signatures, and calling conventions

<!-- toc -->
- [Calls](#calls)
- [ABI signatures](#abi-signatures)
  - [`native_c` means trust rustc](#native_c-means-trust-rustc)
  - [`x86_win32`](#x86_win32)
  - [`x86_cdecl` with
    `-freg-struct-return`](#x86_cdecl-with--freg-struct-return)
  - [x86-64 `vectorcall`](#x86-64-vectorcall)
  - [i686 `vectorcall`](#i686-vectorcall)
  - [Vectors](#vectors)
  - [Transparent unions](#transparent-unions)
- [Calling conventions](#calling-conventions)
- [Targets](#targets)
<!-- /toc -->

Part of the [IR spec](../ir-spec.md). Printed forms are in the
[grammar](../ir-grammar.md#abi-signatures); builtin calls in
[builtins](builtins.md).

## Calls

- A call names its callee by binding (`call<T>(%3, ...)`) when it resolves to a
  function or function-like builtin, or by pointer value
  (`call<T>(read<ptr<fn(..)>>(%7), ...)`). `*f` on a designator is the
  designator, so `(*fp)(x)` lowers like `fp(x)` and `(*f)(x)` stays direct
  (`ir_indirect_calls.c`).
- Each call carries the signature resolved at its own site,
  `signature=fn(...) -> T`, keeping prototype, variadic, and unprototyped
  distinctions even if a later redeclaration changes them
  (`ir_call_signatures.c`). `--compact-ir` hides it.
- Arguments carry explicit conversions (`reason=arg`); variadic arguments take
  the default promotions (`reason=vararg`). Parameter arrays and functions
  adjust to pointers.

## ABI signatures

Function declarations and calls carry an `AbiSignature` resolved from the target
ISA and ABI environment: the calling convention and a pass shape per argument
and result. Source types are never replaced with hidden pointers or registers.
Calls keep their own because an indirect or variadic call can differ from the
callee.

| Pass              | Meaning                                                                                |
| ----------------- | -------------------------------------------------------------------------------------- |
| `scalar`          | implicit in the default dump                                                           |
| `native_c`        | rustc's `extern "C"` already passes the obvious `repr(C)` stand-in like the C compiler |
| `direct`          | a vector passed in registers as its own type                                           |
| `coerce<...>`     | direct value pieces                                                                    |
| `arm_vfp_stack<unused=N>` | packed ARM32 half aggregate on the stack with N unused single-precision registers |
| `byval` / `byref` | copied memory argument / indirect argument                                             |
| `sret`            | indirect result                                                                        |

- A declaration may name a record incomplete at that point; its ABI is computed
  at the end of the unit. A record never completed prints `[abi=incomplete]`
  (`Function::abi` is `None`). Only a definition or call with an incomplete type
  is ill-formed.
- ARM32 hard-float comes from the resolved float ABI (triple default or
  `-mfloat-abi`); hard-float variadic signatures use base AAPCS, as rustc does.
  An unprototyped declaration such as `double f();` keeps hard-float AAPCS.
  Slate declares it with zero fixed arguments and calls it directly for `f()`.
  For `f(x)`, Slate casts the address to a fixed function pointer using the
  promoted argument types and the call site's ABI passes. This keeps floating
  arguments and results in VFP registers
  (`fixtures.bidirectional/unprototyped_hard_float`).
  Slate translates only the triple's own float ABI, since rustc builds
  `gnueabihf` hard-float and `gnueabi` soft-float: `-mfloat-abi=soft|softfp` or
  `-msoft-float` on `gnueabihf`, and `-mfloat-abi=hard` on `gnueabi`, reject the
  unit (`frontend::Error::FloatAbiMismatch`). Native toolchains refuse to link
  such objects with the triple's libraries anyway (`ld: ... uses VFP register
  arguments, ... does not`).
  Fixtures: `ir_call_abi.c` and per-target `abi_target.c`.

### `native_c` means trust rustc

The signature is a label for Slate, not a lowering. rustc computes coerce, sret,
and byval from a `repr(C)` layout the way clang does, so a record or complex is
`native_c` whenever the obvious stand-in (same size and alignment, stable Rust
field types, `[T; 0]` for zero-length or flexible arrays, a same-size integer
for float formats stable Rust lacks) passes like the C compiler. An explicit
shape means rustc diverges and Slate needs a boundary conversion, or a C shim
when the shape names `f16`/`f80`. Scalars, vectors, and `void` keep their own
forms; `__int128` on `win64` is `scalar`.

Divergences found by diffing `rustc --emit=llvm-ir` (`#![no_core]`) against
`clang -emit-llvm` and gcc asm. Everything else (flat, nested, packed,
over-aligned, bit-field, union, and array records; i686 records; `x86_win32`
over-aligned; `win64` records) agrees:

| Case                                                                                        | Conventions                                                                      | Explicit shape                                           |
| ------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------- | -------------------------------------------------------- |
| `_Atomic` record/complex, clang and msvc flavors                                            | `sysv64`, `x86_cdecl`, `x86_win32`, `aapcs64`, `win_arm64`, `aapcs32_hard_float` | memory, integer, or non-HFA form of the qualified layout |
| record containing a non-zero-length `_Atomic` field, clang (and non-gcc for HFA)            | `sysv64`, `aapcs64`, `win_arm64`, `aapcs32_hard_float`                           | `byval`/`sret` on `sysv64`; non-HFA on AAPCS             |
| flexible array member, also through a record member, clang and msvc (gcc agrees with rustc) | `sysv64` (≤ 16 bytes), `win64` (1/2/4/8 bytes)                                   | `byval`/`byref` + `sret`                                 |
| zero-length or flexible array in an otherwise homogeneous float record                      | `aapcs64`, `win_arm64`, `aapcs32_hard_float`                                     | integer pieces or indirect result                        |
| zero-length array that starts inside an eightbyte, or at a misaligned offset                | `sysv64`                                                                         | SysV eightbyte classes, or `byval`/`sret`                |
| `__bf16`, `long double` members setting the register class                                  | `sysv64`                                                                         | SysV eightbyte classes                                   |
| `_Float16`, `__bf16`, `long double`, `__float128` members setting the register class        | `aapcs64`, `win_arm64`                                                           | HFA                                                      |
| record whose members and own alignment fall on different sides of 8                         | `aapcs32`, `aapcs32_hard_float`                                                  | `coerce<i32, ...>` or `coerce<i64, ...>`                 |
| complex with such a component                                                               | `sysv64`, `aapcs64`, `win_arm64`                                                 | same                                                     |
| GNU empty record result                                                                     | `x86_cdecl`                                                                      | `sret`                                                   |
| zero-size record result                                                                     | `win64`                                                                          | `sret`, or `void` in the gcc flavor                      |
| empty record result, clang flavor only                                                      | `x86_win32`                                                                      | `void`                                                   |
| register-sized record result clang returns in memory (`char[3]`, `_BitInt`, flexible array) | `x86_win32`                                                                      | `sret`                                                   |
| union ≤ 16 bytes whose 32/64-bit members' sizes add up to its size, clang flavor            | `x86_cdecl`, `x86_win32`                                                         | `coerce<...>` of the widest member alone                 |
| complex result ≤ 8 bytes (gcc agrees)                                                       | `x86_cdecl`                                                                      | `coerce<i16/i32/i64>`                                    |
| homogeneous float record, `_Complex float`/`double`                                         | `aapcs32_hard_float` on Windows                                                  | `coerce<fN...>`                                          |
| homogeneous float record or complex float, variadic                                         | `win_arm64`                                                                      | integer pieces, `byref` above 16 bytes                   |

- The check classifies twice, over the C types and over the Rust stand-ins, and
  prints `native_c` when they agree. On `sysv64` that is a full eightbyte
  classifier (INTEGER/SSE/SSEUP/X87/X87UP/MEMORY, unaligned members and X87
  arguments to memory). An SSE eightbyte of 16-bit floats prints as clang's
  vectors (`pair<f16>` = `<2 x half>`). A divergent record with a vector member
  stays `native_c`. HFA bases: every binary float on AArch64, only `f32`/`f64`
  on ARM32; GNU zero-size empty records are skipped.
- The Rust side must describe the record as Slate lowers it. When a record needs
  both `packed` and `align`, its members become byte arrays, which rustc sees as
  aligned integers, while C sends the unaligned member to memory
  (`RecordLayout::needs_byte_members`, `LeafView::RustErased`).
- Fixtures: `tests/fixtures/*/*/*/abi_rust_divergence.c`.
- On `sysv64`, gcc gives a zero-length array the class of its element unless it
  starts at a multiple of 8, so `struct { float a; int b[0]; float c; }` is
  passed in `rdi`. A misaligned element, or one that ends past the second
  eightbyte, sends the record to memory. clang ignores the array unless its
  offset is misaligned for the element, which sends the record to memory
  (`sysv_unsized_class`, bidirectional `sysv_zero_length_members`).
- Lowering of `sysv64` records: `byval`/`sret` becomes
  `slate_support::SysvMemory{align}<[u8; size - 3]>`, a same-size wrapper
  around a packed `(u8, u16, [u8; N])`. rustc sends an unaligned non-ZST member
  to MEMORY, so the stand-in passes byval/sret like clang. Definitions and
  extern declarations spell the stand-in in their signatures, and a definition
  rebinds the C record on entry. Calls transmute the arguments and result, and
  an indirect call transmutes the fn pointer. A function address transmutes
  from the stand-in signature, because fn-pointer types keep the C record.
  Every site decides from the IR signature, so the Rust spellings agree.
  A `coerce<...>` record of alignment 8 or less uses `u64` for an integer
  eightbyte and `f64` for a float one, alone or in `slate_support::Chunks2`
  (`sysv_chunks`, bidirectional `sysv_half_records`). Any other `coerce<...>`,
  `byref`, and 1–2 byte memory records have no stand-in, and are a
  `Construct::Function` barrier on an extern declaration, an indirect call, a
  function address, and a non-internal definition
  (`crates/slate/src/frontend/lowerer/abi_boundary.rs`, dylink
  `abi_flexible_array`).
- On `x86_cdecl`, a zero-size `sret` result uses the same boundary conversions
  with `slate_support::EmptyReturn`, a 3-byte `repr(C)` union. rustc drops
  zero-size results, but passes the union through `sret`, so the callee pops
  the pointer like C. C callers reserve no bytes for the result, so lowering
  always builds it as `EmptyReturn { empty: .. }`, which stores nothing. Never
  build it with `zeroed()` or a transmute from bytes (bidirectional
  `empty_record_return`). Calls through `long double` C shims use the same
  stand-in, with the shim tag `m0a<align>`.
- `coerce` on `x86_cdecl` and `x86_win32` uses one scalar of the same size as the
  chunks. When clang passes less than the whole union, `slate_support::to_chunk`
  drops the unpassed bytes and `from_chunk` zeroes them
  (bidirectional `i686_expanded_union`).
- A zero-size `win64` result uses `EmptyReturn` for `sret` and `()` for gcc's
  `void`. Never declare a zero-size result on `extern "win64"`: rustc crashes on
  the call (rust-lang/rust#164207, bidirectional `ms_abi_empty_record`).
- On `aapcs32_hard_float`, `aapcs64` and `win_arm64`, a record with integer-only
  `coerce`, `byref` or `sret` uses the same boundary conversions. The stand-in is a
  `slate_support::ArmRecord` wrapping an integer array that matches the
  record's size and alignment. This keeps rustc from treating records with
  flexible or zero-length arrays as homogeneous floating-point aggregates.
  A record marked `native_c` keeps its Rust type.
- On ARM32 hard-float, Clang passes records of one to four `_Float16` members
  in integer words and returns them in a core register up to four bytes or by
  `sret` above that. Rust treats these records as homogeneous. Five or more
  members exceed the homogeneous aggregate limit for both compilers.
- GCC uses one VFP single register per half in homogeneous arguments. When a
  group cannot fit, GCC places the original record bytes on the stack. Rust
  would spill a whole word per half. `arm_vfp_stack<unused=N>` records the
  unallocated slots at that point. Lowering fills those slots with dummy
  floats so the replacement argument spills too, then passes the bits in
  one or two 32-bit float slots. A three-half record needs two padding bytes.
- GCC 16.2 on ARMv7 returns a two-to-four-half record through s0 alone.
  For this result, `coerce<f16>` selects the last half on return and repeats
  that half across the record at the call site. This reproduces a lossy GCC
  behavior observed with separate translation units at -O0 and -O2.
  The source record layout stays unchanged.
  Fixtures include `arm_half_records` and `arm_gcc_half_records` in
  `crates/slate/tests/fixtures.bidirectional/`.

- AAPCS32 aligns a core argument to its members, not to the record:
  `TypeResolver::member_alignment` holds the largest member alignment before the
  record's own `aligned`. clang uses the declared type of an unpacked member.
  gcc also counts a bit-field at its declared type, even when it is packed.
  rustc uses the largest field alignment of the Rust type, which bit-field units
  and `aligned` members do not reproduce. A record stays `native_c` at 8 only
  when an ordinary field has that alignment (`aapcs32_member_chunks`).
- clang rounds an 8-aligned record up to whole `i64`s. gcc rounds only to words,
  so an odd word count prints `coerce<i32, ...>` plus the core registers or stack
  words gcc skips, as `skipped_registers=K before=I` (`arm_core_skips`,
  bidirectional `arm_gcc_argument_words`). It may repeat.
- A zero-size record takes no register, but gcc still rounds the next core
  register or stack word to a pair when its members are 8-aligned
  (`long long a[0]`). This also prints `skipped_registers`. clang ignores such an
  argument (bidirectional `arm_zero_size_arguments`).
- rustc puts each half of a `_Float16` record in the first free VFP register.
  gcc needs a consecutive run. When a run starts above a free register,
  `register_order=[0, unused, 1]` lists what each register run holds. Lowering puts
  those arguments first, in that order, with an `f32` dummy per `unused`
  (`ArmVfpRegisters::order`, bidirectional `arm_gcc_half_register_gap`). The
  reordering changes no core register or stack slot.
- gcc puts an underaligned `double` record on the stack at its own alignment
  once VFP registers run out. It prints `arm_vfp_stack` and passes as `f32`s.
- A record is homogeneous only without padding, so an over-aligned
  `struct { float a; }` goes in core registers.

### `x86_win32`

i686-pc-windows-msvc cdecl (clang's `X86_32ABIInfo` with `IsWin32StructABI`):

- A fixed non-record argument with `required_align` above 4 is `byref` (records
  get the same from rustc).
- The first three vector arguments are `direct`; later ones and any wider than
  64 bytes are `byref`.
- A record, union, or complex result of 1, 2, 4, or 8 bytes returns in registers
  only when every non-empty field is register-sized; rustc returns all of those
  in registers, so the rest are explicit `sret`. An empty record result is
  `void`.
- Fixture: `clang/windows/i686/abi_target.c`.

### `x86_cdecl` with `-freg-struct-return`

`-freg-struct-return` on i686 Linux sets `MachineCodegen.reg_struct_return`
(printed `machine [reg_struct_return]`), and slate builds the crate with
`-Zreg-struct-return -Cunsafe-allow-abi-mismatch=reg-struct-return`.

- C (clang and gcc): a record, union, or complex result of 1, 2, 4, or 8 bytes
  returns in registers only when every non-empty field is register-sized; a
  single `float`/`double` that fills the record returns in x87. gcc returns an
  empty record through `sret`, clang drops it.
- rustc: every 1/2/4/8-byte result returns in registers (a single float field
  that fills the record as `f32`/`f64`), a zero-size one is `void`.
- The result prints `native_c` when both agree. Otherwise it prints the C shape
  and slate rejects the function (`struct { char a[3]; char b; }`, gcc's empty
  record).
- `-mregparm=N` sets `MachineCodegen.regparm` (`regparm=N`) and slate passes
  `-Zregparm=N`. rustc diverges from gcc for `long long` and small record
  arguments (rust-lang/rust#145694) and for the `sret` pointer, so the
  signature spells those registers out ([calling conventions](#calling-conventions)).
- Fixtures: `{clang,gcc}/linux/i686/abi_convention_flags.c`,
  `fixtures.dylink/abi_reg_struct_return`,
  `fixtures.unsupported/i686/reg_struct_return_divergent.c`.

### x86-64 `vectorcall`

rustc's `extern "vectorcall"` uses win64 rules on both x86-64 OSes, with no HVA
registers: records of 1, 2, 4, or 8 bytes become integers, everything else is
`byref`/`sret` (an empty result is dropped), and `i128`/`f128` are `byref`. The
convention keeps `sysv64`/`win64` in the signature, but `native_c` on a
`vectorcall` signature means that win64 model agrees with the C compiler
(`AbiClassifier::x64_vectorcall_parts`):

- Linux: clang classifies with SysV, so records and complex print their full
  SysV shape (`coerce<i64, i32>`, `byval`, `sret`) unless it equals the win64
  one (`struct{int a,b}`, `struct{char a}`, a large `sret`). An empty record
  argument is `void`. `__int128` is `coerce<i64, i64>` and `__float128` is
  `coerce<f128>`.
- Windows: win64 shapes, except homogeneous vector aggregates as clang's
  `WinX86_64ABIInfo` finds them: one to four members of one base kind and size
  (a non-decimal, non-x87 float, or a 16/32/64-byte vector), complex counting as
  two, no bit-fields, zero-length arrays, or padding; empty record fields are
  skipped. An HVA result is `coerce<...>`. Arguments share six XMM registers in
  two passes: a float or vector argument in the first six positions takes one,
  then each HVA in order takes one register per member if enough remain
  (`coerce<f64, f64>`, `coerce<vector<f32, 4>, ...>`) and is `byref` otherwise.
- Not modelled: a SysV record of 16 bytes or less with a vector member stays
  `native_c` (the eightbyte classifier has no vector leaves).
- Fixtures: `clang/{linux,windows}/x86_64/abi_vectorcall.c`.

### i686 `vectorcall`

The convention stays `x86_win32`/`x86_cdecl`, and `native_c` on a `vectorcall`
signature means rustc's i686 `extern "vectorcall"` agrees with clang's
`X86_32ABIInfo` (`AbiClassifier::x86_vectorcall_parts`). Both compilers hand
LLVM float, double and vector arguments that LLVM assigns to XMM0-5 in order, so
those stay `scalar`/`direct`. Clang then differs:

- Six XMM registers are shared in two passes: every non-atomic float or
  16/32/64-byte vector argument takes one while any remain, regardless of
  position; then each HVA (as on x86-64 Windows, complex counting as two) takes
  one per member if enough remain (`coerce<f64, f64>`) and is `byref` otherwise.
  A vector argument left without a register is `byref` (rustc passes it on the
  stack). An HVA result is `coerce<...>` on both OSes.
- On Windows, a record with a required alignment above 4 is `byref`: clang puts
  the pointer in `ecx`/`edx`, rustc on the stack.
- Other shapes are the cdecl ones. Integer `inreg` assignment follows the
  `fastcall` rules (`register_order`, see
  [Calling conventions](#calling-conventions)). A homogeneous aggregate in XMM
  uses no integer register.
- Fixtures: `clang/{linux,windows}/i686/abi_vectorcall.c`.

### Vectors

Classification follows the effective x86 ISA (`TargetInfo.x86_isa`), the same
value that drives ISA predefines. On `sysv64` "> 16 bytes" means wider than the
widest vector register (16 baseline, 32 with AVX, 64 with AVX-512F): no wider is
`direct`, wider is `byval` (clang's `-Wpsabi`). `__attribute__((target("avx")))`
(or `avx512f`, or an `arch=` implying them) raises that width for the function's
own declaration or definition, and for calls made from inside it, as clang's
per-function AVX ABI does; it never lowers the translation-unit level. Calls to
builtin declarations ignore it.

| Convention               | < 8 bytes         | 8 bytes                  | 16 bytes | > 16 bytes                             |
| ------------------------ | ----------------- | ------------------------ | -------- | -------------------------------------- |
| `sysv64`                 | `coerce<iN>`      | `coerce<f64>`            | `direct` | arg `byval`, result `direct`           |
| `win64`                  | `direct`          | `direct`                 | `direct` | `direct`                               |
| `x86_cdecl` (clang)      | `direct`          | arg `coerce<i64>` if MMX | `direct` | `direct`                               |
| `x86_cdecl` (gcc)        | `direct`          | `coerce<vector<...>>`    | `direct` | `direct`                               |
| `x86_win32`              | `direct`          | `direct`                 | `direct` | arg `byref` past 64 bytes or 3 vectors |
| `aapcs64`/`win_arm64`    | arg `coerce<i32>` | `direct`                 | `direct` | arg `byref`, result `sret` (align 16)  |
| `aapcs32`(`_hard_float`) | arg `coerce<i32>` | `direct`                 | `direct` | arg `direct`, result `sret` (align 8)  |

- Results are `direct` where the table coerces only arguments.
- gcc corners: `vector<f64, 1>` is `byval<align=8>` on `sysv64` (result
  `direct`). On `x86_cdecl`, gcc passes and returns any 8-byte vector in MMX
  registers (`i64` under `-mno-mmx`), which rustc cannot do, so an exported or
  external signature with one is rejected.
- A vector wider than the enabled registers on `x86_cdecl` is split into
  register-size vectors by clang (`coerce<vector<f64, 2>, vector<f64, 2>>`), and
  goes in memory with gcc (`byval`, `sret`). Lowering rejects both. rustc would need
  AVX and would use one `ymm` register.
- rustc accepts vector records in an ARM32 C signature only with `neon` enabled.
  Its armv7 baseline has none, but both C compilers' baselines do, so a crate with
  such a record builds with `-Ctarget-feature=+neon` (`uses_neon_records`).
- On clang `x86_cdecl`, an 8-byte vector of lanes under 64 bits passes as `i64`,
  while `vector<i64, 1>` and float lanes pass directly.
- Fixtures: `ir_vector_abi.c`, `ir_vector_abi_avx.c`, `ir_vector_abi_avx512f.c`,
  and each target's `abi_target.c`.

### Transparent unions

A fixed `transparent_union` parameter keeps the union type but is classified
from its first member (`AbiClassifier::transparent_first_member`), as clang and
gcc do. A call argument that isn't the union converts silently to the first
member it matches (`Elaborator::transparent_member`) and lowers as
`aggregate<U, zero_fill=false>(fieldN = value)`. The attribute is dropped when
the first member is float or vector, or a member differs in size or needs more
alignment. Rust's `repr(C)` union doesn't pass like its first member in general,
but since the attribute requires every member to match the first in size and not
be float or vector, Slate's union classifies the same as the member on x86_64,
i686, aarch64 and armv7 (INTEGER class or a stack slot). The only remaining gap
is a `char`/`short` first member: clang marks it `signext`/`zeroext` and the
union is passed unextended, which only matters to an optimized clang callee
across an extern boundary (`transparent_union_call.c`).

## Calling conventions

- `__stdcall`, `__fastcall`, `__vectorcall`, `__thiscall` (keywords or GNU
  attributes) are part of the function type on 32-bit x86, and `__vectorcall` on
  x86-64 too. `CTypeKind::Function` and `ir::Type::Function` carry a `CallConv`
  (`fn stdcall(i32) -> i32`), and `AbiSignature.calling` repeats it, so a call
  keeps it in compact output. `__cdecl` is the default.
- On x86 and x86-64, `__regcall` and `__attribute__((regcall))` preserve
  `regcall` in function types and call signatures. Slate reports a lowering
  barrier because Rust has no corresponding `extern` ABI.
- Clang's `preserve_most`, `preserve_all` and `preserve_none` are function type
  conventions on x86-64 and AArch64 (`fn preserve_none(i32, i32) -> i32`), kept
  on variadic functions, and ignored on other targets. `preserve_most` and
  `preserve_all` pass arguments as the C convention does but make the callee
  save more registers, so Slate lowers a call to a native declaration as
  `extern "C-unwind"`. It rejects their definitions, whose native callers keep
  values in caller-saved registers across the call, and pointers to them, which
  can carry a translated function's address. `preserve_none` passes arguments
  in other registers (r12, r13, ... on x86-64), so Slate rejects it everywhere
  (`fixtures.dylink.unsupported/preserve_{none,all}_boundary`).
- On AArch64, `aarch64_vector_pcs` and `aarch64_sve_pcs` stay on function
  types and call signatures, including variadic ones. Native vector PCS callees
  preserve v8–v23 and SVE PCS callees preserve z8–z23 and p4–p15. Slate can
  call native declarations with the C ABI for ordinary arguments. As with
  `preserve_most`, it rejects definitions and function pointers because Rust
  cannot guarantee the extra register saves.
- `pcs("aapcs")` and `pcs("aapcs-vfp")` are function type conventions on 32-bit
  Arm off Windows (`fn aapcs(f32) -> f32`, `aapcs_vfp`), distinct from the
  default even where the registers match, and ignored on other targets. They
  select `AbiConvention::Aapcs32` and `Aapcs32HardFloat` (base AAPCS when
  variadic). Slate lowers `aapcs` to `extern "aapcs-unwind"`, and `aapcs_vfp`
  to `"C-unwind"` on `gnueabihf`, where rustc's C is the VFP variant; it rejects
  `aapcs_vfp` on soft-float triples (`fixtures/arm/calling_convention_pcs_aapcs.c`).
- Placement follows clang: a specifier or trailing attribute goes to the
  innermost function declarator (or a function typedef in the specifiers); one
  on a pointer or grouped declarator goes to the function type beneath. One on a
  return-type pointer with no function beneath (`const char *__stdcall f(int)`)
  goes to the function declarator that pointer is the return type of.
- Dropped as clang does: on variadic functions, the other three on x86-64, all
  four on other targets. On x86-64 an explicit `__stdcall`, `__fastcall` or
  `__thiscall` resolves to `cdecl` rather than nothing, so it overrides a `/Gv`
  default as cl.exe does.
- msvc `/Gr`, `/Gz`, `/Gv` (`TargetAbi::default_convention`) give every new
  function type without an explicit convention `fastcall`, `stdcall` or
  `vectorcall`: prototyped, K&R, unprototyped, typedef'd and implicitly declared
  functions alike. Variadic functions and functions named `main` or `wmain` stay
  `cdecl`. On x86-64 only `/Gv` applies.
- On a windows-msvc target, a function type declared without an explicit
  convention under the name `WinMain`, `wWinMain` or `DllMain` ignores `/G*`:
  `stdcall` on x86, `cdecl` elsewhere (so `cdecl`, not `vectorcall`, under
  x86-64 `/Gv`). This covers definitions and file- or block-scope declarations;
  parameters and pointers with these names keep the default, and variadic ones
  are `cdecl`. A typedef with one of these names gets it only in the msvc
  flavor; clang skips typedefs (`TypeResolver::default_convention`). A plain
  redeclaration does not inherit an earlier `__cdecl WinMain`, so the pair is a
  convention conflict, as cl.exe's C2373 is.
- `ms_abi` and `sysv_abi` resolve as clang's do: `ms_abi` is `cdecl` on Windows
  and `CallConv::Win64` elsewhere on x86-64 and AArch64; `sysv_abi` is `cdecl`
  off Windows and `CallConv::SysV64` on x86-64 Windows. Each is ignored on other
  targets. They select the `AbiSignature` convention (`win64`, `win_arm64` on
  AArch64, `sysv64`) and, unlike the x86 conventions, stay on variadic functions
  (`fn ms_abi(i32, ...) -> i32`). Slate lowers them to `extern "win64-unwind"` /
  `"sysv64-unwind"` on x86-64 and rejects what rustc cannot express: variadic
  definitions, `long double`, and `win64` on AArch64. Slate lowers the x86
  conventions to `extern "stdcall-unwind"`, `"fastcall-unwind"`,
  `"thiscall-unwind"` (i686) and `"vectorcall-unwind"` (x86-64 and i686) only
  where rustc passes the shapes like clang, and rejects the rest (no shims, no
  rustc work).
- `-mregparm=N` on 32-bit x86 puts `regparm=N` on every non-variadic `cdecl` or
  `stdcall` `AbiSignature` (`x86_cdecl regparm=3(scalar) -> scalar`): the first
  N integer-class registers (`eax`, `edx`, `ecx`) carry arguments as clang's
  `inreg` assigns them. gcc and clang both pass a variadic function's fixed
  arguments on the stack, so variadics get none. On non-variadic 32-bit x86
  cdecl and stdcall functions, `regparm(N)` overrides the translation unit
  default. A different count, including zero, travels in the function type
  as `CallConv::X86Regparm` and sets `AbiSignature.regparm`. Matching counts
  keep the ordinary convention. rustc sets `-Zregparm=N` for the whole crate,
  so a smaller override fills the registers C leaves unused with
  `skipped_registers` (bidirectional `regparm_override_registers`). Slate rejects
  a larger one: no Rust convention passes an argument in `eax`.
  See `clang/linux/i686/regparm_attribute.c`.
- gcc's `-msseregparm` on 32-bit x86 marks `sseregparm` on every signature
  whose `float`/`double` values move to XMM registers: the result always, the
  fixed parameters only when the function is not variadic (`long double` stays
  x87). rustc has no such convention, so slate rejects the definitions, called
  declarations and indirect calls that carry it; integer-only code is unaffected.
  `__attribute__((sseregparm))` does the same for one function type, as
  `CallConv::X86SseRegparm` around its base convention.
- `ecx` under i686 `thiscall`: rustc follows LLVM, which gives it to the first
  integer or pointer, including the pointer to a by-value record. clang first
  expands small records into their members, printed as `coerce<...>` with one
  Rust parameter per chunk. gcc prints `result_register` when `ecx` holds the
  hidden result pointer (returned in `eax`), and `skipped_registers=1 before=0`
  when a leading record or `long long` burns it and stays on the stack. It skips floats and records
  wrapping one float, which print as float chunks. Slate spells these as a
  leading `*mut u8` or dummy `u32` parameter (`AbiBoundary::slots`,
  bidirectional `thiscall_registers`).
- gcc aligns an i686 stack argument to 16 when it holds a `__float128`,
  `_Complex __float128` or 16-byte vector. clang and rustc align every record to
  4, whatever its own alignment. `gcc_x86_stacked` finds which arguments are on the
  stack, and `stack_padding=K before=I` adds `K` words before a record. They
  lower to `f32` parameters, which rustc never puts in `ecx` or a regparm
  register (bidirectional `i686_gcc_stack_alignment`).
- A `__float128` parameter of a callee-pop convention prints
  `coerce<f32, f32, f32, f32>` with explicit padding. LLVM's caller rounds the
  popped size up when an argument is 16-byte aligned, but its callee does not, so
  a plain `f128` drifts the stack pointer.
- A `__float128` result is in memory on `x86_cdecl`, so it takes `eax` under
  `-mregparm`.
- clang passes an i686 `_BitInt` wider than 64 bits as `byref`, a pointer to the
  caller's copy. Lowering passes `*mut u8` and reads the value on entry
  (`Conversion::Copied`). Under `-mregparm` clang subtracts the value's words from
  the register count but puts the pointer on the stack, so sema skips the registers
  that remain (bidirectional `i686_wide_bitint_regparm`). gcc passes the value.
- `regparm=N` uses the same slots, because rustc's `-Zregparm` only puts scalars
  of at most 32 bits in registers. `AbiClassifier::regparm_registers` counts
  registers as the compiler does:
  - a result returned in memory takes the first one (`result_register`);
  - a record, `long long` or complex value that fits prints
    `coerce<i32, ...>`, one Rust parameter per register;
  - the first argument that doesn't fit ends register passing.
    `skipped_registers=K before=I` adds `K` dummy `u32` parameters before
    argument `I`, so rustc puts it and the rest on the stack;
  - gcc skips floats, complex values, vectors and structs wrapping one of those.
    clang skips `float`, `double`, records of exactly one, vectors and
    flexible-array records, but counts complex values, and counts `_Float16` and
    `long double` without using the registers. It passes a counted `_Float16` in
    XMM, which slate rejects.
- C shims take no registers under `-Zregparm`: rustc exempts variadic
  signatures, so slate declares shims with `...` and the C side is
  `regparm(0)` (`exempt_shims_from_regparm`). An exported function that passes
  `long double` keeps its Rust signature, and a variadic `__slate_entry_*`
  wrapper takes the shim's call. Build the shims with the compiler the native
  objects use (`CC`), as gcc and clang assign registers differently.
- gcc's `-mabi=ms` on x86-64 Linux makes `win64` the default convention, so
  every signature without an explicit one, variadics and `main` included,
  prints `win64 ms_abi`. `sysv_abi` gives back the plain C convention.
- Types differing only in convention are incompatible. A redeclaration without
  one inherits it; adding or changing one is rejected (all three compilers).
- The convention is recorded, not modeled: stack cleanup,
  vectorcall XMM/HVA assignment, and decoration (`_f@8`, `@f@8`, `f@@8`) are
  left to rustc's `extern "stdcall"` etc. Pass shapes are the platform's cdecl
  ones, except `vectorcall` (see [x86-64 `vectorcall`](#x86-64-vectorcall) and
  [i686 `vectorcall`](#i686-vectorcall)).
- rustc matches clang for `stdcall` and `thiscall` (records, `sret`, decoration)
  but not for all `fastcall` registers. `ecx` and `edx` only ever hold integers
  of at most 32 bits; everything else is on the stack, but may use registers up:
  - clang: a `long long` uses none. Off Windows a record or complex value counts
    its words, and one that doesn't fit ends register passing. Only a one-word
    record clang expands really burns its register, and only if one is left;
  - gcc: a `long long` or record uses up its words and one that doesn't fit ends
    register passing. A result in memory takes `ecx` (`result_register`);
  - rustc: a `long long` uses two or ends register passing; records use none.
- Where C and rustc differ, `register_order=[1, unused]` lists what `ecx` and
  `edx` hold (`AbiClassifier::fastcall_registers`). Lowering passes those
  arguments first, with a `u32` dummy per `unused`, and the rest follow on the
  stack in order (bidirectional `fastcall_registers`). i686 `vectorcall` uses the
  same rules and slots.
- A `vectorcall` symbol ends in the argument size (`f@@12`) on Linux too. clang
  counts its own padding for a burned register, so a dummy there gives the same
  symbol. Any other dummy changes it, and Slate rejects those external functions
  (`bidirectional.unsupported/i686_vectorcall_register_pads`). An
  `export_name = "\x01f@@12"` is no way out: LTO drops the export.
- Fixtures: `clang/{windows,linux}/i686/calling_conventions.c`,
  `clang/linux/x86_64/calling_conventions_ignored.c`,
  `clang/{windows,linux}/x86_64/calling_convention_vectorcall.c`,
  `clang/linux/{x86_64,aarch64}/ms_abi_convention.c`,
  `clang/windows/x86_64/sysv_abi_convention.c`,
  `clang/linux/i686/ms_abi_ignored.c`,
  `msvc/windows/{i686,x86_64}/default_convention_*.c`,
  `error/msvc/windows/i686/default_convention_conflict.c`, slate
  `tests/fixtures/msvc/{i686,x86_64}/flag_msvc_*_default.c`, slate
  `tests/fixtures.library/ms_abi_calls`,
  `error/clang/.../calling_convention_*.c`.

## Targets

Target selection separates CPU family (`TargetFamily`), OS (`TargetOs`), and ABI
environment (`TargetEnvironment`) from compiler flavor; the triple never selects
the flavor. How to add one: [adding-a-target](../adding-a-target.md).

- Linux profiles use GNU, GNU EABI, or GNU EABI hard-float environments.
- `-m32` and `-m16` retarget x86_64 to i686 (`target_registry::arch_variant`).
  `-m16` also sets `TargetInfo::code16`, printed `code16;` in the target header:
  same types, layout, ABI and predefines as `-m32`, but the backend must emit
  16-bit real-mode encodings (gcc `.code16gcc`, clang's CODE16 triple). `-mx32`
  is rejected until it has a target.
- `Module.machine` (`MachineCodegen`, printed `machine [...]`) records the
  explicit code model, PIC/PIE level, red zone, cf-protection,
  `-mindirect-branch-cs-prefix`, `-mretpoline`, the stack protector level,
  whether a `-mstack-protector-guard*` option is present, and the
  `-fsanitize=address|kernel-address|thread` instrumentation; x86 ISA flags such as
  `-mretpoline-external-thunk`, `-mno-sse` and `-mno-80387` stay in
  `TargetInfo::isa`. Neither changes layout or ABI. Slate builds a crate whose
  units are all core-only and SSE-free for `x86_64-unknown-none` (64-bit) or a
  generated `i386-unknown-none.json` spec (`-m32`/`-m16`), with rustflags
  derived from these facts plus `-Zmerge-functions=disabled` (C compilers do not
  merge functions, and LLVM's merged bodies land in `.text..Lanon.*` sections
  that the kernel linker script does not place) and
  `-Zunstable-options -Cpanic=immediate-abort` (core's panic functions inline to
  `ud2`, so checked `[i]` indexing and `unreachable!()` emit no call that
  objtool's noinstr/UACCESS checks would flag; the emitted `#[panic_handler]` is
  then unused but kept, since host-triple core crates still need it), and
  rejects a crate whose units derive different targets or flags
  (`project::build_target`).
- `{x86_64,aarch64,i686,thumbv7a}-pc-windows-msvc`: 32-bit `long`, binary64
  `long double`, unsigned 16-bit `wchar_t`, Microsoft record layout.
  - i686: `long long`/`double` 8-aligned (4 on i686 Linux), 4-byte pointers,
    stack alignment 4, `x86_win32`.
  - thumbv7a: signed `char`, 4-byte pointers, stack alignment 8, `char *`
    va_list, `aapcs32_hard_float`.
  - `--flavor=msvc` loads the MSVC 19.52 snapshots (19.44 for thumbv7a); clang
    loads clang 22 Windows snapshots; gcc is rejected.
- Still incomplete on Windows: compiler-option validation, native-MSVC
  standard-mode macros, and SDK/header integration.
