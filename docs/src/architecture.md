# Architecture

## Translation pipeline

Three stages hand data to each other. The parser produces an IR module for each
translation unit. Analysis transforms those modules and adds facts about them.
Lowering reads the IR and the facts and writes Rust.

<figure style="margin-inline: 0; text-align: center;">

![C source flows through slate-parser, slate-analysis, and Slate's lowerer to produce Rust.](diagrams/architecture.svg)

</figure>

### `slate-ir`

`slate-ir` owns the IR: the module and its printer, the C type table, and the
target description. It builds without the parser, so `slate-parser`,
`slate-analysis`, and `slate` share it and tools can read IR without the
frontend.

### `slate-parser`

`slate-parser` owns the meaning of the C source and produces IR. See
[Parsing](parsing/index.md).

1. **Preprocess.** Resolve includes and conditional branches, and expand macros.
2. **Tokenize.** Convert the preprocessed input into C tokens.
3. **Parse.** Build a syntax tree from the tokens.
4. **Check semantics.** Resolve names and types, check constraints, and
   determine conversions and target layout.
5. **Emit IR.** Record the checked program in IR, making operations such
   as conversions and evaluation order explicit for the next stage.

### `slate-analysis`

`slate-analysis` is the middle end. It takes IR and does two things.

- **Transform the IR.** Rewrite C operations into simpler forms while preserving
  their meaning. See [Transforms](writing-a-transform.md).
- **Compute facts.** Analyze the translation units for one target together.
  Record facts alongside the IR, such as what a pointer may reference or how
  many elements it can access. See [Analyses](writing-a-query.md).

### `slate`

Slate's lowerer turns the IR into a Rust syntax tree and uses the analysis
facts to choose Rust representations. Slate then rewrites and emits the Rust. It
also owns Cargo crate generation and merging translations for multiple targets.
See [Lowering](lowering.md) and [Rewrites](writing-a-rewrite.md).

## Follow one function

```c
#include <stddef.h>
int sum(const int *a, size_t n) {
    int t = 0;
    for (size_t i = 0; i < n; i++)
        t += a[i];
    return t;
}
```

`slate emit-slate-ir sum.c` prints what the parser hands on, with the target
header and metadata trimmed here:

```ir
fn %1 @sum(%2 a: ptr<const i32>, %3 n: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
    let %4 t: i32 [storage=automatic] = const<i32>(0);
    for %6
        init:
            let %5 i: u64 [storage=automatic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(const<i32>(0)));
        condition: lt<u64>(read<u64>(%5), read<u64>(%3))
        increment: {
            update<u64, result=new>(%5, add<u64, overflow=wrap>(old<u64>, reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(1)))));
            yield void;
        }
        body:
            update<i32, result=new>(%4, add<i32, overflow=ub>(old<i32>, read<i32>(deref(ptr_offset<ptr<const i32>, subtract=false, element=i32, overflow=ub>(read<ptr<const i32>>(%2), read<u64>(%5))))));
    return read<i32>(%4);
}
```

The parser has already made every C decision. `size_t` is `u64`, the `0` and
`1` are widened and reinterpreted to it, unsigned overflow is `wrap`, signed
overflow is `ub`, and `a[i]` is an explicit `ptr_offset` and `deref`.

`slate translate sum.c` prints the result:

```rust
fn sum(a: &[i32], n: u64) -> i32 {
    let mut t: i32 = 0;
    for i in 0..n {
        t += a[i as usize];
    }
    t
}
```

Nothing in the IR says `a` has `n` elements. Analysis infers it from the loop,
which is why lowering can choose `&[i32]` instead of a raw pointer. Where
analysis cannot prove an extent, lowering keeps the C representation.

## Supporting crates

- **`slate-sysroots`** installs target and compiler headers. It owns how those
  headers and SDKs are discovered and installed.
- **`slate-intrinsic-gen`** generates the checked-in catalog that maps C builtin
  aliases to LLVM intrinsics. It owns catalog generation from upstream LLVM and
  Rust sources.
- **`slate-libc-gen`** generates target-specific mappings from C system
  declarations to Rust bindings. It owns the checks for compatible signatures,
  layouts, and values.
- **`slate-cargo-toml`** owns the typed models for the `Cargo.toml` and
  `.cargo/config.toml` files Slate writes.
- **`slate-mutate`** owns the IR mutations used by differential tests.
- **`slate-lints`** owns Slate-specific Rust lints, such as checks that pattern
  matches handle sensitive IR variants explicitly.
