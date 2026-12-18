"""Compare ABI Cafe C field traces across native and translated boundaries."""

import argparse
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WORKSPACE = Path(__file__).resolve().parents[2]
ROOT = WORKSPACE / "target/abi-cafe"
SLATE = Path(os.environ.get("SLATE_BIN", WORKSPACE / "target/test-cache/release/slate"))
HARNESS = Path(__file__).with_suffix(".c")
CUSTOM = Path(__file__).with_name("abi-cafe-tests")
DEFAULTS = "i32,f64,SimpleStruct,SimplePaddedStruct,MultiVariantUnion,F32Array"
BUILD_LOCKS = {}
LOCK = threading.Lock()
LEGS = {
    "native": ("caller.o", "callee.o"),
    "native-slate": ("caller.o", "libcallee.a"),
    "slate-native": ("libcaller.a", "callee.o"),
    "slate-slate": ("libcaller.a", "libcallee.a"),
}


SHAPES = {
    "mixed": ("struct { double a; int b; }", "a b"),
    "reverse": ("struct { int a; double b; }", "a b"),
    "nested": ("struct { struct { float a, b; } pair; double c; }", "pair.a pair.b c"),
    "packed": ("struct __attribute__((packed)) { char a; double b; }", "a b"),
    "aligned": ("struct __attribute__((aligned(16))) { float a; int b; }", "a b"),
    "bits": ("struct { unsigned a:7, b:9; double c; }", "a b c"),
    "union": ("union { double a; long long b; }", "a"),
    "hfa": ("struct { float a[4]; }", "a[0] a[1] a[2] a[3]"),
    "large": ("struct { double a, b, c; int d; }", "a b c d"),
    "zero": ("struct { double a; int b[0]; }", "a"),
    "flex": ("struct { double a; unsigned char b[]; }", "a"),
    "half": ("struct { _Float16 a, b; double c; }", "a b c"),
    "vector": (
        "struct { float a __attribute__((vector_size(8))); double b; }",
        "a[0] a[1] b",
    ),
    "extended": ("struct { long double a; }", "a"),
    "overaligned": ("struct __attribute__((aligned(32))) { double a; int b; }", "a b"),
    "align64": ("struct __attribute__((aligned(64))) { int a; }", "a"),
    "packed2": ("struct __attribute__((packed, aligned(2))) { char a; int b; }", "a b"),
    "vec16": ("float __attribute__((vector_size(16)))", "$[0] $[1] $[2] $[3]"),
    "vec32": ("double __attribute__((vector_size(32)))", "$[0] $[1] $[2] $[3]"),
    "hva": (
        "struct { float a __attribute__((vector_size(16)));"
        " float b __attribute__((vector_size(16))); }",
        "a[0] a[1] a[2] a[3] b[0] b[1] b[2] b[3]",
    ),
    "complexf": ("_Complex float", "__real__($) __imag__($)"),
    "complexd": ("_Complex double", "__real__($) __imag__($)"),
    "complexld": ("_Complex long double", "__real__($) __imag__($)"),
    "complexs": (
        "struct { float b; _Complex float a; }",
        "b __real__($.a)",
    ),
    "bitint": ("_BitInt(37)", "$"),
    "bitint65": ("_BitInt(65)", "$"),
    "bitints": ("struct { _BitInt(7) a; _BitInt(33) b; }", "a b"),
    "bits64": ("struct { unsigned long long a:40, b:24; float c; }", "a b c"),
    "bitszero": ("struct { char a; int :0; char b; float c; }", "a b c"),
    "bitsunnamed": ("struct { unsigned a:7; int :1; int b:8; float c; }", "a b c"),
    "bitsfloat": ("struct { float a; unsigned b:6; }", "a b"),
}


def access(var, member):
    return member.replace("$", var) if "$" in member else f"{var}.{member}"


def initialize(var, fields, base):
    # gcc reads a braced _Complex initializer as the real part only
    if any("$" in field for field in fields):
        stores = [f"{access(var, f)} = {base + i};" for i, f in enumerate(fields)]
        return [f"T {var} = {{0}};", *stores]
    values = ", ".join(str(base + i) for i in range(len(fields)))
    return [f"T {var} = {{{values}}};"]


