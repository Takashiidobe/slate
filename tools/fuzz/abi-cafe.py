"""Compare ABI Cafe C field traces across native and translated boundaries."""

import argparse
import fnmatch
import hashlib
import json
import os
import random
import re
import resource
import shlex
import shutil
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

WORKSPACE = Path(__file__).resolve().parents[2]
ROOT = WORKSPACE / "target/abi-cafe"
SLATE = Path(os.environ.get("SLATE_BIN", WORKSPACE / "target/test-cache/release/slate"))
HARNESS = Path(__file__).with_suffix(".c")
SHIM = Path(__file__).with_name("abi-cafe-shim.c")
SHIM_HEADER = SHIM.with_suffix(".h")
WHOLE_TU_ABI = re.compile(r"-mregparm=\d+|-mrtd|-mabi=(ms|sysv)")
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


SHAPE_DIR = Path(__file__).with_name("abi-cafe-shapes")
SHAPES = {path.stem: path for path in sorted(SHAPE_DIR.glob("*.shape"))}
PROBE_DIR = Path(__file__).with_name("abi-cafe-probes")
PROBES = {path.stem: path for path in sorted(PROBE_DIR.glob("*.c"))}
DIRECTIVE = re.compile(r"^\s*//\s*\{\s*(dg-[\w-]+)(.*)\}\s*$")
DIRECTIVES = {
    "dg-do",
    "dg-options",
    "dg-additional-options",
    "dg-skip-if",
    "dg-slate-flag-sets",
    "dg-slate-conventions",
    "dg-slate-reject",
    "dg-slate-fields",
    "dg-slate-attr",
    "dg-slate-compiler",
}
OK = {"pass", "no C pair", "skipped", "rejected", "sensitive", "insensitive"}
VARIANTS = {}
CLASSES = {}
REPROS = {}
PROBED = ("pressure", "fuzz", "probes")
LIBS = "-lm -ldl -lpthread"
EPIC = "slate-yar4.100.29"
TARGET_BEADS = {
    "x86_64-unknown-linux-gnu": "slate-yar4.100.20",
    "i686-unknown-linux-gnu": "slate-yar4.100.11",
    "aarch64-unknown-linux-gnu": "slate-yar4.100.5",
    "armv7-unknown-linux-gnueabihf": "slate-yar4.100.9",
    "x86_64-pc-windows-msvc": "slate-yar4.100.18",
    "i686-pc-windows-msvc": "slate-yar4.100.10",
    "aarch64-apple-darwin": "slate-yar4.100.1",
    "x86_64-apple-darwin": "slate-yar4.100.16",
}
SLATE_LEGS = ("layout-slate", "native-slate", "slate-native", "slate-slate")

ANY = "*"
X86 = "x86_64-* i686-*"
BOTH = "clang gcc"
SCALARS = [
    ("char", "char", ANY, BOTH),
    ("short", "int", ANY, BOTH),
    ("int", "int", ANY, BOTH),
    ("long", "int", ANY, BOTH),
    ("long long", "int", ANY, BOTH),
    ("float", "float", ANY, BOTH),
    ("double", "float", ANY, BOTH),
    ("long double", "ldouble", ANY, BOTH),
    ("__int128", "int128", "x86_64-* aarch64-*", BOTH),
    ("_Float16", "f16", "x86_64-* i686-* aarch64-*", BOTH),
    ("__WCHAR_TYPE__", "int", ANY, BOTH),
    ("_Bool", "bool", ANY, BOTH),
    ("void *", "ptr", ANY, BOTH),
]
CLASS_OF = {c_type: cls for c_type, cls, _, _ in SCALARS}
SIMPLEST = {"int": "int", "float": "float", "ldouble": "long double"}
ATTRS = [
    ("", ANY, BOTH),
    ("packed", ANY, BOTH),
    ("aligned(2)", ANY, BOTH),
    ("aligned(8)", ANY, BOTH),
    ("aligned(16)", ANY, BOTH),
    ("aligned(32)", ANY, BOTH),
    ("ms_struct", X86, BOTH),
    ("gcc_struct", X86, BOTH),
]
FLAGS = [
    ("-fshort-enums", ANY, BOTH),
    ("-funsigned-char", ANY, BOTH),
    ("-fsigned-char", ANY, BOTH),
    ("-fshort-wchar", ANY, BOTH),
    ("-fpack-struct=1", ANY, BOTH),
    ("-fpack-struct=2", ANY, BOTH),
    ("-fpack-struct=4", ANY, BOTH),
    ("-mlong-double-64", X86, BOTH),
    ("-mlong-double-128", "x86_64-*-linux-* x86_64-*-windows-* i686-*", BOTH),
    ("-malign-double", "i686-*", BOTH),
    ("-freg-struct-return", "i686-*", BOTH),
    ("-fpcc-struct-return", "i686-*", BOTH),
    ("-funsigned-bitfields", ANY, "gcc"),
    ("-fsigned-bitfields", ANY, "gcc"),
    ("-msseregparm", "i686-*", "gcc"),
    ("-mabi=ms", "x86_64-*", "gcc"),
    ("-mabi=sysv", "x86_64-*", "gcc"),
    ("-m96bit-long-double", "i686-*", "gcc"),
    ("-m128bit-long-double", "i686-*", "gcc"),
]
BITFIELDS = [
    ("int", (7, 9, 15, 20), ANY, BOTH),
    ("signed", (7, 9, 15, 20), ANY, BOTH),
    ("unsigned", (7, 9, 15, 20), ANY, BOTH),
    ("char", (7, 8), ANY, BOTH),
    ("signed char", (7, 8), ANY, BOTH),
    ("unsigned char", (7, 8), ANY, BOTH),
    ("short", (7, 9, 15), ANY, BOTH),
    ("long", (7, 20, 31), ANY, BOTH),
    ("long long", (7, 20, 33, 40), ANY, BOTH),
]
ZERO_WIDTH = [("int", ANY, BOTH), ("char", ANY, BOTH), ("long long", ANY, BOTH)]
CONVENTIONS = [
    ("c", ANY, BOTH),
    ("c", ANY, BOTH),
    ("ms_abi", "x86_64-*", BOTH),
    ("sysv_abi", "x86_64-*", BOTH),
    ("vectorcall", X86, "clang"),
    ("stdcall", "i686-*", BOTH),
    ("fastcall", "i686-*", BOTH),
    ("regparm(1)", "i686-*", BOTH),
    ("regparm(3)", "i686-*", BOTH),
    ("aarch64_vector_pcs", "aarch64-*", BOTH),
    ('pcs("aapcs")', "armv7-*", BOTH),
    ('pcs("aapcs-vfp")', "armv7-*", BOTH),
    ("preserve_most", "x86_64-*", "clang"),
    ("preserve_all", "x86_64-*", "clang"),
    ("preserve_none", "x86_64-*", BOTH),
    ("regcall", "x86_64-*", "clang"),
    ("swiftcall", "x86_64-*", "clang"),
    ("thiscall", "i686-*", BOTH),
    ("sseregparm", "i686-*", "gcc"),
    ("force_align_arg_pointer", "i686-*", BOTH),
    ("aarch64_sve_pcs", "aarch64-*-linux-*", "clang"),
]
CALL_LEGS = ("native-slate", "slate-native", "slate-slate")
SLATE_CALLEE = ("native-slate", "slate-slate")
MUST_REJECT = {
    "aarch64_vector_pcs": SLATE_CALLEE,
    "aarch64_sve_pcs": SLATE_CALLEE,
    "preserve_most": SLATE_CALLEE,
    "preserve_all": SLATE_CALLEE,
    "preserve_none": CALL_LEGS,
    "regcall": CALL_LEGS,
    "swiftcall": CALL_LEGS,
}


