use super::memory::Pointer;
use super::{
    BigInt, Byte, FastInt, Function, Int, IntType, Interpreter, Provenance, Site, Stop, Type,
    UbKind, Val, ValOutcome, Value, pointer_width, resolve_type, site, unsigned_bits, unsupported,
};

pub(super) fn wrong_arguments<T>(name: &str) -> Result<T, Stop> {
    unsupported(format!("arguments of {name}"))
}

/// Matches `base` as one of `families` followed by an integer width suffix.
fn family<'n>(base: &str, families: &[&'n str]) -> Option<&'n str> {
    const SUFFIXES: [&str; 11] = [
        "", "s", "l", "ll", "g", "imax", "8", "16", "32", "64", "128",
    ];
    families.iter().copied().find(|family| {
        base.strip_prefix(family)
            .is_some_and(|suffix| SUFFIXES.contains(&suffix))
    })
}

struct Bits {
    value: BigInt,
    width: u64,
}

impl Bits {
    fn new(int: &FastInt) -> Self {
        Self {
            value: unsigned_bits(&int.to_int()),
            width: u64::from(int.ty.width),
        }
    }

    fn inverted(&self) -> Self {
        Self {
            value: ((BigInt::from(1) << self.width) - 1) ^ &self.value,
            width: self.width,
        }
    }

    fn ones(&self) -> u64 {
        self.value.magnitude().count_ones()
    }

    fn leading_zeros(&self) -> u64 {
        self.width - self.value.bits()
    }

    fn trailing_zeros(&self) -> u64 {
        self.value.trailing_zeros().unwrap_or(self.width)
    }

    fn is_zero(&self) -> bool {
        self.value.bits() == 0
    }

    fn reversed(&self, unit: u64) -> BigInt {
        let mask = (BigInt::from(1) << unit) - 1;
        (0..self.width / unit).fold(BigInt::from(0), |result, index| {
            (result << unit) | ((&self.value >> (index * unit)) & &mask)
        })
    }

    fn rotated_left(&self, amount: &BigInt) -> BigInt {
        let width = BigInt::from(self.width);
        let amount = ((amount % &width) + &width) % &width;
        let amount = u64::try_from(amount).unwrap_or(0);
        let mask = (BigInt::from(1) << self.width) - 1;
        ((&self.value << amount) | (&self.value >> (self.width - amount))) & mask
    }
}

fn bit_query(name: &str, bits: &Bits, signed: bool) -> Option<u64> {
    Some(match name {
        "popcount" | "stdc_count_ones" => bits.ones(),
        "parity" => bits.ones() % 2,
        "ffs" if bits.is_zero() => 0,
        "ffs" => bits.trailing_zeros() + 1,
        "clrsb" => {
            let negative = signed && bits.value.bit(bits.width - 1);
            let bits = if negative { &bits.inverted() } else { bits };
            bits.leading_zeros() - 1
        }
        "stdc_leading_zeros" => bits.leading_zeros(),
        "stdc_leading_ones" => bits.inverted().leading_zeros(),
        "stdc_trailing_zeros" => bits.trailing_zeros(),
        "stdc_trailing_ones" => bits.inverted().trailing_zeros(),
        "stdc_first_leading_zero" => match bits.inverted() {
            inverted if inverted.is_zero() => 0,
            inverted => inverted.leading_zeros() + 1,
        },
        "stdc_first_leading_one" if bits.is_zero() => 0,
        "stdc_first_leading_one" => bits.leading_zeros() + 1,
        "stdc_first_trailing_zero" => match bits.inverted() {
            inverted if inverted.is_zero() => 0,
            inverted => inverted.trailing_zeros() + 1,
        },
        "stdc_first_trailing_one" if bits.is_zero() => 0,
        "stdc_first_trailing_one" => bits.trailing_zeros() + 1,
        "stdc_count_zeros" => bits.width - bits.ones(),
        "stdc_has_single_bit" => u64::from(bits.ones() == 1),
        "stdc_bit_width" => bits.value.bits(),
        _ => return None,
    })
}

fn rotation(base: &str) -> Option<bool> {
    Some(match base {
        "rotateleft8" | "rotateleft16" | "rotateleft32" | "rotateleft64" | "rotateleftg"
        | "stdc_rotate_left" => true,
        "rotateright8" | "rotateright16" | "rotateright32" | "rotateright64" | "rotaterightg"
        | "stdc_rotate_right" => false,
        _ => return None,
    })
}

