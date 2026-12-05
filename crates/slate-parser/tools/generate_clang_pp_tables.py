#!/usr/bin/env python3
"""Regenerate src/pp/has_checks/clang.rs.

Asks the installed clang which warning groups `__has_warning` knows (the
candidates are `diagtool tree`'s), which identifiers `__is_identifier`
treats as keywords in each C mode (the candidates are every identifier-shaped
string in libclang-cpp), and which builtins `__has_constexpr_builtin` reports
per target and with -fms-extensions (the candidates add the target builtin
prefixes, which libclang-cpp stores apart from the names). Each keyword or
builtin is sorted into the `KeywordModes` or `ConstexprModes` of the modes
where clang admits it; one that fits none is an error.
"""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "src" / "pp" / "has_checks" / "clang.rs"
IDENTIFIER = re.compile(rb"[A-Za-z_][A-Za-z0-9_]{1,40}")
STANDARDS = [(year, gnu) for year in ["89", "99", "11", "17", "23", "2y"] for gnu in [False, True]]
MODES = [(year, gnu, ms) for year, gnu in STANDARDS for ms in [False, True]]
CATEGORIES = {
    "Always": lambda year, gnu, ms: True,
    "Microsoft": lambda year, gnu, ms: ms,
    "C99": lambda year, gnu, ms: year != "89",
    "C23": lambda year, gnu, ms: year in ("23", "2y"),
    "Gnu": lambda year, gnu, ms: gnu,
    "GnuOrC99": lambda year, gnu, ms: gnu or year != "89",
    "GnuOrC23": lambda year, gnu, ms: gnu or year in ("23", "2y"),
}


def run(command, stdin=None):
    return subprocess.run(command, capture_output=True, check=False, text=True, input=stdin).stdout


def probe(arguments, lines):
    with tempfile.TemporaryDirectory() as directory:
        source = Path(directory) / "probe.c"
        source.write_text("".join(lines))
        return run(["clang", *arguments, "-undef", "-E", "-P", str(source)]).splitlines()


def warning_groups():
    candidates = set(re.findall(r"-W([A-Za-z0-9=_+#.-]+)", run(["diagtool", "tree"])))
    output = probe(
        [],
        [f'#if __has_warning("-W{name}")\nSLATE_HAS {name}\n#endif\n' for name in sorted(candidates)],
    )
    return {line.split()[1] for line in output if line.startswith("SLATE_HAS ")}


def mode_arguments(year, gnu, ms):
    return [f"-std={'gnu' if gnu else 'c'}{year}"] + (["-fms-extensions"] if ms else [])


def keywords(candidates):
    def reserved(arguments, names):
        output = probe(
            arguments,
            [f"#if !__is_identifier({name})\nSLATE_KEYWORD {name}\n#endif\n" for name in sorted(names)],
        )
        return {line.split()[1] for line in output if line.startswith("SLATE_KEYWORD ")}

    widest = reserved(mode_arguments("2y", True, True), candidates)
    per_mode = {mode: reserved(mode_arguments(*mode), widest) for mode in MODES}
    table = {}
    for name in widest:
        pattern = [name in per_mode[mode] for mode in MODES]
        category = next(
            (
                category
                for category, admits in CATEGORIES.items()
                if pattern == [admits(*mode) for mode in MODES]
            ),
            None,
        )
        if category is None:
            sys.exit(f"{name}: reserved in no known combination of modes: {pattern}")
        table[name] = category
    return table


CONSTEXPR_TARGETS = ["x86_64-linux-gnu", "i686-linux-gnu", "aarch64-linux-gnu", "armv7-linux-gnueabihf"]
CONSTEXPR_MODES = [(target, ms) for target in CONSTEXPR_TARGETS for ms in [False, True]]
CONSTEXPR_CATEGORIES = {
    "Always": lambda target, ms: True,
    "Microsoft": lambda target, ms: ms,
    "X86": lambda target, ms: target.startswith(("x86_64", "i686")),
    "X86_64": lambda target, ms: target.startswith("x86_64"),
}
TARGET_BUILTIN_PREFIXES = ["__builtin_", "__builtin_ia32_", "__builtin_arm_", "__builtin_neon_", "__builtin_sve_"]


def constexpr_builtins(candidates):
    lowercase = [name for name in candidates if re.fullmatch(r"[a-z0-9_]+", name)]
    names = candidates | {prefix + name for prefix in TARGET_BUILTIN_PREFIXES for name in lowercase}
    lines = [f"#if __has_constexpr_builtin({name})\nSLATE_CONSTEXPR {name}\n#endif\n" for name in sorted(names)]

    def constexpr(target, ms):
        output = probe([f"--target={target}"] + (["-fms-extensions"] if ms else []), lines)
        return {line.split()[1] for line in output if line.startswith("SLATE_CONSTEXPR ")}

    per_mode = {mode: constexpr(*mode) for mode in CONSTEXPR_MODES}
    table = {}
    for name in set().union(*per_mode.values()):
        pattern = [name in per_mode[mode] for mode in CONSTEXPR_MODES]
        category = next(
            (
                category
                for category, admits in CONSTEXPR_CATEGORIES.items()
                if pattern == [admits(*mode) for mode in CONSTEXPR_MODES]
            ),
            None,
        )
        if category is None:
            sys.exit(f"{name}: constexpr in no known combination of modes: {pattern}")
        table[name] = category
    return table


def main():
    clang_library = next(
        line.split("=>")[1].split()[0]
        for line in run(["ldd", run(["which", "clang"]).strip()]).splitlines()
        if "libclang-cpp" in line
    )
    candidates = {match.group().decode() for match in IDENTIFIER.finditer(Path(clang_library).read_bytes())}
    groups = warning_groups()
    reserved = keywords(candidates)
    constexpr = constexpr_builtins(candidates)
    clang_version = run(["clang", "--version"]).splitlines()[0]
    warning_rows = "".join(f'    "{name}",\n' for name in sorted(groups))
    keyword_rows = "".join(
        f'    ("{name}", KeywordModes::{category}),\n' for name, category in sorted(reserved.items())
    )
    constexpr_rows = "".join(
        f'    ("{name}", ConstexprModes::{category}),\n' for name, category in sorted(constexpr.items())
    )
    OUTPUT.parent.mkdir(exist_ok=True)
    OUTPUT.write_text(
        f"// @generated by tools/generate_clang_pp_tables.py from {clang_version}; do not edit.\n\n"
        "use super::{ConstexprModes, KeywordModes};\n\n"
        f"pub(super) const WARNING_GROUPS: &[&str] = &[\n{warning_rows}];\n\n"
        f"pub(super) const KEYWORDS: &[(&str, KeywordModes)] = &[\n{keyword_rows}];\n\n"
        f"pub(super) const CONSTEXPR_BUILTINS: &[(&str, ConstexprModes)] = &[\n{constexpr_rows}];\n"
    )
    print(
        f"{len(groups)} warning groups, {len(reserved)} keywords, {len(constexpr)} constexpr builtins",
        file=sys.stderr,
    )


if __name__ == "__main__":
    main()
