use super::abi_boundary::{AbiBoundary, Slot};
use super::*;

pub(super) const VA_ARGS: &str = "__va_args";

fn independent_argument(arg: &Expr, unborrowed: &dyn Fn(&rust::Ident) -> bool) -> bool {
    match arg {
        Expr::Value(_)
        | Expr::HexFloat(_)
        | Expr::LayoutQuery { .. }
        | Expr::Str(_)
        | Expr::CStr(_)
        | Expr::ByteStr(_) => true,
        Expr::Var { name, .. } => unborrowed(name),
        Expr::Cast { expr, .. } => independent_argument(expr, unborrowed),
        Expr::MethodCall {
            recv, method, args, ..
        } => {
            method.as_str() == "as_ptr"
                && args.is_empty()
                && matches!(**recv, Expr::Str(_) | Expr::CStr(_) | Expr::ByteStr(_))
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "any other argument may read an object a sibling argument borrows"
        )]
        _ => false,
    }
}

fn borrowed_element(arg: &mut Expr) -> Option<&mut Expr> {
    match arg {
        Expr::Ref { expr, .. } if matches!(**expr, Expr::Index { .. }) => Some(expr),
        Expr::Call {
            args,
            binding: CallBinding::Generated,
            ..
        } => match args.as_mut_slice() {
            [arg] => borrowed_element(arg),
            _ => None,
        },
        #[expect(
            slate::sensitive_wildcard,
            reason = "only a reference to an indexed element, possibly wrapped in Some, borrows its whole array"
        )]
        _ => None,
    }
}

fn separate_elements(args: &mut [Expr], borrowed: &[(usize, bool)]) {
    if borrowed.len() < 2 || !borrowed.iter().any(|&(_, mutable)| mutable) {
        return;
    }
    let mut arrays: Vec<(usize, Expr)> = Vec::new();
    for &(index, _) in borrowed {
        if let Some(Expr::Index { base, .. }) = borrowed_element(&mut args[index]) {
            arrays.push((index, (**base).clone()));
        }
    }
    for (index, array) in &arrays {
        if arrays
            .iter()
            .any(|(other, base)| other != index && base == array)
            && let Some(element) = borrowed_element(&mut args[*index])
        {
            *element = through_raw_pointer(element.clone());
        }
    }
}

pub(super) fn static_va_list(list: Expr, target: rust::Type) -> Expr {
    unsafe_op(Expr::Call {
        func: Box::new(Expr::GenericPath {
            path: rust::Path::new(["core", "mem", "transmute"].map(rust::Ident::from)),
            type_args: vec![rust::Type::Custom("core::ffi::VaList<'_>".into()), target],
        }),
        args: vec![clone_va_list(list)],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    })
}

pub(super) fn through_raw_pointer(place: Expr) -> Expr {
    Expr::Unary {
        op: rust::UnaryOp::Deref(rust::Pointee::Raw),
        expr: Box::new(Expr::AddrOf {
            mutable: true,
            expr: Box::new(place),
        }),
    }
}

pub(super) fn clone_va_list(list: Expr) -> Expr {
    Expr::MethodCall {
        recv: Box::new(list),
        method: "clone".into(),
        args: Vec::new(),
        unsafe_: rust::Unsafe(false),
    }
}

impl FunctionLowerer<'_, '_> {
    fn promoted_call_type(
        &mut self,
        abi: rust::Abi,
        arguments: &[ir::Value],
        return_type: Option<&ir::Type>,
    ) -> Result<rust::Type> {
        let params = arguments
            .iter()
            .map(|arg| self.lower_type(&arg.ty))
            .collect::<Result<Vec<_>>>()?;
        let ret = match return_type {
            Some(ret) => self.lower_type(ret)?,
            None => rust::Type::Unit,
        };
        Ok(rust::Type::FnPtr {
            abi,
            params,
            ret: Box::new(ret),
        })
    }

