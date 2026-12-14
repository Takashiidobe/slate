use super::*;
use intrinsics_table::{IntrinsicSignature, StdarchOverride};
use slate_parser::target_info::{LongDoubleFormat, TargetFamily};
use std::hash::{Hash, Hasher};

pub(super) fn builtin_intrinsic(
    module: &ir::Module,
    function: &Span<ir::Function>,
) -> Option<&'static IntrinsicSignature> {
    if function.body.is_some()
        || !module
            .metadata
            .get(&function.id)
            .is_some_and(|entries| entries.iter().any(|(key, _)| key == "c_builtin"))
    {
        return None;
    }
    let explicit = match function.name.as_str() {
        "__builtin___clear_cache" | "__clear_cache" => Some("llvm.clear_cache"),
        "__builtin_fabs" | "__builtin_fabsf" | "__builtin_fabsl" => Some("llvm.fabs"),
        "__builtin_copysign" | "__builtin_copysignf" | "__builtin_copysignl" => {
            Some("llvm.copysign")
        }
        "__builtin_powi" | "__builtin_powif" | "__builtin_powil" => Some("llvm.powi"),
        "__builtin_bswap16" | "__builtin_bswap32" | "__builtin_bswap64" | "__builtin_bswap128" => {
            Some("llvm.bswap")
        }
        "__builtin_frame_address" => Some("llvm.frameaddress"),
        "__builtin_return_address" => Some("llvm.returnaddress"),
        "__builtin_arm_cls" if module.target.family == TargetFamily::Arm32 => Some("llvm.arm.cls"),
        "__builtin_arm_cls64" if module.target.family == TargetFamily::Arm32 => {
            Some("llvm.arm.cls64")
        }
        "__builtin_arm_cls" => Some("llvm.aarch64.cls"),
        "__builtin_arm_cls64" => Some("llvm.aarch64.cls64"),
        "__builtin_arm_rint32x" | "__builtin_arm_rint32xf" => Some("llvm.aarch64.frint32x"),
        "__builtin_arm_rint32z" | "__builtin_arm_rint32zf" => Some("llvm.aarch64.frint32z"),
        "__builtin_arm_rint64x" | "__builtin_arm_rint64xf" => Some("llvm.aarch64.frint64x"),
        "__builtin_arm_rint64z" | "__builtin_arm_rint64zf" => Some("llvm.aarch64.frint64z"),
        "_mm_pause" => Some("llvm.x86.sse2.pause"),
        "_mm_lfence" => Some("llvm.x86.sse2.lfence"),
        "_mm_mfence" => Some("llvm.x86.sse2.mfence"),
        "_mm_sfence" => Some("llvm.x86.sse.sfence"),
        "__builtin_ia32_sqrtss_round_mask" => Some("llvm.x86.avx512.mask.sqrt.ss"),
        "__builtin_ia32_sqrtsd_round_mask" => Some("llvm.x86.avx512.mask.sqrt.sd"),
        "__builtin_ia32_sqrtsh_round_mask" => Some("llvm.x86.avx512fp16.mask.sqrt.sh"),
        "__builtin_ia32_cvtneps2bf16_128_mask" => Some("llvm.x86.avx512bf16.mask.cvtneps2bf16.128"),
        "__builtin_ia32_pmovdb128_mask" => Some("llvm.x86.avx512.mask.pmov.db.128"),
        "__builtin_ia32_pmovdb256_mask" => Some("llvm.x86.avx512.mask.pmov.db.256"),
        "__builtin_ia32_pmovdw128_mask" => Some("llvm.x86.avx512.mask.pmov.dw.128"),
        "__builtin_ia32_pmovqb128_mask" => Some("llvm.x86.avx512.mask.pmov.qb.128"),
        "__builtin_ia32_pmovqb256_mask" => Some("llvm.x86.avx512.mask.pmov.qb.256"),
        "__builtin_ia32_pmovqb512_mask" => Some("llvm.x86.avx512.mask.pmov.qb.512"),
        "__builtin_ia32_pmovqd128_mask" => Some("llvm.x86.avx512.mask.pmov.qd.128"),
        "__builtin_ia32_pmovqw128_mask" => Some("llvm.x86.avx512.mask.pmov.qw.128"),
        "__builtin_ia32_pmovqw256_mask" => Some("llvm.x86.avx512.mask.pmov.qw.256"),
        "__builtin_ia32_pmovwb128_mask" => Some("llvm.x86.avx512.mask.pmov.wb.128"),
        name if name.starts_with("__builtin_ia32_compressstore") => {
            Some("llvm.x86.avx512.mask.compress.store")
        }
        name if name.starts_with("__builtin_ia32_expandload") => {
            Some("llvm.x86.avx512.mask.expand.load")
        }
        name if name.starts_with("__builtin_ia32_compress") && name.ends_with("_mask") => {
            Some("llvm.x86.avx512.mask.compress")
        }
        name if name.starts_with("__builtin_ia32_expand") && name.ends_with("_mask") => {
            Some("llvm.x86.avx512.mask.expand")
        }
        name if module.target.long_double != LongDoubleFormat::Binary128 => match name {
            "__builtin_ceill" => Some("llvm.ceil"),
            "__builtin_floorl" => Some("llvm.floor"),
            "__builtin_truncl" => Some("llvm.trunc"),
            "__builtin_roundl" => Some("llvm.round"),
            "__builtin_rintl" => Some("llvm.rint"),
            "__builtin_nearbyintl" => Some("llvm.nearbyint"),
            _ => None,
        },
        _ => None,
    };
    catalog(module.target.family)
        .chain(
            module
                .target
                .family
                .is_x86()
                .then_some(X86_STDARCH_ONLY_INTRINSICS)
                .into_iter()
                .flatten(),
        )
        .find(|intrinsic| {
            intrinsic.builtins.contains(&function.name.as_str()) || explicit == Some(intrinsic.name)
        })
}

