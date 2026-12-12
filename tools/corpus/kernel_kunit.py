import argparse
import collections
import concurrent.futures
import json
import os
import re
import sys
import tempfile
from pathlib import Path

import kernel_boot
import kernel_selftest

CRYPTO_BEGIN = "SLATE-PROC-CRYPTO-BEGIN"
CRYPTO_END = "SLATE-PROC-CRYPTO-END"
INIT = r"""
static void say(const char *text) {
  long length = 0;
  while (text[length])
    length++;
  sys(NR_write, 1, (long)text, length, 0, 0);
}

void _start(void) {
  static char buffer[4096];
  long fd, count;
  sys(NR_mount, (long)"proc", (long)"/proc", (long)"proc", 0, 0);
  say("\n%s\n");
  fd = sys(NR_openat, -100, (long)"/proc/crypto", 0, 0, 0);
  while (fd >= 0 && (count = sys(NR_read, fd, (long)buffer, sizeof buffer, 0, 0)) > 0)
    sys(NR_write, 1, (long)buffer, count, 0, 0);
  say("\n%s\n\n%s\n");
  sys(NR_sync, 0, 0, 0, 0, 0);
  sys(NR_reboot, 0xfee1dead, 672274793, 0x01234567, 0, 0);
  for (;;)
    sys(NR_idle, 0, 0, 0, 0, 0);
}
"""
STACKINIT_ZEROED = ("the translation declares the uninitialised switch-scoped local as a zeroed array, "
                    "so the XFAIL 'uninit bytes' probe finds no stale stack bytes and passes")
KNOWN_CASE_DIFFERENCES = {
    "stackinit/test_switch_1_none": ("skip", "ok", STACKINIT_ZEROED),
    "stackinit/test_switch_2_none": ("skip", "ok", STACKINIT_ZEROED),
}
NULL_WRITE_TRAP = re.compile(r"Oops - BRK")
NULL_WRITE_AFTERMATH = ("kunit_fault's null write is a BRK trap in the translation (slate-3amj.66); the BRK die "
                        "path exits the test task with DAIF masked and preempt_count 1, so the next switch and "
                        "idle entry on that CPU warn. Natively it is a data abort with IRQs inherited")
NULL_WRITE_WARNINGS = re.compile(r"process\.c:\d+ at __switch_to\b|context_tracking\.c:\d+ at \S*ct_kernel_exit")
RESULT = re.compile(r"^((?:    )*)(ok|not ok) \d+ (.*?)\s*$")
SUBTEST = re.compile(r"^((?:    )*)# Subtest: (.*?)\s*$")
SELFTEST = re.compile(r"^(XArray|maple_tree): \d+ of \d+ tests passed|^(augmented )?rbtree testing|"
                      r"^interval tree (insert/remove|search|iteration)|^ -> |^\s+(non-)?cached: |"
                      r"^Completed \d+ cycles|^alg: |^testmgr|self-?tests? (failed|passed)")
CYCLES = re.compile(r"\d+ cycles( \(\d+ results\))?")


def initramfs(path, arch):
    if path.exists() and path.stat().st_mtime > Path(__file__).stat().st_mtime:
        return path
    with tempfile.TemporaryDirectory() as scratch:
        binary = kernel_boot.init_binary(arch, INIT % (CRYPTO_BEGIN, CRYPTO_END, kernel_boot.MARKER), scratch)
        kernel_boot.write_cpio(path, [("proc", 0o040755, b"", 0), ("init", 0o100755, binary, 0)])
    return path


def status(verdict, rest):
    directive = rest.partition(" # ")[2].upper()
    if directive.startswith("SKIP"):
        return "skip"
    return "ok" if verdict == "ok" else "fail"


def parse_ktap(lines):
    results = {}
    pending = collections.defaultdict(dict)
    for line in lines:
        match = RESULT.match(line.replace("\r", ""))
        if not match:
            continue
        depth = len(match[1]) // 4
        name, _, directive = match[3].partition(" # ")
        children = pending.pop(depth + 1, {})
        for deeper in [key for key in pending if key > depth + 1]:
            children.update(pending.pop(deeper))
        level = pending[depth]
        for key, value in [(name, status(match[2], f"{name} # {directive}" if directive else name)),
                           *((f"{name}/{key}", value) for key, value in children.items())]:
            level[key] = value if level.get(key, value) == value else "fail"
    for level in sorted(pending):
        results.update(pending[level])
    return results


def crypto_algorithms(lines):
    algorithms = {}
    inside = False
    entry = {}
    for line in [*lines, ""]:
        line = line.replace("\r", "").strip()
        if line == CRYPTO_BEGIN:
            inside, entry = True, {}
        elif line == CRYPTO_END:
            inside = False
        if not inside:
            continue
        if not line and entry.get("driver"):
            algorithms[f"crypto:{entry['driver']} ({entry.get('name', '?')})"] = entry.get("selftest", "?")
            entry = {}
        elif ":" in line:
            key, _, value = line.partition(":")
            entry[key.strip()] = value.strip()
    return algorithms


