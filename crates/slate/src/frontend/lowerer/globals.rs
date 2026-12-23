use super::*;
use slate_ir::target_info::{LARGE_ARRAY_BYTES, TargetFamily, TargetOs};

pub(super) fn lower_string_global(global: &ir::Global) -> Option<Result<Vec<u8>>> {
    if !global.variable.name.starts_with('.') {
        return None;
    }
    let ir::ValueKind::CodeUnits(units) = &global.variable.initializer.as_ref()?.node.value else {
        return None;
    };
    if !matches!(
        &global.variable.ty,
        ir::Type::Array { element, .. }
            if matches!(**element, ir::Type::Numeric(ir::NumericType::Integer { width: 8, .. }))
    ) {
        return None;
    }
    Some(
        units
            .iter()
            .map(|unit| {
                u8::try_from(*unit).map_err(|_| {
                    Failure::from(Construct::Global {
                        name: global.variable.name.clone(),
                        detail: "wide string".into(),
                    })
                })
            })
            .collect(),
    )
}

#[derive(Clone, Copy)]
pub(super) enum RegisterGlobal {
    X86(asm_out::x86::Reg),
    AArch64(asm_out::aarch64::Reg),
}

pub(super) fn register_global(
    global: &ir::Global,
    target: &TargetInfo,
) -> Option<Result<RegisterGlobal>> {
    use asm_out::x86::{Gpr, Reg, Width};
    let register = global.variable.register.as_ref()?;
    let name = match (target.family, register.canonical) {
        (TargetFamily::X86_64, Some("sp")) => RegisterGlobal::X86(Reg::Gpr(Gpr::Sp, Width::Qword)),
        (TargetFamily::X86_64, Some("bp")) => RegisterGlobal::X86(Reg::Gpr(Gpr::Bp, Width::Qword)),
        (TargetFamily::X86, Some("sp")) => RegisterGlobal::X86(Reg::Gpr(Gpr::Sp, Width::Dword)),
        (TargetFamily::X86, Some("bp")) => RegisterGlobal::X86(Reg::Gpr(Gpr::Bp, Width::Dword)),
        (TargetFamily::AArch64, Some("sp")) => RegisterGlobal::AArch64(asm_out::aarch64::Reg::Sp),
        (TargetFamily::X86_64 | TargetFamily::X86, _) => return None,
        _ => {
            return Some(Err(Construct::Global {
                name: global.variable.name.clone(),
                detail: format!("register variable `{}`", register.spelling),
            }
            .into()));
        }
    };
    Some(Ok(name))
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_register_read(
        &mut self,
        register: RegisterGlobal,
        value: &ir::Value,
    ) -> Result<Expr> {
        match self.tables.resolve_type(&value.ty) {
            ir::Type::Pointer { .. } | ir::Type::Numeric(ir::NumericType::Integer { .. }) => {}
            _ => return Err(unsupported_value(value)),
        }
        let ty = self.lower_type(&value.ty)?;
        let temp = self.next_temp();
        Ok(Expr::Block(Box::new(rust::Block {
            stmts: vec![
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    temp.clone(),
                    false,
                    Some(rust::Type::Prim(Prim::Usize)),
                    None,
                ),
                Stmt::InlineAsm(rust::InlineAsm {
                    template: AsmTemplate::new().with(match register {
                        RegisterGlobal::X86(register) => asm_out::x86::Syntax::Intel
                            .line(asm_out::x86::Inst::mov(asm_out::Operand::new(0), register)),
                        RegisterGlobal::AArch64(register) => {
                            asm_out::aarch64::Inst::mov(asm_out::Operand::new(0), register).into()
                        }
                    }),
                    operands: vec![rust::AsmOperand::Out {
                        reg: rust::AsmReg::Class("reg".into()),
                        late: true,
                        value: Expr::var(temp.as_str().into()),
                    }],
                    options: Vec::new(),
                    kind: rust::AsmKind::Statement,
                }),
            ],
            tail: Some(Box::new(Expr::cast(Expr::var(temp.as_str().into()), ty))),
        })))
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum AlignWrapper {
    Exact(u64),
    LargeArray,
}

impl AlignWrapper {
    pub(super) fn name(self) -> String {
        match self {
            Self::Exact(alignment) => format!("__SlateAlign{alignment}"),
            Self::LargeArray => "__SlateAlignLargeArray".into(),
        }
    }
}

pub(super) fn dll_import_symbol(global: &ir::Global, target: &TargetInfo) -> Option<String> {
    if global.definition
        || global.symbol.dll_storage != Some(ir::DllStorage::Import)
        || target.os != TargetOs::Windows
    {
        return None;
    }
    let symbol = global
        .symbol
        .asm_name
        .as_deref()
        .unwrap_or(&global.variable.name);
    Some(match target.family {
        TargetFamily::X86 => format!("_imp__{symbol}"),
        _ => format!("__imp_{symbol}"),
    })
}

impl Tables<'_> {
    pub(super) fn over_alignment(
        &self,
        ty: &ir::Type,
        alignment: Option<u64>,
    ) -> Option<AlignWrapper> {
        self.over_alignment_for(ty, alignment, false)
    }

    pub(super) fn over_alignment_for(
        &self,
        ty: &ir::Type,
        alignment: Option<u64>,
        atomic: bool,
    ) -> Option<AlignWrapper> {
        if self.named_c_types && self.has_large_array_alignment(ty, alignment, atomic) {
            return Some(AlignWrapper::LargeArray);
        }
        let alignment = alignment?;
        let (_, natural) = self
            .atomic_array_storage(ty, atomic)
            .or_else(|| self.storage_of(ty))?;
        (alignment > natural).then_some(AlignWrapper::Exact(alignment))
    }

    fn has_large_array_alignment(
        &self,
        ty: &ir::Type,
        alignment: Option<u64>,
        atomic: bool,
    ) -> bool {
        if !matches!(
            ty,
            ir::Type::Array {
                length: Some(_),
                ..
            }
        ) {
            return false;
        }
        let Some((size, natural)) = self
            .atomic_array_storage(ty, atomic)
            .or_else(|| self.storage_of(ty))
        else {
            return false;
        };
        let abi = self
            .target
            .large_array_alignment()
            .map_or(natural, |large| natural.max(large));
        size >= LARGE_ARRAY_BYTES && alignment.unwrap_or(natural) == abi
    }

    pub(super) fn is_constant_initializer(&self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::CodeUnits(_)
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::FunctionDecay { .. } => true,
            ValueKind::Block(block) => block.captures.is_empty(),
            ValueKind::Read {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ordering: None,
            } if let Some(initializer) = self.constant_globals.get(id) => {
                self.is_constant_initializer(initializer)
            }
            ValueKind::Read {
                place:
                    ir::Place {
                        kind:
                            PlaceKind::CompoundLiteral {
                                storage:
                                    ir::StorageDuration::Static | ir::StorageDuration::Automatic,
                                initializer,
                                ..
                            },
                        ..
                    },
                ordering: None,
            } => self.is_constant_initializer(initializer),
            ValueKind::Read { .. } => self.fold_integer(value).is_some(),
            ValueKind::Copy { operand, .. } => self.is_constant_initializer(operand),
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.is_constant_address(place)
            }
            ValueKind::PointerOffset {
                pointer, amount, ..
            } => self.is_constant_initializer(pointer) && self.is_constant_initializer(amount),
            ValueKind::Convert {
                kind: ir::ConversionKind::RealToComplex,
                operand,
                ..
            } => self.is_constant_initializer(operand),
            ValueKind::Convert { .. } if self.is_long_double(&value.ty) => {
                self.fold_long_double(value).is_some()
            }
            ValueKind::Convert { operand, .. } if self.is_long_double(&operand.ty) => {
                self.fold_narrowed_long_double(value).is_some()
                    || self.fold_integer(value).is_some()
            }
            ValueKind::Convert { .. } if self.is_complex_long_double(&value.ty) => {
                self.fold_complex_long_double(value).is_some()
            }
            ValueKind::Convert { operand, .. } if self.is_complex_long_double(&operand.ty) => {
                self.fold_complex_bits(value).is_some()
            }
            ValueKind::Convert { operand, .. } => {
                !self.is_long_double(&operand.ty)
                    && !self.is_long_double(&value.ty)
                    && self.is_constant_initializer(operand)
            }
            ValueKind::Aggregate { members, .. } => members
                .iter()
                .all(|member| self.is_constant_initializer(&member.value)),
            ValueKind::Unary {
                op: ir::UnaryArithOp::ByteSwap,
                operand,
                ..
            } => self.is_constant_initializer(operand),
            ValueKind::Arith { .. } | ValueKind::Unary { .. }
                if self.complex_float_kind(&value.ty).is_some() =>
            {
                self.fold_complex_bits(value).is_some()
            }
            ValueKind::Unary { operand, .. } => {
                if self.is_long_double(&value.ty) {
                    self.fold_long_double(value).is_some()
                } else {
                    self.is_constant_initializer(operand)
                }
            }
            ValueKind::Arith { left, right, .. } => {
                if self.is_long_double(&value.ty) {
                    self.fold_long_double(value).is_some()
                } else {
                    self.is_constant_initializer(left) && self.is_constant_initializer(right)
                }
            }
            ValueKind::Compare { .. } if self.fold_pointer_compare(value).is_some() => true,
            ValueKind::Compare { left, right, .. } => [left, right].iter().all(|operand| {
                !self.is_long_double(&operand.ty)
                    && !matches!(self.resolve_type(&operand.ty), ir::Type::Pointer { .. })
                    && self.is_constant_initializer(operand)
            }),
            ValueKind::Logical { left, right, .. } => {
                self.is_constant_initializer(left) && self.is_constant_initializer(right)
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                !self.bridges_long_double(&value.ty)
                    && [condition, then_value, else_value]
                        .iter()
                        .all(|operand| self.is_constant_initializer(operand))
            }
            ValueKind::PointerDifference { left, right, .. } => matches!(
                (&left.node.value, &right.node.value),
                (ValueKind::LabelAddress(_), ValueKind::LabelAddress(_))
            ),
            _ => false,
        }
    }

    pub(super) fn flexible_member<'g>(
        &self,
        global: &'g ir::Global,
    ) -> Option<(usize, &'g ir::Type)> {
        let ValueKind::Aggregate { members, .. } =
            &global.variable.initializer.as_ref()?.node.value
        else {
            return None;
        };
        let fields = self.record_fields(&global.variable.ty)?;
        members.iter().find_map(|member| {
            let ir::AggregateTarget::Field(index) = member.target else {
                return None;
            };
            let ir::Type::Array { length: None, .. } = self.resolve_type(&fields.get(index)?.ty)
            else {
                return None;
            };
            matches!(
                self.resolve_type(&member.value.ty),
                ir::Type::Array {
                    length: Some(1..),
                    ..
                }
            )
            .then_some((index, &member.value.ty))
        })
    }

    pub(super) fn fold_pointer_compare(&self, value: &ir::Value) -> Option<bool> {
        let ValueKind::Compare {
            op, left, right, ..
        } = &value.node.value
        else {
            return None;
        };
        let (left, right) = (
            self.fold_pointer_address(left)?,
            self.fold_pointer_address(right)?,
        );
        Some(match op {
            ir::CompareOp::Eq => left == right,
            ir::CompareOp::Ne => left != right,
            ir::CompareOp::Lt => left < right,
            ir::CompareOp::Le => left <= right,
            ir::CompareOp::Gt => left > right,
            ir::CompareOp::Ge => left >= right,
        })
    }

    fn fold_pointer_address(&self, value: &ir::Value) -> Option<u64> {
        if !matches!(self.resolve_type(&value.ty), ir::Type::Pointer { .. }) {
            return None;
        }
        match &value.node.value {
            ValueKind::Null => Some(0),
            ValueKind::Convert {
                kind: ir::ConversionKind::IntToPtr,
                operand,
                ..
            } => {
                let mask = u64::MAX >> (64 - u64::from(self.target.pointer_width));
                Some(self.fold_integer(operand)? as u64 & mask)
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::PointerCast,
                operand,
                ..
            }
            | ValueKind::Copy { operand, .. } => self.fold_pointer_address(operand),
            _ => None,
        }
    }

    pub(super) fn is_constant_address(&self, place: &ir::Place) -> bool {
        match &place.kind {
            PlaceKind::Binding(id) if self.weak_address_globals.contains(id) => true,
            PlaceKind::Binding(id) if self.indirect_globals.contains(id) => false,
            PlaceKind::Binding(id) => {
                self.statics.contains(id)
                    || self.strings.contains_key(id)
                    || self.names.contains_key(id)
            }
            PlaceKind::Field { base, .. } => self.is_constant_address(base),
            PlaceKind::CompoundLiteral {
                storage: ir::StorageDuration::Static,
                initializer,
                ..
            } => self.is_constant_initializer(initializer),
            PlaceKind::Deref(pointer) => self.is_constant_initializer(pointer),
            PlaceKind::Index { base, index } => {
                self.is_constant_initializer(base) && self.is_constant_initializer(index)
            }
            _ => false,
        }
    }

    pub(super) fn holds_address_integer(&self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::Aggregate { members, .. } => members
                .iter()
                .any(|member| self.holds_address_integer(&member.value)),
            _ => self.is_address_integer(value),
        }
    }

    pub(super) fn holds_integer_function_pointer(&self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::Aggregate { members, .. } => members
                .iter()
                .any(|member| self.holds_integer_function_pointer(&member.value)),
            _ => {
                matches!(self.resolve_type(&value.ty), ir::Type::Pointer { pointee, space: _, .. }
                    if matches!(self.resolve_type(pointee), ir::Type::Function { .. }))
                    && self
                        .fold_pointer_address(value)
                        .is_some_and(|address| address != 0)
            }
        }
    }

    pub(super) fn is_address_integer(&self, value: &ir::Value) -> bool {
        let pointer_sized = |ty: &ir::Type| {
            matches!(
                self.resolve_type(ty),
                ir::Type::Numeric(ir::NumericType::Integer { .. })
            ) && self
                .storage_of(ty)
                .is_some_and(|(size, _)| size * 8 == u64::from(self.target.pointer_width))
        };
        if !pointer_sized(&value.ty) {
            return false;
        }
        match &value.node.value {
            ValueKind::Convert {
                kind: ir::ConversionKind::PtrToInt,
                operand,
                ..
            } => {
                self.null_address_offset(operand).is_none() && self.is_constant_initializer(operand)
            }
            ValueKind::Convert { operand, .. } => {
                pointer_sized(&operand.ty) && self.is_address_integer(operand)
            }
            ValueKind::Arith {
                op: ir::ArithOp::Add,
                left,
                right,
                ..
            } => {
                (self.is_address_integer(left) && self.fold_integer(right).is_some())
                    || (self.fold_integer(left).is_some() && self.is_address_integer(right))
            }
            ValueKind::Arith {
                op: ir::ArithOp::Sub,
                left,
                right,
                ..
            } => self.is_address_integer(left) && self.fold_integer(right).is_some(),
            _ => false,
        }
    }
}

