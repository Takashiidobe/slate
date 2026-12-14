#!/usr/bin/env python3
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "crates/slate-analysis/src/stdarch/table.rs"
FN = re.compile(
    r"^pub (?:const )?(?:unsafe )?fn (\w+)\s*(?:<([^>]*)>)?\s*\(([^)]*)\)\s*(?:->\s*([^{]+?))?\s*\{",
    re.MULTILINE,
)
NEON_VECTOR = re.compile(r"(int|uint|float|poly)(8|16|32|64)x(\d+)(?:x(\d))?_t")
X86_VECTOR = re.compile(r"__m(128|256|512)([idh]?)")
PRIMS = {
    "i8": "I8", "i16": "I16", "i32": "I32", "i64": "I64",
    "u8": "U8", "u16": "U16", "u32": "U32", "u64": "U64",
    "p8": "U8", "p16": "U16", "p64": "U64", "p128": "U128",
    "f16": "F16", "f32": "F32", "f64": "F64",
}
X86_ALIASES = {
    "__mmask8": "u8", "__mmask16": "u16", "__mmask32": "u32", "__mmask64": "u64",
    "_MM_MANTISSA_NORM_ENUM": "i32", "_MM_MANTISSA_SIGN_ENUM": "i32",
    "_MM_PERM_ENUM": "i32", "_MM_CMPINT_ENUM": "i32",
}
X86_ELEMENTS = {"i": ("I64", 64), "": ("F32", 32), "d": ("F64", 64), "h": ("F16", 16)}
FEATURES = {
    "stdarch_neon_f16": "StdarchNeonF16",
    "stdarch_neon_fcma": "StdarchNeonFcma",
    "stdarch_neon_feat_lut": "StdarchNeonFeatLut",
    "stdarch_neon_sm4": "StdarchNeonSm4",
    "stdarch_neon_ftts": "StdarchNeonFtts",
    "stdarch_neon_i8mm": "StdarchNeonI8mm",
    "stdarch_neon_feat_lrcpc3": "StdarchNeonFeatLrcpc3",
    "faminmax": "Faminmax",
    "stdarch_neon_fp8": "StdarchNeonFp8",
    "stdarch_x86_avx512_f16": "StdarchX86Avx512F16",
    "stdarch_x86_rtm": "StdarchX86Rtm",
    "movrs_target_feature": "MovrsTargetFeature",
    "stdarch_arm_hints": "StdarchArmHints",
    "stdarch_aarch64_rand": "StdarchAarch64Rand",
}
ALIASES = re.compile(
    r"v(ld[1-4]q?(_dup|_lane)?|st[1-4]q?(_lane)?|dup[bhq]?_laneq?|extq?|copyq?_laneq?|getq?_lane|setq?_lane|create)"
    r"_(?P<element>u8|u16)(_x[234])?"
)
ALIAS_LANES = {"u16": ("bf16", "Lane::U16", "Lane::BF16"), "u8": ("mf8", "Lane::U8", "Lane::MF8")}
TABLES = [
    ("AARCH64_STDARCH", ["aarch64/neon", "arm_shared/neon", "aarch64", "arm_shared"], ("v", "__")),
    ("X86_STDARCH", ["x86"], ("_",)),
    ("X86_64_STDARCH", ["x86_64"], ("_",)),
]


