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
    bf16_struct: bool,
    gate: Option<rust::Feature>,
}

fn arch(family: TargetFamily) -> Arch {
    Arch {
        path: match family {
            TargetFamily::AArch64 => "core::arch::aarch64",
            TargetFamily::Arm32 => "core::arch::arm",
            TargetFamily::X86_64 => "core::arch::x86_64",
            TargetFamily::X86 => "core::arch::x86",
        },
        tables: table::tables(family),
        vectors_by_name: table::vectors_by_name(family),
        bf16_struct: family.is_x86(),
        gate: (family == TargetFamily::Arm32).then_some(rust::Feature::StdarchArmNeonIntrinsics),
    }
}

fn prim(lane: Lane) -> Prim {
    match lane {
        Lane::I8 => Prim::I8,
        Lane::I16 => Prim::I16,
        Lane::I32 => Prim::I32,
        Lane::I64 => Prim::I64,
        Lane::U8 | Lane::MF8 => Prim::U8,
        Lane::U16 | Lane::BF16 => Prim::U16,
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
        Gate::SimdX86Clflushopt => rust::Feature::SimdX86Clflushopt,
        Gate::StdarchAarch32Crc32 => rust::Feature::StdarchAarch32Crc32,
        Gate::StdarchAarch64Rand => rust::Feature::StdarchAarch64Rand,
        Gate::StdarchArmDsp => rust::Feature::StdarchArmDsp,
        Gate::StdarchArmHints => rust::Feature::StdarchArmHints,
        Gate::StdarchArmSat => rust::Feature::StdarchArmSat,
        Gate::StdarchNeonF16 => rust::Feature::StdarchNeonF16,
        Gate::StdarchNeonFcma => rust::Feature::StdarchNeonFcma,
        Gate::StdarchNeonFeatLrcpc3 => rust::Feature::StdarchNeonFeatLrcpc3,
        Gate::StdarchNeonFeatLut => rust::Feature::StdarchNeonFeatLut,
        Gate::StdarchNeonFp8 => rust::Feature::StdarchNeonFp8,
        Gate::StdarchNeonFtts => rust::Feature::StdarchNeonFtts,
        Gate::StdarchNeonI8mm => rust::Feature::StdarchNeonI8mm,
        Gate::StdarchNeonSm4 => rust::Feature::StdarchNeonSm4,
        Gate::StdarchX86Avx512Bf16 => rust::Feature::StdarchX86Avx512Bf16,
        Gate::StdarchX86Avx512F16 => rust::Feature::StdarchX86Avx512F16,
        Gate::StdarchX86Avx512VlU32ToF32Conversions => {
            rust::Feature::StdarchX86Avx512VlU32ToF32Conversions
        }
        Gate::StdarchX86Avx512vp2intersect => rust::Feature::StdarchX86Avx512vp2intersect,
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
        _ if lane == Lane::BF16 => "__bf16",
        _ if lane == Lane::MF8 => c_scalar(lane),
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
        _ if lane == Lane::BF16 => "bfloat16_t",
        _ if lane == Lane::MF8 => "mfloat8_t",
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
        StdarchType::Pointer { mutable: true, .. }
        | StdarchType::Reference { mutable: true, .. } => "void *".to_owned(),
        StdarchType::Pointer { mutable: false, .. }
        | StdarchType::Reference { mutable: false, .. } => "const void *".to_owned(),
        StdarchType::Vector {
            element: element @ (Lane::BF16 | Lane::MF8),
            lanes,
            count,
            ..
        } if arch.vectors_by_name => {
            let scalar = c_scalar(element).trim_end_matches("_t");
            match count {
                1 => format!("{scalar}x{lanes}_t"),
                _ => format!("{scalar}x{lanes}x{count}_t"),
            }
        }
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
        .map(|index| match intrinsic.immediate(index) {
            Some(Lane::U32) => "unsigned int".to_owned(),
            Some(_) => "int".to_owned(),
            None => params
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
        declarations(arch(family))
    }
    static AARCH64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::AArch64));
    static ARM32_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::Arm32));
    static X86_64_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::X86_64));
    static X86_DECLARATIONS: std::sync::LazyLock<MacroDeclarations> =
        std::sync::LazyLock::new(|| of(TargetFamily::X86));
    if flavor == CompilerFlavor::Msvc {
        return None;
    }
    Some(match target.family {
        TargetFamily::AArch64 => AARCH64_DECLARATIONS.clone(),
        TargetFamily::Arm32 => ARM32_DECLARATIONS.clone(),
        TargetFamily::X86_64 => X86_64_DECLARATIONS.clone(),
        TargetFamily::X86 => X86_DECLARATIONS.clone(),
    })
}

