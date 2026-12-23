# Setup

Run builds and tests from the workspace root. Nix and Rustup both use
`rust-toolchain.toml` for the nightly, components, and Rust targets.

## Set up with Nix on x86-64 Linux

On the second machine, install Git and Nix with flakes enabled, then clone the
repository. From the workspace root, point `OSX_CROSS_SDK` at your local macOS
SDK and run the bootstrap in the devShell:

```sh
export OSX_CROSS_SDK=/path/to/MacOSX26.1.sdk
nix develop -c python3 tools/bootstrap_nix.py
```

Stay at the terminal for the Microsoft license prompts. The bootstrap builds
Slate, checks its installed compiler headers and sysroots, and installs the
missing assets. It also installs the MSVC oracle under
`~/.local/share/msvc-wine/opt/msvc` or the path in `MSVC_WINE_ROOT`. Re-run
the same command after an interruption. Existing valid installations are
reused. Keep the macOS SDK at the registered path, since Slate links to it.

The bootstrap also installs the pinned rootless Darling nightly for macOS
lowering fuzz. The shell adds the launcher to PATH, uses unwrapped Clang for
Mach-O linking and supplies QEMU with the Nix ARM64 glibc and GCC libraries.
Slate passes the emulator settings only to ARM64 Darling processes. To add
Darling to an existing setup without rebuilding Slate or installing MSVC,
run `nix develop -c python3 tools/bootstrap_nix.py --darling-only`.