impl FunctionLowerer<'_, '_> {
    fn address_image(
        &mut self,
        value: &ir::Value,
        image: rust::Type,
        wrapped: bool,
    ) -> Result<Expr> {
        let storage = self.next_temp();
        let pointer = self.next_temp();
        let mut stmts = vec![
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                storage.clone(),
                true,
                Some(maybe_uninit(image)),
                Some(Expr::Call {
                    func: Box::new(Expr::var("core::mem::MaybeUninit::zeroed".into())),
                    args: Vec::new(),
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ),
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                pointer.clone(),
                false,
                None,
                Some(Expr::MethodCall {
                    recv: Box::new(Expr::var(storage.as_str().into())),
                    method: "as_mut_ptr".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }),
            ),
        ];
        let mut base = Expr::Unary {
            op: rust::UnaryOp::Deref(rust::Pointee::Raw),
            expr: Box::new(Expr::var(pointer.as_str().into())),
        };
        if wrapped {
            base = Expr::TupleField {
                base: Box::new(base),
                index: 0,
            };
        }
        let address_integer = self.tables.is_address_integer(value);
        self.in_static_initializer = true;
        self.address_image_fill = true;
        let filled = match &value.node.value {
            ValueKind::Aggregate { members, .. } => {
                self.fill_aggregate(&value.ty, members, &base, true, &mut stmts)
            }
            _ if address_integer => self
                .address_integer_write(base, value)
                .map(|write| stmts.push(write)),
            _ => self.lower_value(value).map(|value| {
                stmts.push(Stmt::Assign {
                    target: base,
                    value,
                })
            }),
        };
        self.in_static_initializer = false;
        self.address_image_fill = false;
        filled?;
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::var(storage.as_str().into()))),
        })))
    }

    pub(super) fn address_integer_write(&mut self, place: Expr, value: &ir::Value) -> Result<Stmt> {
        let opaque = rust::Type::Ptr {
            mutable: false,
            inner: Box::new(rust::Type::Unit),
        };
        Ok(Stmt::Expr(Expr::MethodCall {
            recv: Box::new(Expr::cast(
                Expr::AddrOf {
                    mutable: true,
                    expr: Box::new(place),
                },
                rust::Type::Ptr {
                    mutable: true,
                    inner: Box::new(opaque),
                },
            )),
            method: "write_unaligned".into(),
            args: vec![self.lower_address_integer(value)?],
            unsafe_: rust::Unsafe(true),
        }))
    }

    fn lower_address_integer(&mut self, value: &ir::Value) -> Result<Expr> {
        let offset = |address: Expr, amount: i128| Expr::MethodCall {
            recv: Box::new(address),
            method: "wrapping_byte_offset".into(),
            args: vec![Expr::Value(rust::RustValue::TypedInt(amount, Prim::Isize))],
            unsafe_: rust::Unsafe(false),
        };
        let tables = self.tables;
        match &value.node.value {
            ValueKind::Convert {
                kind: ir::ConversionKind::PtrToInt,
                operand,
                ..
            } => Ok(Expr::Transmute {
                from: self.lower_value_type(operand)?,
                to: rust::Type::Ptr {
                    mutable: false,
                    inner: Box::new(rust::Type::Unit),
                },
                expr: Box::new(self.lower_value(operand)?),
            }),
            ValueKind::Convert { operand, .. } => self.lower_address_integer(operand),
            ValueKind::Arith {
                op, left, right, ..
            } => {
                let (address, amount) = match tables.fold_integer(right) {
                    Some(amount) if tables.is_address_integer(left) => (left, amount),
                    _ => (right, tables.fold_integer(left).unwrap_or_default()),
                };
                let amount = if *op == ir::ArithOp::Sub {
                    -amount
                } else {
                    amount
                };
                Ok(offset(self.lower_address_integer(address)?, amount))
            }
            _ => Err(unsupported_value(value)),
        }
    }

    pub(super) fn lower_static(
        &mut self,
        global: &ir::Global,
    ) -> Result<(rust::Type, Option<Expr>)> {
        self.owner = owner_name(&global.variable.name);
        let tables = self.tables;
        let variable = &global.variable;
        let symbol = ir::SymbolAttributes {
            asm_name: None,
            visibility: None,
            used: false,
            include: false,
            section: None,
            retain: false,
            fallback: None,
            weak: false,
            dll_storage: global
                .symbol
                .dll_storage
                .filter(|storage| global.definition || *storage != ir::DllStorage::Import),
            ..global.symbol.clone()
        };
        if matches!(variable.storage, ir::StorageDuration::Automatic)
            || (global.definition
                && variable.alignment.is_some()
                && tables.storage_of(&variable.ty).is_none())
            || (variable.access.atomic
                && !tables.atomic_unpadded(&variable.ty)
                && !tables.target.triple.contains("linux"))
            || symbol != ir::SymbolAttributes::default()
        {
            return Err(Construct::Global {
                name: variable.name.clone(),
                detail: "attributes".into(),
            }
            .into());
        }
        if let Some(string) = self.string_global(variable.id) {
            return Ok(match string {
                LocalString::Str(text) => (
                    rust::Type::Ref {
                        mutable: false,
                        inner: Box::new(rust::Type::Custom("str".into())),
                    },
                    Some(Expr::Str(text)),
                ),
                LocalString::CStr(bytes) => (borrows::c_string_type(), Some(Expr::CStr(bytes))),
            });
        }
        let ty = self.lower_binding_type(&variable.ty, variable.id)?;
        let ty = if self
            .tables
            .atomic_array_align(&variable.ty, variable.access.atomic)
            .is_some()
        {
            self.wrap_atomic_array(&variable.ty, ty)?
        } else {
            ty
        };
        if !global.definition {
            return Ok((ty, None));
        }
        let flexible = tables.flexible_member(global);
        let ty = match flexible {
            Some((index, sized)) => self.flexible_storage(global, index, sized)?,
            None => ty,
        };
        if tables.address_images.contains(&variable.id)
            && let Some(value) = &variable.initializer
        {
            let wrapper = tables.over_aligned.get(&variable.id).copied();
            let storage = match wrapper {
                Some(wrapper) => self.align_wrapped(&variable.name, wrapper, ty)?,
                None => ty,
            };
            let image = image_name(&binding_name(variable.id, &tables.bindings));
            self.dependencies.image_aliases.push(Item::TypeAlias {
                name: image.clone(),
                ty: storage,
            });
            let image = rust::Type::Custom(image);
            let init = self.address_image(value, image.clone(), wrapper.is_some())?;
            return Ok((maybe_uninit(image), Some(init)));
        }
        let unobserved = flexible.is_none()
            && tables
                .facts
                .binding(variable.id)
                .is_some_and(|facts| facts.padding_unobserved);
        let atomic_array = self
            .tables
            .atomic_array_align(&variable.ty, variable.access.atomic)
            .is_some();
        let init = match &variable.initializer {
            None if unobserved && atomic_array => self
                .atomic_array_zero(&variable.ty, &ty)
                .unwrap_or_else(zeroed),
            None if unobserved => self.zero_of(&variable.ty, &ty).unwrap_or_else(zeroed),
            None => zeroed(),
            Some(value) if tables.is_constant_initializer(value) => {
                self.in_static_initializer = true;
                let lowered = match (&value.node.value, flexible) {
                    (ValueKind::Aggregate { members, zero_fill }, Some(_)) => {
                        self.lower_aggregate_into(&value.ty, members, *zero_fill, Some(ty.clone()))
                    }
                    _ if unobserved => self.lower_initializer(variable.id, value),
                    _ => self.lower_value(value),
                };
                self.in_static_initializer = false;
                lowered?
            }
            Some(value) => {
                return Err(Failure::from(Construct::Global {
                    name: variable.name.clone(),
                    detail: format!("non-constant initializer {}", value.display(false)),
                })
                .at(Site::of(&value.node)));
            }
        };
        if tables.sync_wrapped.contains(&variable.id) {
            self.dependencies.sync_wrapper = true;
            return Ok((
                rust::Type::Generic {
                    name: rust::SYNC_WRAPPER.into(),
                    args: vec![ty],
                },
                Some(Expr::Call {
                    func: Box::new(Expr::var(rust::SYNC_WRAPPER.into())),
                    args: vec![init],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ));
        }
        let Some(&wrapper) = tables.over_aligned.get(&variable.id) else {
            return Ok((ty, Some(init)));
        };
        Ok((
            self.align_wrapped(&variable.name, wrapper, ty)?,
            Some(align_wrap(wrapper, init)),
        ))
    }

    fn flexible_storage(
        &mut self,
        global: &ir::Global,
        index: usize,
        sized: &ir::Type,
    ) -> Result<rust::Type> {
        let tables = self.tables;
        let unsupported = |detail: &str| {
            Failure::from(Construct::Global {
                name: global.variable.name.clone(),
                detail: detail.into(),
            })
        };
        if tables.over_aligned.contains_key(&global.variable.id)
            || tables.has_bit_fields(&global.variable.ty)
        {
            return Err(unsupported("flexible array member storage"));
        }
        let ir::Type::Defined(id) = *tables.resolve_type(&global.variable.ty) else {
            return Err(unsupported("flexible array member storage"));
        };
        let ir::TypeDefinitionKind::Record {
            kind,
            fields: Some(fields),
            layout: Some(layout),
        } = &tables.types[&id].kind
        else {
            return Err(unsupported("flexible array member storage"));
        };
        let (size, _) = tables
            .storage_of(sized)
            .ok_or_else(|| unsupported("flexible array member storage"))?;
        let mut fields = fields.clone();
        fields[index].value.ty = sized.clone();
        let layout = ir::RecordLayout {
            size: layout
                .size
                .max(layout.offsets[index] + size)
                .next_multiple_of(layout.align),
            ..layout.clone()
        };
        let name = format!(
            "__SlateStorage_{}",
            binding_name(global.variable.id, &tables.bindings)
        );
        let record = self.build_record(
            id,
            &ir::TypeDefinitionKind::Record {
                kind: *kind,
                fields: Some(fields),
                layout: Some(layout),
            },
            &name,
        )?;
        self.dependencies
            .flexible_records
            .push(Item::Record(record));
        Ok(rust::Type::Custom(name))
    }

    pub(super) fn align_wrapped(
        &mut self,
        name: &str,
        wrapper: AlignWrapper,
        ty: rust::Type,
    ) -> Result<rust::Type> {
        match wrapper {
            AlignWrapper::Exact(alignment) => {
                self.dependencies
                    .align_wrappers
                    .insert(u32::try_from(alignment).map_err(|_| Construct::Global {
                        name: name.into(),
                        detail: format!("alignment {alignment}"),
                    })?);
            }
            AlignWrapper::LargeArray => self.dependencies.large_array_wrapper = true,
        }
        Ok(rust::Type::Generic {
            name: wrapper.name(),
            args: vec![ty],
        })
    }

    pub(super) fn wrap_atomic_array(
        &mut self,
        ir_ty: &ir::Type,
        rust_ty: rust::Type,
    ) -> Result<rust::Type> {
        match (self.tables.resolve_type(ir_ty), rust_ty) {
            (ir::Type::Array { element, .. }, rust::Type::Array { elem, len }) => {
                let inner = self.wrap_atomic_array(element, *elem)?;
                Ok(rust::Type::Array {
                    elem: Box::new(inner),
                    len,
                })
            }
            (elem, other) => {
                let Some(alignment) = self.tables.atomic_padded_align(elem) else {
                    return Ok(other);
                };
                self.dependencies
                    .atomic_wrappers
                    .insert(u32::try_from(alignment).map_err(|_| Construct::Type {
                        ty: elem.to_string(),
                    })?);
                Ok(rust::Type::Generic {
                    name: atomics::atomic_wrapper_name(alignment),
                    args: vec![other],
                })
            }
        }
    }

    pub(super) fn atomic_array_zero(
        &mut self,
        ir_ty: &ir::Type,
        rust_ty: &rust::Type,
    ) -> Option<Expr> {
        match (self.tables.resolve_type(ir_ty), rust_ty) {
            (ir::Type::Array { element, .. }, rust::Type::Array { elem, len }) => {
                let inner = self.atomic_array_zero(element, elem)?;
                Some(Expr::ArrayRepeat {
                    elem: Box::new(inner),
                    len: *len as usize,
                })
            }
            (elem, rust::Type::Generic { args, .. })
                if let [inner] = args.as_slice()
                    && let Some(alignment) = self.tables.atomic_padded_align(elem) =>
            {
                let zero = self.zero_of(elem, inner)?;
                Some(atomics::atomic_wrap(alignment, zero))
            }
            _ => None,
        }
    }
}

pub(super) fn image_name(binding: &str) -> String {
    format!("__SlateImage_{binding}")
}

pub(super) fn weak_address_name(binding: &str) -> String {
    format!("__slate_weak_address_{binding}")
}

fn maybe_uninit(ty: rust::Type) -> rust::Type {
    rust::Type::Generic {
        name: "core::mem::MaybeUninit".into(),
        args: vec![ty],
    }
}

pub(super) fn align_wrap(wrapper: AlignWrapper, value: Expr) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var(wrapper.name().into())),
        args: vec![value],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}