const fn stdarch_only(name: &'static str) -> IntrinsicSignature {
    IntrinsicSignature {
        name,
        builtins: &[],
        overloaded: false,
        ret: None,
        params: None,
        overloaded_positions: None,
    }
}

const X86_STDARCH_ONLY_INTRINSICS: &[IntrinsicSignature] = &[
    stdarch_only("llvm.x86.avx512.mask.compress.store"),
    stdarch_only("llvm.x86.avx512.mask.expand.load"),
];

pub(super) fn named_intrinsic(
    family: TargetFamily,
    name: &str,
) -> Option<&'static IntrinsicSignature> {
    catalog(family).find(|intrinsic| intrinsic.name == name)
}

fn catalog(family: TargetFamily) -> impl Iterator<Item = &'static IntrinsicSignature> {
    let target_intrinsics = match family {
        TargetFamily::X86 | TargetFamily::X86_64 => intrinsics_table::X86_INTRINSICS,
        TargetFamily::AArch64 => intrinsics_table::AARCH64_INTRINSICS,
        TargetFamily::Arm32 => intrinsics_table::ARM_INTRINSICS,
    };
    target_intrinsics
        .iter()
        .chain(intrinsics_table::GENERAL_INTRINSICS)
}

pub(super) fn simd_type(element: rust::Type, lanes: u64) -> Option<rust::Type> {
    if !matches!(
        element,
        rust::Type::Prim(
            Prim::I8
                | Prim::U8
                | Prim::I16
                | Prim::U16
                | Prim::I32
                | Prim::U32
                | Prim::I64
                | Prim::U64
                | Prim::F16
                | Prim::F32
                | Prim::F64
        )
    ) || !matches!(lanes, 1 | 2 | 4 | 8 | 16 | 32 | 64)
    {
        return None;
    }
    Some(rust::Type::Generic {
        name: "core::simd::Simd".into(),
        args: vec![element, rust::Type::Custom(lanes.to_string())],
    })
}

pub(super) fn simd_parts(ty: &rust::Type) -> Option<(&rust::Type, u64)> {
    let rust::Type::Generic { name, args } = ty else {
        return None;
    };
    let [element, rust::Type::Custom(lanes)] = args.as_slice() else {
        return None;
    };
    (name == "core::simd::Simd").then_some((element, lanes.parse().ok()?))
}

