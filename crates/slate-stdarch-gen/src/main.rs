use std::collections::BTreeMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

use syn::punctuated::Punctuated;
use syn::{
    Attribute, Expr, FnArg, GenericParam, Item, ItemFn, Lit, LitInt, Meta, PointerMutability,
    ReturnType, Token, Type, Visibility,
};

const OUT: &str = "crates/slate-analysis/src/stdarch/table.rs";

const FEATURES: &[(&str, &str)] = &[
    ("faminmax", "Faminmax"),
    ("movrs_target_feature", "MovrsTargetFeature"),
    ("simd_x86_clflushopt", "SimdX86Clflushopt"),
    ("stdarch_aarch32_crc32", "StdarchAarch32Crc32"),
    ("stdarch_aarch64_rand", "StdarchAarch64Rand"),
    ("stdarch_arm_dsp", "StdarchArmDsp"),
    ("stdarch_arm_hints", "StdarchArmHints"),
    ("stdarch_arm_sat", "StdarchArmSat"),
    ("stdarch_neon_f16", "StdarchNeonF16"),
    ("stdarch_neon_fcma", "StdarchNeonFcma"),
    ("stdarch_neon_feat_lrcpc3", "StdarchNeonFeatLrcpc3"),
    ("stdarch_neon_feat_lut", "StdarchNeonFeatLut"),
    ("stdarch_neon_fp8", "StdarchNeonFp8"),
    ("stdarch_neon_ftts", "StdarchNeonFtts"),
    ("stdarch_neon_i8mm", "StdarchNeonI8mm"),
    ("stdarch_neon_sm4", "StdarchNeonSm4"),
    ("stdarch_x86_avx512_bf16", "StdarchX86Avx512Bf16"),
    ("stdarch_x86_avx512_f16", "StdarchX86Avx512F16"),
    (
        "stdarch_x86_avx512_vl_u32_to_f32_conversions",
        "StdarchX86Avx512VlU32ToF32Conversions",
    ),
    (
        "stdarch_x86_avx512vp2intersect",
        "StdarchX86Avx512vp2intersect",
    ),
    ("stdarch_x86_rtm", "StdarchX86Rtm"),
];

const ARM_NEON_FEATURE: &str = "stdarch_arm_neon_intrinsics";

const LVALUE_MACROS: &[&str] = &["_MM_TRANSPOSE4_PS"];

struct Table {
    name: &'static str,
    sources: &'static [&'static str],
    prefixes: &'static [&'static str],
    arm: bool,
}

const TABLES: &[Table] = &[
    Table {
        name: "AARCH64_STDARCH",
        sources: &["aarch64/neon", "arm_shared/neon", "aarch64", "arm_shared"],
        prefixes: &["v", "__"],
        arm: false,
    },
    Table {
        name: "ARM_STDARCH",
        sources: &["arm", "arm_shared/neon", "arm_shared"],
        prefixes: &["v", "__"],
        arm: true,
    },
    Table {
        name: "X86_STDARCH",
        sources: &["x86"],
        prefixes: &["_"],
        arm: false,
    },
    Table {
        name: "X86_64_STDARCH",
        sources: &["x86_64"],
        prefixes: &["_"],
        arm: false,
    },
];

#[derive(Clone)]
struct Row {
    params: Vec<String>,
    ret: String,
    immediates: Vec<String>,
    gate: Option<&'static str>,
    symbol: Option<String>,
}

fn main() {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
    let core_arch = core_arch(&root);
    let mut out = vec!["use super::{Gate, Immediate, Lane, StdarchFn, StdarchType::*};".to_owned()];
    let mut counts = Vec::new();
    for table in TABLES {
        let rows = functions(&core_arch, table);
        counts.push(format!("{} {}", table.name, rows.len()));
        emit(&mut out, table.name, &rows);
        if table.name == "AARCH64_STDARCH" {
            let aliases = aliases(&rows, &["u16", "u8"]);
            counts.push(format!("AARCH64_ALIASES {}", aliases.len()));
            emit(&mut out, "AARCH64_ALIASES", &aliases);
        } else if table.name == "ARM_STDARCH" {
            let aliases = aliases(&rows, &["u16", "u64"]);
            counts.push(format!("ARM_ALIASES {}", aliases.len()));
            emit(&mut out, "ARM_ALIASES", &aliases);
        }
    }
    let path = root.join(OUT);
    fs::write(&path, out.join("\n") + "\n").expect("write table");
    let status = Command::new("rustfmt")
        .args(["--edition", "2024"])
        .arg(&path)
        .status()
        .expect("run rustfmt");
    assert!(status.success(), "rustfmt failed");
    println!("{}", counts.join(", "));
}

