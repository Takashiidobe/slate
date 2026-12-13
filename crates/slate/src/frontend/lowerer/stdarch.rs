use super::*;
use slate_parser::compiler_args::CompilerFlavor;
use slate_parser::pp::MacroDeclarations;

pub(super) use slate_analysis::stdarch::StdarchFn;
use slate_analysis::stdarch::{self as table, Gate, Lane, StdarchType};

#[derive(Clone, Copy)]
struct Arch {
    path: &'static str,
    tables: &'static [&'static [StdarchFn]],
    vectors_by_name: bool,
}

fn arch(family: TargetFamily) -> Option<Arch> {
    Some(Arch {
        path: match family {
            TargetFamily::AArch64 => "core::arch::aarch64",
            TargetFamily::X86_64 => "core::arch::x86_64",
            TargetFamily::X86 => "core::arch::x86",
            _ => return None,
        },
        tables: table::tables(family)?,
        vectors_by_name: table::vectors_by_name(family),
    })
}

fn prim(lane: Lane) -> Prim {
    match lane {
        Lane::I8 => Prim::I8,
        Lane::I16 => Prim::I16,
        Lane::I32 => Prim::I32,
        Lane::I64 => Prim::I64,
        Lane::U8 => Prim::U8,
        Lane::U16 => Prim::U16,
        Lane::U32 => Prim::U32,
        Lane::U64 => Prim::U64,
        Lane::U128 => Prim::U128,
        Lane::F16 => Prim::F16,
        Lane::F32 => Prim::F32,
        Lane::F64 => Prim::F64,
    }
}

fn feature(gate: Gate) -> rust::Feature {
    match gate {
        Gate::Faminmax => rust::Feature::Faminmax,
        Gate::MovrsTargetFeature => rust::Feature::MovrsTargetFeature,
        Gate::StdarchNeonF16 => rust::Feature::StdarchNeonF16,
        Gate::StdarchNeonFcma => rust::Feature::StdarchNeonFcma,
        Gate::StdarchNeonFeatLrcpc3 => rust::Feature::StdarchNeonFeatLrcpc3,
        Gate::StdarchNeonFeatLut => rust::Feature::StdarchNeonFeatLut,
        Gate::StdarchNeonFp8 => rust::Feature::StdarchNeonFp8,
        Gate::StdarchNeonFtts => rust::Feature::StdarchNeonFtts,
        Gate::StdarchNeonI8mm => rust::Feature::StdarchNeonI8mm,
        Gate::StdarchNeonSm4 => rust::Feature::StdarchNeonSm4,
        Gate::StdarchX86Avx512F16 => rust::Feature::StdarchX86Avx512F16,
        Gate::StdarchX86Rtm => rust::Feature::StdarchX86Rtm,
    }
}

fn integer_bits(prim: Prim) -> Option<u32> {
    match prim {
        Prim::I8 | Prim::U8 => Some(8),
        Prim::I16 | Prim::U16 => Some(16),
        Prim::I32 | Prim::U32 => Some(32),
        Prim::I64 | Prim::U64 => Some(64),
        _ => None,
    }
}

fn c_builtin_scalar(lane: Lane) -> &'static str {
    match prim(lane) {
        Prim::I8 => "signed char",
        Prim::U8 => "unsigned char",
        Prim::I16 => "short",
        Prim::U16 => "unsigned short",
        Prim::I32 => "int",
        Prim::U32 => "unsigned int",
        Prim::I64 => "long long",
        Prim::U64 => "unsigned long long",
        Prim::F16 => "_Float16",
        _ => c_scalar(lane),
    }
}

fn c_scalar(lane: Lane) -> &'static str {
    match prim(lane) {
        Prim::I8 => "int8_t",
        Prim::U8 => "uint8_t",
        Prim::I16 => "int16_t",
        Prim::U16 => "uint16_t",
        Prim::I32 => "int32_t",
        Prim::U32 => "uint32_t",
        Prim::I64 => "int64_t",
        Prim::U64 => "uint64_t",
        Prim::I128 => "__int128_t",
        Prim::U128 => "__uint128_t",
        Prim::F16 => "float16_t",
        Prim::F32 => "float",
        Prim::F64 => "double",
        _ => "void",
    }
}

