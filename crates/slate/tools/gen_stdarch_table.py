#!/usr/bin/env python3
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "crates/slate/src/frontend/lowerer/stdarch_table.rs"
FN = re.compile(
    r"^pub (?:unsafe )?fn (\w+)\s*(?:<([^>]*)>)?\s*\(([^)]*)\)\s*(?:->\s*([^{]+?))?\s*\{",
    re.MULTILINE,
)
VECTOR = re.compile(r"(int|uint|float|poly)(8|16|32|64)x(\d+)(?:x(\d))?_t")
PRIMS = {
    "i8": "I8", "i16": "I16", "i32": "I32", "i64": "I64",
    "u8": "U8", "u16": "U16", "u32": "U32", "u64": "U64",
    "p8": "U8", "p16": "U16", "p64": "U64", "p128": "U128",
    "f16": "F16", "f32": "F32", "f64": "F64",
}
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
}
SOURCES = ["aarch64/neon", "arm_shared/neon"]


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


def rust_type(spelling: str) -> str | None:
    spelling = spelling.strip()
    if spelling in PRIMS:
        return f"Scalar(Prim::{PRIMS[spelling]})"
    m = re.fullmatch(r"\*(const|mut) (\w+)", spelling)
    if m:
        pointee = m.group(2)
        if pointee in PRIMS:
            return f"Pointer {{ mutable: {str(m.group(1) == 'mut').lower()}, pointee: Prim::{PRIMS[pointee]} }}"
        return None
    m = VECTOR.fullmatch(spelling)
    if m:
        kind, bits, lanes, count = m.groups()
        prefix = {"int": "I", "uint": "U", "poly": "U", "float": "F"}[kind]
        return (
            f'Vector {{ name: "{spelling}", element: Prim::{prefix}{bits}, '
            f"lanes: {lanes}, count: {count or 1} }}"
        )
    return None


def functions():
    found = {}
    for source in SOURCES:
        for path in sorted((core_arch() / source).glob("*.rs")):
            if path.name.endswith("_tests.rs"):
                continue
            text = path.read_text()
            for m in FN.finditer(text):
                name, generics, params, ret = m.groups()
                if name in found or not name.startswith("v"):
                    continue
                block = text[text.rfind("\n}\n", 0, m.start()) + 3 : m.start()]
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
                    if (unstable := re.search(r'unstable\(feature = "(\w+)"', attr)):
                        gate = unstable.group(1)
                    if (positions := re.fullmatch(r"rustc_legacy_const_generics\(([\d, ]+)\)", attr)):
                        legacy = [int(p) for p in positions.group(1).split(",")]
                if gate is not None and gate not in FEATURES:
                    continue
                consts = [g.strip() for g in generics.split(",")] if generics else []
                if any(not re.fullmatch(r"const \w+: i32", g) for g in consts) or len(consts) != len(legacy):
                    continue
                types = [p.split(":", 1)[1] for p in params.split(",") if ":" in p]
                lowered = [rust_type(t) for t in types]
                returned = rust_type(ret) if ret else "Void"
                if None in lowered or returned is None:
                    continue
                found[name] = (lowered, returned, legacy, gate)
    return found


def main() -> None:
    rows = functions()
    out = [
        "use super::stdarch::{StdarchFn, StdarchType::*};",
        "use crate::backend::rust_ast::{Feature, Prim};",
        "",
        "pub(super) static AARCH64_STDARCH: &[StdarchFn] = &[",
    ]
    for name in sorted(rows):
        params, ret, legacy, gate = rows[name]
        feature = f"Some(Feature::{FEATURES[gate]})" if gate else "None"
        out.append(
            f'    StdarchFn {{ name: "{name}", params: &[{", ".join(params)}], ret: {ret}, '
            f"immediates: &[{', '.join(map(str, legacy))}], feature: {feature} }},"
        )
    out.append("];")
    OUT.write_text("\n".join(out) + "\n")
    print(f"{len(rows)} functions")


if __name__ == "__main__":
    main()