fn core_arch(root: &Path) -> PathBuf {
    let output = Command::new("rustc")
        .args(["--print", "sysroot"])
        .current_dir(root)
        .output()
        .expect("run rustc --print sysroot");
    let sysroot = String::from_utf8(output.stdout).expect("utf-8 sysroot");
    PathBuf::from(sysroot.trim()).join("lib/rustlib/src/rust/library/stdarch/crates/core_arch/src")
}

fn functions(core_arch: &Path, table: &Table) -> BTreeMap<String, Row> {
    let mut found = BTreeMap::new();
    for source in table.sources {
        let mut paths: Vec<PathBuf> = fs::read_dir(core_arch.join(source))
            .expect("read stdarch source directory")
            .map(|entry| entry.expect("directory entry").path())
            .filter(|path| path.extension().is_some_and(|ext| ext == "rs"))
            .filter(|path| {
                let name = path.file_name().unwrap().to_string_lossy();
                !name.ends_with("_tests.rs") && name != "test.rs"
            })
            .collect();
        paths.sort();
        for path in paths {
            let text = fs::read_to_string(&path).expect("read stdarch file");
            let file = syn::parse_file(&text)
                .unwrap_or_else(|error| panic!("{}: {error}", path.display()));
            for item in file.items {
                let Item::Fn(function) = item else { continue };
                let name = function.sig.ident.to_string();
                if found.contains_key(&name)
                    || LVALUE_MACROS.contains(&name.as_str())
                    || !table.prefixes.iter().any(|prefix| name.starts_with(prefix))
                {
                    continue;
                }
                if let Some(row) = row(&function, table.arm) {
                    found.insert(name, row);
                }
            }
        }
    }
    found
}

fn row(function: &ItemFn, arm: bool) -> Option<Row> {
    if !matches!(function.vis, Visibility::Public(_)) || excluded(&function.attrs, arm) {
        return None;
    }
    let mut gate = None;
    let mut legacy = Vec::new();
    for attr in &function.attrs {
        if let Some(feature) = unstable_feature(attr, arm)
            && !(arm && feature == ARM_NEON_FEATURE)
        {
            gate = Some(feature);
        }
        if attr.path().is_ident("rustc_legacy_const_generics") {
            let positions = attr
                .parse_args_with(Punctuated::<LitInt, Token![,]>::parse_terminated)
                .ok()?;
            legacy = positions
                .iter()
                .map(|position| position.base10_parse::<usize>())
                .collect::<Result<_, _>>()
                .ok()?;
        }
    }
    let gate = match gate {
        Some(feature) => Some(FEATURES.iter().find(|(name, _)| *name == feature)?.1),
        None => None,
    };
    let mut immediates = Vec::new();
    for (index, param) in function.sig.generics.params.iter().enumerate() {
        let GenericParam::Const(param) = param else {
            return None;
        };
        let lane = match alias(&type_name(&param.ty)?) {
            lane @ ("i32" | "u32" | "u64") => prim(lane)?,
            _ => return None,
        };
        immediates.push(format!(
            "Immediate {{ position: {}, lane: Lane::{lane} }}",
            legacy.get(index)?
        ));
    }
    if immediates.len() != legacy.len() {
        return None;
    }
    let params = function
        .sig
        .inputs
        .iter()
        .map(|input| match input {
            FnArg::Typed(typed) => rust_type(&typed.ty),
            FnArg::Receiver(_) => None,
        })
        .collect::<Option<Vec<_>>>()?;
    let ret = match &function.sig.output {
        ReturnType::Default => "Void".to_owned(),
        ReturnType::Type(_, ty) => rust_type(ty)?,
    };
    Some(Row {
        params,
        ret,
        immediates,
        gate,
        symbol: None,
    })
}

fn excluded(attrs: &[Attribute], arm: bool) -> bool {
    attrs.iter().any(|attr| {
        if !attr.path().is_ident("cfg") {
            return false;
        }
        let Ok(meta) = attr.parse_args::<Meta>() else {
            return false;
        };
        mentions_test(&meta) || (mentions_arm(&meta) && mentions_not(&meta) == arm)
    })
}

fn is_target_arch_arm(meta: &Meta) -> bool {
    let Meta::NameValue(pair) = meta else {
        return false;
    };
    pair.path.is_ident("target_arch")
        && matches!(&pair.value, Expr::Lit(lit) if matches!(&lit.lit, Lit::Str(s) if s.value() == "arm"))
}

fn nested(meta: &Meta) -> Vec<Meta> {
    match meta {
        Meta::List(list) => list
            .parse_args_with(Punctuated::<Meta, Token![,]>::parse_terminated)
            .map(|metas| metas.into_iter().collect())
            .unwrap_or_default(),
        _ => Vec::new(),
    }
}

