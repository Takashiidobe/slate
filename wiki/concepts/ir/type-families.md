# Complex, imaginary, vector, and fixed-point

<!-- toc -->
- [Complex](#complex)
- [Imaginary (C23 Annex G)](#imaginary-c23-annex-g)
- [Vector](#vector)
  - [SVE fixed-length vectors (gcc,
    AArch64)](#sve-fixed-length-vectors-gcc-aarch64)
- [Fixed-point (N1169)](#fixed-point-n1169)
<!-- /toc -->

Part of the [IR spec](../ir-spec.md). Four value-type families, each a
structural `ir::Type` variant (like pointer and array) rather than a
`NumericType`, so representation and arithmetic are visible without reading
metadata. Source spelling and typedefs stay in C type metadata. To add a family,
follow [type-family-touchpoints](../type-family-touchpoints.md). Their ABI
passing is in [calls and ABI](calls-abi.md).

## Complex

- `Type::Complex(NumericType)` prints `complex<f64>`. Storage is two adjacent
  components with the component's alignment. GNU integer complex is supported.
- Lowered: declarations, scalar↔complex and complex↔complex conversions (the
  component converts, with its contract on the operation), `+ - * /`, `== !=`,
  truth tests, `-`, and `__real__`/`__imag__` reads and writes.
- Mixed scalar/complex arithmetic keeps the scalar operand (it matters for `*`
  and `/`).
- `ArithSema::ComplexFloating` carries rounding, exceptions, and `range=`
  (`full` unless `CX_LIMITED_RANGE` gives `basic`); `ComplexInteger` carries
  overflow and division-by-zero policy.
- GNU `~` on complex is conjugation for float and integer components (gcc and
  clang agree), printed `not<complex<..>>` (`ir_complex_conjugate.c`).
- `__real__`/`__imag__` accept a real arithmetic operand without promoting it
  (gcc and clang): `__imag__ x` is zero of `x`'s type, and `__real__` of a real
  lvalue is that lvalue, so it is assignable and an asm output. `__imag__` of a
  real value is never an lvalue. The operand is a cast expression
  (`__imag__ (short)3`).
- `{re, im}` initializes as `aggregate<complex<T>>(index0 = re, index1 = im)`;
  `{x}` and a bare scalar stay `real_to_complex`. Brace elision into the pair is
  not modeled. `__builtin_complex(re, im)` gives the same aggregate.
- Fixture: `ir_complex.c`.

## Imaginary (C23 Annex G)

Neither clang nor gcc accepts `_Imaginary`, so these follow the standard text
with no oracle.

- `Type::Imaginary(FloatType)` prints `imaginary<f64>`; binary real float
  components only. Storage, alignment, and ABI are the component's.
- Conversions (G.4): `real_to_imaginary` and `imaginary_to_real` give +0 and
  discard the value; `imaginary_to_complex` sets a +0 real part;
  `complex_to_imaginary` keeps the imaginary part; `imaginary_convert` changes
  the component with narrowing rules. Truth tests compare against
  `const<imaginary<fN>>(0.0)`.
- Binary operators apply only the common real type; each operand keeps its
  domain. Results with a complex result carry `complex=true`:

  | Operator  | real/imag | imag/imag | any complex |
  | --------- | --------- | --------- | ----------- |
  | `*` `/`   | imaginary | real      | complex     |
  | `+` `-`   | complex   | imaginary | complex     |
  | `==` `!=` | bool      | bool      | bool        |

- Relational operators, `%`, bitwise, shifts, and `~` reject imaginary; unary
  `-` is exact. `?:` gives imaginary for two imaginary operands and complex for
  mixed domains.
- GNU imaginary literals (`2.0i`, `3i`) are typed complex, as GNU does:
  `aggregate<complex<T>>(index0 = 0, index1 = value)`, the component being the
  literal's type without `i` (`5000000000i` is `complex<i64>`). They are not
  integer constant expressions.
- Fixtures: `ir_imaginary.c`, `ir_imaginary_invalid.c`.

## Vector

- `Type::Vector { element, lanes }` prints `vector<i32, 4>`. `vector_size(N)`
  divides by the element size (must be a positive multiple);
  `ext_vector_type(N)`, `neon_vector_type(N)` and `neon_polyvector_type(N)` are
  the lane count (clang flavor; the NEON forms are accepted on every target, as
  clang does). Elements are integers or binary floats; `_Bool` and decimal are
  rejected. `_BitInt(N)` elements are clang-only and need a power-of-two `N`
  (`vector<i4b, 4>` .. `vector<i256b, 2>`, each lane in its scalar storage); gcc
  rejects them.
- Storage is `next_power_of_two(lanes * element_size)` for both size and
  alignment (clang's rounding), so lanes can't be recovered from `sizeof`.
  Alignment is capped at 16 on AArch64, 8 on Arm32, and on x86 Darwin at the
  translation unit's register width (16, 32 with AVX, 64 with AVX-512F).
  `target("avx")` on a function does not raise it.
- Arithmetic is per lane and prints `elementwise=true` with the element's scalar
  contract, except integer lanes always wrap (clang emits no `nsw`). `%`,
  bitwise, and shifts need integer elements.
- Comparisons yield a lane mask: a signed integer vector with the element's
  storage size (`vector<f64, 2>` → `vector<i64, 2>`, `f80` → `i128`), printed
  `result=`. A vector is not a statement condition (`if (v)` is rejected).
  Clang's ext_vector_type `!`, `&&`, `||` and `?:` are desugared in sema
  (accepted on `vector_size` too, permissive): `!v` is `v == 0`, `a && b` is
  `(a != 0) & (b != 0)` and `||` uses `|`, with both sides evaluated and a
  scalar side splatted first; `c ? x : y` captures `c` and is
  `(x & m) | (y & ~m)` with `m = c < 0` on `c` bit-cast to its signed mask
  type (the lane's sign bit), arms bit-cast to the mask type and back, a scalar
  arm splatted.
- Lax conversions as in clang: the left operand fixes the result type; a
  same-size vector is `vector_bit_cast`; a scalar converts to the element and is
  `vector_splat`. Same for assignment, arguments, return, and casts; different
  total sizes are an error. Clang rejects a truncating splat (`v4si + double`);
  we accept it and record the conversion (permissive).
- Braced initializers fill lanes like array elements, omitted lanes zeroed.
- `v[i]` on an lvalue is the place `lane(place, i)`; on an rvalue it is the
  value `lane<T>(v, i)`. Lanes are not addressable; the index is a runtime
  value.
- `ext_vector` components (`x/y/z/w`, `r/g/b/a`, hex `sN`,
  `lo`/`hi`/`even`/`odd` over the lane count rounded up to a power of two): one
  component is a `lane` place, several distinct in-range ones a
  `swizzle<lanes=[..]>` place, repeated or out-of-range ones a non-assignable
  one-operand `shuffle<..>` value. Accepted on `vector_size` vectors too, since
  `Type::Vector` doesn't record the spelling (permissive).
- `__builtin_shufflevector` is a two-operand `shuffle<..>` (`-1` prints
  `undef`); the two-argument runtime-mask form prints `mask=dynamic(..)`.
- gcc's `__builtin_shuffle(a, m)` / `__builtin_shuffle(a, b, m)` (gcc flavor
  only) is always `mask=dynamic(m)`, with one or two operands, even for a
  constant `m`. A dynamic lane selects `m[i] & (lanes * operands - 1)` from the
  concatenated operands; gcc vectors have power-of-two lanes.
  `__builtin_convertvector` prints the scalar conversion over vector types
  (`int_to_float<vector<f32, 4>>(..)`) with the same policies.
- Fixtures: `ir_vector.c`, `ir_vector_invalid.c`.

### SVE fixed-length vectors (gcc, AArch64)

- `typedef svint32_t T __attribute__((arm_sve_vector_bits(N)))` is sized only
  when `N` equals `-msve-vector-bits=N`; otherwise gcc warns `unsupported SVE
  vector size` and the type stays sizeless, and so do we.
- It is `Type::Vector { scalable: Some("svint32_t") }`, printed
  `vector<i32, 8, svint32_t>`: N/8 bytes, alignment 16. `svbool_t` is N/64
  bytes of `i8` lanes with alignment 2: reading a lane yields the signed byte
  of the predicate, as gcc does. gcc stores braced-initializer elements one
  bit per lane, which the byte model cannot express, so a braced initializer
  for a fixed `svbool_t` is rejected; build one by converting a same-size
  vector. `svmfloat8_t` lanes are `u8`, like `__mfp8`.
- Distinct from the plain vector of the same shape and from the sizeless type
  (`__builtin_types_compatible_p` is 0 for both, as in gcc). Assignment,
  return, arguments and casts convert implicitly to and from the sizeless type
  of the same name and to and from a same-size vector, as `vector_bit_cast`.
  Any other sizeless conversion is `incompatible SVE types`.
- Operators are the vector ones. An operation mixing a fixed SVE vector with a
  plain vector is rejected as in gcc. Comparison masks and
  `__builtin_shufflevector` results are plain vectors, as in gcc.
- AAPCS64 passes and returns it `scalable`. Inside a record it is ordinary data.
  slate lowers it to `Simd<T, lanes>`. Internal definitions keep the Rust ABI.
  A called extern declares the C symbol with the `core::arch::aarch64` sizeless
  types (Z/P registers) behind a `#[target_feature(enable = "sve")]` shim
  that converts each `scalable` operand. An exported definition with a
  `scalable` signature is still a barrier, and function pointer types with
  fixed SVE vectors use the Rust ABI, like GNU vectors.
- Conversion to and from the sizeless type (`vector_bit_cast`) is
  `svld1_<t>(svptrue_b<w>(), v.as_array().as_ptr())` and an `svst1_<t>` into a
  lane array, valid because the contract is that the runtime vector length
  equals `-msve-vector-bits`. A fixed `svbool_t` conversion is a barrier.
- The sizeless types lower to `core::arch::aarch64::sv*_t`
  (`#![feature(stdarch_aarch64_sve)]`). A local without an initializer starts
  at `svdup_n_<t>(0)`, `svpfalse_b()`, or `svcreateN_<t>` of zeros:
  `mem::zeroed` cannot be instantiated with a scalable type unless `+sve` is
  enabled crate-wide. Sizeless operands in function pointer types keep the C
  ABI, which rustc passes in Z/P registers (`fixtures.dylink/abi_sve_scalable`).
- Rejected like gcc: non-SVE types, tuples and `svcount_t` (non-vector), and a
  type that already has a size. Clang flavor does not model the attribute.
- Limits: predicate operator restrictions (gcc allows only some operators on
  fixed `svbool_t`) are not checked.
- Fixtures: `gcc/linux/aarch64/sve_fixed_vectors.c`,
  `sve_fixed_vectors_ignored.c`, `error/gcc/linux/aarch64/sve-fixed-*.c`;
  `gcc/linux/aarch64/sizeless_declarators.c`; slate
  `fixtures/gcc/aarch64/sve_fixed_vectors.c`, `sve_sizeless_intrinsics.c`,
  `sve_fixed_sizeless_convert.c`, `sve_fixed_extern_zreg.c` (extern defined in
  file-scope SVE assembly) and
  `fixtures.unsupported/gcc/aarch64/sve_fixed_native_signature.c`.

## Fixed-point (N1169)

- The clang flavor reserves `_Fract`, `_Accum` and `_Sat` and accepts
  fixed-point literal suffixes only with `-ffixed-point`, which also predefines
  the `__FRACT_*`/`__ACCUM_*` limit macros (the same on every clang target).
  Without it they are identifiers and `0.5r` is an invalid suffix. gcc reserves
  them in GNU modes.
- `Type::FixedPoint` prints `fixed<i32, 15>` (`sat_fixed<..>` for `_Sat`): a
  `width`-bit two's-complement word with `scale` fractional bits. Widths are not
  target-varying: `_Fract` is 8 bits at `short` rank and doubles per rank,
  `_Accum` is twice its rank's `_Fract`, and unsigned types spend the sign bit
  on one more fractional bit (no padding bit, as clang). `short _Fract` =
  `fixed<i8, 7>`, `_Accum` = `fixed<i32, 15>`, `unsigned _Accum` =
  `fixed<u32, 16>`, `long long _Accum` = `fixed<i128, 63>`. Storage and ABI are
  the storage integer's.
- `ArithSema::FixedPoint`: `overflow=saturate|ub`, `rounding=down` (clang) for
  discarded bits, plus `by_zero`/`amount_out_of_range` where they apply. Used by
  `+ - * /`, shifts, and unary `-`. `%`, bitwise, and `~` are rejected.
  Conditions compare against a zero of the same type.
- Conversions: `int_to_fixed`, `fixed_to_int`, `float_to_fixed`,
  `fixed_to_float`, `fixed_convert`, each with the destination's saturation and
  rounding. A `fixed_convert` that keeps every value is `Exact`;
  `fixed_to_float` uses the float policy.
- Common type: the wider kind (`_Accum` over `_Fract`), the greater rank, signed
  if either is, saturating if either is; it absorbs integers and yields to real
  floats. Clang computes it from max integral and fractional bits instead, which
  can be wider than either operand; we follow N1169's C-type rule. Mixing with
  complex or imaginary is rejected.
- Literals (`r`/`k` with `u` and `h`/`l`/`ll`) convert decimal digits directly
  to the storage integer, truncating toward zero. Hex fixed-point literals and
  overflow diagnostics are not implemented.
- Fixtures: `ir_fixed_point.c`, `ir_fixed_point_invalid.c`.
