#!/usr/bin/env python3
import argparse
import json
import re
import subprocess
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SLATE = ROOT / "target/test-cache/release/slate"
CORPUS = Path.home() / "c-corpus"
TRANSLATED = Path.home() / "slate-translated"
SQLITE_MODULAR_BUILD = TRANSLATED / "sqlite-modular-build"
SQLITE_BUILD_TOOLS = {"mkkeywordhash.c", "jimsh0.c", "lemon.c", "mksourceid.c"}


SQLITE_SHELL_LIBS = ["z", "readline", "ncurses", "m", "dl"]


def translate(arguments, source, out):
    command = [str(SLATE), "translate-project", *arguments, str(source), str(out)]
    print("$", " ".join(command), flush=True)
    subprocess.run(command, cwd=ROOT, check=True, stdout=subprocess.DEVNULL)


def replace_once(text, old, new, path):
    if text.count(old) != 1:
        raise SystemExit(f"{path}: expected one {old!r}")
    return text.replace(old, new)


def write_database(path, entries):
    path.write_text(json.dumps(entries, indent=1) + "\n")
    return ["--compile-commands", str(path)]


def regen_sqlite(scratch, out):
    core = [entry for entry in json.loads((SQLITE_MODULAR_BUILD / "compile_commands.json").read_text())
            if Path(entry["file"]).name not in SQLITE_BUILD_TOOLS]
    shell = [entry for entry in json.loads((CORPUS / "sqlite/build-clang/compile_commands.json").read_text())
             if Path(entry["file"]).name == "shell.c"]
    if len(shell) != 1:
        raise SystemExit("build-clang/compile_commands.json must contain one shell.c entry")
    source = CORPUS / "sqlite"
    translate([*write_database(scratch / "core.json", core), "--crate-type", "cdylib"], source, out)
    translate(write_database(scratch / "shell.json", shell), source, scratch / "shell")

    shell_lines = (scratch / "shell/src/main.rs").read_text().splitlines(keepends=True)
    attributes = [line for line in shell_lines if line.startswith("#![")]
    (out / "src/shell.rs").write_text("".join(shell_lines[len(attributes):]))
    library = (out / "src/lib.rs").read_text()
    (out / "src/main.rs").write_text("".join(attributes) + library.rstrip("\n") + "\n\nmod shell;\n")

    build = out / "build.rs"
    links = "".join(f'    println!("cargo:rustc-link-lib={lib}");\n'
                    f'    println!("cargo:rustc-link-arg-bin=slate-sqlite=-l{lib}");\n' for lib in SQLITE_SHELL_LIBS)
    text = replace_once(build.read_text(), "fn main() {\n", "fn main() {\n" + links, build)
    cdylib = '        println!("cargo:rustc-link-arg-cdylib=-Wl,-z,nostart-stop-gc");\n'
    text = replace_once(text, cdylib, cdylib + '        println!("cargo:rustc-link-arg-bins=-Wl,-z,nostart-stop-gc");\n',
                        build)
    build.write_text(text)

    manifest = out / "Cargo.toml"
    text, count = re.subn(r'^\[package\]\nname = "[^"]*"\n', '[package]\nname = "slate-sqlite"\n',
                          manifest.read_text(), flags=re.M)
    if count != 1:
        raise SystemExit(f"{manifest}: expected one [package] name")
    text = replace_once(text, "autobins = false\n", "", manifest)
    text = replace_once(text, "[lib]\n", '[lib]\nname = "sqlite_generated"\n', manifest)
    manifest.write_text(text)


def regen_zlib(scratch, out):
    translate(["--manifest", str(ROOT / "tools/corpus/manifests/zlib.json"), "--merge"], CORPUS / "zlib", out)


PROJECTS = {
    "sqlite": (regen_sqlite, TRANSLATED / "slate-sqlite"),
    "zlib": (regen_zlib, TRANSLATED / "slate-zlib"),
}


def main():
    parser = argparse.ArgumentParser(description="Regenerate a published translation in ~/slate-translated.")
    parser.add_argument("projects", nargs="+", choices=sorted(PROJECTS))
    parser.add_argument("--out", type=Path, help="output directory (one project only)")
    parser.add_argument("--no-build", action="store_true", help="use the existing release slate binary")
    args = parser.parse_args()
    if args.out and len(args.projects) > 1:
        parser.error("--out takes one project")
    if not args.no_build:
        subprocess.run(["cargo", "build", "--release", "--bin", "slate"], cwd=ROOT, check=True)
    for name in args.projects:
        regen, out = PROJECTS[name]
        out = args.out or out
        start = time.perf_counter()
        with tempfile.TemporaryDirectory(prefix=f"slate-regen-{name}-") as scratch:
            regen(Path(scratch), out)
        print(f"{name}: translated into {out} in {time.perf_counter() - start:.1f} s", flush=True)


if __name__ == "__main__":
    main()
