use super::memory::undefined_bytes;
use super::{
    AllocId, ArithOp, ArithSema, Byte, ConversionKind, FastInt, Interpreter, Observer,
    ResolvedPlace, Round, Site, Stop, Type, UbKind, Val, ValOutcome, check_alloc_size, float,
    layout_of, resolve_type, site, unsupported,
};
use slate_ir::{Place, ShuffleMask, Value};
use std::ops::Range;

pub(super) struct Components {
    pub(super) element: Type,
    pub(super) count: usize,
    stride: usize,
    size: usize,
}

impl Components {
    pub(super) fn range(&self, index: usize, at: &Site) -> Result<Range<usize>, Stop> {
        if index >= self.count {
            return Err(Stop::Ub {
                kind: UbKind::OutOfBounds,
                at: at.clone(),
            });
        }
        let start = index * self.stride;
        Ok(start..start + self.stride)
    }

    pub(super) fn buffer(&self) -> Vec<Byte> {
        vec![Byte::UNINIT; self.size]
    }

    fn address(
        &self,
        place: &ResolvedPlace,
        index: usize,
        at: &Site,
    ) -> Result<(AllocId, u64), Stop> {
        let range = self.range(index, at)?;
        match place {
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            } if range.end as u64 <= *size => Ok((*alloc, offset + range.start as u64)),
            ResolvedPlace::Swizzle { alloc, offsets, .. } => offsets
                .get(index)
                .map(|&offset| (*alloc, offset))
                .ok_or_else(|| Stop::Unsupported("swizzle lane out of range".into())),
            _ => unsupported("numeric component of non-memory place"),
        }
    }
}

