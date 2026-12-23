{
  description = "Development environment and oracle toolchains for Slate";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    rust-overlay = {
      url = "github:oxalica/rust-overlay";
      inputs.nixpkgs.follows = "nixpkgs";
    };
    msvc-wine = {
      url = "github:mstorsjo/msvc-wine/514f8ea34842cd6d831804d0e9658d3a32870ae1";
      flake = false;
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      rust-overlay,
      msvc-wine,
    }:
    let
      # Full oracle coverage (WoW64 wine/msvc-wine + Linux i686) targets x86_64-linux.
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
        overlays = [ rust-overlay.overlays.default ];
      };
      # Single source of truth for nightly pin, components (including rust-src), and targets.
      rustToolchain = pkgs.rust-bin.fromRustupToolchainFile ./rust-toolchain.toml;

      # Oracle targets LLVM/Clang 23 (compiler-headers pin 23.1.4; alive2 requires major 23).
      llvmPkgs = pkgs.llvmPackages_23;

      # Cross-compilers. Nixpkgs uses 4-part GNU triples; Slate's test harness looks for
      # the Debian-style 3-part names (aarch64-linux-gnu-gcc, arm-linux-gnueabihf-gcc).
      aarch64Cc = pkgs.pkgsCross.aarch64-multiplatform.buildPackages.gcc;
      armv7Cc = pkgs.pkgsCross.armv7l-hf-multiplatform.buildPackages.gcc;
      i686Cc = pkgs.pkgsCross.gnu32.buildPackages.gcc;
      aarch64Clang = pkgs.pkgsCross.aarch64-multiplatform.buildPackages.llvmPackages_23.clang;
      armv7Clang = pkgs.pkgsCross.armv7l-hf-multiplatform.buildPackages.llvmPackages_23.clangNoCompilerRtWithLibc;
      i686Clang = pkgs.pkgsCross.gnu32.buildPackages.llvmPackages_23.clang;

      crossAliases = pkgs.runCommand "slate-cross-aliases" { } ''
        mkdir -p $out/bin
        ln -s ${aarch64Cc}/bin/aarch64-unknown-linux-gnu-gcc $out/bin/aarch64-linux-gnu-gcc
        ln -s ${armv7Cc}/bin/armv7l-unknown-linux-gnueabihf-gcc $out/bin/arm-linux-gnueabihf-gcc
        ln -s ${i686Cc}/bin/i686-unknown-linux-gnu-gcc $out/bin/i686-linux-gnu-gcc
        ln -s ${llvmPkgs.clang-unwrapped}/bin/clang-cl $out/bin/clang-cl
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
        # The C oracles must see only the flags Slate passes; nixpkgs' wrappers add
        # -fPIC, _FORTIFY_SOURCE, stack protector and others by default.
        hardeningDisable = [ "all" ];

        packages = [
          rustToolchain
          pkgs.cargo-nextest

          # Host C toolchain & LLVM 23 oracle/test tools (clang, clang-cl, lld-link, llvm-lib, FileCheck).
          pkgs.gcc16
          llvmPkgs.clang
          llvmPkgs.lld
          llvmPkgs.llvm
          llvmPkgs.llvm.dev

          # Cross compilers & user-mode emulators.
          crossAliases
          pkgs.qemu-user

          # Windows/MSVC oracle runner (must support both x86 and x86_64 PE binaries) + msiextract.
          pkgs.wineWow64Packages.stable
          pkgs.msitools
          pkgs.perl
          pkgs.unzip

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
          pkgs.cacert
        ];

        env = {
          SLATE_FILECHECK = "${llvmPkgs.llvm}/bin/FileCheck";
          SLATE_HOST_CLANG = "${llvmPkgs.clang}/bin/clang";
          SLATE_RAW_CLANG = "${llvmPkgs.clang-unwrapped}/bin/clang";
          SLATE_AARCH64_CLANG = "${aarch64Clang}/bin/aarch64-unknown-linux-gnu-clang";
          SLATE_ARMV7_CLANG = "${armv7Clang}/bin/armv7l-unknown-linux-gnueabihf-clang";
          SLATE_I686_CLANG = "${i686Clang}/bin/i686-unknown-linux-gnu-clang";
          # the Linux ARM64 loader needs both glibc and the GCC runtime.
          SLATE_DARLING_QEMU = "${crossAliases}/bin/qemu-aarch64-static -L ${aarch64Cc.libc} -E LD_LIBRARY_PATH=${aarch64Cc.cc.lib}/aarch64-unknown-linux-gnu/lib";
          SLATE_NIX_CROSS_BIN = "${crossAliases}/bin";
          SLATE_MSVC_WINE_SCRIPTS = "${msvc-wine}";
        };

        shellHook = ''
          export CC=${pkgs.gcc16}/bin/gcc
          export PATH="''${XDG_DATA_HOME:-$HOME/.local/share}/slate/darling/current/bin:$PATH"
        '';
      };
    };
}
