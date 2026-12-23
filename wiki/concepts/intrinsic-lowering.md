# Intrinsic lowering

<!-- toc -->
- [Catalog](#catalog)
- [Frontend](#frontend)
- [Limits](#limits)
- [Coverage sweep](#coverage-sweep)
<!-- /toc -->

## Catalog

| Input                                          | Generated facts                                                  |
| ---------------------------------------------- | ---------------------------------------------------------------- |
| LLVM C++ intrinsic API                         | LLVM names, signatures, immediate parameters, overload positions |
| `llvm-tblgen --dump-json` over `Intrinsics.td` | C builtin aliases and overloaded immediate parameters            |
| Optional stdarch sources                       | Internal x86/x86_64 LLVM link-name signature overrides           |

- Generator:
  [`slate-intrinsic-gen`](../../crates/slate-intrinsic-gen/README.md).
- Checked-in catalog: `crates/slate/src/frontend/lowerer/intrinsics_table.rs`.
- General, x86, AArch64, ARM, and RISC-V sections; LLVM commit stored in the
  catalog.
- LLVM and C++ dependencies apply only to regeneration.
- Supported IIT templates retain overload constraints and references:
  `overload:index:vector-constraint:element-constraint`, `match:index`,
  `element:index` (`LLVMVectorElementType`, the lane type of an overload;
  `llvm.vector.reduce.*` results), `extend:index` and `trunc:index`
  (`LLVMExtendedType`/`LLVMTruncatedType`: the overload with each element
  doubled or halved in width; NEON long and narrow ops such as `pmull`,
  `smull`, `addhn`, `sqxtn`).
- Generate against the LLVM the pinned Rust toolchain uses, so the declared
  `link_name` signatures are the ones rustc's codegen accepts. `rustc -vV`
  gives the LLVM version; the `src/llvm-project` submodule of the rustc commit
  gives the rust-lang/llvm-project commit. Pass the toolchain's `rust-src`
  stdarch (`$(rustc --print sysroot)/lib/rustlib/src/rust/library/stdarch/crates/core_arch/src`)
  as `--stdarch-src`. A Release build of only `llvm-tblgen llvm-config
  LLVMCore LLVMSupport` (targets X86, AArch64, ARM) is enough; the checked-in
  catalog comes from rustc 1.101 nightly-2026-10-25's LLVM 23.1.4
  (`f738f3b0ed65`).
- Unsupported IIT shapes keep absent signatures and produce barriers.

## Frontend

- `frontend/lowerer/intrinsics.rs` matches declarations carrying `c_builtin`
  metadata, with no body, against general and current-target entries.
- Calls emit `extern "llvm-intrinsic"` declarations with LLVM `link_name` and
  the `link_llvm_intrinsics` feature gate. No ordinary C extern is emitted for a
  mapped builtin.
- A call to a builtin with `c_builtin_features` is a barrier when the calling
  function cannot reach them: `TargetIsa::function_satisfies` closes the unit
  ISA plus the function's `[target=...]` under clang's implications and checks
  clang's requirement (`,` all, `|` any; unknown names count as present).
  Without it rustc aborts in LLVM ("Cannot select: intrinsic
  %llvm.x86.slwpcb") with no location. x86 only; AArch64 and ARM always pass.
  An alternative that needs a feature in `X86_LLVM_ONLY_FEATURES` (clwb,
  rdpid, lwp, …: LLVM knows it, rustc's `#[target_feature]` cannot name it,
  and `-Ctarget-feature=+<f>` for unknown names is being phased out) never
  satisfies, even under `-m<f>`, since rustc cannot pass the feature to LLVM.
  A function whose `target(...)` names one is a "has no rustc spelling"
  barrier. Lowering these builtins to `asm!` is deferred until a project needs
  one (slate-yar4.90).
  Fixture: `tests/fixtures.cli/builtin_target_feature_barriers.c`.
- Arm32 `target(...)` names map through `ARM32_FEATURES` to rustc's arm
  spellings: `fullfp16` becomes rustc `fp16` (which rustc passes to LLVM as
  `fullfp16`, and which stdarch's f16 intrinsics require); `aes`, `bf16`,
  `crc`, `dotprod`, `dsp`, `i8mm`, `neon` and `sha2` keep their names.
  Architecture versions (`v8.1a`, `v8.3a`, `v8.5a`) have no rustc arm spelling
  and are "has no rustc spelling" barriers. gcc's `fpu=` targets (its
  arm_neon.h `#pragma GCC target` sections) map to their parts:
  `fpu=neon-vfpv4` is `neon,vfp4`, `fpu=crypto-neon-fp-armv8` is
  `neon,fp-armv8,aes,sha2`. A gcc `arch=armv<N>[.<M>]-a+ext…` target is the
  base as a floor (`v7` or `v8`; rustc cannot name `v8.2a`) plus each `+ext`
  through the same table (`simd` is `neon`); a body that needs a later
  architecture's instruction fails in rustc, not silently. An unknown
  extension (`+fp16fml`) is still a barrier.
- gcc's armv7 `int64x1_t`/`uint64x1_t` are scalar `long long`
  (`__builtin_neon_di`), not vectors, so a C 64-bit integer matches a stdarch
  1-lane 64-bit vector (`compatible` in slate-analysis `stdarch`); the value is
  transmuted at the boundary.
  Fixture: `tests/fixtures/arm/arm32_function_target_features.c`.
- Uniquely matching stdarch signatures take precedence over LLVM signatures.
  A stdarch signature also stands in for an LLVM one the generator cannot
  decode (`<N x i1>` masks: stdarch passes an integer mask, which rustc casts).
  A builtin clang maps by hand gets a `builtin_intrinsic` name (also the
  partial-vector `pmov{db,dw,qb,qd,qw,wb}*_mask` truncations): AVX-512
  `compress*`/`expand*` go to `llvm.x86.avx512.mask.compress`/`expand`, and
  `compressstore*`/`expandload*` to `X86_STDARCH_ONLY_INTRINSICS` families that
  exist only as stdarch link names (LLVM auto-upgrades them). The result may
  differ from stdarch's as a same-width vector (clang declares
  `expandloaddi128_mask` as returning `V4i`); it is transmuted back.
- Clang-hand-lowered scalar builtins whose result is a `{iN, i32}` pair
  (rdrand, rdseed, rdtscp, addcarry) bind instead as `libc_catalog`
  `X86_BUILTINS` to `slate_support` wrappers over `core::arch`.
- Overload positions select call-site types; mangling ignores integer
  signedness, uses vector lane counts, and uses `p0` for ordinary pointers.
- Declarations deduplicate by LLVM link name and complete Rust signature.
- Immediate arguments must have constant expression trees; Rust const blocks
  preserve that requirement through code generation.
- Explicit C adapters cover byte swaps, fabs/copysign, and clear-cache calls.
- Standard C intrinsics map to stdarch by name. The tables
  `AARCH64_STDARCH`, `ARM_STDARCH`, `X86_STDARCH` and `X86_64_STDARCH` live in
  `slate-analysis/src/stdarch/table.rs`, generated by
  `crates/slate-stdarch-gen` (`syn` over the pinned
  toolchain's `rust-src` stdarch), with neutral `Lane` and `Gate` enums in
  place of Rust types. `analyze` classifies each function once
  (`header_intrinsic`), and lowering reads `UnitFacts::stdarch`; the Rust side
  (`frontend/lowerer/stdarch.rs`) maps `Lane` to `Prim`, `Gate` to
  `rust::Feature`, and vector names to `core::arch` paths. aarch64 uses
  `core::arch::aarch64`, x86_64 `core::arch::x86_64` (both x86 tables), i686
  `core::arch::x86` (no x86_64-only functions), armv7 `core::arch::arm`
  (NEON `v*` only, from the `cfg(target_arch = "arm")` side of stdarch; every
  call adds `#![feature(stdarch_arm_neon_intrinsics)]`, since `core::arch::arm`
  re-exports NEON under that gate, on top of any per-function gate). The aarch64 table holds NEON
  `v*` and ACLE `__*` names (`__crc32*`, `__jcvt`, `__nop`, `__rndr`); the
  Arm32 table likewise holds `__crc32*`, DSP (`__qadd`, `__smulbb`, `__smlad`),
  `__ssat`/`__usat` and hints. ACLE SIMD32 functions (`__sadd16`, `__sel`)
  do not match, since stdarch types them as `int16x2_t` vectors and C as
  `int32_t`; their bodies lower to `llvm.arm.*` through the clang builtin
  catalog. ACLE builtins stdarch lacks use integer methods
  (`__builtin_arm_clz`/`rbit`), explicit LLVM names (`cls`, `rint32z`…;
  `llvm.arm.cls`/`cls64` on Arm32), or are dropped like `__builtin_prefetch`
  (`__builtin_arm_prefetch`, `__pld`). ACLE functions stdarch lacks whose
  clang body needs a builtin (bf16 conversions, `vcvtd_u32_f64`) are
  hand-written `AARCH64_SUPPORT` entries in `stdarch/mod.rs`: same matching and
  representation, but the call goes to `slate_support::<name>`
  (`slate-support/src/neon.rs`, `core::arch` types). Each immediate keeps its stdarch
  const type (`i32`, or `u32` for kshift and mask shifts). A system-header function, with
  or without a body, whose name and signature match a table entry (vector lane
  type and count, scalar width and kind, any pointer, tuple record) is not
  emitted; calls become
  `unsafe { core::arch::<arch>::name::<{ imm }>(...) }`. A `core::simd` value
  crosses the boundary with core::simd's `From` impls (`Expr::From`, rendered
  `int32x4_t::from(v)` / `<Simd<i32, 4>>::from(call)`): NEON when lane type
  and count match the ACLE type exactly; x86 any integer lanes of the same
  width to `__m*i`, and `f32`/`f64` lanes to `__m*`/`__m*d`. Types without an
  impl (`__m*h`, tuple records) are transmuted.
- Representation rule: a C vector value is `core::simd` unless slate-analysis
  gives its binding a core::arch type (`UnitFacts::representation`, see
  [slate-analysis](slate-analysis.md#stdarch-representation)). Such a local,
  parameter or function return is declared with the core::arch type.
  `lower_value` always yields `core::simd`, so any other use of it converts
  with `From`. Consumers that take the arch type call
  `lower_value_as(value, Some(ty))`: stdarch vector arguments, `let`/temporary
  initializers and writes to an arch binding, `return` from an arch-returning
  function, and arguments to arch parameters (`Tables::arch_parameter`). These
  request the raw value by node id (`arch_operands`, answered in
  `arch_raw`): a read of an arch binding, a stdarch call, or a call returning
  the arch type is then emitted without conversion, so nested intrinsics and
  values fed only to intrinsics never convert. Anything else converts once
  where the representations differ (`convert_arch`, through `Simd` when two
  arch types meet). Pointers are cast; a const-pointer parameter takes
  `addr_of!` of a plain local, because the analysis reads the header body's
  parameter as read-only and leaves the local immutable.
  `rustc_legacy_const_generics` positions become `rust::Type::ConstArg`
  generic arguments (they must be constant). `ConstArg` holds an `Expr`, so a
  user macro's hole there still becomes `$p` in a `macro_rules!` template. The
  function's unstable stdarch gate is added to the crate features. This covers
  clang's and gcc's function-form ACLE and Intel intrinsics without lowering
  their builtin bodies. Clang's macro-form intrinsics (NEON lane and immediate
  forms, `vldN`/`vstN`, x86 `_mm_shuffle_epi32` and other immediate forms) are
  turned into calls by the parser: outside MSVC, `frontend.rs` passes
  `stdarch::macro_declarations` (one C prototype per table entry, immediates as
  `int`, pointers as `void *`/`const void *`; NEON types by ACLE name, x86
  vectors spelled structurally as `long long __attribute__((__vector_size__(16)))`
  so a prototype never names a typedef that may be missing) as the
  preprocessor's [`macro_declarations`](preprocessor.md#includes). Taking such a
  function's address is a barrier. Regenerate the table after bumping the
  toolchain. Stdarch has no bf16 or mf8 NEON types, so the generator also
  emits `AARCH64_ALIASES`: bit-move intrinsics only (loads, stores, dup, lane
  get/set/copy, ext, create) named `_bf16`/`_mf8` call their `_u16`/`_u8`
  twin (`StdarchFn::symbol`), with `Lane::BF16`/`Lane::MF8` giving the C
  prototype and type match. Never alias an intrinsic that does arithmetic.
- Parser `intrinsic<T, llvm.name>(..)` values, produced by sema's
  [vector builtin expansion](ir/builtins.md#vector-builtin-expansion), find
  their entry by LLVM name and take the same path.
- Scalar `__builtin_rotateleft/right{8,16,32,64}` calls use Rust integer
  `rotate_left`/`rotate_right`; counts convert to `u32` and wrap modulo width.
- MSVC `__ll_lshift`, `__ll_rshift`, and `__ull_rshift` use Rust shifts.
  Counts use the low six bits on x64 and the low five on x86.
  The signed right shift sign-extends, and the unsigned right shift zero-fills.
- MSVC `__mulh` and `__umulh` on x64 and ARM64 use shared support functions
  that return the high 64 bits of an `i128` or `u128` product. `__emul` and
  `__emulu` on x86 and x64 are widening `i32`/`u32` multiplies.
- core::arch has no MMX, so the i686 MSVC MMX, SSE `_pi*` and SSSE3 `_pi*`
  externs (`MSVC_MMX` in `libc_catalog.rs`) call portable scalar functions in
  `slate-support/src/mmx.rs`. The catalog shape spells the C `__m64` union as
  `slate_support::__m64` (a `u64` newtype), and calls transmute through it
  like the `core::arch` vector types. Which support parameters and returns
  are vectors is the typed `libc_catalog::VectorType` fact, read from the C
  typedef when the function is bound (`SupportFunction::vectors`); never
  decide it from the spelled Rust path in the shape string. `_m_empty` is a no-op: no Rust code uses
  the MMX register file. MSVC 3DNow! (`MSVC_3DNOW`, i686 only) is a
  `needs target feature 3dnow` barrier at the call; `_m_prefetch`/`_m_prefetchw`
  are excluded because PREFETCHW still runs on current CPUs.
- gcc's MMX/SSE `_pi`/SSSE3 `_pi` builtins (`GCC_MMX_BUILTINS`) bind to the
  same `slate-support/src/mmx.rs` functions, re-exported under their
  `__builtin_ia32_*` names. Their C parameters are bare GCC vectors, so
  `VectorType::of_vector` classifies an `ir::Type::Vector` by bit size and lane
  kind (64 bits is `M64`). gcc 3DNow! is a `target feature 3dnow` barrier on
  purpose: no host runs it (`fixtures.ignored/gcc/x86_64/gcc_3dnow_builtins.c`).
- `__builtin_flt_rounds()` calls `__slate_fenv_flt_rounds` in
  `frontend/shims/fenv.c`: `fegetround()` maps target `FE_TOWARDZERO`,
  `FE_TONEAREST`, `FE_UPWARD`, `FE_DOWNWARD` to 0, 1, 2, 3; unknown modes to -1.
  Each call reads the current environment; no host rounding constants are used.
- C bridge declarations emit independently of f80 support; the shim collector
  includes the fenv runtime whenever a `__slate_fenv_*` bridge is requested.
- x86 f80 fabs/copysign reuse the existing long-double runtime shims.

- gcc AArch64 `sv*` builtins (`arm_sve.h`) call the stdarch function of the
  same name under `#![feature(stdarch_aarch64_sve)]`:
  `core::arch::aarch64::svadd_s32_x(pg, a, b)`. `frontend/lowerer/sve_table.rs`
  is generated by `crates/slate/tools/gen_sve_table.py` from the toolchain's
  stdarch `sve`/`sve2` sources and lists every function whose stdarch arity
  plus const generics equals gcc's C arity (`tools/gcc_plugin/dumps/aarch64.tsv`),
  plus the `sv*_t` types stdarch defines. Immediates are the trailing C
  arguments; they must be constant and become `{ (v) as i32 }`, or a
  `transmute::<i32, svpattern | svprfop>` const block (both enums are
  `repr(i32)`). A type generic (prefetch base) is `_`. Regenerate after a
  toolchain bump.
- Overloaded `sv*` names (`svadd_x`) are slate-78pa.1.5; f16, bf16 and
  mfloat8 SVE types have no stdarch type and stay barriers.
- Parser IR supplies C builtin signatures; mismatched arity or type shapes
  require explicit C adapters.
- Parser `Type::Vector` uses `std::simd::Simd` for layout and intrinsic ABI.
- Vector constructors, splats, lane reads/writes, bit casts, and integer
  arithmetic support ordinary SIMD operands around intrinsic calls.
- Plain swizzle places load or store the selected scalar lanes through raw
  pointers, including in packed records. A write captures the source vector
  and destination address once, so overlapping swizzles preserve the original
  source lanes and leave unselected lanes untouched.

## Limits

- Aggregate returns, packed one-bit vectors, and complex dependent IIT types
  require further adaptation.
- SIMD elements: 8/16/32/64-bit integers, f32/f64; 1/2/4/8/16/32/64 lanes.
  Other shapes (i128, f16, odd alignment) use `__slate_vector::__SlateVector<T,
  N, Align>`. So do vectors over 16 bytes whose C alignment is below their size
  (AArch64, Arm32, x86 Darwin without AVX), because rustc aligns `Simd` to its
  size. They cross into core::arch by transmute; wide `_BitInt` lanes use it with `bitint::BInt`/`BUint` lanes, whose
  operators and the integer `llvm.smax/smin/umax/umin` helpers live in
  `__slate_vector_ops`. Sub-byte `_BitInt` lanes are a barrier.
- Constant-mask `shuffle` (any result lane count, undef lanes read lane 0) is
  `std::simd::simd_swizzle!`; vector `~` / `-` are `!` / `-` (unsigned negation
  is `splat(0) - v`); lane-wise conversions are
  `std::simd::num::Simd{Int,Uint,Float}::cast::<T>(v)`, chosen by the source
  element (`Expr::GenericPath` carries the turbofish).
- Vector comparisons yield `-1`/`0` integer lanes. Dynamic shuffle masks remain
  barriers; function addresses cannot expose LLVM intrinsics.
- An extern C function with vector parameters or result lowers to `extern "C"`
  with `Simd` types when every vector pass is `direct` (x86 and AArch64). rustc
  requires the caller to enable the feature that holds the vector (`avx` for 32
  bytes, `avx512f` for 64), so such an extern is declared as
  `__vector_abi_<name>` (`link_name` the C symbol) behind a private
  `#[target_feature] unsafe fn <name>` shim with the Rust ABI; callers need no
  feature. The alias must not start with `__slate_`: every `__slate_*` extern is
  read as a C shim name (`__slate_<callee>__<tags>`), and the long-double C shim
  would emit a bogus trampoline for it. A non-`direct` vector pass (a vector
  wider than the unit's ISA, `byval`), weak externs, other targets, and exported
  definitions with vector ABI stay barriers (`extern_vector_abi.c`).
- Only default-address-space pointers participate in intrinsic signatures.
- TableGen aliases cover direct builtin mappings. Builtins clang expands by hand
  are not expanded unless stdarch lacks the intrinsic (XOP, NEON bf16 dot and
  lane splat; see [builtins](ir/builtins.md#vector-builtin-expansion)); the
  header function maps to stdarch instead. Others stay `builtin without a
  lowering` barriers.

## Coverage sweep

`crates/slate/tools/intrinsic_sweep.py` measures intrinsic coverage. It
translates one probe per commonly used intrinsic (SSE through AVX-512, BMI,
CRC32, AES, SHA, cpuid, MSVC `intrin.h`, ACLE, and the main NEON families) on
x86_64, i686, aarch64 and armv7 (`armv7-a` and `armv8-a` crypto), for the
clang, gcc and MSVC flavors. A probe counts only when the real compiler accepts
it for that configuration (`clang`/`gcc` `-fsyntax-only`, `cl.exe /Zs`).
Otherwise it is `n/a`, so a target or flavor that lacks an intrinsic is not a
failure. It runs `translate`, not `lowering-barriers`, because
`lowering-barriers` misses translate-time errors such as vector C ABI calls to
builtins. Failures print the `help:` line, which names the blocking builtin.
A full run takes about 80 seconds.

```bash
python3 crates/slate/tools/intrinsic_sweep.py
python3 crates/slate/tools/intrinsic_sweep.py --only armv7 --json sweep.json --keep /tmp/probes
```

Add an intrinsic by adding one expression to the tool's probe tables. The
probe has `a` (`uint64_t`), `b` (`uint32_t`), `p` (`const void *`) and `q`
(`void *`) in scope.
