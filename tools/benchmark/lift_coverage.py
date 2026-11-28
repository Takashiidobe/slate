#!/usr/bin/env python3
import argparse
import collections
import datetime
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/corpus"))
import e2e

SLATE = ROOT / "target/test-cache/release/slate"
DEFAULT_PROJECTS = ["lua", "redis", "jq", "quickjs", "curl", "nginx"]
KINDS = {"ref": "&T", "mut": "&mut T", "slice": "slice", "mut_slice": "slice", "slice_length": "slice",
         "c_str": "&CStr", "vec": "Box/Vec", "box": "Box/Vec"}
TIMING = re.compile(r"^interproc-timing pass=(\S+) phase=(\S+) ms=([0-9.]+)$")
COUNT = re.compile(r"^interproc-count pass=(\S+) name=(\S+) value=(\d+)$")
FIELDS = re.compile(r"(\w+)=(\S+)")


def kind_group(kind):
    return "Option" if kind.startswith("option_") else KINDS.get(kind, kind)


def translate_flags(project):
    recipe = e2e.RECIPES[project]
    if isinstance(recipe, e2e.CMakeLibrary):
        return ["--crate-type", "staticlib,cdylib" if recipe.translate_tests else "staticlib"], False
    if isinstance(recipe, e2e.MakeLibrary):
        return ["--crate-type", "staticlib"], False
    if isinstance(recipe, e2e.TranslationOnly):
        return ["--crate-type", recipe.crate_type], False
    return [], e2e.exports_dynamic(recipe.ldflags)


def run(command, stderr_path):
    env = dict(os.environ, SLATE_INTERPROC_TIMING="1", SLATE_LIFT_REASONS="1")
    start = time.monotonic()
    with open(stderr_path, "w") as stderr:
        process = subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=stderr, env=env)
        _, status, usage = os.wait4(process.pid, 0)
    return os.waitstatus_to_exitcode(status), time.monotonic() - start, usage.ru_maxrss // 1024


def parse(stderr_path, top):
    timing, counts = {}, {}
    lifted = {"parameter": collections.Counter(), "return": collections.Counter()}
    outcomes = collections.Counter()
    blockers = collections.Counter()
    shim = {"slots": 0, "would_lift": collections.Counter(), "blockers": collections.Counter(),
            "caller_gained": 0, "caller_lost": 0}
    for line in Path(stderr_path).read_text(errors="replace").splitlines():
        if match := TIMING.match(line):
            key = f"{match[1]}.{match[2]}"
            timing[key] = timing.get(key, 0) + float(match[3])
        elif match := COUNT.match(line):
            key = f"{match[1]}.{match[2]}"
            counts[key] = counts.get(key, 0) + int(match[3])
        elif line.startswith(("lift-reason ", "lift-shim ", "lift-shim-caller ")):
            fields = dict(FIELDS.findall(line))
            count = int(fields["count"])
            if line.startswith("lift-reason "):
                outcomes[f"{fields['role']}.{fields['outcome']}"] += count
                if fields["outcome"] == "lifted":
                    lifted[fields["role"]][fields["reason"]] += count
                else:
                    blockers[f"{fields['role']} {fields['reason']}"] += count
            elif line.startswith("lift-shim "):
                shim["slots"] += count
                if fields["outcome"] == "would_lift_with_shim":
                    shim["would_lift"][f"{fields['role']} {fields['reason']}"] += count
                else:
                    shim["blockers"][f"{fields['role']} {fields['reason']}"] += count
            else:
                shim["caller_" + fields["change"]] += count
    by_group = {role: collections.Counter() for role in lifted}
    for role, kinds in lifted.items():
        for kind, count in kinds.items():
            by_group[role][kind_group(kind)] += count
    return {
        "timing_ms": {key: round(value, 3) for key, value in sorted(timing.items())},
        "counts": dict(sorted(counts.items())),
        "slots": dict(sorted(outcomes.items())),
        "lifted": {role: dict(kinds.most_common()) for role, kinds in lifted.items()},
        "lifted_by_kind": {role: dict(groups.most_common()) for role, groups in by_group.items()},
        "top_not_lifted": dict(blockers.most_common(top)),
        "shim": {"slots": shim["slots"], "would_lift": dict(shim["would_lift"].most_common()),
                 "would_lift_total": sum(shim["would_lift"].values()),
                 "top_blockers": dict(shim["blockers"].most_common(top)),
                 "caller_gained": shim["caller_gained"], "caller_lost": shim["caller_lost"]},
    }


def measure(project, mode, flags, database, work, top):
    crate = work / project / mode
    if crate.exists():
        shutil.rmtree(crate)
    crate.parent.mkdir(parents=True, exist_ok=True)
    stderr_path = work / project / f"{mode}.stderr"
    command = [str(SLATE), "translate-project", *flags, "--compile-commands", str(database),
               str(e2e_corpus() / project), str(crate)]
    code, seconds, rss_mb = run(command, stderr_path)
    result = {"flags": flags, "exit": code, "wall_s": round(seconds, 2), "peak_rss_mb": rss_mb,
              "stderr": str(stderr_path)}
    if code == 0:
        result.update(parse(stderr_path, top))
    return result


def e2e_corpus():
    return Path(os.environ.get("SLATE_CORPUS", Path.home() / "c-corpus"))


