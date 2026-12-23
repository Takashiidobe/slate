# Generated sources

<!-- toc -->
- [Builtins](#builtins)
- [Attributes](#attributes)
- [Predefines](#predefines)
- [Related, not generated here](#related-not-generated-here)
<!-- /toc -->

Checked-in files produced by a tool or captured from a compiler. Regenerate
instead of editing by hand.

| File                                                            | Generator                                                                                                                                                                                                                                                                                                | Source of truth                                                                                                                                                                                                                                                                                                                                                                       | Rerun when                                           |
| --------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| `src/sema/clang_builtins.rs`                                    | `tools/generate_clang_builtins.py --clang-tblgen <bin> --llvm-project <dir> --output src/sema/clang_builtins.rs`                                                                                                                                                                                         | clang's `Builtins.td`, `BuiltinsX86.td`, `BuiltinsX86_64.td` via `clang-tblgen --dump-json`                                                                                                                                                                                                                                                                                           | upgrading the clang oracle                           |
| `src/sema/clang_aarch64_builtins.rs`                            | `tools/generate_clang_builtins.py --clang-tblgen <bin> --llvm-project <dir> --table CLANG_AARCH64_BUILTINS=BuiltinsAArch64.td --neon-table CLANG_NEON_BUILTINS=arm_neon.td,arm_fp16.td --prototype-prefix AARCH64_PROTOTYPE --output src/sema/clang_aarch64_builtins.rs`                                 | clang's `BuiltinsAArch64.td` via `clang-tblgen --dump-json`, and `CLANG_NEON_BUILTINS` (`__builtin_neon_*`, AArch64 and Arm32) decoded from the type strings `clang-tblgen -gen-arm-neon-sema` emits for `arm_neon.td` and `arm_fp16.td` (a polymorphic builtin's trailing type code is `_Constant`); generated from the `llvmorg-23.1.4` tag, matching the installed clang           | upgrading the clang oracle                           |
| `src/sema/clang_arm_builtins.rs`                                | `tools/generate_clang_builtins.py --clang-tblgen <bin> --llvm-project <dir> --def-table CLANG_ARM_BUILTINS=BuiltinsARM.def --prototype-prefix ARM_PROTOTYPE --output src/sema/clang_arm_builtins.rs` | clang's `BuiltinsARM.def` (`__builtin_arm_*`, ACLE and MSVC Arm32 builtins; Arm32 looks it up before `CLANG_NEON_BUILTINS`), read directly as an X-macro file and decoded from the legacy type strings (`N` is `long`, since Arm32's `long` is 32 bits); `llvmorg-23.1.4` still ships it as `.def`, so switch to `--table` when the oracle reaches a clang with `BuiltinsARM.td` | upgrading the clang oracle |
| `src/sema/gcc_builtins.rs`                                      | `tools/generate_gcc_builtins.py --gcc-source ~/gcc/gcc --output src/sema/gcc_builtins.rs`                                                                                                                                                                                                                | gcc's `builtins.def`, `builtin-types.def`, `builtin-attrs.def`, expanded with `gcc -E` under x86-64 linux defaults (`FLAGS` in the script); prototypes reuse `generate_clang_builtins.py`'s spellings                                                                                                                                                                                 | upgrading the gcc oracle                             |
| `src/sema/gcc_x86_builtins.rs`                                  | `tools/generate_gcc_x86_builtins.py --gcc-source ~/gcc/gcc --output src/sema/gcc_x86_builtins.rs`                                                                                                                                                                                                        | gcc's `config/i386/i386-builtin.def` (`BDESC` rows), `i386-builtin-types.def`, `MULTI_ARG_*` aliases in `i386-builtins.h`, and the literal `def_builtin*` calls in `i386-builtins.cc`; `OPTION_MASK_ISA_64BIT` rows go to the x86_64-only table. A row whose name is a clang builtin with an ABI-equivalent prototype takes clang's record and value parameter types from the checked-in `clang_builtins.rs` (`--clang-builtins`), so regenerate it after `clang_builtins.rs`. Needs `config/i386` in the sparse checkout (`git sparse-checkout add gcc/config/i386`)                                               | upgrading the gcc oracle                             |
| `src/sema/gcc_arm_builtins.rs`                                  | `tools/gcc_plugin/dump_gcc_builtins.py` (rebuilds `tools/gcc_plugin/dump_builtins.cc` against the installed `aarch64-linux-gnu-gcc` and `arm-none-eabi-gcc` plugin headers and rewrites `tools/gcc_plugin/dumps/*.tsv`), then `tools/generate_gcc_arm_builtins.py --output src/sema/gcc_arm_builtins.rs` | every target builtin, builtin type and NEON tuple struct that the gcc plugin finds after compiling `arm_neon.h`, `arm_acle.h`, `arm_fp16.h`, `arm_bf16.h` (aarch64, arm) and `arm_sve.h`, `arm_sme.h` (aarch64, with `+sve2+sme2`), and `arm_mve.h`, `arm_cde.h` (arm-mve); overloaded `sv*` placeholders are flagged `overload` and skipped. Needs both cross gcc packages installed | upgrading the gcc oracle                             |
| `src/target/x86_isa_tables.rs`                                  | `tools/generate_x86_isa.py --llvm-tblgen <bin> --llvm-project <dir> --output src/target/x86_isa_tables.rs`                                                                                                                                                                                               | `X86.td` (features, implications, CPU feature lists) and clang's `Options.td` (accepted `-m` flags) via `llvm-tblgen --dump-json`; macro names from clang `-dM` deltas. `EXTRA_IMPLIES` and `CPU_OVERRIDES` in the script hold where clang's driver (`X86TargetParser.cpp`) differs from `X86.td`. Verify with `tools/x86_isa_diff.py`                                                | upgrading the clang oracle or llvm-project           |
| `src/target/x86_isa_gcc_tables.rs`                              | `tools/generate_x86_isa_gcc.py`                                                                                                                                                                                                                                                                          | the installed gcc's `-dM` deltas for each `x86_isa_tables.rs` feature: what `-m<f>` enables from i386 (x86-64 for 64-bit-only features), what `-mno-<f>` disables with every accepted flag on, and gcc's macro names (`GCC_MACROS`). Verify with `tools/x86_isa_diff.py --gcc`                                                                                                        | upgrading gcc or regenerating `x86_isa_tables.rs`    |
| `src/attribute_support/registered.rs`                           | `tools/generate_attribute_lists.py`                                                                                                                                                                                                                                                                      | installed clang (per `CLANG_TRIPLES`) and gcc drivers, probed with `__has_attribute` / `__has_c_attribute`                                                                                                                                                                                                                                                                            | upgrading clang or gcc, adding a probed triple       |
| `src/pp/has_checks/clang.rs`                                    | `tools/generate_clang_pp_tables.py`                                                                                                                                                                                                                                                                      | installed clang, probed with `__has_warning` over `diagtool tree` groups, `__is_identifier` over libclang-cpp identifiers in each C mode, and `__has_constexpr_builtin` over those identifiers and their target-builtin-prefixed forms per target, with and without `-fms-extensions`                                                                                                                                                                                                                                           | upgrading clang                                      |
| `src/code_pages.rs`                                             | `tools/generate_code_pages.py`                                                                                                                                                                                                                                                                           | `tools/cl.exe`: each byte decoded under `/source-charset:.N /execution-charset:utf-8`, each candidate character encoded the other way, and each name checked through `_MSVC_EXECUTION_CHARACTER_SET`; the script fails when encoding is not the inverse of decoding                                                                                                                   | adding a code page or name, upgrading wine or cl.exe |
| `src/predefines/<compiler>-<version>_<triple>.h`                | `-dM -E` capture ([adding-a-target](adding-a-target.md#steps))                                                                                                                                                                                                                                           | clang, gcc, `tools/cl.exe`                                                                                                                                                                                                                                                                                                                                                            | adding a target, upgrading a compiler                |
| `tests/fixtures/clang/linux/x86_64/parser_scope_combinations.c` | `tools/generate_scope_fixtures.py`                                                                                                                                                                                                                                                                       | the script                                                                                                                                                                                                                                                                                                                                                                            | changing the script; keeps existing `CHECK` lines    |

## Builtins

- `include!`d into `src/sema/builtins.rs`: one `BuiltinPrototype` per clang
  builtin signature. Hand-written entries and custom lowering live in
  `builtins.rs` ([ir/builtins](ir/builtins.md)).
- `src/sema/msvc_builtins.rs` uses Microsoft Learn's alphabetical inventory
  and its linked family pages. `generate_msvc_builtins.py` extracts declarations
  from the MSVC header set and checks recognition with `cl.exe` for each
  target. Its JSON Lines report records the documentation revisions, compiler
  version, and entries without compiler evidence.

From the workspace root, regenerate with the installed MSVC oracle and Clang.
Use `--documents <directory>` to read saved Microsoft Learn Markdown pages.
Pass a rebuilt `slate` binary to include the lowering probe results.

```sh
python3 crates/slate-parser/tools/generate_msvc_builtins.py \
  --slate target/test-cache/release/slate
```

## Attributes

- `registered.rs` is the union across probed targets: a name counts if any
  target registers it. The hand-maintained `Gate` table in
  `src/attribute_support.rs` refines modeled attributes per target and flavor
  ([attributes](attributes.md#registration)).

## Predefines

- Snapshots are `-dM` output with configuration-dependent macros deleted (ISA,
  FPU, float ABI, CPU, GNU namespace). Those and the standard-dependent macros
  are computed in `Preprocessor::configure`
  ([preprocessor](preprocessor.md#predefines)).
- The Darwin clang snapshots are captured as `-fno-blocks`, without `__BLOCKS__`
  and `__block`. Slate can't lower blocks, and the SDK headers hide their block
  declarations behind `__BLOCKS__`.
- `slate_*.h` files (`__SLATE_*` target facts, GNU-namespace macros) are
  hand-written.
- Check a snapshot with
  `tools/gcc_macro_diff.py '<cc> <flags>' '<slate-parser args>'`; only
  `__SLATE_*` may differ.
- `../slate-predefines` holds CI workflows (apple-clang, msvc-2022, msvc-2026)
  that run compilers and publish their `-dM` output. A sanity check for
  compilers not installed locally; local capture is the default.

## Related, not generated here

- `src/pp/has_checks.rs`: seeded from clang tablegen, now extended by hand
  because gcc, clang, and msvc answer differently.
- `FOLDABLE_BUILTINS` in `src/sema/builtins.rs`: copied by hand from the
  `case Builtin::BI*` and `X86::BI*` labels in clang's `ExprConstant.cpp` (last
  synced at llvm 58dd40228595), plus GCC-only foldable builtins and
  `__builtin_choose_expr`. A static assertion that calls a foldable builtin
  missing from it is wrongly diagnosed as non-constant. Keep it sorted in
  `LC_ALL=C` order for the binary search.
- `GCC_REGISTER_NAMES` and `ADDITIONAL_REGISTER_NAMES` in
  `crates/slate-ir/src/target/x86.rs`: copied by hand from `GCCRegNames` and
  `AddlRegNames` in clang's `Basic/Targets/X86.cpp` (last synced at llvm
  58dd40228595). `X86RegisterInfo.td` has a different register set. Indices must
  match clang's GCC register numbers; the widths are ours and follow the
  spelling.
- Include trees: `sysroot.rs` / `compiler_headers.rs` point at headers installed
  by the `slate-sysroots` workspace package.
- FileCheck `CHECK` lines: generated per fixture by `tools/update_filecheck.py`
  ([fixture-layout](fixture-layout.md)).
