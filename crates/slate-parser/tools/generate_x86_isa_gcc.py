#!/usr/bin/env python3

import argparse
import concurrent.futures
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TABLES = ROOT / "src/target/x86_isa_tables.rs"
GCC_SPELLINGS = {"x87": "80387"}
GCC_MACROS = {"Usermsr": ["__USER_MSR__"]}
LATE_IMPLIED = {"Sse42": {"Popcnt", "Crc32"}, "Sse": {"Mmx"}}
TARGET_MACROS = re.compile(r"__FLT16_\w+|__GCC_HAVE_SYNC_COMPARE_AND_SWAP_[1248]")
COMPUTED_MACROS = {
    "__SSE_MATH__",
    "__SSE2_MATH__",
    "__FP_FAST_FMA",
    "__FP_FAST_FMAF",
    "__FP_FAST_FMAF32",
    "__FP_FAST_FMAF32x",
    "__FP_FAST_FMAF64",
    "__MMX_WITH_SSE__",
    "_SOFT_FLOAT",
    "__EVEX256__",
    "__BIGGEST_ALIGNMENT__",
    "__FLT_EVAL_METHOD__",
    "__FLT_EVAL_METHOD_TS_18661_3__",
}


def gcc_cpus(gcc):
    output = subprocess.run(
        [gcc, "-Q", "--help=target"], capture_output=True, text=True, check=True
    ).stdout
    marker = "Known valid arguments for -march= option:"
    start = output.index(marker) + len(marker)
    block = output[start:output.index("\n\n", start)]
    return [cpu for cpu in block.split() if cpu != "native"]


def table_body(source, function):
    start = source.index(f"fn {function}(self)")
    return source[start:source.index("\n    }\n", start)]


def defined_macros(gcc, args):
    result = subprocess.run(
        [gcc, *args, "-dM", "-E", "-x", "c", "/dev/null"], capture_output=True, text=True
    )
    if result.returncode:
        return None
    names = (line.split()[1] for line in result.stdout.splitlines() if line.startswith("#define "))
    return {name for name in names if not TARGET_MACROS.fullmatch(name)}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--gcc", default="gcc")
    parser.add_argument("--output", type=Path, default=ROOT / "src/target/x86_isa_gcc_tables.rs")
    args = parser.parse_args()

    source = TABLES.read_text()
    spellings = dict(re.findall(r'Self::(\w+) => "([^"]+)"', table_body(source, "spelling")))
    macros = {
        name: re.findall(r'"(\w+)"', listed)
        for name, listed in re.findall(r"Self::(\w+) => &\[([^\]]*)\]", table_body(source, "macros"))
    }
    variants = list(spellings)
    macros.update(GCC_MACROS)

    def features(defined):
        return {name for name in variants if any(m in defined for m in macros[name])}

    bases = {
        ("-m32", "-march=i386"): features(defined_macros(args.gcc, ["-m32", "-march=i386"])),
        ("-march=x86-64",): features(defined_macros(args.gcc, ["-march=x86-64"])),
    }

    def flag(name, prefix="-m"):
        return f"{prefix}{GCC_SPELLINGS.get(spellings[name], spellings[name])}"

    def enabled(name):
        for base, present in bases.items():
            defined = defined_macros(args.gcc, [*base, flag(name)])
            if defined is not None:
                closure = features(defined) - present - {name}
                for trigger, late in LATE_IMPLIED.items():
                    if trigger in closure | {name}:
                        closure -= late
                return closure
        return None

    cpu_names = gcc_cpus(args.gcc)
    with concurrent.futures.ThreadPoolExecutor(32) as pool:
        enables = dict(zip(variants, pool.map(enabled, variants)))
        accepted = [name for name in variants if enables[name] is not None]
        rich = ["-march=x86-64-v4", *map(flag, accepted)]
        all_on = features(defined_macros(args.gcc, rich))
        if all_on != {name for name in accepted if macros[name]}:
            raise SystemExit(f"enabling every flag misses {sorted(set(accepted) - all_on)}")
        disables = dict(zip(accepted, pool.map(
            lambda name: all_on - features(defined_macros(args.gcc, [*rich, flag(name, "-mno-")])) - {name},
            accepted,
        )))
        cpus_64 = dict(zip(cpu_names, pool.map(
            lambda c: defined_macros(args.gcc, [f"-march={c}"]), cpu_names)))
        cpus_32 = dict(zip(cpu_names, pool.map(
            lambda c: defined_macros(args.gcc, ["-m32", f"-march={c}"]), cpu_names)))

    feature_macros = {m for ms in macros.values() for m in ms} | COMPUTED_MACROS
    common_64 = set.intersection(*[m - feature_macros for m in cpus_64.values() if m is not None])
    common_32 = set.intersection(*[m - feature_macros for m in cpus_32.values() if m is not None])
    cpus = []
    for name in sorted(cpu_names):
        long_mode = cpus_64[name] is not None
        if not long_mode and cpus_32[name] is None:
            print(f"gcc rejects -march={name}; skipped")
            continue
        probed = cpus_64[name] if long_mode else cpus_32[name]
        enabled_features = features(probed)
        if "_SOFT_FLOAT" not in probed:
            enabled_features.add("X87")
        if "Sse42" in enabled_features:
            enabled_features.discard("Crc32")
        cpu_macros = sorted((probed - (common_64 if long_mode else common_32)) - feature_macros)
        cpus.append((name, long_mode, enabled_features, cpu_macros))

    version = subprocess.run([args.gcc, "--version"], capture_output=True, text=True,
                             check=True).stdout.splitlines()[0]

    def bits(names):
        return f"0x{sum(1 << variants.index(n) for n in names):032x}"

    lines = [
        f"// generated by tools/generate_x86_isa_gcc.py from {version}; do not edit",
        "",
        "use super::x86_isa_tables::{X86Cpu, X86Feature};",
        "",
        "impl X86Feature {",
        "    pub(super) fn gcc_enables(self) -> Option<u128> {",
        "        match self {",
        *[
            f"            Self::{name} => {'None' if implied is None else f'Some({bits(implied)})'},"
            for name, implied in enables.items()
        ],
        "        }",
        "    }",
        "",
        "    pub(super) fn gcc_disables(self) -> u128 {",
        "        match self {",
        *[f"            Self::{name} => {bits(disables.get(name, set()))}," for name in variants],
        "        }",
        "    }",
        "",
        "    pub(super) fn gcc_macros(self) -> &'static [&'static str] {",
        "        match self {",
        *[
            f"            Self::{name} => &[{', '.join(f'\"{m}\"' for m in macros[name])}],"
            for name in variants
        ],
        "        }",
        "    }",
        "}",
        "",
        "pub(super) const GCC_CPUS: &[X86Cpu] = &[",
    ]
    for name, long_mode, enabled_features, cpu_macros in cpus:
        listed = ", ".join(f'"{m}"' for m in cpu_macros)
        lines += [
            "    X86Cpu {",
            f'        name: "{name}",',
            f"        long_mode: {str(long_mode).lower()},",
            f"        features: {bits(enabled_features)},",
            f"        macros: &[{listed}],",
            "    },",
        ]
    positions = {name: position for position, (name, *_) in enumerate(cpus)}
    lines += [
        "];",
        "",
        f"pub(super) const GCC_X86_64: usize = {positions['x86-64']};",
    ]
    args.output.write_text("\n".join(lines) + "\n")
    rejected = [spellings[name] for name, implied in enables.items() if implied is None]
    print(f"{len(variants)} features, {len(cpus)} cpus; rejected by gcc: {', '.join(rejected)}")


if __name__ == "__main__":
    main()
