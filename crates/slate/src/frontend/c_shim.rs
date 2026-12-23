use crate::backend::build_script::Step;
use crate::backend::c_emit::{
    self as c, Expr, Field, Function, Param, Prototype, Stmt, Type, Unit,
};
use crate::backend::rust_ast::{self, Attr, Cfg, ExternDecl, FnDef, FnParam, Item, Program};
use std::collections::BTreeSet;

fn c_type_for_tag(tag: &str) -> Type {
    if let Some(inner) = tag.strip_prefix('p') {
        return match inner {
            "i8" | "u8" => Type::Named("char").pointer(),
            "x" => Type::Named("void").pointer(),
            "f80" => Type::Named("long double").pointer(),
            other => c_type_for_tag(other).pointer(),
        };
    }
    Type::Named(match tag {
        "i8" => "signed char",
        "u8" => "unsigned char",
        "i16" => "short",
        "u16" => "unsigned short",
        "i32" => "int",
        "u32" => "unsigned int",
        "i64" => "long long",
        "u64" => "unsigned long long",
        "i128" => "__int128",
        "u128" => "unsigned __int128",
        "isize" => "long",
        "usize" => "size_t",
        "f32" => "float",
        "f64" => "double",
        "bool" => "_Bool",
        "c" => "char",
        "v" => "void",
        "ld" => "double",
        "f80" => "__slate_f80",
        "cf80" => "__slate_cf80",
        "lq" => "__float128",
        tag if is_aggregate_tag(tag) || is_x87_record_tag(tag) => {
            return Type::Struct(format!("__slate_{tag}"));
        }
        _ => return Type::Named("void").pointer(),
    })
}

fn split_tags(tags: &str) -> impl Iterator<Item = &str> {
    tags.split('_').map(|tag| match tag {
        "s80" => "f80",
        "rs80" => "rf80",
        tag => tag,
    })
}

fn is_aggregate_tag(tag: &str) -> bool {
    memory_aggregate(tag).is_some() || classified_aggregate(tag).is_some()
}

// a 16-byte record with a long double: memory or st(0) in C, two integer registers in rust
fn is_x87_record_tag(tag: &str) -> bool {
    tag.strip_prefix("s80a")
        .or_else(|| tag.strip_prefix("u80a"))
        .is_some_and(|align| matches!(align, "1" | "2" | "4" | "8" | "16"))
}

fn needs_native_conversion(tag: &str) -> bool {
    matches!(tag, "f80" | "cf80") || is_x87_record_tag(tag)
}

fn to_native(tag: &str, value: Expr) -> Expr {
    if needs_native_conversion(tag) {
        Expr::call(format!("__slate_{tag}_load"), vec![value])
    } else {
        value
    }
}

fn from_native(tag: &str, value: Expr) -> Expr {
    if needs_native_conversion(tag) {
        Expr::call(format!("__slate_{tag}_store"), vec![value])
    } else {
        value
    }
}

