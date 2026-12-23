use super::builtins::saturate;
use super::components::Components;
use super::float::float_type;
use super::memory::Pointer;
use super::{
    ArithOp, Byte, FastInt, FloatType, FloatVal, Int, IntType, Interpreter, Observer, Provenance,
    Round, Site, Stop, TraceEvent, Type, Val, ValOutcome, Value, float, int_type, resolve_type,
    site, unsigned_bits, unsupported,
};
use num_bigint::BigInt;

fn wrong_operands<T>(name: &str) -> Result<T, Stop> {
    unsupported(format!("operands of {name}"))
}

fn as_u64(val: &Val) -> Option<u64> {
    match val {
        Val::Int(int) => u64::try_from(unsigned_bits(&int.to_int())).ok(),
        _ => None,
    }
}

fn float_op(name: &str) -> Option<ArithOp> {
    Some(match name {
        "llvm.minnum" | "llvm.vector.reduce.fmin" => ArithOp::MinNum,
        "llvm.maxnum" | "llvm.vector.reduce.fmax" => ArithOp::MaxNum,
        "llvm.minimum" | "llvm.vector.reduce.fminimum" => ArithOp::Minimum,
        "llvm.maximum" | "llvm.vector.reduce.fmaximum" => ArithOp::Maximum,
        "llvm.minimumnum" => ArithOp::MinimumNum,
        "llvm.maximumnum" => ArithOp::MaximumNum,
        _ => return None,
    })
}

fn funnel_shift(left: bool, high: &Int, low: &Int, amount: &Int) -> BigInt {
    let width = high.ty.width as usize;
    let amount = usize::try_from(unsigned_bits(amount) % width).unwrap_or(0);
    let pair = (unsigned_bits(high) << width) | unsigned_bits(low);
    if left {
        (pair << amount) >> width
    } else {
        pair >> amount
    }
}

fn integer_lane(name: &str, ty: IntType, operands: &[Int]) -> Result<BigInt, Stop> {
    let signed = IntType { signed: true, ..ty };
    let as_signed = |int: &Int| signed.wrap(&int.value);
    Ok(match (name.trim_start_matches("llvm."), operands) {
        ("fshl", [high, low, amount]) => funnel_shift(true, high, low, amount),
        ("fshr", [high, low, amount]) => funnel_shift(false, high, low, amount),
        ("ctpop", [operand]) => {
            let bits = unsigned_bits(operand);
            BigInt::from(bits.magnitude().count_ones())
        }
        ("abs", [operand]) => BigInt::from(operand.value.magnitude().clone()),
        ("bitreverse", [operand]) => {
            let bits = unsigned_bits(operand);
            (0..u64::from(ty.width)).fold(BigInt::from(0), |result, index| {
                (result << 1u8) | BigInt::from(u8::from(bits.bit(index)))
            })
        }
        ("ctlz" | "cttz", [operand, rest @ ..]) => {
            let bits = unsigned_bits(operand);
            match (bits.trailing_zeros(), rest) {
                (None, [fallback]) => fallback.value.clone(),
                (None, _) => return unsupported(format!("{name} of zero")),
                (Some(zeros), _) if name == "llvm.cttz" => BigInt::from(zeros),
                (Some(_), _) => BigInt::from(u64::from(ty.width) - bits.bits()),
            }
        }
        ("sadd.sat" | "uadd.sat", [a, b]) => saturate(ty, &a.value + &b.value),
        ("ssub.sat" | "usub.sat", [a, b]) => saturate(ty, &a.value - &b.value),
        ("smax" | "vector.reduce.smax", [a, b]) => as_signed(a).max(as_signed(b)),
        ("smin" | "vector.reduce.smin", [a, b]) => as_signed(a).min(as_signed(b)),
        ("umax" | "vector.reduce.umax", [a, b]) => unsigned_bits(a).max(unsigned_bits(b)),
        ("umin" | "vector.reduce.umin", [a, b]) => unsigned_bits(a).min(unsigned_bits(b)),
        ("vector.reduce.add", [a, b]) => &a.value + &b.value,
        ("vector.reduce.mul", [a, b]) => &a.value * &b.value,
        ("vector.reduce.and", [a, b]) => &a.value & &b.value,
        ("vector.reduce.or", [a, b]) => &a.value | &b.value,
        ("vector.reduce.xor", [a, b]) => &a.value ^ &b.value,
        _ => return unsupported(format!("intrinsic {name}")),
    })
}