class Rejected(RuntimeError):
    pass


class Variant(NamedTuple):
    convention: str = "c"
    cflags: str = ""
    reject: str = ""
    attrs: tuple = ()
    reject_legs: tuple = ()


def tcl_list(text):
    items, i = [], 0
    while i < len(text):
        if text[i].isspace():
            i += 1
        elif text[i] == "{":
            depth, j = 1, i + 1
            while depth:
                depth += {"{": 1, "}": -1}.get(text[j], 0)
                j += 1
            items.append(text[i + 1 : j - 1])
            i = j
        elif text[i] == '"':
            j = i + 1
            while text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            items.append(text[i + 1 : j].replace('\\"', '"'))
            i = j + 1
        else:
            j = i
            while j < len(text) and not text[j].isspace():
                j += 1
            items.append(text[i:j])
            i = j
    return items


def selects(selector, target):
    words = [word for item in tcl_list(selector) for word in tcl_list(item)]
    if words[:1] == ["target"]:
        words = words[1:]
    return any(fnmatch.fnmatchcase(target, word) for word in words)


def directives(path):
    found = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if match := DIRECTIVE.match(line):
            name, rest = match.groups()
            if name not in DIRECTIVES:
                raise SystemExit(f"{path}:{number}: unknown directive {name}")
            found.append((name, tcl_list(rest)))
    return found


def variants(path, target, flavor=None):
    base, flag_sets, conventions, reject, attrs = [], [""], ["c"], "", []
    for name, words in directives(path) if path else ():
        if name == "dg-slate-compiler":
            if flavor and flavor not in words:
                return None
            continue
        if name == "dg-slate-attr":
            if len(words) not in (2, 3):
                raise SystemExit(
                    f"{path}: expected dg-slate-attr NAME ATTRS [selector]"
                )
            if len(words) == 2 or selects(words[2], target):
                attrs.append((words[0], words[1]))
            continue
        value, selector = words[0] if words else "", words[1] if len(words) > 1 else ""
        if name == "dg-skip-if":
            if selects(selector, target):
                return None
            continue
        if selector and not selects(selector, target):
            continue
        if name == "dg-do" and value != "run":
            raise SystemExit(f"{path}: only dg-do run is supported")
        if name in ("dg-options", "dg-additional-options"):
            base.append(value)
        elif name == "dg-slate-flag-sets":
            flag_sets = tcl_list(value)
        elif name == "dg-slate-conventions":
            conventions = tcl_list(value)
        elif name == "dg-slate-reject":
            reject = value
    return [
        Variant(
            convention, " ".join(filter(None, [*base, flags])), reject, tuple(attrs)
        )
        for convention in conventions
        for flags in flag_sets
    ]


def variant_name(test, index, variant):
    if index == 0 and variant == Variant(reject=variant.reject, attrs=variant.attrs):
        return test
    slug = re.sub(r"\W+", "_", variant.convention).strip("_")
    return f"{test}__{slug}__{index}"


def with_attrs(text, attrs):
    grouped = {}
    for name, attr in attrs:
        grouped.setdefault(name, []).append(attr)
    for name, values in grouped.items():
        attr = ", ".join(values)
        text, count = re.subn(
            rf"\b(struct|union|enum) {re.escape(name)}\b(?=\s*\{{)",
            lambda m: f"{m[1]} __attribute__(({attr})) {name}",
            text,
        )
        if not count:
            updated = with_convention(text, [name], attr)
            if updated == text:
                raise SystemExit(f"dg-slate-attr: no generated declaration for {name}")
            text = updated
    return text


def with_convention(text, functions, convention):
    if convention == "c":
        return text
    for function in functions:
        text = re.sub(
            rf"^(?=[^\s#].*\b{re.escape(function)}\()",
            f"__attribute__(({convention})) ",
            text,
            flags=re.M,
        )
    return text


def access(var, member):
    return member.replace("$", var) if "$" in member else f"{var}.{member}"


def literal(cls, value):
    return {"bool": f"!!{value}", "ptr": f"(void *)(__UINTPTR_TYPE__){value}"}.get(cls, str(value))


def initialize(var, fields, base):
    # gcc reads a braced _Complex initializer as the real part only
    # and a vector lane cannot be designated
    if any("$" in field or cls == "lane" for field, cls in fields):
        stores = [
            f"{access(var, f)} = {literal(cls, base + i)};" for i, (f, cls) in enumerate(fields)
        ]
        return [f"T {var} = {{0}};", *stores]
    values = ", ".join(
        f".{field} = {literal(cls, base + i)}" for i, (field, cls) in enumerate(fields)
    )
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
    text = (
        manifest.read_text()
        .replace(
            f'[package]\nname = "{project.name}"', f'[package]\nname = "{package}"', 1
        )
        .replace(f".package.{project.name}]", f".package.{package}]")
    )
    for crate in crates:
        text = text.replace(f'path = "{crate.name}"', f'path = "{shared / crate.name}"')
        shutil.rmtree(crate)
    manifest.write_text(text)