fn memory_aggregate(tag: &str) -> Option<(u64, u64)> {
    let rest = tag.strip_prefix('m')?;
    let (size, align) = match rest.split_once('a') {
        Some((size, align)) => (size.parse().ok()?, align.parse().ok()?),
        None => (rest.parse().ok()?, 16),
    };
    (u64::is_power_of_two(align) && size % align == 0).then_some((size, align))
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum SysvChunk {
    Int(u64),
    F32,
    F32Pair,
    F64,
}

fn classified_aggregate(tag: &str) -> Option<(Vec<SysvChunk>, u64)> {
    let rest = tag.strip_prefix('c')?;
    let (chunk_str, align_str) = rest.split_once('a')?;
    let align: u64 = align_str.parse().ok()?;
    if !u64::is_power_of_two(align) {
        return None;
    }
    let mut bytes = chunk_str.as_bytes();
    let mut chunks = Vec::new();
    while !bytes.is_empty() {
        let chunk = match bytes[0] {
            b'i' => {
                let len = *bytes.get(1)?;
                if !(b'1'..=b'8').contains(&len) {
                    return None;
                }
                bytes = &bytes[2..];
                SysvChunk::Int(u64::from(len - b'0'))
            }
            b'f' => {
                bytes = &bytes[1..];
                SysvChunk::F32
            }
            b'p' => {
                bytes = &bytes[1..];
                SysvChunk::F32Pair
            }
            b'd' => {
                bytes = &bytes[1..];
                SysvChunk::F64
            }
            _ => return None,
        };
        chunks.push(chunk);
    }
    if !(1..=2).contains(&chunks.len()) {
        return None;
    }
    Some((chunks, align))
}

fn packed_aggregate_align(tag: &str) -> Option<u64> {
    let (chunks, align) = classified_aggregate(tag)?;
    let floats = chunks
        .iter()
        .any(|chunk| !matches!(chunk, SysvChunk::Int(_)));
    (floats && align < 4).then_some(align)
}

fn aggregate_fields(tag: &str) -> Option<Vec<Field>> {
    if memory_aggregate(tag) == Some((0, 1)) {
        return Some(Vec::new());
    }
    if let Some((size, align)) = memory_aggregate(tag) {
        return Some(vec![Field {
            align: Some(align),
            ty: Type::Named("unsigned char"),
            name: "v".into(),
            len: Some(size),
        }]);
    }
    let (chunks, align) = classified_aggregate(tag)?;
    let needs_second_align =
        chunks.len() == 2 && chunks[0] == SysvChunk::F32 && chunks[1] != SysvChunk::F64;
    Some(
        chunks
            .into_iter()
            .enumerate()
            .map(|(index, chunk)| {
                let field_align = if index == 0 {
                    packed_aggregate_align(tag).is_none().then_some(align)
                } else if needs_second_align {
                    Some(8)
                } else {
                    None
                };
                let (ty, len) = match chunk {
                    SysvChunk::Int(size) => (Type::Named("unsigned char"), Some(size)),
                    SysvChunk::F32 => (Type::Named("float"), None),
                    SysvChunk::F32Pair => (Type::Named("float"), Some(2)),
                    SysvChunk::F64 => (Type::Named("double"), None),
                };
                Field {
                    align: field_align,
                    ty,
                    name: format!("v{index}"),
                    len,
                }
            })
            .collect(),
    )
}

fn native_c_type(tag: &str) -> Type {
    match tag {
        "f80" | "ld" => Type::Named("long double"),
        "pf80" => Type::Named("long double").pointer(),
        "cf80" => Type::Named("_Complex long double"),
        "pcf80" => Type::Named("_Complex long double").pointer(),
        tag if is_x87_record_tag(tag) => Type::Struct(format!("__slate_native_{tag}")),
        _ => c_type_for_tag(tag),
    }
}

fn arg(index: usize) -> Expr {
    Expr::name(format!("_{index}"))
}

fn named_params(types: impl IntoIterator<Item = Type>) -> impl Iterator<Item = Param> {
    types
        .into_iter()
        .enumerate()
        .map(|(index, ty)| Param::new(ty, format!("_{index}")))
}

fn function_pointer_param() -> Param {
    Param::new(Type::Named("void").pointer(), "_f")
}

fn call_through_f(ret: Type, params: Vec<Type>, variadic: bool, args: Vec<Expr>) -> Expr {
    let ty = Type::FnPtr {
        ret: Box::new(ret),
        params,
        variadic,
    };
    Expr::call_expr(Expr::cast(ty, Expr::name("_f")), args)
}

fn result(ret: &Type, call: Expr) -> Stmt {
    if ret.is_void() {
        Stmt::Expr(call)
    } else {
        Stmt::Return(call)
    }
}

fn render_variadic_trampoline(name: &str) -> Option<Vec<c::Item>> {
    let (fixed, variadic) = name.strip_prefix("__slate_vcall__")?.split_once("__")?;
    let mut fixed = split_tags(fixed);
    let ret = c_type_for_tag(fixed.next()?.strip_prefix('r')?);
    let fixed = fixed.map(c_type_for_tag).collect::<Vec<_>>();
    let variadic = split_tags(variadic).collect::<Vec<_>>();
    let params = std::iter::once(function_pointer_param())
        .chain(named_params(
            fixed
                .iter()
                .cloned()
                .chain(variadic.iter().map(|tag| c_type_for_tag(tag))),
        ))
        .collect();
    let args = (0..fixed.len())
        .map(arg)
        .chain(variadic.iter().enumerate().map(|(j, tag)| {
            let i = fixed.len() + j;
            match *tag {
                "cf80" => arg(i),
                tag => to_native(tag, arg(i)),
            }
        }))
        .collect();
    let call = call_through_f(ret.clone(), fixed, true, args);
    Some(vec![c::Item::Function(Function {
        prefix: Some(SHIM_PREFIX),
        body: vec![result(&ret, call)],
        ret,
        name: name.to_string(),
        params,
        variadic: false,
    })])
}

fn render_indirect_trampoline(name: &str) -> Option<Vec<c::Item>> {
    let rest = name.strip_prefix("__slate_icall__")?;
    let (fixed, variadic) = match rest.split_once("__") {
        Some((fixed, variadic)) => (fixed, Some(variadic)),
        None => (rest, None),
    };
    let mut fixed = split_tags(fixed);
    let ret_tag = fixed.next()?.strip_prefix('r')?;
    let fixed = fixed.collect::<Vec<_>>();
    let native_params = fixed.iter().map(|tag| native_c_type(tag)).collect();
    let tags = fixed
        .into_iter()
        .chain(
            variadic
                .into_iter()
                .flat_map(split_tags)
                .filter(|tag| !tag.is_empty()),
        )
        .collect::<Vec<_>>();
    let params = std::iter::once(function_pointer_param())
        .chain(named_params(tags.iter().map(|tag| c_type_for_tag(tag))))
        .collect();
    let args = tags
        .iter()
        .enumerate()
        .map(|(i, tag)| to_native(tag, arg(i)))
        .collect();
    let call = call_through_f(
        native_c_type(ret_tag),
        native_params,
        variadic.is_some(),
        args,
    );
    let body = match ret_tag {
        "v" => Stmt::Expr(call),
        tag => Stmt::Return(from_native(tag, call)),
    };
    Some(vec![c::Item::Function(Function {
        prefix: Some(SHIM_PREFIX),
        ret: c_type_for_tag(ret_tag),
        name: name.to_string(),
        params,
        variadic: false,
        body: vec![body],
    })])
}

fn va_start_args(fixed: usize) -> Vec<Expr> {
    match fixed.checked_sub(1) {
        Some(last) => vec![Expr::name("_ap"), arg(last)],
        None => vec![Expr::name("_ap")],
    }
}

fn render_variadic_export(name: &str) -> Option<Vec<c::Item>> {
    let (entry, tags) = name.strip_prefix("__slate_ldv__")?.rsplit_once("__")?;
    let mut tags = split_tags(tags);
    let ret_tag = tags.next()?.strip_prefix('r')?;
    let fixed = tags.collect::<Vec<_>>();
    let rust_ret = c_type_for_tag(ret_tag);
    let prototype = Prototype {
        prefix: Some(CDECL_PREFIX),
        ret: rust_ret.clone(),
        name: name.to_string(),
        params: fixed
            .iter()
            .map(|tag| c_type_for_tag(tag))
            .chain([Type::Named("va_list")])
            .collect(),
        variadic: false,
        asm_label: None,
    };
    let args = fixed
        .iter()
        .enumerate()
        .map(|(i, tag)| from_native(tag, arg(i)))
        .chain([Expr::name("_ap")])
        .collect();
    let call = Expr::call(name, args);
    let mut body = vec![
        Stmt::decl(Type::Named("va_list"), "_ap", None),
        Stmt::Expr(Expr::call("va_start", va_start_args(fixed.len()))),
    ];
    let returned = match ret_tag {
        "v" => {
            body.push(Stmt::Expr(call));
            None
        }
        _ => {
            body.push(Stmt::decl(rust_ret, "_r", Some(call)));
            Some(to_native(ret_tag, Expr::name("_r")))
        }
    };
    body.push(Stmt::Expr(Expr::call("va_end", vec![Expr::name("_ap")])));
    body.extend(returned.map(Stmt::Return));
    Some(vec![
        c::Item::Prototype(prototype),
        c::Item::Function(Function {
            prefix: None,
            ret: native_c_type(ret_tag),
            name: entry.to_string(),
            params: named_params(fixed.iter().map(|tag| native_c_type(tag))).collect(),
            variadic: true,
            body,
        }),
    ])
}

fn render_trampoline(name: &str) -> Option<Vec<c::Item>> {
    if name.starts_with("__slate_ldv__") {
        return render_variadic_export(name);
    }
    if name.starts_with("__slate_vcall__") {
        return render_variadic_trampoline(name);
    }
    if name.starts_with("__slate_icall__") {
        return render_indirect_trampoline(name);
    }
    if name.starts_with("__slate_ldfp_") {
        return None;
    }
    let exported = name
        .strip_prefix("__slate_ld__")
        .and_then(|rest| rest.rsplit_once("__"));
    let (callee, tags) = match exported {
        Some(split) => split,
        None => name.strip_prefix("__slate_")?.rsplit_once("__")?,
    };
    let exported_callee = exported.map(|(callee, _)| callee);
    let callback_callee = callee.strip_prefix("cb_").filter(|_| exported.is_none());
    let native_entry = callback_callee.is_some() || exported_callee.is_some();
    let tags: Vec<&str> = split_tags(tags).collect();
    let (ret_tag, arg_tags) = match tags.first() {
        Some(tag) if tag.starts_with('r') && tag.len() > 1 => (&tag[1..], &tags[1..]),
        _ => ("i32", &tags[..]),
    };
    let entry_type = |tag: &str| {
        if native_entry && needs_native_conversion(tag) {
            native_c_type(tag)
        } else {
            c_type_for_tag(tag)
        }
    };
    let args = arg_tags
        .iter()
        .enumerate()
        .map(|(i, tag)| match *tag {
            tag if native_entry && needs_native_conversion(tag) => from_native(tag, arg(i)),
            "pcf80" => Expr::call("__slate_cf80_load", vec![Expr::deref(arg(i))]),
            "ld" => Expr::cast(Type::Named("long double"), arg(i)),
            tag => to_native(tag, arg(i)),
        })
        .collect();
    let undeclared = !native_entry && header_for_shim_name(name).is_none();
    let (entry, target) = match (exported_callee, callback_callee) {
        (Some(exported), _) => (exported.to_string(), name.to_string()),
        (None, Some(callback)) => (name.to_string(), callback.to_string()),
        (None, None) if undeclared => (name.to_string(), format!("__slate_extern_{callee}")),
        (None, None) => (name.to_string(), callee.to_string()),
    };
    let call = Expr::call(target.clone(), args);
    let body = match ret_tag {
        "v" => Stmt::Expr(call),
        tag if native_entry => Stmt::Return(to_native(tag, call)),
        tag => Stmt::Return(from_native(tag, call)),
    };
    let prototype = if native_entry {
        Some(Prototype {
            prefix: Some(CDECL_PREFIX),
            ret: c_type_for_tag(ret_tag),
            name: target,
            params: arg_tags.iter().map(|tag| c_type_for_tag(tag)).collect(),
            variadic: false,
            asm_label: None,
        })
    } else if undeclared {
        Some(Prototype {
            prefix: None,
            ret: native_c_type(ret_tag),
            name: target,
            params: arg_tags.iter().map(|tag| native_c_type(tag)).collect(),
            variadic: false,
            asm_label: Some(callee.to_string()),
        })
    } else {
        None
    };
    let function = Function {
        prefix: (!native_entry).then_some(SHIM_PREFIX),
        ret: entry_type(ret_tag),
        name: entry,
        params: named_params(arg_tags.iter().map(|tag| entry_type(tag))).collect(),
        variadic: false,
        body: vec![body],
    };
    Some(
        prototype
            .map(c::Item::Prototype)
            .into_iter()
            .chain([c::Item::Function(function)])
            .collect(),
    )
}

const SHIM_PREFIX: &str = "SLATE_SHIM";
const CDECL_PREFIX: &str = "SLATE_CDECL";
// weak, so two translated static libraries can link into one program
const SHIM_LINKAGE: &str = "\
#ifdef __i386__
#define SLATE_CDECL __attribute__((regparm(0)))
#else
#define SLATE_CDECL
#endif
#ifdef _WIN32
#define SLATE_SHIM SLATE_CDECL
#else
#define SLATE_SHIM __attribute__((weak, visibility(\"hidden\"))) SLATE_CDECL
#endif
";
const SYMBOL_MACROS: &str = "\
#define __SLATE_STRING_(text) #text
#define __SLATE_STRING(text) __SLATE_STRING_(text)
#define __SLATE_SYMBOL(name) __SLATE_STRING(__USER_LABEL_PREFIX__) name
";
pub(crate) const F80_SHIMS: &str = include_str!("./shims/long_double.c");
pub(crate) const FENV_SHIMS: &str = include_str!("./shims/fenv.c");

// rustc applies -Zregparm to every extern "C" signature except a variadic one
pub(crate) fn exempt_shims_from_regparm(items: &mut Vec<Item>) {
    let mut entries = Vec::new();
    for item in items.iter_mut() {
        match item {
            Item::InlineMod { items, .. } => exempt_shims_from_regparm(items),
            Item::ExternBlock { abi, decls } if abi != "llvm-intrinsic" => {
                for decl in decls {
                    if let ExternDecl::Fn(shim) = decl
                        && shim.name.starts_with("__slate_")
                        && !shim.name.starts_with("__slate_ldfp_")
                    {
                        shim.variadic = true;
                    }
                }
            }
            Item::Fn(definition) => entries.extend(variadic_entry(definition).map(Item::Fn)),
            _ => {}
        }
    }
    items.extend(entries);
}

fn variadic_entry(definition: &mut FnDef) -> Option<FnDef> {
    let export = definition
        .attrs
        .iter()
        .position(|attr| matches!(attr, Attr::ExportName(name) if is_shim_entry(name)))?;
    let export = definition.attrs.remove(export);
    let mut params = definition.params.clone();
    let args = params
        .iter_mut()
        .map(|param| {
            param.mutable = false;
            rust_ast::Expr::var(param.name.as_str().into())
        })
        .collect();
    params.push(FnParam {
        comments: Vec::new(),
        name: "_".into(),
        mutable: false,
        ty: rust_ast::Type::Variadic,
        spelling: Default::default(),
    });
    let call = rust_ast::Expr::Call {
        func: Box::new(rust_ast::Expr::var(definition.name.as_str().into())),
        args,
        binding: crate::function_identity::CallBinding::Generated,
        unsafe_: rust_ast::Unsafe(definition.unsafe_),
    };
    Some(FnDef {
        comments: Vec::new(),
        attrs: vec![export],
        vis: rust_ast::Visibility::Private,
        unsafe_: true,
        abi: definition.abi,
        name: format!("__slate_entry_{}", definition.name),
        params,
        ret: definition.ret.clone(),
        ret_spelling: Default::default(),
        noreturn: definition.noreturn,
        body: vec![rust_ast::Stmt::Return(Some(call))],
    })
}

fn is_shim_entry(name: &str) -> bool {
    name.starts_with("__slate_ld__") || name.starts_with("__slate_ldv__")
}

pub fn collect_program_shim_names(program: &Program) -> Vec<(String, Option<Cfg>)> {
    let mut names = Vec::new();
    collect_item_shim_names(&program.items, None, &mut names);
    names
}

fn collect_item_shim_names(
    items: &[Item],
    gate: Option<&Cfg>,
    names: &mut Vec<(String, Option<Cfg>)>,
) {
    for item in items {
        match item {
            Item::Cfg { cfg, item } => {
                let nested = match gate {
                    Some(outer) => Cfg::All(vec![outer.clone(), cfg.clone()]),
                    None => cfg.clone(),
                };
                collect_item_shim_names(std::slice::from_ref(item), Some(&nested), names);
            }
            Item::InlineMod { items, .. } => collect_item_shim_names(items, gate, names),
            Item::ExternBlock { abi, .. } if abi == "llvm-intrinsic" => {}
            Item::ExternBlock { decls, .. } => {
                names.extend(decls.iter().filter_map(|decl| match decl {
                    ExternDecl::Fn(shim) => Some((shim.name.clone(), gate.cloned())),
                    ExternDecl::Static { .. } => None,
                }))
            }
            Item::Fn(definition) => {
                names.extend(definition.attrs.iter().filter_map(|attr| match attr {
                    Attr::ExportName(name) if is_shim_entry(name) => {
                        Some((name.clone(), gate.cloned()))
                    }
                    _ => None,
                }))
            }
            _ => {}
        }
    }
}

// the shims share the layout of long double with the translated code
pub fn long_double_flag(target: &slate_ir::target_info::TargetInfo) -> Option<&'static str> {
    use slate_ir::target_info::TargetFamily;
    let f80 = slate_ir::Type::Numeric(slate_ir::NumericType::Float(slate_ir::FloatType::F80));
    match (target.family, target.storage_of(f80).ok()?.size_bytes) {
        (TargetFamily::X86, 16) => Some("-m128bit-long-double"),
        (TargetFamily::X86_64, 12) => Some("-m96bit-long-double"),
        _ => None,
    }
}

