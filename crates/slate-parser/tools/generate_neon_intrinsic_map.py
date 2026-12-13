#!/usr/bin/env python3

import argparse
import re
from pathlib import Path

MODIFIERS = {
    "AddRetType": "ADD_RET_TYPE",
    "Add1ArgType": "ADD_1_ARG_TYPE",
    "Add2ArgTypes": "ADD_2_ARG_TYPES",
    "VectorizeRetType": "VECTORIZE_RET_TYPE",
    "VectorizeArgTypes": "VECTORIZE_ARG_TYPES",
    "InventFloatType": "INVENT_FLOAT_TYPE",
    "UnsignedAlts": "UNSIGNED_ALTS",
    "Use64BitVectors": "USE_64_BIT_VECTORS",
    "Use128BitVectors": "USE_128_BIT_VECTORS",
}

COMBINED = {
    "Vectorize1ArgType": ["Add1ArgType", "VectorizeArgTypes"],
    "VectorRet": ["AddRetType", "VectorizeRetType"],
    "VectorRetGetArgs01": ["AddRetType", "Add2ArgTypes", "VectorizeRetType", "VectorizeArgTypes"],
    "FpCmpzModifiers": ["AddRetType", "VectorizeRetType", "Add1ArgType", "InventFloatType"],
}

SISD_SATURATING_CONVERSIONS = {
    "llvm.aarch64.neon.fcvtzs": "llvm.fptosi.sat",
    "llvm.aarch64.neon.fcvtzu": "llvm.fptoui.sat",
}

LANES = {"i8": "Int(8)", "i16": "Int(16)", "i32": "Int(32)", "i64": "Int(64)",
         "bfloat": "BFloat", "float": "Float", "double": "Double"}


def map_rows(text, marker):
    start = text.index(marker)
    body = text[start:text.index("\n};", start)]
    rows = []
    for m in re.finditer(r"NEONMAP([012])\(([^)]*)\)", body):
        parts = [part.strip() for part in m.group(2).split(",")]
        kind = m.group(1)
        if kind == "0":
            continue
        builtin, intrinsic = parts[0], parts[1]
        alternate = parts[2] if kind == "2" else None
        modifier = parts[-1]
        rows.append((builtin, intrinsic, alternate, modifier))
    return rows


def function_body(text, signature):
    start = text.index(signature)
    end = re.search(r"\n}\n", text[start:])
    return text[start:start + end.end()]


def cases(text):
    return set(re.findall(r"case NEON::BI__builtin_neon_(\w+):", text))


def modifier_names(modifier):
    names = []
    for word in re.split(r"\s*\|\s*", modifier):
        if word in ("0", "", "ArgAsWidenedRetType"):
            continue
        names.extend(COMBINED.get(word, [word]))
    if any(name not in MODIFIERS for name in names):
        return None
    return sorted(set(names), key=list(MODIFIERS).index)


def catalog(path):
    text = path.read_text()
    entries = {}
    for m in re.finditer(r'IntrinsicSignature \{\n\s*name: "([^"]+)",(.*?)\n    \},', text, re.S):
        name, body = m.group(1), m.group(2)
        ret = re.search(r'ret: (None|Some\("([^"]+)"\))', body)
        params = re.search(r"params: (None|Some)", body)
        if not ret or ret.group(1) == "None" or not params or params.group(1) == "None":
            entries.setdefault(name, None)
            continue
        types = re.findall(r'llvm_type: "([^"]+)"', body)
        entries.setdefault(name, (ret.group(2), types))
    return entries


def template(llvm_type):
    m = re.fullmatch(r"(?:overload|match):(\d+)(?::.*)?", llvm_type)
    if m:
        return f"NeonParam::Overload({m.group(1)})"
    m = re.fullmatch(r"(extend|trunc|element):(\d+)", llvm_type)
    if m:
        kind = m.group(1).capitalize()
        return f"NeonParam::{kind}({m.group(2)})"
    if llvm_type in LANES:
        return f"NeonParam::Fixed(NeonLane::{LANES[llvm_type]}, 0)"
    m = re.fullmatch(r"<(\d+) x (\w+)>", llvm_type)
    if m and m.group(2) in LANES:
        return f"NeonParam::Fixed(NeonLane::{LANES[m.group(2)]}, {m.group(1)})"
    return None