fn mentions_arm(meta: &Meta) -> bool {
    is_target_arch_arm(meta) || nested(meta).iter().any(mentions_arm)
}

fn mentions_test(meta: &Meta) -> bool {
    meta.path().is_ident("test") || nested(meta).iter().any(mentions_test)
}

fn applies_to(condition: &Meta, arm: bool) -> bool {
    !mentions_arm(condition) || mentions_not(condition) != arm
}

fn mentions_not(meta: &Meta) -> bool {
    meta.path().is_ident("not") || nested(meta).iter().any(mentions_not)
}

fn unstable_feature(attr: &Attribute, arm: bool) -> Option<String> {
    let metas = match attr.path() {
        path if path.is_ident("unstable") => vec![attr.meta.clone()],
        path if path.is_ident("cfg_attr") => {
            let metas: Vec<Meta> = attr
                .parse_args_with(Punctuated::<Meta, Token![,]>::parse_terminated)
                .ok()?
                .into_iter()
                .collect();
            let (condition, rest) = metas.split_first()?;
            if !applies_to(condition, arm) {
                return None;
            }
            rest.to_vec()
        }
        _ => return None,
    };
    metas
        .iter()
        .filter(|meta| meta.path().is_ident("unstable"))
        .flat_map(nested)
        .find_map(|meta| match meta {
            Meta::NameValue(pair) if pair.path.is_ident("feature") => match &pair.value {
                Expr::Lit(lit) => match &lit.lit {
                    Lit::Str(s) => Some(s.value()),
                    _ => None,
                },
                _ => None,
            },
            _ => None,
        })
}

fn type_name(ty: &Type) -> Option<String> {
    match ty {
        Type::Path(path) if path.qself.is_none() && path.path.segments.len() == 1 => {
            let segment = path.path.segments.first()?;
            segment
                .arguments
                .is_none()
                .then(|| segment.ident.to_string())
        }
        _ => None,
    }
}

fn alias(name: &str) -> &str {
    match name {
        "__mmask8" => "u8",
        "__mmask16" => "u16",
        "__mmask32" => "u32",
        "__mmask64" => "u64",
        "_MM_MANTISSA_NORM_ENUM"
        | "_MM_MANTISSA_SIGN_ENUM"
        | "_MM_PERM_ENUM"
        | "_MM_CMPINT_ENUM" => "i32",
        other => other,
    }
}

fn prim(name: &str) -> Option<&'static str> {
    Some(match name {
        "i8" => "I8",
        "i16" => "I16",
        "i32" => "I32",
        "i64" => "I64",
        "u8" | "p8" => "U8",
        "u16" | "p16" => "U16",
        "u32" => "U32",
        "u64" | "p64" => "U64",
        "p128" => "U128",
        "f16" => "F16",
        "f32" => "F32",
        "f64" => "F64",
        _ => return None,
    })
}

fn value_type(ty: &Type) -> Option<String> {
    let spelling = type_name(ty)?;
    let spelling = alias(&spelling);
    if spelling == "bf16" {
        return Some("Scalar(Lane::BF16)".to_owned());
    }
    if let Some(lane) = prim(spelling) {
        return Some(format!("Scalar(Lane::{lane})"));
    }
    if let Some(vector) = neon_vector(spelling).or_else(|| x86_vector(spelling)) {
        return Some(vector);
    }
    None
}

fn neon_vector(spelling: &str) -> Option<String> {
    let body = spelling.strip_suffix("_t")?;
    let (kind, rest) = ["uint", "int", "float", "poly"]
        .into_iter()
        .find_map(|kind| body.strip_prefix(kind).map(|rest| (kind, rest)))?;
    let mut parts = rest.split('x');
    let bits = parts.next()?;
    let lanes = parts.next()?;
    let count = parts.next();
    if parts.next().is_some()
        || !matches!(bits, "8" | "16" | "32" | "64")
        || lanes.is_empty()
        || !lanes.bytes().all(|b| b.is_ascii_digit())
        || count.is_some_and(|count| count.len() != 1 || !count.bytes().all(|b| b.is_ascii_digit()))
    {
        return None;
    }
    let prefix = match kind {
        "int" => "I",
        "uint" | "poly" => "U",
        _ => "F",
    };
    Some(format!(
        "Vector {{ name: \"{spelling}\", element: Lane::{prefix}{bits}, lanes: {lanes}, count: {} }}",
        count.unwrap_or("1")
    ))
}

fn x86_vector(spelling: &str) -> Option<String> {
    let rest = spelling.strip_prefix("__m")?;
    let (width, suffix) = ["128", "256", "512"]
        .into_iter()
        .find_map(|width| rest.strip_prefix(width).map(|suffix| (width, suffix)))?;
    let (element, bits) = match suffix {
        "i" => ("I64", 64),
        "" => ("F32", 32),
        "d" => ("F64", 64),
        "h" => ("F16", 16),
        "bh" => ("BF16", 16),
        _ => return None,
    };
    let lanes = width.parse::<u32>().ok()? / bits;
    Some(format!(
        "Vector {{ name: \"{spelling}\", element: Lane::{element}, lanes: {lanes}, count: 1 }}"
    ))
}

