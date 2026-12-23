use super::*;

const EMPTY_RETURN: &str = "slate_support::EmptyReturn";

#[derive(Clone)]
pub(super) struct StandIn {
    pub(super) ty: rust::Type,
    conversion: Conversion,
}

#[derive(Clone, Copy)]
enum Conversion {
    Bits,
    HalfResult(usize),
    PadHalf,
    Empty,
    Chunk,
}

impl StandIn {
    fn bits(ty: rust::Type) -> Self {
        Self {
            ty,
            conversion: Conversion::Bits,
        }
    }

    fn resize(function: &str, types: [rust::Type; 2], value: Expr) -> Expr {
        unsafe_op(Expr::Call {
            func: Box::new(Expr::GenericPath {
                path: rust::Path::new(["slate_support", function].map(rust::Ident::from)),
                type_args: types.into(),
            }),
            args: vec![value],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        })
    }

    fn halves(count: usize) -> rust::Type {
        rust::Type::Array {
            elem: Box::new(rust::Type::Prim(Prim::F16)),
            len: count as u64,
        }
    }

    fn padded(record: rust::Type) -> rust::Type {
        rust::Type::Generic {
            name: "slate_support::ArmPadded".into(),
            args: vec![record],
        }
    }

    pub(super) fn zeroed(&self, record: rust::Type) -> Expr {
        match self.conversion {
            Conversion::Empty => self.encode(record, values::zeroed()),
            Conversion::Bits
            | Conversion::HalfResult(_)
            | Conversion::PadHalf
            | Conversion::Chunk => values::zeroed(),
        }
    }

    pub(super) fn encode(&self, record: rust::Type, value: Expr) -> Expr {
        let (from, expr) = match self.conversion {
            Conversion::Bits => (record, value),
            Conversion::HalfResult(n) => {
                return Expr::Index {
                    base: Box::new(Expr::Transmute {
                        from: record,
                        to: Self::halves(n),
                        expr: Box::new(value),
                    }),
                    index: Box::new(Expr::Value(rust::RustValue::Usize(n - 1))),
                };
            }
            Conversion::PadHalf => (
                Self::padded(record),
                Expr::TupleStructLit {
                    name: "slate_support::ArmPadded".into(),
                    fields: vec![value, Expr::Value(rust::RustValue::I64(0))],
                },
            ),
            Conversion::Chunk => {
                return Self::resize("to_chunk", [record, self.ty.clone()], value);
            }
            Conversion::Empty => {
                return Expr::StructLit {
                    name: EMPTY_RETURN.into(),
                    fields: vec![(
                        "empty".into(),
                        Expr::Transmute {
                            from: record,
                            to: rust::Type::Unit,
                            expr: Box::new(value),
                        },
                    )],
                    base: None,
                };
            }
        };
        Expr::Transmute {
            from,
            to: self.ty.clone(),
            expr: Box::new(expr),
        }
    }

    pub(super) fn decode(&self, record: rust::Type, value: Expr) -> Expr {
        let (from, expr) = match self.conversion {
            Conversion::Bits => (self.ty.clone(), value),
            Conversion::HalfResult(n) => (
                Self::halves(n),
                Expr::ArrayRepeat {
                    elem: Box::new(value),
                    len: n,
                },
            ),
            Conversion::PadHalf => {
                return Expr::TupleField {
                    base: Box::new(Expr::Transmute {
                        from: self.ty.clone(),
                        to: Self::padded(record),
                        expr: Box::new(value),
                    }),
                    index: 0,
                };
            }
            Conversion::Chunk => {
                return Self::resize("from_chunk", [self.ty.clone(), record], value);
            }
            Conversion::Empty => (
                rust::Type::Unit,
                Expr::Field {
                    base: Box::new(value),
                    field: "empty".into(),
                    union: rust::UnsafeCmp(true),
                },
            ),
        };
        Expr::Transmute {
            from,
            to: record,
            expr: Box::new(expr),
        }
    }
}

pub(super) struct AbiBoundary {
    padding: Option<(usize, u8)>,
    arguments: Vec<Option<StandIn>>,
    pub(super) result: Option<StandIn>,
}

impl AbiBoundary {
    pub(super) fn argument(&self, index: usize) -> Option<&StandIn> {
        self.arguments.get(index).and_then(Option::as_ref)
    }

    pub(super) fn pad<T>(&self, params: &mut Vec<T>, mut make: impl FnMut(u8) -> T) {
        if let Some((index, count)) = self.padding {
            params.splice(index..index, (0..count).map(&mut make));
        }
    }

