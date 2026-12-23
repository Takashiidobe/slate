#!/usr/bin/env python3
"""Regenerate the CHECK and LIFT lines of slate-fuzz interp, refine and lift fixtures."""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "target/test-cache/release/slate-fuzz"
FIXTURES = ROOT / "crates/slate-fuzz/tests/fixtures"
DIRECTIVES = {
    "interp": "// INTERP-ARGS:",
    "refine": "// REFINE-ARGS:",
    "lift": "// INTERP-ARGS:",
    "lift_reject": "// INTERP-ARGS:",
}
RUNS = {
    "interp": [("interp", "CHECK")],
    "refine": [("refine", "CHECK")],
    "lift": [("interp", "CHECK"), ("lift", "LIFT")],
    "lift_reject": [("lift", "LIFT")],
}
SUFFIXES = {"interp": [".c", ".ir"], "refine": [".c"], "lift": [".c", ".ir"], "lift_reject": [".c"]}


def run(fixture: Path, command: str, args: list[str]) -> str:
    paths = [fixture]
    if command == "refine":
        targets = [fixture.with_suffix(f".tgt{ext}") for ext in (".c", ".ir")]
        paths += [next(path for path in targets if path.exists())]
    result = subprocess.run(
        [BINARY, command, *paths, *args], capture_output=True, text=True, check=False
    )
    if result.stderr:
        sys.exit(f"{fixture}: {result.stderr}")
    return result.stdout


def checks(prefix: str, output: str) -> list[str]:
    lines = []
    for index, line in enumerate(output.splitlines()):
        if not line.strip():
            lines.append(f"// {prefix}-EMPTY:")
        else:
            lines.append(f"// {prefix if index == 0 else prefix + '-NEXT'}: {line}")
    return lines


def update(fixture: Path) -> None:
    kind = fixture.parent.name
    lines = fixture.read_text().splitlines()
    directive = DIRECTIVES[kind]
    args = [
        arg
        for line in lines
        if line.strip().startswith(directive)
        for arg in line.strip()[len(directive):].split()
    ]
    prefixes = "|".join(prefix for _, prefix in RUNS[kind])
    directive_line = re.compile(rf"^// ({prefixes})(-[A-Z]+)?:")
    kept = [line for line in lines if not directive_line.match(line)]
    while kept and not kept[-1].strip():
        kept.pop()
    generated = []
    for command, prefix in RUNS[kind]:
        output = run(fixture, command, args)
        if kind == "lift_reject":
            output = "\n".join(line for line in output.splitlines() if line.startswith("// @"))
        generated += checks(prefix, output)
    fixture.write_text("\n".join(kept + [""] + generated) + "\n")


def main() -> None:
    fixtures = [Path(arg).resolve() for arg in sys.argv[1:]] or sorted(
        path
        for kind, suffixes in SUFFIXES.items()
        for suffix in suffixes
        for path in (FIXTURES / kind).glob(f"*{suffix}")
        if not path.name.endswith((".tgt.c", ".tgt.ir"))
    )
    for fixture in fixtures:
        update(fixture)


if __name__ == "__main__":
    main()
