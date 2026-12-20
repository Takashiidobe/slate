#!/usr/bin/env python3
"""Regenerate the CHECK lines of slate-ephyra interpreter fixtures from `slate-ephyra interp`."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "target/test-cache/release/slate-ephyra"
FIXTURES = ROOT / "crates/slate-ephyra/tests/fixtures/interp"
ARGS = "// INTERP-ARGS:"


def update(fixture: Path) -> None:
    lines = fixture.read_text().splitlines()
    args = [
        arg
        for line in lines
        if line.strip().startswith(ARGS)
        for arg in line.strip()[len(ARGS):].split()
    ]
    result = subprocess.run(
        [BINARY, "interp", fixture, *args], capture_output=True, text=True, check=False
    )
    if result.returncode != 0:
        sys.exit(f"{fixture}: {result.stderr}")
    kept = [line for line in lines if not line.startswith("// CHECK")]
    while kept and not kept[-1].strip():
        kept.pop()
    outcomes = result.stdout.splitlines()
    checks = [
        f"// {'CHECK' if index == 0 else 'CHECK-NEXT'}: {outcome}"
        for index, outcome in enumerate(outcomes)
    ]
    fixture.write_text("\n".join(kept + [""] + checks) + "\n")


def main() -> None:
    fixtures = [Path(arg).resolve() for arg in sys.argv[1:]] or sorted(FIXTURES.glob("*.c"))
    for fixture in fixtures:
        update(fixture)


if __name__ == "__main__":
    main()