def pressure(case, path, variant):
    fields = next(
        words[0] for name, words in directives(path) if name == "dg-slate-fields"
    ).split()
    layout = " ".join(
        line for line in path.read_text().splitlines() if not DIRECTIVE.match(line)
    ).strip()
    counts = [
        (0, 0),
        *((i, 0) for i in range(4, 10)),
        *((0, i) for i in range(5, 10)),
        (5, 7),
        (6, 8),
        (8, 8),
    ]
    fields = [(field, "lane" if "[" in field else "int") for field in fields]
    write_shape(case, layout, fields, variant, counts)


def write_probe(case, path, variant):
    body = "\n".join(
        line for line in path.read_text().splitlines() if not DIRECTIVE.match(line)
    )
    conv = "" if variant.convention == "c" else f"__attribute__(({variant.convention}))"
    header = f"#define ABI_CONV {conv}\n"
    for side in ("caller", "callee", "layout"):
        macro = f"ABI_{side.upper()}"
        target = case / f"{side}.c"
        if re.search(rf"\b{macro}\b", body):
            text = f"#define {macro} 1\n{header}{body}\n"
            text = with_attrs(text, variant.attrs)
            write_if_changed(target, text.encode())
        else:
            target.unlink(missing_ok=True)


def pick(rng, pool, target, flavor):
    return rng.choice(
        [item for item in pool if selects(item[-2], target) and flavor in item[-1].split()]
    )


def fuzz_field(rng, target, flavor):
    form = rng.choice(
        ["scalar"] * 4 + ["array", "bits", "bits", "enum", "nested", "empty", "zero"]
    )
    if form == "empty":
        return dict(form=form)
    if form == "nested":
        return dict(
            form=form, types=[pick(rng, SCALARS, target, flavor)[0] for _ in range(2)]
        )
    if form == "bits":
        members = []
        for _ in range(rng.choice([1, 1, 2, 3])):
            base, widths, _, _ = pick(rng, BITFIELDS, target, flavor)
            members.append([base, rng.choice(widths)])
        zero = None
        if rng.random() < 0.4:
            zero = [rng.randrange(len(members)), pick(rng, ZERO_WIDTH, target, flavor)[0]]
        return dict(form=form, members=members, zero=zero)
    if form == "enum":
        return dict(form=form)
    return dict(form=form, type=pick(rng, SCALARS, target, flavor)[0])


def native_flavor(args):
    if args.cc and "gcc" in Path(shlex.split(args.cc)[0]).name:
        return "gcc"
    return "clang"


def fuzz_spec(seed, index, target, flavor):
    rng = random.Random(f"{seed}-{index}")
    kind = rng.choice(["struct", "struct", "union"])
    fields = [fuzz_field(rng, target, flavor) for _ in range(rng.randint(1, 3))]
    named = any(field["form"] not in ("empty", "zero") for field in fields)
    if kind == "struct" and named and rng.random() < 0.2:
        fields.append(dict(form="flex", type=pick(rng, SCALARS, target, flavor)[0]))
    attr = pick(rng, ATTRS, target, flavor)[0]
    flags = pick(rng, FLAGS, target, flavor)[0] if rng.random() < 0.5 else ""
    convention = pick(rng, CONVENTIONS, target, flavor)[0]
    scalars = rng.choice([(0, 0), (1, 0), (0, 1), (2, 0), (1, 1), (0, 2)])
    return dict(
        kind=kind,
        fields=fields,
        attr=attr,
        flags=flags,
        convention=convention,
        scalars=list(scalars),
    )


def render_field(field, name):
    form = field["form"]
    if form == "nested":
        body = " ".join(f"{c_type} {name}{i};" for i, c_type in enumerate(field["types"]))
        members = [(f"{name}.{name}{i}", CLASS_OF[t]) for i, t in enumerate(field["types"])]
        pieces = sorted({cls for _, cls in members})
        return f"struct {{ {body} }} {name}", members, f"{{{','.join(pieces)}}}"
    if form == "bits":
        members = field["members"]
        names = [name] if len(members) == 1 else [f"{name}{i}" for i in range(len(members))]
        decls = [f"{base} {n} : {width}" for n, (base, width) in zip(names, members)]
        piece = "bits" if len(members) == 1 else "bits+"
        if field["zero"]:
            index, base = field["zero"]
            decls.insert(index, f"{base} : 0")
            piece += ":0"
        return "; ".join(decls), [(n, "bits") for n in names], piece
    if form == "enum":
        return f"enum {{ {name}_lo, {name}_hi = 255 }} {name}", [(name, "enum")], "enum"
    if form == "empty":
        return f"struct {{}} {name}", [(f"&{name}", "offset")], "{}"
    c_type, cls = field["type"], CLASS_OF[field["type"]]
    if form in ("zero", "flex"):
        bound = "0" if form == "zero" else ""
        return f"{c_type} {name}[{bound}]", [(f"&{name}", "offset")], f"{cls}[{bound or '*'}]"
    if form == "array":
        return f"{c_type} {name}[2]", [(f"{name}[0]", cls), (f"{name}[1]", cls)], f"{cls}[]"
    return f"{c_type} {name}", [(name, cls)], cls


def render(spec):
    decls, members, pieces = [], [], set()
    for i, field in enumerate(spec["fields"]):
        decl, accessors, piece = render_field(field, "abcd"[i])
        decls.append(decl + ";")
        if spec["kind"] == "struct":
            members += accessors
        elif not i:
            # union bit-fields overlap, so only the first is initialized
            members += accessors[:1] if field["form"] == "bits" else accessors
        pieces.add(piece)
    shape = f"{spec['kind']}({','.join(sorted(pieces))})"
    if spec["attr"]:
        shape += f"+{spec['attr'].split('(')[0]}"
    layout = f"{spec['kind']} {{ {' '.join(decls)} }}"
    attrs = (("T", spec["attr"]),) if spec["attr"] else ()
    reject_legs = MUST_REJECT.get(spec["convention"], ())
    reject = "unsupported convention" if reject_legs else ""
    variant = Variant(spec["convention"], spec["flags"], reject, attrs, reject_legs)
    # a flexible array member cannot be passed by value, so only its layout is checked
    flex = any(field["form"] == "flex" for field in spec["fields"])
    return layout, members, shape, variant, [] if flex else [tuple(spec["scalars"])]