def digest(*parts):
    hasher = hashlib.sha256()
    for part in parts:
        hasher.update(part if isinstance(part, bytes) else str(part).encode())
        hasher.update(b"\0")
    return hasher.hexdigest()[:16]


def stamp(path):
    stat = Path(path).stat()
    return f"{stat.st_size}:{stat.st_mtime_ns}"


def write_if_changed(path, data):
    if not path.is_file() or path.read_bytes() != data:
        path.write_bytes(data)


def set_aside(directory):
    previous = directory.with_name(directory.name + ".previous")
    shutil.rmtree(previous, ignore_errors=True)
    if directory.exists():
        directory.rename(previous)
    return previous


def keep_unchanged_mtimes(previous, directory):
    for path in directory.rglob("*"):
        old = previous / path.relative_to(directory)
        if path.is_file() and old.is_file() and old.read_bytes() == path.read_bytes():
            stat = old.stat()
            os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns))
    shutil.rmtree(previous, ignore_errors=True)


def share_support(work, project, package):
    crates = sorted(
        path for path in project.iterdir() if path.is_dir() and path.name != "src"
    )
    files = sorted(
        path for crate in crates for path in crate.rglob("*") if path.is_file()
    )
    key = digest(
        *(str(path.relative_to(project)).encode() + path.read_bytes() for path in files)
    )
    shared = work / "support" / key
    if not shared.is_dir():
        staging = work / "support" / f"{key}.{threading.get_ident()}"
        shutil.rmtree(staging, ignore_errors=True)
        for crate in crates:
            shutil.copytree(crate, staging / crate.name)
        try:
            staging.rename(shared)
        except OSError:
            shutil.rmtree(staging)
    manifest = project / "Cargo.toml"
    text = manifest.read_text().replace(
        f'[package]\nname = "{project.name}"', f'[package]\nname = "{package}"', 1
    )
    for crate in crates:
        text = text.replace(f'path = "{crate.name}"', f'path = "{shared / crate.name}"')
        shutil.rmtree(crate)
    manifest.write_text(text)


def pressure(work, shape):
    case = work / shape
    case.mkdir(exist_ok=True)
    layout, members = SHAPES[shape]
    fields = members.split()
    common = f"typedef {layout} T;\nvoid probe(unsigned, unsigned, unsigned);\n"
    caller, callee, calls = [common], [common], []
    counts = [
        (0, 0),
        *((i, 0) for i in range(4, 10)),
        *((0, i) for i in range(5, 10)),
        (5, 7),
        (6, 8),
        (8, 8),
    ]
    for fn, (ints, floats) in enumerate(counts):
        args = [f"long i{i}" for i in range(ints)] + [
            f"double f{i}" for i in range(floats)
        ]
        values = [str(i + 1) for i in range(len(args))]
        signature = f"T test{fn}(" + ", ".join([*args, "T x", "int tail"]) + ")"
        caller.append(signature + ";")
        callee.append(signature + " {")
        observed = (
            [arg.split()[1] for arg in args]
            + [access("x", f) for f in fields]
            + ["tail"]
        )
        expected = [*values, *(str(21 + i) for i in range(len(fields))), "99"]
        for i, (expr, value) in enumerate(zip(observed, expected, strict=True)):
            callee.append(f"    probe({fn}, {i}, {expr} == {value});")
        callee.extend(["    " + line for line in initialize("result", fields, 41)])
        callee.extend(["    return result;", "}"])
        params = ", ".join([*values, "x", "99"])
        calls.extend(
            [
                "    {",
                *("        " + line for line in initialize("x", fields, 21)),
                f"        T y = test{fn}({params});",
            ]
        )
        for i, field in enumerate(fields):
            calls.append(
                f"        probe({fn}, {len(observed) + i}, {access('y', field)} == {41 + i});"
            )
        calls.append("    }")
    caller.extend(["void do_test(void) {", *calls, "}"])
    for side, lines in (("caller", caller), ("callee", callee)):
        write_if_changed(case / f"{side}.c", ("\n".join(lines) + "\n").encode())
    return case


def run(log, command, *, timeout=120):
    print("$", shlex.join(map(str, command)), file=log, flush=True)
    result = subprocess.run(
        command, stdout=subprocess.PIPE, stderr=log, timeout=timeout
    )
    if result.returncode:
        log.buffer.write(result.stdout)
        raise RuntimeError(f"{command[0]} exited {result.returncode}")
    return result.stdout