    pub(super) fn pad_params(&self, params: &mut Vec<FnParam>) {
        self.pad(params, |n| FnParam {
            comments: Vec::new(),
            name: format!("__slate_vfp_pad_{n}"),
            mutable: false,
            ty: rust::Type::Prim(Prim::F32),
            spelling: Default::default(),
        });
    }

    pub(super) fn retype(&self, ty: rust::Type) -> rust::Type {
        match ty {
            rust::Type::Option(inner) => rust::Type::Option(Box::new(self.retype(*inner))),
            rust::Type::FnPtr {
                abi,
                mut params,
                ret,
            } => {
                for (i, param) in params.iter_mut().enumerate() {
                    if let Some(arg) = self.argument(i) {
                        *param = arg.ty.clone();
                    }
                }
                self.pad(&mut params, |_| rust::Type::Prim(Prim::F32));
                rust::Type::FnPtr {
                    abi,
                    params,
                    ret: self.result.as_ref().map_or(ret, |r| Box::new(r.ty.clone())),
                }
            }
            ty => ty,
        }
    }
}

impl Tables<'_> {
    pub(super) fn abi_boundary<'t>(
        &self,
        subject: &str,
        signature: &ir::AbiSignature,
        arguments: impl IntoIterator<Item = &'t ir::Type>,
        result: Option<&ir::Type>,
        reject: bool,
    ) -> Result<Option<AbiBoundary>> {
        let stand_in = |ty: &ir::Type, pass: &ir::AbiPass| match signature.convention {
            ir::AbiConvention::SysV64 => self
                .sysv_stand_in(subject, ty, pass, reject)
                .map(|ty| ty.map(StandIn::bits)),
            ir::AbiConvention::Aapcs32HardFloat
            | ir::AbiConvention::Aapcs64
            | ir::AbiConvention::WinArm64 => Ok(self.arm_stand_in(ty, pass)),
            ir::AbiConvention::X86Cdecl | ir::AbiConvention::X86Win32
                if let ir::AbiPass::Coerce(chunks) = pass
                    && !matches!(self.resolve_type(ty), ir::Type::Vector { .. }) =>
            {
                Ok(self.x86_stand_in(ty, chunks))
            }
            ir::AbiConvention::X86Cdecl | ir::AbiConvention::Win64 => {
                Ok(self.empty_stand_in(ty, pass))
            }
            _ => Ok(None),
        };
        let mut padding = None;
        let mut stand_ins = Vec::new();
        for (index, (ty, pass)) in arguments.into_iter().zip(&signature.arguments).enumerate() {
            if let ir::AbiPass::ArmVfpStack { unused } = pass
                && *unused != 0
            {
                padding = Some((index, *unused));
            }
            if let Some(ty) = stand_in(ty, pass)? {
                stand_ins.resize(index, None);
                stand_ins.push(Some(ty));
            }
        }
        let result = match result {
            Some(ty)
                if signature.convention == ir::AbiConvention::Aapcs32HardFloat
                    && matches!(&signature.result, ir::AbiPass::Coerce(chunks) if chunks.as_slice() == [ir::AbiChunk::Float(ir::FloatType::F16)])
                    && self.record_fields(ty).is_some()
                    && let Some((size @ (4 | 6 | 8), _)) = self.storage_of(ty) =>
            {
                Some(StandIn {
                    ty: rust::Type::Prim(Prim::F16),
                    conversion: Conversion::HalfResult((size / 2) as usize),
                })
            }
            Some(ty) => stand_in(ty, &signature.result)?,
            None => None,
        };
        Ok(
            (result.is_some() || !stand_ins.is_empty()).then_some(AbiBoundary {
                padding,
                arguments: stand_ins,
                result,
            }),
        )
    }

    pub(super) fn function_abi_boundary(
        &self,
        id: BindingId,
        reject: bool,
    ) -> Result<Option<AbiBoundary>> {
        let Some(function) = self.abi_functions.get(&id) else {
            return Ok(None);
        };
        let Some(signature) = &function.abi else {
            return Ok(None);
        };
        self.abi_boundary(
            &function.name,
            signature,
            types::fixed_parameters(&function.parameters)
                .iter()
                .map(|parameter| &parameter.ty),
            function.return_type.as_ref(),
            reject,
        )
    }

    fn empty_stand_in(&self, ty: &ir::Type, pass: &ir::AbiPass) -> Option<StandIn> {
        match pass {
            ir::AbiPass::SRet { .. } => self.empty_return(ty),
            ir::AbiPass::Void => {
                self.record_fields(ty)?;
                Some(StandIn::bits(rust::Type::Unit))
            }
            _ => None,
        }
    }

    fn empty_return(&self, ty: &ir::Type) -> Option<StandIn> {
        (self.storage_of(ty)?.0 == 0).then(|| StandIn {
            ty: rust::Type::Custom(EMPTY_RETURN.into()),
            conversion: Conversion::Empty,
        })
    }

    pub(super) fn shim_result(&self, ty: &ir::Type) -> Option<StandIn> {
        self.record_fields(ty)?;
        (self.target.family == TargetFamily::X86)
            .then(|| self.empty_return(ty))
            .flatten()
    }

    fn x86_stand_in(&self, ty: &ir::Type, chunks: &[ir::AbiChunk]) -> Option<StandIn> {
        let (prim, size) = match chunks {
            [ir::AbiChunk::Integer(16)] => (Prim::U16, 2),
            [ir::AbiChunk::Integer(32)] => (Prim::U32, 4),
            [ir::AbiChunk::Float(ir::FloatType::F32)] => (Prim::F32, 4),
            [ir::AbiChunk::Float(ir::FloatType::F64)] => (Prim::F64, 8),
            [ir::AbiChunk::Integer(64)]
            | [
                ir::AbiChunk::Integer(32) | ir::AbiChunk::Float(ir::FloatType::F32),
                ir::AbiChunk::Integer(32) | ir::AbiChunk::Float(ir::FloatType::F32),
            ] => (Prim::U64, 8),
            _ => return None,
        };
        Some(StandIn {
            ty: rust::Type::Prim(prim),
            conversion: if self.storage_of(ty)?.0 == size {
                Conversion::Bits
            } else {
                Conversion::Chunk
            },
        })
    }

    fn arm_stand_in(&self, ty: &ir::Type, pass: &ir::AbiPass) -> Option<StandIn> {
        match pass {
            ir::AbiPass::ArmVfpStack { .. } => {
                let (size, _) = self.storage_of(ty)?;
                return Some(StandIn {
                    ty: arm_record(Prim::F32, size.div_ceil(4)),
                    conversion: if size == 6 {
                        Conversion::PadHalf
                    } else {
                        Conversion::Bits
                    },
                });
            }
            ir::AbiPass::Coerce(chunks)
                if chunks
                    .iter()
                    .all(|chunk| matches!(chunk, ir::AbiChunk::Integer(_))) => {}
            ir::AbiPass::ByReference { .. } | ir::AbiPass::SRet { .. } => {}
            _ => return None,
        }
        self.record_fields(ty)?;
        let (size, align) = self.storage_of(ty)?;
        // keep the aggregate layout while preventing rustc from choosing floating-point registers.
        let prim = match align {
            1 => Prim::U8,
            2 => Prim::U16,
            4 => Prim::U32,
            8 => Prim::U64,
            16 => Prim::U128,
            _ => return None,
        };
        Some(StandIn::bits(arm_record(prim, size / align)))
    }

    fn sysv_stand_in(
        &self,
        subject: &str,
        ty: &ir::Type,
        pass: &ir::AbiPass,
        reject: bool,
    ) -> Result<Option<rust::Type>> {
        if !matches!(self.resolve_type(ty), ir::Type::Defined(_)) || self.holds_long_double(ty) {
            return Ok(None);
        }
        let unspellable = |detail: String| -> Result<Option<rust::Type>> {
            if reject {
                Err(Construct::Function {
                    name: subject.to_owned(),
                    detail,
                }
                .into())
            } else {
                Ok(None)
            }
        };
        match pass {
            ir::AbiPass::ByValue { .. } | ir::AbiPass::SRet { .. } => {}
            ir::AbiPass::Coerce(_) | ir::AbiPass::ByReference { .. } => {
                return unspellable(format!(
                    "sysv64 record passed as {pass}, which rustc passes differently"
                ));
            }
            _ => return Ok(None),
        }
        let Some((size, align)) = self.storage_of(ty) else {
            return Ok(None);
        };
        if size < 3 {
            return unspellable(format!(
                "sysv64 {size}-byte record passed as {pass}, which no repr(C) Rust type of that size spells"
            ));
        }
        Ok(Some(rust::Type::Generic {
            name: format!("slate_support::SysvMemory{align}"),
            args: vec![rust::Type::Array {
                elem: Box::new(rust::Type::Prim(Prim::U8)),
                len: size - 3,
            }],
        }))
    }
}

fn arm_record(prim: Prim, len: u64) -> rust::Type {
    rust::Type::Generic {
        name: "slate_support::ArmRecord".into(),
        args: vec![rust::Type::Array {
            elem: Box::new(rust::Type::Prim(prim)),
            len,
        }],
    }
}
