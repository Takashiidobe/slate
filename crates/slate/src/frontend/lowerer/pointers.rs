use super::*;

impl Tables<'_> {
    pub(super) fn pointer_int_round_trip_root<'v>(
        &self,
        value: &'v ir::Value,
    ) -> Option<&'v ir::Value> {
        let ValueKind::Convert {
            kind: ir::ConversionKind::IntToPtr,
            operand,
            ..
        } = &value.node.value
        else {
            return None;
        };
        let mut current: &ir::Value = operand;
        loop {
            match self.resolve_type(&current.ty) {
                ir::Type::Pointer { .. } => {}
                ir::Type::Numeric(ir::NumericType::Integer { width, .. })
                    if *width == self.target.pointer_width => {}
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "an address survives only through pointers and pointer-width integers; any other step ends the provenance walk"
                )]
                _ => return None,
            }
            match &current.node.value {
                ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
                    current = operand;
                }
                _ => break,
            }
        }
        matches!(self.resolve_type(&current.ty), ir::Type::Pointer { .. }).then_some(current)
    }

    pub(super) fn null_address_offset(&self, value: &ir::Value) -> Option<u64> {
        match &value.node.value {
            ValueKind::Null => Some(0),
            ValueKind::Convert { operand, .. }
                if matches!(self.resolve_type(&value.ty), ir::Type::Pointer { .. })
                    && matches!(self.resolve_type(&operand.ty), ir::Type::Pointer { .. }) =>
            {
                self.null_address_offset(operand)
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                self.null_place_offset(place)
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                ..
            } => {
                let base = i128::from(self.null_address_offset(pointer)?);
                let (size, _) = self.storage_of(element)?;
                let delta = self.fold_integer(amount)?.checked_mul(i128::from(size))?;
                let offset = if *subtract {
                    base.checked_sub(delta)?
                } else {
                    base.checked_add(delta)?
                };
                u64::try_from(offset).ok()
            }
            _ => None,
        }
    }

    pub(super) fn null_place_offset(&self, place: &ir::Place) -> Option<u64> {
        match &place.kind {
            PlaceKind::Deref(pointer) => self.null_address_offset(pointer),
            PlaceKind::Field {
                base,
                index,
                bits: None,
            } => {
                let ir::Type::Defined(id) = self.resolve_type(&base.ty) else {
                    return None;
                };
                let ir::TypeDefinitionKind::Record {
                    layout: Some(layout),
                    ..
                } = &self.types.get(id)?.kind
                else {
                    return None;
                };
                self.null_place_offset(base)?
                    .checked_add(*layout.offsets.get(*index)?)
            }
            _ => None,
        }
    }
}

pub(super) fn byte_pointer_type() -> rust::Type {
    rust::Type::Ptr {
        mutable: false,
        inner: Box::new(rust::Type::Prim(Prim::U8)),
    }
}

