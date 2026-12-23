use super::Parser;
use super::cursor::Result;
use super::span;
use crate::{
    Access, AggregateMember, AggregateTarget, ArithOp, ArithSema, Atomicity, BitFieldAccess,
    Callee, CompareExchangeForm, CompareOp, ComplexRange, Contraction, ConversionKind,
    ConversionReason, ConversionSema, Exceptions, FenceScope, Fits, FixedOverflow, FixedRounding,
    FloatClassTest, FloatType, FloatingSemantics, LogicalOp, MemoryOrder, Number, NumericType,
    Overflow, OverflowResult, Place, PlaceKind, Rounding, ShiftFill, ShuffleMask, SyncScope, Type,
    UbPolicy, UnaryArithOp, VaClass, VaConvention, VaPassing, Value, ValueKind, Weakness,
};
use num_bigint::{BigInt, BigUint};
use rustc_apfloat::Float;
use rustc_apfloat::ieee::{BFloat, Half, Quad, X87DoubleExtended};

fn make(ty: Type, kind: ValueKind) -> Value {
    Value {
        ty,
        node: span(kind),
    }
}

fn arith_op(word: &str) -> Option<ArithOp> {
    Some(match word {
        "add" => ArithOp::Add,
        "sub" => ArithOp::Sub,
        "mul" => ArithOp::Mul,
        "div" => ArithOp::Div,
        "rem" => ArithOp::Rem,
        "and" => ArithOp::And,
        "or" => ArithOp::Or,
        "xor" => ArithOp::Xor,
        "shl" => ArithOp::Shl,
        "shr" => ArithOp::Shr,
        "minnum" => ArithOp::MinNum,
        "maxnum" => ArithOp::MaxNum,
        "minimum" => ArithOp::Minimum,
        "maximum" => ArithOp::Maximum,
        "minimum_num" => ArithOp::MinimumNum,
        "maximum_num" => ArithOp::MaximumNum,
        _ => return None,
    })
}

fn compare_op(word: &str) -> Option<CompareOp> {
    Some(match word {
        "eq" => CompareOp::Eq,
        "ne" => CompareOp::Ne,
        "lt" => CompareOp::Lt,
        "le" => CompareOp::Le,
        "gt" => CompareOp::Gt,
        "ge" => CompareOp::Ge,
        _ => return None,
    })
}

fn conversion_kind(word: &str) -> Option<ConversionKind> {
    Some(match word {
        "widen" => ConversionKind::Widen,
        "truncate" => ConversionKind::Truncate,
        "reinterpret" => ConversionKind::Reinterpret,
        "bit_cast" => ConversionKind::BitCast,
        "from_bool" => ConversionKind::FromBool,
        "int_to_float" => ConversionKind::IntToFloat,
        "float_widen" => ConversionKind::FloatWiden,
        "float_narrow" => ConversionKind::FloatNarrow,
        "float_convert" => ConversionKind::FloatConvert,
        "float_to_int" => ConversionKind::FloatToInt,
        "pointer_cast" => ConversionKind::PointerCast,
        "address_space_cast" => ConversionKind::AddressSpaceCast,
        "real_to_complex" => ConversionKind::RealToComplex,
        "complex_to_real" => ConversionKind::ComplexToReal,
        "complex_to_imag" => ConversionKind::ComplexToImag,
        "complex_convert" => ConversionKind::ComplexConvert,
        "real_to_imaginary" => ConversionKind::RealToImaginary,
        "imaginary_to_real" => ConversionKind::ImaginaryToReal,
        "imaginary_to_complex" => ConversionKind::ImaginaryToComplex,
        "complex_to_imaginary" => ConversionKind::ComplexToImaginary,
        "imaginary_convert" => ConversionKind::ImaginaryConvert,
        "vector_splat" => ConversionKind::VectorSplat,
        "vector_bit_cast" => ConversionKind::VectorBitCast,
        "int_to_fixed" => ConversionKind::IntToFixed,
        "fixed_to_int" => ConversionKind::FixedToInt,
        "float_to_fixed" => ConversionKind::FloatToFixed,
        "fixed_to_float" => ConversionKind::FixedToFloat,
        "fixed_convert" => ConversionKind::FixedConvert,
        "enum_to_int" => ConversionKind::EnumToInt,
        "int_to_enum" => ConversionKind::IntToEnum,
        "ptr_to_int" => ConversionKind::PtrToInt,
        "int_to_ptr" => ConversionKind::IntToPtr,
        _ => return None,
    })
}

fn conversion_reason(word: &str) -> Option<ConversionReason> {
    Some(match word {
        "return" => ConversionReason::Return,
        "assign" => ConversionReason::Assign,
        "arg" => ConversionReason::Arg,
        "vararg" => ConversionReason::Vararg,
        "promotion" => ConversionReason::Promotion,
        "usual_arith" => ConversionReason::UsualArith,
        "excess_precision" => ConversionReason::ExcessPrecision,
        "explicit" => ConversionReason::Explicit,
        _ => return None,
    })
}

