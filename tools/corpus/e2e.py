#!/usr/bin/env python3
import argparse
import collections
import concurrent.futures
import csv
import json
import os
import re
import shlex
import shutil
import socket
import statistics
import subprocess
import sys
import tempfile
import time
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "crates/slate-parser/tools"))
import kernel_boot
import kernel_kunit
import kernel_link
import shard_workspace
import kernel_selftest
import pp_diff

SLATE = ROOT / "target/test-cache/release/slate"
SETUP = ROOT / "crates/slate-parser/tools/c_corpus_setup.py"
STAGES = ("native", "barriers", "translate", "build", "link", "boot", "kselftest", "kunit", "bench", "test")
COMPILERS = {"clang": "clang", "gcc": "gcc", "clang-aarch64": "clang"}
CANONICAL_OUT = {
    ("linux", "clang"): Path.home() / "slate-translated/slate-linux",
    ("linux-arm64", "clang"): Path.home() / "slate-translated/slate-linux-aarch64",
    ("cpython", "clang"): Path.home() / "slate-translated/slate-python",
    **{(f"linux-{name}", "clang"): Path.home() / "slate-translated/slate-linux/testing" / name
       for name in ("memblock", "vma", "radix-tree")},
}


@dataclass
class Recipe:
    target: str
    make_dir: str
    objects: list[str]
    archives: list[str]
    libs: str
    ldflags: list[str]
    host_includes: list[str] = field(default_factory=list)
    native_objects: list[str] = field(default_factory=list)
    links: dict[str, str] = field(default_factory=dict)
    test: list[str] = field(default_factory=list)
    test_copy: list[str] = field(default_factory=list)
    test_build: list[list[str]] = field(default_factory=list)
    test_dir: str = ""
    test_patches: dict[str, list[tuple[str, str]]] = field(default_factory=dict)
    test_keep_objects: bool = False
    test_binary: str = ""
    benchmark: Callable | None = None
    every_unit: bool = False
    standalone: str = ""


@dataclass
class Differential:
    tool: str
    args: list[str] = field(default_factory=list)
    stdin: bool = False


@dataclass
class CMakeLibrary:
    library: str
    components: list[str] = field(default_factory=list)
    variants: list[str] = field(default_factory=list)
    tools: list[str] = field(default_factory=list)
    differential: list[Differential] = field(default_factory=list)
    inputs: list[str] = field(default_factory=list)
    host_includes: list[str] = field(default_factory=list)
    test_env: dict[str, str] = field(default_factory=dict)
    compare_stdout: bool = True
    ctest: bool = True
    translate_tests: bool = False
    suite: Callable | None = None
    benchmark: Callable | None = None


@dataclass
class MakeLibrary:
    make_dir: str
    archives: list[str]
    tools: list[str]
    test: list[str]
    test_copy: list[str] = field(default_factory=list)
    tools_dir: str = "."
    test_dir: str = ""
    host_includes: list[str] = field(default_factory=list)
    test_build: list[list[str]] = field(default_factory=list)
    test_patches: dict[str, list[tuple[str, str]]] = field(default_factory=dict)
    links: dict[str, str] = field(default_factory=dict)
    benchmark: Callable | None = None


@dataclass
class TranslationOnly:
    crate_type: str = "staticlib"
    host_includes: list[str] = field(default_factory=list)
    archive: str | None = None
    smoke: str | None = None
    object_prefixes: list[str] = field(default_factory=list)
    required_args: list[str] = field(default_factory=list)
    extension: str | None = None
    python: str = ""
    test: list[str] = field(default_factory=list)
    shard_units: int | None = None
    shard_modules: bool = True
    relink_vmlinux: bool = False
    source: str = ""
    build: str = ""
    slate_build: str = "build-slate"
    kunitconfig: str = ""
    arch: str = "x86_64"
    config_changes: list[str] = field(default_factory=list)


@dataclass
class KernelHarness:
    make_dir: str
    runs: dict[str, list[list[str]]]
    source: str = "linux"
    timeout: int = 1800


RUST_NATIVE_LIBS = ["-lgcc_s", "-lutil", "-lrt", "-lpthread", "-lm", "-ldl", "-lc"]


def log(message):
    print(message, flush=True)


def run(command, output, cwd=ROOT, env=None, timeout=None, stdin=None):
    log(f"$ {shlex.join(map(str, command))}")
    start = time.perf_counter()
    with output.open("w") as handle:
        try:
            result = subprocess.run(command, cwd=cwd, env=env, stdin=stdin, stdout=handle,
                                    stderr=subprocess.STDOUT, timeout=timeout)
            code = result.returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    seconds = round(time.perf_counter() - start, 1)
    if code:
        log("\n".join(output.read_text(errors="replace").splitlines()[-30:]))
    return code, seconds


def make_variables(project_dir, recipe, compiler, names):
    printer = f"__slate_vars: ; $(foreach v,{' '.join(names)},$(info $(v)=$($(v))))@:"
    output = subprocess.run(
        ["make", "-s", f"CC={compiler}", f"--eval={printer}", "__slate_vars"],
        cwd=project_dir / recipe.make_dir, capture_output=True, text=True,
    ).stdout
    values = {}
    for line in output.splitlines():
        name, _, value = line.partition("=")
        if name in names and name not in values:
            values[name] = value.strip()
    missing = [name for name in names if name not in values]
    if missing:
        raise SystemExit(f"make did not print {', '.join(missing)}")
    return values


def native_check(project_dir, recipe, variables):
    make_dir = project_dir / recipe.make_dir
    if isinstance(recipe, MakeLibrary):
        inputs = [*recipe.archives, *(word for name in recipe.tools for word in variables[name].split())]
        return [path for path in inputs if not (make_dir / path).exists()]
    inputs = [*recipe.archives, *(word for word in variables[recipe.libs].split() if word.endswith(".a"))]
    missing = [path for path in inputs if not (make_dir / path).exists()]
    if not (make_dir / recipe.target).exists():
        missing.append(recipe.target)
    return missing