fn rust_type(arch: Arch, ty: StdarchType) -> rust::Type {
    match ty {
        StdarchType::Void => rust::Type::Unit,
        StdarchType::Scalar(Lane::BF16) if arch.bf16_struct => {
            rust::Type::Custom(format!("{}::bf16", arch.path))
        }
        StdarchType::Scalar(lane) => rust::Type::Prim(prim(lane)),
        StdarchType::Pointer { mutable, pointee } => rust::Type::Ptr {
            mutable,
            inner: Box::new(rust_type(arch, *pointee)),
        },
        StdarchType::Reference { mutable, pointee } => rust::Type::Ref {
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
        let arch = arch(self.tables.target.family);
        let mut generics = Vec::new();
        let mut args = Vec::new();
        let mut params = intrinsic.params.iter();
        for (index, argument) in arguments.iter().enumerate() {
            if intrinsic.immediate(index).is_none()
                && let Some(&expected @ StdarchType::Vector { .. }) = params.clone().next()
            {
                params.next();
                args.push(self.lower_value_as(argument, Some(expected))?);
                continue;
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
                ) if intrinsic.immediate(index).is_none()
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
            if let Some(lane) = intrinsic.immediate(index) {
                if !intrinsics::constant_argument(argument) {
                    return Err(
                        stdarch_unsupported(label, intrinsic, "non-constant immediate").into(),
                    );
                }
                generics.push(rust::Type::ConstArg(Box::new(Expr::cast(
                    lowered,
                    rust::Type::Prim(prim(lane)),
                ))));
                continue;
            }
            let expected = *params
                .next()
                .ok_or_else(|| stdarch_unsupported(label, intrinsic, "argument count"))?;
            let to = rust_type(arch, expected);
            let from = self.lower_type(&argument.ty)?;
            args.push(match expected {
                _ if from == to => lowered,
                StdarchType::Scalar(Lane::BF16) if arch.bf16_struct => Expr::Call {
                    func: Box::new(Expr::var(format!("{}::bf16::from_bits", arch.path).into())),
                    args: vec![bfloat16::bf16_to_bits(lowered)],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                },
                StdarchType::Scalar(Lane::BF16) => bfloat16::bf16_to_bits(lowered),
                StdarchType::Pointer { .. } => Expr::cast(lowered, to),
                StdarchType::Reference { mutable, pointee } => Expr::Ref {
                    mutable,
                    expr: Box::new(Expr::Unary {
                        op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                        expr: Box::new(Expr::cast(
                            lowered,
                            rust::Type::Ptr {
                                mutable,
                                inner: Box::new(rust_type(arch, *pointee)),
                            },
                        )),
                    }),
                },
                _ => Expr::Transmute {
                    from,
                    to,
                    expr: Box::new(lowered),
                },
            });
        }
        for gate in intrinsic.gate.map(feature).into_iter().chain(arch.gate) {
            self.dependencies.feature_gates.insert(gate);
        }
        if arch.bf16_struct
            && intrinsic
                .params
                .iter()
                .chain([&intrinsic.ret])
                .any(|&ty| bf16_scalar(ty))
        {
            self.dependencies
                .feature_gates
                .insert(rust::Feature::StdarchX86Avx512Bf16);
        }
        let provider = match table::in_slate_support(intrinsic) {
            true => "slate_support",
            false => arch.path,
        };
        let path = rust::Path::new(
            provider
                .split("::")
                .chain([intrinsic.symbol])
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
        match intrinsic.ret {
            StdarchType::Void => Ok(call),
            _ if raw || returned == wanted => Ok(call),
            StdarchType::Vector { .. } => {
                self.convert_arch(call, result, Some(intrinsic.ret), None)
            }
            StdarchType::Scalar(Lane::BF16) if arch.bf16_struct => {
                Ok(bfloat16::bf16_from_bits_expr(Expr::MethodCall {
                    recv: Box::new(call),
                    method: "to_bits".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }))
            }
            StdarchType::Scalar(Lane::BF16) => Ok(bfloat16::bf16_from_bits_expr(call)),
            _ => Ok(Expr::Transmute {
                from: returned,
                to: wanted,
                expr: Box::new(call),
            }),
        }
    }

    fn produced_arch(&self, value: &ir::Value) -> Option<(slate_parser::ast::NodeId, StdarchType)> {
        match &value.node.value {
            ValueKind::Copy { operand, .. } => self.produced_arch(operand),
            ValueKind::Read { .. } => Some((value.node.id, self.arch_value(value)?)),
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                ..
            } => match self.tables.stdarch.get(id) {
                Some(intrinsic) => matches!(intrinsic.ret, StdarchType::Vector { .. })
                    .then_some((value.node.id, intrinsic.ret)),
                None => Some((value.node.id, self.tables.representation(*id)?)),
            },
            _ => None,
        }
    }

    pub(super) fn arch_tuple_element(
        &self,
        place: &ir::Place,
    ) -> Option<(BindingId, u32, StdarchType)> {
        let (binding, index, _) = table::tuple_element_place(place, |_| false)?;
        let element = table::tuple_element(self.tables.representation(binding)?)?;
        Some((binding, index, element))
    }

    pub(super) fn arch_value(&self, value: &ir::Value) -> Option<StdarchType> {
        match &value.node.value {
            ValueKind::Read {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(binding),
                        ..
                    },
                ordering: None,
            } => self.tables.representation(*binding),
            ValueKind::Read {
                place,
                ordering: None,
            } => Some(self.arch_tuple_element(place)?.2),
            ValueKind::Call {
                callee: ir::Callee::Direct(id),
                ..
            } if !self.tables.stdarch.contains_key(id) => self.tables.representation(*id),
            _ => None,
        }
    }

    pub(super) fn take_arch_request(&mut self, node: slate_parser::ast::NodeId) -> bool {
        let requested = self.arch_operands.remove(&node);
        if requested {
            self.arch_raw.insert(node);
        }
        requested
    }

    pub(super) fn lower_value_as(
        &mut self,
        value: &ir::Value,
        want: Option<StdarchType>,
    ) -> Result<Expr> {
        if let Some(tuple) = want
            && let Some(element) = table::tuple_element(tuple)
            && let Some(elements) = table::tuple_aggregate(value)
        {
            let args = elements
                .into_iter()
                .map(|element_value| self.lower_value_as(element_value, Some(element)))
                .collect::<Result<_>>()?;
            let rust::Type::Custom(path) = rust_type(arch(self.tables.target.family), tuple) else {
                unreachable!("stdarch vectors lower to a path");
            };
            return Ok(Expr::Call {
                func: Box::new(Expr::var(path.into())),
                args,
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            });
        }
        let produced = self.produced_arch(value);
        if let Some((node, _)) = produced {
            self.arch_operands.insert(node);
        }
        let expr = self.lower_value(value)?;
        let have = match produced {
            Some((node, ty)) if self.arch_raw.remove(&node) => Some(ty),
            _ => None,
        };
        self.convert_arch(expr, &value.ty, have, want)
    }

    pub(super) fn convert_arch(
        &mut self,
        expr: Expr,
        ty: &ir::Type,
        from: Option<StdarchType>,
        to: Option<StdarchType>,
    ) -> Result<Expr> {
        if from == to {
            return Ok(expr);
        }
        let arch = arch(self.tables.target.family);
        let simd = self.lower_type(ty)?;
        let shape = self.simd_shape(ty, &simd)?;
        let expr = match from {
            Some(from) if has_from_impl(arch, shape, from) => Expr::From {
                to: simd.clone(),
                expr: Box::new(expr),
            },
            Some(from) => Expr::Transmute {
                from: rust_type(arch, from),
                to: simd.clone(),
                expr: Box::new(expr),
            },
            None => expr,
        };
        Ok(match to {
            Some(to) if has_from_impl(arch, shape, to) => Expr::From {
                to: rust_type(arch, to),
                expr: Box::new(expr),
            },
            Some(to) => Expr::Transmute {
                from: simd,
                to: rust_type(arch, to),
                expr: Box::new(expr),
            },
            None => expr,
        })
    }

    pub(super) fn arch_binding_type(&self, binding: BindingId) -> Option<rust::Type> {
        Some(rust_type(
            arch(self.tables.target.family),
            self.tables.representation(binding)?,
        ))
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
        let lane = match element {
            ir::NumericType::Float(ir::FloatType::BF16) => rust::Type::Prim(Prim::U16),
            _ => self.lower_type(&ir::Type::Numeric(element))?,
        };
        let rust::Type::Prim(lane) = lane else {
            return Ok(None);
        };
        let simd = intrinsics::simd_type(rust::Type::Prim(lane), lanes.into());
        Ok((simd.as_ref() == Some(lowered)).then_some((lane, lanes)))
    }
}

fn bf16_scalar(ty: StdarchType) -> bool {
    match ty {
        StdarchType::Scalar(lane) => lane == Lane::BF16,
        StdarchType::Pointer { pointee, .. } | StdarchType::Reference { pointee, .. } => {
            bf16_scalar(*pointee)
        }
        StdarchType::Void | StdarchType::Vector { .. } => false,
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