fn scalar_type(name: &str) -> Option<rust::Type> {
    let primitive = match name {
        "void" => return Some(rust::Type::Unit),
        "ptr" => {
            return Some(rust::Type::Ptr {
                mutable: true,
                inner: Box::new(rust::Type::Unit),
            });
        }
        "i1" | "bool" => Prim::Bool,
        "i8" => Prim::I8,
        "u8" => Prim::U8,
        "i16" => Prim::I16,
        "u16" => Prim::U16,
        "i32" => Prim::I32,
        "u32" => Prim::U32,
        "i64" => Prim::I64,
        "u64" => Prim::U64,
        "i128" => Prim::I128,
        "u128" => Prim::U128,
        "bfloat" => return Some(rust::Type::BFloat16),
        "half" | "f16" => Prim::F16,
        "float" | "f32" => Prim::F32,
        "double" | "f64" => Prim::F64,
        _ => return None,
    };
    Some(rust::Type::Prim(primitive))
}

fn mangle_llvm_type(ty: &rust::Type) -> Option<String> {
    if let Some((element, lanes)) = simd_parts(ty) {
        return Some(format!("v{lanes}{}", mangle_llvm_type(element)?));
    }
    Some(
        match ty {
            rust::Type::Prim(Prim::Bool) => "i1",
            rust::Type::Prim(Prim::I8 | Prim::U8) => "i8",
            rust::Type::Prim(Prim::I16 | Prim::U16) => "i16",
            rust::Type::Prim(Prim::I32 | Prim::U32) => "i32",
            rust::Type::Prim(Prim::I64 | Prim::U64) => "i64",
            rust::Type::Prim(Prim::I128 | Prim::U128) => "i128",
            rust::Type::Prim(Prim::F16) => "f16",
            rust::Type::Prim(Prim::F32) => "f32",
            rust::Type::Prim(Prim::F64) => "f64",
            rust::Type::Prim(Prim::F128) => "f128",
            rust::Type::BFloat16 => "bf16",
            rust::Type::Ptr { .. } => "p0",
            _ => return None,
        }
        .into(),
    )
}

fn resolve_llvm_type(name: &str, overloads: &[rust::Type]) -> Option<rust::Type> {
    if let Some(rest) = name.strip_prefix("overload:") {
        let mut parts = rest.split(':');
        let index = parts.next()?.parse::<usize>().ok()?;
        let vector_constraint = parts.next()?;
        let element_constraint = parts.next()?;
        let ty = overloads.get(index)?;
        let vector = simd_parts(ty);
        let element = vector.map_or(ty, |(element, _)| element);
        if (vector_constraint == "vector" && vector.is_none())
            || (vector_constraint == "scalar" && vector.is_some())
            || match element_constraint {
                "any" => false,
                "int" => !mangle_llvm_type(element)?.starts_with('i'),
                "float" => !matches!(
                    element,
                    rust::Type::Prim(Prim::F16 | Prim::F32 | Prim::F64 | Prim::F128)
                ),
                "ptr" => !matches!(element, rust::Type::Ptr { .. }),
                _ => true,
            }
        {
            return None;
        }
        return Some(ty.clone());
    }
    if let Some(index) = name.strip_prefix("match:") {
        return overloads.get(index.parse::<usize>().ok()?).cloned();
    }
    if let Some(index) = name.strip_prefix("element:") {
        let (element, _) = simd_parts(overloads.get(index.parse::<usize>().ok()?)?)?;
        return Some(element.clone());
    }
    for (prefix, wider) in [("extend:", true), ("trunc:", false)] {
        if let Some(index) = name.strip_prefix(prefix) {
            let ty = overloads.get(index.parse::<usize>().ok()?)?;
            return match simd_parts(ty) {
                Some((element, lanes)) => simd_type(resize_element(element, wider)?, lanes),
                None => resize_element(ty, wider),
            };
        }
    }
    if let Some(vector) = name.strip_prefix('<').and_then(|s| s.strip_suffix('>')) {
        let (lanes, element) = vector.split_once(" x ")?;
        let element = match element {
            "bfloat" => rust::Type::Prim(Prim::U16),
            element => resolve_llvm_type(element, overloads)?,
        };
        return simd_type(element, lanes.parse().ok()?);
    }
    scalar_type(name)
}