fn float_lane(name: &str, operands: &[FloatVal], round: Round) -> Result<FloatVal, Stop> {
    match (name, operands) {
        ("llvm.fma", [a, b, c]) => float::fma(*a, *b, *c, round),
        ("llvm.sqrt", [a]) => float::sqrt(*a, round),
        ("llvm.canonicalize", [a]) => Ok(*a),
        ("llvm.fabs", [a]) => float::copy_sign(*a, None),
        ("llvm.copysign", [a, b]) => float::copy_sign(*a, Some(*b)),
        (name, [a]) => {
            let round = match name {
                "llvm.floor" => Round::TowardNegative,
                "llvm.ceil" => Round::TowardPositive,
                "llvm.trunc" => Round::TowardZero,
                "llvm.round" => Round::NearestTiesToAway,
                "llvm.roundeven" => Round::NearestTiesToEven,
                "llvm.rint" | "llvm.nearbyint" => round,
                _ => return unsupported(format!("intrinsic {name}")),
            };
            float::round_to_integral(*a, round)
        }
        (name, [a, b]) => match float_op(name) {
            Some(op) => float::arith(op, *a, *b, round),
            None => unsupported(format!("intrinsic {name}")),
        },
        _ => unsupported(format!("intrinsic {name}")),
    }
}

fn round_immediate(immediate: u64, environment: Round) -> Round {
    if immediate & 4 != 0 {
        return environment;
    }
    match immediate & 3 {
        0 => Round::NearestTiesToEven,
        1 => Round::TowardNegative,
        2 => Round::TowardPositive,
        _ => Round::TowardZero,
    }
}

impl<'m> Interpreter<'m> {
    pub(super) fn eval_intrinsic(
        &mut self,
        value: &'m Value,
        name: &'m str,
        arguments: &'m [Value],
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        match name {
            "slate.clear_padding" => {
                let [pointer] = arguments else {
                    return wrong_operands(name);
                };
                let Type::Pointer { pointee, .. } = resolve_type(self.module, &pointer.ty)? else {
                    return wrong_operands(name);
                };
                let ptr = self.ptr(pointer, obs)?;
                let size = self.layout(pointee)?.size;
                let at = site(pointer, "clear_padding");
                let (alloc, offset) = self.resolve_ptr_memory(ptr, size, at.clone())?;
                self.clear_padding_alloc(alloc, offset, pointee, at)?;
                return Ok(None);
            }
            // when the optimizer can answer the query is not specified
            "llvm.is.constant" => {
                let ty = self.int_type(&value.ty)?;
                let known = self.memory.choices.pick(2) == 1;
                return Ok(Some(Val::Int(FastInt::truth(known, ty))));
            }
            _ => {}
        }
        let operands = arguments
            .iter()
            .map(|argument| {
                let val = self.require_val(argument, obs)?;
                self.force_scalar(val, &argument.ty)
            })
            .collect::<Result<Vec<_>, _>>()?;
        let at = site(value, name);
        if name == "llvm.objectsize" {
            return self.object_size(value, &operands);
        }
        if name == "llvm.x86.rdtsc" {
            return self.read_counter(value, name);
        }
        if let Some(name) = name.strip_prefix("llvm.x86.") {
            return self.x86_intrinsic(value, name, arguments, &operands, &at);
        }
        if let Some(name) = name.strip_prefix("llvm.aarch64.neon.") {
            return self.bfloat_intrinsic(value, name, arguments, &operands, &at);
        }
        if name.starts_with("llvm.vector.reduce.") {
            let ([operand], [argument]) = (&operands[..], arguments) else {
                return wrong_operands(name);
            };
            let (shape, bytes) = self.vector_operand(argument, operand)?;
            let mut result = self.forced_component(&shape, bytes, 0, &at)?;
            for lane in 1..shape.count {
                let next = self.forced_component(&shape, bytes, lane, &at)?;
                result = self.intrinsic_lane(name, &value.ty, &[result, next])?;
            }
            return Ok(Some(result));
        }
        self.lanewise(value, name, arguments, &operands, &at)
    }