pub const SHIM_CRATE: &str = "slate-long-double";

pub struct ShimTarget {
    pub cfg: Option<Cfg>,
    pub flags: Vec<String>,
}

pub fn shim_build_steps(gates: &[Option<Cfg>], targets: &[ShimTarget]) -> Vec<Step> {
    const SOURCE: &str = "src/slate_long_double.c";
    let mut unique: Vec<Cfg> = Vec::new();
    for gate in gates.iter().flatten() {
        if !unique.contains(gate) {
            unique.push(gate.clone());
        }
    }
    let gate = match <[Cfg; 1]>::try_from(unique) {
        _ if gates.iter().any(Option::is_none) => None,
        Ok([only]) => Some(only),
        Err(unique) => Some(Cfg::Any(unique)),
    };
    let compile = |flags: &[String]| Step::CompileC {
        file: SOURCE.into(),
        library: "slate_long_double".into(),
        flags: flags.to_vec(),
    };
    let when = |cfg: Option<Cfg>, step: Step| match cfg {
        Some(cfg) => Step::When {
            cfg,
            steps: vec![step],
        },
        None => step,
    };
    let rerun = Step::RerunIfChanged(SOURCE.into());
    let steps: Vec<Step> = match targets {
        [] => vec![when(gate, compile(&[]))],
        targets => targets
            .iter()
            .map(|target| {
                let cfg = match (&gate, &target.cfg) {
                    (Some(gate), Some(cfg)) => Some(Cfg::All(vec![gate.clone(), cfg.clone()])),
                    (gate, cfg) => gate.clone().or_else(|| cfg.clone()),
                };
                when(cfg, compile(&target.flags))
            })
            .collect(),
    };
    std::iter::once(rerun).chain(steps).collect()
}

