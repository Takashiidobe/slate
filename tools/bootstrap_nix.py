#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import platform
import shutil
import subprocess
import tempfile
import urllib.error
import urllib.request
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
# Pinned so the oracle matches slate-ir's msvc_19.52 predefines; without these
# vsdownload.py installs whatever toolset Microsoft currently ships.
MSVC_PACKAGES = (
    "Microsoft.VisualStudio.Component.VC.14.52.x86.x64",
    "Microsoft.VisualStudio.Component.VC.14.52.ARM64",
)
WINDOWS_SDK = "10.0.26100"
DARWIN = ("x86_64-apple-darwin", "aarch64-apple-darwin")

DARLING_BUILD = "20261221-a187a99405"
DARLING_URL = (
    "https://objectstorage.eu-frankfurt-1.oraclecloud.com/n/frkl6trjljgg/b/darlinghq/o"
    f"/nightly/{DARLING_BUILD[:8]}"
)
DARLING_ARCHIVES = {
    "host-x86_64": "fabf08eabea6bb88a5efe7179ea322e659030bcc7e36de1ff3158b7d795a185e",
    "host-arm64": "f14cc865ebce3c808c5acc4df1e6ddf6a3290b260bd68cb2fd44b442bfff2e76",
    "macho": "161a0e9abbff85db2687f0ff735be29be033ccfc26876ee3e87f875be1cbc1b3",
}


def unpack_darling(stage, component, checksum):
    archive = stage / f"darling-{DARLING_BUILD}-{component}.tar.xz"
    local = os.environ.get("SLATE_DARLING_ARCHIVES")
    url = Path(local).resolve().as_uri() if local else DARLING_URL
    print(f"Fetching {archive.name}", flush=True)
    digest = hashlib.sha256()
    with urllib.request.urlopen(f"{url}/{archive.name}", timeout=90) as response:
        with archive.open("wb") as output:
            while chunk := response.read(1024 * 1024):
                digest.update(chunk)
                output.write(chunk)
    if digest.hexdigest() != checksum:
        raise SystemExit(f"SHA-256 mismatch for {archive.name}")
    destination = stage / ("darling-arm64" if component == "host-arm64" else "darling")
    destination.mkdir(exist_ok=True)
    subprocess.run(
        ["tar", "-xJf", archive, "--strip-components=3", "--no-same-owner", "-C", destination],
        check=True,
    )
    archive.unlink()


def check_darling(directory):
    loader = directory / "darling-arm64/libexec/darling/bin/mldr"
    if not os.access(loader, os.X_OK):
        raise SystemExit(f"missing ARM64 Darling loader at {loader}")
    status = subprocess.check_output([directory / "bin/darling", "status", "--json"])
    info = json.loads(status)
    if not {"arm64", "x86_64"}.issubset(info["image"]["slices"]):
        raise SystemExit(f"Darling image at {directory} lacks the required macOS slices")


def install_darling():
    data = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
    base = data.absolute() / "slate/darling"
    version = base / DARLING_BUILD
    base.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".install-", dir=base) as temporary:
        stage = Path(temporary) / "build"
        if not version.exists():
            stage.mkdir()
            for component, checksum in DARLING_ARCHIVES.items():
                unpack_darling(stage, component, checksum)
            launcher = stage / "bin/darling"
            launcher.parent.mkdir()
            launcher.write_text(
                '#!/bin/sh\n'
                'root=$(dirname "$(dirname "$0")")\n'
                'export DARLING_ROOTLESS=1\n'
                'export DPREFIX="${DPREFIX:-$root/prefix}"\n'
                'exec "$root/darling/bin/darling" "$@"\n'
            )
            launcher.chmod(0o755)
            check_darling(stage)
            stage.rename(version)
        else:
            check_darling(version)
        current = Path(temporary) / "current"
        current.symlink_to(DARLING_BUILD)
        current.replace(base / "current")
    print(f"Darling {DARLING_BUILD} ready in {base / 'current/bin'}")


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
            [
                "python3", local_scripts / "vsdownload.py", "--major", "18",
                "--sdk-version", WINDOWS_SDK, "--dest", staging, *MSVC_PACKAGES,
            ],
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
    parser.add_argument("--darling-only", action="store_true", help="install just the macOS runner")
    args = parser.parse_args()

    if platform.system() != "Linux" or platform.machine() != "x86_64":
        parser.error("the full oracle setup requires an x86_64 Linux host")
    if args.darling_only:
        install_darling()
        return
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
    install_darling()
    print("Slate test assets are ready.")


if __name__ == "__main__":
    try:
        main()
    except urllib.error.URLError as error:
        raise SystemExit(f"Darling download failed: {error}. Set SLATE_DARLING_ARCHIVES for local archives.") from None
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode) from None