    pub(super) fn lower_call(
        &mut self,
        callee: &ir::Callee,
        arguments: &[ir::Value],
        signature: &ir::Type,
        abi: &ir::AbiSignature,
        discarded: bool,
    ) -> Result<Expr> {
        let return_type = match self.tables.resolve_type(signature) {
            ir::Type::Function { return_type, .. } => return_type.as_deref(),
            _ => None,
        };
        let specialize = match callee {
            ir::Callee::Direct(id)
                if !arguments.is_empty()
                    && abi.convention == ir::AbiConvention::Aapcs32HardFloat =>
            {
                self.tables
                    .abi_functions
                    .get(id)
                    .is_some_and(|f| unprototyped_hard_float(f))
            }
            _ => false,
        };
        let boundary = match callee {
            ir::Callee::Direct(id) if !specialize => {
                self.tables.function_abi_boundary(*id, false)?
            }
            ir::Callee::Direct(_) | ir::Callee::Indirect(_) => self.tables.abi_boundary(
                &self.owner,
                abi,
                arguments.iter().map(|argument| &argument.ty),
                return_type,
                true,
            )?,
        };
        if let ir::Callee::Indirect(pointer) = callee
            && matches!(
                self.tables.resolve_type(&pointer.ty),
                ir::Type::BlockPointer { .. }
            )
        {
            return self.lower_block_call(pointer, arguments, signature);
        }
        let known = self.known_callee(callee);
        if let Some(known) = known
            && let Some(lowered) = self.lower_string_call(known, arguments, signature)?
        {
            return Ok(lowered);
        }
        let names = &self.tables.names;
        let func = match callee {
            ir::Callee::Direct(id) if self.tables.stdio.functions.contains_key(id) => {
                stdio::support_path(self.tables.stdio.functions[id])
            }
            ir::Callee::Direct(id) => {
                let name = names.get(id).ok_or(Invariant::UnknownCallee(*id))?;
                if self.tables.is_unlowered_builtin(*id) {
                    return Err(Construct::Function {
                        name: name.rust.clone(),
                        detail: "builtin without a lowering".into(),
                    }
                    .into());
                }
                if name.is_extern
                    && name.library.is_none()
                    && let Some(feature) = crate::libc_catalog::unsupported_intrinsic_feature(
                        &name.rust,
                        &self.tables.target.triple,
                    )
                {
                    return Err(Construct::Function {
                        name: self.owner.clone(),
                        detail: format!(
                            "intrinsic `{}` needs target feature `{feature}`, which rustc cannot enable",
                            name.rust
                        ),
                    }
                    .into());
                }
                if name.weak_extern {
                    Expr::MethodCall {
                        recv: Box::new(Expr::var(name.rust.as_str().into())),
                        method: "unwrap".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    }
                } else {
                    Expr::var(name.rust.as_str().into())
                }
            }
            ir::Callee::Indirect(pointer) => {
                let mut recv = self.lower_value(pointer)?;
                let mut recv_ty = None;
                if let ir::Type::Function {
                    prototyped: false,
                    return_type,
                    variadic: _,
                    convention: _,
                    ..
                } = self.tables.resolve_type(signature)
                {
                    let from = self.lower_type(&pointer.ty)?;
                    let rust::Type::FnPtr { abi, .. } = from else {
                        return Err(unsupported_type(&pointer.ty));
                    };
                    let to = self.promoted_call_type(abi, arguments, return_type.as_deref())?;
                    if to != from {
                        recv_ty = Some(to.clone());
                        recv = Expr::Transmute {
                            from,
                            to,
                            expr: Box::new(recv),
                        };
                    }
                }
                if let Some(boundary) = &boundary {
                    let from = match recv_ty {
                        Some(ty) => ty,
                        None => self.lower_type(&pointer.ty)?,
                    };
                    recv = Expr::Transmute {
                        to: boundary.retype(from.clone()),
                        from,
                        expr: Box::new(recv),
                    };
                }
                Expr::MethodCall {
                    recv: Box::new(recv),
                    method: "unwrap".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }
            }
        };
        let variadic_start = match self.tables.resolve_type(signature) {
            ir::Type::Function {
                parameters,
                variadic: true,
                convention: _,
                ..
            } => Some(parameters.len()),
            _ => None,
        };
        let mut args = match callee {
            ir::Callee::Direct(id) => self.nested_capture_arguments(*id)?,
            ir::Callee::Indirect(_) => Vec::new(),
        };
        let mut borrowed = Vec::new();
        let mut holes = Vec::new();
        let mut kept: Vec<usize> = (0..args.len()).collect();
        for (index, argument) in arguments.iter().enumerate() {
            if self.macro_template_check && self.through_macro_wrap(argument) {
                holes.push(args.len());
            }
            if matches!(self.tables.resolve_type(&argument.ty), ir::Type::Pointer { pointee, space: _, .. } if matches!(**pointee, ir::Type::Function { .. }))
            {
                kept.push(args.len());
            }
            let variadic = variadic_start.is_some_and(|start| index >= start);
            let borrow = match callee {
                ir::Callee::Direct(id) if !variadic => self.tables.parameter_borrow(*id, index),
                ir::Callee::Direct(_) | ir::Callee::Indirect(_) => None,
            };
            if let ir::Callee::Direct(id) = callee
                && !variadic
                && self.tables.length_parameter(*id, index).is_some()
            {
                continue;
            }
            if let ir::Callee::Direct(id) = callee
                && !variadic
                && self.tables.parameter_c_string(*id, index)
            {
                args.push(self.lower_c_string_argument(argument)?);
                continue;
            }
            if let Some(borrow) = borrow {
                let length = match callee {
                    ir::Callee::Direct(id) => self
                        .tables
                        .parameter_length(*id, index)
                        .and_then(|length| arguments.get(length)),
                    ir::Callee::Indirect(_) => None,
                };
                args.push(match length {
                    Some(length) => self.lower_sized_borrow(argument, length, borrow)?,
                    None => self.lower_borrow(argument, borrow)?,
                });
                borrowed.push((args.len() - 1, borrow.mutable));
                continue;
            }
            if let ir::Callee::Direct(id) = callee
                && !variadic
                && let Some(arch) = self.tables.arch_parameter(*id, index)
            {
                args.push(self.lower_value_as(argument, Some(arch))?);
                continue;
            }
            let mut lowered = self.lower_call_argument(argument, variadic)?;
            if let Some(stand_in) = boundary
                .as_ref()
                .and_then(|boundary| boundary.argument(index))
            {
                lowered = stand_in.encode(self.lower_type(&argument.ty)?, lowered);
            }
            if !variadic
                && matches!(callee, ir::Callee::Direct(id) if self.tables.support_functions.contains_key(id))
            {
                let ir::Callee::Direct(id) = callee else {
                    unreachable!()
                };
                let support = &self.tables.support_functions[id];
                let expected = crate::libc_catalog::parameters(&support.shape)[index].to_string();
                let vector = support.vectors.parameters.get(index).copied().flatten();
                lowered = self.support_argument(argument, lowered, &expected, vector)?;
            } else if !variadic
                && known.is_none()
                && boundary
                    .as_ref()
                    .and_then(|boundary| boundary.argument(index))
                    .is_none()
                && let ir::Type::Function { parameters, .. } = self.tables.resolve_type(signature)
                && let Some(param_ty) = parameters.get(index)
            {
                let expected = self.lower_type(param_ty)?;
                if matches!(expected, rust::Type::Prim(_))
                    && libc_symbols::unexplicit_integer_literal(argument, self.tables.macro_values)
                {
                    lowered = crate::backend::engine::fit_literal(lowered, &expected);
                }
            }
            args.push(lowered);
        }
        separate_elements(&mut args, &borrowed);
        let mut evaluated = Vec::new();
        if let Some(first_borrow) = borrowed.iter().map(|&(index, _)| index).min() {
            let exclusive = borrowed.iter().any(|&(_, mutable)| mutable);
            let unborrowed = |name: &rust::Ident| {
                !exclusive
                    || borrowed
                        .iter()
                        .all(|&(index, _)| !args[index].reads_var(name.as_str()))
            };
            let mut pinned: Vec<usize> = args
                .iter()
                .enumerate()
                .filter(|&(index, arg)| {
                    !borrowed.iter().any(|&(borrow, _)| borrow == index)
                        && !kept.contains(&index)
                        && (holes.contains(&index) || !independent_argument(arg, &unborrowed))
                })
                .map(|(index, _)| index)
                .collect();
            if pinned.last().is_some_and(|&last| last < first_borrow) {
                pinned.clear();
            }
            for index in pinned {
                let arg = &mut args[index];
                let temp = self.next_temp();
                evaluated.push(Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    temp.clone(),
                    false,
                    None,
                    Some(std::mem::replace(arg, Expr::var(temp.as_str().into()))),
                ));
            }
        }
        if evaluated.is_empty()
            && let Some(known) = known
            && let Some(lowered) =
                self.lower_known_call(known, arguments, &args, signature, discarded)?
        {
            return Ok(lowered);
        }
        if let Some(boundary) = &boundary
            && boundary.rearranges()
        {
            let mut sources: Vec<usize> = (0..arguments.len())
                .filter(|&index| {
                    !matches!(callee, ir::Callee::Direct(id) if self.tables.length_parameter(*id, index).is_some())
                })
                .collect();
            let captured = args.len() - sources.len();
            sources.splice(0..0, std::iter::repeat_n(usize::MAX, captured));
            args = self.native_arguments(boundary, args, sources, return_type, &mut evaluated)?;
        }
        let func = if specialize {
            let mut to = self.promoted_call_type(rust::Abi::CUnwind, arguments, return_type)?;
            if let Some(boundary) = &boundary {
                to = boundary.retype(to);
            }
            let from = rust::Type::Ptr {
                mutable: false,
                inner: Box::new(rust::Type::Unit),
            };
            let recv = Expr::Transmute {
                expr: Box::new(Expr::cast(func, from.clone())),
                from,
                to,
            };
            Expr::MethodCall {
                recv: Box::new(recv),
                method: "unwrap".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            }
        } else {
            func
        };
        let names = &self.tables.names;
        let call = Expr::Call {
            func: Box::new(func),
            args,
            binding: match callee {
                ir::Callee::Direct(id) if !specialize => CallBinding::Direct {
                    identity: names[id].identity,
                    canonical_type: None,
                    trusted_declaration: None,
                    trusted_headers: Default::default(),
                },
                ir::Callee::Direct(_) | ir::Callee::Indirect(_) => CallBinding::Indirect,
            },
            unsafe_: rust::Unsafe(false),
        };
        let call = if matches!(callee, ir::Callee::Direct(id) if self.tables.support_functions.contains_key(id))
        {
            let ir::Callee::Direct(id) = callee else {
                unreachable!()
            };
            if let Some(vector) = self.tables.support_functions[id].vectors.ret
                && let ir::Type::Function {
                    return_type: Some(ret),
                    variadic: _,
                    convention: _,
                    ..
                } = self.tables.resolve_type(signature)
            {
                Expr::Transmute {
                    from: rust::Type::Custom(vector.rust_path(self.tables.target.pointer_width)),
                    to: self.lower_type(ret)?,
                    expr: Box::new(call),
                }
            } else if let ir::Type::Function {
                return_type: Some(ret),
                variadic: _,
                convention: _,
                ..
            } = self.tables.resolve_type(signature)
                && support_result_needs_cast(self.tables.resolve_type(ret))
                && !matches!(callee, ir::Callee::Direct(id) if self.tables.support_functions[id].shape.ends_with(" -> !"))
            {
                Expr::cast(call, {
                    let c = if let ir::Callee::Direct(id) = callee {
                        self.tables.c_types.bindings.get(id).and_then(|c| {
                            match self.tables.c_types.types.canonical_kind(*c) {
                                slate_ir::ctype::CTypeKind::Function {
                                    ret,
                                    variadic: _,
                                    convention: _,
                                    ..
                                } => Some(*ret),
                                _ => None,
                            }
                        })
                    } else {
                        None
                    };
                    self.lower_c_type(ret, c)?
                })
            } else {
                call
            }
        } else {
            call
        };
        let call = match (boundary.and_then(|boundary| boundary.result), return_type) {
            (Some(stand_in), Some(ret)) => stand_in.decode(self.lower_type(ret)?, call),
            _ => call,
        };
        let names = &self.tables.names;
        let unsafe_call = match callee {
            ir::Callee::Direct(id) => names.get(id).is_some_and(|name| name.is_unsafe),
            ir::Callee::Indirect(_) => true,
        };
        let call = if unsafe_call { unsafe_op(call) } else { call };
        Ok(if evaluated.is_empty() {
            call
        } else {
            Expr::Block(Box::new(rust::Block {
                stmts: evaluated,
                tail: Some(Box::new(call)),
            }))
        })
    }

    fn native_arguments(
        &mut self,
        boundary: &AbiBoundary,
        mut args: Vec<Expr>,
        sources: Vec<usize>,
        return_type: Option<&ir::Type>,
        evaluated: &mut Vec<Stmt>,
    ) -> Result<Vec<Expr>> {
        let slots = boundary.slots(sources);
        let spread = if boundary.reorders() {
            args.len()
        } else {
            slots
                .iter()
                .filter_map(|slot| match slot {
                    Slot::Chunk(position, _) => Some(position + 1),
                    _ => None,
                })
                .max()
                .unwrap_or(0)
        };
        for arg in &mut args[..spread] {
            if matches!(arg, Expr::Value(_)) {
                continue;
            }
            let temp = self.next_temp();
            evaluated.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                temp.clone(),
                false,
                None,
                Some(std::mem::replace(arg, Expr::var(temp.as_str().into()))),
            ));
        }
        let mut native = Vec::with_capacity(slots.len());
        for slot in slots {
            native.push(match (slot, return_type) {
                (Slot::VfpPad(_), _) => Expr::Value(rust::RustValue::Float(0.0.into())),
                (Slot::IntegerPad(_), _) | (Slot::Result, None) => {
                    Expr::Value(rust::RustValue::I64(0))
                }
                (Slot::Argument(position), _) => args[position].clone(),
                (Slot::Chunk(position, n), _) => Expr::TupleField {
                    base: Box::new(args[position].clone()),
                    index: n,
                },
                (Slot::Result, Some(ret)) => {
                    let record = self.lower_type(ret)?;
                    let temp = self.next_temp();
                    evaluated.push(Stmt::local(
                        rust::LocalOrigin::Synthetic,
                        temp.clone(),
                        true,
                        Some(record.clone()),
                        Some(values::zeroed()),
                    ));
                    Expr::cast(
                        Expr::AddrOf {
                            mutable: true,
                            expr: Box::new(Expr::var(temp.as_str().into())),
                        },
                        abi_boundary::mutable_pointer(rust::Type::Prim(Prim::U8)),
                    )
                }
            });
        }
        Ok(native)
    }

    pub(super) fn lower_call_argument(
        &mut self,
        argument: &ir::Value,
        variadic: bool,
    ) -> Result<Expr> {
        let lowered = self.lower_value(argument)?;
        if !variadic {
            return Ok(lowered);
        }
        let ty = self.lower_type(&argument.ty)?;
        Ok(match ty {
            rust::Type::FnPtr { .. } => {
                convert_function_pointer(ty, byte_pointer_type(), Box::new(lowered))
            }
            rust::Type::Prim(Prim::I8 | Prim::I16) => {
                Expr::cast(lowered, rust::Type::Prim(Prim::I32))
            }
            rust::Type::Prim(Prim::U8 | Prim::U16) => {
                Expr::cast(lowered, rust::Type::Prim(Prim::U32))
            }
            _ => lowered,
        })
    }

    pub(super) fn call_c_bridge(
        &mut self,
        name: String,
        params: Vec<rust::Type>,
        ret: rust::Type,
        args: Vec<Expr>,
        identity: FunctionIdentity,
    ) -> Expr {
        self.declare_c_bridge(name.clone(), params, ret, identity);
        unsafe_op(Expr::Call {
            func: Box::new(Expr::var(name.into())),
            args,
            binding: match identity {
                FunctionIdentity::Known(_) => CallBinding::Direct {
                    identity,
                    canonical_type: None,
                    trusted_declaration: None,
                    trusted_headers: Default::default(),
                },
                FunctionIdentity::HeaderInline | FunctionIdentity::Unknown => {
                    CallBinding::Generated
                }
            },
            unsafe_: rust::Unsafe(false),
        })
    }

    pub(super) fn declare_c_bridge(
        &mut self,
        name: String,
        params: Vec<rust::Type>,
        ret: rust::Type,
        identity: FunctionIdentity,
    ) {
        self.dependencies
            .bridges
            .entry(name.clone())
            .or_insert_with(|| rust::ExternFnDecl {
                attrs: Vec::new(),
                name: name.clone(),
                identity,
                declared_type: None,
                trusted_headers: Default::default(),
                params: params
                    .into_iter()
                    .enumerate()
                    .map(|(index, ty)| FnParam {
                        comments: Vec::new(),
                        name: format!("_{index}"),
                        mutable: false,
                        ty,
                        spelling: Default::default(),
                    })
                    .collect(),
                variadic: false,
                ret: (!matches!(ret, rust::Type::Unit)).then_some(ret),
                noreturn: false,
                safe: false,
            });
    }
}

#[expect(
    slate::sensitive_wildcard,
    reason = "support functions return their Rust spelling of a number or pointer, cast to the C type; any other result type is returned as is"
)]
fn support_result_needs_cast(ty: &ir::Type) -> bool {
    matches!(ty, ir::Type::Numeric(_) | ir::Type::Pointer { .. })
}
