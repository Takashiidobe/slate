use super::*;
use slate_parser::target_info::TargetFamily;

pub(super) fn long_double_literal(bits: u128) -> Expr {
    Expr::TupleStructLit {
        name: long_double::LONG_DOUBLE_TY.into(),
        fields: vec![Expr::ArrayLit(
            bits.to_le_bytes()[..10]
                .iter()
                .map(|byte| Expr::Value(rust::RustValue::I64(i64::from(*byte))))
                .collect(),
        )],
    }
}

pub(super) fn long_double_shim(name: &str, operand: Expr) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var(name.into())),
        args: vec![operand],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}

pub(super) fn long_double_bridge_tags<'a>(
    callee: &str,
    types: impl IntoIterator<Item = (&'a rust::Type, Option<String>)>,
) -> Result<Vec<String>> {
    types
        .into_iter()
        .map(
            |(ty, aggregate)| match long_double::long_double_shim_type_tag(ty) {
                tag if tag == "x" && aggregate.is_some() => Ok(aggregate.unwrap()),
                tag if tag == "x" => Err(Construct::LongDouble {
                    detail: format!(
                        "call to {callee} passing {}",
                        crate::backend::codegen::type_to_string(ty)
                    ),
                }
                .into()),
                tag => Ok(tag),
            },
        )
        .collect()
}

fn code_pointer() -> rust::Type {
    rust::Type::Ptr {
        mutable: false,
        inner: Box::new(rust::Type::Unit),
    }
}

pub(super) fn function_is_variadic(function: &ir::Function) -> bool {
    matches!(
        function.parameters,
        ir::Parameters::Prototype { variadic: true, .. }
    )
}

const SHIM_FAMILY_PREFIXES: [&str; 6] = ["ld__", "ldv__", "vcall__", "icall__", "ldfp_", "cb_"];

fn names_shim_family(callee: &str) -> bool {
    SHIM_FAMILY_PREFIXES
        .iter()
        .any(|prefix| callee.starts_with(prefix))
}

pub(super) fn long_double_entry_export_name(entry: &str, definition: &FnDef) -> Result<String> {
    let (prefix, params) = match definition.params.split_last() {
        Some((last, fixed)) if last.ty == rust::Type::VaList && last.name == calls::VA_ARGS => {
            ("__slate_ldv__", fixed)
        }
        _ => ("__slate_ld__", definition.params.as_slice()),
    };
    let ret = definition.ret.clone().unwrap_or(rust::Type::Unit);
    let tags = long_double_bridge_tags(
        entry,
        std::iter::once(&ret)
            .chain(params.iter().map(|param| &param.ty))
            .map(|ty| (ty, None)),
    )?;
    if prefix == "__slate_ldv__" && tags.iter().any(|tag| tag == "cf80") {
        return Err(Construct::LongDouble {
            detail: format!("export of {entry}"),
        }
        .into());
    }
    Ok(format!("{prefix}{entry}__r{}", tags.join("_")))
}

