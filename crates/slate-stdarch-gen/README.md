# slate-stdarch-gen

Regenerates the checked-in stdarch tables in
[`slate-analysis/src/stdarch/table.rs`](../slate-analysis/src/stdarch/table.rs)
from the pinned toolchain's `rust-src` stdarch (`core_arch/src`), parsed with
`syn`.

Run from the workspace root after a toolchain bump:

```bash
cargo run -p slate-stdarch-gen
```

- It reads `rustc --print sysroot` and needs the `rust-src` component.
- A function is kept only when every parameter, return type and const-generic
  immediate (`i32`, `u32` or `u64`, through the `_MM_*_ENUM` and `__mmask*`
  aliases) has a table type, and its unstable gate is in `FEATURES`.
- `ARM_STDARCH` holds NEON `v*` and ACLE `__*` names (`__crc32*`, `__qadd`,
  `__smulbb`, `__ssat`, hints) from `arm`, `arm_shared/neon` and `arm_shared`.
  It reads the `target_arch = "arm"` side of the `cfg`s, and omits
  `stdarch_arm_neon_intrinsics` from each gate (lowering adds it to every armv7
  call).
- `AARCH64_ALIASES` re-expose the u16/u8 load, store, lane and `vcreate` forms
  under their bf16/mf8 C names.
- Hand-written entries (`AARCH64_SUPPORT`, functions lowered to
  `slate_support`) live in `stdarch/mod.rs`, not here.
- See [intrinsic lowering](../../wiki/concepts/intrinsic-lowering.md).