fn parse_float(format: FloatType, text: &str) -> Option<u128> {
    fn apfloat<T: Float + std::str::FromStr>(text: &str) -> Option<u128> {
        text.parse::<T>().ok().map(|value| value.to_bits())
    }
    match format {
        FloatType::F32 => text
            .parse::<f32>()
            .ok()
            .map(|value| u128::from(value.to_bits())),
        FloatType::F64 => text
            .parse::<f64>()
            .ok()
            .map(|value| u128::from(value.to_bits())),
        FloatType::BF16 => apfloat::<BFloat>(text),
        FloatType::F16 => apfloat::<Half>(text),
        FloatType::F80 => apfloat::<X87DoubleExtended>(text),
        FloatType::F128 => apfloat::<Quad>(text),
        FloatType::D32 | FloatType::D64 | FloatType::D128 => None,
    }
}

type Attributes<'a> = Vec<(&'a str, &'a str)>;

fn lookup<'a>(attributes: &Attributes<'a>, key: &str) -> Option<&'a str> {
    attributes
        .iter()
        .find_map(|(name, value)| (*name == key).then_some(*value))
}

impl<'a> Parser<'a> {
    fn eat_key(&mut self, key: &str) -> bool {
        let start = self.cur.pos();
        if self.cur.eat(",") && self.cur.eat_word(key) {
            return true;
        }
        self.cur.reset(start);
        false
    }