def free_port():
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def redis_sample(project_dir, binary, args):
    tools = project_dir / "src"
    port = str(free_port())
    with tempfile.TemporaryDirectory() as directory:
        server = subprocess.Popen([binary, "--port", port, "--save", "", "--appendonly", "no", "--dir", directory],
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            for _ in range(100):
                ping = subprocess.run([tools / "redis-cli", "-p", port, "ping"], capture_output=True, text=True)
                if ping.stdout.strip() == "PONG":
                    break
                time.sleep(0.1)
            else:
                raise RuntimeError(f"{binary} did not answer PING")
            result = subprocess.run(
                [tools / "redis-benchmark", "-p", port, "--csv", "-n", str(args.bench_requests),
                 "-c", "50", "-P", "16", "-t", args.bench_tests],
                capture_output=True, text=True, check=True,
            )
        finally:
            server.terminate()
            server.wait(timeout=30)
    rows = list(csv.reader(result.stdout.splitlines()))
    return {row[0]: float(row[1]) for row in rows[1:] if len(row) > 1}


def redis_benchmark(project_dir, binary, out, args):
    native = project_dir / "src/redis-server"
    samples = {"native": [], "translated": []}
    redis_sample(project_dir, native, args)
    redis_sample(project_dir, binary, args)
    for _ in range(args.bench_runs):
        samples["native"].append(redis_sample(project_dir, native, args))
        samples["translated"].append(redis_sample(project_dir, binary, args))
    tests = list(samples["native"][0])
    medians = {kind: {test: statistics.median(run[test] for run in runs) for test in tests}
               for kind, runs in samples.items()}
    ratios = {test: round(medians["translated"][test] / medians["native"][test], 3) for test in tests}
    (out / "bench.json").write_text(json.dumps({"unit": "requests/s", "samples": samples,
                                                "medians": medians, "ratios": ratios}, indent=1) + "\n")
    lines = ["| test | native rps | translated rps | translated / native |", "| --- | ---: | ---: | ---: |"]
    lines += [f"| {test} | {medians['native'][test]:.0f} | {medians['translated'][test]:.0f} | {ratios[test]:.3f} |"
              for test in tests]
    (out / "bench.md").write_text("\n".join(lines) + "\n")
    log("\n".join(lines))
    return {"geomean_ratio": round(statistics.geometric_mean(ratios.values()), 3), "report": "bench.md"}


LUA_BENCHMARKS = {
    "fib": "local function fib(n) if n < 2 then return n end return fib(n - 1) + fib(n - 2) end "
           "assert(fib(32) == 2178309)",
    "table": "local t = {} for i = 1, 3000000 do t[i] = i * 2 end local s = 0 "
             "for k, v in ipairs(t) do s = s + v end assert(s > 0)",
    "string": "local parts = {} for i = 1, 300000 do parts[#parts + 1] = string.format('%d:%x', i, i) end "
              "local text = table.concat(parts, ',') local n = 0 "
              "for word in text:gmatch('[^,]+') do n = n + #word:upper() end assert(n > 0)",
    "sort": "math.randomseed(42) local t = {} for i = 1, 1000000 do t[i] = math.random() end "
            "table.sort(t) for i = 2, #t do assert(t[i - 1] <= t[i]) end",
    "closure": "local acc = 0 for i = 1, 3000000 do local f = function(x) return x + i end acc = f(acc) % 1000003 end "
               "assert(acc >= 0)",
}


def lua_sample(binary, script):
    start = time.perf_counter()
    subprocess.run([binary, "-e", script], check=True, capture_output=True)
    return time.perf_counter() - start


def lua_benchmark(project_dir, binary, out, args):
    native = project_dir / "lua"
    samples = {kind: {name: [] for name in LUA_BENCHMARKS} for kind in ("native", "translated")}
    for _ in range(args.bench_runs):
        for name, script in LUA_BENCHMARKS.items():
            samples["native"][name].append(lua_sample(native, script))
            samples["translated"][name].append(lua_sample(binary, script))
    medians = {kind: {name: statistics.median(times) for name, times in runs.items()}
               for kind, runs in samples.items()}
    ratios = {name: round(medians["translated"][name] / medians["native"][name], 3) for name in LUA_BENCHMARKS}
    (out / "bench.json").write_text(json.dumps({"unit": "seconds", "samples": samples,
                                                "medians": medians, "ratios": ratios}, indent=1) + "\n")
    lines = ["| script | native s | translated s | translated / native |", "| --- | ---: | ---: | ---: |"]
    lines += [f"| {name} | {medians['native'][name]:.3f} | {medians['translated'][name]:.3f} | {ratios[name]:.3f} |"
              for name in LUA_BENCHMARKS]
    (out / "bench.md").write_text("\n".join(lines) + "\n")
    log("\n".join(lines))
    return {"geomean_ratio": round(statistics.geometric_mean(ratios.values()), 3), "report": "bench.md"}


def timed_filter(command, source, destination):
    with open(source, "rb") as stdin, open(destination, "wb") as stdout:
        start = time.perf_counter()
        subprocess.run(command, stdin=stdin, stdout=stdout, check=True)
        return time.perf_counter() - start


def zlib_benchmark(project_dir, build_dir, sandbox, out, args):
    work = out / "bench"
    work.mkdir(exist_ok=True)
    data = b"".join(path.read_bytes() for path in sorted(project_dir.glob("*.[ch]")) + [project_dir / "zlib.3.pdf"])
    plain = work / "input"
    plain.write_bytes(data * max(1, (64 << 20) // len(data)))
    binaries = {"native": build_dir / "test/minigzip", "translated": sandbox / "test/minigzip"}
    operations = {"compress": ([], plain, ".gz"), "compress -9": (["-9"], plain, ".9.gz"),
                  "decompress": (["-d"], work / "native.gz", ".out")}
    samples = {kind: {name: [] for name in operations} for kind in binaries}
    for _ in range(args.bench_runs):
        for name, (flags, source, suffix) in operations.items():
            for kind, binary in binaries.items():
                samples[kind][name].append(timed_filter([binary, *flags], source, work / f"{kind}{suffix}"))
    for suffix in (".gz", ".9.gz", ".out"):
        if (work / f"native{suffix}").read_bytes() != (work / f"translated{suffix}").read_bytes():
            raise RuntimeError(f"native{suffix} and translated{suffix} differ")
    if (work / "native.out").read_bytes() != plain.read_bytes():
        raise RuntimeError("decompressed output differs from the input")
    medians = {kind: {name: statistics.median(times) for name, times in runs.items()}
               for kind, runs in samples.items()}
    ratios = {name: round(medians["translated"][name] / medians["native"][name], 3) for name in operations}
    (out / "bench.json").write_text(json.dumps({"unit": "seconds", "input_bytes": plain.stat().st_size,
                                                "samples": samples, "medians": medians, "ratios": ratios},
                                               indent=1) + "\n")
    lines = ["| operation | native s | translated s | translated / native |", "| --- | ---: | ---: | ---: |"]
    lines += [f"| {name} | {medians['native'][name]:.3f} | {medians['translated'][name]:.3f} | {ratios[name]:.3f} |"
              for name in operations]
    (out / "bench.md").write_text("\n".join(lines) + "\n")
    log("\n".join(lines))
    shutil.rmtree(work)
    return {"geomean_ratio": round(statistics.geometric_mean(ratios.values()), 3), "report": "bench.md"}


def runtests_outcome(path):
    text = path.read_text(errors="replace")
    done = re.search(r"TESTDONE: (\d+) tests out of (\d+) reported OK", text)
    failed = re.search(r"TESTFAIL: These test cases failed: (.*)", text)
    ok, total = (int(done[1]), int(done[2])) if done else (0, 0)
    return ok, total, set(failed[1].split()) if failed else set()


def curl_suite(project_dir, build_dir, relinked, archive, out, args):
    shared = out / "suite-lib"
    shutil.rmtree(shared, ignore_errors=True)
    shared.mkdir()
    (shared / "libcurl.so.4").symlink_to(archive.with_suffix(".so"))
    command = ["perl", str(project_dir / "tests/runtests.pl"), "-a", "-s", f"-j{args.jobs}"]
    selection = ["~flaky", "~timing-dependent"]
    native_code, native_seconds = run([*command, *selection], out / "suite-native.log", cwd=build_dir / "tests",
                                      timeout=args.test_timeout)
    env = dict(os.environ, LD_LIBRARY_PATH=str(shared))
    code, seconds = run([*command, "-c", str(relinked["src/curl"]), *selection], out / "suite.log",
                        cwd=build_dir / "tests", env=env, timeout=args.test_timeout)
    native_ok, native_total, native_failed = runtests_outcome(out / "suite-native.log")
    ok, total, failed = runtests_outcome(out / "suite.log")
    regressions = sorted(failed - native_failed, key=int)
    if not total:
        regressions.append(f"no TESTDONE (exit {code})")
    return {"native_ok": native_ok, "native_total": native_total, "ok": ok, "total": total,
            "regressions": regressions, "native_seconds": native_seconds, "seconds": seconds,
            "log": "suite.log", "native_log": "suite-native.log"}


LZ4_MODES = [[], ["-1"], ["-3"], ["-9"], ["-12"], ["--fast=5"], ["-B4"], ["-B5", "-BD"], ["-B7", "--content-size"],
             ["--no-frame-crc"], ["-BX"], ["-l"], ["-l", "-9"]]


def lz4_suite(project_dir, build_dir, relinked, archive, out, args):
    inputs_dir = out / "suite-inputs"
    shutil.rmtree(inputs_dir, ignore_errors=True)
    inputs_dir.mkdir()
    sources = sorted(path for pattern in ["lib/*.[ch]", "programs/*.[ch]", "README.md", "LICENSE", "doc/*"]
                     for path in project_dir.glob(pattern) if path.is_file())
    (inputs_dir / "empty").write_bytes(b"")
    (inputs_dir / "all-sources").write_bytes(b"".join(path.read_bytes() for path in sources) * 4)
    state, noise = 0x12345678, bytearray()
    for _ in range(1 << 18):
        state = (state * 1103515245 + 12345) & 0xFFFFFFFF
        noise.append(state >> 24)
    (inputs_dir / "noise").write_bytes(bytes(noise))
    inputs = [*sources, *sorted(inputs_dir.iterdir())]
    native, translated = build_dir / "lz4", relinked["lz4"]

    def lz4(tool, arguments, data):
        start = time.perf_counter()
        result = subprocess.run([str(tool), *arguments], input=data, capture_output=True, timeout=120)
        return result.returncode, result.stdout, time.perf_counter() - start

    def case(item):
        mode, path = item
        data = path.read_bytes()
        native_code, native_frame, native_seconds = lz4(native, [*mode, "-c"], data)
        code, frame, seconds = lz4(translated, [*mode, "-c"], data)
        problems = []
        if code != native_code or frame != native_frame:
            problems.append("compress")
        for name, decoder in [("decompress", translated), ("native-decompress", native)]:
            result = lz4(decoder, ["-d", "-c"], frame)
            seconds += result[2] if decoder == translated else 0
            if result[0] or result[1] != data:
                problems.append(name)
        result = lz4(translated, ["-d", "-c"], native_frame)
        seconds += result[2]
        if result[0] or result[1] != data:
            problems.append("decompress-native-frame")
        label = f"{' '.join(mode) or 'default'} {os.path.relpath(path, project_dir)}"
        return label, native_code == 0, problems, native_seconds, seconds

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(case, [(mode, path) for mode in LZ4_MODES for path in inputs]))
    lines = [f"{label}: {'ok' if not problems else 'FAIL ' + ','.join(problems)}"
             for label, _, problems, _, _ in results]
    (out / "suite.log").write_text("\n".join(lines) + "\n")
    return {"native_ok": sum(ok for _, ok, _, _, _ in results), "native_total": len(results),
            "ok": sum(not problems for _, _, problems, _, _ in results), "total": len(results),
            "regressions": [label for label, _, problems, _, _ in results if problems],
            "native_seconds": round(sum(row[3] for row in results), 2),
            "seconds": round(sum(row[4] for row in results), 2), "log": "suite.log"}


ZSTD_MODES = [["-1"], ["-3"], ["-9"], ["-19"], ["--fast=5"], ["-3", "--long=24"]]


def zstd_suite(project_dir, build_dir, relinked, archive, out, args):
    inputs_dir = out / "suite-inputs"
    shutil.rmtree(inputs_dir, ignore_errors=True)
    inputs_dir.mkdir()
    sources = sorted(path for pattern in ["lib/*/*.c", "lib/*.h", "programs/*.c", "doc/*.md"]
                     for path in project_dir.glob(pattern) if path.is_file())
    (inputs_dir / "empty").write_bytes(b"")
    (inputs_dir / "all-sources").write_bytes(b"".join(path.read_bytes() for path in sources) * 4)
    state, noise = 0x12345678, bytearray()
    for _ in range(1 << 18):
        state = (state * 1103515245 + 12345) & 0xFFFFFFFF
        noise.append(state >> 24)
    (inputs_dir / "noise").write_bytes(bytes(noise))
    inputs = [*sources, *sorted(inputs_dir.iterdir())]
    native, translated = build_dir / "programs/zstd", relinked["programs/zstd"]

    def zstd(tool, arguments, data):
        start = time.perf_counter()
        result = subprocess.run([str(tool), *arguments], input=data, capture_output=True, timeout=120)
        return result.returncode, result.stdout, time.perf_counter() - start

    def case(item):
        mode, path = item
        data = path.read_bytes()
        native_code, native_frame, native_seconds = zstd(native, [*mode, "-c"], data)
        code, frame, seconds = zstd(translated, [*mode, "-c"], data)
        problems = []
        if code != native_code or frame != native_frame:
            problems.append("compress")
        for name, decoder, source in [("decompress", translated, frame), ("native-decompress", native, frame),
                                      ("decompress-native-frame", translated, native_frame)]:
            result = zstd(decoder, ["-d", "-c"], source)
            seconds += result[2] if decoder == translated else 0
            if result[0] or result[1] != data:
                problems.append(name)
        label = f"{' '.join(mode)} {os.path.relpath(path, project_dir)}"
        return label, native_code == 0, problems, native_seconds, seconds

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(case, [(mode, path) for mode in ZSTD_MODES for path in inputs]))
    lines = [f"{label}: {'ok' if not problems else 'FAIL ' + ','.join(problems)}"
             for label, _, problems, _, _ in results]
    (out / "suite.log").write_text("\n".join(lines) + "\n")
    return {"native_ok": sum(ok for _, ok, _, _, _ in results), "native_total": len(results),
            "ok": sum(not problems for _, _, problems, _, _ in results), "total": len(results),
            "regressions": [label for label, _, problems, _, _ in results if problems],
            "native_seconds": round(sum(row[3] for row in results), 2),
            "seconds": round(sum(row[4] for row in results), 2), "log": "suite.log"}


XXHSUM_ALGORITHMS = ["-H0", "-H1", "-H2", "-H3"]
XXHSUM_FORMATS = [[], ["--tag"], ["--little-endian"]]


def xxhsum_suite(project_dir, build_dir, relinked, archive, out, args):
    native, translated = build_dir / "xxhsum", relinked["xxhsum"]
    inputs_dir = out / "suite-inputs"
    shutil.rmtree(inputs_dir, ignore_errors=True)
    inputs_dir.mkdir()
    state, noise = 0x2545F491, bytearray()
    for _ in range(1 << 16):
        state = (state * 1103515245 + 12345) & 0xFFFFFFFF
        noise.append(state >> 24)
    (inputs_dir / "empty").write_bytes(b"")
    (inputs_dir / "noise").write_bytes(bytes(noise))
    (inputs_dir / "one-byte").write_bytes(b"x")
    (inputs_dir / "short").write_bytes(bytes(noise[:240]))
    inputs = sorted(inputs_dir.iterdir())

    def xxhsum(tool, arguments, data=None):
        start = time.perf_counter()
        result = subprocess.run([str(tool), *arguments], input=data, capture_output=True, timeout=120,
                                cwd=inputs_dir)
        return result.returncode, result.stdout, time.perf_counter() - start

    def case(item):
        algorithm, output_format = item
        problems, native_seconds, seconds = [], 0.0, 0.0
        names = [path.name for path in inputs]
        native_code, native_sums, native_time = xxhsum(native, [algorithm, *output_format, *names])
        code, sums, seconds = xxhsum(translated, [algorithm, *output_format, *names])
        native_seconds += native_time
        if (code, sums) != (native_code, native_sums):
            problems.append("hash")
        checksum_file = inputs_dir / f"sums{algorithm[2:]}{''.join(output_format).replace('-', '_')}.xxh"
        checksum_file.write_bytes(native_sums)
        for name, tool in [("check", translated), ("native-check", native)][: 0 if "--little-endian" in output_format else 2]:
            result = xxhsum(tool, ["-c", checksum_file.name])
            seconds += result[2] if tool == translated else 0
            if result[0]:
                problems.append(name)
        for path in inputs:
            data = path.read_bytes()
            if xxhsum(translated, [algorithm, *output_format], data)[:2] != xxhsum(native, [algorithm, *output_format], data)[:2]:
                problems.append(f"stdin {path.name}")
        return f"{algorithm} {' '.join(output_format)}".strip(), native_code == 0, problems, native_seconds, seconds

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(case, [(algorithm, output_format) for algorithm in XXHSUM_ALGORITHMS
                                       for output_format in XXHSUM_FORMATS]))
    benchmark = xxhsum(translated, ["-b", "-i1"])
    native_benchmark = xxhsum(native, ["-b", "-i1"])
    if benchmark[0] != native_benchmark[0]:
        results.append(("benchmark", native_benchmark[0] == 0, ["exit"], native_benchmark[2], benchmark[2]))
    lines = [f"{label}: {'ok' if not problems else 'FAIL ' + ','.join(problems)}"
             for label, _, problems, _, _ in results]
    (out / "suite.log").write_text("\n".join(lines) + "\n")
    return {"native_ok": sum(ok for _, ok, _, _, _ in results), "native_total": len(results),
            "ok": sum(not problems for _, _, problems, _, _ in results), "total": len(results),
            "regressions": [label for label, _, problems, _, _ in results if problems],
            "native_seconds": round(sum(row[3] for row in results), 2),
            "seconds": round(sum(row[4] for row in results), 2), "log": "suite.log"}


ONIGURUMA_TESTS = ["test_utf8", "test_syntax", "test_options", "testc", "testcu", "test_regset", "test_back"]


def oniguruma_suite(project_dir, build_dir, relinked, archive, out, args):
    def case(name):
        native = run_case([f"test/{name}"], build_dir)
        translated = run_case([str(relinked[f"test/{name}"])], build_dir)
        same = translated[0] == native[0] and translated[1] == native[1]
        return name, native[0] == 0, same and translated[0] == 0, native[2], translated[2], translated[1]

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(case, ONIGURUMA_TESTS))
    (out / "suite.log").write_text("".join(
        f"{name}: {'ok' if ok else 'FAIL'}\n{stdout.decode(errors='replace')}\n"
        for name, _, ok, _, _, stdout in results))
    return {"native_ok": sum(row[1] for row in results), "native_total": len(results),
            "ok": sum(row[2] for row in results), "total": len(results),
            "regressions": [row[0] for row in results if not row[2]],
            "native_seconds": round(sum(row[3] for row in results), 2),
            "seconds": round(sum(row[4] for row in results), 2), "log": "suite.log"}


def libuv_suite(project_dir, build_dir, relinked, archive, out, args):
    native, translated = build_dir / "uv_run_tests_a", relinked["uv_run_tests_a"]
    names = subprocess.run([str(native), "--list"], capture_output=True, text=True, cwd=build_dir).stdout.split()

    def outcome(binary, name):
        start = time.perf_counter()
        try:
            code = subprocess.run([str(binary), name], capture_output=True, cwd=build_dir, timeout=60).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
        return code == 0, time.perf_counter() - start

    results = []
    for name in names:
        native_ok, native_seconds = outcome(native, name)
        ok, seconds = outcome(translated, name)
        results.append((name, native_ok, ok, native_seconds, seconds))
    lines = [f"{name}: native {'ok' if native_ok else 'fail'}, translated {'ok' if ok else 'fail'}"
             for name, native_ok, ok, _, _ in results]
    (out / "suite.log").write_text("\n".join(lines) + "\n")
    return {"native_ok": sum(row[1] for row in results), "native_total": len(results),
            "ok": sum(row[2] for row in results), "total": len(results),
            "regressions": [row[0] for row in results if row[1] and not row[2]],
            "native_seconds": round(sum(row[3] for row in results), 2),
            "seconds": round(sum(row[4] for row in results), 2), "log": "suite.log"}


NGINX_CONF = """daemon off;
worker_processes 4;
pid {work}/nginx.pid;
error_log {work}/error.log;
events {{ worker_connections 1024; }}
http {{
    access_log off;
    sendfile on;
    keepalive_requests 1000000;
    client_body_temp_path {work}/body;
    proxy_temp_path {work}/proxy;
    fastcgi_temp_path {work}/fastcgi;
    uwsgi_temp_path {work}/uwsgi;
    scgi_temp_path {work}/scgi;
    server {{ listen 127.0.0.1:{port}; root {work}/www; }}
}}
"""


