#!/usr/bin/env python3
"""Translate one call wrapper per gcc armv7 ACLE header function.

Preprocesses gcc's arm_neon.h, arm_acle.h, arm_fp16.h and arm_bf16.h with
arm-linux-gnueabihf-gcc and the given flags, writes `RET w_f(args) { return
f(args); }` for every function defined there, and runs `slate translate
--flavor=gcc` on each wrapper separately; each failing function is printed with
its error.
`const int` immediates are passed as 1 for `_n_` and shift forms, else 0.
Tuple (`<t>x<n>x<k>_t`) and poly128_t functions are skipped unless
--tuples is given. Run from the workspace root after a release build:

    python3 crates/slate/tools/gcc_arm_header_probe.py -- -march=armv7-a -mfpu=neon -mfloat-abi=hard
    python3 crates/slate/tools/gcc_arm_header_probe.py --tuples -- -march=armv8-a -mfpu=crypto-neon-fp-armv8 -mfloat-abi=hard
"""

import argparse
import concurrent.futures
import os
import pathlib
import re
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[3]
SLATE = ROOT / "target/test-cache/release/slate"
TRIPLE = "armv7-unknown-linux-gnueabihf"
HEADERS = ["arm_neon.h", "arm_acle.h", "arm_fp16.h", "arm_bf16.h"]
DEFINITION = re.compile(
    r"extern\s+__inline\s+([^;{}]*?)\s*__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)"
    r"\s*(\w+)\s*\(([^)]*)\)\s*\{",
    re.S,
)
TUPLE = re.compile(r"x\d+x[234]_t|poly128_t")
SCALAR_WORDS = {"int", "char", "short", "long", "float", "double"}


def header_functions(flags):
    source = "".join(f"#include <{header}>\n" for header in HEADERS)
    preprocessed = subprocess.run(
        ["arm-linux-gnueabihf-gcc", *flags, "-E", "-P", "-x", "c", "-"],
        input=source,
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    return {
        name: (" ".join(ret.split()), " ".join(params.split()))
        for ret, name, params in DEFINITION.findall(preprocessed)
    }


def parameter_type(parameter):
    tokens = parameter.replace("*", " * ").split()
    named = (
        len(tokens) > 1
        and re.fullmatch(r"\w+", tokens[-1])
        and tokens[-1] not in SCALAR_WORDS
        and not tokens[-1].endswith("_t")
    )
    return " ".join(tokens[:-1]) if named else parameter


def wrapper(name, ret, params):
    arguments, declarations = [], []
    if params and params != "void":
        for index, parameter in enumerate(params.split(",")):
            parameter = parameter.strip()
            if re.search(r"\bconst int\b", parameter) and "*" not in parameter:
                arguments.append("1" if "_n_" in name or "sh" in name else "0")
            else:
                declarations.append(f"{parameter_type(parameter)} a{index}")
                arguments.append(f"a{index}")
    call = f"{name}({', '.join(arguments)})"
    body = f"{call};" if ret == "void" else f"return {call};"
    return f"{ret} w_{name}({', '.join(declarations) or 'void'}) {{ {body} }}\n"


def translate(flags, scratch, name, function):
    probe = pathlib.Path(scratch) / f"{name}.c"
    probe.write_text("".join(f"#include <{header}>\n" for header in HEADERS) + wrapper(name, *function))
    run = subprocess.run(
        [SLATE, "translate", "--flavor=gcc", f"--target={TRIPLE}", *flags, probe],
        capture_output=True,
        text=True,
    )
    if run.returncode == 0:
        return name, None
    reasons = [line.strip() for line in run.stderr.splitlines() if "help:" in line or "×" in line]
    return name, reasons[-1] if reasons else run.stderr.strip()[:200]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tuples", action="store_true")
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("flags", nargs="*")
    args = parser.parse_args()
    functions = header_functions(args.flags)
    skipped = {name for name, (ret, params) in functions.items() if TUPLE.search(ret + params)}
    names = sorted(name for name in functions if args.tuples or name not in skipped)
    with tempfile.TemporaryDirectory() as scratch:
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            results = list(
                pool.map(lambda name: translate(args.flags, scratch, name, functions[name]), names)
            )
    failed = {name: reason for name, reason in results if reason is not None}
    print(
        f"{' '.join(args.flags) or 'default'}: {len(names) - len(failed)} translate ok, "
        f"{len(failed)} failed, {len(functions)} defined, "
        f"{0 if args.tuples else len(skipped)} tuple/poly128 skipped"
    )
    for name, reason in sorted(failed.items()):
        print(f"  {name}: {reason}")


if __name__ == "__main__":
    main()