fn c_type(arch: Arch, ty: StdarchType) -> String {
    match ty {
        StdarchType::Void => "void".to_owned(),
        StdarchType::Scalar(lane) if arch.vectors_by_name => c_scalar(lane).to_owned(),
        StdarchType::Scalar(lane) => c_builtin_scalar(lane).to_owned(),
        StdarchType::Pointer { mutable: true, .. } => "void *".to_owned(),
        StdarchType::Pointer { mutable: false, .. } => "const void *".to_owned(),
        StdarchType::Vector { name, .. } if arch.vectors_by_name => name.to_owned(),
        StdarchType::Vector { element, lanes, .. } => {
            let bytes = lanes * element.bits() / 8;
            format!(
                "{} __attribute__((__vector_size__({bytes})))",
                c_builtin_scalar(element)
            )
        }
    }
}

fn c_prototype(arch: Arch, intrinsic: &StdarchFn) -> String {
    let mut params = intrinsic.params.iter();
    let arity = intrinsic.params.len() + intrinsic.immediates.len();
    let parameters: Vec<String> = (0..arity)
        .map(|index| match intrinsic.immediates.contains(&index) {
            true => "int".to_owned(),
            false => params
                .next()
                .map_or_else(|| "int".to_owned(), |&param| c_type(arch, param)),
        })
        .collect();
    format!(
        "{} {}({});",
        c_type(arch, intrinsic.ret),
        intrinsic.name,
        parameters.join(", ")
    )
}

pub(crate) fn macro_declarations(
    target: &TargetInfo,
    flavor: CompilerFlavor,
) -> Option<MacroDeclarations> {
    fn declarations(arch: Arch) -> MacroDeclarations {
        std::sync::Arc::new(
            arch.tables
                .iter()
                .flat_map(|table| table.iter())
                .map(|intrinsic| (intrinsic.name.to_owned(), c_prototype(arch, intrinsic)))
                .collect(),
        )
    }
    fn of(family: TargetFamily) -> MacroDeclarations {
        arch(family).map(declarations).unwrap_or_default()
    }
    static AARCH64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::AArch64));
    static X86_64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::X86_64));
    static X86_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::X86));
    if flavor == CompilerFlavor::Msvc {
        return None;
    }
    Some(match target.family {
        TargetFamily::AArch64 => AARCH64_DECLARATIONS.clone(),
        TargetFamily::X86_64 => X86_64_DECLARATIONS.clone(),
        TargetFamily::X86 => X86_DECLARATIONS.clone(),
        _ => return None,
    })
}