fn microsoft_rotation(name: &str) -> Option<bool> {
    Some(match name {
        "_rotl" | "_rotl8" | "_rotl16" | "_rotl64" | "_lrotl" => true,
        "_rotr" | "_rotr8" | "_rotr16" | "_rotr64" | "_lrotr" => false,
        _ => return None,
    })
}

impl<'m> Interpreter<'m> {
    /// Runs a bodiless function the compiler or the C library defines, or
    /// returns `None`.
    pub(super) fn builtin(
        &mut self,
        value: &Value,
        function: &Function,
        arguments: &[Value],
        operands: &[Val],
    ) -> Option<ValOutcome> {
        let symbol = &function.symbol;
        let name = symbol.asm_name.as_deref().unwrap_or(&function.name);
        let result = self
            .builtin_named(value, name, arguments, operands)
            .transpose()?;
        Some(result)
    }

    fn builtin_named(
        &mut self,
        value: &Value,
        name: &str,
        arguments: &[Value],
        operands: &[Val],
    ) -> Result<Option<Option<Val>>, Stop> {
        let at = site(value, name);
        if let Some(base) = name.strip_prefix("__builtin_") {
            if let Some(result) =
                self.compiler_builtin(value, name, base, arguments, operands, &at)?
            {
                return Ok(Some(result));
            }
            return self.library_call(value, base, arguments, operands, &at);
        }
        if let Some(left) = microsoft_rotation(name) {
            return self.rotate(value, name, left, operands).map(Some);
        }
        match name {
            "__assume" => {
                self.assume(operands, at)?;
                Ok(Some(None))
            }
            "__debugbreak" | "__fastfail" => Err(Stop::Trap { at }),
            "_alloca" => self.alloca_call(value, name, operands).map(Some),
            "_Block_copy" => match operands {
                [Val::Ptr(block)] => self.copy_block(*block, at).map(Some),
                _ => wrong_arguments(name),
            },
            "_Block_release" => Ok(Some(None)),
            _ if super::openmp::is_openmp_function(name) => {
                self.openmp_call(value, name, operands).map(Some)
            }
            _ => self.library_call(value, name, arguments, operands, &at),
        }
    }