// the shim crate does not see the project's cargo features, so it compiles what any of them needs
pub fn without_features(gate: &Cfg) -> Option<Cfg> {
    fn mentions_feature(cfg: &Cfg) -> bool {
        match cfg {
            Cfg::Flag(_) => false,
            Cfg::Opt { key, .. } => key == "feature",
            Cfg::Not(inner) => mentions_feature(inner),
            Cfg::Any(items) | Cfg::All(items) => items.iter().any(mentions_feature),
        }
    }
    match gate {
        Cfg::All(items) => {
            let kept: Vec<Cfg> = items.iter().filter_map(without_features).collect();
            (!kept.is_empty()).then_some(Cfg::All(kept))
        }
        Cfg::Any(items) => items
            .iter()
            .map(without_features)
            .collect::<Option<Vec<_>>>()
            .map(Cfg::Any),
        gate => (!mentions_feature(gate)).then(|| gate.clone()),
    }
}

fn header_for_shim_name(name: &str) -> Option<&'static str> {
    let rest = name.strip_prefix("__slate_")?;
    let callee = rest.rsplit_once("__").map_or(rest, |(callee, _)| callee);
    let callee = callee.strip_prefix("cb_").unwrap_or(callee);
    crate::function_identity::Known::from_symbol(callee)
        .map(crate::function_identity::Known::header)
}

