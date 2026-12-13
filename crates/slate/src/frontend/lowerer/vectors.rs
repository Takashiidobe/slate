use super::*;

const SLATE_VECTOR: &str = "__slate_vector::__SlateVector";

pub(super) fn slate_vector_type(
    lane: rust::Type,
    lanes: u64,
    alignment: u64,
) -> Option<rust::Type> {
    if !matches!(
        lane,
        rust::Type::Prim(
            Prim::I8
                | Prim::U8
                | Prim::I16
                | Prim::U16
                | Prim::I32
                | Prim::U32
                | Prim::I64
                | Prim::U64
                | Prim::I128
                | Prim::U128
                | Prim::F16
                | Prim::F32
                | Prim::F64
        )
    ) {
        return None;
    }
    slate_vector_of(lane, lanes, alignment)
}

pub(super) fn slate_vector_of(lane: rust::Type, lanes: u64, alignment: u64) -> Option<rust::Type> {
    if !alignment.is_power_of_two() || alignment > 4096 {
        return None;
    }
    Some(rust::Type::Generic {
        name: SLATE_VECTOR.into(),
        args: vec![
            lane,
            rust::Type::Custom(lanes.to_string()),
            rust::Type::Custom(format!("__slate_vector::Align{alignment}")),
        ],
    })
}

pub(super) fn is_slate_vector(ty: &rust::Type) -> bool {
    matches!(ty, rust::Type::Generic { name, .. } if name == SLATE_VECTOR)
}

pub(super) fn vector_constructor(ty: &rust::Type, method: &str) -> Expr {
    let base = if is_slate_vector(ty) {
        SLATE_VECTOR
    } else {
        "core::simd::Simd"
    };
    Expr::var(format!("{base}::{method}").into())
}

fn simd_mask_vector(operand: &rust::Type) -> Option<rust::Type> {
    let (rust::Type::Prim(lane), lanes) = intrinsics::simd_parts(operand)? else {
        return None;
    };
    let lane = match lane {
        Prim::I8 | Prim::U8 => Prim::I8,
        Prim::I16 | Prim::U16 | Prim::F16 => Prim::I16,
        Prim::I32 | Prim::U32 | Prim::F32 => Prim::I32,
        Prim::I64 | Prim::U64 | Prim::F64 => Prim::I64,
        _ => return None,
    };
    intrinsics::simd_type(rust::Type::Prim(lane), lanes)
}

fn map_vector_lanes(ty: &rust::Type, vector: Expr, map: Expr) -> Expr {
    let lanes = Expr::MethodCall {
        recv: Box::new(vector),
        method: "to_array".into(),
        args: Vec::new(),
        unsafe_: rust::Unsafe(false),
    };
    Expr::Call {
        func: Box::new(vector_constructor(ty, "from_array")),
        args: vec![Expr::MethodCall {
            recv: Box::new(lanes),
            method: "map".into(),
            args: vec![map],
            unsafe_: rust::Unsafe(false),
        }],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(false),
    }
}

impl Tables<'_> {
    pub(super) fn vector_element(&self, ty: &ir::Type) -> Option<ir::NumericType> {
        match self.resolve_type(ty) {
            ir::Type::Vector {
                element,
                scalable: _,
                ..
            } => Some(*element),
            _ => None,
        }
    }
}

fn lane_index(lane: u32) -> Expr {
    Expr::Value(rust::RustValue::U128(lane.into()))
}

fn swizzle_lane_access(address: Expr, lane: Expr, method: &str, args: Vec<Expr>) -> Expr {
    unsafe_op(Expr::MethodCall {
        recv: Box::new(Expr::MethodCall {
            recv: Box::new(address),
            method: "add".into(),
            args: vec![lane],
            unsafe_: rust::Unsafe(true),
        }),
        method: method.into(),
        args,
        unsafe_: rust::Unsafe(true),
    })
}