impl Tables<'_> {
    pub(super) fn is_long_double(&self, ty: &ir::Type) -> bool {
        matches!(
            self.resolve_type(ty),
            ir::Type::Numeric(ir::NumericType::Float(ir::FloatType::F80))
        )
    }

    pub(super) fn bridges_long_double(&self, ty: &ir::Type) -> bool {
        self.holds_long_double(ty) || self.is_complex_long_double(ty)
    }

    pub(super) fn extern_bridges_long_double(&self, function: &ir::Function) -> bool {
        types::fixed_parameters(&function.parameters)
            .iter()
            .map(|parameter| &parameter.ty)
            .chain(&function.return_type)
            .any(|ty| self.bridges_long_double(ty))
    }

    pub(super) fn holds_long_double(&self, ty: &ir::Type) -> bool {
        self.is_long_double(ty)
            || match self.resolve_type(ty) {
                ir::Type::Array { element, .. } => self.holds_long_double(element),
                ty => self.record_fields(ty).is_some_and(|fields| {
                    fields.iter().any(|field| self.holds_long_double(&field.ty))
                }),
            }
    }

    pub(super) fn long_double_aggregate_tag(&self, ty: &ir::Type) -> Option<String> {
        if self.record_fields(ty).is_none() || self.holds_vector(ty) {
            return None;
        }
        let (size, align) = self.storage_of(ty)?;
        match self.target.family {
            TargetFamily::X86 => Some(format!("m{size}a{align}")),
            TargetFamily::X86_64 if self.holds_long_double(ty) => match (size, align) {
                (16, 16) if self.single_long_double(ty) => Some("s80".into()),
                (size, 16) if size > 16 => Some(format!("m{size}")),
                _ => None,
            },
            TargetFamily::X86_64 if size > 16 => Some(format!("m{size}a{align}")),
            _ => None,
        }
    }

    fn holds_vector(&self, ty: &ir::Type) -> bool {
        match self.resolve_type(ty) {
            ir::Type::Vector { .. } => true,
            ir::Type::Array { element, .. } => self.holds_vector(element),
            #[expect(
                slate::sensitive_wildcard,
                reason = "vectors and arrays are listed; record_fields answers records and is None for every other type"
            )]
            ty => self
                .record_fields(ty)
                .is_some_and(|fields| fields.iter().any(|field| self.holds_vector(&field.ty))),
        }
    }

    fn single_long_double(&self, ty: &ir::Type) -> bool {
        self.is_long_double(ty)
            || match self.resolve_type(ty) {
                ir::Type::Array {
                    element,
                    length: Some(1),
                } => self.single_long_double(element),
                ty => self.record_fields(ty).is_some_and(|fields| {
                    fields.len() == 1 && self.single_long_double(&fields[0].ty)
                }),
            }
    }

    pub(super) fn passes_long_double(&self, function: &ir::Function) -> bool {
        types::fixed_parameters(&function.parameters)
            .iter()
            .map(|parameter| &parameter.ty)
            .chain(&function.return_type)
            .any(|ty| self.bridges_long_double(ty))
    }

    pub(super) fn function_type_passes_long_double(&self, ty: &ir::Type) -> bool {
        match self.resolve_type(ty) {
            ir::Type::Pointer {
                pointee, space: _, ..
            } => self.function_type_passes_long_double(pointee),
            ir::Type::Function {
                parameters,
                return_type,
                variadic: _,
                convention: _,
                ..
            } => parameters
                .iter()
                .chain(return_type.as_deref())
                .any(|ty| self.bridges_long_double(ty)),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only function pointers reach a callee signature; block pointers are lowered through their own invoke shim"
            )]
            _ => false,
        }
    }

    pub(super) fn is_variadic_function_pointer(&self, ty: &ir::Type) -> bool {
        match self.resolve_type(ty) {
            ir::Type::Pointer {
                pointee, space: _, ..
            } => self.is_variadic_function_pointer(pointee),
            ir::Type::Function {
                variadic,
                convention: _,
                ..
            } => *variadic,
            #[expect(
                slate::sensitive_wildcard,
                reason = "only function pointers reach a callee signature; block pointers are lowered through their own invoke shim"
            )]
            _ => false,
        }
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_long_double_conversion(
        &mut self,
        operand: &ir::Value,
        ty: &ir::Type,
    ) -> Result<Expr> {
        self.dependencies.long_double = true;
        if self.tables.is_long_double(ty)
            && let Some(bits) = self.tables.exact_long_double_constant(operand)
        {
            return Ok(long_double_literal(bits));
        }
        let lowered = self.lower_value(operand)?;
        let (from, to) = (
            self.tables.is_long_double(&operand.ty),
            self.tables.is_long_double(ty),
        );
        let shim = match (from, to) {
            (true, true) => return Ok(lowered),
            (false, true) => long_double::f80_cast_from_name(&self.lower_type(&operand.ty)?),
            _ => long_double::f80_cast_to_name(&self.lower_type(ty)?),
        };
        let shim = shim.ok_or_else(|| {
            Failure::from(Construct::LongDouble {
                detail: format!("conversion {} -> {ty}", operand.ty),
            })
        })?;
        Ok(long_double_shim(shim, lowered))
    }

    pub(super) fn lower_long_double_bridge(
        &mut self,
        function: &FunctionName,
        arguments: &[ir::Value],
        ret: &ir::Type,
    ) -> Result<Expr> {
        let callee = function.library.as_deref().unwrap_or(&function.rust);
        if (function.is_variadic && crate::function_identity::Known::from_symbol(callee).is_none())
            || names_shim_family(callee)
        {
            return Err(Construct::LongDouble {
                detail: format!("call to {callee}"),
            }
            .into());
        }
        let params = arguments
            .iter()
            .map(|argument| self.lower_type(&argument.ty))
            .collect::<Result<Vec<_>>>()?;
        let aggregates = self.long_double_aggregate_tags(ret, arguments);
        let ret = self.lower_type(ret)?;
        let tags =
            long_double_bridge_tags(callee, std::iter::once(&ret).chain(&params).zip(aggregates))?;
        let name = format!("__slate_{callee}__r{}", tags.join("_"));
        let args = arguments
            .iter()
            .map(|argument| self.lower_value(argument))
            .collect::<Result<Vec<_>>>()?;
        Ok(self.call_long_double_bridge(name, params, ret, args, function.identity))
    }

    pub(super) fn lower_long_double_variadic_trampoline(
        &mut self,
        function: &FunctionName,
        arguments: &[ir::Value],
        fixed: usize,
        ret: &ir::Type,
    ) -> Result<Expr> {
        let callee = function.rust.as_str();
        let params = arguments
            .iter()
            .map(|argument| self.lower_type(&argument.ty))
            .collect::<Result<Vec<_>>>()?;
        let mut aggregates = self.long_double_aggregate_tags(ret, arguments);
        let variadic_aggregates = aggregates.split_off(fixed + 1);
        let ret = self.lower_type(ret)?;
        let fixed_tags = long_double_bridge_tags(
            callee,
            std::iter::once(&ret)
                .chain(&params[..fixed])
                .zip(aggregates),
        )?;
        let variadic_tags =
            long_double_bridge_tags(callee, params[fixed..].iter().zip(variadic_aggregates))?;
        let name = format!(
            "__slate_vcall__r{}__{}",
            fixed_tags.join("_"),
            variadic_tags.join("_")
        );
        let code_pointer = rust::Type::Ptr {
            mutable: false,
            inner: Box::new(rust::Type::Unit),
        };
        let args = std::iter::once(Ok(Expr::cast(
            Expr::var(callee.into()),
            code_pointer.clone(),
        )))
        .chain(arguments.iter().map(|argument| self.lower_value(argument)))
        .collect::<Result<Vec<_>>>()?;
        Ok(self.call_long_double_bridge(
            name,
            std::iter::once(code_pointer).chain(params).collect(),
            ret,
            args,
            FunctionIdentity::Unknown,
        ))
    }

    fn long_double_aggregate_tags(
        &self,
        ret: &ir::Type,
        arguments: &[ir::Value],
    ) -> Vec<Option<String>> {
        std::iter::once(ret)
            .chain(arguments.iter().map(|argument| &argument.ty))
            .map(|ty| self.tables.long_double_aggregate_tag(ty))
            .collect()
    }

    fn long_double_pointer_tags(&mut self, ty: &ir::Type, subject: &str) -> Result<Vec<String>> {
        let unsupported = || {
            Failure::from(Construct::LongDouble {
                detail: format!("function pointer {subject}"),
            })
        };
        let function = match self.tables.resolve_type(ty) {
            ir::Type::Pointer {
                pointee, space: _, ..
            } => self.tables.resolve_type(pointee),
            function => function,
        };
        let ir::Type::Function {
            parameters,
            return_type,
            prototyped: true,
            variadic: _,
            convention: _,
            ..
        } = function
        else {
            return Err(unsupported());
        };
        let ret = match return_type {
            Some(ty) => self.lower_type(ty)?,
            None => rust::Type::Unit,
        };
        let params = parameters
            .iter()
            .map(|ty| self.lower_type(ty))
            .collect::<Result<Vec<_>>>()?;
        let aggregates = std::iter::once(
            return_type
                .as_deref()
                .and_then(|ty| self.tables.long_double_aggregate_tag(ty)),
        )
        .chain(
            parameters
                .iter()
                .map(|ty| self.tables.long_double_aggregate_tag(ty)),
        )
        .collect::<Vec<_>>();
        long_double_bridge_tags(
            subject,
            std::iter::once(&ret).chain(&params).zip(aggregates),
        )
    }

    pub(super) fn lower_long_double_function_address(
        &mut self,
        value: &ir::Value,
        id: BindingId,
    ) -> Result<Expr> {
        Ok(Expr::Transmute {
            from: code_pointer(),
            to: self.lower_type(&value.ty)?,
            expr: Box::new(self.long_double_native_address(id, &value.ty)?),
        })
    }

    pub(super) fn lower_long_double_variadic_direct_call(
        &mut self,
        id: BindingId,
        signature: &ir::Type,
        arguments: &[ir::Value],
        ret: &ir::Type,
    ) -> Result<Expr> {
        let callee = self.long_double_native_address(id, signature)?;
        self.lower_long_double_native_call(signature, callee, arguments, ret)
    }

    fn long_double_native_address(&mut self, id: BindingId, ty: &ir::Type) -> Result<Expr> {
        let name = &self.tables.names[&id];
        let tags = self.long_double_pointer_tags(ty, &name.rust)?;
        let name = &self.tables.names[&id];
        let entry = format!("__slate_ldfp_{}_{}", self.tables.unit, name.rust);
        let link_name = if name.is_extern || name.exported {
            Some(
                self.tables
                    .builtin_library(id)
                    .map_or_else(|| name.rust.clone(), str::to_string),
            )
        } else if name.is_variadic {
            None
        } else {
            self.dependencies.long_double_exports.insert(
                name.rust.clone(),
                format!("__slate_ld__{entry}__r{}", tags.join("_")),
            );
            None
        };
        self.dependencies
            .native_entries
            .entry(entry.clone())
            .or_insert_with(|| rust::ExternFnDecl {
                attrs: link_name.map(Attr::LinkName).into_iter().collect(),
                name: entry.clone(),
                identity: FunctionIdentity::Unknown,
                declared_type: None,
                trusted_headers: Default::default(),
                params: Vec::new(),
                variadic: false,
                ret: None,
                noreturn: false,
                safe: false,
            });
        Ok(Expr::cast(Expr::var(entry.into()), code_pointer()))
    }

    pub(super) fn lower_long_double_indirect_call(
        &mut self,
        pointer: &ir::Value,
        arguments: &[ir::Value],
        ret: &ir::Type,
    ) -> Result<Expr> {
        let callee = Expr::Transmute {
            from: self.lower_type(&pointer.ty)?,
            to: code_pointer(),
            expr: Box::new(self.lower_value(pointer)?),
        };
        self.lower_long_double_native_call(&pointer.ty, callee, arguments, ret)
    }

    fn lower_long_double_native_call(
        &mut self,
        ty: &ir::Type,
        callee: Expr,
        arguments: &[ir::Value],
        ret: &ir::Type,
    ) -> Result<Expr> {
        let tags = self.long_double_pointer_tags(ty, "call")?;
        let params = arguments
            .iter()
            .map(|argument| self.lower_type(&argument.ty))
            .collect::<Result<Vec<_>>>()?;
        let mut name = format!("__slate_icall__r{}", tags.join("_"));
        if self.tables.is_variadic_function_pointer(ty) {
            let fixed = tags.len() - 1;
            let aggregates = arguments[fixed..]
                .iter()
                .map(|argument| self.tables.long_double_aggregate_tag(&argument.ty));
            let variadic = long_double_bridge_tags("call", params[fixed..].iter().zip(aggregates))?;
            if variadic.iter().any(|tag| tag == "cf80") {
                return Err(Construct::LongDouble {
                    detail: "function pointer call".into(),
                }
                .into());
            }
            name = format!("{name}__{}", variadic.join("_"));
        }
        let ret = self.lower_type(ret)?;
        let args = std::iter::once(Ok(callee))
            .chain(arguments.iter().map(|argument| self.lower_value(argument)))
            .collect::<Result<Vec<_>>>()?;
        Ok(self.call_long_double_bridge(
            name,
            std::iter::once(code_pointer()).chain(params).collect(),
            ret,
            args,
            FunctionIdentity::Unknown,
        ))
    }

    fn call_long_double_bridge(
        &mut self,
        name: String,
        params: Vec<rust::Type>,
        ret: rust::Type,
        args: Vec<Expr>,
        identity: FunctionIdentity,
    ) -> Expr {
        let (params, args) = params
            .into_iter()
            .zip(args)
            .map(|(ty, arg)| {
                if long_double::long_double_shim_type_tag(&ty) == "fp" {
                    let erased = Expr::Transmute {
                        from: ty,
                        to: code_pointer(),
                        expr: Box::new(arg),
                    };
                    (code_pointer(), erased)
                } else {
                    (ty, arg)
                }
            })
            .unzip();
        self.call_c_bridge(name, params, ret, args, identity)
    }
}

