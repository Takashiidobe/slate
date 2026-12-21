#!/usr/bin/env python3
import argparse
import os
import platform
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SLATE = ROOT / "target/test-cache/release/slate"
SYSROOTS = (
    ("compiler-headers", "clang"),
    ("compiler-headers", "gcc"),
    ("x86_64-unknown-linux-gnu",),
    ("i686-unknown-linux-gnu",),
    ("aarch64-unknown-linux-gnu",),
    ("armv7-unknown-linux-gnueabihf",),
    ("armv7-unknown-linux-gnueabi",),
    ("x86_64-unknown-linux-musl",),
    ("aarch64-unknown-linux-musl",),
    ("x86_64-unknown-freebsd",),
    ("aarch64-unknown-freebsd",),
    ("x86_64-linux-android",),
    ("aarch64-linux-android",),
)
WINDOWS = (
    ("x86_64-pc-windows-msvc",),
    ("i686-pc-windows-msvc",),
    ("aarch64-pc-windows-msvc",),
    ("thumbv7a-pc-windows-msvc",),
)
DARWIN = ("x86_64-apple-darwin", "aarch64-apple-darwin")


def installed(selection):
    return subprocess.run(
        [SLATE, "sysroot", "doctor", *selection],
        cwd=ROOT,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    ).returncode == 0


def install(selection, *args):
    subprocess.run([SLATE, "sysroot", "install", *selection, *args], cwd=ROOT, check=True)
    subprocess.run([SLATE, "sysroot", "doctor", *selection], cwd=ROOT, check=True)


def msvc_ready(destination):
    return all(
        os.access(destination / "bin" / arch / "cl", os.X_OK)
        for arch in ("x64", "x86", "arm64")
    ) and all(
        (destination / path).is_dir() for path in ("vc/tools/msvc", "kits/10/include", "kits/10/lib")
    )


def install_msvc(scripts, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".slate-msvc-", dir=destination.parent) as temporary:
        staging = Path(temporary) / "msvc"
        local_scripts = Path(temporary) / "scripts"
        shutil.copytree(scripts, local_scripts)
        wrapper = local_scripts / "wrappers/msvcenv.sh"
        wrapper.chmod(wrapper.stat().st_mode | 0o200)
        subprocess.run(
            ["python3", local_scripts / "vsdownload.py", "--major", "18", "--dest", staging],
            cwd=ROOT,
            check=True,
        )
        if not staging.is_dir():
            raise SystemExit("msvc-wine download did not produce an installation")
        subprocess.run(["bash", local_scripts / "install.sh", staging], cwd=ROOT, check=True)
        if not msvc_ready(staging):
            raise SystemExit("msvc-wine did not install the x64, x86, and ARM64 tools")
        try:
            staging.rename(destination)
        except OSError:
            if not msvc_ready(destination):
                raise


def main():
    parser = argparse.ArgumentParser(description="Install Slate's test assets outside the Nix store.")
    parser.parse_args()

    if platform.system() != "Linux" or platform.machine() != "x86_64":
        parser.error("the full oracle setup requires an x86_64 Linux host")
    scripts = os.environ.get("SLATE_MSVC_WINE_SCRIPTS")
    if not scripts:
        parser.error("run this script through nix develop")
    destination = Path(os.environ.get(
        "MSVC_WINE_ROOT", Path.home() / ".local/share/msvc-wine/opt/msvc",
    )).expanduser().absolute()
    needs_msvc = not msvc_ready(destination)
    if needs_msvc and (destination.exists() or destination.is_symlink()):
        parser.error(f"incomplete msvc-wine installation at {destination}; set MSVC_WINE_ROOT to a new path")

    sdk = os.environ.get("OSX_CROSS_SDK")
    if sdk and not Path(sdk).is_dir():
        parser.error(f"OSX_CROSS_SDK is not a directory: {sdk}")

    subprocess.run(
        ["cargo", "build", "--release", "-p", "slate-c2rust", "--target-dir", SLATE.parent.parent],
        cwd=ROOT,
        check=True,
    )
    if not sdk and any(not installed((target,)) for target in DARWIN):
        parser.error("set OSX_CROSS_SDK to a local macOS SDK for the full test profiles")

    for selection in (*SYSROOTS, *WINDOWS):
        if not installed(selection):
            install(selection)
    if sdk:
        for target in DARWIN:
            install((target,), "--sdk", str(Path(sdk).resolve()))
    if needs_msvc:
        install_msvc(Path(scripts), destination)
    print("Slate test assets are ready.")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode) from None
