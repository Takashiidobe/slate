{
  description = "Development environment and oracle toolchains for Slate";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    rust-overlay = {
      url = "github:oxalica/rust-overlay";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      rust-overlay,
    }:
    let
      # Full oracle coverage (WoW64 wine/msvc-wine + Linux i686) targets x86_64-linux.
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
        overlays = [ rust-overlay.overlays.default ];
      };
      lib = pkgs.lib;

      # Single source of truth for nightly pin, components (including rust-src), and targets.
      rustToolchain = pkgs.rust-bin.fromRustupToolchainFile ./rust-toolchain.toml;

      # Oracle targets LLVM/Clang 23 (compiler-headers pin 23.1.4; alive2 requires major 23).
      # Verify the exact attribute name on your nixpkgs pin (e.g. llvmPackages_23).
      llvmPkgs = pkgs.llvmPackages_23;

      # Cross-compilers. Nixpkgs uses 4-part GNU triples; Slate's test harness looks for
      # the Debian-style 3-part names (aarch64-linux-gnu-gcc, arm-linux-gnueabihf-gcc).
      aarch64Cc = pkgs.pkgsCross.aarch64-multiplatform.buildPackages.gcc;
      armv7Cc = pkgs.pkgsCross.armv7l-hf-multiplatform.buildPackages.gcc;
      i686Cc = pkgs.pkgsCross.gnu32.buildPackages.gcc;

      crossAliases = pkgs.runCommand "slate-cross-aliases" { } ''
        mkdir -p $out/bin
        ln -s ${aarch64Cc}/bin/aarch64-unknown-linux-gnu-gcc $out/bin/aarch64-linux-gnu-gcc
        ln -s ${armv7Cc}/bin/armv7l-unknown-linux-gnueabihf-gcc $out/bin/arm-linux-gnueabihf-gcc
        ln -s ${i686Cc}/bin/i686-unknown-linux-gnu-gcc $out/bin/i686-linux-gnu-gcc
        # Slate invokes qemu-*-static; symlink if nixpkgs only provides non-static names.
        for arch in aarch64 arm; do
          if [ -x ${pkgs.qemu-user}/bin/qemu-$arch-static ]; then
            ln -s ${pkgs.qemu-user}/bin/qemu-$arch-static $out/bin/qemu-$arch-static
          else
            ln -s ${pkgs.qemu-user}/bin/qemu-$arch $out/bin/qemu-$arch-static
          fi
        done
      '';
    in
    {
      devShells.${system}.default = pkgs.mkShell {
        packages = [
          rustToolchain
          pkgs.cargo-nextest

          # Host C toolchain & LLVM 23 oracle/test tools (clang, clang-cl, lld-link, llvm-lib, FileCheck).
          pkgs.gcc
          llvmPkgs.clang-unwrapped
          llvmPkgs.lld
          llvmPkgs.llvm
          llvmPkgs.llvm.dev

          # Cross compilers & user-mode emulators.
          aarch64Cc
          armv7Cc
          i686Cc
          crossAliases
          pkgs.qemu-user

          # Windows/MSVC oracle runner (must support both x86 and x86_64 PE binaries) + msiextract.
          pkgs.wineWow64Packages.stable
          pkgs.msitools

          # Scripts, docs, and optional alive2 build tools.
          pkgs.coreutils
          pkgs.git
          pkgs.jq
          pkgs.mdbook
          pkgs.nodejs_22
          pkgs.python3
          pkgs.cmake
          pkgs.ninja
          pkgs.pkg-config
        ];

        env = {
          SLATE_FILECHECK = "${llvmPkgs.llvm.dev}/bin/FileCheck";
        };

        shellHook = ''
          # NOTE: First-time setup (not managed by Nix due to licensing / size):
          #   1. Run `cargo build --release -p slate-c2rust` and install sysroots with
          #      `target/test-cache/release/slate sysroot install ...` (see docs/src/setup.md).
          #   2. For MSVC differential oracles, install msvc-wine to
          #      "''${MSVC_WINE_ROOT:-$HOME/.local/share/msvc-wine/opt/msvc}"
          #      (see wiki/concepts/msvc-oracle.md).
          #
          # TODO (tracked in slate-5q63.52):
          #   - Replace hardcoded /usr/aarch64-linux-gnu and /usr/lib32 assumptions in
          #     crates/slate/tests/support/mod.rs, tools/corpus/validate_merge.py, and
          #     crates/slate-parser/tools/c_corpus_setup.py.
          #   - Confirm exact llvmPackages_23, gcc (16.x), wineWow64Packages, and qemu-user
          #     attribute names / binary paths once evaluated with nix on another host.
          echo "Slate devShell ready (rustc: $(rustc --version))"
        '';
      };
    };
}
