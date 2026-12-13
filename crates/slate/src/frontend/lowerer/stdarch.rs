use super::*;
use slate_parser::compiler_args::CompilerFlavor;
use slate_parser::pp::MacroDeclarations;

#[derive(Debug)]
pub(super) struct StdarchFn {
    pub name: &'static str,
    pub params: &'static [StdarchType],
    pub ret: StdarchType,
    pub immediates: &'static [usize],
    pub feature: Option<rust::Feature>,
}

#[derive(Debug, Clone, Copy)]
pub(super) enum StdarchType {
    Void,
    Scalar(Prim),
    Pointer {
        mutable: bool,
        pointee: &'static StdarchType,
    },
    Vector {
        name: &'static str,
        element: Prim,
        lanes: u32,
        count: u32,
    },
}

#[derive(Clone, Copy)]
struct Arch {
    path: &'static str,
    tables: &'static [&'static [StdarchFn]],
    vectors_by_name: bool,
}

const AARCH64: Arch = Arch {
    path: "core::arch::aarch64",
    tables: &[stdarch_table::AARCH64_STDARCH],
    vectors_by_name: true,
};
const X86_64: Arch = Arch {
    path: "core::arch::x86_64",
    tables: &[stdarch_table::X86_STDARCH, stdarch_table::X86_64_STDARCH],
    vectors_by_name: false,
};
const X86: Arch = Arch {
    path: "core::arch::x86",
    tables: &[stdarch_table::X86_STDARCH],
    vectors_by_name: false,
};

fn arch(family: TargetFamily) -> Option<Arch> {
    match family {
        TargetFamily::AArch64 => Some(AARCH64),
        TargetFamily::X86_64 => Some(X86_64),
        TargetFamily::X86 => Some(X86),
        _ => None,
    }
}

fn lookup(arch: Arch, name: &str) -> Option<&'static StdarchFn> {
    arch.tables.iter().find_map(|table| {
        table
            .binary_search_by(|entry| entry.name.cmp(name))
            .ok()
            .map(|index| &table[index])
    })
}

fn prim_shape(prim: Prim) -> Option<(u32, bool)> {
    Some(match prim {
        Prim::I8 | Prim::U8 => (8, false),
        Prim::I16 | Prim::U16 => (16, false),
        Prim::I32 | Prim::U32 => (32, false),
        Prim::I64 | Prim::U64 => (64, false),
        Prim::U128 | Prim::I128 => (128, false),
        Prim::F16 => (16, true),
        Prim::F32 => (32, true),
        Prim::F64 => (64, true),
        _ => return None,
    })
}

fn numeric_shape(numeric: &ir::NumericType) -> (u32, bool) {
    match numeric {
        ir::NumericType::Integer { width, .. } => (*width, false),
        ir::NumericType::Float(ir::FloatType::F16) => (16, true),
        ir::NumericType::Float(ir::FloatType::F32) => (32, true),
        ir::NumericType::Float(ir::FloatType::F64) => (64, true),
        ir::NumericType::Float(_) => (0, true),
    }
}

fn compatible(module: &ir::Module, c: &ir::Type, rust: StdarchType) -> bool {
    match (c, rust) {
        (ir::Type::Void, StdarchType::Void) => true,
        (ir::Type::Numeric(numeric), StdarchType::Scalar(prim)) => {
            prim_shape(prim) == Some(numeric_shape(numeric))
        }
        (ir::Type::Pointer { .. }, StdarchType::Pointer { .. }) => true,
        (
            ir::Type::Vector {
                element,
                lanes,
                scalable: None,
            },
            StdarchType::Vector {
                element: prim,
                lanes: expected,
                count: 1,
                ..
            },
        ) => *lanes == expected && prim_shape(prim) == Some(numeric_shape(element)),
        (ir::Type::Defined(_), StdarchType::Vector { count, .. }) if count > 1 => true,
        (
            ir::Type::Defined(id),
            StdarchType::Vector {
                element,
                lanes,
                count: 1,
                ..
            },
        ) => module
            .types
            .iter()
            .find(|definition| definition.value.id == *id)
            .is_some_and(|definition| {
                matches!(
                    &definition.kind,
                    ir::TypeDefinitionKind::Record {
                        layout: Some(layout),
                        ..
                    } if prim_shape(element).is_some_and(|(bits, _)| {
                        layout.size == u64::from(lanes) * u64::from(bits) / 8
                    })
                )
            }),
        _ => false,
    }
}