def suite_failures(lines):
    suites = []
    found = []
    for line in lines:
        line = line.replace("\r", "")
        if subtest := SUBTEST.match(line):
            suites = suites[:max(len(subtest[1]) // 4 - 1, 0)] + [subtest[2]]
        elif result := RESULT.match(line):
            suites = suites[:len(result[1]) // 4]
        elif kernel_boot.FAILURE.search(line):
            found.append(("/".join(suites), line.strip()))
    return found


def failure_key(line):
    return re.sub(r"\d+", "N", kernel_boot.normalize_line(line))


def selftest_lines(lines):
    return [CYCLES.sub("N cycles", line.replace("\r", "").rstrip()) for line in lines
            if SELFTEST.search(line.replace("\r", ""))]


def kunit_stage(out, native_build, slate_build, compiler, jobs, timeout=None, memory="2G", cpus=2, native_runs=2,
                append="", arch="x86_64"):
    timeout = timeout or kernel_boot.ARCHES[arch]["kunit_timeout"]
    directory = out / "kunit"
    directory.mkdir(exist_ok=True)
    initrd = initramfs(directory / f"initramfs-kunit-{arch}.cpio.gz", arch)
    native_image = kernel_boot.bzimage(native_build, compiler, jobs, directory / "bzimage-native.log", arch)
    image = kernel_boot.bzimage(slate_build, compiler, jobs, directory / "bzimage.log", arch)
    boots = [(native_image, f"native-{index}.log") for index in range(1, native_runs + 1)]
    with concurrent.futures.ThreadPoolExecutor(len(boots) + 1) as pool:
        runs = list(pool.map(lambda job: kernel_boot.boot(job[0], initrd, directory / job[1], timeout, memory, cpus,
                                                          append, oops_panic=False, arch=arch),
                             boots + [(image, "translated.log")]))
    natives, translated = runs[:-1], runs[-1]
    native_cases = [parse_ktap(run["lines"]) for run in natives]
    cases = parse_ktap(translated["lines"])
    native_crypto = [crypto_algorithms(run["lines"]) for run in natives]
    crypto = crypto_algorithms(translated["lines"])
    case_cmp = kernel_selftest.compare(native_cases, cases)
    known_cases = {key: case_cmp[2].pop(key) for key, (expected, actual, _) in KNOWN_CASE_DIFFERENCES.items()
                   if case_cmp[2].get(key) == (expected, actual)}
    crypto_cmp = kernel_selftest.compare(native_crypto, crypto)
    native_selftests = [collections.Counter(selftest_lines(run["lines"])) for run in natives]
    selftests = collections.Counter(selftest_lines(translated["lines"]))
    stable_selftests = native_selftests[0] if all(run == native_selftests[0] for run in native_selftests) else None
    selftest_missing = (stable_selftests or collections.Counter()) - selftests
    selftest_extra = selftests - (stable_selftests or collections.Counter())
    native_failures = collections.Counter(failure_key(line)
                                          for run in natives for line in run["failures"])
    native_faulting = {suite for run in natives for suite, _ in suite_failures(run["lines"]) if suite}
    regressed = set(case_cmp[2])
    new_failures, expected_failures, known_failures = [], [], []
    null_write_trapped = any(suite == "kunit_fault" and NULL_WRITE_TRAP.search(line)
                             for suite, line in suite_failures(translated["lines"]))
    for suite, line in suite_failures(translated["lines"]):
        if native_failures[failure_key(line)]:
            continue
        if null_write_trapped and NULL_WRITE_WARNINGS.search(line):
            known_failures.append(line)
            continue
        clean = suite in native_faulting and not any(key == suite or key.startswith(f"{suite}/") for key in regressed)
        (expected_failures if clean else new_failures).append(f"[{suite}] {line}" if clean else line)
    ok = (translated["marker"] and not case_cmp[2] and not crypto_cmp[2] and not selftest_missing
          and not selftest_extra and not new_failures)

    def counts(results):
        return dict(sorted(collections.Counter(results.values()).items()))

    report = [f"# kunit: {'ok' if ok else 'failed'}", "",
              f"Native `{native_build.name}` booted {native_runs}x, translated `{slate_build.name}` once; "
              "results that differ between native runs are flaky and not compared.", "",
              "| kernel | marker | seconds | timed out | KUnit results | crypto self-tests | boot self-test lines |",
              "| --- | --- | --- | --- | --- | --- | --- |"]
    for name, run, run_cases, run_crypto in [
            *((f"native {index}", run, parsed, algorithms) for index, (run, parsed, algorithms)
              in enumerate(zip(natives, native_cases, native_crypto), 1)),
            ("translated", translated, cases, crypto)]:
        report.append(f"| {name} | {'yes' if run['marker'] else 'no'} | {run['seconds']} | "
                      f"{'yes' if run['timed_out'] else 'no'} | {counts(run_cases)} | {counts(run_crypto)} | "
                      f"{len(selftest_lines(run['lines']))} |")
    for title, (stable, flaky, regressions, fixed, extra) in (("KUnit cases", case_cmp),
                                                               ("Crypto self-tests (/proc/crypto)", crypto_cmp)):
        report += ["", f"## {title}: {len(stable)} compared, {len(regressions)} regressions, {len(flaky)} flaky", ""]
        if regressions:
            report += ["| test | native | translated |", "| --- | --- | --- |",
                       *[f"| `{key}` | {expected} | {actual} |" for key, (expected, actual)
                         in sorted(regressions.items())]]
        if fixed:
            report += ["", "Fails natively, differs translated:", "",
                       *[f"- `{key}`: {expected} -> {actual}" for key, (expected, actual) in sorted(fixed.items())]]
        if flaky:
            report += ["", "Flaky: " + ", ".join(f"`{key}`" for key in sorted(flaky))]
        if extra:
            report += ["", "Only in translated: " + ", ".join(f"`{key}`" for key in extra)]
    report += ["", "## Boot self-tests (XArray, maple tree, rbtree, interval tree, testmgr lines)", ""]
    if stable_selftests is None:
        report.append("Native runs disagree; not compared.")
    elif not selftest_missing and not selftest_extra:
        report.append(f"{sum(selftests.values())} lines match.")
    for title, lines in (("Only in native", selftest_missing), ("Only in translated", selftest_extra)):
        if lines:
            report += ["", f"{title}:", "", "```", *list(lines.elements())[:60], "```"]
    if new_failures:
        report += ["", "## Kernel failure lines only in the translated run", "", "```", *new_failures[:60], "```"]
    if known_cases or known_failures:
        report += ["", "## Known differences (not counted)", ""]
        report += [f"- `{key}`: {expected} -> {actual}: {KNOWN_CASE_DIFFERENCES[key][2]}"
                   for key, (expected, actual) in sorted(known_cases.items())]
        if known_failures:
            report += [f"- {NULL_WRITE_AFTERMATH}:", "", "```", *known_failures[:60], "```"]
    if expected_failures:
        report += ["", "## Faults that differ inside suites that fault natively too and pass", "",
                   "Not counted: the native kernel also logs a failure in the suite, and its cases match.", "",
                   "```", *expected_failures[:60], "```"]
    (out / "kunit.md").write_text("\n".join(report) + "\n")
    return (0 if ok else 1), {"marker": translated["marker"], "seconds": translated["seconds"],
                              "cases": len(case_cmp[0]), "regressions": len(case_cmp[2]),
                              "crypto": len(crypto_cmp[0]), "crypto_regressions": len(crypto_cmp[2]),
                              "selftest_mismatches": sum((selftest_missing + selftest_extra).values()),
                              "flaky": len(case_cmp[1]) + len(crypto_cmp[1]), "kernel_failures": len(new_failures),
                              "expected_failures": len(expected_failures),
                              "known_differences": len(known_cases) + len(known_failures),
                              "report": "kunit.md"}


def main():
    parser = argparse.ArgumentParser(description="boot native and translated KUnit kernels under QEMU and diff "
                                                 "per-case KTAP results and boot self-tests")
    parser.add_argument("out", type=Path, help="e2e.py output directory")
    parser.add_argument("--project-dir", type=Path, default=Path.home() / "c-corpus/linux")
    parser.add_argument("--native-build", default="build-kunit")
    parser.add_argument("--slate-build", default="build-slate-kunit")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 8)
    parser.add_argument("--timeout", type=int, help="default: 3600 on x86_64, 240 on arm64 (TCG)")
    parser.add_argument("--memory", default="2G")
    parser.add_argument("--cpus", type=int, default=2)
    parser.add_argument("--native-runs", type=int, default=2)
    parser.add_argument("--append", default="", help="extra kernel command line")
    parser.add_argument("--arch", choices=sorted(kernel_boot.ARCHES), default="x86_64")
    args = parser.parse_args()
    project_dir = args.project_dir.resolve()
    code, details = kunit_stage(args.out.resolve(), project_dir / args.native_build, project_dir / args.slate_build,
                                "clang", args.jobs, args.timeout, args.memory, args.cpus, args.native_runs,
                                args.append, args.arch)
    json.dump(details, sys.stdout)
    print()
    return code


if __name__ == "__main__":
    sys.exit(main())