    fn simple_attributes(&mut self) -> Result<Attributes<'a>> {
        let mut attributes = Vec::new();
        while self.cur.eat(",") {
            let key = self.cur.word()?;
            self.cur.expect("=")?;
            self.cur.skip_spaces();
            let value = self.cur.until(&[',', '>']).trim();
            attributes.push((key, value));
        }
        Ok(attributes)
    }

    fn resolve(&self, ty: &Type) -> Type {
        let mut ty = ty.clone();
        for _ in 0..64 {
            let Type::Defined(id) = &ty else {
                break;
            };
            match self.env.aliases.get(&id.0) {
                Some(target) => ty = target.clone(),
                None => break,
            }
        }
        ty
    }

    fn pointee(&self, ty: &Type) -> (Type, Access) {
        match self.resolve(ty) {
            Type::Pointer {
                pointee, access, ..
            } => (*pointee, access),
            Type::Array { element, .. } | Type::VariableArray { element, .. } => {
                (*element, Access::default())
            }
            _ => (Type::Void, Access::default()),
        }
    }

    fn place_type(&self, kind: &PlaceKind) -> (Type, Access) {
        match kind {
            PlaceKind::Binding(id) => self
                .env
                .bindings
                .get(&id.0)
                .cloned()
                .unwrap_or((Type::Void, Access::default())),
            PlaceKind::Deref(value) => self.pointee(&value.ty),
            PlaceKind::Index { base, .. } => self.pointee(&base.ty),
            PlaceKind::CompoundLiteral { initializer, .. }
            | PlaceKind::Temporary { initializer, .. } => {
                (initializer.ty.clone(), Access::default())
            }
            PlaceKind::ComplexPart { base, .. } => match self.resolve(&base.ty) {
                Type::Complex(component) => (Type::Numeric(component), base.access),
                _ => (Type::Void, base.access),
            },
            PlaceKind::Field { base, index, .. } => {
                let field = match self.resolve(&base.ty) {
                    Type::Defined(id) => self
                        .env
                        .records
                        .get(&id.0)
                        .and_then(|fields| fields.get(*index))
                        .cloned(),
                    _ => None,
                };
                let (ty, access) = field.unwrap_or((Type::Void, Access::default()));
                (ty, base.access.union(access))
            }
            PlaceKind::Lane { base, .. } => match self.resolve(&base.ty) {
                Type::Vector { element, .. } => (Type::Numeric(element), base.access),
                _ => (Type::Void, base.access),
            },
            PlaceKind::Swizzle { base, lanes } => match self.resolve(&base.ty) {
                Type::Vector { element, .. } => {
                    (Type::vector(element, lanes.len() as u32), base.access)
                }
                _ => (Type::Void, base.access),
            },
        }
    }

    pub(super) fn place(&mut self, top: Option<(Type, Access)>) -> Result<Place> {
        let kind = crate::deep(|| self.place_kind())?;
        let derived = self.place_type(&kind);
        self.skip_metadata()?;
        let (ty, access) = top.unwrap_or(derived);
        Ok(Place::new(ty, kind, access))
    }

    fn place_kind(&mut self) -> Result<PlaceKind> {
        if self.cur.peek("%") {
            return Ok(PlaceKind::Binding(self.binding()?));
        }
        let start = self.cur.pos();
        let word = self.cur.word()?;
        Ok(match word {
            "deref" => {
                self.cur.expect("(")?;
                let value = self.value()?;
                self.cur.expect(")")?;
                PlaceKind::Deref(Box::new(value))
            }
            "compound_literal" => {
                let object = self.binding()?;
                let storage = self.storage_attribute()?;
                let alignment = if self.cur.eat("[align=") {
                    let alignment = self.cur.number()?;
                    self.cur.expect("]")?;
                    Some(alignment)
                } else {
                    None
                };
                self.cur.expect("=")?;
                let initializer = self.value()?;
                self.bind(object, initializer.ty.clone(), Access::default());
                PlaceKind::CompoundLiteral {
                    object,
                    storage,
                    alignment,
                    initializer: Box::new(initializer),
                }
            }
            "temporary" => {
                let object = self.binding()?;
                self.cur.expect("=")?;
                let initializer = self.value()?;
                self.bind(object, initializer.ty.clone(), Access::default());
                PlaceKind::Temporary {
                    object,
                    initializer: Box::new(initializer),
                }
            }
            "real" | "imag" => {
                self.cur.expect("(")?;
                let base = self.place(None)?;
                self.cur.expect(")")?;
                PlaceKind::ComplexPart {
                    base: Box::new(base),
                    imaginary: word == "imag",
                }
            }
            "index" => {
                self.cur.expect("(")?;
                let base = self.value()?;
                self.cur.expect(",")?;
                let index = self.value()?;
                self.cur.expect(")")?;
                PlaceKind::Index {
                    base: Box::new(base),
                    index: Box::new(index),
                }
            }
            "lane" => {
                self.cur.expect("(")?;
                let base = self.place(None)?;
                self.cur.expect(",")?;
                let index = self.value()?;
                self.cur.expect(")")?;
                PlaceKind::Lane {
                    base: Box::new(base),
                    index: Box::new(index),
                }
            }
            "swizzle" => {
                self.cur.expect("<lanes=")?;
                let lanes = self.int_list()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let base = self.place(None)?;
                self.cur.expect(")")?;
                PlaceKind::Swizzle {
                    base: Box::new(base),
                    lanes,
                }
            }
            word if word.starts_with("bitfield") || word.starts_with("field") => {
                let digits = word.trim_start_matches("bit").trim_start_matches("field");
                let index = digits
                    .parse()
                    .map_err(|_| self.cur.error(format!("bad field index in `{word}`")))?;
                let bits = if word.starts_with("bit") {
                    self.cur.expect("<unit=")?;
                    let unit = self.cur.number()?;
                    self.cur.expect(", bytes=")?;
                    let unit_offset: u64 = self.cur.number()?;
                    self.cur.expect("..")?;
                    let unit_end: u64 = self.cur.number()?;
                    self.cur.expect(", bits=")?;
                    let bit_offset: u64 = self.cur.number()?;
                    self.cur.expect("..")?;
                    let bit_end: u64 = self.cur.number()?;
                    self.cur.expect(">")?;
                    Some(BitFieldAccess {
                        unit,
                        unit_offset,
                        unit_size: unit_end - unit_offset,
                        bit_offset,
                        width: (bit_end - bit_offset) as u32,
                    })
                } else {
                    None
                };
                self.cur.expect("(")?;
                let base = self.place(None)?;
                self.cur.expect(")")?;
                PlaceKind::Field {
                    base: Box::new(base),
                    index,
                    bits,
                }
            }
            other => {
                self.cur.reset(start);
                return Err(self.cur.error(format!("unknown place `{other}`")));
            }
        })
    }

    fn memory_order(&mut self) -> Result<MemoryOrder> {
        Ok(match self.cur.word()? {
            "relaxed" => MemoryOrder::Relaxed,
            "consume" => MemoryOrder::Consume,
            "acquire" => MemoryOrder::Acquire,
            "release" => MemoryOrder::Release,
            "acq_rel" => MemoryOrder::AcqRel,
            "seq_cst" => MemoryOrder::SeqCst,
            "dynamic" => MemoryOrder::Dynamic(Box::new(self.dynamic()?)),
            other => return Err(self.cur.error(format!("unknown memory order `{other}`"))),
        })
    }

    fn dynamic(&mut self) -> Result<Value> {
        self.cur.expect("(")?;
        let value = self.value()?;
        self.cur.expect(")")?;
        Ok(value)
    }

    fn sync_scope(&mut self) -> Result<SyncScope> {
        if !self.eat_key("sync_scope") {
            return Ok(SyncScope::System);
        }
        self.cur.expect("=")?;
        Ok(match self.cur.word()? {
            "system" => SyncScope::System,
            "device" => SyncScope::Device,
            "workgroup" => SyncScope::Workgroup,
            "wavefront" => SyncScope::Wavefront,
            "single" => SyncScope::Single,
            "cluster" => SyncScope::Cluster,
            "dynamic" => SyncScope::Dynamic(Box::new(self.dynamic()?)),
            other => return Err(self.cur.error(format!("unknown sync scope `{other}`"))),
        })
    }

    pub(super) fn access(&mut self) -> Result<Access> {
        let mut access = Access::default();
        if self.eat_key("volatile") {
            access.volatile = true;
        }
        if self.eat_key("align") {
            self.cur.expect("=")?;
            access.align = Some(self.cur.number()?);
        }
        Ok(access)
    }

    pub(super) fn ordering(&mut self, access: &mut Access) -> Result<Option<Atomicity>> {
        if !self.eat_key("atomic") {
            return Ok(None);
        }
        self.cur.expect("=")?;
        let order = self.memory_order()?;
        let scope = self.sync_scope()?;
        access.atomic = true;
        Ok(Some(Atomicity { order, scope }))
    }

    pub(super) fn fence(&mut self) -> Result<(Atomicity, FenceScope)> {
        self.cur.expect("<scope=")?;
        let scope = match self.cur.word()? {
            "thread" => FenceScope::Thread,
            "signal" => FenceScope::Signal,
            other => return Err(self.cur.error(format!("unknown fence scope `{other}`"))),
        };
        self.cur.expect(", order=")?;
        let order = self.memory_order()?;
        let sync = self.sync_scope()?;
        self.cur.expect(">")?;
        Ok((Atomicity { order, scope: sync }, scope))
    }

    pub(super) fn assert_arguments(&mut self) -> Result<(Option<Value>, Option<String>)> {
        self.cur.expect("(")?;
        let condition = if self.cur.eat_word("false") {
            None
        } else {
            Some(self.value()?)
        };
        let message = if self.cur.eat(",") {
            Some(self.cur.string()?)
        } else {
            None
        };
        self.cur.expect(")")?;
        Ok((condition, message))
    }

    fn constant(&mut self, ty: &Type) -> Result<Number> {
        self.cur.skip_spaces();
        let text = self.cur.until(&[')', '\n']).trim();
        let bad = || self.cur.error(format!("bad constant `{text}` for `{ty}`"));
        let bits = text
            .strip_prefix("bits=0x")
            .map(|hex| u128::from_str_radix(hex, 16).map_err(|_| bad()))
            .transpose()?;
        Ok(match self.resolve(ty) {
            Type::Bool => Number::Bool(match text {
                "true" => true,
                "false" => false,
                _ => return Err(bad()),
            }),
            Type::Numeric(NumericType::Float(format)) | Type::Imaginary(format) => {
                if format.is_decimal() {
                    Number::DecimalFloat(text.to_owned())
                } else {
                    Number::FloatBits(match bits {
                        Some(bits) => bits,
                        None => parse_float(format, text).ok_or_else(bad)?,
                    })
                }
            }
            _ => match bits {
                Some(bits) => Number::FloatBits(bits),
                None if text.starts_with('-') => {
                    Number::SignedInteger(text.parse::<BigInt>().map_err(|_| bad())?)
                }
                None => Number::Integer(text.parse::<BigUint>().map_err(|_| bad())?),
            },
        })
    }

    fn arith_semantics(&self, attributes: &Attributes<'_>) -> Result<ArithSema> {
        let overflow = |value: Option<&str>| -> Result<Overflow> {
            Ok(match value {
                None | Some("ub") => Overflow::Undefined,
                Some("wrap") => Overflow::Wrap,
                Some("trap") => Overflow::Trap,
                Some(other) => return Err(self.cur.error(format!("unknown overflow `{other}`"))),
            })
        };
        let ub = |key: &str| lookup(attributes, key).map(|_| UbPolicy::Undefined);
        let floating = || -> Result<FloatingSemantics> {
            Ok(FloatingSemantics {
                rounding: match lookup(attributes, "rounding") {
                    Some("environment") => Rounding::Environment,
                    _ => Rounding::NearestEven,
                },
                exceptions: match lookup(attributes, "exceptions") {
                    Some("observable") => Exceptions::Observable,
                    _ => Exceptions::Ignore,
                },
            })
        };
        let rounding = lookup(attributes, "rounding");
        Ok(if lookup(attributes, "complex").is_some() {
            if rounding.is_some() {
                ArithSema::ComplexFloating {
                    floating: floating()?,
                    range: match lookup(attributes, "range") {
                        Some("basic") => ComplexRange::Basic,
                        Some("improved") => ComplexRange::Improved,
                        _ => ComplexRange::Full,
                    },
                }
            } else {
                ArithSema::ComplexInteger {
                    overflow: overflow(lookup(attributes, "overflow"))?,
                    by_zero: ub("by_zero"),
                }
            }
        } else if let Some(rounding) = fixed_rounding(rounding) {
            ArithSema::FixedPoint {
                overflow: match lookup(attributes, "overflow") {
                    Some("saturate") => FixedOverflow::Saturate,
                    _ => FixedOverflow::Undefined,
                },
                rounding,
                by_zero: ub("by_zero"),
                amount_out_of_range: ub("amount_out_of_range"),
            }
        } else if rounding.is_some() {
            ArithSema::Floating {
                floating: floating()?,
                contract: match lookup(attributes, "contract") {
                    Some("off") => Contraction::Off,
                    Some("fast") => Contraction::Fast,
                    _ => Contraction::On,
                },
            }
        } else if let Some(fill) = lookup(attributes, "fill") {
            ArithSema::ShiftRight {
                fill: if fill == "zero_extend" {
                    ShiftFill::ZeroExtend
                } else {
                    ShiftFill::SignExtend
                },
                amount_out_of_range: UbPolicy::Undefined,
            }
        } else if lookup(attributes, "amount_out_of_range").is_some() {
            ArithSema::ShiftLeft {
                overflow: overflow(lookup(attributes, "overflow"))?,
                amount_out_of_range: UbPolicy::Undefined,
                negative_left: ub("negative_left"),
            }
        } else if lookup(attributes, "by_zero").is_some() {
            ArithSema::Division {
                by_zero: UbPolicy::Undefined,
                min_by_neg_one: ub("min_by_neg_one"),
            }
        } else if let Some(value) = lookup(attributes, "overflow") {
            ArithSema::Integer {
                overflow: overflow(Some(value))?,
            }
        } else {
            ArithSema::Exact
        })
    }

    fn conversion_semantics(&self, attributes: &Attributes<'_>) -> ConversionSema {
        let floating = FloatingSemantics {
            rounding: match lookup(attributes, "rounding") {
                Some("environment") => Rounding::Environment,
                _ => Rounding::NearestEven,
            },
            exceptions: match lookup(attributes, "exceptions") {
                Some("observable") => Exceptions::Observable,
                _ => Exceptions::Ignore,
            },
        };
        if let Some(fits) = lookup(attributes, "fits") {
            ConversionSema::Fits(if fits == "always" {
                Fits::Always
            } else {
                Fits::Unknown
            })
        } else if let Some(exact) = lookup(attributes, "exact") {
            ConversionSema::IntToFloat {
                exact: exact == "true",
                floating,
            }
        } else if lookup(attributes, "out_of_range").is_some() {
            ConversionSema::Exceptions(floating.exceptions)
        } else if let Some(rounding) = fixed_rounding(lookup(attributes, "rounding")) {
            ConversionSema::FixedPoint {
                overflow: match lookup(attributes, "overflow") {
                    Some("saturate") => FixedOverflow::Saturate,
                    _ => FixedOverflow::Undefined,
                },
                rounding,
            }
        } else if lookup(attributes, "rounding").is_some() {
            ConversionSema::Floating(floating)
        } else {
            ConversionSema::Exact
        }
    }

    fn values_until_close(&mut self) -> Result<Vec<Value>> {
        let mut values = Vec::new();
        while !self.cur.peek(")") {
            if !values.is_empty() {
                self.cur.expect(",")?;
            }
            values.push(self.value()?);
        }
        self.cur.expect(")")?;
        Ok(values)
    }

    fn two_values(&mut self) -> Result<(Value, Value)> {
        self.cur.expect("(")?;
        let left = self.value()?;
        self.cur.expect(",")?;
        let right = self.value()?;
        self.cur.expect(")")?;
        Ok((left, right))
    }

    fn one_value(&mut self) -> Result<Value> {
        self.cur.expect("(")?;
        let value = self.value()?;
        self.cur.expect(")")?;
        Ok(value)
    }

    pub(super) fn type_argument(&mut self) -> Result<Type> {
        self.cur.expect("<")?;
        self.ty()
    }

    fn va_convention(&mut self) -> VaConvention {
        if self.cur.eat("<win64>") {
            VaConvention::Win64
        } else {
            VaConvention::Target
        }
    }

    fn enclosed_place(&mut self) -> Result<Place> {
        self.cur.expect("(")?;
        let place = self.place(None)?;
        self.cur.expect(")")?;
        Ok(place)
    }

    pub(super) fn value(&mut self) -> Result<Value> {
        let mut value = crate::deep(|| self.value_core())?;
        value.node.sequencing = self.value_sequencing()?;
        Ok(value)
    }

    fn value_core(&mut self) -> Result<Value> {
        let start = self.cur.pos();
        let word = self.cur.word()?;
        if word == "void" && !self.cur.rest().starts_with('<') {
            return Ok(make(Type::Void, ValueKind::Void));
        }
        Ok(match word {
            "const" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let number = self.constant(&ty)?;
                self.cur.expect(")")?;
                make(ty, ValueKind::Constant(number))
            }
            "null" | "old" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                make(
                    ty,
                    if word == "null" {
                        ValueKind::Null
                    } else {
                        ValueKind::OldValue
                    },
                )
            }
            "code_units" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let units = self.int_list()?;
                self.cur.expect(")")?;
                make(ty, ValueKind::CodeUnits(units))
            }
            "aggregate" => {
                let ty = self.type_argument()?;
                self.cur.expect(", zero_fill=")?;
                let zero_fill = self.cur.boolean()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let mut members = Vec::new();
                while !self.cur.peek(")") {
                    if !members.is_empty() {
                        self.cur.expect(",")?;
                    }
                    let target = self.cur.word()?;
                    let target = if let Some(index) = target.strip_prefix("field") {
                        AggregateTarget::Field(
                            index
                                .parse()
                                .map_err(|_| self.cur.error("bad field index"))?,
                        )
                    } else if let Some(index) = target.strip_prefix("index") {
                        let start = index.parse().map_err(|_| self.cur.error("bad index"))?;
                        if self.cur.eat("..=") {
                            AggregateTarget::Range {
                                start,
                                end: self.cur.number()?,
                            }
                        } else {
                            AggregateTarget::Index(start)
                        }
                    } else {
                        return Err(self.cur.error(format!("bad aggregate member `{target}`")));
                    };
                    self.cur.expect("=")?;
                    let value = self.value()?;
                    members.push(AggregateMember { target, value });
                }
                self.cur.expect(")")?;
                make(ty, ValueKind::Aggregate { members, zero_fill })
            }
            "copy" => {
                let ty = self.type_argument()?;
                self.cur.expect(", reason=")?;
                let reason = self.reason()?;
                self.cur.expect(">")?;
                let operand = self.one_value()?;
                make(
                    ty,
                    ValueKind::Copy {
                        operand: Box::new(operand),
                        reason,
                    },
                )
            }
            "read" => {
                let ty = self.type_argument()?;
                let mut access = self.access()?;
                let ordering = self.ordering(&mut access)?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let place = self.place(Some((ty.clone(), access)))?;
                self.cur.expect(")")?;
                make(ty, ValueKind::Read { place, ordering })
            }
            "store" => {
                let ty = self.type_argument()?;
                let mut access = self.access()?;
                let ordering = self.ordering(&mut access)?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let place = self.place(None)?;
                let place = Place { access, ..place };
                self.cur.expect(",")?;
                let value = self.value()?;
                self.cur.expect(")")?;
                make(
                    ty,
                    ValueKind::Store {
                        place,
                        value: Box::new(value),
                        ordering,
                    },
                )
            }
            "update" => {
                let ty = self.type_argument()?;
                self.cur.expect(", result=")?;
                let postfix = match self.cur.word()? {
                    "old" => true,
                    "new" => false,
                    other => {
                        return Err(self.cur.error(format!("unknown update result `{other}`")));
                    }
                };
                let mut access = self.access()?;
                let ordering = self.ordering(&mut access)?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let place = self.place(None)?;
                let place = Place { access, ..place };
                self.cur.expect(",")?;
                let computation = self.value()?;
                self.cur.expect(")")?;
                make(
                    ty,
                    ValueKind::Update {
                        place,
                        computation: Box::new(computation),
                        postfix,
                        ordering,
                    },
                )
            }
            "compare_exchange" => {
                let ty = self.type_argument()?;
                let mut access = self.access()?;
                access.atomic = true;
                self.cur.expect(", form=")?;
                let form = match self.cur.word()? {
                    "write_back" => CompareExchangeForm::WriteBack,
                    "success" => CompareExchangeForm::Success,
                    "old" => CompareExchangeForm::Old,
                    other => return Err(self.cur.error(format!("unknown form `{other}`"))),
                };
                self.cur.expect(", weak=")?;
                let weak = match self.cur.word()? {
                    "false" => Weakness::Strong,
                    "true" => Weakness::Weak,
                    "dynamic" => Weakness::Dynamic(Box::new(self.dynamic()?)),
                    other => return Err(self.cur.error(format!("unknown weakness `{other}`"))),
                };
                self.cur.expect(", success=")?;
                let success = self.memory_order()?;
                self.cur.expect(", failure=")?;
                let failure = self.memory_order()?;
                let sync_scope = self.sync_scope()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let place = self.place(Some((ty.clone(), access)))?;
                self.cur.expect(",")?;
                let expected = self.value()?;
                self.cur.expect(",")?;
                let desired = self.value()?;
                self.cur.expect(")")?;
                let result = if form == CompareExchangeForm::Old {
                    ty
                } else {
                    Type::Bool
                };
                make(
                    result,
                    ValueKind::CompareExchange {
                        place,
                        expected: Box::new(expected),
                        desired: Box::new(desired),
                        success,
                        failure,
                        sync_scope,
                        weak,
                        form,
                    },
                )
            }
            "fence" => {
                let (ordering, scope) = self.fence()?;
                make(Type::Void, ValueKind::Fence { ordering, scope })
            }
            "assert" | "debug_assert" => {
                let (condition, message) = self.assert_arguments()?;
                make(
                    Type::Void,
                    ValueKind::Assert {
                        condition: condition.map(Box::new),
                        message,
                        debug_only: word == "debug_assert",
                    },
                )
            }
            "addr_of" | "function_decay" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                let place = self.enclosed_place()?;
                make(
                    ty,
                    if word == "addr_of" {
                        ValueKind::AddressOf(place)
                    } else {
                        ValueKind::FunctionDecay { place }
                    },
                )
            }
            "array_decay" => {
                let ty = self.type_argument()?;
                self.cur.expect(", length=")?;
                let length = self.option_number()?;
                self.cur.expect(">")?;
                let place = self.enclosed_place()?;
                make(ty, ValueKind::ArrayDecay { place, length })
            }
            "label_addr" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let label = self.binding()?;
                self.cur.expect(")")?;
                make(ty, ValueKind::LabelAddress(label))
            }
            "ptr_offset" => {
                let ty = self.type_argument()?;
                self.cur.expect(", subtract=")?;
                let subtract = self.cur.boolean()?;
                self.cur.expect(", element=")?;
                let element = self.ty()?;
                let attributes = self.simple_attributes()?;
                let overflow = match lookup(&attributes, "overflow") {
                    Some("wrap") => Overflow::Wrap,
                    Some("trap") => Overflow::Trap,
                    _ => Overflow::Undefined,
                };
                self.cur.expect(">")?;
                let (pointer, amount) = self.two_values()?;
                make(
                    ty,
                    ValueKind::PointerOffset {
                        pointer: Box::new(pointer),
                        amount: Box::new(amount),
                        subtract,
                        element,
                        overflow,
                    },
                )
            }
            "ptr_diff" => {
                let ty = self.type_argument()?;
                self.cur.expect(", element=")?;
                let element = self.ty()?;
                self.simple_attributes()?;
                self.cur.expect(">")?;
                let (left, right) = self.two_values()?;
                make(
                    ty,
                    ValueKind::PointerDifference {
                        left: Box::new(left),
                        right: Box::new(right),
                        element,
                    },
                )
            }
            "conditional" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let condition = self.value()?;
                self.cur.expect(",")?;
                let then_value = self.value()?;
                self.cur.expect(",")?;
                let else_value = self.value()?;
                self.cur.expect(")")?;
                make(
                    ty,
                    ValueKind::Conditional {
                        condition: Box::new(condition),
                        then_value: Box::new(then_value),
                        else_value: Box::new(else_value),
                    },
                )
            }
            "sequence" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                let (left, right) = self.two_values()?;
                make(
                    ty,
                    ValueKind::Sequence {
                        left: Box::new(left),
                        right: Box::new(right),
                    },
                )
            }
            "call" => {
                let ty = self.type_argument()?;
                self.cur.expect(", signature=")?;
                let signature = self.ty()?;
                let abi = if self.eat_key("abi") {
                    self.cur.expect("=")?;
                    Some(self.abi_signature()?)
                } else {
                    None
                };
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let callee = if self.cur.peek("%") {
                    Callee::Direct(self.binding()?)
                } else {
                    Callee::Indirect(Box::new(self.value()?))
                };
                let mut arguments = Vec::new();
                while self.cur.eat(",") {
                    arguments.push(self.value()?);
                }
                self.cur.expect(")")?;
                let abi =
                    abi.unwrap_or_else(|| self.trivial_abi(arguments.len(), ty != Type::Void));
                make(
                    ty,
                    ValueKind::Call {
                        callee,
                        signature,
                        abi,
                        arguments,
                    },
                )
            }
            "va_arg" => {
                let ty = self.type_argument()?;
                let convention = if self.eat_key("win64") {
                    VaConvention::Win64
                } else {
                    VaConvention::Target
                };
                let passing = if self.eat_key("memory") {
                    VaPassing::Memory
                } else if self.eat_key("indirect") {
                    VaPassing::Indirect
                } else if self.eat_key("regs") {
                    self.cur.expect("=[")?;
                    let mut classes = Vec::new();
                    while !self.cur.peek("]") {
                        if !classes.is_empty() {
                            self.cur.expect(",")?;
                        }
                        classes.push(match self.cur.word()? {
                            "int" => VaClass::Integer,
                            "sse" => VaClass::Sse,
                            "sse_wide" => VaClass::SseWide,
                            other => {
                                return Err(self.cur.error(format!("unknown va class `{other}`")));
                            }
                        });
                    }
                    self.cur.expect("]")?;
                    VaPassing::Registers(classes)
                } else if self.eat_key("hfa") {
                    self.cur.expect("=")?;
                    let shape = self.cur.word()?;
                    let (count, width) = shape
                        .split_once('x')
                        .and_then(|(count, width)| Some((count.parse().ok()?, width.parse().ok()?)))
                        .ok_or_else(|| self.cur.error(format!("bad hfa shape `{shape}`")))?;
                    VaPassing::Homogeneous { count, width }
                } else {
                    VaPassing::Scalar
                };
                self.cur.expect(">")?;
                let list = self.enclosed_place()?;
                make(
                    ty,
                    ValueKind::VaArg {
                        list,
                        convention,
                        passing,
                    },
                )
            }
            "va_start" | "va_end" => {
                let convention = self.va_convention();
                let list = self.enclosed_place()?;
                make(
                    Type::Void,
                    if word == "va_start" {
                        ValueKind::VaStart { list, convention }
                    } else {
                        ValueKind::VaEnd { list, convention }
                    },
                )
            }
            "va_copy" => {
                let convention = self.va_convention();
                self.cur.expect("(")?;
                let destination = self.place(None)?;
                self.cur.expect(",")?;
                let source = self.place(None)?;
                self.cur.expect(")")?;
                make(
                    Type::Void,
                    ValueKind::VaCopy {
                        destination,
                        source,
                        convention,
                    },
                )
            }
            "capture" => {
                self.cur.expect("<")?;
                let id = self.binding()?;
                self.cur.expect(">")?;
                let (extent, value) = self.two_values()?;
                self.bind(id, extent.ty.clone(), Access::default());
                make(
                    value.ty.clone(),
                    ValueKind::Capture {
                        id,
                        extent: Box::new(extent),
                        value: Box::new(value),
                    },
                )
            }
            "logical_and" | "logical_or" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                let (left, right) = self.two_values()?;
                make(
                    ty,
                    ValueKind::Logical {
                        op: if word == "logical_and" {
                            LogicalOp::And
                        } else {
                            LogicalOp::Or
                        },
                        left: Box::new(left),
                        right: Box::new(right),
                    },
                )
            }
            "float_class" => {
                let ty = self.type_argument()?;
                self.cur.expect(", test=")?;
                let test = match self.cur.word()? {
                    "nan" => FloatClassTest::Nan,
                    "infinite" => FloatClassTest::Infinite,
                    "finite" => FloatClassTest::Finite,
                    "normal" => FloatClassTest::Normal,
                    "subnormal" => FloatClassTest::Subnormal,
                    "zero" => FloatClassTest::Zero,
                    "signaling" => FloatClassTest::Signaling,
                    "sign_bit" => FloatClassTest::SignBit,
                    other => return Err(self.cur.error(format!("unknown class test `{other}`"))),
                };
                self.cur.expect(">")?;
                let operand = self.one_value()?;
                make(
                    ty,
                    ValueKind::FloatClass {
                        test,
                        operand: Box::new(operand),
                    },
                )
            }
            "lane" => {
                let ty = self.type_argument()?;
                self.cur.expect(">")?;
                let (vector, index) = self.two_values()?;
                make(
                    ty,
                    ValueKind::Lane {
                        vector: Box::new(vector),
                        index: Box::new(index),
                    },
                )
            }
            "shuffle" => {
                let ty = self.type_argument()?;
                self.cur.expect(", mask=")?;
                let mask = if self.cur.eat_word("dynamic") {
                    ShuffleMask::Dynamic(Box::new(self.dynamic()?))
                } else {
                    self.cur.expect("[")?;
                    let mut lanes = Vec::new();
                    while !self.cur.peek("]") {
                        if !lanes.is_empty() {
                            self.cur.expect(",")?;
                        }
                        lanes.push(if self.cur.eat_word("undef") {
                            None
                        } else {
                            Some(self.cur.number()?)
                        });
                    }
                    self.cur.expect("]")?;
                    ShuffleMask::Lanes(lanes)
                };
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let left = self.value()?;
                let right = if self.cur.eat(",") {
                    Some(Box::new(self.value()?))
                } else {
                    None
                };
                self.cur.expect(")")?;
                make(
                    ty,
                    ValueKind::Shuffle {
                        left: Box::new(left),
                        right,
                        mask,
                    },
                )
            }
            "intrinsic" => {
                let ty = self.type_argument()?;
                self.cur.expect(",")?;
                self.cur.skip_spaces();
                let name = self.cur.until(&['>', '\n']).trim().to_owned();
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let arguments = self.values_until_close()?;
                make(ty, ValueKind::Intrinsic { name, arguments })
            }
            "overflow_add" | "overflow_sub" | "overflow_mul" => {
                let op = match word {
                    "overflow_add" => ArithOp::Add,
                    "overflow_sub" => ArithOp::Sub,
                    _ => ArithOp::Mul,
                };
                let ty = self.type_argument()?;
                let discard = if self.eat_key("result") {
                    self.cur.expect("=")?;
                    Some(self.ty()?)
                } else {
                    None
                };
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let left = self.value()?;
                self.cur.expect(",")?;
                let right = self.value()?;
                let result = match discard {
                    Some(ty) => OverflowResult::Discard(ty),
                    None => {
                        self.cur.expect(",")?;
                        OverflowResult::Store(self.place(None)?)
                    }
                };
                self.cur.expect(")")?;
                make(
                    ty,
                    ValueKind::Overflow {
                        op,
                        left: Box::new(left),
                        right: Box::new(right),
                        result,
                    },
                )
            }
            "neg" | "not" | "bswap" => {
                let ty = self.type_argument()?;
                let attributes = self.simple_attributes()?;
                let semantics = self.arith_semantics(&attributes)?;
                self.cur.expect(">")?;
                let operand = self.one_value()?;
                make(
                    ty,
                    ValueKind::Unary {
                        op: match word {
                            "neg" => UnaryArithOp::Neg,
                            "not" => UnaryArithOp::Not,
                            _ => UnaryArithOp::ByteSwap,
                        },
                        operand: Box::new(operand),
                        semantics,
                    },
                )
            }
            word if arith_op(word).is_some() => {
                let ty = self.type_argument()?;
                let attributes = self.simple_attributes()?;
                let semantics = self.arith_semantics(&attributes)?;
                self.cur.expect(">")?;
                let (left, right) = self.two_values()?;
                make(
                    ty,
                    ValueKind::Arith {
                        op: arith_op(word).ok_or_else(|| self.cur.error("bad op"))?,
                        left: Box::new(left),
                        right: Box::new(right),
                        semantics,
                    },
                )
            }
            word if compare_op(word).is_some() => {
                let _operand_type = self.type_argument()?;
                let result = if self.eat_key("result") {
                    self.cur.expect("=")?;
                    self.ty()?
                } else {
                    Type::Bool
                };
                let reason = if self.eat_key("reason") {
                    self.cur.expect("=")?;
                    Some(self.reason()?)
                } else {
                    None
                };
                let exceptions = if self.eat_key("exceptions") {
                    self.cur.expect("=")?;
                    Some(match self.cur.word()? {
                        "observable" => Exceptions::Observable,
                        _ => Exceptions::Ignore,
                    })
                } else {
                    None
                };
                self.cur.expect(">")?;
                let (left, right) = self.two_values()?;
                make(
                    result,
                    ValueKind::Compare {
                        op: compare_op(word).ok_or_else(|| self.cur.error("bad op"))?,
                        left: Box::new(left),
                        right: Box::new(right),
                        exceptions,
                        reason,
                    },
                )
            }
            word if conversion_kind(word).is_some() => {
                let ty = self.type_argument()?;
                self.cur.expect(", reason=")?;
                let reason = self.reason()?;
                let attributes = self.simple_attributes()?;
                let semantics = self.conversion_semantics(&attributes);
                self.cur.expect(">")?;
                let operand = self.one_value()?;
                make(
                    ty,
                    ValueKind::Convert {
                        kind: conversion_kind(word).ok_or_else(|| self.cur.error("bad kind"))?,
                        operand: Box::new(operand),
                        reason,
                        semantics,
                    },
                )
            }
            other => {
                self.cur.reset(start);
                return Err(self.cur.unsupported(format!("value `{other}`")));
            }
        })
    }

    fn reason(&mut self) -> Result<ConversionReason> {
        let word = self.cur.word()?;
        conversion_reason(word).ok_or_else(|| self.cur.error(format!("unknown reason `{word}`")))
    }
}

fn fixed_rounding(name: Option<&str>) -> Option<FixedRounding> {
    match name? {
        "toward_zero" => Some(FixedRounding::TowardZero),
        "down" => Some(FixedRounding::Down),
        _ => None,
    }
}
