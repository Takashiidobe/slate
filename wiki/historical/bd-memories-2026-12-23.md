# bd memories removed on 2026-12-23

Superseded: each rule still in force is now in `wiki/concepts/`, a README, or a
skill. This is the original text (slate-5q63.57).

## aggregate-initializer-current-object

C initializer lowering (sema/initializer.rs) models the 'current object' exactly like clang: a designation moves it to the named subobject, and following undesignated items continue inside it and then walk back out one level at a time (fill -> designate -> resume). A GNU [a ... b] range replays the whole remaining designator path over every part of the range, each part merging with what it already holds (Builder::partitions splits overlapping members), but the continuation lands only in the range's last element. Only the scalars an initializer reaches are overwritten; a braced initializer replaces the subobject whole. Since ygrj.4 the walk exists once, in the checker (record_initializer -> plan_braced/walk_fill/walk_place/walk_item): it emits an InitializerPlan of path writes (designated path keeps Range steps; the continuation walk's path uses last_position) into TypeResolver::initializer_plans, and lowering's Builder only executes them (place -> partitions/write). An elided walk into an already-full subobject emits Planned::Open so the empty sub-aggregate still appears. VM roots are re-planned by lowering with bound extents. inferred_array_length runs the same walk with check=false. Verified against clang -emit-llvm; fixture tests/fixtures/clang/linux/x86_64/designated_range_overwrites.c.

## attribute-name-arguments

Attribute arguments that name something are stored as the strongest type possible: a resolved reference (Expr -> BindingId) when they name a C entity (cleanup, malloc deallocator); a String only when they name an assembler symbol (alias, weakref, ifunc). ifunc resolver semantics are left to Slate; malloc(dealloc) must reach the IR as a function attribute Slate can use. weakref applies to functions and variables.

## corpus-debug-tooling-failures

Corpus failures only in debug/profiling tooling (cpython test_gdb, test_perf_profiler) get no beads; name them in the README pass counts. Beads only for behavioral mismatches vs native.

## filecheck-loosen-generated-ids

Absolute ids in FileCheck expectations get loosened in tools/update_filecheck.py, not churned across fixtures. loosen_ids() binds a FileCheck numeric variable per distinct id (TagId->TAG, FileId->FILE, NodeId->NODE) on first sight and back-references it after, so cross-references survive while the absolute number stops mattering; tag[N]/decl[N] labels and the spelling=/expansion= file id in --show-spans output get a plain {{[0-9]+}}. A repeat inside the SAME CHECK directive must also fall back to {{[0-9]+}} -- FileCheck rejects a numeric variable used in the directive that defines it. Reach for this whenever a change renumbers ids corpus-wide (adding a predefine layer shifts every FileId; adding a header declaration shifts every tag/decl/node id).

## foldable-builtins-table

src/sema/builtins.rs FOLDABLE_BUILTINS is a hand-owned mirror of the builtins clang's ExprConstant.cpp evaluates (case Builtin::BI*/X86::BI* labels, last synced at llvm 58dd40228595) plus __builtin_choose_expr. A static assertion call whose callee is not in it gets diagnosed as non-constant, so a missing foldable builtin causes a false positive: add GCC-only foldable builtins here. Keep it sorted (binary_search, LC_ALL=C order).

## hir-rewrite-slate-5exy-29-is-judged-by

HIR rewrite (slate-5exy.29) is judged by simplification: translate time on sqlite3 roughly unchanged (existing corpus benchmark), fewer NodeId-keyed TypeResolver tables (27 after 3.5.3), fewer missing-fact Internal errors in lowering (31 after 3.5.3), checker/lowering disagreement bugs fixed. Measure once at the end of the rewrite, not per phase. wiki/concepts/hir.md Goals and measures.

## ir-required-constant-folding

IR sema folds only layout queries and expressions required to be constant (such as array bounds and _BitInt widths). Never optimize ordinary source arithmetic, casts, comparisons, or control expressions: preserve programmer structure for Rust translation, including 1 + 2 and sizeof(int) * 8 as operations with only the sizeof leaf folded.

