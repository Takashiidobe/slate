use super::*;

const EMPTY_RETURN: &str = "slate_support::EmptyReturn";
const RESULT_POINTER: &str = "__slate_result";

#[derive(Clone)]
pub(super) struct StandIn {
    pub(super) ty: rust::Type,
    conversion: Conversion,
    spread: usize,
}

#[derive(Clone, Copy)]
pub(super) enum Slot {
    VfpPad(u8),
    IntegerPad(u8),
    Result,
    Argument(usize),
    Chunk(usize, usize),
}

#[derive(Clone, Copy)]
enum Conversion {
    Bits,
    HalfResult(usize),
    PadHalf,
    Empty,
    Chunk,
    Pointer,
    Copied,
}

impl StandIn {
    fn bits(ty: rust::Type) -> Self {
        Self {
            ty,
            conversion: Conversion::Bits,
            spread: 0,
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
            Conversion::Empty | Conversion::Pointer => self.encode(record, values::zeroed()),
            Conversion::Bits
            | Conversion::HalfResult(_)
            | Conversion::PadHalf
            | Conversion::Copied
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
            Conversion::Pointer => {
                let pointer = || Expr::var(RESULT_POINTER.into());
                return unsafe_op(Expr::Block(Box::new(rust::Block {
                    stmts: vec![Stmt::Expr(Expr::MethodCall {
                        recv: Box::new(Expr::cast(pointer(), mutable_pointer(record))),
                        method: "write".into(),
                        args: vec![value],
                        unsafe_: rust::Unsafe(true),
                    })],
                    tail: Some(Box::new(pointer())),
                })));
            }
            Conversion::Copied => {
                return Expr::cast(
                    Expr::cast(
                        Expr::Ref {
                            mutable: true,
                            expr: Box::new(Expr::Block(Box::new(rust::Block {
                                stmts: Vec::new(),
                                tail: Some(Box::new(value)),
                            }))),
                        },
                        mutable_pointer(record),
                    ),
                    self.ty.clone(),
                );
            }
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
            Conversion::Pointer | Conversion::Copied => {
                return unsafe_op(Expr::MethodCall {
                    recv: Box::new(Expr::cast(value, mutable_pointer(record))),
                    method: "read".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(true),
                });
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
    result_register: bool,
    skipped_registers: Vec<ir::SkippedRegisters>,
    stack_padding: Vec<ir::SkippedRegisters>,
    register_order: Vec<Option<u32>>,
    integer_order: bool,
    arguments: Vec<Option<StandIn>>,
    pub(super) result: Option<StandIn>,
}

impl AbiBoundary {
    pub(super) fn argument(&self, index: usize) -> Option<&StandIn> {
        self.arguments.get(index).and_then(Option::as_ref)
    }

    pub(super) fn rearranges(&self) -> bool {
        self.padding.is_some()
            || self.result_register
            || !self.skipped_registers.is_empty()
            || !self.stack_padding.is_empty()
            || !self.register_order.is_empty()
            || self
                .arguments
                .iter()
                .flatten()
                .any(|argument| argument.spread != 0)
    }

    pub(super) fn reorders(&self) -> bool {
        !self.register_order.is_empty()
    }

    pub(super) fn slots(&self, sources: impl IntoIterator<Item = usize>) -> Vec<Slot> {
        let mut slots = Vec::new();
        if self.result_register {
            slots.push(Slot::Result);
        }
        let sources: Vec<usize> = sources.into_iter().collect();
        let mut skips = 0;
        let mut pads = 0;
        let mut pad = |count: u8| {
            let first = pads;
            pads += count;
            (first..first + count).map(Slot::VfpPad)
        };
        for argument in &self.register_order {
            match argument {
                None if self.integer_order => {
                    slots.push(Slot::IntegerPad(skips));
                    skips += 1;
                }
                None => slots.extend(pad(1)),
                Some(argument) => slots.extend(
                    sources
                        .iter()
                        .position(|&source| source == *argument as usize)
                        .map(Slot::Argument),
                ),
            }
        }
        for (position, source) in sources.into_iter().enumerate() {
            if self.register_order.contains(&Some(source as u32)) {
                continue;
            }
            if let Some((index, count)) = self.padding
                && index == source
            {
                slots.extend(pad(count));
            }
            for skipped in &self.skipped_registers {
                if skipped.argument as usize == source {
                    slots.extend((skips..skips + skipped.count).map(Slot::IntegerPad));
                    skips += skipped.count;
                }
            }
            for padding in &self.stack_padding {
                if padding.argument as usize == source {
                    slots.extend(pad(padding.count));
                }
            }
            match self.argument(source) {
                Some(argument) if argument.spread != 0 => {
                    slots.extend((0..argument.spread).map(|n| Slot::Chunk(position, n)));
                }
                _ => slots.push(Slot::Argument(position)),
            }
        }
        slots
    }

    fn slot_type(&self, slot: Slot, declared: impl Fn(usize) -> rust::Type) -> rust::Type {
        match slot {
            Slot::VfpPad(_) => rust::Type::Prim(Prim::F32),
            Slot::IntegerPad(_) => rust::Type::Prim(Prim::U32),
            Slot::Result => self
                .result
                .as_ref()
                .map_or(rust::Type::Unit, |result| result.ty.clone()),
            Slot::Argument(position) => declared(position),
            Slot::Chunk(position, n) => {
                let rust::Type::Generic { args, .. } = declared(position) else {
                    unreachable!("a spread argument is declared as its chunks")
                };
                args[n].clone()
            }
        }
    }

    pub(super) fn native_types(&self, params: Vec<rust::Type>) -> Vec<rust::Type> {
        self.slots(0..params.len())
            .into_iter()
            .map(|slot| self.slot_type(slot, |position| params[position].clone()))
            .collect()
    }

    pub(super) fn native_params(
        &self,
        params: Vec<FnParam>,
        sources: impl IntoIterator<Item = usize>,
    ) -> Vec<FnParam> {
        self.slots(sources)
            .into_iter()
            .map(|slot| {
                let name = match slot {
                    Slot::Argument(position) => return params[position].clone(),
                    Slot::VfpPad(n) => format!("__slate_vfp_pad_{n}"),
                    Slot::IntegerPad(n) => format!("__slate_register_pad_{n}"),
                    Slot::Result => RESULT_POINTER.into(),
                    Slot::Chunk(position, n) => chunk_name(&params[position].name, n),
                };
                FnParam {
                    comments: Vec::new(),
                    name,
                    mutable: false,
                    ty: self.slot_type(slot, |position| params[position].ty.clone()),
                    spelling: Default::default(),
                }
            })
            .collect()
    }

    pub(super) fn incoming(&self, index: usize, name: &str) -> Expr {
        match self.argument(index) {
            Some(StandIn {
                ty: rust::Type::Generic { name: chunks, .. },
                spread,
                ..
            }) if *spread != 0 => Expr::TupleStructLit {
                name: chunks.clone(),
                fields: (0..*spread)
                    .map(|n| Expr::var(chunk_name(name, n).as_str().into()))
                    .collect(),
            },
            _ => Expr::var(name.into()),
        }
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
                rust::Type::FnPtr {
                    abi,
                    params: self.native_types(params),
                    ret: self.result.as_ref().map_or(ret, |r| Box::new(r.ty.clone())),
                }
            }
            ty => ty,
        }
    }
}

fn result_pointer() -> StandIn {
    StandIn {
        ty: mutable_pointer(rust::Type::Prim(Prim::U8)),
        conversion: Conversion::Pointer,
        spread: 0,
    }
}

pub(super) fn mutable_pointer(inner: rust::Type) -> rust::Type {
    rust::Type::Ptr {
        mutable: true,
        inner: Box::new(inner),
    }
}

fn chunk_name(name: &str, n: usize) -> String {
    format!("{name}_{n}")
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
        let stand_in = |ty: &ir::Type, pass: &ir::AbiPass, spreads: bool| match signature.convention
        {
            ir::AbiConvention::SysV64 => self.sysv_stand_in(subject, ty, pass, reject),
            ir::AbiConvention::Aapcs32
            | ir::AbiConvention::Aapcs32HardFloat
            | ir::AbiConvention::Aapcs64
            | ir::AbiConvention::WinArm64 => Ok(self.arm_stand_in(ty, pass)),
            ir::AbiConvention::X86Cdecl | ir::AbiConvention::X86Win32
                if let ir::AbiPass::Coerce(chunks) = pass
                    && !matches!(self.resolve_type(ty), ir::Type::Vector { .. }) =>
            {
                match self.x86_stand_in(ty, chunks, spreads) {
                    None if reject => Err(Construct::Function {
                        name: subject.to_owned(),
                        detail: format!("i686 value passed as {pass}"),
                    }
                    .into()),
                    stand_in => Ok(stand_in),
                }
            }
            ir::AbiConvention::X86Cdecl
                if matches!(pass, ir::AbiPass::ByReference { .. })
                    && matches!(self.resolve_type(ty), ir::Type::Numeric(_)) =>
            {
                Ok(Some(StandIn {
                    ty: mutable_pointer(rust::Type::Prim(Prim::U8)),
                    conversion: Conversion::Copied,
                    spread: 0,
                }))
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
            let spreads = signature.regparm != 0 || signature.calling == ir::CallConv::X86Thiscall;
            if let Some(ty) = stand_in(ty, pass, spreads)? {
                stand_ins.resize(index, None);
                stand_ins.push(Some(ty));
            }
        }
        let result = match result {
            Some(ty) if signature.result_register => self.storage_of(ty).map(|_| result_pointer()),
            Some(ty)
                if signature.convention == ir::AbiConvention::Aapcs32HardFloat
                    && matches!(&signature.result, ir::AbiPass::Coerce(chunks) if chunks.as_slice() == [ir::AbiChunk::Float(ir::FloatType::F16)])
                    && self.record_fields(ty).is_some()
                    && let Some((size @ (4 | 6 | 8), _)) = self.storage_of(ty) =>
            {
                Some(StandIn {
                    ty: rust::Type::Prim(Prim::F16),
                    conversion: Conversion::HalfResult((size / 2) as usize),
                    spread: 0,
                })
            }
            Some(ty) => stand_in(ty, &signature.result, false)?,
            None => None,
        };
        Ok((result.is_some()
            || !stand_ins.is_empty()
            || signature.result_register
            || !signature.skipped_registers.is_empty()
            || !signature.stack_padding.is_empty()
            || !signature.register_order.is_empty())
        .then_some(AbiBoundary {
            padding,
            result_register: signature.result_register,
            skipped_registers: signature.skipped_registers.clone(),
            stack_padding: signature.stack_padding.clone(),
            register_order: signature.register_order.clone(),
            integer_order: matches!(
                signature.calling,
                ir::CallConv::X86Fastcall | ir::CallConv::X86Vectorcall
            ),
            arguments: stand_ins,
            result,
        }))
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
        // C reaches these through a bridge that uses no registers
        if signature.regparm != 0 && self.passes_long_double(function) {
            return Ok(None);
        }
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
            spread: 0,
        })
    }

    pub(super) fn shim_result(&self, ty: &ir::Type) -> Option<StandIn> {
        self.record_fields(ty)?;
        (self.target.family == TargetFamily::X86)
            .then(|| self.empty_return(ty))
            .flatten()
    }

    fn x86_stand_in(
        &self,
        ty: &ir::Type,
        chunks: &[ir::AbiChunk],
        spreads: bool,
    ) -> Option<StandIn> {
        let mut prims = chunks
            .iter()
            .map(|chunk| match chunk {
                ir::AbiChunk::Integer(16) => Some((Prim::U16, 2)),
                ir::AbiChunk::Integer(32) => Some((Prim::U32, 4)),
                ir::AbiChunk::Integer(64) => Some((Prim::U64, 8)),
                ir::AbiChunk::Float(ir::FloatType::F16) => Some((Prim::F16, 2)),
                ir::AbiChunk::Float(ir::FloatType::F32) => Some((Prim::F32, 4)),
                ir::AbiChunk::Float(ir::FloatType::F64) => Some((Prim::F64, 8)),
                _ => None,
            })
            .collect::<Option<Vec<_>>>()?;
        let size: u64 = prims.iter().map(|(_, size)| size).sum();
        if !spreads && prims.len() > 1 && size == 8 {
            prims = vec![(Prim::U64, 8)];
        }
        let prims: Vec<Prim> = prims.into_iter().map(|(prim, _)| prim).collect();
        let whole = self.storage_of(ty)?.0 == size;
        Some(match prims.as_slice() {
            [prim] => StandIn {
                ty: rust::Type::Prim(*prim),
                conversion: if whole {
                    Conversion::Bits
                } else {
                    Conversion::Chunk
                },
                spread: 0,
            },
            [_, _, ..] if prims.len() <= 4 => StandIn {
                ty: rust::Type::Generic {
                    name: format!("slate_support::Chunks{}", prims.len()),
                    args: prims.iter().copied().map(rust::Type::Prim).collect(),
                },
                conversion: Conversion::Chunk,
                spread: prims.len(),
            },
            _ => return None,
        })
    }

    fn arm_stand_in(&self, ty: &ir::Type, pass: &ir::AbiPass) -> Option<StandIn> {
        match pass {
            ir::AbiPass::ArmVfpStack { .. } => {
                let (size, _) = self.storage_of(ty)?;
                let words = size.div_ceil(4);
                if words > 4 {
                    return Some(StandIn {
                        ty: rust::Type::Generic {
                            name: "slate_support::Chunks2".into(),
                            args: vec![arm_record(Prim::F32, 4), arm_record(Prim::F32, words - 4)],
                        },
                        conversion: Conversion::Bits,
                        spread: 2,
                    });
                }
                return Some(StandIn {
                    ty: arm_record(Prim::F32, words),
                    conversion: if size == 6 {
                        Conversion::PadHalf
                    } else {
                        Conversion::Bits
                    },
                    spread: 0,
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
        if self.target.family == TargetFamily::Arm32
            && let ir::AbiPass::Coerce(chunks) = pass
            && let [ir::AbiChunk::Integer(width), ..] = chunks.as_slice()
            && ((*width == 64) != (align >= 8) || align > 16)
        {
            let prim = if *width == 64 { Prim::U64 } else { Prim::U32 };
            return Some(StandIn {
                ty: arm_record(prim, chunks.len() as u64),
                conversion: Conversion::Chunk,
                spread: 0,
            });
        }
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
    ) -> Result<Option<StandIn>> {
        if !matches!(self.resolve_type(ty), ir::Type::Defined(_)) || self.holds_long_double(ty) {
            return Ok(None);
        }
        let unspellable = |detail: String| -> Result<Option<StandIn>> {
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
            ir::AbiPass::Coerce(chunks) if let Some(stand_in) = self.sysv_chunks(ty, chunks) => {
                return Ok(Some(stand_in));
            }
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
        Ok(Some(StandIn::bits(rust::Type::Generic {
            name: format!("slate_support::SysvMemory{align}"),
            args: vec![rust::Type::Array {
                elem: Box::new(rust::Type::Prim(Prim::U8)),
                len: size - 3,
            }],
        })))
    }

    fn sysv_chunks(&self, ty: &ir::Type, chunks: &[ir::AbiChunk]) -> Option<StandIn> {
        let (size, align) = self.storage_of(ty)?;
        if align > 8 || size.div_ceil(8) != chunks.len() as u64 {
            return None;
        }
        let prims = chunks
            .iter()
            .map(|chunk| match chunk {
                ir::AbiChunk::Integer(_) => Some(Prim::U64),
                ir::AbiChunk::Float(ir::FloatType::F80 | ir::FloatType::F128)
                | ir::AbiChunk::Vector { .. } => None,
                ir::AbiChunk::Float(_)
                | ir::AbiChunk::FloatPair(_)
                | ir::AbiChunk::FloatQuad(_) => Some(Prim::F64),
            })
            .collect::<Option<Vec<_>>>()?;
        Some(StandIn {
            ty: match prims.as_slice() {
                [prim] => rust::Type::Prim(*prim),
                _ => rust::Type::Generic {
                    name: "slate_support::Chunks2".into(),
                    args: prims.into_iter().map(rust::Type::Prim).collect(),
                },
            },
            conversion: Conversion::Chunk,
            spread: 0,
        })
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