pub(super) fn header_intrinsic(
    module: &ir::Module,
    function: &Span<ir::Function>,
) -> Option<&'static StdarchFn> {
    let is_builtin = module.target.family == TargetFamily::AArch64
        && function.body.is_none()
        && module
            .metadata
            .get(&function.id)
            .is_some_and(|entries| entries.iter().any(|(key, _)| key == "c_builtin"));
    if function.provenance.system_header.is_none() && !is_builtin {
        return None;
    }
    let intrinsic = lookup(arch(module.target.family)?, &function.name)?;
    let ir::Parameters::Prototype {
        fixed,
        variadic: false,
    } = &function.parameters
    else {
        return None;
    };
    let parameters: Vec<&ir::Type> = fixed.iter().map(|param| &param.ty).collect();
    let return_type = function.return_type.as_ref();
    if parameters.len() != intrinsic.params.len() + intrinsic.immediates.len()
        || !compatible(
            module,
            return_type.unwrap_or(&ir::Type::Void),
            intrinsic.ret,
        )
    {
        return None;
    }
    let mut params = intrinsic.params.iter();
    parameters
        .iter()
        .enumerate()
        .all(|(index, parameter)| {
            if intrinsic.immediates.contains(&index) {
                matches!(
                    parameter,
                    ir::Type::Numeric(ir::NumericType::Integer { .. })
                )
            } else {
                params
                    .next()
                    .is_some_and(|&expected| compatible(module, parameter, expected))
            }
        })
        .then_some(intrinsic)
}

fn c_builtin_scalar(prim: Prim) -> &'static str {
    match prim {
        Prim::I8 => "signed char",
        Prim::U8 => "unsigned char",
        Prim::I16 => "short",
        Prim::U16 => "unsigned short",
        Prim::I32 => "int",
        Prim::U32 => "unsigned int",
        Prim::I64 => "long long",
        Prim::U64 => "unsigned long long",
        Prim::F16 => "_Float16",
        _ => c_scalar(prim),
    }
}

fn c_scalar(prim: Prim) -> &'static str {
    match prim {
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
        StdarchType::Scalar(prim) if arch.vectors_by_name => c_scalar(prim).to_owned(),
        StdarchType::Scalar(prim) => c_builtin_scalar(prim).to_owned(),
        StdarchType::Pointer { mutable: true, .. } => "void *".to_owned(),
        StdarchType::Pointer { mutable: false, .. } => "const void *".to_owned(),
        StdarchType::Vector { name, .. } if arch.vectors_by_name => name.to_owned(),
        StdarchType::Vector { element, lanes, .. } => {
            let bytes = lanes * prim_shape(element).map_or(0, |(bits, _)| bits) / 8;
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
    static AARCH64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| declarations(AARCH64));
    static X86_64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| declarations(X86_64));
    static X86_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| declarations(X86));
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
        StdarchType::Scalar(prim) => rust::Type::Prim(prim),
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
        if let Some(feature) = intrinsic.feature {
            self.dependencies.feature_gates.insert(feature);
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
        return lane == element && lanes == arch_lanes;
    }
    match element {
        Prim::I64 => matches!(
            prim_shape(lane),
            Some((bits @ 8..=64, false)) if bits * lanes == 64 * arch_lanes
        ),
        Prim::F32 | Prim::F64 => lane == element && lanes == arch_lanes,
        _ => false,
    }
}

fn stdarch_unsupported(label: &str, intrinsic: &StdarchFn, detail: &str) -> Construct {
    Construct::Function {
        name: label.to_owned(),
        detail: format!("stdarch intrinsic {}: {detail}", intrinsic.name),
    }
}