impl FunctionLowerer<'_, '_> {
    fn swizzle_access(
        &mut self,
        place: &ir::Place,
        mutable: bool,
    ) -> Result<Option<(Expr, Vec<Expr>)>> {
        let (projection, index) = match &place.kind {
            PlaceKind::Lane { base, index } => (&**base, Some(&**index)),
            _ => (place, None),
        };
        let PlaceKind::Swizzle { base, lanes } = &projection.kind else {
            return Ok(None);
        };
        let unsupported = || Construct::Place {
            ir: place.to_string(),
        };
        let mut base = &**base;
        let mut lanes = lanes.clone();
        while let PlaceKind::Swizzle {
            base: inner,
            lanes: mapping,
        } = &base.kind
        {
            for lane in &mut lanes {
                *lane = *mapping.get(*lane as usize).ok_or_else(unsupported)?;
            }
            base = inner;
        }

        let element = self
            .tables
            .vector_element(&base.ty)
            .ok_or_else(unsupported)?;
        let vector = self.lower_type(&base.ty)?;
        let element = match element {
            ir::NumericType::Float(ir::FloatType::BF16) => rust::Type::Prim(Prim::U16),
            _ => self.lower_type(&ir::Type::Numeric(element))?,
        };
        let address = Expr::cast(
            Expr::cast(
                self.lower_address(base, mutable)?,
                rust::Type::Ptr {
                    mutable,
                    inner: Box::new(vector),
                },
            ),
            rust::Type::Ptr {
                mutable,
                inner: Box::new(element),
            },
        );
        let lanes: Vec<_> = lanes.into_iter().map(lane_index).collect();
        let lanes = match index {
            Some(index) => vec![Expr::Index {
                base: Box::new(Expr::ArrayLit(lanes)),
                index: Box::new(self.lower_index(index)?),
            }],
            None => lanes,
        };
        Ok(Some((address, lanes)))
    }