impl Tables<'_> {
    pub(super) fn fold_long_double(&self, value: &ir::Value) -> Option<u128> {
        use rustc_apfloat::{Float, ieee::X87DoubleExtendedS};
        Some(self.fold_float::<X87DoubleExtendedS>(value)?.to_bits())
    }

    pub(super) fn fold_narrowed_long_double(&self, value: &ir::Value) -> Option<u128> {
        use rustc_apfloat::{
            Float,
            ieee::{DoubleS, SingleS},
        };
        match self.float_kind(&value.ty)? {
            ir::FloatType::F32 => Some(self.fold_float::<SingleS>(value)?.to_bits()),
            ir::FloatType::F64 => Some(self.fold_float::<DoubleS>(value)?.to_bits()),
            _ => None,
        }
    }

    pub(super) fn is_complex_long_double(&self, ty: &ir::Type) -> bool {
        matches!(
            self.resolve_type(ty),
            ir::Type::Complex(ir::NumericType::Float(ir::FloatType::F80))
        )
    }

    pub(super) fn fold_complex_long_double(&self, value: &ir::Value) -> Option<[u128; 2]> {
        use rustc_apfloat::{Float, ieee::X87DoubleExtendedS};
        Some(
            self.fold_complex::<X87DoubleExtendedS>(value)?
                .map(Float::to_bits),
        )
    }

    pub(super) fn fold_integer(&self, value: &ir::Value) -> Option<i128> {
        let ir::Type::Numeric(ir::NumericType::Integer { width, signed, .. }) =
            *self.resolve_type(&value.ty)
        else {
            return None;
        };
        let raw = match &value.node.value {
            ValueKind::Constant(ir::Number::Integer(number)) => i128::try_from(number).ok()?,
            ValueKind::Constant(ir::Number::SignedInteger(number)) => {
                i128::try_from(number).ok()?
            }
            ValueKind::LayoutQuery { amount, .. } => i128::from(*amount),
            ValueKind::Read {
                place,
                ordering: None,
            } => self.fold_string_element(place)?,
            ValueKind::Unary {
                op: ir::UnaryArithOp::Neg,
                operand,
                ..
            } => self.fold_integer(operand)?.wrapping_neg(),
            ValueKind::Arith {
                op, left, right, ..
            } => {
                let (left, right) = (self.fold_integer(left)?, self.fold_integer(right)?);
                match op {
                    ir::ArithOp::Add => left.wrapping_add(right),
                    ir::ArithOp::Sub => left.wrapping_sub(right),
                    ir::ArithOp::Mul => left.wrapping_mul(right),
                    ir::ArithOp::Shl if (0..i128::from(width)).contains(&right) => left << right,
                    _ => return None,
                }
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::Widen | ir::ConversionKind::Truncate,
                operand,
                ..
            } => self.fold_integer(operand)?,
            ValueKind::Convert {
                kind: ir::ConversionKind::Reinterpret,
                operand,
                ..
            } if operand.ty == value.ty
                || matches!(*self.resolve_type(&operand.ty),
                    ir::Type::Numeric(ir::NumericType::Integer { width: source, .. }) if source == width) =>
            {
                self.fold_integer(operand)?
            }
            ValueKind::Convert {
                kind: ir::ConversionKind::FloatToInt,
                operand,
                ..
            } if self.is_long_double(&operand.ty) => {
                use rustc_apfloat::{Float, Status, ieee::X87DoubleExtendedS};
                let result = self.fold_float::<X87DoubleExtendedS>(operand)?.to_i128(128);
                if result.status.intersects(Status::INVALID_OP) {
                    return None;
                }
                result.value
            }
            _ => return None,
        };
        if width >= 128 {
            return (signed || raw >= 0).then_some(raw);
        }
        let shift = 128 - width;
        Some(if signed {
            (raw << shift) >> shift
        } else {
            ((raw as u128) << shift >> shift) as i128
        })
    }

    fn fold_string_element(&self, place: &ir::Place) -> Option<i128> {
        let (base, index) = match &place.kind {
            PlaceKind::Deref(pointer) => match &pointer.node.value {
                ValueKind::PointerOffset {
                    pointer,
                    amount,
                    subtract,
                    ..
                } => {
                    let amount = self.fold_integer(amount)?;
                    (pointer, if *subtract { -amount } else { amount })
                }
                _ => (pointer, 0),
            },
            PlaceKind::Index { base, index } => (base, self.fold_integer(index)?),
            _ => return None,
        };
        let ValueKind::ArrayDecay {
            place:
                ir::Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ..
        } = &base.node.value
        else {
            return None;
        };
        let byte = *self.strings.get(id)?.get(usize::try_from(index).ok()?)?;
        Some(i128::from(byte))
    }

    pub(super) fn may_trip_known_panics(
        &self,
        op: ir::ArithOp,
        value: &ir::Value,
        right: &ir::Value,
    ) -> bool {
        let ir::Type::Numeric(ir::NumericType::Integer { width, .. }) =
            *self.resolve_type(&value.ty)
        else {
            return false;
        };
        match op {
            ir::ArithOp::Shl | ir::ArithOp::Shr => self
                .fold_integer(right)
                .is_some_and(|count| !(0..i128::from(width)).contains(&count)),
            ir::ArithOp::Div | ir::ArithOp::Rem => {
                self.fold_integer(right).is_none_or(|divisor| divisor == 0)
                    && self.locally_propagated(right)
            }
            _ => false,
        }
    }

    fn locally_propagated(&self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } => true,
            ValueKind::Read {
                place:
                    place @ ir::Place {
                        kind: PlaceKind::Binding(_),
                        ..
                    },
                ordering: None,
            } => !self.place_is_unsafe(place),
            ValueKind::Convert { operand, .. } | ValueKind::Unary { operand, .. } => {
                self.locally_propagated(operand)
            }
            ValueKind::Arith { left, right, .. } => {
                self.locally_propagated(left) && self.locally_propagated(right)
            }
            _ => false,
        }
    }
}