def write_shape(case, layout, fields, variant, counts):
    attrs = [attr for name, attr in variant.attrs if name == "T"]
    if attrs:
        if not re.match(r"^(struct|union|enum)\b", layout):
            raise SystemExit("dg-slate-attr T requires a record or enum")
        kind, rest = layout.split(maxsplit=1)
        layout = f"{kind} __attribute__(({', '.join(attrs)})) {rest}"
    # a pointer cannot be set to -1 for the byte mask, so only its offset is checked
    offsets = [f"&{field}" if cls == "ptr" else field for field, cls in fields]
    fields = [(field, cls) for field, cls in fields if cls != "offset"]
    common = f"typedef {layout} T;\nvoid probe(unsigned, unsigned, unsigned);\n"
    caller, callee, calls = [common], [common], []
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
            + [access("x", f) for f, _ in fields]
            + ["tail"]
        )
        expected = [*values, *(literal(cls, 21 + i) for i, (_, cls) in enumerate(fields)), "99"]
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
        for i, (field, cls) in enumerate(fields):
            calls.append(
                f"        probe({fn}, {len(observed) + i}, {access('y', field)} == {literal(cls, 41 + i)});"
            )
        calls.append("    }")
    caller.extend(["void do_test(void) {", *calls, "}"])
    functions = [f"test{fn}" for fn in range(len(counts))]
    for side, lines in (("caller", caller), ("callee", callee)):
        if not counts:
            (case / f"{side}.c").unlink(missing_ok=True)
            continue
        text = with_convention("\n".join(lines) + "\n", functions, variant.convention)
        text = with_attrs(text, [(n, a) for n, a in variant.attrs if n != "T"])
        write_if_changed(case / f"{side}.c", text.encode())
    write_layout(case, f"typedef {layout} T;\n", [("T", offsets)], masks=True)


def generated_layout(case, text, attrs):
    types = []
    end = 0
    for match in re.finditer(
        r"^typedef (struct|union|enum) (\w+) \{(.*?)^\} \2;", text, re.M | re.S
    ):
        kind, name, body = match.groups()
        fields = [] if kind == "enum" else re.findall(r"(\w+)(?:\[\d+\])*;", body)
        types.append((name, fields))
        end = match.end()
    if not types:
        (case / "layout.c").unlink(missing_ok=True)
        return
    names = {name for name, _ in types}
    prefix = with_attrs(text[:end], [(n, a) for n, a in attrs if n in names])
    write_layout(case, prefix, types)


def write_layout(case, prefix, types, masks=False):
    lines = [
        prefix,
        "void layout_value(const char *, unsigned);",
        "void layout_clear(void *, unsigned);",
        "void do_test(void) {",
    ]
    for name, fields in types:
        # address differences also exercise the emitted Rust layout after sema folds sizeof
        lines += [
            "    {",
            f"        {name} items[2];",
            f"        struct {{ char pad; {name} item; }} gap;",
            f'        layout_value("sizeof({name})", sizeof({name}));',
            f'        layout_value("alignof({name})", _Alignof({name}));',
            f'        layout_value("stride({name})", (char *)&items[1] - (char *)&items[0]);',
            f'        layout_value("placement({name})", (char *)&gap.item - (char *)&gap);',
        ]
        if fields:
            lines.append(f"        {name} x;")
        for field in fields:
            member = access("x", field)
            if field.startswith("&"):
                lines.append(
                    f'        layout_value("offsetof({name}, {field[1:]})", (char *)&x.{field[1:]} - (char *)&x);'
                )
            elif masks:
                # bit-fields and vector elements have no address
                lines += [
                    "        layout_clear(&x, sizeof x);",
                    f"        {member} = -1;",
                    "        for (unsigned i = 0; i < sizeof x; ++i)",
                    f'            layout_value("{member}", ((unsigned char *)&x)[i]);',
                    f'        layout_value("{member} < 0", {member} < 0);',
                ]
            else:
                lines.append(
                    f'        layout_value("offsetof({name}, {field})", (char *)&{member} - (char *)&x);'
                )
        lines.append("    }")
    lines.append("}")
    write_if_changed(case / "layout.c", ("\n".join(lines) + "\n").encode())


def run(log, command, *, timeout=120):
    print("$", shlex.join(map(str, command)), file=log, flush=True)
    result = subprocess.run(
        command, stdout=subprocess.PIPE, stderr=log, timeout=timeout
    )
    if result.returncode:
        log.buffer.write(result.stdout)
        raise RuntimeError(f"{command[0]} exited {result.returncode}")
    return result.stdout


def expand(work, test, path, args, write, repro):
    runs = variants(path, args.target, native_flavor(args))
    for index, variant in enumerate(runs or [None]):
        name = variant_name(test, index, variant) if variant else test
        case = work / name
        case.mkdir(exist_ok=True)
        VARIANTS[case] = variant
        CLASSES[case] = test
        REPROS[case] = repro
        if variant:
            write(case, variant)
        yield case


def prepare(case, spec, repro):
    case.mkdir(exist_ok=True)
    layout, members, shape, variant, counts = render(spec)
    VARIANTS[case] = variant
    CLASSES[case] = shape
    REPROS[case] = repro
    write_if_changed(case / "spec.json", (json.dumps(spec) + "\n").encode())
    write_shape(case, layout, members, variant, counts)
    return case