def core_arch() -> Path:
    sysroot = subprocess.run(
        ["rustc", "--print", "sysroot"], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout.strip()
    return Path(sysroot) / "lib/rustlib/src/rust/library/stdarch/crates/core_arch/src"


def attributes(block: str) -> list[str]:
    found = []
    index = 0
    while (start := block.find("#[", index)) >= 0:
        depth = 0
        for end in range(start + 1, len(block)):
            if block[end] == "[":
                depth += 1
            elif block[end] == "]":
                depth -= 1
                if depth == 0:
                    break
        found.append(re.sub(r"\(\s+", "(", re.sub(r"\s+", " ", block[start + 2 : end])))
        index = end + 1
    return found


def value_type(spelling: str) -> str | None:
    spelling = X86_ALIASES.get(spelling, spelling)
    if spelling in PRIMS:
        return f"Scalar(Lane::{PRIMS[spelling]})"
    m = NEON_VECTOR.fullmatch(spelling)
    if m:
        kind, bits, lanes, count = m.groups()
        prefix = {"int": "I", "uint": "U", "poly": "U", "float": "F"}[kind]
        return (
            f'Vector {{ name: "{spelling}", element: Lane::{prefix}{bits}, '
            f"lanes: {lanes}, count: {count or 1} }}"
        )
    m = X86_VECTOR.fullmatch(spelling)
    if m:
        element, bits = X86_ELEMENTS[m.group(2)]
        lanes = int(m.group(1)) // bits
        return f'Vector {{ name: "{spelling}", element: Lane::{element}, lanes: {lanes}, count: 1 }}'
    return None


def rust_type(spelling: str) -> str | None:
    spelling = spelling.strip()
    m = re.fullmatch(r"\*(const|mut) (\w+)", spelling)
    if m:
        pointee = value_type(m.group(2))
        if pointee is None:
            return None
        return f"Pointer {{ mutable: {str(m.group(1) == 'mut').lower()}, pointee: &{pointee} }}"
    return value_type(spelling)


def functions(sources: list[str], prefix: str):
    found = {}
    for source in sources:
        for path in sorted((core_arch() / source).glob("*.rs")):
            if path.name.endswith("_tests.rs") or path.name == "test.rs":
                continue
            text = path.read_text()
            for m in FN.finditer(text):
                name, generics, params, ret = m.groups()
                if name in found or not name.startswith(prefix):
                    continue
                start = max(text.rfind("\n}\n", 0, m.start()) + 3, text.rfind(";\n", 0, m.start()) + 2)
                block = text[start : m.start()]
                attrs = attributes(block)
                if any(
                    attr.startswith("cfg(") and 'target_arch = "arm"' in attr and "not(" not in attr
                    for attr in attrs
                ) or any(attr.startswith("cfg(test") for attr in attrs):
                    continue
                gate = None
                legacy = []
                for attr in attrs:
                    if attr.startswith('cfg_attr(target_arch = "arm"'):
                        continue
                    if (unstable := re.search(r'(?:^|[(, ])unstable\(feature = "(\w+)"', attr)):
                        gate = unstable.group(1)
                    if (positions := re.fullmatch(r"rustc_legacy_const_generics\(([\d, ]+)\)", attr)):
                        legacy = [int(p) for p in positions.group(1).split(",")]
                if gate is not None and gate not in FEATURES:
                    continue
                consts = [g.strip() for g in generics.split(",")] if generics else []
                kinds = [re.fullmatch(r"const \w+: (\w+)", g) for g in consts]
                lanes = [X86_ALIASES.get(k.group(1), k.group(1)) if k else None for k in kinds]
                if any(lane not in ("i32", "u32") for lane in lanes) or len(consts) != len(legacy):
                    continue
                immediates = [
                    f"Immediate {{ position: {position}, lane: Lane::{PRIMS[lane]} }}"
                    for position, lane in zip(legacy, lanes)
                ]
                types = [p.split(":", 1)[1] for p in params.split(",") if ":" in p]
                lowered = [rust_type(t) for t in types]
                returned = rust_type(ret) if ret else "Void"
                if None in lowered or returned is None:
                    continue
                found[name] = (lowered, returned, immediates, gate)
    return found


def aliases(rows):
    found = {}
    for name, (params, ret, legacy, gate) in rows.items():
        m = ALIASES.fullmatch(name)
        if not m:
            continue
        element, native, alias = ALIAS_LANES[m["element"]]
        found[name[: m.start("element")] + element + name[m.end("element") :]] = (
            [param.replace(native, alias) for param in params],
            ret.replace(native, alias),
            legacy,
            gate,
            name,
        )
    return found


def emit(out, table, rows):
    out += ["", f"pub(super) static {table}: &[StdarchFn] = &["]
    for name in sorted(rows):
        params, ret, legacy, gate, *symbol = rows[name]
        feature = f"Some(Gate::{FEATURES[gate]})" if gate else "None"
        out.append(
            f'    StdarchFn {{ name: "{name}", symbol: "{symbol[0] if symbol else name}", '
            f'params: &[{", ".join(params)}], ret: {ret}, '
            f"immediates: &[{', '.join(legacy)}], gate: {feature} }},"
        )
    out.append("];")


def main() -> None:
    out = [
        "use super::{Gate, Immediate, Lane, StdarchFn, StdarchType::*};",
    ]
    counts = []
    for table, sources, prefix in TABLES:
        rows = functions(sources, prefix)
        counts.append(f"{table} {len(rows)}")
        emit(out, table, rows)
        if table == "AARCH64_STDARCH":
            alias_rows = aliases(rows)
            counts.append(f"AARCH64_ALIASES {len(alias_rows)}")
            emit(out, "AARCH64_ALIASES", alias_rows)
    OUT.write_text("\n".join(out) + "\n")
    print(", ".join(counts))


if __name__ == "__main__":
    main()