fn resize_element(element: &rust::Type, wider: bool) -> Option<rust::Type> {
    const PAIRS: [(Prim, Prim); 8] = [
        (Prim::I8, Prim::I16),
        (Prim::U8, Prim::U16),
        (Prim::I16, Prim::I32),
        (Prim::U16, Prim::U32),
        (Prim::I32, Prim::I64),
        (Prim::U32, Prim::U64),
        (Prim::F16, Prim::F32),
        (Prim::F32, Prim::F64),
    ];
    let rust::Type::Prim(primitive) = element else {
        return None;
    };
    PAIRS.iter().find_map(|&(narrow, wide)| match wider {
        true => (narrow == *primitive).then_some(rust::Type::Prim(wide)),
        false => (wide == *primitive).then_some(rust::Type::Prim(narrow)),
    })
}

fn stdarch_type(name: &str) -> Option<rust::Type> {
    let name = name.trim();
    if name.starts_with("*const ") || name.starts_with("*mut ") {
        return Some(rust::Type::Ptr {
            mutable: name.starts_with("*mut "),
            inner: Box::new(rust::Type::Unit),
        });
    }
    if let Some(bits) = name.strip_prefix("__mmask") {
        return scalar_type(&format!("u{bits}"));
    }
    if let Some((element, lanes)) = name.split_once('x') {
        return simd_type(scalar_type(element)?, lanes.parse().ok()?);
    }
    scalar_type(name)
}

fn find_stdarch_override(
    intrinsic: &IntrinsicSignature,
    types: &[rust::Type],
) -> Option<&'static StdarchOverride> {
    let family = format!("{}.", intrinsic.name);
    let mut matches = intrinsics_table::X86_STDARCH_OVERRIDES
        .iter()
        .filter(|entry| {
            (entry.link_name == intrinsic.name || entry.link_name.starts_with(&family))
                && entry.params.len() + 1 == types.len()
                && std::iter::once(entry.ret.unwrap_or("void"))
                    .chain(entry.params.iter().copied())
                    .zip(types)
                    .enumerate()
                    .all(|(position, (mined, ty))| {
                        stdarch_type(mined).is_some_and(|mined| {
                            (mined == rust::Type::Unit && *ty == rust::Type::Unit)
                                || compatible_at(position, ty, &mined)
                        })
                    })
        });
    let only = matches.next()?;
    matches.next().is_none().then_some(only)
}

fn vector_bits(ty: &rust::Type) -> Option<u64> {
    let (element, lanes) = simd_parts(ty)?;
    Some(mangle_llvm_type(element)?[1..].parse::<u64>().ok()? * lanes)
}

fn compatible_at(position: usize, from: &rust::Type, to: &rust::Type) -> bool {
    compatible_type(from, to)
        || position == 0 && vector_bits(from).is_some_and(|bits| vector_bits(to) == Some(bits))
}

fn compatible_type(from: &rust::Type, to: &rust::Type) -> bool {
    from == to
        || mangle_llvm_type(from)
            .zip(mangle_llvm_type(to))
            .is_some_and(|(a, b)| a == b)
}

fn adapt_type(expr: Expr, from: &rust::Type, to: &rust::Type) -> Expr {
    if from == to {
        return expr;
    }
    if simd_parts(from).is_some() {
        Expr::Transmute {
            from: from.clone(),
            to: to.clone(),
            expr: Box::new(expr),
        }
    } else {
        Expr::cast(expr, to.clone())
    }
}