fn rust_type(ty: &Type) -> Option<String> {
    match ty {
        Type::Ptr(pointer) => {
            let mutable = matches!(pointer.mutability, PointerMutability::Mut(_));
            let pointee = value_type(&pointer.elem)?;
            Some(format!(
                "Pointer {{ mutable: {mutable}, pointee: &{pointee} }}"
            ))
        }
        Type::Reference(reference) => {
            let mutable = reference.mutability.is_some();
            let pointee = value_type(&reference.elem)?;
            Some(format!(
                "Reference {{ mutable: {mutable}, pointee: &{pointee} }}"
            ))
        }
        Type::Tuple(tuple) if tuple.elems.is_empty() => Some("Void".to_owned()),
        _ => value_type(ty),
    }
}

fn alias_lanes(element: &str) -> (&'static str, &'static str, &'static str) {
    match element {
        "u16" => ("bf16", "Lane::U16", "Lane::BF16"),
        "u8" => ("mf8", "Lane::U8", "Lane::MF8"),
        _ => ("p64", "Lane::U64", "Lane::U64"),
    }
}

fn alias_stems() -> Vec<String> {
    let mut stems = vec![
        "bsl".to_owned(),
        "bslq".to_owned(),
        "combine".to_owned(),
        "create".to_owned(),
        "get_high".to_owned(),
        "get_low".to_owned(),
    ];
    for n in 1..=4 {
        for q in ["", "q"] {
            for suffix in ["", "_dup", "_lane"] {
                stems.push(format!("ld{n}{q}{suffix}"));
            }
            for suffix in ["", "_lane"] {
                stems.push(format!("st{n}{q}{suffix}"));
            }
        }
    }
    for b in ["", "b", "h", "q"] {
        for lane in ["lane", "laneq"] {
            stems.push(format!("dup{b}_{lane}"));
        }
    }
    for q in ["", "q"] {
        stems.push(format!("ext{q}"));
        stems.push(format!("get{q}_lane"));
        stems.push(format!("set{q}_lane"));
        for lane in ["lane", "laneq"] {
            stems.push(format!("copy{q}_{lane}"));
        }
    }
    stems
}

fn alias_element<'a>(
    stems: &[String],
    name: &str,
    elements: &[&'a str],
) -> Option<(usize, &'a str)> {
    let body = name.strip_prefix('v')?;
    stems.iter().find_map(|stem| {
        let rest = body.strip_prefix(stem.as_str())?.strip_prefix('_')?;
        elements.iter().copied().find_map(|element| {
            let suffix = rest.strip_prefix(element)?;
            (suffix.is_empty() || matches!(suffix, "_x2" | "_x3" | "_x4"))
                .then_some((1 + stem.len() + 1, element))
        })
    })
}

fn aliases(rows: &BTreeMap<String, Row>, elements: &[&str]) -> BTreeMap<String, Row> {
    let stems = alias_stems();
    let mut found = BTreeMap::new();
    for (name, row) in rows {
        let Some((start, element)) = alias_element(&stems, name, elements) else {
            continue;
        };
        let (alias, native, replacement) = alias_lanes(element);
        let renamed = format!(
            "{}{alias}{}",
            &name[..start],
            &name[start + element.len()..]
        );
        if rows.contains_key(&renamed) {
            continue;
        }
        found.insert(
            renamed,
            Row {
                params: row
                    .params
                    .iter()
                    .map(|param| param.replace(native, replacement))
                    .collect(),
                ret: row.ret.replace(native, replacement),
                immediates: row.immediates.clone(),
                gate: row.gate,
                symbol: Some(name.clone()),
            },
        );
    }
    found
}

fn emit(out: &mut Vec<String>, table: &str, rows: &BTreeMap<String, Row>) {
    out.push(String::new());
    out.push(format!("pub(super) static {table}: &[StdarchFn] = &["));
    for (name, row) in rows {
        let gate = match row.gate {
            Some(gate) => format!("Some(Gate::{gate})"),
            None => "None".to_owned(),
        };
        out.push(format!(
            "    StdarchFn {{ name: \"{name}\", symbol: \"{}\", params: &[{}], ret: {}, immediates: &[{}], gate: {gate} }},",
            row.symbol.as_deref().unwrap_or(name),
            row.params.join(", "),
            row.ret,
            row.immediates.join(", "),
        ));
    }
    out.push("];".to_owned());
}