def llvm_name(enum, names):
    return names.get(enum)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--clang-source", type=Path, required=True)
    parser.add_argument("--catalog", type=Path, default=Path(__file__).resolve().parents[2] / "slate/src/frontend/lowerer/intrinsics_table.rs")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    utils = (args.clang_source / "include/clang/Basic/AArch64CodeGenUtils.h").read_text()
    arm = (args.clang_source / "lib/CodeGen/TargetBuiltins/ARM.cpp").read_text()
    common = cases(function_body(arm, "Value *CodeGenFunction::EmitCommonNeonBuiltinExpr("))
    swapped = cases(function_body(arm, "static Value *EmitCommonNeonSISDBuiltinExpr("))
    aarch64 = function_body(arm, "Value *CodeGenFunction::EmitAArch64BuiltinExpr(")
    early = cases(aarch64[:aarch64.index("NEONEquivalentIntrinsicMap")])
    equivalents_body = arm[arm.index("NEONEquivalentIntrinsicMap[] = {"):]
    equivalents_body = equivalents_body[:equivalents_body.index("\n};")]
    equivalents = re.findall(r"\{\s*NEON::BI__builtin_neon_(\w+),\s*NEON::BI__builtin_neon_(\w+),?\s*\}", equivalents_body)

    entries = catalog(args.catalog)
    names = {name.removeprefix("llvm.").replace(".", "_"): name for name in entries}
    signatures = {}

    def signature(name):
        entry = entries.get(name)
        if entry is None:
            return None
        ret, params = entry
        resolved = [template(ret)] + [template(param) for param in params]
        if None in resolved:
            return None
        signatures[name] = resolved
        return name

    rows = {}
    for scalar, marker in ((False, "AArch64SIMDIntrinsicMap [] ="), (True, "AArch64SISDIntrinsicMap[] =")):
        for builtin, intrinsic, alternate, modifier in map_rows(utils, marker):
            if builtin in early or (not scalar and builtin in common):
                continue
            modifiers = modifier_names(modifier)
            primary = llvm_name(intrinsic, names)
            if modifiers is None or primary is None:
                continue
            if scalar:
                primary = SISD_SATURATING_CONVERSIONS.get(primary, primary)
            if signature(primary) is None:
                continue
            signed = None
            if alternate is not None:
                signed = llvm_name(alternate, names)
                if signed is None or signature(signed) is None:
                    continue
            rows[builtin] = (scalar, primary, signed, modifiers, scalar and builtin in swapped)
    for alias, base in equivalents:
        if alias in early or alias in rows or base not in rows:
            continue
        rows[alias] = rows[base]

    out = ["static NEON_MAPPED_BUILTINS: &[NeonMapped] = &["]
    for builtin in sorted(rows):
        scalar, primary, signed, modifiers, swap = rows[builtin]
        flags = " | ".join(MODIFIERS[name] for name in modifiers) or "0"
        signed = f'Some("{signed}")' if signed else "None"
        out.append(
            f'    NeonMapped {{ builtin: "{builtin}", scalar: {str(scalar).lower()}, intrinsic: "{primary}", '
            f"signed: {signed}, modifiers: {flags}, swap: {str(swap).lower()} }},"
        )
    out.append("];")
    out.append("")
    out.append("static NEON_MAPPED_INTRINSICS: &[NeonIntrinsic] = &[")
    for name in sorted(signatures):
        ret, *params = signatures[name]
        out.append(f'    NeonIntrinsic {{ name: "{name}", ret: {ret}, params: &[{", ".join(params)}] }},')
    out.append("];")
    args.output.write_text("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