def generate(work, tests, args):
    if tests == ["pressure"]:
        for shape in args.shapes.split(","):
            yield pressure(work, shape)
        return
    command = [
        "abi-cafe",
        "-c",
        "c",
        "-r",
        "c",
        "-p",
        "cc_calls_cc",
        "-w",
        "harness",
        "-g",
        args.values,
    ]
    if tests != ["all"]:
        command.extend(["-t", ",".join(tests)])
    command.extend(["--add-tests", args.add_tests.resolve()])
    generated = work / "generated"
    generated.mkdir(exist_ok=True)
    kdl = sorted(args.add_tests.rglob("*.kdl"))
    key = digest(
        shlex.join(map(str, command)),
        stamp(shutil.which("abi-cafe")),
        *(path.name.encode() + path.read_bytes() for path in kdl),
    )
    log_path = generated / "generation.log"
    key_path = generated / "key"
    if not (key_path.is_file() and key_path.read_text() == key):
        key_path.unlink(missing_ok=True)
        with log_path.open("w") as log:
            result = subprocess.run(
                command, cwd=generated, stdout=log, stderr=log, timeout=300
            )
        if result.returncode:
            print(
                "ABI Cafe reported failures, checking emitted pairs independently",
                flush=True,
            )
        key_path.write_text(key)
    sources = generated / "target/generated_impls/cc"
    names = {
        line.split("::")[0][5:]
        for line in log_path.read_text().splitlines()
        if line.startswith("test ") and "::conv_c::repr_c::cc_calls_cc" in line
    }
    for name in sorted(names if tests == ["all"] else tests):
        case = work / name
        case.mkdir(exist_ok=True)
        for side in ("caller", "callee"):
            files = list(sources.glob(f"{name}_conv_c_repr_c_cc_{side}*.c"))
            if len(files) == 1:
                write_if_changed(case / f"{side}.c", files[0].read_bytes())
        yield case


def cc_cmd(args):
    base = shlex.split(args.cc) if args.cc else ["clang", f"--target={args.target}"]
    return [*base, *shlex.split(args.cflags)]


def translate(case, side, args, log):
    target = args.target
    source = case / f"{side}.c"
    project = case / side
    database = case / f"{side}.json"
    cc = cc_cmd(args)
    database.write_text(
        json.dumps(
            [
                dict(
                    directory=str(case),
                    file=str(source),
                    arguments=[
                        *cc,
                        "-c",
                        str(source),
                    ],
                )
            ]
        )
    )
    previous = set_aside(project)
    run(
        log,
        [
            SLATE,
            "translate-project",
            "--compile-commands",
            database,
            "--crate-type",
            "staticlib",
            case,
            project,
        ],
    )
    # build dirs are shared, so each case needs its own package name
    package = f"{side}_{case.name}".lower().replace("-", "_")
    share_support(case.parent, project, package)
    keep_unchanged_mtimes(previous, project)
    build = case.parent / f"build-{int(digest(case.name), 16) % args.jobs}"
    flags = []
    if "linux-gnu" in target:
        gcc = Path(
            run(
                log,
                [
                    *cc,
                    "-print-libgcc-file-name",
                ],
            )
            .decode()
            .strip()
        )
        if gcc.is_file():
            flags = ["-L", f"native={gcc.resolve().parent}"]
    with LOCK:
        lock = BUILD_LOCKS.setdefault(build, threading.Lock())
    with lock:
        run(
            log,
            [
                "cargo",
                "rustc",
                "--quiet",
                "--release",
                "--offline",
                "--target",
                target,
                "--manifest-path",
                project / "Cargo.toml",
                "--target-dir",
                build,
                "--",
                *flags,
            ],
        )
        built = f"{package}.lib" if target.endswith("-msvc") else f"lib{package}.a"
        archive = f"{side}.lib" if target.endswith("-msvc") else f"lib{side}.a"
        (case / archive).unlink(missing_ok=True)
        os.link(build / target / "release" / built, case / archive)
    return case / archive


