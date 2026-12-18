"""Compare ABI Cafe C field traces across native and translated boundaries."""

import argparse
import json
import shlex
import subprocess
import tempfile
from pathlib import Path

ROOT = Path("target/abi-cafe").resolve()
SLATE = Path("target/test-cache/release/slate")
HARNESS = Path(__file__).with_suffix(".c")
DEFAULTS = "i32,f64,SimpleStruct,SimplePaddedStruct,MultiVariantUnion,F32Array"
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
}


def pressure(work, shape):
    case = work / shape
    case.mkdir()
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
            [arg.split()[1] for arg in args] + ["x." + f for f in fields] + ["tail"]
        )
        expected = [*values, *(str(21 + i) for i in range(len(fields))), "99"]
        for i, (expr, value) in enumerate(zip(observed, expected, strict=True)):
            callee.append(f"    probe({fn}, {i}, {expr} == {value});")
        init = ", ".join(str(41 + i) for i in range(len(fields)))
        callee.extend([f"    T result = {{{init}}};", "    return result;", "}"])
        init = ", ".join(str(21 + i) for i in range(len(fields)))
        params = ", ".join([*values, "x", "99"])
        calls.extend(
            [
                "    {",
                f"        T x = {{{init}}};",
                f"        T y = test{fn}({params});",
            ]
        )
        for i, field in enumerate(fields):
            calls.append(
                f"        probe({fn}, {len(observed) + i}, y.{field} == {41 + i});"
            )
        calls.append("    }")
    caller.extend(["void do_test(void) {", *calls, "}"])
    for side, lines in (("caller", caller), ("callee", callee)):
        (case / f"{side}.c").write_text("\n".join(lines) + "\n")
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
    if args.add_tests:
        command.extend(["--add-tests", args.add_tests.resolve()])
    with (work / "generation.log").open("w") as log:
        result = subprocess.run(command, cwd=work, stdout=log, stderr=log, timeout=300)
    if result.returncode:
        print(
            "ABI Cafe reported failures, checking emitted pairs independently",
            flush=True,
        )
    sources = work / "target/generated_impls/cc"
    names = {
        line.split("::")[0][5:]
        for line in (work / "generation.log").read_text().splitlines()
        if line.startswith("test ") and "::conv_c::repr_c::cc_calls_cc" in line
    }
    for name in sorted(names if tests == ["all"] else tests):
        case = work / name
        case.mkdir()
        for side in ("caller", "callee"):
            files = list(sources.glob(f"{name}_conv_c_repr_c_cc_{side}*.c"))
            if len(files) == 1:
                (case / f"{side}.c").write_bytes(files[0].read_bytes())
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
    build = case.parent / "build"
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
    archive = f"{side}.lib" if target.endswith("-msvc") else f"lib{side}.a"
    return build / target / "release" / archive


def compare(case, args, log):
    if not all((case / name).is_file() for name in ("caller.c", "callee.c")):
        return {"native": "no C pair"}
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
        "--tests", default=DEFAULTS, help="comma-separated names or all or pressure"
    )
    parser.add_argument("--shapes", default=",".join(SHAPES))
    parser.add_argument("--values", default="graffiti")
    parser.add_argument("--add-tests", type=Path)
    parser.add_argument("--target", default="x86_64-unknown-linux-gnu")
    parser.add_argument("--cc")
    parser.add_argument("--cflags", default="")
    parser.add_argument("--linker")
    parser.add_argument("--libs", default="-lm -ldl -lpthread")
    parser.add_argument("--runner", default="")
    args = parser.parse_args()
    tests = list(dict.fromkeys(args.tests.split(",")))
    if args.tests == "pressure" and not set(args.shapes.split(",")) <= SHAPES.keys():
        parser.error("invalid shape")
    if any(not t.replace("_", "").replace("-", "").isalnum() for t in tests):
        parser.error("invalid test name")
    ROOT.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(dir=ROOT, prefix=args.target + "-"))
    print(work, flush=True)
    report = {}
    for case in generate(work, tests, args):
        with (case / "build.log").open("w") as log:
            results = compare(case, args, log)
        print(case.name, results, flush=True)
        report[case.name] = results
        (work / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    return int(
        not report or any(set(row.values()) != {"pass"} for row in report.values())
    )


if __name__ == "__main__":
    raise SystemExit(main())