def generate(work, tests, args):
    if tests == ["fuzz"]:
        indices = [args.case] if args.case is not None else range(args.count)
        for index in indices:
            repro = ["--tests", "fuzz", "--seed", args.seed, "--case", index]
            spec = fuzz_spec(args.seed, index, args.target, native_flavor(args))
            yield prepare(work / f"fuzz-{args.seed}-{index}", spec, repro)
        return
    if tests == ["probes"]:
        for probe in args.probes.split(","):
            path = PROBES[probe]
            yield from expand(
                work,
                probe,
                path,
                args,
                lambda case, variant: write_probe(case, path, variant),
                ["--tests", "probes", "--probes", probe],
            )
        return
    if tests == ["pressure"]:
        for shape in args.shapes.split(","):
            path = SHAPES[shape]
            yield from expand(
                work,
                shape,
                path,
                args,
                lambda case, variant: pressure(case, path, variant),
                ["--tests", "pressure", "--shapes", shape],
            )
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
    files = {path.name.split(".")[0]: path for path in kdl}
    for name in sorted(names if tests == ["all"] else tests):
        path = files.get(name)
        source = path.read_text() if path else ""
        functions = re.findall(r'^\s*fn\s+"([^"]+)"', source, re.M)

        def write(case, variant):
            for side in ("caller", "callee"):
                found = list(sources.glob(f"{name}_conv_c_repr_c_cc_{side}*.c"))
                if len(found) != 1:
                    (case / f"{side}.c").unlink(missing_ok=True)
                else:
                    text = found[0].read_text()
                    if side == "caller":
                        generated_layout(case, text, variant.attrs)
                    text = with_attrs(text, variant.attrs)
                    text = with_convention(text, functions, variant.convention)
                    write_if_changed(case / f"{side}.c", text.encode())

        yield from expand(work, name, path, args, write, ["--tests", name])


def is_darwin(target):
    return target.endswith("-apple-darwin")


def data_home():
    return Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")


def darwin_sdk(target):
    if root := os.environ.get("SDKROOT"):
        return Path(root)
    return data_home() / "slate/sysroots" / target / "SDK"


def setup_darling(target):
    sdk = darwin_sdk(target)
    if not (sdk / "usr/lib/libSystem.tbd").is_file():
        raise SystemExit(f"no macOS SDK at {sdk}, see docs/src/setup.md")
    if not shutil.which("darling"):
        raise SystemExit("darling is not on PATH, see docs/src/setup.md")
    triple = target.replace("-", "_")
    os.environ.update(SDKROOT=str(sdk), LC_ALL="C")
    os.environ.setdefault(f"CC_{triple}", os.environ.get("SLATE_RAW_CLANG", "clang"))
    os.environ.setdefault(f"AR_{triple}", "llvm-ar")
    if target.startswith("aarch64-"):
        status = json.loads(
            subprocess.run(
                ["darling", "status", "--json"], capture_output=True, check=True
            ).stdout
        )
        roots = [Path(status["darling"]["install_prefix"]).parent, Path.home() / ".local/opt", Path("/opt")]
        loaders = [root / "darling-arm64/libexec/darling/bin/mldr" for root in roots]
        loader = next((path for path in loaders if path.is_file()), None)
        if "DARLING_EMULATOR_ARM64_LOADER" not in os.environ:
            if not loader:
                raise SystemExit("no arm64 Darling loader, see docs/src/setup.md")
            os.environ["DARLING_EMULATOR_ARM64_LOADER"] = str(loader)
        os.environ.setdefault(
            "DARLING_EMULATOR_ARM64",
            os.environ.get("SLATE_DARLING_QEMU", "/usr/bin/qemu-aarch64 -L /usr/aarch64-linux-gnu"),
        )
    # concurrent first launches race to initialize the prefix
    subprocess.run(["darling", "shell", "/usr/bin/true"], check=True, timeout=300)


def execute(log, args, exe):
    if args.runner or not is_darwin(args.target):
        return run(log, [*shlex.split(args.runner), exe], timeout=15)
    # killing the host launcher can leave the guest running, so the guest times itself out
    guest = "alarm shift; exec {$ARGV[0]} @ARGV or die $!"
    path = f"/Volumes/SystemRoot{exe.resolve()}"
    return run(log, ["darling", "shell", "/usr/bin/perl", "-e", guest, "15", path], timeout=60)


def cc_cmd(args, case=None, native=True):
    base = shlex.split(args.cc) if args.cc else ["clang", f"--target={args.target}"]
    if native and is_darwin(args.target) and not args.cc:
        # match slate's unversioned Darwin triple, clang infers the SDK version otherwise
        base = [
            os.environ.get("SLATE_RAW_CLANG", "clang"),
            *base[1:],
            "-fuse-ld=lld",
            # the long double shims reference compiler-rt builtins that a cross clang lacks
            "-Wl,-dead_strip",
            "-Wno-unused-command-line-argument",
            "-mmacosx-version-min=10.4",
            "-isysroot",
            str(darwin_sdk(args.target)),
        ]
    extra = VARIANTS[case].cflags if case else ""
    return [*base, *shlex.split(args.cflags), *shlex.split(extra)]


def translate(case, side, args, log):
    target = args.target
    source = case / f"{side}.c"
    project = case / side
    database = case / f"{side}.json"
    cc = cc_cmd(args, case, native=False)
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
    log.flush()
    start = log.tell()
    failure = None
    try:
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
    except RuntimeError as error:
        failure = error
    log.flush()
    with open(log.name) as output:
        output.seek(start)
        text = output.read()
    (case / f"{side}.slate.log").write_text(text)
    if failure:
        if "unsupported" in text and "panicked" not in text:
            raise Rejected(side) from failure
        raise failure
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
        release = build / target / "release"
        os.link(release / built, case / archive)
        # each case is its own package, so its staticlib (~23 MB) is never reused
        shutil.rmtree(release / "build" / package, ignore_errors=True)
        for output in [*release.glob(f"lib{package}.*"), *release.glob(f"{package}.*")]:
            output.unlink()
    return case / archive


def case_key(case, args):
    return digest(
        stamp(SLATE),
        Path(__file__).read_bytes(),
        config(args),
        VARIANTS[case],
        args.tests in PROBED,
        HARNESS.read_bytes(),
        SHIM.read_bytes(),
        SHIM_HEADER.read_bytes(),
        *(
            (case / f"{side}.c").read_bytes()
            for side in ("caller", "callee", "layout")
            if (case / f"{side}.c").exists()
        ),
    )


def config(args):
    return shlex.join(
        [args.target, *cc_cmd(args), args.linker or "", args.libs, args.runner]
    )