pub(super) fn constant_argument(value: &ir::Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } => true,
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. } => constant_argument(operand),
        ValueKind::Arith { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Logical { left, right, .. } => {
            constant_argument(left) && constant_argument(right)
        }
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            constant_argument(condition)
                && constant_argument(then_value)
                && constant_argument(else_value)
        }
        _ => false,
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_intrinsic(
        &mut self,
        label: &str,
        intrinsic: &IntrinsicSignature,
        arguments: &[ir::Value],
        return_type: &ir::Type,
    ) -> Result<Expr> {
        let unsupported = || Construct::Function {
            name: label.to_owned(),
            detail: format!(
                "intrinsic {} requires unsupported signature adaptation",
                intrinsic.name
            ),
        };
        if intrinsic.params.is_some_and(|params| params.len() != arguments.len()) || std::iter::once(return_type).chain(arguments.iter().map(|arg| &arg.ty))
            .any(|ty| matches!(self.tables.resolve_type(ty), ir::Type::Pointer { space, .. } if *space != ir::PointerSpace::Default))
        { return Err(unsupported().into()); }
        let mut types = vec![self.lower_type(return_type)?];
        for argument in arguments {
            types.push(self.lower_type(&argument.ty)?);
        }
        if let Some(shim) = long_double_intrinsic_shim(
            intrinsic
                .name
                .strip_prefix("llvm.")
                .unwrap_or(intrinsic.name),
            &types[1..],
            (types[0] != rust::Type::Unit).then_some(&types[0]),
        ) {
            return Ok(unsafe_op(Expr::Call {
                func: Box::new(Expr::var(shim.into())),
                args: arguments
                    .iter()
                    .map(|argument| self.lower_value(argument))
                    .collect::<Result<Vec<_>>>()?,
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            }));
        }
        let overloads: Vec<_> = intrinsic
            .overloaded_positions
            .unwrap_or_default()
            .iter()
            .map(|&position| {
                types
                    .get(position as usize)
                    .cloned()
                    .ok_or_else(unsupported)
            })
            .collect::<std::result::Result<_, _>>()?;
        if intrinsic.overloaded && intrinsic.overloaded_positions.is_none() {
            return Err(unsupported().into());
        }
        let stdarch_override = find_stdarch_override(intrinsic, &types);
        let shim_types = if let Some(entry) = stdarch_override {
            std::iter::once(entry.ret.unwrap_or("void"))
                .chain(entry.params.iter().copied())
                .map(|ty| stdarch_type(ty).ok_or_else(unsupported))
                .collect::<std::result::Result<Vec<_>, _>>()?
        } else {
            let (Some(ret), Some(params)) = (intrinsic.ret, intrinsic.params) else {
                return Err(unsupported().into());
            };
            let mut types = vec![resolve_llvm_type(ret, &overloads).ok_or_else(unsupported)?];
            for param in params {
                types.push(resolve_llvm_type(param.llvm_type, &overloads).ok_or_else(unsupported)?);
            }
            types
        };
        if !types
            .iter()
            .zip(&shim_types)
            .enumerate()
            .all(|(position, (source, expected))| compatible_at(position, source, expected))
        {
            return Err(unsupported().into());
        }
        let link_name = if intrinsic.name == "llvm.clear_cache" {
            intrinsic.name.to_owned()
        } else if let Some(entry) = stdarch_override {
            entry.link_name.to_owned()
        } else if overloads.is_empty() {
            intrinsic.name.to_owned()
        } else {
            let ir_types: Vec<_> = std::iter::once(return_type)
                .chain(arguments.iter().map(|argument| &argument.ty))
                .collect();
            let suffixes = intrinsic
                .overloaded_positions
                .unwrap_or_default()
                .iter()
                .zip(&overloads)
                .map(|(&position, ty)| {
                    match ir_types
                        .get(position as usize)
                        .and_then(|ty| self.bf16_lanes(ty))
                    {
                        Some(lanes) => Some(format!("v{lanes}bf16")),
                        None => mangle_llvm_type(ty),
                    }
                    .ok_or_else(unsupported)
                })
                .collect::<std::result::Result<Vec<_>, _>>()?;
            format!("{}.{}", intrinsic.name, suffixes.join("."))
        };
        let mut args = Vec::new();
        let mut fixed = Vec::new();
        for (index, (argument, ty)) in arguments.iter().zip(&shim_types[1..]).enumerate() {
            let immarg = intrinsic.params.is_some_and(|params| params[index].immarg);
            if immarg && !constant_argument(argument) {
                return Err(unsupported().into());
            }
            let expr = self.lower_value(argument)?;
            let expr = adapt_type(expr, &types[index + 1], ty);
            args.push(if immarg {
                Expr::ConstBlock(Box::new(expr))
            } else {
                expr
            });
            fixed.push(FnParam {
                comments: Vec::new(),
                name: format!("arg{index}"),
                mutable: false,
                ty: ty.clone(),
                spelling: Default::default(),
            });
        }
        let mut hasher = std::collections::hash_map::DefaultHasher::new();
        (&link_name, &shim_types).hash(&mut hasher);
        let name = format!("__slate_intrinsic_{:x}", hasher.finish());
        self.dependencies
            .intrinsics
            .entry(name.clone())
            .or_insert_with(|| rust::ExternFnDecl {
                attrs: vec![Attr::LinkName(link_name)],
                name: name.clone(),
                identity: FunctionIdentity::Unknown,
                declared_type: None,
                trusted_headers: Default::default(),
                params: fixed,
                variadic: false,
                ret: (shim_types[0] != rust::Type::Unit).then(|| shim_types[0].clone()),
                noreturn: false,
                safe: false,
            });
        let call = unsafe_op(Expr::Call {
            func: Box::new(Expr::var(name.into())),
            args,
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        });
        Ok(adapt_type(call, &shim_types[0], &types[0]))
    }
}