def timed(command, cwd):
    start = time.perf_counter()
    subprocess.run(command, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return time.perf_counter() - start


def curl_benchmark(project_dir, build_dir, sandbox, out, args):
    work = out / "bench"
    shutil.rmtree(work, ignore_errors=True)
    (work / "www").mkdir(parents=True)
    (work / "www/small.txt").write_bytes(b"x" * 512)
    with open(work / "www/large.bin", "wb") as handle:
        chunk = os.urandom(1 << 20)
        for _ in range(1024):
            handle.write(chunk)
    port = free_port()
    (work / "nginx.conf").write_text(NGINX_CONF.format(work=work, port=port))
    small = 20000
    configs = {
        "file small x20000": [f'url = "file://{work}/www/small.txt"\noutput = "/dev/null"\n'] * small,
        "http small x20000": [f'url = "http://127.0.0.1:{port}/small.txt"\noutput = "/dev/null"\n'] * small,
    }
    for name, lines in configs.items():
        (work / f"{name.split()[0]}.cfg").write_text("".join(lines))
    operations = {
        "file small x20000": ["-s", "-K", "file.cfg"],
        "http small x20000": ["-s", "-K", "http.cfg"],
        "file large 1GiB": ["-s", "-o", "/dev/null", f"file://{work}/www/large.bin"],
        "http large 1GiB": ["-s", "-o", "/dev/null", f"http://127.0.0.1:{port}/large.bin"],
    }
    binaries = {"native": build_dir / "src/curl", "translated": sandbox / "src/curl"}
    server = subprocess.Popen([project_dir.parent / "nginx/objs/nginx", "-p", work, "-c", work / "nginx.conf",
                               "-e", work / "error.log"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        deadline = time.time() + 10
        while True:
            try:
                socket.create_connection(("127.0.0.1", port), 1).close()
                break
            except OSError:
                if time.time() > deadline:
                    raise RuntimeError("nginx did not start")
                time.sleep(0.1)
        samples = {kind: {name: [] for name in operations} for kind in binaries}
        for kind, binary in binaries.items():
            for flags in operations.values():
                timed([binary, *flags], work)
        for _ in range(args.bench_runs):
            for name, flags in operations.items():
                for kind, binary in binaries.items():
                    samples[kind][name].append(timed([binary, *flags], work))
    finally:
        server.terminate()
        server.wait()
    medians = {kind: {name: statistics.median(times) for name, times in runs.items()}
               for kind, runs in samples.items()}
    ratios = {name: round(medians["translated"][name] / medians["native"][name], 3) for name in operations}
    (out / "bench.json").write_text(json.dumps({"unit": "seconds", "samples": samples, "medians": medians,
                                                "ratios": ratios}, indent=1) + "\n")
    lines = ["| operation | native s | translated s | translated / native |", "| --- | ---: | ---: | ---: |"]
    lines += [f"| {name} | {medians['native'][name]:.3f} | {medians['translated'][name]:.3f} | {ratios[name]:.3f} |"
              for name in operations]
    (out / "bench.md").write_text("\n".join(lines) + "\n")
    log("\n".join(lines))
    shutil.rmtree(work)
    return {"geomean_ratio": round(statistics.geometric_mean(ratios.values()), 3), "report": "bench.md"}


def native_arguments(argv, entry):
    kept, skip = [], False
    for argument in argv:
        if skip:
            skip = False
        elif argument in {"-o", "-MF", "-MT", "-MQ"}:
            skip = True
        elif argument in {"-c", "-M", "-MM", "-MD", "-MMD", "-MP"} or argument == entry["file"]:
            continue
        else:
            kept.append(argument)
    return kept


def native_compile_seconds(units, out, jobs):
    objects = out / "native-objects"
    objects.mkdir(exist_ok=True)

    def compile_unit(unit):
        output = objects / (Path(unit["file"]).stem + ".o")
        result = subprocess.run([*unit["native"], "-c", unit["file"], "-o", output],
                                cwd=unit["directory"], capture_output=True, text=True)
        return unit["file"], result.returncode, result.stderr

    start = time.perf_counter()
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        failures = [(path, stderr) for path, code, stderr in pool.map(compile_unit, units) if code]
    seconds = round(time.perf_counter() - start, 1)
    shutil.rmtree(objects)
    return seconds, failures


def format_crate(crate, jobs):
    def format_file(path):
        result = subprocess.run(["rustfmt", "--edition", "2024", path], capture_output=True, text=True)
        return path, result.returncode

    start = time.perf_counter()
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        failures = [str(path.relative_to(crate)) for path, code in
                    pool.map(format_file, sorted((crate / "src").rglob("*.rs"))) if code]
    return round(time.perf_counter() - start, 1), failures


def openblas_smoke(project_dir, translated_archive, out):
    test_dir = out / "openblas-smoke"
    test_dir.mkdir(exist_ok=True)
    source = test_dir / "smoke.c"
    source.write_text("""#include <cblas.h>
#include <stdio.h>
int main(void) {
    const double a[] = {1, 2, 3, 4};
    const double b[] = {5, 6, 7, 8};
    double c[] = {0, 0, 0, 0};
    cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, 2, 2, 2, 1, a, 2, b, 2, 0, c, 2);
    printf("%.0f %.0f %.0f %.0f\\n", c[0], c[1], c[2], c[3]);
    return c[0] == 19 && c[1] == 22 && c[2] == 43 && c[3] == 50 ? 0 : 1;
}
""")
    include = project_dir / "include"
    native_archive = project_dir / "libopenblas.a"
    records = []
    for label, archives in (("native", [native_archive]),
                            ("translated", [translated_archive, native_archive])):
        executable = test_dir / label
        command = ["clang", f"-I{include}", str(source), *map(str, archives), "-lgfortran", *RUST_NATIVE_LIBS,
                   "-o", str(executable)]
        result = subprocess.run(command, cwd=project_dir, capture_output=True, text=True)
        if result.returncode:
            (test_dir / f"{label}-link.log").write_text(result.stdout + result.stderr)
            return 1, {"error": f"{label} smoke link failed", "log": f"openblas-smoke/{label}-link.log"}
        result = subprocess.run([executable], capture_output=True, text=True)
        records.append((label, result.returncode, result.stdout.strip()))
    (test_dir / "results.json").write_text(json.dumps(records, indent=2) + "\n")
    ok = records[0][1:] == records[1][1:] and records[0][1] == 0
    return (0 if ok else 1), {"native": records[0][1:], "translated": records[1][1:],
                              "log": "openblas-smoke/results.json"}


def translation_unit(entry, source, recipe, flavor):
    argv = entry.get("arguments") or shlex.split(entry["command"])
    args = pp_diff.kept_args(argv, entry["directory"])
    args += [f"-idirafter{directory}" for directory in recipe.host_includes]
    return {
        "directory": entry["directory"],
        "file": str(source),
        "arguments": [COMPILERS[flavor], *args, "-c", str(source)],
        "native": native_arguments(argv, entry),
        "standalone": "-S" in argv,
    }


def archive_members(make_dir, archives):
    return [member for archive in archives
            for member in subprocess.run(["ar", "t", archive], cwd=make_dir, capture_output=True, text=True,
                                         check=True).stdout.split()]


def translation_units(project_dir, recipe, database, variables, flavor):
    if isinstance(recipe, MakeLibrary):
        objects = archive_members(project_dir / recipe.make_dir, recipe.archives)
    else:
        objects = [word for name in recipe.objects for word in (variables[name].split() if name in variables else [name])
                   if word not in recipe.native_objects]
    wanted = {Path(obj).stem: obj for obj in objects}
    found = {}
    for entry in json.loads(database.read_text()):
        source = Path(pp_diff.absolute(entry["directory"], entry["file"])).resolve()
        if source.suffix != ".c" or source.stem not in wanted or source.stem in found or not source.exists():
            continue
        found[source.stem] = translation_unit(entry, source, recipe, flavor)
    missing = sorted(set(wanted) - set(found))
    if missing:
        raise SystemExit(f"no compile command for {', '.join(missing)}")
    return [found[Path(obj).stem] for obj in objects]


def every_translation_unit(recipe, database, flavor):
    units = {}
    for entry in json.loads(database.read_text()):
        source = Path(pp_diff.absolute(entry["directory"], entry["file"])).resolve()
        if source.suffix == ".c" and source.exists() and source not in units:
            units[source] = translation_unit(entry, source, recipe, flavor)
    return list(units.values())


def all_c_translation_units(recipe, database, flavor, project_dir):
    units = {}
    members = None
    if recipe.archive:
        members = {Path(member).name for member in archive_members(project_dir, [recipe.archive])}
    entries = json.loads(database.read_text())
    if recipe.object_prefixes:
        entries.extend(openblas_build_log_entries(project_dir, recipe.object_prefixes))
    for entry in entries:
        source = Path(pp_diff.absolute(entry["directory"], entry["file"])).resolve()
        if source.suffix != ".c" or not source.exists() or source in units:
            continue
        output = Path(entry.get("output", "")).name
        if members is not None and output not in members:
            continue
        if recipe.object_prefixes and not any(output.startswith(prefix) for prefix in recipe.object_prefixes):
            continue
        argv = entry.get("arguments") or shlex.split(entry["command"])
        if not all(arg in argv for arg in recipe.required_args):
            continue
        units[source] = translation_unit(entry, source, recipe, flavor)
    return list(units.values())


def openblas_build_log_entries(project_dir, prefixes):
    entries = []
    directory = project_dir
    for line in (project_dir / "build-clang.log").read_text(errors="replace").splitlines():
        match = re.search(r"Entering directory '([^']+)'", line)
        if match:
            directory = Path(match[1])
            continue
        match = re.search(r"Leaving directory '([^']+)'", line)
        if match:
            directory = Path(match[1]).parent
            continue
        try:
            arguments = shlex.split(line)
        except ValueError:
            continue
        if not arguments or Path(arguments[0]).name not in {"clang", "clang-23"} or "-c" not in arguments:
            continue
        if "-o" not in arguments:
            continue
        output = arguments[arguments.index("-o") + 1]
        if not any(Path(output).name.startswith(prefix) for prefix in prefixes):
            continue
        source = next((word for word in reversed(arguments) if word.endswith(".c")), None)
        if source:
            entries.append({"directory": str(directory), "file": source, "arguments": arguments, "output": output})
    return entries


def ninja_tool(build_dir, *args):
    return subprocess.run(["ninja", "-C", build_dir, "-t", *args], capture_output=True, text=True,
                          check=True).stdout


def target_objects(build_dir, target):
    objects, reading = [], False
    target = (build_dir / target).resolve().relative_to(build_dir.resolve())
    for line in ninja_tool(build_dir, "query", str(target)).splitlines():
        line = line.strip()
        if line.startswith("input:"):
            reading = True
        elif line.startswith("outputs:"):
            break
        elif reading and line.endswith(".o") and not line.startswith("|"):
            objects.append((build_dir / line).resolve())
    if not objects:
        raise SystemExit(f"ninja -t query {target} listed no objects")
    return objects


def ninja_inputs(build_dir, target):
    inputs, reading = [], False
    for line in ninja_tool(build_dir, "query", target).splitlines():
        line = line.strip()
        if line.startswith("input:"):
            reading = True
        elif line.startswith("outputs:"):
            break
        elif reading and line and not line.startswith("|"):
            inputs.append(line)
    return inputs


def extension_objects(build_dir, extension):
    command = link_command(build_dir, extension)
    archives = [token for token in command if token.endswith(".a") and (build_dir / token).exists()]
    objects = [obj for target in [extension, *archives] for obj in ninja_inputs(build_dir, target)
               if obj.endswith(".o")]
    return command, archives, objects


def extension_units(build_dir, recipe, flavor):
    _, _, objects = extension_objects(build_dir, recipe.extension)
    units = []
    for obj in objects:
        source = Path(ninja_inputs(build_dir, obj)[0])
        if source.suffix != ".c":
            continue
        entry = {"directory": str(build_dir), "file": str(source), "output": obj,
                 "command": ninja_tool(build_dir, "commands", obj).strip().splitlines()[-1]}
        units.append(translation_unit(entry, (build_dir / source).resolve(), recipe, flavor))
    return units


def python_extension_test(project_dir, build_dir, recipe, translated_archive, out, args):
    command, archives, objects = extension_objects(build_dir, recipe.extension)
    native = {obj for obj in objects if Path(ninja_inputs(build_dir, obj)[0]).suffix != ".c"}
    link = []
    for token in command:
        if token in archives:
            link += [obj for obj in ninja_inputs(build_dir, token) if obj in native]
        elif token.endswith(".o") and token not in native:
            continue
        elif token == "-Wl,--end-group":
            link += [str(translated_archive), token]
        else:
            link.append(token)
    output = link.index("-o") + 1
    translated_so = out / "extension" / Path(link[output]).name
    translated_so.parent.mkdir(exist_ok=True)
    link[output] = str(translated_so)
    link += RUST_NATIVE_LIBS
    code, seconds = run(link, out / "extension-link.log", cwd=build_dir)
    if code:
        return 1, {"error": "extension link failed", "log": "extension-link.log"}
    results = {"link_seconds": seconds}
    python = args.corpus / recipe.python
    trees = [("native", None), ("translated", translated_so)] if args.native_test else [("translated", translated_so)]
    for label, replacement in trees:
        destdir = out / f"install-{label}"
        if destdir.exists():
            shutil.rmtree(destdir)
        code, _ = run([python, project_dir / "vendored-meson/meson/meson.py", "install", "-C", build_dir,
                       "--destdir", destdir, "--quiet", "--no-rebuild"], out / f"install-{label}.log")
        if code:
            return 1, {"error": f"{label} install failed", "log": f"install-{label}.log"}
        site = next(destdir.rglob("site-packages"))
        if replacement:
            shutil.copy2(replacement, next(site.rglob(Path(recipe.extension).name)))
        env = dict(os.environ, PYTHONPATH=str(site))
        test = [python, "-m", "pytest", "-q", "-p", "no:cacheprovider",
                *(str(site / path) for path in recipe.test), *args.test_args]
        code, seconds = run(test, out / f"test-{label}.log", cwd=out, env=env, timeout=args.test_timeout)
        tail = (out / f"test-{label}.log").read_text(errors="replace").strip().splitlines()
        results[label] = {"code": code, "seconds": seconds, "summary": tail[-1] if tail else ""}
    failed = results["translated"]["code"] != 0
    return (1 if failed else 0), results


def link_command(build_dir, executable):
    segments, segment = [], []
    for token in shlex.split(ninja_tool(build_dir, "commands", executable).strip().splitlines()[-1]):
        if token == "&&":
            segments.append(segment)
            segment = []
        else:
            segment.append(token)
    segments.append(segment)
    return next(segment for segment in segments if "-o" in segment)


def units_for_objects(objects, recipe, database, flavor):
    found = {}
    for entry in json.loads(database.read_text()):
        output = entry.get("output")
        if not output:
            continue
        output = Path(pp_diff.absolute(entry["directory"], output)).resolve()
        source = Path(pp_diff.absolute(entry["directory"], entry["file"])).resolve()
        if output in objects and source.suffix == ".c":
            found[output] = translation_unit(entry, source, recipe, flavor)
    missing = [str(obj) for obj in objects if obj not in found]
    if missing:
        raise SystemExit(f"no compile command for {', '.join(missing)}")
    return [found[obj] for obj in objects]


def library_units(build_dir, recipe, database, flavor):
    objects = [obj for library in [recipe.library, *recipe.components] for obj in target_objects(build_dir, library)]
    return units_for_objects(objects, recipe, database, flavor)


def executable_units(build_dir, executable, recipe, database, flavor, shared_library):
    objects = target_objects(build_dir, executable)
    command = link_command(build_dir, executable)
    project_libraries = {(build_dir / name).resolve() for name in [recipe.library, *recipe.variants]}
    libraries = []
    for token in command[1:]:
        path = (build_dir / token).resolve()
        if path in project_libraries:
            libraries += [str(shared_library), f"-Wl,-rpath,{shared_library.parent}"]
        elif path.suffix in {".a", ".so"} or ".so." in path.name:
            if path.is_relative_to(build_dir.resolve()) and path.exists():
                objects += target_objects(build_dir, path)
            elif Path(token).is_absolute():
                libraries.append(token)
        elif token.startswith("-l"):
            libraries.append(token)
    return units_for_objects(objects, recipe, database, flavor), libraries


def ctest_cases(build_dir):
    listing = subprocess.run(["ctest", "--show-only=json-v1"], cwd=build_dir, capture_output=True, text=True,
                             check=True).stdout
    cases = []
    for test in json.loads(listing)["tests"]:
        properties = {item["name"]: item["value"] for item in test.get("properties", [])}
        environment = dict(item.split("=", 1) for item in properties.get("ENVIRONMENT", []))
        cases.append({"name": test["name"], "command": test["command"], "env": environment,
                      "cwd": properties.get("WORKING_DIRECTORY", str(build_dir))})
    return cases


CMAKE_TEST_COMMAND = "-DTEST_COMMAND="


def ctest_executable(command, build_dir):
    index = 2 if Path(command[0]).name in {"bash", "sh"} and len(command) > 2 else 0
    if Path(command[0]).name == "cmake":
        index = next((i for i, word in enumerate(command) if word.startswith(CMAKE_TEST_COMMAND)), None)
        if index is None:
            return None
        path = Path(command[index].removeprefix(CMAKE_TEST_COMMAND)).resolve()
    else:
        path = Path(command[index]).resolve()
    if not path.is_relative_to(build_dir.resolve()):
        return None
    return index, str(path.relative_to(build_dir.resolve()))


def ctest_script(command, build_dir):
    if len(command) != 2 or Path(command[0]).name not in {"bash", "sh"}:
        return None
    path = Path(command[1]).resolve()
    return path if path.is_relative_to(build_dir.resolve()) else None


def translated_script(script, build_dir, relinked, sandbox):
    text = script.read_text()
    for tool in sorted(relinked, key=len, reverse=True):
        text = text.replace(str(build_dir.resolve() / tool), str(relinked[tool]))
    directory = sandbox / "scripts" / script.stem
    directory.mkdir(parents=True, exist_ok=True)
    copy = directory / script.name
    copy.write_text(text)
    return copy


def relink(build_dir, executable, libraries, archive, destination):
    libraries = {(build_dir / library).resolve() for library in libraries}
    command = link_command(build_dir, executable)
    linked, index = [], 0
    while index < len(command):
        token = command[index]
        if token == "-Xlinker" and command[index + 1].startswith("--dependency-file"):
            index += 2
            continue
        if token == "-o":
            output = destination / command[index + 1]
            output.parent.mkdir(parents=True, exist_ok=True)
            linked += ["-o", str(output)]
            index += 2
            continue
        linked.append(str(archive) if (build_dir / token).resolve() in libraries else token)
        index += 1
    result = subprocess.run([*linked, *RUST_NATIVE_LIBS], cwd=build_dir, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(f"relinking {executable} failed:\n{result.stderr[-2000:]}")
    return output


def translate_executable(project_dir, build_dir, executable, recipe, database, flavor, destination, profile,
                         shared_library):
    units, libraries = executable_units(build_dir, executable, recipe, database, flavor, shared_library)
    work = destination / "translated" / executable.replace("/", "_")
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    commands = work / "compile_commands.json"
    commands.write_text(json.dumps([{key: value for key, value in unit.items() if key not in ("native", "standalone")}
                                    for unit in units], indent=1) + "\n")
    crate = work / "crate"
    code, _ = run([SLATE, "translate-project", "--compile-commands", commands, project_dir, crate],
                  work / "translate.log")
    if code:
        raise RuntimeError(f"translating {executable} failed; see {work / 'translate.log'}")
    target_dir = destination / "translated" / "cargo-target"
    flags = " ".join(f"-C link-arg={library}" for library in libraries)
    env = dict(os.environ, CARGO_TARGET_DIR=str(target_dir),
               RUSTFLAGS=" ".join(filter(None, [os.environ.get("RUSTFLAGS"), "-A warnings", flags])))
    code, _ = run(["cargo", "build", "--profile", profile], work / "build.log", cwd=crate, env=env)
    if code:
        raise RuntimeError(f"building {executable} failed; see {work / 'build.log'}")
    package = re.search(r'^name = "([^"]+)"', (crate / "Cargo.toml").read_text(), re.MULTILINE)[1]
    binary = destination / executable
    binary.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(target_dir / ("debug" if profile == "dev" else profile) / package, binary)
    return binary


def run_case(command, cwd, stdin=None, timeout=300, executable=None, env=None):
    start = time.perf_counter()
    try:
        with open(stdin, "rb") if stdin else open(os.devnull, "rb") as handle:
            result = subprocess.run(command, cwd=cwd, stdin=handle, capture_output=True, timeout=timeout,
                                    executable=executable, env=env)
        code, stdout = result.returncode, result.stdout
    except subprocess.TimeoutExpired:
        code, stdout = "timeout", b""
    return code, stdout, time.perf_counter() - start


def run_differential(differential, path, build_dir, executable):
    with tempfile.TemporaryDirectory() as directory:
        arguments = [arg.replace("{input}", str(path)).replace("{output}", directory) for arg in differential.args]
        code, stdout, seconds = run_case([differential.tool, *arguments], build_dir,
                                         path if differential.stdin else None, 60, executable)
        written = b"".join(file.read_bytes() for file in sorted(Path(directory).rglob("*")) if file.is_file())
    return code, stdout + written, seconds


def library_tests(project_dir, build_dir, recipe, archive, database, args, out):
    sandbox = out / "test-tree"
    if sandbox.exists():
        shutil.rmtree(sandbox)
    cases, skipped = [], []
    for case in ctest_cases(build_dir) if recipe.ctest else []:
        found = ctest_executable(case["command"], build_dir)
        script = ctest_script(case["command"], build_dir)
        if found:
            cases.append({**case, "index": found[0], "executable": found[1]})
        elif script and recipe.tools:
            cases.append({**case, "script": script})
        else:
            skipped.append(case)
    executables = {case["executable"] for case in cases if "executable" in case} | set(recipe.tools)
    if recipe.translate_tests:
        shared_library = archive.with_suffix(".so")
        relinked = {name: translate_executable(project_dir, build_dir, name, recipe, database, args.mode,
                                               sandbox, args.profile, shared_library)
                    for name in sorted(executables)}
    else:
        relinked = {name: relink(build_dir, name, [recipe.library, *recipe.components, *recipe.variants], archive,
                                 sandbox)
                    for name in sorted(executables)}

    def compare(case):
        command = case["command"]
        env = dict(os.environ, **recipe.test_env, **case["env"])
        if "script" in case:
            copy = translated_script(case["script"], build_dir, relinked, sandbox)
            return run_case(command, case["cwd"], env=env), run_case([command[0], str(copy)], copy.parent, env=env)
        index = case["index"]
        prefix = CMAKE_TEST_COMMAND if command[index].startswith(CMAKE_TEST_COMMAND) else ""
        translated = [*command[:index], prefix + str(relinked[case["executable"]]), *command[index + 1:]]
        return run_case(command, case["cwd"], env=env), run_case(translated, case["cwd"], env=env)

    by_cwd = {}
    for position, case in enumerate(cases):
        by_cwd.setdefault(str(Path(case["cwd"]).resolve()), []).append(position)

    def compare_serially(positions):
        return [(position, compare(cases[position])) for position in positions]

    outcomes = [None] * len(cases)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for group in pool.map(compare_serially, by_cwd.values()):
            for position, outcome in group:
                outcomes[position] = outcome
    rows, failures, seconds = [], 0, {"native": 0.0, "translated": 0.0}
    for case, (native, translated) in zip(cases, outcomes):
        seconds["native"] += native[2]
        seconds["translated"] += translated[2]
        same = translated[1] == native[1] or not recipe.compare_stdout
        result = "FAIL" if translated[0] != 0 else "ok" if same else "STDOUT DIFFERS"
        failures += result != "ok"
        rows.append(f"| ctest {case['name']} | {native[0]} | {translated[0]} | {result} |")
    rows += [f"| ctest {case['name']} | | | skipped: runs {Path(case['command'][0]).name} |" for case in skipped]
    inputs = sorted(path for pattern in recipe.inputs for path in project_dir.glob(pattern))
    mismatches = 0
    for differential in recipe.differential:
        for path in inputs:
            native = run_differential(differential, path, build_dir, build_dir / differential.tool)
            translated = run_differential(differential, path, build_dir, relinked[differential.tool])
            seconds["native"] += native[2]
            seconds["translated"] += translated[2]
            same = native[:2] == translated[:2]
            mismatches += not same
            rows.append(f"| {differential.tool} {os.path.relpath(path, project_dir)} | {native[0]} | "
                        f"{translated[0]} | {'ok' if same else 'MISMATCH'} |")
    suite = recipe.suite(project_dir, build_dir, relinked, archive, out, args) if recipe.suite else {}
    if suite:
        failures += len(suite["regressions"])
        seconds["native"] += suite["native_seconds"]
        seconds["translated"] += suite["seconds"]
        rows.append(f"| suite | {suite['native_ok']}/{suite['native_total']} ok | "
                    f"{suite['ok']}/{suite['total']} ok | "
                    f"{'ok' if not suite['regressions'] else 'REGRESSIONS ' + ' '.join(suite['regressions'])} |")
    lines = ["| case | native exit | translated exit | result |", "| --- | --- | --- | --- |", *rows]
    (out / "test.md").write_text("\n".join(lines) + "\n")
    log("\n".join(lines))
    return {"ctest": len(cases), "ctest_failures": failures, "ctest_skipped": len(skipped), "suite": suite,
            "differential": len(rows) - len(cases) - len(skipped), "mismatches": mismatches, "report": "test.md",
            "native_seconds": round(seconds["native"], 2), "seconds": round(seconds["translated"], 2),
            "test_over_native": round(seconds["translated"] / seconds["native"], 2) if seconds["native"] else None}


def make_link_command(make_dir, compiler, tool):
    output = subprocess.run(["make", "-Bn", f"CC={compiler}", tool], cwd=make_dir, capture_output=True, text=True,
                            check=True).stdout
    for line in reversed(output.splitlines()):
        words = shlex.split(line)
        if "-o" in words and words.index("-o") + 1 < len(words) and words[words.index("-o") + 1] == tool:
            return words
    raise RuntimeError(f"make -Bn {tool} printed no link command")


def relink_make_tools(make_dir, recipe, variables, compiler, archive, destination):
    archives = {(make_dir / name).resolve() for name in recipe.archives}
    destination.mkdir(parents=True, exist_ok=True)
    tools = {}
    for tool in (word for name in recipe.tools for word in variables[name].split()):
        command = make_link_command(make_dir, compiler, tool)
        command[command.index("-o") + 1] = str(destination / tool)
        command = [str(archive) if (make_dir / word).resolve() in archives else word for word in command]
        result = subprocess.run([*command, *RUST_NATIVE_LIBS], cwd=make_dir, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f"relinking {tool} failed:\n{result.stderr[-2000:]}")
        tools[tool] = destination / tool
    return tools


def make_library_tests(project_dir, recipe, variables, archive, out, args):
    make_dir = project_dir / recipe.make_dir
    translated = relink_make_tools(make_dir, recipe, variables, COMPILERS[args.mode], archive,
                                   out / "translated-tools")
    runs = [("translated", "test-tree", translated)]
    if args.native_test:
        runs.append(("native", "test-tree-native", {tool: make_dir / tool for tool in translated}))
    results = {}
    for label, name, tools in runs:
        sandbox = test_sandbox(project_dir, recipe, None, out, args.jobs, name)
        for tool, path in tools.items():
            link = sandbox / recipe.tools_dir / tool
            link.parent.mkdir(parents=True, exist_ok=True)
            link.symlink_to(path)
        results[label] = run([*recipe.test, *args.test_args], out / f"test-{label}.log",
                             cwd=sandbox / recipe.test_dir, timeout=args.test_timeout, stdin=subprocess.PIPE)
    code, seconds = results["translated"]
    summary = {"seconds": seconds, "log": "test-translated.log", "exit": code, "tools": len(translated)}
    if "native" in results:
        native_code, native_seconds = results["native"]
        summary |= {"native_seconds": native_seconds, "native_exit": native_code, "native_log": "test-native.log",
                    "test_over_native": round(seconds / native_seconds, 2) if native_seconds else None}
    return code, summary


def barrier_rows(entry):
    args = entry["arguments"][1:-2]
    result = subprocess.run([SLATE, "lowering-barriers", *args, entry["file"]],
                            cwd=entry["directory"], capture_output=True, text=True)
    rows = []
    for line in result.stdout.splitlines():
        parts = line.split("\t")
        if len(parts) == 2 and parts[1] == "ok":
            rows.append({"scope": parts[0], "site": "", "kind": "ok", "detail": ""})
        elif len(parts) >= 4:
            rows.append({"scope": parts[0], "site": parts[1], "kind": parts[2], "detail": parts[3]})
        elif len(parts) == 3 and parts[0] == "<invalid>":
            scope, _, detail = parts[2].partition(": ")
            rows.append({"scope": scope, "site": parts[1], "kind": "invalid", "detail": f"invalid IR: {detail}"})
    if result.returncode and not rows:
        error = [line for line in result.stderr.splitlines() if "×" in line] or result.stderr.strip().splitlines()
        detail = re.sub(r"^.*× (parse \S+: )?", "", error[0]).strip() if error else f"exit {result.returncode}"
        rows.append({"scope": "<tu>", "site": "", "kind": "error", "detail": detail})
    return entry["file"], rows


def barrier_cluster(detail):
    detail = re.sub(r"^(global|function|declaration) [^:]+: ", r"\1 <name>: ", detail)
    detail = re.split(r" (?=[a-z_]+<)", detail, maxsplit=1)[0]
    detail = re.sub(r"@type[0-9]+", "@type", detail)
    detail = re.sub(r"(%|operand: |alternative: )[0-9]+", r"\1N", detail)
    return detail[:160]


def barrier_origin(site, project_dir):
    spelled = re.search(r"\(spelled at (.*)\)$", site)
    location = spelled[1] if spelled else site.split(" (")[0]
    path, _, line = location.rpartition(":")[0].rpartition(":")
    path = os.path.relpath(os.path.normpath(path), project_dir) if path else location
    return f"{path}:{line}" if path else location


def barrier_report(units, project_dir, out, jobs):
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        results = dict(pool.map(barrier_rows, units))
    rows = [{"tu": os.path.relpath(tu, project_dir), **row} for tu, tu_rows in results.items() for row in tu_rows]
    (out / "barriers.json").write_text(json.dumps(rows, indent=1) + "\n")
    blocked = [row for row in rows if row["kind"] != "ok"]
    functions = sum(row["scope"] not in ("<module>", "<tu>") and not row["scope"].startswith("<declaration ")
                    for row in rows)
    kinds = collections.defaultdict(lambda: [0, set(), collections.Counter(), collections.Counter()])
    for row in blocked:
        key = f"{row['kind']}: {barrier_cluster(row['detail'])}"
        kinds[key][0] += 1
        kinds[key][1].add(row["tu"])
        kinds[key][2][barrier_origin(row["site"], project_dir)] += 1
        kinds[key][3][row["scope"]] += 1
    lines = [
        "# Lowering barriers",
        "",
        f"- TUs: {len(results)}, with barriers: {len({row['tu'] for row in blocked})}",
        f"- functions and globals: {len(rows)} rows, {functions} functions, {len(blocked)} blocked",
        "",
        "| count | TUs | barrier | top origins | top scopes |",
        "| ---: | ---: | --- | --- | --- |",
        *(f"| {count} | {len(tus)} | `{key}` | "
          f"{', '.join(f'{origin} ({n})' for origin, n in origins.most_common(3))} | "
          f"{', '.join(f'{scope} ({n})' for scope, n in scopes.most_common(3))} |"
          for key, (count, tus, origins, scopes) in sorted(kinds.items(), key=lambda item: -item[1][0])),
        "",
        "| TU | scope | site | barrier |",
        "| --- | --- | --- | --- |",
        *(f"| {row['tu']} | {row['scope']} | {row['site']} | `{row['detail']}` |" for row in blocked),
    ]
    (out / "barriers.md").write_text("\n".join(lines) + "\n")
    return len(blocked)


def shared_dependencies(library):
    dynamic = subprocess.run(["readelf", "-d", library], capture_output=True, text=True, check=True).stdout
    needed = re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", dynamic)
    return [f"-l:{name}" for name in needed if not name.startswith(("libc.so", "ld-linux"))]


def link_flags(project_dir, recipe, variables):
    make_dir = project_dir / recipe.make_dir
    flags = [str((make_dir / archive).resolve()) for archive in recipe.archives]
    for word in variables[recipe.libs].split():
        flags.append(str((make_dir / word).resolve()) if word.endswith(".a") else word)
    flags += [str((make_dir / obj).resolve()) for obj in recipe.native_objects]
    return flags + recipe.ldflags


def write_cargo_config(crate, out, link_args, runner=None):
    rustflags = [*shlex.split(os.environ.get("RUSTFLAGS", "")), "-A", "warnings",
                 *(f"-Clink-arg={arg}" for arg in link_args)]
    lines = ["[build]", f"target = {json.dumps(host_triple())}",
             f"target-dir = {json.dumps(os.path.relpath(out / 'cargo-target', crate))}",
             f"rustflags = {json.dumps(rustflags)}"]
    if runner:
        lines += ["", f"[target.{host_triple()}]", f"runner = {json.dumps(os.path.relpath(runner, crate))}"]
    (crate / ".cargo").mkdir(exist_ok=True)
    (crate / ".cargo/config.toml").write_text("\n".join(lines) + "\n")


def host_triple():
    return re.search(r"^host: (\S+)", subprocess.run(["rustc", "-vV"], capture_output=True, text=True,
                                                      check=True).stdout, re.MULTILINE)[1]


def standalone_tree(project, project_dir, out, crate, link_args, name):
    source = out / name
    if source.is_symlink() or not source.exists():
        source.unlink(missing_ok=True)
        source.symlink_to(project_dir.resolve())
    channel = re.search(r'^channel = "([^"]+)"', (ROOT / "rust-toolchain.toml").read_text(), re.MULTILINE)[1]
    (out / "rust-toolchain.toml").write_text(f'[toolchain]\nchannel = "{channel}"\nprofile = "minimal"\n')
    runner = out / "run.sh"
    shutil.copy2(Path(__file__).parent / "standalone" / f"{project}.sh", runner)
    real = str(project_dir.resolve())
    link_args = [os.path.relpath(source / os.path.relpath(arg, real), crate) if arg.startswith(real + os.sep) else arg
                 for arg in link_args]
    return link_args, runner


def exports_dynamic(ldflags):
    return any(flag in ("-rdynamic", "-Wl,-E", "-Wl,--export-dynamic", "-Wl,-export-dynamic") for flag in ldflags)


def build_tree_test(project_dir, recipe, binary, out, args):
    build = project_dir / recipe.make_dir
    copy = build / recipe.test_binary
    shutil.copy2(binary, copy)

    def command(executable):
        return [part.replace("{binary}", executable) for part in recipe.test] + args.test_args

    code, seconds = run(command(f"./{recipe.test_binary}"), out / "test.log", cwd=build,
                        timeout=args.test_timeout, stdin=subprocess.DEVNULL)
    details = {"seconds": seconds, "log": "test.log", "exit": code}
    if args.native_test:
        native_code, native_seconds = run(command(f"./{recipe.target}"), out / "test-native.log", cwd=build,
                                          timeout=args.test_timeout, stdin=subprocess.DEVNULL)
        details |= {"native_seconds": native_seconds, "native_exit": native_code, "native_log": "test-native.log",
                    "test_over_native": round(seconds / native_seconds, 2) if native_seconds else None}
    return code, details


def test_sandbox(project_dir, recipe, binary, out, jobs, name="test-tree"):
    for index, command in enumerate(recipe.test_build):
        code, _ = run([*command, f"-j{jobs}"], out / f"test-build-{index}.log", cwd=project_dir)
        if code:
            raise RuntimeError(f"{shlex.join(command)} failed; see test-build-{index}.log")
    sandbox = out / name
    if sandbox.exists():
        shutil.rmtree(sandbox)
    sandbox.mkdir()
    for name in recipe.test_copy:
        source = project_dir / name
        if source.is_dir():
            shutil.copytree(source, sandbox / name, symlinks=True,
                            ignore=shutil.ignore_patterns("tmp", *([] if recipe.test_keep_objects else ["*.o", "*.xo"])))
        elif source.exists():
            shutil.copy2(source, sandbox / name)
    for name, replacements in recipe.test_patches.items():
        path = sandbox / name
        text = path.read_text()
        for old, new in replacements:
            if old not in text:
                raise RuntimeError(f"test patch for {name} no longer applies: {old!r}")
            text = text.replace(old, new)
        path.write_text(text)
    for link, kind in recipe.links.items():
        path = sandbox / link
        path.parent.mkdir(parents=True, exist_ok=True)
        path.unlink(missing_ok=True)
        native = project_dir / recipe.make_dir / recipe.target if kind == "target" else project_dir / link
        path.symlink_to(binary if kind == "target" and binary else native.resolve())
    return sandbox


NGINX_TEST = """set -e
binary="$PWD/build-clang/objs/nginx"
tests="${SLATE_CORPUS:-$HOME/c-corpus}/nginx-tests"
[ -d "$tests" ] || git clone -q --depth 1 https://github.com/nginx/nginx-tests.git "$tests"
cd "$tests"
TEST_NGINX_BINARY="$binary" exec prove -j"$(nproc)" "$@" .
"""


LMDB_TEST = """set -e
dump() { ./mdb_dump "$1" | grep -v '^mapaddr='; }
rm -rf testdb loaded copied && mkdir testdb loaded copied
./mtest
./mdb_stat -efr testdb
dump testdb > dump.txt
./mdb_load -f dump.txt loaded
dump loaded | cmp - dump.txt
./mdb_copy -c testdb copied
dump copied | cmp - dump.txt
./mdb_drop copied
for test in mtest2 mtest3 mtest4 mtest5; do
    rm -rf testdb && mkdir testdb
    ./$test
    ./mdb_stat -a testdb
done
"""

JQ_TEST = """fail=0
for test in mantest jqtest shtest utf8test base64test uritest optionaltest onigtest manonigtest; do
    if tests/$test; then echo "PASS: $test"; else echo "FAIL: $test"; fail=1; fi
done
exit $fail
"""

QUICKJS_TEST = """fail=0
for test in test_closure test_language test_loop test_bigint test_cyclic_import test_worker test_std test_rw_handler; do
    if ./qjs tests/$test.js; then echo "PASS: $test"; else echo "FAIL: $test"; fail=1; fi
done
if ./qjs --std tests/test_builtin.js; then echo "PASS: test_builtin"; else echo "FAIL: test_builtin"; fail=1; fi
exit $fail
"""

TINYCC_TEST = """make -C build-clang/tests -k CC=gcc -o tcc -o libtcc1.a 2>&1 | tee tests.log
! grep -q "^make.*Error" tests.log
"""

RECIPES = {
    "quickjs": Recipe(
        target="qjs",
        make_dir=".",
        objects=["QJS_OBJS"],
        archives=[],
        libs="LIBS",
        ldflags=["-Wl,-E", "-lm", "-lpthread", "-ldl"],
        links={"qjs": "target"},
        test=["sh", "-c", QUICKJS_TEST],
        test_copy=["tests"],
    ),
    "tinycc": Recipe(
        target="tcc",
        make_dir="build-clang",
        objects=["TCC_FILES"],
        archives=[],
        libs="LIBS",
        ldflags=["-lm", "-ldl", "-lpthread"],
        links={"build-clang/tcc": "target"},
        test=["sh", "-c", TINYCC_TEST],
        test_copy=["build-clang"],
        test_keep_objects=True,
    ),
    "jq": Recipe(
        target="jq",
        make_dir="build-clang",
        objects=["jq_OBJECTS", "libjq_la_OBJECTS"],
        archives=["vendor/oniguruma/src/.libs/libonig.a"],
        libs="LIBS",
        ldflags=["-lm"],
        links={"jq": "target"},
        test=["sh", "-c", JQ_TEST],
        test_copy=["tests"],
    ),
    "redis": Recipe(
        target="redis-server",
        make_dir="src",
        objects=["REDIS_SERVER_OBJ", "REDIS_VEC_SETS_OBJ"],
        archives=[
            "../deps/hiredis/libhiredis.a",
            "../deps/lua/src/liblua.a",
            "../deps/hdr_histogram/libhdrhistogram.a",
            "../deps/fpconv/libfpconv.a",
            "../deps/xxhash/libxxhash.a",
            "../deps/tre/libtre.a",
        ],
        libs="FINAL_LIBS",
        ldflags=["-rdynamic"],
        host_includes=["/usr/include"],
        links={
            "src/redis-server": "target",
            "src/redis-check-rdb": "target",
            "src/redis-check-aof": "target",
            "src/redis-cli": "native",
            "src/redis-benchmark": "native",
        },
        test=["./runtest", "--clients", "8"],
        test_copy=["runtest", "tests", "redis.conf", "sentinel.conf", "utils"],
        test_build=[["make", "-C", "tests/modules"]],
        benchmark=redis_benchmark,
    ),
    "nginx": Recipe(
        target="objs/nginx",
        make_dir="build-clang",
        objects=[],
        archives=[],
        libs="LIBS",
        ldflags=["-L/usr/lib", "-lcrypt", "-lpcre2-8", "-lz", "-Wl,-E"],
        host_includes=["/usr/include"],
        links={"build-clang/objs/nginx": "target"},
        test=["bash", "-c", NGINX_TEST, "nginx-tests"],
        every_unit=True,
    ),
    "cpython": Recipe(
        target="python",
        make_dir="build-clang",
        objects=["Programs/python.o", "LIBRARY_OBJS"],
        archives=[],
        libs="LIBS",
        ldflags=["-Wl,-E", "-lm"],
        host_includes=["/usr/include"],
        native_objects=["Python/asm_trampoline.o"],
        links={"build-clang/python": "target"},
        test=["{binary}", "-m", "test", "-j0", "--timeout=1200", "-x", "test_gdb",
              "--ignore", "*TestPerfProfilerWithDwarf*"],
        test_binary="python-slate",
        standalone="cpython",
    ),
    "lua": Recipe(
        target="lua",
        make_dir=".",
        objects=["LUA_O", "CORE_O", "AUX_O", "LIB_O"],
        archives=[],
        libs="LIBS",
        ldflags=["-Wl,-E", "-ldl"],
        links={"lua": "target"},
        test=["../lua", "all.lua"],
        test_copy=["testes"],
        test_build=[["make", "-C", "testes/libs"]],
        test_dir="testes",
        test_patches={"testes/files.lua": [("    {\"sh -c 'kill -s HUP $$'\", \"exit\"},\n", "")]},
        benchmark=lua_benchmark,
    ),
    "cJSON": CMakeLibrary(library="libcjson.so", translate_tests=True),
    "oniguruma": CMakeLibrary(library="libonig.so", tools=[f"test/{name}" for name in ONIGURUMA_TESTS],
                              ctest=False, translate_tests=True, suite=oniguruma_suite),
    "lz4": CMakeLibrary(library="liblz4.so", tools=["lz4"], translate_tests=True, suite=lz4_suite),
    "zlib": CMakeLibrary(
        library="libz.a",
        variants=["libz.so"],
        tools=["test/minigzip"],
        differential=[Differential("test/minigzip", [*level, "-c", "{input}"])
                      for level in ([], ["-1"], ["-9"], ["-h"], ["-r"], ["-f"])],
        inputs=["*.c", "*.h", "ChangeLog", "FAQ", "doc/*", "zlib.3.pdf"],
        benchmark=zlib_benchmark,
    ),
    "libyaml": CMakeLibrary(
        library="libyaml.a",
        tools=["run-scanner", "run-parser", "run-loader", "run-emitter", "run-dumper", "run-parser-test-suite",
               "example-reformatter", "example-reformatter-alt", "example-deconstructor",
               "example-deconstructor-alt"],
        differential=[
            *(Differential(tool, ["{input}"]) for tool in
              ["run-scanner", "run-parser", "run-loader", "run-emitter", "run-dumper", "run-parser-test-suite"]),
            *(Differential(tool, stdin=True) for tool in
              ["example-reformatter", "example-reformatter-alt", "example-deconstructor",
               "example-deconstructor-alt"]),
        ],
        inputs=["examples/*.yaml", "regression-inputs/*"],
    ),
    "utf8proc": CMakeLibrary(library="libutf8proc.a"),
    "libexpat": CMakeLibrary(
        library="libexpat.so",
        tools=["xmlwf/xmlwf"],
        differential=[Differential("xmlwf/xmlwf", [*mode, "-d", "{output}", "{input}"])
                      for mode in ([], ["-n"], ["-m"], ["-N", "-p"])],
        inputs=["testdata/largefiles/*.xml", "expat/doc/xmlwf.xml"],
        translate_tests=True,
    ),
    "c-ares": CMakeLibrary(library="lib/libcares.so", test_env={"GTEST_PRINT_TIME": "0"}),
    "libevent": CMakeLibrary(
        library="lib/libevent_core.a",
        components=["lib/libevent_extra.a", "lib/libevent_pthreads.a"],
        variants=["lib/libevent.a"],
        compare_stdout=False,
    ),
    "yyjson": CMakeLibrary(library="libyyjson.a"),
    "zstd": CMakeLibrary(
        library="lib/libzstd.so",
        variants=["lib/libzstd.a"],
        tools=["programs/zstd"],
        differential=[Differential("programs/zstd", [*level, "-c", "{input}"])
                      for level in (["-T2", "-5"], ["-3", "--rsyncable"], ["--ultra", "-22"])],
        inputs=["lib/*/*.c", "lib/*.h", "doc/*.md", "programs/*.c"],
        translate_tests=True,
        suite=zstd_suite,
    ),
    "xxHash": CMakeLibrary(
        library="libxxhash.so",
        tools=["xxhsum"],
        differential=[Differential("xxhsum", [*algo, "{input}"]) for algo in (["-H0"], ["-H1"], ["-H2"], ["-H3"])],
        inputs=["*.c", "*.h", "cli/*.c", "doc/*.md"],
        translate_tests=True,
        suite=xxhsum_suite,
    ),
    "mimalloc": CMakeLibrary(library="libmimalloc.so", variants=["libmimalloc.a"], translate_tests=True),
    "libpng": CMakeLibrary(library="libpng18.so", variants=["libpng18.a"],
                           tools=["pngtest", "pngvalid", "pngstest", "pngunknown", "pngimage", "pnggetset"],
                           translate_tests=True, compare_stdout=False),
    "libuv": CMakeLibrary(library="libuv.a", variants=["libuv.so"], tools=["uv_run_tests_a"], ctest=False,
                         translate_tests=True, compare_stdout=False,
                         suite=libuv_suite),
    "curl": CMakeLibrary(library="lib/libcurl.so", tools=["src/curl"], translate_tests=True, suite=curl_suite,
                         benchmark=curl_benchmark),
    "pcre2": CMakeLibrary(
        library="libpcre2-8.a",
        components=["libpcre2-posix.a"],
        tools=["pcre2test", "pcre2grep"],
        host_includes=["/usr/include"],
    ),
    "giflib": MakeLibrary(
        make_dir=".",
        archives=["libgif.a", "libutil.a"],
        tools=["UTILS"],
        test=["make", "test"],
        test_copy=["tests", "pic"],
        test_dir="tests",
    ),
    "lmdb": MakeLibrary(
        make_dir="libraries/liblmdb",
        archives=["liblmdb.a"],
        tools=["PROGS"],
        test=["bash", "-c", LMDB_TEST],
    ),
    "numpy": TranslationOnly(
        extension="numpy/_core/_multiarray_umath.cpython-314-x86_64-linux-gnu.so",
        python=".venv/bin/python",
        test=["numpy/_core/tests/test_multiarray.py"],
    ),
    "openblas": TranslationOnly(archive="libopenblas.a", smoke="openblas",
                                object_prefixes=["cblas_dgemm.o", "cblas_xerbla.o"]),
    "linux": TranslationOnly(required_args=["-D__KERNEL__"], shard_units=120, relink_vmlinux=True),
    "linux-arm64": TranslationOnly(required_args=["-D__KERNEL__"], shard_units=120, relink_vmlinux=True,
                                   source="linux", build="build-arm64", slate_build="build-slate-arm64", arch="arm64",
                                   shard_modules=False,
                                   config_changes=["-e", "EXPERT", "-d", "RANDOMIZE_KSTACK_OFFSET", "-d", "IKCONFIG"]),
    "linux-kunit": TranslationOnly(required_args=["-D__KERNEL__"], shard_units=120, relink_vmlinux=True,
                                   source="linux", build="build-kunit", slate_build="build-slate-kunit",
                                   kunitconfig="tools/corpus/linux-kunit.config"),
    "linux-kunit-arm64": TranslationOnly(required_args=["-D__KERNEL__"], shard_units=120, relink_vmlinux=True,
                                         source="linux", build="build-kunit-arm64",
                                         slate_build="build-slate-kunit-arm64",
                                         kunitconfig="tools/corpus/linux-kunit.config", arch="arm64"),
    "linux-memblock": KernelHarness(make_dir="tools/testing/memblock", runs={"main": [["-v"], ["-v", "-m"]]}),
    "linux-vma": KernelHarness(make_dir="tools/testing/vma", runs={"vma": [[]]}),
    "linux-radix-tree": KernelHarness(
        make_dir="tools/testing/radix-tree",
        runs={"main": [["-s", "1"]], "idr-test": [[]], "multiorder": [[]], "xarray": [[]], "maple": [[]]},
    ),
}


def kernel_modules(units, project_dir):
    by_file = {os.path.realpath(unit["file"]): unit for unit in units}
    modules = []
    for unit in units:
        if not unit["file"].endswith(".mod.c"):
            continue
        build = Path(unit["directory"])
        listing = Path(unit["file"][:-len(".c")])
        objects = listing.read_text().split() if listing.exists() else []
        members = [unit]
        for name in objects:
            source = Path(name).with_suffix(".c")
            for root in (project_dir, build):
                member = by_file.get(os.path.realpath(root / source))
                if member is not None and member is not unit:
                    members.append(member)
                    break
        modules.append((("mod", *Path(os.path.relpath(listing, build)).with_suffix("").parts), members))
    return modules


def shard_units(units, project_dir, limit, with_modules=True):
    standalone = [unit for unit in units if unit["standalone"]]
    linked = [unit for unit in units if not unit["standalone"]]
    modules = kernel_modules(linked, project_dir)
    in_module = {id(unit) for _, members in modules for unit in members}
    linked = [unit for unit in linked if id(unit) not in in_module]
    if not with_modules:
        modules = []
    archives = {}

    def in_vmlinux(unit):
        build = unit["directory"]
        if build not in archives:
            archive = Path(build) / "vmlinux.a"
            members = subprocess.run(["ar", "t", archive.name], cwd=build, check=True, capture_output=True,
                                     text=True).stdout.split() if archive.exists() else None
            archives[build] = None if members is None else {member: index for index, member in enumerate(members)}
        members = archives[build]
        return members is None or member_name(unit) in members

    def member_name(unit):
        source = os.path.relpath(unit["file"], unit["directory"])
        if source.startswith(".."):
            source = os.path.relpath(unit["file"], project_dir)
        return kernel_link.archived_member(str(Path(source).with_suffix(".o")), archives.get(unit["directory"]) or {})

    def link_position(unit):
        members = archives.get(unit["directory"])
        return members.get(member_name(unit), len(members)) if members else 0

    unlinked = [unit for unit in linked if not in_vmlinux(unit)]
    linked = [unit for unit in linked if in_vmlinux(unit)]
    paths = {unit["file"]: Path(os.path.relpath(unit["file"], project_dir)).parts for unit in [*linked, *unlinked]}

    def split(prefix, members):
        if len(members) <= limit:
            return [(prefix, members)]
        groups = collections.defaultdict(list)
        for unit in members:
            parts = paths[unit["file"]]
            groups[parts[len(prefix)] if len(parts) > len(prefix) + 1 else ""].append(unit)
        if list(groups) == [""]:
            return [((*prefix, str(index)), members[start:start + limit])
                    for index, start in enumerate(range(0, len(members), limit))]
        packed = []
        pending = []
        for key in sorted(groups):
            for name, shard in split((*prefix, key) if key else prefix, groups[key]):
                if len(shard) < limit // 4 and sum(map(len, (s for _, s in pending))) + len(shard) <= limit:
                    pending.append((name, shard))
                else:
                    packed.append((name, shard))
        if pending:
            packed.append(((*prefix, "_packed") if len(pending) > 1 else pending[0][0],
                           [unit for _, shard in pending for unit in shard]))
        return packed

    families = {
        "mode": lambda a: a in ("-m16", "-m32", "-m64", "-mx32"),
        "march": lambda a: a.startswith("-march="),
        "cmodel": lambda a: a.startswith("-mcmodel="),
        "pic": lambda a: re.fullmatch(r"-f(no-)?(pic|PIC|pie|PIE)", a),
        "redzone": lambda a: a in ("-mred-zone", "-mno-red-zone"),
        "cf": lambda a: a.startswith("-fcf-protection"),
        "retpoline": lambda a: a in ("-mretpoline", "-mno-retpoline"),
        "thunk": lambda a: a in ("-mretpoline-external-thunk", "-mno-retpoline-external-thunk"),
        "csprefix": lambda a: a in ("-mindirect-branch-cs-prefix", "-mno-indirect-branch-cs-prefix"),
        "sse": lambda a: a in ("-msse", "-mno-sse", "-msse2", "-mno-sse2", "-msoft-float", "-mgeneral-regs-only"),
        "x87": lambda a: a in ("-m80387", "-mno-80387"),
        "return": lambda a: a.startswith("-mfunction-return="),
        "align": lambda a: a in ("-mstrict-align", "-mno-strict-align", "-mno-unaligned-access", "-munaligned-access"),
    }

    def codegen_key(unit):
        arguments = unit["arguments"] if "arguments" in unit else shlex.split(unit["command"])
        hosted = next((a for a in reversed(arguments) if a in ("-ffreestanding", "-fhosted")), "") != "-ffreestanding"
        core = "-nostdinc" in arguments or not hosted
        return (*(next((a for a in reversed(arguments) if matches(a)), "") for matches in families.values()), core)

    def arch_mode(key):
        mode = key[0]
        return mode.lstrip("-") if mode and mode != "-m64" else ""

    shards = []
    images = collections.defaultdict(list)
    for unit in unlinked:
        images[paths[unit["file"]][:-1]].append(unit)
    groups = [*split((), linked), *[(("unlinked", *image), images[image]) for image in sorted(images)], *modules]
    for name, members in groups:
        keys = collections.Counter(codegen_key(unit) for unit in members)
        variants = collections.defaultdict(list)
        for key, _ in keys.most_common():
            variants[arch_mode(key)].append(key)
        for mode in sorted(variants):
            for index, key in enumerate(variants[mode]):
                suffix = [part for part in (mode, f"cg{index}" if index else "") if part]
                shards.append(((*name, *suffix), [unit for unit in members if codegen_key(unit) == key]))
    shards += [(Path(os.path.relpath(unit["file"], project_dir)).with_suffix("").parts, [unit]) for unit in standalone]
    shards = [("_".join(name).replace("-", "_").replace(".", "_") or "root", sorted(shard, key=link_position))
              for name, shard in shards]
    names = [name for name, _ in shards]
    if len(set(names)) != len(names):
        raise SystemExit(f"duplicate shard names: {[n for n, c in collections.Counter(names).items() if c > 1]}")
    return dict(shards)


def rustc_error_cluster(line):
    message = line.split(": error", 1)[1] if ": error" in line else line
    message = re.sub(r"`[^`]*`|'[^']*'", lambda m: m[0][0] + "_" + m[0][0], message)
    return re.sub(r"\balloc\d+|0x[0-9a-f]+(\[noalloc\])?|-?\b\d+\b", "N", message).strip()


def sharded_stages(units, project_dir, out, recipe, args, finish):
    shards = shard_units(units, project_dir, recipe.shard_units, recipe.shard_modules)
    root = out / "shards"
    root.mkdir(exist_ok=True)
    for stale in set(path.name for path in root.iterdir()) - set(shards):
        shutil.rmtree(root / stale)
    paths = {name: [os.path.relpath(unit["file"], project_dir) for unit in shard] for name, shard in shards.items()}
    (out / "shards.json").write_text(json.dumps(paths, indent=1) + "\n")
    log(f"{len(shards)} shards, largest {max(map(len, shards.values()))} units")
    unknown = sorted(set(args.shards or ()) - set(shards))
    if unknown:
        raise SystemExit(f"unknown shards: {', '.join(unknown)}")
    failed = {}
    total = 0
    selected = [(name, shard) for name, shard in shards.items()
                if STAGES.index(args.start) <= STAGES.index("translate") and (not args.shards or name in args.shards)]
    for index, (name, shard) in enumerate(selected):
        directory = root / name
        directory.mkdir(exist_ok=True)
        staging = directory / "next"
        if staging.exists():
            shutil.rmtree(staging)
        commands = directory / "compile_commands.json"
        commands.write_text(json.dumps([{key: value for key, value in unit.items()
                                         if key not in ("native", "standalone")} for unit in shard], indent=1) + "\n")
        log(f"[{index + 1}/{len(selected)}] {name} ({len(shard)} units)")
        crate_type = ["--crate-type", recipe.crate_type]
        while True:
            code, seconds = run([SLATE, "translate-project", *crate_type, "--compile-commands", commands,
                                 project_dir, staging / "crate"], directory / "translate.log")
            total += seconds
            if not (code and crate_type and "defines main" in (directory / "translate.log").read_text(errors="replace")):
                break
            crate_type = []
        if not code:
            shard_workspace.sync_tree(staging / "crate", directory / "crate")
        shutil.rmtree(staging, ignore_errors=True)
        if code:
            lines = (directory / "translate.log").read_text(errors="replace").splitlines()
            failed[name] = next((line for line in lines if "error" in line), lines[-1] if lines else str(code))
    report = [f"# translate: {len(selected) - len(failed)}/{len(selected)} shards", ""]
    report += [f"- `{name}`: {error}" for name, error in failed.items()]
    (out / "translate.md").write_text("\n".join(report) + "\n")
    if not finish("translate", "failed" if failed else "ok", shards=len(shards), failed=sorted(failed),
                  translate_seconds=round(total, 1), report="translate.md"):
        return 1 if failed else 0

    def error_line(line):
        return re.search(r"(: |^)error(\[E\d+\])?:", line) and not line.startswith("error: could not compile")

    broken = []
    built = list(shards)
    if STAGES.index(args.start) <= STAGES.index("build"):
        translated = {name: shard for name, shard in shards.items() if (root / name / "crate").exists()}
        layout = shard_workspace.prepare(out, root, translated)
        built_shards = shard_workspace.build(out, layout, args.profile, max(1, args.jobs // 4), run, error_line,
                                             set(args.shards) if args.shards else None)
        for name in set(translated) - set(built_shards):
            log_path = root / name / "build.log"
            errors = [line for line in log_path.read_text(errors="replace").splitlines()
                      if error_line(line)] if log_path.exists() else []
            if not log_path.exists():
                errors = ["error: shard was never built; rebuild it without --shards"]
            built_shards[name] = (1 if errors else 0, errors)
        results = [(name, *built_shards.get(name, (1, ["error: shard was not translated"]))) for name in shards]
        clusters = collections.defaultdict(lambda: [0, set(), ""])
        for name, _, errors in results:
            for line in errors:
                cluster = clusters[rustc_error_cluster(line)]
                cluster[0] += 1
                cluster[1].add(name)
                cluster[2] = cluster[2] or line
        broken = sorted(name for name, code, _ in results if code)
        report = [f"# build: {len(shards) - len(broken)}/{len(shards)} shards", "",
                  "| errors | shards | cluster | example |", "| --- | --- | --- | --- |"]
        report += [f"| {count} | {len(names)} | {cluster} | `{example}` |"
                   for cluster, (count, names, example) in sorted(clusters.items(), key=lambda item: -item[1][0])]
        (out / "build.md").write_text("\n".join(report) + "\n")
        finish("build", "failed" if broken else "ok", errors=sum(count for count, _, _ in clusters.values()),
               failed=broken, report="build.md")
        built = [name for name, code, _ in results if not code]
    if not recipe.relink_vmlinux or STAGES.index(args.until) < STAGES.index("link"):
        return 1 if broken else 0
    native_build = project_dir / (recipe.build or f"build-{args.mode}")
    slate_build = project_dir / recipe.slate_build
    if STAGES.index(args.start) <= STAGES.index("link"):
        code, details = kernel_link.link_stage(paths, out, native_build, slate_build, COMPILERS[args.mode], built,
                                               args.profile, args.jobs, recipe.arch)
        if not finish("link", "failed" if code else "ok", **details):
            return 1 if broken or code else 0
    if recipe.kunitconfig:
        code, details = kernel_kunit.kunit_stage(out, native_build, slate_build, COMPILERS[args.mode], args.jobs,
                                                 arch=recipe.arch)
        finish("kunit", "failed" if code else "ok", **details)
        return 1 if broken or code else 0
    if STAGES.index(args.start) <= STAGES.index("boot"):
        code, details = kernel_boot.boot_stage(out, native_build, slate_build, COMPILERS[args.mode], args.jobs,
                                               arch=recipe.arch)
        if not finish("boot", "failed" if code else "ok", **details):
            return 1 if broken or code else 0
    code, details = kernel_selftest.selftest_stage(out, project_dir, args.mode, COMPILERS[args.mode], args.jobs)
    finish("kselftest", "failed" if code else "ok", **details)
    return 1 if broken or code else 0


HARNESS_ADDRESS = re.compile(r"0x[0-9a-f]+")
HARNESS_PASSED = re.compile(r"^(.*): (\d+) of (\d+) tests passed$", re.MULTILINE)


def harness_output(text):
    text = HARNESS_ADDRESS.sub("0x?", text)
    return HARNESS_PASSED.sub(lambda match: f"{match[1]}: N of N tests passed" if match[2] == match[3]
                              else match[0], text)


def harness_units(database, flavor):
    units = {}
    for entry in json.loads(database.read_text()):
        argv = entry.get("arguments") or shlex.split(entry["command"])
        spelled = next((word for word in argv[1:] if not word.startswith("-") and word.endswith(".c")), None)
        if not entry.get("output") or not spelled:
            continue
        units[os.path.normpath(pp_diff.absolute(entry["directory"], entry["output"]))] = {
            "directory": entry["directory"],
            "file": os.path.normpath(pp_diff.absolute(entry["directory"], spelled)),
            "arguments": [COMPILERS[flavor], *pp_diff.kept_args(argv, entry["directory"]), "-c", spelled],
            "native": [word for word in native_arguments(argv, entry) if word != spelled],
        }
    return units


def harness_program(make_dir, compiler, binary, units):
    command = make_link_command(make_dir, compiler, binary)
    objects, link_args, index = [], [], 1
    while index < len(command):
        word = command[index]
        if word == "-o":
            index += 2
            continue
        if word.endswith(".o"):
            objects.append(os.path.normpath(make_dir / word))
        else:
            link_args.append(word)
        index += 1
    missing = [obj for obj in objects if obj not in units]
    if missing:
        raise SystemExit(f"{binary}: no compile command for {', '.join(missing)}")
    return objects, link_args


def harness_case(command, cwd, timeout):
    start = time.perf_counter()
    try:
        result = subprocess.run(command, cwd=cwd, capture_output=True, text=True, errors="replace",
                                timeout=timeout, stdin=subprocess.DEVNULL)
        code, stdout, stderr = result.returncode, result.stdout, result.stderr
    except subprocess.TimeoutExpired as error:
        code = "timeout"
        stdout = (error.stdout or b"").decode(errors="replace")
        stderr = (error.stderr or b"").decode(errors="replace")
    return code, stdout, stderr, round(time.perf_counter() - start, 1)


def harness_tests(make_dir, recipe, binaries, out, args):
    cases = out / "test"
    if cases.exists():
        shutil.rmtree(cases)
    cases.mkdir()
    rows, failures, seconds = [], [], {"native": 0.0, "translated": 0.0}
    for binary, translated in binaries.items():
        for index, arguments in enumerate(recipe.runs[binary]):
            results = {}
            for label, executable in (("native", f"./{binary}"), ("translated", str(translated))):
                code, stdout, stderr, elapsed = harness_case([executable, *arguments, *args.test_args], make_dir,
                                                             recipe.timeout)
                for stream, text in (("stdout", stdout), ("stderr", stderr)):
                    (cases / f"{binary}-{index}.{label}.{stream}").write_text(text)
                results[label] = (code, harness_output(stdout), harness_output(stderr))
                seconds[label] += elapsed
            native, translated_result = results["native"], results["translated"]
            same = [name for name, left, right in zip(("exit", "stdout", "stderr"), native, translated_result)
                    if left == right]
            ok = native[0] == 0 and len(same) == 3
            name = shlex.join([binary, *arguments])
            if not ok:
                failures.append(name)
            rows.append(f"| `{name}` | {native[0]} | {translated_result[0]} | "
                        f"{'same' if 'stdout' in same else 'differs'} | "
                        f"{'same' if 'stderr' in same else 'differs'} | {'ok' if ok else 'FAIL'} |")
    (out / "test.md").write_text("\n".join([
        "# Kernel harness runs",
        "",
        "Outputs are in `test/<binary>-<run>.<native|translated>.<stdout|stderr>`; compared after replacing "
        "addresses and `N of N tests passed` counts.",
        "",
        "| run | native exit | translated exit | stdout | stderr | result |",
        "| --- | ---: | ---: | --- | --- | --- |",
        *rows,
    ]) + "\n")
    return failures, {"runs": len(rows), "failures": failures, "report": "test.md",
                      "native_seconds": round(seconds["native"], 1), "seconds": round(seconds["translated"], 1),
                      "test_over_native": round(seconds["translated"] / seconds["native"], 2)
                      if seconds["native"] else None}


def kernel_harness_stages(project_dir, recipe, out, args, finish):
    make_dir = project_dir / recipe.make_dir
    compiler = COMPILERS[args.mode]
    database = out / "native-compile-commands.json"
    run(["make", "clean"], out / "native-clean.log", cwd=make_dir)
    code, seconds = run(["bear", "--output", database, "--", "make", f"CC={compiler}", f"-j{args.jobs}",
                         *recipe.runs], out / "native.log", cwd=make_dir)
    missing = [binary for binary in recipe.runs if not (make_dir / binary).exists()]
    if code or missing:
        finish("native", "failed", log="native.log", missing=missing)
        return 1
    units = harness_units(database, args.mode)
    programs = {binary: harness_program(make_dir, compiler, binary, units) for binary in recipe.runs}
    used = [units[obj] for obj in dict.fromkeys(obj for objects, _ in programs.values() for obj in objects)]
    if not finish("native", "ok", units=len(used), binaries=len(programs), seconds=seconds):
        return 0

    blocked = barrier_report(used, project_dir, out, args.jobs)
    if not finish("barriers", "ok", blocked=blocked, report="barriers.md"):
        return 0

    crates, commands_dir = out / "crates", out / "commands"
    commands_dir.mkdir(exist_ok=True)
    translate_seconds, failed = 0.0, []
    for binary, (objects, _) in programs.items():
        commands = commands_dir / f"{binary}.json"
        commands.write_text(json.dumps([{key: value for key, value in units[obj].items() if key != "native"}
                                        for obj in objects], indent=1) + "\n")
        crate = crates / binary
        if crate.exists():
            shutil.rmtree(crate)
        code, elapsed = run([SLATE, "translate-project", "--compile-commands", commands, project_dir, crate],
                            out / f"translate-{binary}.log")
        translate_seconds += elapsed
        if code:
            failed.append(binary)
    native_seconds, native_failures = native_compile_seconds(used, out, args.jobs)
    if not finish("translate", "failed" if failed else "ok", failed=failed, log="translate-<binary>.log",
                  translate_seconds=round(translate_seconds, 1), native_compile_seconds=native_seconds,
                  translate_over_compile=round(translate_seconds / native_seconds, 2) if native_seconds else None,
                  native_compile_failures=[path for path, _ in native_failures]):
        return 1 if failed else 0

    env = {name: value for name, value in os.environ.items() if name not in ("RUSTFLAGS", "CARGO_TARGET_DIR")}
    profile_dir = "debug" if args.profile == "dev" else args.profile
    artifacts = out / "cargo-target" / host_triple() / profile_dir
    binaries = {}
    for binary, (_, link_args) in programs.items():
        crate = crates / binary
        write_cargo_config(crate, out, link_args)
        code, _ = run(["cargo", "build", "--profile", args.profile, "--message-format=short"],
                      out / f"build-{binary}.log", cwd=crate, env=env)
        if code:
            failed.append(binary)
            continue
        package = re.search(r'^name = "([^"]+)"', (crate / "Cargo.toml").read_text(), re.MULTILINE)[1]
        binaries[binary] = artifacts / package
    if not finish("build", "failed" if failed else "ok", failed=failed, log="build-<binary>.log"):
        return 1 if failed else 0

    failures, details = harness_tests(make_dir, recipe, binaries, out, args)
    finish("test", "failed" if failures else "ok", **details)
    return 1 if failures else 0


def kernel_setup(project_dir, recipe, mode, jobs):
    build = project_dir / recipe.build
    if recipe.arch == "x86_64":
        options, image = [f"CC={COMPILERS[mode]}", f"HOSTCC={COMPILERS[mode]}"], "bzImage"
    else:
        options, image = ["LLVM=1"], "Image"
    make = ["make", "-C", str(project_dir), f"O={build.name}", f"ARCH={recipe.arch}", *options, f"-j{jobs}"]
    if recipe.kunitconfig:
        config = (f"{shlex.quote(sys.executable)} {project_dir}/tools/testing/kunit/kunit.py config "
                  f"--arch={recipe.arch} --build_dir={build.name} "
                  + "".join(f"--make_options {option} " for option in options) +
                  f"--kunitconfig tools/testing/kunit/configs/default.config --kunitconfig {ROOT / recipe.kunitconfig}")
    else:
        config = shlex.join([*make, "defconfig"])
    if recipe.config_changes:
        config += (f" && scripts/config --file {shlex.quote(str(build / '.config'))} {shlex.join(recipe.config_changes)}"
                   f" && {shlex.join([*make, 'olddefconfig'])}")
    script = (f"rm -rf {shlex.quote(str(build))} && {config} && "
              f"bear --output {build}/compile_commands.json -- {shlex.join(make)} && {shlex.join([*make, image])}")
    return ["sh", "-c", f"cd {shlex.quote(str(project_dir))} && {script}"]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("project", choices=sorted(RECIPES))
    parser.add_argument("--mode", choices=sorted(COMPILERS), default="clang")
    parser.add_argument("--corpus", type=Path, default=Path(os.environ.get("SLATE_CORPUS", Path.home() / "c-corpus")))
    parser.add_argument("--out", type=Path)
    parser.add_argument("--setup", action="store_true", help="rebuild build-<mode> with c_corpus_setup.py first")
    parser.add_argument("--until", choices=STAGES, default=STAGES[-1])
    parser.add_argument("--from", dest="start", choices=("native", "translate", "build", "link", "boot", "kselftest", "kunit"),
                        default="native", help="sharded projects: skip the barrier pass and every stage before "
                                               "this one (link reuses the built shards, boot and kselftest the linked vmlinux)")
    parser.add_argument("--shards", type=lambda value: set(value.split(",")),
                        help="sharded projects: re-translate and rebuild only these shards (and their workspaces); "
                             "the others keep their last build, and link uses all")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 8)
    parser.add_argument("--profile", default="release")
    parser.add_argument("--test-timeout", type=int, default=7200)
    parser.add_argument("--bench-runs", type=int, default=3, help="alternating native/translated samples; 0 skips")
    parser.add_argument("--bench-requests", type=int, default=200000)
    parser.add_argument("--bench-tests", default="set,get,incr,lpush,rpush,lpop,rpop,sadd,hset,spop,zadd,zpopmin,lrange_100,mset")
    parser.add_argument("--no-native-test", dest="native_test", action="store_false",
                        help="skip timing the test command against the native binary")
    parser.add_argument("test_args", nargs="*", help="extra arguments for the project's test command")
    args = parser.parse_args()

    recipe = RECIPES[args.project]
    project_dir = args.corpus / (getattr(recipe, "source", "") or args.project)
    out = (args.out or CANONICAL_OUT.get((args.project, args.mode))
           or ROOT / "target/corpus" / args.project / args.mode).resolve()
    out.mkdir(parents=True, exist_ok=True)
    summary = {"project": args.project, "mode": args.mode, "stages": {}}

    def finish(stage, status, **details):
        summary["stages"][stage] = {"status": status, **details}
        (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
        log(f"== {stage}: {status} {json.dumps(details) if details else ''}")
        return status == "ok" and STAGES.index(stage) < STAGES.index(args.until)

    library = isinstance(recipe, CMakeLibrary)
    make_library = isinstance(recipe, MakeLibrary)
    translation_only = isinstance(recipe, TranslationOnly)
    code, seconds = run(["cargo", "build", "--release", "-p", "slate-c2rust"], out / "slate-build.log")
    if code:
        raise SystemExit("slate build failed")
    if isinstance(recipe, KernelHarness):
        return kernel_harness_stages(project_dir, recipe, out, args, finish)
    if args.setup:
        setup = (kernel_setup(project_dir, recipe, args.mode, args.jobs)
                 if translation_only and (recipe.kunitconfig or recipe.arch != "x86_64")
                 else [sys.executable, SETUP, args.project, "--flavor", args.mode])
        code, seconds = run(setup, out / "setup.log", timeout=3600)
        if code:
            finish("native", "failed", step="setup", log="setup.log", seconds=seconds)
            return 1
    database = project_dir / (getattr(recipe, "build", "") or f"build-{args.mode}") / "compile_commands.json"
    if not database.exists():
        finish("native", "failed", error=f"missing {database}; run with --setup")
        return 1
    build_dir = database.parent
    if library:
        variables = None
        missing = [] if (build_dir / recipe.library).exists() else [recipe.library]
        units = library_units(build_dir, recipe, database, args.mode)
    elif translation_only and recipe.extension:
        variables = None
        missing = [] if (build_dir / recipe.extension).exists() else [recipe.extension]
        units = extension_units(build_dir, recipe, args.mode) if not missing else []
    elif translation_only:
        variables = None
        missing = ([recipe.archive] if recipe.archive and not (project_dir / recipe.archive).exists() else [])
        units = all_c_translation_units(recipe, database, args.mode, project_dir)
    elif recipe.every_unit:
        variables = {recipe.libs: ""}
        missing = native_check(project_dir, recipe, variables)
        units = every_translation_unit(recipe, database, args.mode)
    else:
        names = recipe.tools if make_library else [*(name for name in recipe.objects if not name.endswith(".o")), recipe.libs]
        variables = make_variables(project_dir, recipe, COMPILERS[args.mode], names)
        missing = native_check(project_dir, recipe, variables)
        units = translation_units(project_dir, recipe, database, variables, args.mode)
    commands = out / "compile_commands.json"
    commands.write_text(json.dumps([{key: value for key, value in unit.items() if key not in ("native", "standalone")}
                                    for unit in units], indent=1) + "\n")
    if not finish("native", "failed" if missing else "ok", missing=missing, units=len(units)):
        return 1 if missing else 0

    if (args.start != "native" or args.shards) and not (translation_only and recipe.shard_units):
        raise SystemExit("--from and --shards apply only to sharded projects")
    if args.start == "native":
        blocked = barrier_report(units, project_dir, out, args.jobs)
        if not finish("barriers", "ok", blocked=blocked, report="barriers.md"):
            return 0
    if translation_only and recipe.shard_units:
        return sharded_stages(units, project_dir, out, recipe, args, finish)

    crate = out / (args.project if library or make_library or translation_only else recipe.target)
    if crate.exists():
        shutil.rmtree(crate)
    crate_type = ["--crate-type", recipe.crate_type] if translation_only else []
    crate_type = ["--crate-type", "staticlib,cdylib" if recipe.translate_tests else "staticlib"] if library else crate_type
    crate_type = ["--crate-type", "staticlib"] if make_library else crate_type
    export_dynamic = ["--export-dynamic"] if isinstance(recipe, Recipe) and exports_dynamic(recipe.ldflags) else []
    code, seconds = run([SLATE, "translate-project", *crate_type, *export_dynamic, "--compile-commands", commands,
                         project_dir,
                         crate], out / "translate.log")
    format_seconds, format_failures = format_crate(crate, args.jobs) if not code else (0, [])
    native_seconds, native_failures = native_compile_seconds(units, out, args.jobs)
    timing = {"translate_seconds": seconds, "native_compile_seconds": native_seconds,
              "translate_over_compile": round(seconds / native_seconds, 2) if native_seconds else None,
              "native_compile_failures": [path for path, _ in native_failures],
              "format_seconds": format_seconds, "format_failures": format_failures}
    if not finish("translate", "failed" if code else "ok", log="translate.log", **timing):
        return 1 if code else 0

    env = {name: value for name, value in os.environ.items() if name not in ("RUSTFLAGS", "CARGO_TARGET_DIR")}
    link_args = link_flags(project_dir, recipe, variables) if not (library or make_library or translation_only) else \
        shared_dependencies(build_dir / recipe.library) if library and recipe.translate_tests else []
    runner = None
    if isinstance(recipe, Recipe) and recipe.standalone:
        link_args, runner = standalone_tree(args.project, project_dir, out, crate, link_args, recipe.standalone)
    write_cargo_config(crate, out, link_args, runner)
    code, _ = run(["cargo", "build", "--profile", args.profile, "--message-format=short"], out / "build.log",
                  cwd=crate, env=env)
    errors = sum(line.startswith("error") for line in (out / "build.log").read_text(errors="replace").splitlines())
    profile_dir = "debug" if args.profile == "dev" else args.profile
    package = re.search(r'^name = "([^"]+)"', (crate / "Cargo.toml").read_text(), re.MULTILINE)[1]
    artifacts = out / "cargo-target" / host_triple() / profile_dir
    binary = artifacts / package
    if library or make_library or translation_only:
        binary = next(artifacts.glob("*.a"), binary)
    if not finish("build", "failed" if code else "ok", errors=errors, log="build.log", binary=str(binary)):
        return 1 if code else 0

    if translation_only:
        if recipe.extension:
            code, details = python_extension_test(project_dir, build_dir, recipe, binary, out, args)
            finish("test", "failed" if code else "ok", **details)
            return 1 if code else 0
        if recipe.smoke == "openblas":
            code, details = openblas_smoke(project_dir, binary, out)
            finish("test", "failed" if code else "ok", **details)
            return 1 if code else 0
        summary["stages"]["test"] = {"status": "not-applicable"}
        (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
        return 1 if code else 0

    if make_library:
        try:
            code, results = make_library_tests(project_dir, recipe, variables, binary, out, args)
        except (RuntimeError, subprocess.SubprocessError) as error:
            finish("test", "failed", error=str(error))
            return 1
        finish("test", "failed" if code else "ok", **results)
        return 1 if code else 0

    if library:
        try:
            results = library_tests(project_dir, build_dir, recipe, binary, database, args, out)
        except (RuntimeError, subprocess.SubprocessError) as error:
            finish("test", "failed", error=str(error))
            return 1
        failed = results["ctest_failures"] or results["mismatches"]
        finish("test", "failed" if failed else "ok", **results)
        if failed or not recipe.benchmark or not args.bench_runs:
            return 1 if failed else 0
        try:
            bench = recipe.benchmark(project_dir, build_dir, out / "test-tree", out, args)
        except (RuntimeError, subprocess.SubprocessError) as error:
            finish("bench", "failed", error=str(error))
            return 1
        finish("bench", "ok", **bench)
        return 0

    if recipe.benchmark and args.bench_runs:
        try:
            bench = recipe.benchmark(project_dir, binary, out, args)
        except (RuntimeError, subprocess.SubprocessError) as error:
            finish("bench", "failed", error=str(error))
            return 1
        if not finish("bench", "ok", **bench):
            return 0

    if recipe.test_binary:
        code, details = build_tree_test(project_dir, recipe, binary, out, args)
        finish("test", "failed" if code else "ok", **details)
        return 1 if code else 0

    try:
        sandbox = test_sandbox(project_dir, recipe, binary, out, args.jobs)
    except RuntimeError as error:
        finish("test", "failed", error=str(error))
        return 1
    code, seconds = run([*recipe.test, *args.test_args], out / "test.log", cwd=sandbox / recipe.test_dir,
                        timeout=args.test_timeout, stdin=subprocess.PIPE)
    timing = {}
    if args.native_test:
        native_sandbox = test_sandbox(project_dir, recipe, None, out, args.jobs, "test-tree-native")
        native_code, native_seconds = run([*recipe.test, *args.test_args], out / "test-native.log",
                                          cwd=native_sandbox / recipe.test_dir, timeout=args.test_timeout,
                                          stdin=subprocess.PIPE)
        timing = {"native_seconds": native_seconds, "native_exit": native_code,
                  "native_log": "test-native.log",
                  "test_over_native": round(seconds / native_seconds, 2) if native_seconds else None}
    finish("test", "failed" if code else "ok", seconds=seconds, log="test.log", exit=code, **timing)
    return 1 if code else 0


if __name__ == "__main__":
    sys.exit(main())