See [Run macOS lowering fuzz](#run-macos-lowering-fuzz) for host requirements,
manual installation and verification.

Run the release profiles through the same flake:

```sh
nix develop -c cargo nextest run --release --profile slate
nix develop -c cargo nextest run --release --profile parser
nix develop -c cargo nextest run --release --profile targets
nix develop -c cargo nextest run --release --profile msvc
```

The `targets` profile runs Linux x86-64, i686, AArch64, and ARMv7 fixtures.
The `msvc` profile runs x86-64 and i686 Windows fixtures under Wine and
build-checks ARM64 Windows fixtures. Check the output for skipped toolchains
when validating a fresh machine.
Tests that use optional external projects, such as the zlib projection sample,
still need their separately configured checkout.

The flake uses Nix's standard binary cache. Some locked toolchain outputs may
need a local build on first use. If you have a signed shared cache, configure
its URL and public key using `extra-substituters` and
`extra-trusted-public-keys` in your Nix configuration. Cache Nix store outputs
only. Keep the Microsoft assets and macOS SDK local.
[Nix binary cache setup](https://nix.dev/guides/recipes/add-binary-cache.html)

## Build Slate

Install a native C toolchain and its development libraries. On Linux, have `gcc`
and the system linker on `PATH`. Install Cargo nextest to run the tests.

```sh
cargo install cargo-nextest --locked
cargo build --release -p slate-c2rust
```

The release binary is `target/test-cache/release/slate`.

## Set up test tools on Linux

Install the tools for the profiles you run and make sure their executables are
on `PATH`. If you install a tool outside the system directories, add its
containing directory to `PATH` in your shell's startup configuration.

- `clang` compiles C fixtures for comparison with the generated Rust.
- `gcc` compiles GCC-specific fixtures for comparison.
- `FileCheck` checks parser and translator output. Some distributions put it in
  a separate LLVM tools directory.
- GCC multilib support and 32-bit C development libraries let Clang and GCC link
  i686 binaries with `-m32`.
- `aarch64-linux-gnu-gcc` links AArch64 Linux binaries. Install its target C
  libraries at `/usr/aarch64-linux-gnu`.
- `qemu-aarch64-static` runs AArch64 Linux binaries.
- `arm-linux-gnueabihf-gcc` links ARMv7 Linux binaries. Install a toolchain with
  a sysroot that `arm-linux-gnueabihf-gcc -print-sysroot` can locate.
- `qemu-arm-static` runs ARMv7 Linux binaries.
- `wine` runs MSVC and the Windows test executables. Enable support for both x86
  and x86-64 executables.
- `clang-cl` compiles C runtime code for generated Windows crates.
- `lld-link` links the generated Windows binaries.
- `llvm-lib` creates Windows library archives.

### Install MSVC and the Windows SDK

Use
[msvc-wine](https://github.com/mstorsjo/msvc-wine#build-instructions-for-local-installation)
to install MSVC and the Windows SDK in `~/.local/share/msvc-wine/opt/msvc`. The
harness uses that location to find `cl.exe` for x64, x86, and ARM64 and selects
the compiler for each test.

### Install test headers

After building Slate, install the headers for the compiler flavors and targets
you test.

#### Clang and GCC compiler headers

```sh
target/test-cache/release/slate sysroot install compiler-headers clang
target/test-cache/release/slate sysroot install compiler-headers gcc
```

#### Linux

```sh
target/test-cache/release/slate sysroot install x86_64-unknown-linux-gnu
target/test-cache/release/slate sysroot install i686-unknown-linux-gnu
target/test-cache/release/slate sysroot install aarch64-unknown-linux-gnu
target/test-cache/release/slate sysroot install armv7-unknown-linux-gnueabihf
target/test-cache/release/slate sysroot install armv7-unknown-linux-gnueabi
target/test-cache/release/slate sysroot install x86_64-unknown-linux-musl
target/test-cache/release/slate sysroot install aarch64-unknown-linux-musl
```

#### Windows

These commands install the MSVC and Windows SDK headers that Slate reads. Use
the MSVC and SDK installation above to compile and link the test programs.

```sh
target/test-cache/release/slate sysroot install compiler-headers msvc x86_64-pc-windows-msvc
target/test-cache/release/slate sysroot install compiler-headers msvc i686-pc-windows-msvc
target/test-cache/release/slate sysroot install compiler-headers msvc aarch64-pc-windows-msvc
target/test-cache/release/slate sysroot install compiler-headers msvc thumbv7a-pc-windows-msvc
```

#### FreeBSD and Android

```sh
target/test-cache/release/slate sysroot install x86_64-unknown-freebsd
target/test-cache/release/slate sysroot install aarch64-unknown-freebsd
target/test-cache/release/slate sysroot install x86_64-linux-android
target/test-cache/release/slate sysroot install aarch64-linux-android
```

#### macOS

On macOS, Slate locates the SDK from Xcode or the Command Line Tools. On Linux,
append `--sdk /path/to/MacOSX.sdk` to each command to use a local SDK.

```sh
target/test-cache/release/slate sysroot install x86_64-apple-darwin
target/test-cache/release/slate sysroot install aarch64-apple-darwin
```

### Run macOS lowering fuzz

On x86-64 Linux, the [Darling nightly](https://downloads.darlinghq.org/#/nightly/)
runs Intel macOS binaries directly and ARM64 binaries with QEMU. The
prebuilt Linux tools need a glibc host with the standard Linux ELF loader,
libstdc++ and unprivileged user namespaces. The devShell supplies the
cross-toolchain but the downloaded host binaries still need these host
facilities. Register the macOS SDK for both targets as described above.

**Without Nix**, install Python 3, GNU tar, xz, Clang, LLD and LLVM tools.
For ARM64 install QEMU user mode and the ARM64 Linux glibc and GCC runtime
libraries. Slate looks for `/usr/bin/qemu-aarch64` and
`/usr/aarch64-linux-gnu/lib/ld-linux-aarch64.so.1`. Install the same pinned
runner as the Nix bootstrap and select it for your current shell:

```sh
python3 tools/bootstrap_nix.py --darling-only
export PATH="${XDG_DATA_HOME:-$HOME/.local/share}/slate/darling/current/bin:$PATH"
```

The installer verifies SHA-256 for the universal Mach-O image and the two
Linux host archives from build `20261221-a187a99405`. It installs them under
`${XDG_DATA_HOME:-$HOME/.local/share}/slate/darling/<build>`, checks both
image slices and the ARM64 loader, then switches the `current` symlink.
The launcher uses a separate rootless prefix unless you set `DPREFIX`.
It leaves any system Darling installation alone. For an offline install,
set `SLATE_DARLING_ARCHIVES` to a directory containing the original three
`darling-20261221-a187a99405-{host-x86_64,host-arm64,macho}.tar.xz` files.
The same checksums apply.

**Verify either setup** from the workspace root inside `nix develop` or
the manual shell:

```sh
darling status --json
cargo nextest r --release --profile darwin
cargo build --release -p slate-fuzz
target/test-cache/release/slate-fuzz fuzz-lowering --target x86_64-apple-darwin --mode expr --cases 100
target/test-cache/release/slate-fuzz fuzz-lowering --target aarch64-apple-darwin --mode expr --cases 100
darling shutdown
```

Check that `image.slices` includes `x86_64` and `arm64` and both summaries
include a `ran` line with nonzero inputs. A successful object-only run
does not verify execution. If it falls back to compilation, check the SDK,
launcher on PATH, QEMU and loader. For nonstandard locations, prefix the
ARM64 command with `DARLING_EMULATOR_ARM64` and
`DARLING_EMULATOR_ARM64_LOADER` as shown in `crates/slate-fuzz/README.md`.

### Install Rust sources

Install `rust-src` to run the freestanding tests in the full `slate` profile.

```sh
rustup component add rust-src
```

## Choose a test profile

```sh
cargo nextest run --release --profile slate
```

Replace `slate` with the profile you need. Run `slate` and `parser` before
committing work that affects both crates. Add `merge` for changes to `--merge`
or its fixtures.

| Profile    | What it runs                                                                                               | What to install                                                                                                                                                                        |
| ---------- | ---------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `slate`    | Translator differential, corpus, and project tests, including cross-target tests                           | `clang`, `gcc`, `FileCheck`, `rust-src`, i686 multilib, `aarch64-linux-gnu-gcc`, `qemu-aarch64-static`, `wine`, MSVC, Windows SDK, `clang-cl`, `lld-link`, `llvm-lib`, fixture headers |
| `parser`   | Parser and preprocessor fixtures across compiler flavors                                                   | `FileCheck`, fixture headers                                                                                                                                                           |
| `merge`    | Multi-target project merge fixtures and host comparisons                                                   | `clang`, `FileCheck`, fixture headers                                                                                                                                                  |
| `clang`    | Both crates' Clang fixtures on x86-64, i686, and AArch64 Linux                                             | `clang`, `FileCheck`, i686 multilib, `aarch64-linux-gnu-gcc`, `qemu-aarch64-static`, fixture headers                                                                                   |
| `gcc`      | Both crates' GCC fixtures on x86-64, i686, and AArch64 Linux                                               | `gcc`, `clang`, `FileCheck`, i686 multilib, `aarch64-linux-gnu-gcc`, `qemu-aarch64-static`, fixture headers                                                                            |
| `msvc`     | Both crates' MSVC fixtures. Runs x86-64 and i686 Windows programs and build-checks ARM64 Windows programs. | `FileCheck`, `wine`, MSVC, Windows SDK, `clang-cl`, `lld-link`, `llvm-lib`, fixture headers                                                                                            |
| `i686`     | Translator differential fixtures on i686 Linux                                                             | `clang`, `FileCheck`, i686 multilib, fixture headers                                                                                                                                   |
| `aarch64`  | Translator differential fixtures on AArch64 Linux                                                          | `clang`, `FileCheck`, `aarch64-linux-gnu-gcc`, `qemu-aarch64-static`, fixture headers                                                                                                  |
| `arm`      | Translator differential fixtures on ARMv7 Linux                                                            | `clang`, `FileCheck`, `arm-linux-gnueabihf-gcc`, `qemu-arm-static`, fixture headers                                                                                                    |
| `targets`  | Translator differential fixtures on x86-64, i686, AArch64, and ARMv7 Linux                                 | `clang`, `FileCheck`, i686 multilib, `aarch64-linux-gnu-gcc`, `qemu-aarch64-static`, `arm-linux-gnueabihf-gcc`, `qemu-arm-static`, fixture headers                                     |
| `darwin`   | Translator differential and bidirectional fixtures on x86-64 and ARM64 macOS | `clang`, `ld64.lld`, `FileCheck`, both Darwin Rust targets, macOS SDK, `llvm-ar`, Darling and ARM64 QEMU |
| `mutation` | Host differential tests on mutated IR                                                                      | `clang`, host C toolchain, fixture headers                                                                                                                                             |
| `default`  | Workspace tests outside the dedicated merge and mutation tests                                             | `slate` profile dependencies, `parser` profile dependencies                                                                                                                            |

See [Testing](testing.md) for fixture selection and triage.