    pub(super) fn lanewise(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        if !matches!(resolve_type(self.module, &value.ty)?, Type::Vector { .. }) {
            return self.intrinsic_lane(name, &value.ty, operands).map(Some);
        }
        let result = self.components(&value.ty)?;
        let mut bytes = result.buffer();
        for lane in 0..result.count {
            let lanes = arguments
                .iter()
                .zip(operands)
                .map(|(argument, operand)| {
                    let (shape, raw) = self.vector_operand(argument, operand)?;
                    self.forced_component(&shape, raw, lane, at)
                })
                .collect::<Result<Vec<_>, _>>()?;
            let val = self.intrinsic_lane(name, &result.element, &lanes)?;
            self.put_component(&result, &mut bytes, lane, &val, at)?;
        }
        Ok(Some(Val::Bytes(bytes)))
    }

    fn force_scalar(&mut self, val: Val, ty: &Type) -> Result<Val, Stop> {
        match val {
            Val::Undefined => self.force(val, ty),
            val => Ok(val),
        }
    }

    fn vector_operand<'v>(
        &self,
        argument: &Value,
        operand: &'v Val,
    ) -> Result<(Components, &'v [Byte]), Stop> {
        match operand {
            Val::Bytes(bytes) => Ok((self.components(&argument.ty)?, bytes)),
            _ => unsupported("scalar operand of a vector intrinsic"),
        }
    }

    pub(super) fn intrinsic_lane(
        &self,
        name: &str,
        ty: &Type,
        operands: &[Val],
    ) -> Result<Val, Stop> {
        if let Ok(ty) = int_type(self.module, ty) {
            let ints = operands
                .iter()
                .map(|operand| match operand {
                    Val::Int(int) if int.ty.width == ty.width => Ok(int.to_int()),
                    _ => wrong_operands(name),
                })
                .collect::<Result<Vec<_>, _>>()?;
            let result = integer_lane(name, ty, &ints)?;
            return Ok(Val::Int(FastInt::from_int(&Int::new(ty.wrap(&result), ty))));
        }
        let format = float_type(self.module, ty)?;
        let floats = operands
            .iter()
            .map(|operand| match operand {
                Val::Float(float) if float.format == format => Ok(*float),
                _ => wrong_operands(name),
            })
            .collect::<Result<Vec<_>, _>>()?;
        float_lane(name, &floats, self.rounding_mode).map(Val::Float)
    }

    /// The optimizer may know the size of the object or answer "unknown".
    fn object_size(&mut self, value: &Value, operands: &[Val]) -> ValOutcome {
        let [Val::Ptr(pointer), Val::Int(minimum), ..] = operands else {
            return wrong_operands("llvm.objectsize");
        };
        let ty = self.int_type(&value.ty)?;
        let unknown = if minimum.is_true() { 0 } else { u64::MAX };
        let known = match pointer.prov {
            Some(Provenance::Alloc(alloc)) => self
                .memory
                .get(alloc)
                .filter(|object| object.live)
                .map(|object| {
                    let size = object.bytes.len() as i128;
                    u64::try_from(size - pointer.offset)
                        .ok()
                        .filter(|_| pointer.offset >= 0)
                        .unwrap_or(0)
                }),
            Some(Provenance::Function(_) | Provenance::Label(_)) => None,
            None => pointer.is_null().then_some(0),
        };
        let size = match known {
            Some(known) if known != unknown && self.memory.choices.pick(2) == 0 => known,
            _ => unknown,
        };
        Ok(Some(Val::Int(FastInt::from_u64_wrapped(size, ty))))
    }

    fn read_counter(&mut self, value: &Value, name: &str) -> ValOutcome {
        let ty = self.int_type(&value.ty)?;
        self.counter += 1000;
        if let Some(trace) = &mut self.trace {
            trace.push(TraceEvent::External {
                what: name.to_owned(),
                bytes: Vec::new(),
            });
        }
        Ok(Some(Val::Int(FastInt::from_u64_wrapped(self.counter, ty))))
    }

    pub(super) fn load_at(&mut self, pointer: Pointer, ty: &Type, at: &Site) -> Result<Val, Stop> {
        let size = self.layout(ty)?.size;
        let (alloc, offset) = self.resolve_ptr_memory(pointer, size, at.clone())?;
        let bytes = self
            .memory
            .check_read(alloc, offset, size, at.clone())?
            .to_vec();
        self.memory.decode_val(self.module, ty, &bytes, at.clone())
    }

    pub(super) fn store_at(
        &mut self,
        pointer: Pointer,
        ty: &Type,
        val: &Val,
        at: &Site,
    ) -> Result<(), Stop> {
        let bytes = self.memory.encode_val(self.module, ty, val)?;
        let size = bytes.len() as u64;
        let (alloc, offset) = self.resolve_ptr_memory(pointer, size, at.clone())?;
        self.memory
            .check_write(alloc, offset, size, at.clone())?
            .copy_from_slice(&bytes);
        Ok(())
    }

    fn x86_intrinsic(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        if name.starts_with("avx512.gather") {
            let [source, Val::Ptr(base), indices, mask, scale] = operands else {
                return wrong_operands(name);
            };
            let (result, source) = self.vector_operand(&arguments[0], source)?;
            let mut bytes = result.buffer();
            bytes.fill(Byte::zero());
            for (lane, pointer) in
                self.masked_lanes(&arguments[2], *base, indices, mask, scale, result.count, at)?
            {
                let val = match pointer {
                    Some(pointer) => self.load_at(pointer, &result.element, at)?,
                    None => self.component(&result, source, lane, at)?,
                };
                self.put_component(&result, &mut bytes, lane, &val, at)?;
            }
            return Ok(Some(Val::Bytes(bytes)));
        }
        if name.starts_with("avx512.scatter") {
            let [Val::Ptr(base), mask, indices, source, scale] = operands else {
                return wrong_operands(name);
            };
            let (shape, source) = self.vector_operand(&arguments[3], source)?;
            for (lane, pointer) in
                self.masked_lanes(&arguments[2], *base, indices, mask, scale, shape.count, at)?
            {
                if let Some(pointer) = pointer {
                    let val = self.component(&shape, source, lane, at)?;
                    self.store_at(pointer, &shape.element, &val, at)?;
                }
            }
            return Ok(None);
        }
        if name == "avx512.mask.vcvtph2ps.512" {
            let [halves, source, mask, _] = operands else {
                return wrong_operands(name);
            };
            let Some(mask) = as_u64(mask) else {
                return wrong_operands(name);
            };
            let (halves_shape, halves) = self.vector_operand(&arguments[0], halves)?;
            let (result, source) = self.vector_operand(&arguments[1], source)?;
            let mut bytes = result.buffer();
            for lane in 0..result.count {
                let val = if mask >> lane & 1 == 0 {
                    self.component(&result, source, lane, at)?
                } else {
                    let half = match self.forced_component(&halves_shape, halves, lane, at)? {
                        Val::Float(half) => half,
                        half => {
                            let bits = as_u64(&half).map_or_else(|| wrong_operands(name), Ok)?;
                            FloatVal::new(FloatType::F16, bits.into())
                        }
                    };
                    let round = Round::NearestTiesToEven;
                    Val::Float(float::convert_float(half, FloatType::F32, round)?)
                };
                self.put_component(&result, &mut bytes, lane, &val, at)?;
            }
            return Ok(Some(Val::Bytes(bytes)));
        }
        let (kept, rounded, immediate) = match (name, operands, arguments) {
            ("sse41.round.ps" | "sse41.round.pd" | "avx.round.ps.256" | "avx.round.pd.256", ..) => {
                match (operands, arguments) {
                    ([vector, immediate], [argument, _]) => (None, (argument, vector), immediate),
                    _ => return wrong_operands(name),
                }
            }
            (
                "sse41.round.ss" | "sse41.round.sd",
                [kept, vector, immediate],
                [kept_argument, argument, _],
            ) => (Some((kept_argument, kept)), (argument, vector), immediate),
            _ => return unsupported(format!("intrinsic llvm.x86.{name}")),
        };
        let Some(immediate) = as_u64(immediate) else {
            return wrong_operands(name);
        };
        let round = round_immediate(immediate, self.rounding_mode);
        let (shape, bytes) = self.vector_operand(rounded.0, rounded.1)?;
        let (mut result, count) = match kept {
            Some((argument, kept)) => (self.vector_operand(argument, kept)?.1.to_vec(), 1),
            None => (shape.buffer(), shape.count),
        };
        for lane in 0..count {
            let Val::Float(float) = self.forced_component(&shape, bytes, lane, at)? else {
                return wrong_operands(name);
            };
            let val = Val::Float(float::round_to_integral(float, round)?);
            self.put_component(&shape, &mut result, lane, &val, at)?;
        }
        debug_assert_eq!(result.len() as u64, self.layout(&value.ty)?.size);
        Ok(Some(Val::Bytes(result)))
    }

    #[expect(clippy::too_many_arguments, reason = "the operands of one instruction")]
    fn masked_lanes(
        &mut self,
        index_argument: &Value,
        base: Pointer,
        indices: &Val,
        mask: &Val,
        scale: &Val,
        count: usize,
        at: &Site,
    ) -> Result<Vec<(usize, Option<Pointer>)>, Stop> {
        let (Some(mask), Some(scale)) = (as_u64(mask), as_u64(scale)) else {
            return unsupported("mask of a gather or scatter");
        };
        let (shape, indices) = self.vector_operand(index_argument, indices)?;
        (0..count.min(shape.count))
            .map(|lane| {
                if mask >> lane & 1 == 0 {
                    return Ok((lane, None));
                }
                let Val::Int(index) = self.forced_component(&shape, indices, lane, at)? else {
                    return unsupported("index of a gather or scatter");
                };
                let index = index.convert_to(IntType {
                    signed: true,
                    ..index.ty
                });
                let distance = i128::try_from(&index.to_bigint())
                    .map_err(|_| Stop::Unsupported("index of a gather or scatter".into()))?
                    * i128::from(scale);
                Ok((
                    lane,
                    Some(Pointer {
                        offset: base.offset + distance,
                        ..base
                    }),
                ))
            })
            .collect()
    }

    fn bfloat_intrinsic(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let ([sum, left, right], [sum_argument, left_argument, right_argument]) =
            (operands, arguments)
        else {
            return wrong_operands(name);
        };
        let floats = |this: &mut Self, argument: &Value, operand: &Val| {
            let (shape, bytes) = this.vector_operand(argument, operand)?;
            (0..shape.count)
                .map(
                    |lane| match this.forced_component(&shape, bytes, lane, at)? {
                        Val::Float(float) => Ok(float),
                        _ => wrong_operands(name),
                    },
                )
                .collect::<Result<Vec<_>, _>>()
        };
        let sum = floats(self, sum_argument, sum)?;
        let left = floats(self, left_argument, left)?;
        let right = floats(self, right_argument, right)?;
        if left.len() != sum.len() * 2 || right.len() != left.len() {
            return wrong_operands(name);
        }
        let shape = self.components(&value.ty)?;
        let mut bytes = shape.buffer();
        for lane in 0..shape.count {
            let result = match name {
                "bfdot" => {
                    let pair = [2 * lane, 2 * lane + 1];
                    float::bfloat_dot(sum[lane], pair.map(|i| left[i]), pair.map(|i| right[i]))?
                }
                "bfmmla" => {
                    let (row, column) = (lane / 2 % 2, lane % 2);
                    let segment = lane / 4 * 8;
                    (0..2).try_fold(sum[lane], |sum, step| {
                        let l = segment + row * 4 + step * 2;
                        let r = segment + column * 4 + step * 2;
                        float::bfloat_dot(sum, [left[l], left[l + 1]], [right[r], right[r + 1]])
                    })?
                }
                "bfmlalb" | "bfmlalt" => {
                    let index = 2 * lane + usize::from(name == "bfmlalt");
                    let nearest = Round::NearestTiesToEven;
                    let l = float::convert_float(left[index], FloatType::F32, nearest)?;
                    let r = float::convert_float(right[index], FloatType::F32, nearest)?;
                    float::fma(l, r, sum[lane], self.rounding_mode)?
                }
                _ => return unsupported(format!("intrinsic llvm.aarch64.neon.{name}")),
            };
            self.put_component(&shape, &mut bytes, lane, &Val::Float(result), at)?;
        }
        Ok(Some(Val::Bytes(bytes)))
    }
}