def case_key(case, args):
    return digest(
        stamp(SLATE),
        config(args),
        args.tests == "pressure",
        HARNESS.read_bytes(),
        *((case / f"{side}.c").read_bytes() for side in ("caller", "callee")),
    )


def config(args):
    return shlex.join(
        [args.target, *cc_cmd(args), args.linker or "", args.libs, args.runner]
    )


def check(case, args):
    if not all((case / name).is_file() for name in ("caller.c", "callee.c")):
        return {"native": "no C pair"}
    key = case_key(case, args)
    cached = case / "result.json"
    if cached.is_file():
        stored = json.loads(cached.read_text())
        if stored["key"] == key:
            return stored["results"]
    cached.unlink(missing_ok=True)
    with (case / "build.log").open("w") as log:
        results = compare(case, args, log)
    cached.write_text(json.dumps({"key": key, "results": results}) + "\n")
    return results


def compare(case, args, log):
    cc = cc_cmd(args)
    linker = shlex.split(args.linker) if args.linker else cc
    objects = {}
    results = {}
    for name, pair in LEGS.items():
        stage = "compile"
        try:
            for item in ("harness.o", *pair):
                if item in objects:
                    continue
                objects[item] = None
                if item.endswith(".o"):
                    source = (
                        HARNESS
                        if item == "harness.o"
                        else case / item.replace(".o", ".c")
                    )
                    run(log, [*cc, "-O2", "-c", source, "-o", case / item])
                    objects[item] = case / item
                else:
                    stage = "translate/build"
                    objects[item] = translate(case, item[3:-2], args, log)
            if any(objects[item] is None for item in pair):
                results[name] = "blocked"
                continue
            stage = "link"
            exe = case / name
            run(
                log,
                [
                    *linker,
                    objects["harness.o"],
                    *(objects[item] for item in pair),
                    *shlex.split(args.libs),
                    "-o",
                    exe,
                ],
            )
            stage = "run"
            trace = run(log, [*shlex.split(args.runner), exe], timeout=15)
            (case / f"{name}.trace").write_bytes(trace)
            if name == "native":
                if not trace:
                    raise RuntimeError("empty native trace")
                if args.tests == "pressure" and any(
                    not line.endswith(b" 1") for line in trace.splitlines()
                ):
                    raise RuntimeError("native probe failed")
                baseline = trace
            results[name] = "pass" if trace == baseline else "mismatch"
        except (RuntimeError, subprocess.TimeoutExpired) as error:
            print(error, file=log)
            results[name] = stage
            if name == "native":
                break
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--tests",
        default=DEFAULTS,
        help="comma-separated names or all, custom (the --add-tests suite) or pressure",
    )
    parser.add_argument("--shapes", default=",".join(SHAPES))
    parser.add_argument("--values", default="graffiti")
    parser.add_argument("--add-tests", type=Path, default=CUSTOM)
    parser.add_argument("--target", default="x86_64-unknown-linux-gnu")
    parser.add_argument("--cc")
    parser.add_argument("--cflags", default="")
    parser.add_argument("--linker")
    parser.add_argument("--libs", default="-lm -ldl -lpthread")
    parser.add_argument("--runner", default="")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    args = parser.parse_args()
    tests = list(dict.fromkeys(args.tests.split(",")))
    if tests == ["custom"]:
        tests = sorted(path.name.split(".")[0] for path in args.add_tests.glob("*.kdl"))
    if args.tests == "pressure" and not set(args.shapes.split(",")) <= SHAPES.keys():
        parser.error("invalid shape")
    if any(not t.replace("_", "").replace("-", "").isalnum() for t in tests):
        parser.error("invalid test name")
    ROOT.mkdir(parents=True, exist_ok=True)
    work = ROOT / f"{args.target}-{digest(config(args), args.values)[:8]}"
    work.mkdir(exist_ok=True)
    print(work, flush=True)
    report = {}
    lock = threading.Lock()

    def one(case):
        results = check(case, args)
        with lock:
            print(case.name, results, flush=True)
            report[case.name] = results

    with ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(one, generate(work, tests, args)))
    report = dict(sorted(report.items()))
    (work / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    return int(
        not report
        or any(set(row.values()) - {"pass", "no C pair"} for row in report.values())
    )


if __name__ == "__main__":
    raise SystemExit(main())