fn long_double_intrinsic_shim(
    intrinsic_name: &str,
    param_types: &[rust::Type],
    ret_type: Option<&rust::Type>,
) -> Option<&'static str> {
    let all_long_double = |count: usize| {
        param_types.len() == count
            && param_types
                .iter()
                .all(|ty| matches!(ty, rust::Type::LongDouble))
    };
    match (intrinsic_name, ret_type, param_types) {
        (
            "nexttoward",
            Some(rust::Type::Prim(Prim::F128)),
            [rust::Type::Prim(Prim::F128), rust::Type::LongDouble],
        ) => Some("__slate_f128_nexttoward"),
        (_, Some(rust::Type::LongDouble), _) => match intrinsic_name {
            "powi" if param_types == [rust::Type::LongDouble, rust::Type::Prim(Prim::I32)] => {
                Some("__slate_f80_powi")
            }
            "copysign" if all_long_double(2) => Some("__slate_f80_copysign"),
            "fmax" if all_long_double(2) => Some("__slate_f80_fmax"),
            "fmin" if all_long_double(2) => Some("__slate_f80_fmin"),
            "fma" if all_long_double(3) => Some("__slate_f80_fma"),
            "fmod" if all_long_double(2) => Some("__slate_f80_fmod"),
            "remainder" if all_long_double(2) => Some("__slate_f80_remainder"),
            "pow" if all_long_double(2) => Some("__slate_f80_pow"),
            "fdim" if all_long_double(2) => Some("__slate_f80_fdim"),
            "hypot" if all_long_double(2) => Some("__slate_f80_hypot"),
            "abs" | "fabs" if all_long_double(1) => Some("__slate_f80_abs"),
            "ceil" if all_long_double(1) => Some("__slate_f80_ceil"),
            "floor" if all_long_double(1) => Some("__slate_f80_floor"),
            "sqrt" if all_long_double(1) => Some("__slate_f80_sqrt"),
            "cbrt" if all_long_double(1) => Some("__slate_f80_cbrt"),
            "exp" if all_long_double(1) => Some("__slate_f80_exp"),
            "exp2" if all_long_double(1) => Some("__slate_f80_exp2"),
            "expm1" if all_long_double(1) => Some("__slate_f80_expm1"),
            "log" if all_long_double(1) => Some("__slate_f80_log"),
            "log2" if all_long_double(1) => Some("__slate_f80_log2"),
            "log10" if all_long_double(1) => Some("__slate_f80_log10"),
            "log1p" if all_long_double(1) => Some("__slate_f80_log1p"),
            "sin" if all_long_double(1) => Some("__slate_f80_sin"),
            "cos" if all_long_double(1) => Some("__slate_f80_cos"),
            "tan" if all_long_double(1) => Some("__slate_f80_tan"),
            "asin" if all_long_double(1) => Some("__slate_f80_asin"),
            "acos" if all_long_double(1) => Some("__slate_f80_acos"),
            "atan" if all_long_double(1) => Some("__slate_f80_atan"),
            "sinh" if all_long_double(1) => Some("__slate_f80_sinh"),
            "cosh" if all_long_double(1) => Some("__slate_f80_cosh"),
            "tanh" if all_long_double(1) => Some("__slate_f80_tanh"),
            "asinh" if all_long_double(1) => Some("__slate_f80_asinh"),
            "acosh" if all_long_double(1) => Some("__slate_f80_acosh"),
            "atanh" if all_long_double(1) => Some("__slate_f80_atanh"),
            "nearbyint" if all_long_double(1) => Some("__slate_f80_nearbyint"),
            "round" if all_long_double(1) => Some("__slate_f80_round"),
            "trunc" if all_long_double(1) => Some("__slate_f80_trunc"),
            "rint" if all_long_double(1) => Some("__slate_f80_rint"),
            _ => None,
        },
        _ => None,
    }
}