pub fn render_shim_c_source_for_names(names: &BTreeSet<String>) -> String {
    let headers = names
        .iter()
        .filter_map(|name| header_for_shim_name(name))
        .filter(|header| !header.starts_with("bits/"))
        .collect::<BTreeSet<_>>();
    let mut unit = Unit::default();
    unit.push(c::Item::Define("_GNU_SOURCE"));
    unit.extend(headers.into_iter().map(c::Item::Include));
    unit.push(c::Item::Raw(SHIM_LINKAGE));
    if names.iter().any(|name| {
        !name.starts_with("__slate_intrinsic_") && name.contains("f80")
            || name.contains("s80")
            || name.contains("u80a")
            || name.starts_with("__slate_f128_")
            || name.starts_with("__slate_ldv__")
    }) {
        unit.push(c::Item::Raw(F80_SHIMS));
    }
    if names.iter().any(|name| name.starts_with("__slate_fenv_")) {
        unit.push(c::Item::Raw(FENV_SHIMS));
    }
    let aggregates = names
        .iter()
        .flat_map(|name| name.split('_'))
        .map(|tag| tag.strip_prefix('r').unwrap_or(tag))
        .filter(|tag| is_aggregate_tag(tag))
        .collect::<BTreeSet<_>>();
    unit.extend(aggregates.into_iter().filter_map(|tag| {
        Some(c::Item::Struct {
            tag: format!("__slate_{tag}"),
            fields: aggregate_fields(tag)?,
            packed_align: packed_aggregate_align(tag),
        })
    }));
    let trampolines = names
        .iter()
        .filter(|name| !name.starts_with("__slate_fenv_"))
        .filter_map(|name| render_trampoline(name))
        .flatten()
        .collect::<Vec<_>>();
    if trampolines
        .iter()
        .any(|item| matches!(item, c::Item::Prototype(prototype) if prototype.asm_label.is_some()))
    {
        unit.push(c::Item::Raw(SYMBOL_MACROS));
    }
    unit.extend(trampolines);
    unit.to_string()
}