pub(super) fn convert_function_pointer(from: rust::Type, to: rust::Type, expr: Box<Expr>) -> Expr {
    let usize_ty = rust::Type::Prim(Prim::Usize);
    match (&from, &to) {
        (rust::Type::FnPtr { .. }, _) | (_, rust::Type::FnPtr { .. }) if from == to => *expr,
        (rust::Type::FnPtr { .. }, rust::Type::Ptr { .. } | rust::Type::FnPtr { .. })
        | (rust::Type::Ptr { .. }, rust::Type::FnPtr { .. }) => Expr::Transmute { from, to, expr },
        (rust::Type::FnPtr { .. }, _) => Expr::cast(
            Expr::Transmute {
                from,
                to: usize_ty,
                expr,
            },
            to,
        ),
        (_, rust::Type::FnPtr { .. }) => Expr::Transmute {
            from: usize_ty.clone(),
            to,
            expr: Box::new(Expr::cast(*expr, usize_ty)),
        },
        _ => Expr::cast(*expr, to),
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn byte_pointer(&mut self, pointer: &ir::Value) -> Result<Expr> {
        let expr = Box::new(self.lower_value(pointer)?);
        Ok(match self.lower_type(&pointer.ty)? {
            from @ rust::Type::FnPtr { .. } => Expr::Transmute {
                from,
                to: byte_pointer_type(),
                expr,
            },
            _ => Expr::cast(*expr, byte_pointer_type()),
        })
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "variably modified, void and function elements need their own stride; every other element type is offset in units of itself"
    )]
    pub(super) fn lower_pointer_offset(
        &mut self,
        value: &ir::Value,
        pointer: &ir::Value,
        amount: &ir::Value,
        subtract: bool,
        element: &ir::Type,
        wrap: bool,
    ) -> Result<Expr> {
        let lowered = self.lower_value(amount)?;
        let isize_max = u64::MAX >> (65 - u64::from(self.tables.target.pointer_width));
        let literal = match &lowered {
            Expr::Cast { expr, .. } => match **expr {
                Expr::Value(rust::RustValue::U128(number) | rust::RustValue::Radix(number, _)) => {
                    u64::try_from(number).ok()
                }
                Expr::Value(rust::RustValue::Byte(byte)) => Some(u64::from(byte)),
                Expr::Value(rust::RustValue::I128(number)) => u64::try_from(number).ok(),
                Expr::Value(rust::RustValue::I64(number)) => u64::try_from(number).ok(),
                Expr::Value(rust::RustValue::Usize(number)) => u64::try_from(number).ok(),
                _ => None,
            },
            _ => None,
        }
        .filter(|&number| number <= isize_max);
        let unsigned = literal.is_some()
            || matches!(
                self.tables.resolve_type(&amount.ty).integer_bits(),
                Some((_, false))
            );
        let offset = cast_integer(lowered.clone(), rust::Type::Prim(Prim::Isize));
        let offset = if subtract {
            Expr::Unary {
                op: rust::UnaryOp::Neg,
                expr: Box::new(offset),
            }
        } else {
            offset
        };
        let (method, index) = if unsigned {
            let index = match literal {
                Some(number) => Expr::Value(match &lowered {
                    Expr::Cast { expr, .. } => match **expr {
                        Expr::Value(radix @ rust::RustValue::Radix(..)) => radix,
                        _ => rust::RustValue::I64(number as i64),
                    },
                    _ => rust::RustValue::I64(number as i64),
                }),
                None => Expr::cast(lowered, rust::Type::Prim(Prim::Usize)),
            };
            (if subtract { "sub" } else { "add" }, index)
        } else {
            ("offset", offset.clone())
        };
        let atomic_stride = match self.tables.resolve_type(&pointer.ty) {
            ir::Type::Pointer { access, .. } if access.atomic => {
                self.tables.atomic_element_stride(element)
            }
            _ => None,
        };
        Ok(match element {
            _ if let Some(stride) = atomic_stride => {
                let bytes = Expr::Value(rust::RustValue::I64(stride as i64));
                if wrap || self.in_static_initializer {
                    Expr::MethodCall {
                        recv: Box::new(self.lower_value(pointer)?),
                        method: "wrapping_byte_offset".into(),
                        args: vec![Expr::Binary {
                            op: BinOp::Mul,
                            lhs: Box::new(offset),
                            rhs: Box::new(Expr::cast(bytes, rust::Type::Prim(Prim::Isize))),
                        }],
                        unsafe_: rust::Unsafe(false),
                    }
                } else if unsigned {
                    unsafe_op(Expr::MethodCall {
                        recv: Box::new(self.lower_value(pointer)?),
                        method: if subtract { "byte_sub" } else { "byte_add" }.into(),
                        args: vec![Expr::Binary {
                            op: BinOp::Mul,
                            lhs: Box::new(Expr::cast(index, rust::Type::Prim(Prim::Usize))),
                            rhs: Box::new(Expr::cast(bytes, rust::Type::Prim(Prim::Usize))),
                        }],
                        unsafe_: rust::Unsafe(false),
                    })
                } else {
                    unsafe_op(Expr::MethodCall {
                        recv: Box::new(self.lower_value(pointer)?),
                        method: "byte_offset".into(),
                        args: vec![Expr::Binary {
                            op: BinOp::Mul,
                            lhs: Box::new(offset),
                            rhs: Box::new(Expr::cast(bytes, rust::Type::Prim(Prim::Isize))),
                        }],
                        unsafe_: rust::Unsafe(false),
                    })
                }
            }
            _ if wrap && self.tables.variably_modified(element) => Expr::MethodCall {
                recv: Box::new(self.lower_value(pointer)?),
                method: "wrapping_byte_offset".into(),
                args: vec![Expr::Binary {
                    op: BinOp::Mul,
                    lhs: Box::new(offset),
                    rhs: Box::new(self.runtime_stride(element)?),
                }],
                unsafe_: rust::Unsafe(false),
            },
            _ if self.tables.variably_modified(element) => unsafe_op(Expr::MethodCall {
                recv: Box::new(self.lower_value(pointer)?),
                method: "byte_offset".into(),
                args: vec![Expr::Binary {
                    op: BinOp::Mul,
                    lhs: Box::new(offset),
                    rhs: Box::new(self.runtime_stride(element)?),
                }],
                unsafe_: rust::Unsafe(true),
            }),
            ir::Type::Void => Expr::cast(
                unsafe_op(Expr::MethodCall {
                    recv: Box::new(self.byte_pointer(pointer)?),
                    method: if wrap
                        || self.in_static_initializer
                        || matches!(pointer.node.value, ValueKind::LabelAddress(_))
                    {
                        "wrapping_offset"
                    } else {
                        method
                    }
                    .into(),
                    args: vec![if wrap
                        || self.in_static_initializer
                        || matches!(pointer.node.value, ValueKind::LabelAddress(_))
                    {
                        offset
                    } else {
                        index
                    }],
                    unsafe_: rust::Unsafe(false),
                }),
                self.lower_value_type(value)?,
            ),
            ir::Type::Function { .. } => Expr::Transmute {
                from: byte_pointer_type(),
                to: self.lower_type(&value.ty)?,
                expr: Box::new(Expr::MethodCall {
                    recv: Box::new(self.byte_pointer(pointer)?),
                    method: "wrapping_offset".into(),
                    args: vec![offset],
                    unsafe_: rust::Unsafe(false),
                }),
            },
            _ if let ir::Type::Pointer { pointee, .. } = self.tables.resolve_type(&pointer.ty)
                && self.lower_type(pointee)? != self.lower_type(element)? =>
            {
                let stride_pointer = rust::Type::Ptr {
                    mutable: false,
                    inner: Box::new(self.lower_type(element)?),
                };
                let recv = Box::new(Expr::cast(self.lower_value(pointer)?, stride_pointer));
                let offset = if wrap || self.in_static_initializer {
                    Expr::MethodCall {
                        recv,
                        method: "wrapping_offset".into(),
                        args: vec![offset],
                        unsafe_: rust::Unsafe(false),
                    }
                } else {
                    unsafe_op(Expr::MethodCall {
                        recv,
                        method: method.into(),
                        args: vec![index],
                        unsafe_: rust::Unsafe(false),
                    })
                };
                Expr::cast(offset, self.lower_value_type(value)?)
            }
            _ if wrap || self.in_static_initializer => Expr::MethodCall {
                recv: Box::new(self.lower_value(pointer)?),
                method: "wrapping_offset".into(),
                args: vec![offset],
                unsafe_: rust::Unsafe(false),
            },
            _ => unsafe_op(Expr::MethodCall {
                recv: Box::new(self.lower_value(pointer)?),
                method: method.into(),
                args: vec![index],
                unsafe_: rust::Unsafe(false),
            }),
        })
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "variably modified, void and function elements need their own stride; every other element type is measured in units of itself"
    )]
    pub(super) fn lower_pointer_difference(
        &mut self,
        value: &ir::Value,
        left: &ir::Value,
        right: &ir::Value,
        element: &ir::Type,
    ) -> Result<Expr> {
        let atomic_stride = match (
            self.tables.resolve_type(&left.ty),
            self.tables.resolve_type(&right.ty),
        ) {
            (ir::Type::Pointer { access, .. }, _) | (_, ir::Type::Pointer { access, .. })
                if access.atomic =>
            {
                self.tables.atomic_element_stride(element)
            }
            _ => None,
        };
        if let (Some(left), Some(right)) = (
            self.tables.null_address_offset(left),
            self.tables.null_address_offset(right),
        ) {
            let stride = match element {
                ir::Type::Void | ir::Type::Function { .. } => 1,
                _ => atomic_stride
                    .or_else(|| self.tables.storage_of(element).map(|(size, _)| size))
                    .filter(|size| *size != 0)
                    .ok_or_else(|| unsupported_value(value))?,
            };
            return Ok(Expr::cast(
                Expr::Value(rust::RustValue::I128(
                    (i128::from(left) - i128::from(right)) / i128::from(stride),
                )),
                self.lower_value_type(value)?,
            ));
        }
        Ok(match element {
            _ if let Some(stride) = atomic_stride => Expr::cast(
                Expr::Binary {
                    op: BinOp::Div,
                    lhs: Box::new(unsafe_op(Expr::MethodCall {
                        recv: Box::new(self.byte_pointer(left)?),
                        method: "offset_from".into(),
                        args: vec![self.byte_pointer(right)?],
                        unsafe_: rust::Unsafe(true),
                    })),
                    rhs: Box::new(Expr::Value(rust::RustValue::I64(stride as i64))),
                },
                self.lower_value_type(value)?,
            ),
            _ if self.tables.variably_modified(element) => Expr::cast(
                Expr::Binary {
                    op: BinOp::Div,
                    lhs: Box::new(unsafe_op(Expr::MethodCall {
                        recv: Box::new(self.byte_pointer(left)?),
                        method: "offset_from".into(),
                        args: vec![self.byte_pointer(right)?],
                        unsafe_: rust::Unsafe(true),
                    })),
                    rhs: Box::new(self.runtime_stride(element)?),
                },
                self.lower_value_type(value)?,
            ),
            ir::Type::Void => Expr::cast(
                unsafe_op(Expr::MethodCall {
                    recv: Box::new(self.byte_pointer(left)?),
                    method: "offset_from".into(),
                    args: vec![self.byte_pointer(right)?],
                    unsafe_: rust::Unsafe(true),
                }),
                self.lower_value_type(value)?,
            ),
            ir::Type::Function { .. } => Expr::cast(
                Expr::MethodCall {
                    recv: Box::new(Expr::cast(
                        self.byte_pointer(left)?,
                        rust::Type::Prim(Prim::Isize),
                    )),
                    method: "wrapping_sub".into(),
                    args: vec![Expr::cast(
                        self.byte_pointer(right)?,
                        rust::Type::Prim(Prim::Isize),
                    )],
                    unsafe_: rust::Unsafe(false),
                },
                self.lower_value_type(value)?,
            ),
            _ => Expr::cast(
                unsafe_op(Expr::MethodCall {
                    recv: Box::new(self.lower_value(left)?),
                    method: "offset_from".into(),
                    args: vec![Expr::cast(
                        self.lower_value(right)?,
                        self.lower_value_type(left)?,
                    )],
                    unsafe_: rust::Unsafe(true),
                }),
                self.lower_value_type(value)?,
            ),
        })
    }

    pub(super) fn lower_typed_function_address(&mut self, value: &ir::Value) -> Result<Expr> {
        let lowered = self.lower_value(value)?;
        let names_function_item = matches!(&lowered, Expr::Call { func, .. } if matches!(&**func, Expr::Var { name, .. } if name.as_str() == "Some"));
        if !names_function_item && self.outer_macro_argument(value).is_none() {
            return Ok(lowered);
        }
        Ok(Expr::Block(Box::new(rust::Block {
            stmts: vec![Stmt::local(
                rust::LocalOrigin::Synthetic,
                "__slate_function",
                false,
                Some(self.lower_type(&value.ty)?),
                Some(lowered),
            )],
            tail: Some(Box::new(Expr::var("__slate_function".into()))),
        })))
    }

    pub(super) fn lower_null(&mut self, value: &ir::Value) -> Result<Expr> {
        if matches!(&value.ty, ir::Type::Pointer { pointee, space: _, .. } if matches!(**pointee, ir::Type::Function { .. }))
        {
            self.lower_type(&value.ty)?;
            return Ok(Expr::var("None".into()));
        }
        let rust::Type::Ptr { mutable, inner } = self.lower_value_type(value)? else {
            return Err(unsupported_value(value));
        };
        Ok(Expr::typed_null(mutable, *inner))
    }
}