impl<'m> Interpreter<'m> {
    pub(super) fn complex_arith(
        &mut self,
        value: &Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        if !matches!(
            op,
            ArithOp::Add | ArithOp::Sub | ArithOp::Mul | ArithOp::Div
        ) {
            return unsupported(format!("complex {op}"));
        }
        let at = site(value, op);
        let shape = self.components(&value.ty)?;
        let left_complex = matches!(resolve_type(self.module, &left.ty)?, Type::Complex(_));
        let right_complex = matches!(resolve_type(self.module, &right.ty)?, Type::Complex(_));
        let unpack = |this: &mut Self,
                      operand: &'m Value,
                      complex: bool,
                      obs: &mut Option<&mut dyn Observer>|
         -> Result<(Val, Option<Val>), Stop> {
            if complex {
                let parts = this.components(&operand.ty)?;
                if parts.element != shape.element {
                    return unsupported("incompatible complex components");
                }
                let bytes = this.component_bytes(operand, obs)?;
                Ok((
                    this.forced_component(&parts, &bytes, 0, &at)?,
                    Some(this.forced_component(&parts, &bytes, 1, &at)?),
                ))
            } else {
                Ok((this.require_val(operand, obs)?, None))
            }
        };
        let (a, b) = unpack(self, left, left_complex, obs)?;
        let (c, d) = unpack(self, right, right_complex, obs)?;
        let calc = |op: ArithOp, l: Val, r: Val| -> Result<Val, Stop> {
            match (l, r, semantics) {
                (Val::Int(l), Val::Int(r), ArithSema::ComplexInteger { overflow, by_zero }) => {
                    let scalar = if op == ArithOp::Div {
                        let Some(by_zero) = by_zero else {
                            return unsupported("complex integer division without zero policy");
                        };
                        ArithSema::Division {
                            by_zero,
                            min_by_neg_one: l.ty.signed.then_some(slate_ir::UbPolicy::Undefined),
                        }
                    } else {
                        ArithSema::Integer { overflow }
                    };
                    super::int_arith(op, l, r, scalar, at.clone()).map(Val::Int)
                }
                (Val::Float(l), Val::Float(r), ArithSema::ComplexFloating { floating, .. }) => {
                    float::arith(op, l, r, self.effective_round(floating.rounding)).map(Val::Float)
                }
                _ => unsupported("incompatible complex arithmetic elements"),
            }
        };
        let (real, imag) = match (op, b, d) {
            (ArithOp::Add | ArithOp::Sub, b, d) => {
                let real = calc(op, a, c)?;
                let imag = match (b, d) {
                    (Some(b), Some(d)) => calc(op, b, d)?,
                    (Some(b), None) => b,
                    (None, Some(d)) if op == ArithOp::Add => d,
                    (None, Some(Val::Float(d))) => Val::Float(float::neg(d)?),
                    (None, Some(Val::Int(d))) => {
                        let ArithSema::ComplexInteger { overflow, .. } = semantics else {
                            return unsupported("invalid complex integer semantics");
                        };
                        Val::Int(d.neg(overflow, at.clone())?)
                    }
                    _ => return unsupported("invalid complex operands"),
                };
                (real, imag)
            }
            (ArithOp::Mul, Some(b), None) | (ArithOp::Div, Some(b), None) => {
                (calc(op, a, c.clone())?, calc(op, b, c)?)
            }
            (ArithOp::Mul, None, Some(d)) => (calc(op, a.clone(), c)?, calc(op, a, d)?),
            (op @ (ArithOp::Mul | ArithOp::Div), b, Some(d)) => {
                let b = match b {
                    Some(b) => b,
                    None => match &a {
                        Val::Int(n) => Val::Int(FastInt::zero(n.ty)),
                        Val::Float(n) => Val::Float(super::FloatVal::zero(n.format)),
                        _ => return unsupported("non-numeric complex component"),
                    },
                };
                match (a, b, c, d, semantics) {
                    (
                        Val::Float(a),
                        Val::Float(b),
                        Val::Float(c),
                        Val::Float(d),
                        ArithSema::ComplexFloating { floating, range },
                    ) => {
                        let [re, im] = float::complex_mul_div(
                            op,
                            [a, b],
                            [c, d],
                            range,
                            self.effective_round(floating.rounding),
                        )?;
                        (Val::Float(re), Val::Float(im))
                    }
                    (
                        a @ Val::Int(_),
                        b @ Val::Int(_),
                        c @ Val::Int(_),
                        d @ Val::Int(_),
                        ArithSema::ComplexInteger { .. },
                    ) => {
                        let ac = calc(ArithOp::Mul, a.clone(), c.clone())?;
                        let bd = calc(ArithOp::Mul, b.clone(), d.clone())?;
                        let bc = calc(ArithOp::Mul, b, c.clone())?;
                        let ad = calc(ArithOp::Mul, a, d.clone())?;
                        if op == ArithOp::Mul {
                            (calc(ArithOp::Sub, ac, bd)?, calc(ArithOp::Add, ad, bc)?)
                        } else {
                            let den = calc(
                                ArithOp::Add,
                                calc(ArithOp::Mul, c.clone(), c)?,
                                calc(ArithOp::Mul, d.clone(), d)?,
                            )?;
                            (
                                calc(ArithOp::Div, calc(ArithOp::Add, ac, bd)?, den.clone())?,
                                calc(ArithOp::Div, calc(ArithOp::Sub, bc, ad)?, den)?,
                            )
                        }
                    }
                    _ => return unsupported("incompatible complex arithmetic elements"),
                }
            }
            _ => return unsupported("invalid complex operands"),
        };
        let mut bytes = shape.buffer();
        self.put_component(&shape, &mut bytes, 0, &real, &at)?;
        self.put_component(&shape, &mut bytes, 1, &imag, &at)?;
        Ok(Some(Val::Bytes(bytes)))
    }