    pub(super) fn lower_swizzle_read(&mut self, place: &ir::Place) -> Result<Option<Expr>> {
        let Some((address, lanes)) = self.swizzle_access(place, false)? else {
            return Ok(None);
        };
        let mut stmts = Vec::new();
        let address = self.bind(&mut stmts, address);
        let mut reads = lanes
            .into_iter()
            .map(|lane| swizzle_lane_access(address.clone(), lane, "read_unaligned", Vec::new()));
        let result = if matches!(place.kind, PlaceKind::Lane { .. }) {
            reads.next().ok_or_else(|| Construct::Place {
                ir: place.to_string(),
            })?
        } else {
            let ty = self.lower_type(&place.ty)?;
            let name = self.next_temp();
            stmts.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                name.clone(),
                false,
                Some(ty.clone()),
                Some(Expr::Call {
                    func: Box::new(vector_constructor(&ty, "from_array")),
                    args: vec![Expr::ArrayLit(reads.collect())],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ));
            Expr::var(name.as_str().into())
        };
        Ok(Some(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(result)),
        }))))
    }

    pub(super) fn lower_swizzle_write(
        &mut self,
        place: &ir::Place,
        value: &Expr,
    ) -> Result<Option<Stmt>> {
        let Some((address, lanes)) = self.swizzle_access(place, true)? else {
            return Ok(None);
        };
        let mut body = Vec::new();
        let operand = self.bind(&mut body, value.clone());
        let address = self.bind(&mut body, address);
        for (index, lane) in lanes.into_iter().enumerate() {
            let value = if matches!(place.kind, PlaceKind::Lane { .. }) {
                operand.clone()
            } else {
                Expr::Index {
                    base: Box::new(operand.clone()),
                    index: Box::new(Expr::Value(rust::RustValue::U128(index as u128))),
                }
            };
            body.push(Stmt::Expr(swizzle_lane_access(
                address.clone(),
                lane,
                "write_unaligned",
                vec![value],
            )));
        }
        Ok(Some(Stmt::Scope { body }))
    }

    pub(super) fn lower_elementwise_abs(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [operand] = arguments else {
            return Err(unsupported_value(value));
        };
        let vector = self.tables.vector_element(&value.ty);
        let element = match vector {
            Some(element) => element,
            None => match self.tables.resolve_type(&value.ty) {
                ir::Type::Numeric(numeric) => *numeric,
                _ => return Err(unsupported_value(value)),
            },
        };
        if vector.is_none()
            && let ir::NumericType::Integer {
                signed,
                bit_precise: true,
                ..
            } = element
        {
            let lowered = self.lower_value(operand)?;
            if !signed {
                return Ok(lowered);
            }
            let absolute = Expr::MethodCall {
                recv: Box::new(lowered),
                method: "wrapping_abs".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            };
            return if self.tables.wide_int(&value.ty).is_some() {
                Ok(absolute)
            } else {
                self.narrow_integer(absolute, &value.ty)
            };
        }
        let lane = |recv: Expr| -> Result<Expr> {
            let method = match element {
                ir::NumericType::Integer { signed: true, .. } => "wrapping_abs",
                ir::NumericType::Integer { signed: false, .. } => return Ok(recv),
                ir::NumericType::Float(ir::FloatType::F32 | ir::FloatType::F64) => "abs",
                _ => return Err(unsupported_value(value)),
            };
            Ok(Expr::MethodCall {
                recv: Box::new(recv),
                method: method.into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            })
        };
        let lowered = self.lower_value(operand)?;
        if vector.is_none() {
            return lane(lowered);
        }
        Ok(map_vector_lanes(
            &self.lower_type(&value.ty)?,
            lowered,
            Expr::Closure {
                params: vec!["__lane".into()],
                body: Box::new(lane(Expr::var("__lane".into()))?),
            },
        ))
    }

    pub(super) fn lower_elementwise_bitreverse(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [operand] = arguments else {
            return Err(unsupported_value(value));
        };
        let lowered = self.lower_value(operand)?;
        if self.tables.wide_int(&value.ty).is_some() {
            return Ok(Expr::MethodCall {
                recv: Box::new(lowered),
                method: "reverse_bits".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            });
        }

        let vector_element = self.tables.vector_element(&value.ty);
        let integer = vector_element.map_or_else(
            || self.tables.resolve_type(&value.ty).clone(),
            ir::Type::Numeric,
        );
        let ir::Type::Numeric(ir::NumericType::Integer { width, .. }) = integer else {
            return Err(unsupported_value(value));
        };
        let rust::Type::Prim(prim) = self.lower_type(&integer)? else {
            return Err(unsupported_value(value));
        };
        let padding = prim_width(prim) - width;
        let reverse_bits =
            Expr::var(format!("{}::reverse_bits", prim.resolved().spelling()).into());
        if vector_element.is_some() {
            if padding != 0 {
                return Err(unsupported_value(value));
            }
            return Ok(map_vector_lanes(
                &self.lower_type(&value.ty)?,
                lowered,
                reverse_bits,
            ));
        }

        let reversed = Expr::Call {
            func: Box::new(reverse_bits),
            args: vec![lowered],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        if padding == 0 {
            return Ok(reversed);
        }
        Ok(Expr::Binary {
            op: BinOp::Shr,
            lhs: Box::new(reversed),
            rhs: Box::new(Expr::Value(rust::RustValue::I64(i64::from(padding)))),
        })
    }

    pub(super) fn lower_bitint_funnel_shift(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
        left: bool,
    ) -> Result<Expr> {
        let [high, low, count] = arguments else {
            return Err(unsupported_value(value));
        };
        if self.tables.wide_int(&value.ty).is_some() {
            return Ok(Expr::MethodCall {
                recv: Box::new(self.lower_value(high)?),
                method: if left { "funnel_shl" } else { "funnel_shr" }.into(),
                args: vec![self.lower_value(low)?, self.lower_value(count)?],
                unsafe_: rust::Unsafe(false),
            });
        }
        let ir::Type::Numeric(ir::NumericType::Integer { width, .. }) =
            *self.tables.resolve_type(&value.ty)
        else {
            return Err(unsupported_value(value));
        };
        if width > 64 {
            return Err(unsupported_value(value));
        }
        let mask = (1u128 << width) - 1;
        let mut bits = |operand: &ir::Value| -> Result<Expr> {
            Ok(Expr::Binary {
                op: BinOp::BitAnd,
                lhs: Box::new(Expr::cast(
                    self.lower_value(operand)?,
                    rust::Type::Prim(Prim::U128),
                )),
                rhs: Box::new(Expr::Value(rust::RustValue::U128(mask))),
            })
        };
        let width_literal = || Box::new(Expr::Value(rust::RustValue::I64(i64::from(width))));
        let concatenated = Expr::Binary {
            op: BinOp::BitOr,
            lhs: Box::new(Expr::Binary {
                op: BinOp::Shl,
                lhs: Box::new(bits(high)?),
                rhs: width_literal(),
            }),
            rhs: Box::new(bits(low)?),
        };
        let shift = Expr::Binary {
            op: BinOp::Rem,
            lhs: Box::new(bits(count)?),
            rhs: Box::new(Expr::Value(rust::RustValue::U128(u128::from(width)))),
        };
        let shifted = if left {
            Expr::Binary {
                op: BinOp::Shr,
                lhs: Box::new(Expr::Binary {
                    op: BinOp::Shl,
                    lhs: Box::new(concatenated),
                    rhs: Box::new(shift),
                }),
                rhs: width_literal(),
            }
        } else {
            Expr::Binary {
                op: BinOp::Shr,
                lhs: Box::new(concatenated),
                rhs: Box::new(shift),
            }
        };
        self.narrow_integer(shifted, &value.ty)
    }

    pub(super) fn lower_shuffle(
        &mut self,
        value: &ir::Value,
        left: &ir::Value,
        right: Option<&ir::Value>,
        mask: &ir::ShuffleMask,
    ) -> Result<Expr> {
        let lanes = match mask {
            ir::ShuffleMask::Lanes(lanes) => lanes,
            ir::ShuffleMask::Dynamic(mask) => {
                return self.lower_dynamic_shuffle(value, left, right, mask);
            }
        };
        let result = self.lower_type(&value.ty)?;
        let operands = std::iter::once(left).chain(right);
        if is_slate_vector(&result)
            || operands
                .clone()
                .map(|operand| self.lower_type(&operand.ty).map(|ty| is_slate_vector(&ty)))
                .collect::<Result<Vec<_>>>()?
                .contains(&true)
        {
            let width = match self.tables.resolve_type(&left.ty) {
                ir::Type::Vector {
                    lanes, scalable: _, ..
                } => u64::from(*lanes),
                _ => return Err(unsupported_value(value)),
            };
            let mut stmts = Vec::new();
            let mut sources = Vec::new();
            for operand in operands {
                let lowered = self.lower_value(operand)?;
                let array = Expr::MethodCall {
                    recv: Box::new(lowered),
                    method: "to_array".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                };
                sources.push(self.bind(&mut stmts, array));
            }
            let lanes = lanes
                .iter()
                .map(|lane| {
                    let lane = u64::from(lane.unwrap_or(0));
                    let (source, index) = if lane < width {
                        (sources.first(), lane)
                    } else {
                        (sources.get(1), lane - width)
                    };
                    Ok(Expr::Index {
                        base: Box::new(source.ok_or_else(|| unsupported_value(value))?.clone()),
                        index: Box::new(Expr::Value(rust::RustValue::U128(index.into()))),
                    })
                })
                .collect::<Result<Vec<_>>>()?;
            return Ok(Expr::Block(Box::new(rust::Block {
                stmts,
                tail: Some(Box::new(Expr::Call {
                    func: Box::new(vector_constructor(&result, "from_array")),
                    args: vec![Expr::ArrayLit(lanes)],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })),
            })));
        }
        let mut args = vec![self.lower_value(left)?];
        if let Some(right) = right {
            args.push(self.lower_value(right)?);
        }
        args.push(Expr::ArrayLit(
            lanes
                .iter()
                .map(|lane| Expr::Value(rust::RustValue::I64(i64::from(lane.unwrap_or(0)))))
                .collect(),
        ));
        Ok(Expr::Macro {
            name: "core::simd::simd_swizzle".into(),
            args,
        })
    }

    fn lower_dynamic_shuffle(
        &mut self,
        value: &ir::Value,
        left: &ir::Value,
        right: Option<&ir::Value>,
        mask: &ir::Value,
    ) -> Result<Expr> {
        let result = self.lower_type(&value.ty)?;
        let lane_count = |lowerer: &Self, ty: &ir::Type| match lowerer.tables.resolve_type(ty) {
            ir::Type::Vector {
                lanes,
                scalable: None,
                ..
            } => Ok(u64::from(*lanes)),
            _ => Err(unsupported_value(value)),
        };
        let width = lane_count(self, &left.ty)?;
        let result_lanes = lane_count(self, &mask.ty)?;
        let mut stmts = Vec::new();
        let mut to_array = |lowerer: &mut Self, operand: &ir::Value| -> Result<Expr> {
            let lowered = lowerer.lower_value(operand)?;
            let array = Expr::MethodCall {
                recv: Box::new(lowered),
                method: "to_array".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            };
            Ok(lowerer.bind(&mut stmts, array))
        };
        let mut sources = vec![to_array(self, left)?];
        if let Some(right) = right {
            sources.push(to_array(self, right)?);
        }
        let selectors = to_array(self, mask)?;
        let total = width * sources.len() as u64;
        if !total.is_power_of_two() {
            return Err(unsupported_value(value));
        }
        let mut pool = Vec::new();
        for source in &sources {
            for index in 0..width {
                pool.push(Expr::Index {
                    base: Box::new(source.clone()),
                    index: Box::new(Expr::Value(rust::RustValue::U128(index.into()))),
                });
            }
        }
        let pool = self.bind(&mut stmts, Expr::ArrayLit(pool));
        let lanes = (0..result_lanes)
            .map(|lane| {
                let selector = Expr::Index {
                    base: Box::new(selectors.clone()),
                    index: Box::new(Expr::Value(rust::RustValue::U128(lane.into()))),
                };
                Expr::Index {
                    base: Box::new(pool.clone()),
                    index: Box::new(Expr::Binary {
                        op: rust::BinOp::BitAnd,
                        lhs: Box::new(Expr::cast(selector, rust::Type::Prim(Prim::Usize))),
                        rhs: Box::new(Expr::Value(rust::RustValue::U128((total - 1).into()))),
                    }),
                }
            })
            .collect();
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::Call {
                func: Box::new(vector_constructor(&result, "from_array")),
                args: vec![Expr::ArrayLit(lanes)],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            })),
        })))
    }

    pub(super) fn lower_vector_compare(
        &mut self,
        value: &ir::Value,
        op: ir::CompareOp,
        left: &ir::Value,
        right: &ir::Value,
    ) -> Result<Expr> {
        let element = self
            .tables
            .vector_element(&value.ty)
            .ok_or_else(|| unsupported_value(value))?;
        let result = self.lower_type(&value.ty)?;
        let operand = self.lower_type(&left.ty)?;
        if operand == self.lower_type(&right.ty)?
            && simd_mask_vector(&operand).as_ref() == Some(&result)
        {
            let (compare, method) = match op {
                ir::CompareOp::Eq => ("SimdPartialEq", "simd_eq"),
                ir::CompareOp::Ne => ("SimdPartialEq", "simd_ne"),
                ir::CompareOp::Lt => ("SimdPartialOrd", "simd_lt"),
                ir::CompareOp::Le => ("SimdPartialOrd", "simd_le"),
                ir::CompareOp::Gt => ("SimdPartialOrd", "simd_gt"),
                ir::CompareOp::Ge => ("SimdPartialOrd", "simd_ge"),
            };
            let operand = crate::backend::codegen::type_to_string(&operand);
            return Ok(Expr::MethodCall {
                recv: Box::new(Expr::Call {
                    func: Box::new(Expr::var(
                        format!("<{operand} as core::simd::cmp::{compare}>::{method}").into(),
                    )),
                    args: vec![self.lower_value(left)?, self.lower_value(right)?],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
                method: "to_simd".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            });
        }
        let lane = self.lower_type(&ir::Type::Numeric(element))?;
        let mut stmts = Vec::new();
        let mut arrays = Vec::new();
        for operand in [left, right] {
            let lowered = self.lower_value(operand)?;
            let recv = if matches!(lowered, Expr::Var { .. }) {
                lowered
            } else {
                let vector = self.next_temp();
                stmts.push(Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    vector.clone(),
                    false,
                    Some(self.lower_type(&operand.ty)?),
                    Some(lowered),
                ));
                Expr::var(vector.into())
            };
            let array = Expr::MethodCall {
                recv: Box::new(recv),
                method: "to_array".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            };
            arrays.push(self.bind(&mut stmts, array));
        }
        let at = |array: &Expr| Expr::Index {
            base: Box::new(array.clone()),
            index: Box::new(Expr::var("__lane".into())),
        };
        let compare = Expr::Binary {
            op: match op {
                ir::CompareOp::Eq => BinOp::Eq,
                ir::CompareOp::Ne => BinOp::Ne,
                ir::CompareOp::Lt => BinOp::Lt,
                ir::CompareOp::Le => BinOp::Le,
                ir::CompareOp::Gt => BinOp::Gt,
                ir::CompareOp::Ge => BinOp::Ge,
            },
            lhs: Box::new(at(&arrays[0])),
            rhs: Box::new(at(&arrays[1])),
        };
        let mask = Expr::Unary {
            op: rust::UnaryOp::Neg,
            expr: Box::new(Expr::cast(compare, lane)),
        };
        let temp = self.next_temp();
        stmts.push(Stmt::local(
            rust::LocalOrigin::Synthetic,
            temp.clone(),
            false,
            Some(result.clone()),
            Some(Expr::Call {
                func: Box::new(vector_constructor(&result, "from_array")),
                args: vec![Expr::Call {
                    func: Box::new(Expr::var("core::array::from_fn".into())),
                    args: vec![Expr::Closure {
                        params: vec!["__lane".into()],
                        body: Box::new(mask),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            }),
        ));
        Ok(Expr::Block(Box::new(rust::Block {
            stmts,
            tail: Some(Box::new(Expr::var(temp.into()))),
        })))
    }

    pub(super) fn lower_vector_unary(
        &mut self,
        value: &ir::Value,
        op: ir::UnaryArithOp,
        operand: &ir::Value,
    ) -> Result<Expr> {
        let element = self
            .tables
            .vector_element(&value.ty)
            .ok_or_else(|| unsupported_value(value))?;
        let lowered = self.lower_value(operand)?;
        let fallback = is_slate_vector(&self.lower_type(&value.ty)?);
        Ok(match (op, element) {
            (ir::UnaryArithOp::Not, ir::NumericType::Integer { .. }) => Expr::Unary {
                op: rust::UnaryOp::Not,
                expr: Box::new(lowered),
            },
            (ir::UnaryArithOp::Neg, ir::NumericType::Integer { signed: false, .. })
                if !fallback =>
            {
                Expr::Binary {
                    op: BinOp::Sub,
                    lhs: Box::new(Expr::Call {
                        func: Box::new(Expr::var("core::simd::Simd::splat".into())),
                        args: vec![Expr::Value(rust::RustValue::I64(0))],
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(false),
                    }),
                    rhs: Box::new(lowered),
                }
            }
            (ir::UnaryArithOp::Neg, _) => Expr::Unary {
                op: rust::UnaryOp::Neg,
                expr: Box::new(lowered),
            },
            _ => return Err(unsupported_value(value)),
        })
    }

    pub(super) fn lower_vector_convert(
        &mut self,
        value: &ir::Value,
        kind: ir::ConversionKind,
        operand: &ir::Value,
    ) -> Result<Expr> {
        let (Some(from), Some(to)) = (
            self.tables.vector_element(&operand.ty),
            self.tables.vector_element(&value.ty),
        ) else {
            return Err(unsupported_value(value));
        };
        let lane_cast = matches!(
            kind,
            ir::ConversionKind::Widen
                | ir::ConversionKind::Truncate
                | ir::ConversionKind::Reinterpret
                | ir::ConversionKind::IntToFloat
                | ir::ConversionKind::FloatToInt
                | ir::ConversionKind::FloatWiden
                | ir::ConversionKind::FloatNarrow
        );
        if !lane_cast {
            return Err(unsupported_value(value));
        }
        let target = self.lower_type(&value.ty)?;
        let lane = self.lower_type(&ir::Type::Numeric(to))?;
        if is_slate_vector(&target) || is_slate_vector(&self.lower_type(&operand.ty)?) {
            let array = Expr::MethodCall {
                recv: Box::new(self.lower_value(operand)?),
                method: "to_array".into(),
                args: Vec::new(),
                unsafe_: rust::Unsafe(false),
            };
            return Ok(Expr::Call {
                func: Box::new(vector_constructor(&target, "from_array")),
                args: vec![Expr::MethodCall {
                    recv: Box::new(array),
                    method: "map".into(),
                    args: vec![Expr::Closure {
                        params: vec!["__lane".into()],
                        body: Box::new(Expr::cast(Expr::var("__lane".into()), lane)),
                    }],
                    unsafe_: rust::Unsafe(false),
                }],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            });
        }
        let trait_name = match from {
            ir::NumericType::Integer { signed: true, .. } => "SimdInt",
            ir::NumericType::Integer { signed: false, .. } => "SimdUint",
            ir::NumericType::Float(_) => "SimdFloat",
        };
        Ok(Expr::Call {
            func: Box::new(Expr::GenericPath {
                path: rust::Path::new(
                    ["core", "simd", "num", trait_name, "cast"].map(rust::Ident::from),
                ),
                type_args: vec![lane],
            }),
            args: vec![self.lower_value(operand)?],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        })
    }

    pub(super) fn lower_vector_select(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [mask, left, right] = arguments else {
            return Err(unsupported_value(value));
        };
        let (
            ir::Type::Vector {
                element,
                lanes,
                scalable: _,
                ..
            },
            ir::Type::Numeric(ir::NumericType::Integer { width, .. }),
        ) = (
            self.tables.resolve_type(&value.ty).clone(),
            self.tables.resolve_type(&mask.ty).clone(),
        )
        else {
            return Err(unsupported_value(value));
        };
        let lane_width = match element {
            ir::NumericType::Integer { width, .. } => width,
            ir::NumericType::Float(ir::FloatType::BF16 | ir::FloatType::F16) => 16,
            ir::NumericType::Float(ir::FloatType::F32) => 32,
            ir::NumericType::Float(ir::FloatType::F64) => 64,
            ir::NumericType::Float(_) => return Err(unsupported_value(value)),
        };
        if !matches!(lane_width, 8 | 16 | 32 | 64) {
            return Err(unsupported_value(value));
        }
        let unsigned = match width {
            8 => Prim::U8,
            16 => Prim::U16,
            32 => Prim::U32,
            64 => Prim::U64,
            _ => return Err(unsupported_value(value)),
        };
        if is_slate_vector(&self.lower_type(&value.ty)?) {
            return Err(unsupported_value(value));
        }
        let bits = Expr::cast(
            Expr::cast(self.lower_value(mask)?, rust::Type::Prim(unsigned)),
            rust::Type::Prim(Prim::U64),
        );
        let mask = Expr::Call {
            func: Box::new(Expr::var(
                format!("core::simd::Mask::<i{lane_width}, {lanes}>::from_bitmask").into(),
            )),
            args: vec![bits],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        Ok(Expr::Call {
            func: Box::new(Expr::var("core::simd::Select::select".into())),
            args: vec![mask, self.lower_value(left)?, self.lower_value(right)?],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        })
    }

    pub(super) fn lower_vector_sign_bitmask(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [vector] = arguments else {
            return Err(unsupported_value(value));
        };
        let (
            &ir::Type::Vector {
                element:
                    ir::NumericType::Integer {
                        signed: true,
                        width,
                        ..
                    },
                lanes,
                scalable: _,
                ..
            },
            ir::Type::Numeric(ir::NumericType::Integer { .. }),
        ) = (
            self.tables.resolve_type(&vector.ty),
            self.tables.resolve_type(&value.ty),
        )
        else {
            return Err(unsupported_value(value));
        };
        if is_slate_vector(&self.lower_type(&vector.ty)?) {
            return Err(unsupported_value(value));
        }
        let negative = Expr::Call {
            func: Box::new(Expr::var("core::simd::cmp::SimdPartialOrd::simd_lt".into())),
            args: vec![
                self.lower_value(vector)?,
                Expr::Call {
                    func: Box::new(Expr::var(
                        format!("core::simd::Simd::<i{width}, {lanes}>::default").into(),
                    )),
                    args: vec![],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                },
            ],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        Ok(Expr::cast(
            Expr::MethodCall {
                recv: Box::new(negative),
                method: "to_bitmask".into(),
                args: vec![],
                unsafe_: rust::Unsafe(false),
            },
            self.lower_type(&value.ty)?,
        ))
    }

    pub(super) fn lower_masked_load(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [pointer, passthrough, mask] = arguments else {
            return Err(unsupported_value(value));
        };
        let (enable, lane) = self.lane_enable(value, &value.ty, mask)?;
        let pointer = Expr::cast(
            self.lower_value(pointer)?,
            rust::Type::Ptr {
                mutable: false,
                inner: Box::new(lane),
            },
        );
        Ok(Expr::Call {
            func: Box::new(Expr::var("core::simd::Simd::load_select_ptr".into())),
            args: vec![pointer, enable, self.lower_value(passthrough)?],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        })
    }

    pub(super) fn lower_masked_store(
        &mut self,
        value: &ir::Value,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        let [pointer, vector, mask] = arguments else {
            return Err(unsupported_value(value));
        };
        let (enable, lane) = self.lane_enable(value, &vector.ty, mask)?;
        let pointer = Expr::cast(
            self.lower_value(pointer)?,
            rust::Type::Ptr {
                mutable: true,
                inner: Box::new(lane),
            },
        );
        Ok(Expr::Call {
            func: Box::new(Expr::var("core::simd::Simd::store_select_ptr".into())),
            args: vec![self.lower_value(vector)?, pointer, enable],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        })
    }

    fn lane_enable(
        &mut self,
        value: &ir::Value,
        vector: &ir::Type,
        mask: &ir::Value,
    ) -> Result<(Expr, rust::Type)> {
        let (
            ir::Type::Vector {
                element,
                lanes,
                scalable: _,
                ..
            },
            ir::Type::Numeric(ir::NumericType::Integer { width, .. }),
        ) = (
            self.tables.resolve_type(vector).clone(),
            self.tables.resolve_type(&mask.ty).clone(),
        )
        else {
            return Err(unsupported_value(value));
        };
        let lane_width = match element {
            ir::NumericType::Integer { width, .. } => width,
            ir::NumericType::Float(ir::FloatType::F16) => 16,
            ir::NumericType::Float(ir::FloatType::F32) => 32,
            ir::NumericType::Float(ir::FloatType::F64) => 64,
            ir::NumericType::Float(_) => return Err(unsupported_value(value)),
        };
        let unsigned = match width {
            8 => Prim::U8,
            16 => Prim::U16,
            32 => Prim::U32,
            64 => Prim::U64,
            _ => return Err(unsupported_value(value)),
        };
        let vector_type = self.lower_type(vector)?;
        if !matches!(lane_width, 8 | 16 | 32 | 64) || is_slate_vector(&vector_type) {
            return Err(unsupported_value(value));
        }
        let lane = self.lower_type(&ir::Type::Numeric(element))?;
        let bits = Expr::cast(
            Expr::cast(self.lower_value(mask)?, rust::Type::Prim(unsigned)),
            rust::Type::Prim(Prim::U64),
        );
        let enable = Expr::Call {
            func: Box::new(Expr::var(
                format!("core::simd::Mask::<i{lane_width}, {lanes}>::from_bitmask").into(),
            )),
            args: vec![bits],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(false),
        };
        Ok((enable, lane))
    }
}