## ir-rule-2026-12-20-no-side-tables

IR rule (2026-12-20): no side tables. A node may hold a reference into an arena (types, c_types, macro expansions, comments) but no map keyed by NodeId; existing NodeId-keyed tables in Module/CTypeTable are debt tracked in slate-xw0x.24. Comments: CommentRef on nodes into a Module arena (text off the node for cache), floating comments re-anchor on deletion (slate-xw0x.25). We print Rust with our own prettyplease-style printer, not rustfmt.

## kernel-qemu-boot

Boot ~/slate-translated/slate-linux with 'timeout 15 python3 run-qemu.py ... < /dev/null' (native boots in ~2s); add 'earlyprintk=serial,ttyS0 keep_bootcon' if silent. Never pkill -f run-qemu.py from a command containing that string.

## kernel-verify

Linux kernel parse check: only 'python3 crates/slate-parser/tools/c_corpus_sweep.py linux --flavor clang', once after ALL open kernel blocker beads close (10+ min). Per bead: rerun slate-parser on the bead's example TU. For slate-f2zu.14.*: never rerun tools/corpus/e2e.py linux until the epic is empty; per bead write a failing differential fixture.

## linux-translation-lives-in-slate-translated-slate-linux

Linux translation lives in ~/slate-translated/slate-linux, its own git repo (cargo-target/ ignored; ~/slate-translated itself is not a repo since slate-zlib/slate-sqlite are separate repos). For a kernel fix: re-translate only the affected shards from shards/<name>/compile_commands.json (translate-project --crate-type staticlib, falling back to no --crate-type on 'defines main'; output dir must be named crate or Cargo.toml's package name changes), cargo check with CARGO_TARGET_DIR=shards/<name>/cargo-target, then commit with the bead id and slate commit. Run e2e.py with --out ~/slate-translated/slate-linux.

## msvc-clang-cl-priority

MSVC-style C support targets clang-cl first: slate --flavor=clang -target=*-windows-msvc should match clang --target=*-windows-msvc. cl.exe-only behaviour is a separate, lower-priority bucket. Sweep gaps split into v74.1 (clang-cl) and v74.2 (MSVC-only). The cl.exe oracle (msvc-wine 14.51 / UCRT 10.0.26100.0) and the xwin sysroot can have different CRT versions (see v74.3).

## native-compiler-bugs-found-while-fuzzing-clang-miscompiles

Native-compiler bugs found while fuzzing (clang miscompiles where clang-to-clang native legs fail, not slate bugs) go in ~/Projects/rust-improvements/clang-bugs as one standalone .c repro per bug, with a trailing comment: variants table, IR evidence, and how slate found it. No slate bead.

## no-flaky-sanitizer-fixtures

Never add fixtures whose result depends on scheduling (TSan races flake ~10%); prove sanitizer wiring with a deterministic case like ASan heap overflow, delete flaky ones.

## parser-preserves-structure

Slate-parser's job is to preserve as much structured data as possible while parsing (e.g. inline asm operands, decoded constraints). Rust translation is Slate's job; its sole frontend consumes slate-parser's typed IR directly. Design parser/AST work around fidelity to the C source, not around Rust's shapes. Sema is secondary and can be lax: input C is assumed mostly valid (it comes with a compile_commands.json).

## preserve-c-dead-code-no-lowering-artifacts

Slate keeps generated Rust close to 1:1 with the C. Dead code the programmer wrote (statements after a return, discarded expressions, empty branches) must be preserved in the Rust, not cleaned up. Lowering must not emit artifacts of its own (placeholder blocks, duplicate returns, unused synthetic lets): fix them where lowering creates them instead of adding or keeping a Rust cleanup rule. A Rust post-pass is only for global facts lowering cannot know yet, must only touch generated code, and the set of such rules should be kept as small as possible.

## real-builds-over-old-config

When moving a corpus to real compile_commands.json, accept flag-driven output diffs; one quick sanity comparison, no attribution runs.

## slate-is-nightly-only-rustc-1-100-nightly

Slate is nightly-only (rustc 1.100 nightly). C-variadic definitions (unsafe extern "C" fn f(n: i32, mut args: ...)) are stable with no feature gate; read args with VaList::next_arg::<T>() (the old .arg() name no longer exists).

## sysroot-multiarch-is-cross-triplet

SysrootLayout::Unix { multiarch } in src/target_registry.rs is probed as <sysroot>/usr/<triplet>/include (Debian cross-toolchain-base layout that slate-sysroots installs), NOT Debian multiarch usr/include/<triplet>. i686 = i686-linux-gnu (Debian i386 cross packages), armv7 gnueabi = arm-linux-gnueabi (armel), gnueabihf = arm-linux-gnueabihf (armhf). Clang's i386-linux-gnu multiarch search is irrelevant here.

## test-slate-analysis-ir-ir-transform-passes-with

Test slate-analysis IR -> IR transform passes with FileCheck fixtures in crates/slate-analysis/tests/fixtures/transforms/<pass>/*.ir (run by transform_ir_filecheck), not inline Rust unit tests.

## test-suites-sequential

Run test suites one at a time. Many suites use their own worker threads and can saturate the machine. Wait for each suite to finish before starting the next, including across nextest profiles.

## triage-beads-that-only-change-diagnostics-duplicate-errors

Triage: beads that only change diagnostics (duplicate errors, spurious warnings) on input whose accept/reject and IR are already right are deferred, not auto; revisit when a -Werror corpus build or diagnostic parity needs them (user decision 2026-12-05).

## triage-policy-user-2026-12-07-slate-may

Triage policy (user, 2026-12-07): slate may be more permissive than the reference compiler. A bead whose only gap is a missing diagnostic (rejecting or warning on code that already translates correctly) is closed as won't-fix, not designed. Examples: slate-3amj.5.27, slate-parser-dyd.49.1.

## update-filecheck-py-target-t-narrows-a-shared

update_filecheck.py --target T narrows a shared multi-target SLATE-FILECHECK-BEGIN block to T only; when regenerating from a failing run, pass every target the block lists (repeat --target) or regenerate without --target on a block that already lists them

## wiki-rules

Wiki: concept pages hold durable rules only (tables/bullets, decisions, invariants, code pointers; no narration, cross-link instead of repeating). Corpus reports, snapshots, one-off fixes go in llog/beads. A fact you had to probe (oracle behavior, flag defaults) that the wiki lacked goes into wiki/concepts with the change.

## windows-calling-conventions-vectorcall-stdcall-fastcall-this

Windows calling conventions (__vectorcall, __stdcall, __fastcall, __thiscall, and similar *call ABIs): slate lowers only signatures whose pass shapes rustc already handles like clang/MSVC, and barriers the rest permanently. Do not work around rustc (signature flattening, c_shim bridges) and do not plan rustc patches for these gaps; ignore them. Decided 2026-10-24 on slate-ck8y.

## x86-register-table-mirror

src/target/x86.rs GCC_REGISTER_NAMES / ADDITIONAL_REGISTER_NAMES are a hand-maintained mirror of GCCRegNames / AddlRegNames in llvm-project clang/lib/Basic/Targets/X86.cpp (last synced at llvm 58dd40228595). Indices must match clang's GCC hard-register numbering exactly. decode_register mirrors TargetInfo::isValidGCCRegisterName (strip %/#, numeric index via auto radix, canonical, then additional names). Not generated from TableGen on purpose: clang's accepted names are C++ arrays and X86RegisterInfo.td has a different register set. When syncing, diff the arrays against X86.cpp; widths (Low8/High8/Bits16/32/64) are ours and must follow the spelling.

## zlib-regen

Regenerate ~/slate-translated/slate-zlib only when asked, in place (never a scratch dir): SLATE_SYSROOTS=$HOME/.local/share/slate/sysroots target/test-cache/release/slate translate-project --merge --manifest tools/corpus/manifests/zlib.json --check-projection 64 ~/c-corpus/zlib ~/slate-translated/slate-zlib. Closing slate-f2zu.9.* beads: passing merge fixtures + --check-projection 64 is enough; no validate_merge.py unless asked.