    pub(super) fn component_unary(
        &mut self,
        value: &Value,
        op: super::UnaryArithOp,
        operand: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, op);
        let shape = self.components(&operand.ty)?;
        let out = self.components(&value.ty)?;
        if shape.count != out.count || shape.element != out.element {
            return unsupported("incompatible unary components");
        }
        let input = self.component_bytes(operand, obs)?;
        let mut result = out.buffer();
        if op == super::UnaryArithOp::ByteSwap {
            for i in 0..out.count {
                let range = shape.range(i, &at)?;
                result[range.clone()].copy_from_slice(&input[range.clone()]);
                result[range].reverse();
            }
            return Ok(Some(Val::Bytes(result)));
        }
        let complex = matches!(resolve_type(self.module, &value.ty)?, Type::Complex(_));
        for i in 0..out.count {
            let part = self.forced_component(&shape, &input, i, &at)?;
            if complex && op == super::UnaryArithOp::Not && i == 0 {
                self.put_component(&out, &mut result, i, &part, &at)?;
                continue;
            }
            let op = if complex && op == super::UnaryArithOp::Not {
                super::UnaryArithOp::Neg
            } else {
                op
            };
            let part = match (op, part, semantics) {
                (super::UnaryArithOp::Neg, Val::Float(f), _) => Val::Float(float::neg(f)?),
                (
                    super::UnaryArithOp::Neg,
                    Val::Int(n),
                    ArithSema::Integer { overflow } | ArithSema::ComplexInteger { overflow, .. },
                ) => Val::Int(n.neg(overflow, at.clone())?),
                (super::UnaryArithOp::Not, Val::Int(n), ArithSema::Exact) => Val::Int(n.not()),
                _ => return unsupported("unsupported unary component operation"),
            };
            self.put_component(&out, &mut result, i, &part, &at)?;
        }
        Ok(Some(Val::Bytes(result)))
    }

    pub(super) fn component_compare(
        &mut self,
        value: &Value,
        op: super::CompareOp,
        left: &'m Value,
        right: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, op);
        let shape = self
            .components(&left.ty)
            .or_else(|_| self.components(&right.ty))?;
        let vector = matches!(resolve_type(self.module, &left.ty)?, Type::Vector { .. });
        if !vector && !matches!(op, super::CompareOp::Eq | super::CompareOp::Ne) {
            return unsupported("ordered complex comparison");
        }
        let out = if vector {
            Some(self.components(&value.ty)?)
        } else {
            None
        };
        if out.as_ref().is_some_and(|out| out.count != shape.count) {
            return unsupported("incompatible vector comparison result");
        }
        let left = self.comparison_operand(&shape, left, &at, obs)?;
        let right = self.comparison_operand(&shape, right, &at, obs)?;
        let mut result = out.as_ref().map(Components::buffer);
        let mut equal = true;
        for i in 0..shape.count {
            let l = self.component(&shape, &left, i, &at)?;
            let r = self.component(&shape, &right, i, &at)?;
            let (l, r) = self.force_compared(l, r, &shape.element)?;
            let cmp = if vector { op } else { super::CompareOp::Eq };
            let truth = match (l, r) {
                (Val::Int(l), Val::Int(r)) if l.ty == r.ty => l.compare(&r, cmp),
                (Val::Float(l), Val::Float(r)) => float::compare(cmp, l, r)?,
                _ => return unsupported("incompatible comparison elements"),
            };
            if let (Some(out), Some(bytes)) = (&out, &mut result) {
                let ty = self.int_type(&out.element)?;
                let bits = if truth { -1 } else { 0 };
                let n = super::Int::new(ty.wrap(&bits.into()), ty);
                self.put_component(out, bytes, i, &Val::Int(FastInt::from_int(&n)), &at)?;
            } else {
                equal &= truth;
            }
        }
        if let Some(bytes) = result {
            Ok(Some(Val::Bytes(bytes)))
        } else {
            let truth = if op == super::CompareOp::Eq {
                equal
            } else {
                !equal
            };
            Ok(Some(Val::Int(FastInt::truth(
                truth,
                self.int_type(&value.ty)?,
            ))))
        }
    }

    pub(super) fn has_components(&self, ty: &Type) -> Result<bool, Stop> {
        Ok(matches!(
            resolve_type(self.module, ty)?,
            Type::Vector { .. } | Type::Complex(_)
        ))
    }

    /// A real operand compared with a complex one has a zero imaginary part.
    fn comparison_operand(
        &mut self,
        shape: &Components,
        operand: &'m Value,
        at: &Site,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Vec<Byte>, Stop> {
        let real = match self.components(&operand.ty) {
            Ok(other) if shape.count == other.count && shape.element == other.element => {
                return self.component_bytes(operand, obs);
            }
            Ok(_) => return unsupported("incompatible comparison components"),
            Err(_) => self.require_val(operand, obs)?,
        };
        let real = self.force(real, &operand.ty)?;
        let mut bytes = shape.buffer();
        bytes.fill(Byte::zero());
        self.put_component(shape, &mut bytes, 0, &real, at)?;
        Ok(bytes)
    }

    pub(super) fn components(&self, ty: &Type) -> Result<Components, Stop> {
        let (element, count) = match resolve_type(self.module, ty)? {
            Type::Complex(element) => (*element, 2),
            Type::Vector { element, lanes, .. } => (*element, *lanes as usize),
            _ => return unsupported(format!("numeric components of {ty}")),
        };
        let element = Type::Numeric(element);
        let stride = check_alloc_size(layout_of(self.module, &element)?.size, "component")?;
        let size = check_alloc_size(layout_of(self.module, ty)?.size, "numeric aggregate")?;
        if stride == 0 || count == 0 || count > size / stride {
            return unsupported(format!("inconsistent component layout of {ty}"));
        }
        Ok(Components {
            element,
            count,
            stride,
            size,
        })
    }

    pub(super) fn component_bytes(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Vec<Byte>, Stop> {
        let Val::Bytes(bytes) = self.require_val(value, obs)? else {
            return unsupported(format!("expected numeric aggregate of type {}", value.ty));
        };
        Ok(bytes)
    }

    pub(super) fn component(
        &mut self,
        shape: &Components,
        bytes: &[Byte],
        index: usize,
        at: &Site,
    ) -> Result<Val, Stop> {
        let raw = bytes
            .get(shape.range(index, at)?)
            .ok_or_else(|| Stop::Unsupported("truncated component".into()))?;
        self.memory
            .decode_val(self.module, &shape.element, raw, at.clone())
    }

    pub(super) fn forced_component(
        &mut self,
        shape: &Components,
        bytes: &[Byte],
        index: usize,
        at: &Site,
    ) -> Result<Val, Stop> {
        let val = self.component(shape, bytes, index, at)?;
        self.force(val, &shape.element)
    }

    pub(super) fn put_component(
        &mut self,
        shape: &Components,
        bytes: &mut [Byte],
        index: usize,
        val: &Val,
        at: &Site,
    ) -> Result<(), Stop> {
        let raw = self.memory.encode_val(self.module, &shape.element, val)?;
        bytes[shape.range(index, at)?].copy_from_slice(&raw);
        Ok(())
    }

    fn lane_index(
        &mut self,
        index: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<usize, Stop> {
        usize::try_from(self.int(index, obs)?.to_bigint()).map_err(|_| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: site(index, "lane"),
        })
    }

    pub(super) fn component_place(
        &self,
        place: ResolvedPlace,
        ty: &Type,
        index: usize,
        at: &Site,
    ) -> Result<ResolvedPlace, Stop> {
        let shape = self.components(ty)?;
        let (alloc, offset) = shape.address(&place, index, at)?;
        Ok(ResolvedPlace::Memory {
            alloc,
            offset,
            size: shape.stride as u64,
        })
    }

    pub(super) fn lane_place(
        &mut self,
        base: &'m Place,
        index: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        let place = self.resolve_place(base, obs)?;
        let lane = self.lane_index(index, obs)?;
        self.component_place(place, &base.ty, lane, &site(index, "lane"))
    }

    pub(super) fn swizzle_place(
        &mut self,
        place: &Place,
        base: &'m Place,
        lanes: &[u32],
        at: &Site,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        let shape = self.components(&base.ty)?;
        let result = self.components(&place.ty)?;
        if lanes.len() != result.count || shape.element != result.element {
            return unsupported("incompatible swizzle types");
        }
        let base = self.resolve_place(base, obs)?;
        let (alloc, vector) = match &base {
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            } => (*alloc, *offset..offset + size),
            ResolvedPlace::Swizzle { alloc, vector, .. } => (*alloc, vector.clone()),
            _ => return unsupported("swizzle of non-memory place"),
        };
        let offsets = lanes
            .iter()
            .map(|&lane| {
                shape
                    .address(&base, lane as usize, at)
                    .map(|(_, offset)| offset)
            })
            .collect::<Result<Vec<_>, _>>()?;
        Ok(ResolvedPlace::Swizzle {
            alloc,
            offsets,
            lane_size: shape.stride,
            size: result.size,
            vector,
        })
    }

    pub(super) fn eval_lane(
        &mut self,
        value: &Value,
        vector: &'m Value,
        index: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let bytes = self.component_bytes(vector, obs)?;
        let index = self.lane_index(index, obs)?;
        let shape = self.components(&vector.ty)?;
        self.component(&shape, &bytes, index, &site(value, "lane"))
            .map(Some)
    }

    pub(super) fn eval_shuffle(
        &mut self,
        value: &Value,
        left: &'m Value,
        right: Option<&'m Value>,
        mask: &'m ShuffleMask,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, "shuffle");
        let shape = self.components(&left.ty)?;
        let result = self.components(&value.ty)?;
        if shape.element != result.element {
            return unsupported("incompatible shuffle elements");
        }
        let left = self.component_bytes(left, obs)?;
        let right = right
            .map(|operand| {
                let other = self.components(&operand.ty)?;
                if other.count != shape.count || other.element != shape.element {
                    return unsupported("incompatible shuffle operands");
                }
                self.component_bytes(operand, obs)
            })
            .transpose()?;
        let total = shape.count * (1 + usize::from(right.is_some()));
        let lanes = match mask {
            ShuffleMask::Lanes(lanes) => {
                lanes.iter().map(|lane| lane.map(|n| n as usize)).collect()
            }
            ShuffleMask::Dynamic(mask) => {
                let selectors = self.component_bytes(mask, obs)?;
                let mask = self.components(&mask.ty)?;
                if !total.is_power_of_two() || mask.count != result.count {
                    return unsupported("invalid dynamic shuffle shape");
                }
                let low_bits = num_bigint::BigInt::from(total - 1);
                (0..mask.count)
                    .map(|index| {
                        let Val::Int(n) = self.forced_component(&mask, &selectors, index, &at)?
                        else {
                            return unsupported("dynamic shuffle mask must have integer lanes");
                        };
                        usize::try_from(n.to_bigint() & &low_bits)
                            .map(Some)
                            .map_err(|_| {
                                Stop::Unsupported("dynamic shuffle index out of range".into())
                            })
                    })
                    .collect::<Result<Vec<_>, _>>()?
            }
        };
        if lanes.len() != result.count {
            return unsupported("shuffle mask length does not match result");
        }
        let undefined = undefined_bytes(self.module, &result.element)?;
        let mut bytes = result.buffer();
        for (i, lane) in lanes.into_iter().enumerate() {
            let dst = &mut bytes[result.range(i, &at)?];
            match lane {
                None => dst.copy_from_slice(&undefined),
                Some(lane) => {
                    let (source, index) = if lane < shape.count {
                        (&left, lane)
                    } else {
                        let Some(right) = &right else {
                            return unsupported("shuffle references a missing operand");
                        };
                        (right, lane - shape.count)
                    };
                    let raw = source
                        .get(shape.range(index, &at)?)
                        .ok_or_else(|| Stop::Unsupported("truncated shuffle operand".into()))?;
                    dst.copy_from_slice(raw);
                }
            }
        }
        Ok(Some(Val::Bytes(bytes)))
    }

    pub(super) fn convert_components(
        &mut self,
        value: &Value,
        kind: ConversionKind,
        operand: &'m Value,
        round: Round,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, kind);
        match kind {
            ConversionKind::RealToComplex | ConversionKind::VectorSplat => {
                let target = self.components(&value.ty)?;
                let val = self.require_val(operand, obs)?;
                let val = if kind == ConversionKind::RealToComplex {
                    let val = self.force(val, &operand.ty)?;
                    self.convert_component(val, &target.element, round, &at)?
                } else {
                    val
                };
                let raw = self.memory.encode_val(self.module, &target.element, &val)?;
                let mut bytes = target.buffer();
                bytes[..target.stride].copy_from_slice(&raw);
                if kind == ConversionKind::RealToComplex {
                    bytes[target.range(1, &at)?].fill(Byte::zero());
                } else {
                    for i in 1..target.count {
                        bytes[target.range(i, &at)?].copy_from_slice(&raw);
                    }
                }
                Ok(Some(Val::Bytes(bytes)))
            }
            ConversionKind::ComplexToReal | ConversionKind::ComplexToImag => {
                let shape = self.components(&operand.ty)?;
                let bytes = self.component_bytes(operand, obs)?;
                let index = usize::from(kind == ConversionKind::ComplexToImag);
                let val = self.forced_component(&shape, &bytes, index, &at)?;
                self.convert_component(val, &value.ty, round, &at).map(Some)
            }
            _ => {
                let from = self.components(&operand.ty)?;
                let to = self.components(&value.ty)?;
                if from.count != to.count {
                    return unsupported("component count changes in conversion");
                }
                let bytes = self.component_bytes(operand, obs)?;
                let mut result = to.buffer();
                for i in 0..to.count {
                    let val = self.forced_component(&from, &bytes, i, &at)?;
                    let val = self.convert_component(val, &to.element, round, &at)?;
                    self.put_component(&to, &mut result, i, &val, &at)?;
                }
                Ok(Some(Val::Bytes(result)))
            }
        }
    }

    fn convert_component(&self, val: Val, to: &Type, round: Round, at: &Site) -> Result<Val, Stop> {
        match (val, self.scalar_type(to)?) {
            (Val::Int(int), super::ScalarType::Int(to)) => Ok(Val::Int(int.convert_to(to))),
            (Val::Int(int), super::ScalarType::Float(to)) => {
                float::int_to_float(&int.to_int(), to, round).map(Val::Float)
            }
            (Val::Float(val), super::ScalarType::Float(to)) => {
                float::convert_float(val, to, round).map(Val::Float)
            }
            (Val::Float(val), super::ScalarType::Int(to)) => {
                float::float_to_int(val, to, at.clone())
                    .map(|int| Val::Int(FastInt::from_int(&int)))
            }
            _ => unsupported("non-scalar component conversion"),
        }
    }

    pub(super) fn vector_arith(
        &mut self,
        value: &Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, op);
        let a = self.components(&left.ty)?;
        let b = self.components(&right.ty)?;
        let out = self.components(&value.ty)?;
        if a.count != out.count || b.count != out.count {
            return unsupported("incompatible vector arithmetic lanes");
        }
        let left = self.component_bytes(left, obs)?;
        let right = self.component_bytes(right, obs)?;
        let mut bytes = out.buffer();
        for i in 0..out.count {
            let l = self.forced_component(&a, &left, i, &at)?;
            let r = self.forced_component(&b, &right, i, &at)?;
            let val = match (l, r, semantics) {
                (Val::Int(l), Val::Int(r), _) => {
                    Val::Int(super::int_arith(op, l, r, semantics, at.clone())?)
                }
                (Val::Float(l), Val::Float(r), ArithSema::Floating { floating, .. }) => Val::Float(
                    float::arith(op, l, r, self.effective_round(floating.rounding))?,
                ),
                _ => return unsupported("incompatible vector arithmetic elements"),
            };
            self.put_component(&out, &mut bytes, i, &val, &at)?;
        }
        Ok(Some(Val::Bytes(bytes)))
    }
}