def check(case, args):
    if VARIANTS[case] is None:
        return {"native": "skipped"}
    pair = all((case / name).is_file() for name in ("caller.c", "callee.c"))
    if not pair and not (case / "layout.c").is_file():
        return {"native": "no C pair"}
    key = case_key(case, args)
    cached = case / "result.json"
    if cached.is_file():
        stored = json.loads(cached.read_text())
        if stored["key"] == key:
            return stored["results"]
    cached.unlink(missing_ok=True)
    for trace in [*case.glob("*.trace"), *case.glob("*.slate.log")]:
        trace.unlink()
    with (case / "build.log").open("w") as log:
        results = compare(case, args, log)
    cached.write_text(json.dumps({"key": key, "results": results}) + "\n")
    if not set(results.values()) - OK:
        for archive in [*case.glob("lib*.a"), *case.glob("*.lib")]:
            archive.unlink()
    return results


def compare(case, args, log):
    cc = cc_cmd(args, case)
    linker = shlex.split(args.linker) if args.linker else cc
    reject = VARIANTS[case].reject
    objects = {}
    results = {}
    rejected = set()
    baselines = {}
    legs = dict(LEGS)
    if (case / "layout.c").is_file():
        legs = {
            "layout-native": ("layout.o",),
            "native": LEGS["native"],
            "layout-slate": ("liblayout.a",),
            **LEGS,
        }
        if not (case / "caller.c").is_file():
            legs = {"layout-native": ("layout.o",), "layout-slate": ("liblayout.a",)}
    for name, pair in legs.items():
        if name == "layout-slate" and args.tests == "fuzz" and abi_changes(VARIANTS[case]):
            sensitive = flag_sensitive(case, args, log, objects)
            results["sensitivity"] = "sensitive" if sensitive else "insensitive"
            if not sensitive and not reject:
                break
        stage = "compile"
        try:
            for item in ("harness.o", "shim.o", *pair):
                if item in objects:
                    continue
                objects[item] = None
                if item == "shim.o":
                    unflagged = [flag for flag in cc if not WHOLE_TU_ABI.fullmatch(flag)]
                    run(log, [*unflagged, "-O2", "-c", SHIM, "-o", case / item])
                    objects[item] = case / item
                elif item.endswith(".o"):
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
            if rejected & set(pair):
                results[name] = "rejected"
                continue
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
                    objects["shim.o"],
                    *(objects[item] for item in pair),
                    *shlex.split(args.libs),
                    "-o",
                    exe,
                ],
            )
            stage = "run"
            trace = execute(log, args, exe)
            (case / f"{name}.trace").write_bytes(trace)
            if name in ("layout-native", "native"):
                if not trace:
                    raise RuntimeError("empty native trace")
                if name == "native" and args.tests in PROBED and not probes_pass(trace):
                    raise RuntimeError("native probe failed")
                baselines[name] = trace
            baseline = baselines["layout-native" if name.startswith("layout") else "native"]
            results[name] = "pass" if trace == baseline else "mismatch"
            must_reject = VARIANTS[case].reject_legs or CALL_LEGS
            if reject and name in must_reject and results[name] == "pass":
                results[name] = "accepted"
        except Rejected as error:
            print(f"slate rejected {error}", file=log, flush=True)
            rejected |= {item for item in pair if objects.get(item, 0) is None}
            results[name] = "rejected"
        except (RuntimeError, subprocess.TimeoutExpired) as error:
            print(error, file=log, flush=True)
            results[name] = stage
            if name == "native":
                break
        if name.startswith("layout-") and results[name] != "pass":
            break
    return results


def probes_pass(trace):
    return all(line.endswith(b" 1") for line in trace.splitlines())


def abi_changes(variant):
    return variant.cflags or variant.convention != "c"


def flag_sensitive(case, args, log, objects):
    unflagged_cc = cc_cmd(args)
    linker = shlex.split(args.linker) if args.linker else cc_cmd(args, case)
    convention = f"__attribute__(({VARIANTS[case].convention})) "
    try:
        for leg, side in (("native", "callee"), ("layout-native", "layout")):
            if not (case / f"{side}.c").is_file():
                continue
            plain = case / f"{side}-unflagged.c"
            plain.write_text((case / f"{side}.c").read_text().replace(convention, ""))
            unflagged = case / f"{side}-unflagged.o"
            run(log, [*unflagged_cc, "-O2", "-c", plain, "-o", unflagged])
            linked = [objects["caller.o"], unflagged] if side == "callee" else [unflagged]
            exe = case / f"{leg}-unflagged"
            run(
                log,
                [*linker, objects["harness.o"], objects["shim.o"], *linked, *shlex.split(args.libs), "-o", exe],
            )
            trace = execute(log, args, exe)
            if trace != (case / f"{leg}.trace").read_bytes():
                return True
    except (RuntimeError, subprocess.TimeoutExpired) as error:
        print(error, file=log, flush=True)
        return True
    return False


def repro(case, args):
    command = ["python3", "tools/fuzz/abi-cafe.py", *map(str, REPROS[case])]
    command += ["--target", args.target]
    for option, default in (
        ("values", "graffiti"),
        ("cc", None),
        ("cflags", ""),
        ("linker", None),
        ("libs", LIBS),
        ("runner", ""),
    ):
        if getattr(args, option) != default:
            command += [f"--{option}", getattr(args, option)]
    return shlex.join(command)


def declaration(case):
    source = case / "caller.c" if (case / "caller.c").is_file() else case / "layout.c"
    return source.read_text().splitlines()[0]


def failing_leg(results):
    if results.get("native", results.get("layout-native")) != "pass":
        return None
    return next(
        (leg for leg in SLATE_LEGS if results.get(leg, "pass") not in OK),
        None,
    )


FIELD_STEPS = [
    ("array to scalar", lambda f: {**f, "form": "scalar"} if f["form"] == "array" else None),
    (
        "simplest type in class",
        lambda f: {**f, "type": SIMPLEST.get(CLASS_OF[f["type"]], f["type"])}
        if "type" in f
        else None,
    ),
    (
        "simplest member types",
        lambda f: {**f, "types": [SIMPLEST.get(CLASS_OF[t], t) for t in f["types"]]}
        if "types" in f
        else None,
    ),
    ("one member", lambda f: {**f, "types": f["types"][:1]} if "types" in f else None),
    ("drop zero-width bit-field", lambda f: {**f, "zero": None} if f.get("zero") else None),
    (
        "one bit-field",
        lambda f: {**f, "members": f["members"][:1], "zero": f["zero"] and [0, f["zero"][1]]}
        if "members" in f
        else None,
    ),
    (
        "unsigned bit-fields",
        lambda f: {**f, "members": [["unsigned", w] for _, w in f["members"]]}
        if "members" in f
        else None,
    ),
]