fn rust_type(arch: Arch, ty: StdarchType) -> rust::Type {
    match ty {
        StdarchType::Void => rust::Type::Unit,
        StdarchType::Scalar(lane) => rust::Type::Prim(prim(lane)),
        StdarchType::Pointer { mutable, pointee } => rust::Type::Ptr {
            mutable,
            inner: Box::new(rust_type(arch, *pointee)),
        },
        StdarchType::Vector { name, .. } => rust::Type::Custom(format!("{}::{name}", arch.path)),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_stdarch_call(
        &mut self,
        label: &str,
        intrinsic: &StdarchFn,
        arguments: &[ir::Value],
        result: &ir::Type,
        raw: bool,
    ) -> Result<Expr> {
        let arch = arch(self.tables.target.family)
            .ok_or_else(|| stdarch_unsupported(label, intrinsic, "target architecture"))?;
        let mut generics = Vec::new();
        let mut args = Vec::new();
        let mut params = intrinsic.params.iter();
        for (index, argument) in arguments.iter().enumerate() {
            let arch_operand = !intrinsic.immediates.contains(&index)
                && params
                    .clone()
                    .next()
                    .is_some_and(|&expected| self.returns_arch(arch, argument, expected));
            if arch_operand {
                self.arch_operand = Some(argument.node.id);
            }
            let lowered = match (&argument.node.value, params.clone().next()) {
                (
                    ValueKind::AddressOf(
                        place @ ir::Place {
                            kind: PlaceKind::Binding(id),
                            ..
                        },
                    ),
                    Some(StdarchType::Pointer { mutable: false, .. }),
                ) if !intrinsic.immediates.contains(&index)
                    && !self.tables.names.contains_key(id)
                    && !self.place_is_unsafe(place) =>
                {
                    Expr::AddrOf {
                        mutable: false,
                        expr: Box::new(self.lower_place(place)?),
                    }
                }
                _ => self.lower_value(argument)?,
            };
            let lowered_raw = arch_operand && self.arch_operand.take().is_none();
            if intrinsic.immediates.contains(&index) {
                if !intrinsics::constant_argument(argument) {
                    return Err(
                        stdarch_unsupported(label, intrinsic, "non-constant immediate").into(),
                    );
                }
                generics.push(rust::Type::ConstArg(Box::new(Expr::cast(
                    lowered,
                    rust::Type::Prim(Prim::I32),
                ))));
                continue;
            }
            let expected = *params
                .next()
                .ok_or_else(|| stdarch_unsupported(label, intrinsic, "argument count"))?;
            let to = rust_type(arch, expected);
            let from = self.lower_type(&argument.ty)?;
            args.push(match expected {
                _ if from == to || lowered_raw => lowered,
                StdarchType::Pointer { .. } => Expr::cast(lowered, to),
                _ if has_from_impl(arch, self.simd_shape(&argument.ty, &from)?, expected) => {
                    Expr::From {
                        to,
                        expr: Box::new(lowered),
                    }
                }
                _ => Expr::Transmute {
                    from,
                    to,
                    expr: Box::new(lowered),
                },
            });
        }
        if let Some(gate) = intrinsic.gate {
            self.dependencies.feature_gates.insert(feature(gate));
        }
        let path = rust::Path::new(
            arch.path
                .split("::")
                .chain([intrinsic.name])
                .map(rust::Ident::from),
        );
        let func = if generics.is_empty() {
            Expr::Path(path)
        } else {
            Expr::GenericPath {
                path,
                type_args: generics,
            }
        };
        let call = unsafe_op(Expr::Call {
            func: Box::new(func),
            args,
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        });
        let returned = rust_type(arch, intrinsic.ret);
        let wanted = self.lower_type(result)?;
        Ok(match intrinsic.ret {
            StdarchType::Void => call,
            _ if raw || returned == wanted => call,
            _ if has_from_impl(arch, self.simd_shape(result, &wanted)?, intrinsic.ret) => {
                Expr::From {
                    to: wanted,
                    expr: Box::new(call),
                }
            }
            _ => Expr::Transmute {
                from: returned,
                to: wanted,
                expr: Box::new(call),
            },
        })
    }

    fn returns_arch(&self, arch: Arch, argument: &ir::Value, expected: StdarchType) -> bool {
        matches!(
            &argument.node.value,
            ValueKind::Call { callee: ir::Callee::Direct(id), .. }
                if self.tables.stdarch.get(id).is_some_and(|inner| {
                    matches!(inner.ret, StdarchType::Vector { .. })
                        && rust_type(arch, inner.ret) == rust_type(arch, expected)
                })
        )
    }

    fn simd_shape(&mut self, ty: &ir::Type, lowered: &rust::Type) -> Result<Option<(Prim, u32)>> {
        let &ir::Type::Vector {
            element,
            lanes,
            scalable: None,
        } = self.tables.resolve_type(ty)
        else {
            return Ok(None);
        };
        let rust::Type::Prim(lane) = self.lower_type(&ir::Type::Numeric(element))? else {
            return Ok(None);
        };
        let simd = intrinsics::simd_type(rust::Type::Prim(lane), lanes.into());
        Ok((simd.as_ref() == Some(lowered)).then_some((lane, lanes)))
    }
}

fn has_from_impl(arch: Arch, simd: Option<(Prim, u32)>, ty: StdarchType) -> bool {
    let (
        Some((lane, lanes)),
        StdarchType::Vector {
            element,
            lanes: arch_lanes,
            count: 1,
            ..
        },
    ) = (simd, ty)
    else {
        return false;
    };
    if arch.vectors_by_name {
        return lane == prim(element) && lanes == arch_lanes;
    }
    match element {
        Lane::I64 => integer_bits(lane).is_some_and(|bits| bits * lanes == 64 * arch_lanes),
        Lane::F32 | Lane::F64 => lane == prim(element) && lanes == arch_lanes,
        _ => false,
    }
}

fn stdarch_unsupported(label: &str, intrinsic: &StdarchFn, detail: &str) -> Construct {
    Construct::Function {
        name: label.to_owned(),
        detail: format!("stdarch intrinsic {}: {detail}", intrinsic.name),
    }
}