    fn compiler_builtin(
        &mut self,
        value: &Value,
        name: &str,
        base: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> Result<Option<Option<Val>>, Stop> {
        if let Some(operation) = base.strip_prefix("elementwise_") {
            return self
                .elementwise(value, operation, arguments, operands, at)
                .map(Some);
        }
        if let Some(left) = rotation(base) {
            return self.rotate(value, name, left, operands).map(Some);
        }
        if let Some(count) = family(base, &["clz", "ctz"]) {
            return self
                .count_zeros(value, count == "clz", operands, at)
                .map(Some);
        }
        if let ("bswap" | "bitreverse", [Val::Int(int)]) = (
            family(base, &["bswap", "bitreverse"]).unwrap_or_default(),
            operands,
        ) {
            let unit = if base.starts_with("bswap") { 8 } else { 1 };
            return self
                .integer(value, &Bits::new(int).reversed(unit))
                .map(Some);
        }
        let query = family(base, &["popcount", "parity", "ffs", "clrsb"]).unwrap_or(base);
        if let [operand] = operands
            && (query != base || base.starts_with("stdc_") || is_plain_query(base))
        {
            let forced = self.force_argument(operand, arguments.first())?;
            let Val::Int(int) = forced else {
                return wrong_arguments(name);
            };
            let bits = Bits::new(&int);
            if let Some(count) = bit_query(query, &bits, int.ty.signed || query == "clrsb") {
                return self.integer(value, &BigInt::from(count)).map(Some);
            }
            let power = match query {
                "stdc_bit_floor" if bits.is_zero() => Some(BigInt::from(0)),
                "stdc_bit_floor" => Some(BigInt::from(1) << (bits.value.bits() - 1)),
                "stdc_bit_ceil" if bits.is_zero() => Some(BigInt::from(1)),
                "stdc_bit_ceil" => {
                    let exponent = (&bits.value - 1u8).bits();
                    if exponent == bits.width {
                        return Err(Stop::Ub {
                            kind: UbKind::BuiltinArgument,
                            at: at.clone(),
                        });
                    }
                    Some(BigInt::from(1) << exponent)
                }
                _ => None,
            };
            if let Some(power) = power {
                return self.integer(value, &power).map(Some);
            }
        }
        if let Some(add) = match family(base, &["addc", "subc"]) {
            Some(family) => Some(family == "addc"),
            None if base == "addcb" => Some(true),
            None if base == "subcb" => Some(false),
            None => None,
        } {
            return self.carry(value, name, add, operands, at).map(Some);
        }
        Ok(Some(match base {
            "trap" | "verbose_trap" | "debugtrap" => {
                return Err(Stop::Trap { at: at.clone() });
            }
            "unreachable" => {
                return Err(Stop::Ub {
                    kind: UbKind::Unreachable,
                    at: at.clone(),
                });
            }
            "alloca" | "alloca_uninitialized" => self.alloca_call(value, name, operands)?,
            "alloca_with_align"
            | "alloca_with_align_uninitialized"
            | "alloca_with_align_and_max" => {
                let [Val::Int(size), Val::Int(bits), ..] = operands else {
                    return wrong_arguments(name);
                };
                self.alloca(value, size, Some(bits))?
            }
            "expect" | "expect_with_probability" | "unpredictable" => operands.first().cloned(),
            "assume" => {
                self.assume(operands, at.clone())?;
                None
            }
            "assume_aligned" => self.assume_aligned(name, operands, at)?,
            "prefetch"
            | "cpu_init"
            | "__clear_cache"
            | "assume_dereferenceable"
            | "assume_separate_storage" => None,
            "flt_rounds" => {
                let mode = self.rounding_code();
                self.integer(value, &BigInt::from(mode))?
            }
            "set_flt_rounds" => {
                let [Val::Int(mode)] = operands else {
                    return wrong_arguments(name);
                };
                self.set_rounding_code(&mode.to_bigint(), at)?;
                None
            }
            _ => return Ok(None),
        }))
    }

    pub(super) fn force_argument(
        &mut self,
        operand: &Val,
        argument: Option<&Value>,
    ) -> Result<Val, Stop> {
        match (operand, argument) {
            (Val::Undefined, Some(argument)) => self.force(Val::Undefined, &argument.ty),
            (operand, _) => Ok(operand.clone()),
        }
    }

    pub(super) fn integer(&self, value: &Value, result: &BigInt) -> ValOutcome {
        let ty = self.int_type(&value.ty)?;
        Ok(Some(Val::Int(FastInt::from_int(&Int::new(
            ty.wrap(result),
            ty,
        )))))
    }

    fn rotate(&mut self, value: &Value, name: &str, left: bool, operands: &[Val]) -> ValOutcome {
        let [Val::Int(int), Val::Int(amount)] = operands else {
            return wrong_arguments(name);
        };
        let amount = amount.to_bigint();
        let amount = if left { amount } else { -amount };
        self.integer(value, &Bits::new(int).rotated_left(&amount))
    }

    fn count_zeros(
        &mut self,
        value: &Value,
        leading: bool,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let (Some(Val::Int(int)), fallback) = (operands.first(), operands.get(1)) else {
            return wrong_arguments(&at.op);
        };
        let bits = Bits::new(int);
        if bits.is_zero() {
            return match fallback {
                Some(Val::Int(fallback)) => self.integer(value, &fallback.to_bigint()),
                _ => Err(Stop::Ub {
                    kind: UbKind::BuiltinArgument,
                    at: at.clone(),
                }),
            };
        }
        let count = if leading {
            bits.leading_zeros()
        } else {
            bits.trailing_zeros()
        };
        self.integer(value, &BigInt::from(count))
    }

    fn carry(
        &mut self,
        value: &Value,
        name: &str,
        add: bool,
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let [
            Val::Int(left),
            Val::Int(right),
            Val::Int(carry),
            Val::Ptr(out),
        ] = operands
        else {
            return wrong_arguments(name);
        };
        let ty = left.ty;
        let step = |left: BigInt, right: BigInt| {
            let exact = if add { left + right } else { left - right };
            (ty.wrap(&exact), !ty.fits(&exact))
        };
        let (partial, first) = step(left.to_bigint(), right.to_bigint());
        let (result, second) = step(partial, carry.to_bigint());
        let carry = FastInt::from_u64_wrapped(u64::from(first || second), ty);
        self.store_at(*out, &value.ty, &Val::Int(carry), at)?;
        self.integer(value, &result)
    }

    fn assume(&mut self, operands: &[Val], at: Site) -> Result<(), Stop> {
        let [condition] = operands else {
            return wrong_arguments(&at.op);
        };
        if self.truth(condition)? {
            Ok(())
        } else {
            Err(Stop::Ub {
                kind: UbKind::FalseAssumption,
                at,
            })
        }
    }

    fn assume_aligned(&mut self, name: &str, operands: &[Val], at: &Site) -> ValOutcome {
        let (Some(Val::Ptr(pointer)), Some(Val::Int(align))) = (operands.first(), operands.get(1))
        else {
            return wrong_arguments(name);
        };
        let offset = match operands.get(2) {
            Some(Val::Int(offset)) => offset.to_bigint(),
            _ => BigInt::from(0),
        };
        let address = BigInt::from(self.memory.addr_of(*pointer)) - offset;
        let align = align.to_bigint();
        if align > BigInt::from(0) && address % align != BigInt::from(0) {
            return Err(Stop::Ub {
                kind: UbKind::FalseAssumption,
                at: at.clone(),
            });
        }
        Ok(Some(Val::Ptr(*pointer)))
    }

    /// Runs `__builtin_elementwise_*` on each lane of a vector, or on a scalar.
    fn elementwise(
        &mut self,
        value: &Value,
        operation: &str,
        arguments: &[Value],
        operands: &[Val],
        at: &Site,
    ) -> ValOutcome {
        let element = match resolve_type(self.module, &value.ty)? {
            Type::Vector { element, .. } => Type::Numeric(*element),
            _ => value.ty.clone(),
        };
        let signed = self.int_type(&element).is_ok_and(|ty| ty.signed);
        let name = match operation {
            "add_sat" if signed => "llvm.sadd.sat",
            "add_sat" => "llvm.uadd.sat",
            "sub_sat" if signed => "llvm.ssub.sat",
            "sub_sat" => "llvm.usub.sat",
            "clzg" => "llvm.ctlz",
            "ctzg" => "llvm.cttz",
            "abs" if self.int_type(&element).is_err() => "llvm.fabs",
            _ => &format!("llvm.{operation}"),
        };
        self.lanewise(value, name, arguments, operands, at)
    }

    fn alloca_call(&mut self, value: &Value, name: &str, operands: &[Val]) -> ValOutcome {
        match operands {
            [Val::Int(size)] => self.alloca(value, size, None),
            _ => wrong_arguments(name),
        }
    }

    pub(super) fn alloca(
        &mut self,
        value: &Value,
        size: &FastInt,
        align_bits: Option<&FastInt>,
    ) -> ValOutcome {
        let layout = self.module.alloca;
        let length = |int: &FastInt| {
            u64::try_from(int.to_bigint()).map_err(|_| Stop::Unsupported("alloca size".into()))
        };
        let size = length(size)?;
        let (padding, align) = match align_bits {
            Some(bits) => (0, (length(bits)? / 8).max(layout.alignment)),
            None => (layout.padding, layout.alignment),
        };
        self.memory_dirty = true;
        let alloc = self.memory.alloca(size, padding, align, Byte::UNINIT)?;
        self.frame.allocas.push(alloc);
        Ok(Some(Val::Ptr(Pointer {
            prov: Some(Provenance::Alloc(alloc)),
            offset: 0,
            width: pointer_width(self.module, &value.ty)?,
        })))
    }

    pub(super) fn free_allocas(&mut self) {
        self.free_allocas_after(0);
    }

    pub(super) fn free_allocas_after(&mut self, kept: usize) {
        if self.frame.allocas.len() <= kept {
            return;
        }
        let allocas = self.frame.allocas.split_off(kept);
        if let Some(&first) = allocas.first() {
            self.memory.pop_stack(first);
        }
        for alloc in allocas {
            self.memory.free(alloc);
        }
    }
}

fn is_plain_query(base: &str) -> bool {
    matches!(base, "popcount" | "parity" | "ffs" | "clrsb")
}

pub(super) fn saturate(ty: IntType, exact: BigInt) -> BigInt {
    exact.clamp(ty.min(), ty.max())
}