def lifted_params(mode):
    return sum(mode.get("lifted", {}).get("parameter", {}).values())


def lifted_returns(mode):
    return sum(mode.get("lifted", {}).get("return", {}).values())


ROWS = [
    ("TUs", lambda p, m: p["units"]),
    ("pointer nodes", lambda p, m: m["counts"].get("ir_pointer.nodes")),
    ("summarize ms", lambda p, m: m["timing_ms"].get("ir_pointer.summarize")),
    ("join ms", lambda p, m: m["timing_ms"].get("ir_pointer.join")),
    ("pinned ms", lambda p, m: m["timing_ms"].get("interproc.pinned")),
    ("link ms", lambda p, m: m["timing_ms"].get("interproc.link")),
    ("wall s", lambda p, m: m["wall_s"]),
    ("peak RSS MB", lambda p, m: m["peak_rss_mb"]),
    ("functions", lambda p, m: m["counts"].get("interproc.functions")),
    ("no_mangle", lambda p, m: m["counts"].get("interproc.no_mangle")),
    ("cross-unit bindings", lambda p, m: m["counts"].get("interproc.cross_unit_bindings", 0)),
    ("lifted params", lambda p, m: lifted_params(m)),
    ("lifted returns", lambda p, m: lifted_returns(m)),
    *((f"  {kind}", lambda p, m, kind=kind: m["lifted_by_kind"]["parameter"].get(kind, 0))
      for kind in ("&T", "&mut T", "slice", "Option", "&CStr", "Box/Vec")),
    ("not_candidate params", lambda p, m: m["slots"].get("parameter.not_candidate", 0)),
    ("raw params", lambda p, m: m["slots"].get("parameter.raw", 0)),
    ("shim would-lift", lambda p, m: m["shim"]["would_lift_total"]),
]


def columns(report):
    for name, project in report["projects"].items():
        for mode, result in project["modes"].items():
            if result.get("exit") == 0:
                yield f"{name} {mode}", project, result


def table(report, baseline=None):
    cols = list(columns(report))
    base = {label: (project, result) for label, project, result in columns(baseline)} if baseline else {}
    lines = ["| | " + " | ".join(label for label, _, _ in cols) + " |", "|---" * (len(cols) + 1) + "|"]
    for row, value in ROWS:
        cells = []
        for label, project, result in cols:
            current = value(project, result)
            cell = "-" if current is None else str(current)
            if label in base and current is not None and not row.endswith(("ms", "wall s", "MB")):
                before = value(*base[label])
                if before is not None and before != current:
                    cell += f" ({current - before:+})"
            cells.append(cell)
        lines.append(f"| {row} | " + " | ".join(cells) + " |")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(
        description="per-project interproc lift coverage, open (as e2e.py translates) and closed")
    parser.add_argument("projects", nargs="*", default=DEFAULT_PROJECTS)
    parser.add_argument("--json", type=Path,
                        default=ROOT / f"tools/benchmark/results/lift-coverage-{datetime.date.today()}.json")
    parser.add_argument("--work", type=Path, default=ROOT / "target/lift-coverage")
    parser.add_argument("--top", type=int, default=15, help="not-lifted reasons kept per mode")
    parser.add_argument("--compare", type=Path, help="earlier JSON report; counts show deltas against it")
    parser.add_argument("--report-only", action="store_true", help="print --json without translating")
    args = parser.parse_args()

    if args.report_only:
        report = json.loads(args.json.read_text())
    else:
        subprocess.run(["cargo", "build", "--release", "-p", "slate-c2rust"], cwd=ROOT, check=True)
        report = {"date": str(datetime.date.today()),
                  "commit": subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT,
                                           capture_output=True, text=True).stdout.strip(),
                  "dirty": bool(subprocess.run(["git", "status", "--porcelain", "--untracked-files=no"],
                                               cwd=ROOT, capture_output=True, text=True).stdout.strip()),
                  "projects": {}}
        for project in args.projects:
            database = ROOT / "target/corpus" / project / "clang/compile_commands.json"
            if not database.exists():
                print(f"skip {project}: missing {database}; run tools/corpus/e2e.py {project} --until native",
                      file=sys.stderr)
                continue
            flags, export_dynamic = translate_flags(project)
            units = len({entry["file"] for entry in json.loads(database.read_text())})
            entry = {"units": units, "export_dynamic": export_dynamic, "modes": {}}
            modes = {"open": [*flags, "--export-dynamic"], "closed": flags} if export_dynamic else {"closed": flags}
            for mode, mode_flags in modes.items():
                print(f"== {project} {mode}", file=sys.stderr)
                entry["modes"][mode] = measure(project, mode, mode_flags, database, args.work, args.top)
                if entry["modes"][mode]["exit"]:
                    print(f"   failed: see {entry['modes'][mode]['stderr']}", file=sys.stderr)
            report["projects"][project] = entry
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, indent=1) + "\n")
        print(f"wrote {args.json}", file=sys.stderr)
    baseline = json.loads(args.compare.read_text()) if args.compare else None
    print(table(report, baseline))
    for label, _, result in columns(report):
        print(f"\n{label} top not lifted: " +
              ", ".join(f"{reason} {count}" for reason, count in list(result["top_not_lifted"].items())[:8]))


if __name__ == "__main__":
    main()