def reduce_case(work, case, args):
    spec = json.loads((case / "spec.json").read_text())
    results = check(case, args)
    leg = failing_leg(results)
    if not leg:
        raise SystemExit(f"{case.name} does not fail a slate leg: {results}")
    wanted = (leg, results[leg])
    print(f"reducing {case.name}: {leg} {results[leg]}", flush=True)
    trials, reduced = [], case

    def attempt(label, candidate):
        nonlocal spec, reduced
        if candidate is None or candidate == spec:
            return
        trial = prepare(work / f"{case.name}-r{len(trials) + 1}", candidate, REPROS[case])
        trials.append(trial)
        outcome = check(trial, args)
        found = failing_leg(outcome)
        kept = found is not None and (found, outcome[found]) == wanted
        print(f"  {'keep' if kept else 'undo'} {label}: {outcome}", flush=True)
        if kept:
            spec, reduced = candidate, trial

    def with_field(index, field):
        if field is None:
            return None
        return {**spec, "fields": [*spec["fields"][:index], field, *spec["fields"][index + 1 :]]}

    attempt("drop flags", {**spec, "flags": ""})
    attempt("convention c", {**spec, "convention": "c"})
    attempt("drop scalar args", {**spec, "scalars": [0, 0]})
    for index in reversed(range(len(spec["fields"]))):
        if len(spec["fields"]) > 1:
            fields = spec["fields"][:index] + spec["fields"][index + 1 :]
            attempt(f"drop field {'abc'[index]}", {**spec, "fields": fields})
    for index in range(len(spec["fields"])):
        for label, step in FIELD_STEPS:
            attempt(f"field {'abc'[index]}: {label}", with_field(index, step(spec["fields"][index])))
    attempt("drop attribute", {**spec, "attr": ""})
    if not args.keep:
        for trial in trials:
            if trial != reduced:
                shutil.rmtree(trial)
    fixture = write_fixture(reduced, spec, args.target, f"abi_cafe_{case.name.replace('-', '_')}")
    layout = declaration(reduced)
    print(f"reduced {case.name} -> {reduced.name} ({len(trials)} trials)")
    print(f"  {layout}")
    print(f"  convention {spec['convention']}, flags {spec['flags'] or 'none'}, scalars {spec['scalars']}")
    print(f"  fixture skeleton: {fixture}")


PLATFORMS = {
    "x86_64-unknown-linux-gnu": "linux",
    "i686-unknown-linux-gnu": "linux-i686",
    "aarch64-unknown-linux-gnu": "linux-aarch64",
    "armv7-unknown-linux-gnueabihf": "linux-armv7",
    "x86_64-pc-windows-msvc": "windows",
    "i686-pc-windows-msvc": "windows-i686",
    "x86_64-apple-darwin": "darwin",
    "aarch64-apple-darwin": "darwin-aarch64",
}


def print_value(side, expr, cls):
    if cls in ("float", "ldouble", "f16"):
        return f'    printf("{side} {expr} %.17g\\n", (double)({expr}));'
    if cls == "ptr":
        expr = f"(__UINTPTR_TYPE__)({expr})"
    return f'    printf("{side} {expr} %lld\\n", (long long)({expr}));'


def write_fixture(case, spec, target, name):
    layout, members, _, variant, _ = render(spec)
    ints, floats = spec["scalars"]
    members = [(field, cls) for field, cls in members if cls != "offset"]
    if spec["attr"]:
        kind, rest = layout.split(maxsplit=1)
        layout = f"{kind} __attribute__(({spec['attr']})) {rest}"
    params = [f"long i{i}" for i in range(ints)] + [f"double f{i}" for i in range(floats)]
    signature = "T test0(" + ", ".join([*params, "T x", "int tail"]) + ")"
    header = f"typedef {layout} T;\n\n{signature};\n"
    callee = ["#include <stdio.h>", "", f'#include "{name}.h"', "", signature + " {"]
    for param in params:
        kind, var = param.split()
        callee.append(print_value("callee", var, "float" if kind == "double" else "int"))
    callee += [print_value("callee", f"x.{field}", cls) for field, cls in members]
    callee.append(print_value("callee", "tail", "int"))
    callee += ["    " + line for line in initialize("result", members, 41)]
    callee += ["    return result;", "}"]
    arguments = ", ".join([*(str(i + 1) for i in range(len(params))), "x", "99"])
    caller = ["#include <stdio.h>", "", f'#include "{name}.h"', "", "int caller_main(void) {"]
    caller += ["    " + line for line in initialize("x", members, 21)]
    caller.append(f"    T y = test0({arguments});")
    caller += [print_value("caller", f"y.{field}", cls) for field, cls in members]
    caller += ["    return 0;", "}"]
    config = {"platforms": [PLATFORMS.get(target, target)]}
    if spec["flags"]:
        config["args"] = shlex.split(spec["flags"])
    fixture = case / "fixture" / name
    shutil.rmtree(fixture.parent, ignore_errors=True)
    fixture.mkdir(parents=True)
    files = {
        f"{name}.h": header,
        "callee.c": "\n".join(callee) + "\n",
        "caller.c": "\n".join(caller) + "\n",
        "bidirectional.json": json.dumps(config) + "\n",
    }
    for file, text in files.items():
        functions = [] if file == "bidirectional.json" else ["test0"]
        (fixture / file).write_text(with_convention(text, functions, variant.convention))
    return fixture


