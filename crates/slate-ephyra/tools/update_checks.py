#!/usr/bin/env python3
"""Regenerate the CHECK lines of slate-ephyra interp and refine fixtures."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "target/test-cache/release/slate-ephyra"
FIXTURES = ROOT / "crates/slate-ephyra/tests/fixtures"
DIRECTIVES = {"interp": "// INTERP-ARGS:", "refine": "// REFINE-ARGS:"}


def update(fixture: Path) -> None:
    command = fixture.parent.name
    lines = fixture.read_text().splitlines()
    directive = DIRECTIVES[command]
    args = [
        arg
        for line in lines
        if line.strip().startswith(directive)
        for arg in line.strip()[len(directive):].split()
    ]
    paths = [fixture]
    if command == "refine":
        targets = [fixture.with_suffix(f".tgt{ext}") for ext in (".c", ".ir")]
        paths += [next(path for path in targets if path.exists())]
    result = subprocess.run(
        [BINARY, command, *paths, *args], capture_output=True, text=True, check=False
    )
    if result.stderr:
        sys.exit(f"{fixture}: {result.stderr}")
    kept = [line for line in lines if not line.startswith("// CHECK")]
    while kept and not kept[-1].strip():
        kept.pop()
    checks = [
        f"// {'CHECK' if index == 0 else 'CHECK-NEXT'}: {outcome}"
        for index, outcome in enumerate(result.stdout.splitlines())
    ]
    fixture.write_text("\n".join(kept + [""] + checks) + "\n")


def main() -> None:
    fixtures = [Path(arg).resolve() for arg in sys.argv[1:]] or sorted(
        path
        for command in DIRECTIVES
        for path in (FIXTURES / command).glob("*.c")
        if not path.name.endswith(".tgt.c")
    )
    for fixture in fixtures:
        update(fixture)


if __name__ == "__main__":
    main()