def triage(work, report, args):
    groups = {}
    for name, results in report.items():
        case = work / name
        variant = VARIANTS.get(case)
        leg = failing_leg(results) if variant else None
        if not leg:
            continue
        toolchain = {f"unsupported compiler flag `{flag}` ignored" for flag in shlex.split(args.cc or "")}
        warned = any(
            "⚠" in line and not any(ignored in line for ignored in toolchain)
            for path in case.glob("*.slate.log")
            for line in path.read_text().splitlines()
        )
        flags = " ".join(filter(None, [args.cflags, variant.cflags]))
        if results[leg] == "mismatch":
            default = (
                not flags
                and variant.convention == "c"
                and args.target.startswith(("x86_64-", "aarch64-"))
            )
            priority = 3 if warned else 1 if default else 2
            symptom = "wrong values despite a warning" if warned else "wrong values, no diagnostic"
        elif results[leg] == "accepted":
            priority, symptom = 2, "accepted, slate should reject"
        else:
            priority, symptom = 2, f"{results[leg]} failed"
        fields = dict(
            target=args.target,
            flag=flags,
            convention=variant.convention,
            leg=leg,
            kind="layout" if leg.startswith("layout") else "call",
            shape="any" if results[leg] == "accepted" else CLASSES[case],
            compiler=native_flavor(args),
        )
        key = digest(*(v for k, v in fields.items() if k != "compiler" or v != "clang"))
        group = groups.setdefault(
            key, dict(key=key, priority=priority, symptom=symptom, **fields, cases=[])
        )
        group["priority"] = min(group["priority"], priority)
        group["cases"].append(name)
        group.setdefault("repro", repro(case, args))
        group.setdefault("results", results)
        group.setdefault("layout", declaration(case))
    return sorted(groups.values(), key=lambda group: (group["priority"], group["key"]))


def bead_text(group, work):
    extras = [group["flag"], group["convention"] if group["convention"] != "c" else ""]
    qualifiers = " ".join(filter(None, [group["kind"], *extras]))
    title = (
        f"abi-cafe {group['target']} {group['compiler']} {group['shape']} {qualifiers}: "
        f"{group['symptom']} ({group['leg']})"
    )
    cases = ", ".join(group["cases"][:5]) + (" ..." if len(group["cases"]) > 5 else "")
    warned = " Raise to P2 if Rust can express the ABI." if group["priority"] == 3 else ""
    body = f"""abi-cafe-key: {group['key']}

Found by tools/fuzz/abi-cafe.py. Target {group['target']}, native {group['compiler']} \
({group['compiler']} flavor), flags {group['flag'] or 'none'}, \
convention {group['convention']}, first failing leg {group['leg']} ({group['kind']}), \
shape class {group['shape']}.

Triage: {group['symptom']}, P{group['priority']} per the {EPIC} rules.{warned}

Type: `{group['layout']}`
Results: {json.dumps(group['results'])}
Cases ({len(group['cases'])}): {cases}

Repro (artifacts under {work.relative_to(WORKSPACE)}/{group['cases'][0]}/):

    {group['repro']}
"""
    return title, body


def file_beads(groups, work):
    for group in groups:
        found = subprocess.run(
            ["bd", "list", "--all", "--desc-contains", f"abi-cafe-key: {group['key']}", "--json"],
            cwd=WORKSPACE,
            capture_output=True,
            text=True,
            check=True,
        )
        if existing := json.loads(found.stdout or "[]"):
            group["bead"] = existing[0]["id"]
            continue
        title, body = bead_text(group, work)
        created = subprocess.run(
            ["bd", "create", "--parent", TARGET_BEADS.get(group["target"], EPIC), "-t", "bug", "-p", str(group["priority"])]
            + ["--title", title, "--body-file", "-", "--silent"],
            cwd=WORKSPACE,
            input=body,
            capture_output=True,
            text=True,
            check=True,
        )
        group["bead"] = created.stdout.strip()
        group["new"] = True


def main():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--tests",
        default=DEFAULTS,
        help="comma-separated names or all, custom (the --add-tests suite), pressure, probes or fuzz",
    )
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--count", type=int, default=40)
    parser.add_argument("--case", type=int, help="run one fuzz case of --seed")
    parser.add_argument("--file-beads", action="store_true")
    parser.add_argument("--reduce", action="store_true", help="shrink one failing fuzz case")
    parser.add_argument("--keep", action="store_true", help="keep every --reduce trial")
    parser.add_argument("--shapes", default=",".join(SHAPES))
    parser.add_argument("--probes", default=",".join(PROBES))
    parser.add_argument("--values", default="graffiti")
    parser.add_argument("--add-tests", type=Path, default=CUSTOM)
    parser.add_argument("--target", default="x86_64-unknown-linux-gnu")
    parser.add_argument("--cc")
    parser.add_argument("--cflags", default="")
    parser.add_argument("--linker")
    parser.add_argument("--libs", default=LIBS)
    parser.add_argument("--runner", default="")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    args = parser.parse_args()
    tests = list(dict.fromkeys(args.tests.split(",")))
    if tests == ["custom"]:
        tests = sorted(path.name.split(".")[0] for path in args.add_tests.glob("*.kdl"))
    if args.tests == "pressure" and not set(args.shapes.split(",")) <= SHAPES.keys():
        parser.error("invalid shape")
    if args.tests == "probes" and not set(args.probes.split(",")) <= PROBES.keys():
        parser.error("invalid probe")
    if any(not t.replace("_", "").replace("-", "").isalnum() for t in tests):
        parser.error("invalid test name")
    if is_darwin(args.target) and not args.runner:
        setup_darling(args.target)
    # the long double shims call native code, and i686 -mregparm differs between compilers
    if args.target == "i686-unknown-linux-gnu":
        compiler = shlex.split(args.cc)[0] if args.cc else "clang"
        os.environ.setdefault("CC_i686_unknown_linux_gnu", compiler)
    ROOT.mkdir(parents=True, exist_ok=True)
    work = ROOT / f"{args.target}-{digest(config(args), args.values)[:8]}"
    work.mkdir(exist_ok=True)
    print(work, flush=True)
    if args.reduce:
        if tests != ["fuzz"] or args.case is None:
            parser.error("--reduce needs --tests fuzz --case N")
        reduce_case(work, next(generate(work, tests, args)), args)
        return 0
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
    groups = triage(work, report, args)
    if args.file_beads:
        file_beads(groups, work)
    for group in groups:
        title, _ = bead_text(group, work)
        bead = group.get("bead", "unfiled")
        status = f"{bead} (new)" if group.get("new") else bead
        print(f"P{group['priority']} {title} [{len(group['cases'])} cases] {status}")
    (work / "triage.json").write_text(json.dumps(groups, indent=2) + "\n")
    return int(not report or any(set(row.values()) - OK for row in report.values()))


if __name__ == "__main__":
    raise SystemExit(main())
