use num_bigint::{BigInt, BigUint};
use std::fmt;

#[derive(Debug, Clone, PartialEq, Eq)]
#[slate::sensitive]
pub enum Type {
    Void,
    Bool,
    Numeric(NumericType),
    Complex(NumericType),
    Imaginary(FloatType),
    FixedPoint(FixedPointType),
    Vector {
        element: NumericType,
        lanes: u32,
        #[slate::sensitive]
        scalable: Option<String>,
    },
    VaList,
    Sizeless(String),
    Defined(super::TypeId),
    Pointer {
        pointee: Box<Type>,
        is_const: bool,
        access: super::Access,
        #[slate::sensitive]
        space: PointerSpace,
    },
    BlockPointer {
        function: Box<Type>,
    },
    Array {
        element: Box<Type>,
        length: Option<u64>,
    },
    VariableArray {
        element: Box<Type>,
        extent: VariableExtent,
    },
    Function {
        return_type: Option<Box<Type>>,
        parameters: Vec<Type>,
        #[slate::sensitive]
        variadic: bool,
        prototyped: bool,
        #[slate::sensitive]
        convention: super::CallConv,
    },
}

/// the MS mixed-size pointer representations, named after clang's address spaces
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Hash)]
pub enum PointerSpace {
    #[default]
    Default,
    Ptr32Sptr,
    Ptr32Uptr,
    Ptr64,
}

impl PointerSpace {
    pub fn width(self, default_width: u32) -> u32 {
        match self {
            Self::Default => default_width,
            Self::Ptr32Sptr | Self::Ptr32Uptr => 32,
            Self::Ptr64 => 64,
        }
    }

    fn suffix(self) -> &'static str {
        match self {
            Self::Default => "",
            Self::Ptr32Sptr => ", ptr32_sptr",
            Self::Ptr32Uptr => ", ptr32_uptr",
            Self::Ptr64 => ", ptr64",
        }
    }
}

impl fmt::Display for Type {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Void => f.write_str("void"),
            Self::Defined(id) => write!(f, "@type{}", id.0),
            Self::Bool => f.write_str("bool"),
            Self::VaList => f.write_str("va_list"),
            Self::Sizeless(name) => write!(f, "sizeless<{name}>"),
            Self::Numeric(ty) => write!(f, "{ty}"),
            Self::Complex(ty) => write!(f, "complex<{ty}>"),
            Self::Imaginary(ty) => write!(f, "imaginary<{ty}>"),
            Self::FixedPoint(ty) => write!(f, "{ty}"),
            Self::Vector {
                element,
                lanes,
                scalable: None,
            } => write!(f, "vector<{element}, {lanes}>"),
            Self::Vector {
                element,
                lanes,
                scalable: Some(sizeless),
            } => write!(f, "vector<{element}, {lanes}, {sizeless}>"),
            Self::Pointer {
                pointee,
                is_const,
                access,
                space,
            } => write!(
                f,
                "ptr<{}{}{pointee}{}>",
                if *is_const { "const " } else { "" },
                access.prefix(),
                space.suffix()
            ),
            Self::BlockPointer { function } => write!(f, "block<{function}>"),
            Self::Array { element, length } => match length {
                Some(length) => write!(f, "array<{element}, {length}>"),
                None => write!(f, "array<{element}, incomplete>"),
            },
            Self::VariableArray { element, extent } => match extent {
                VariableExtent::Captured(binding) => write!(f, "vla<{element}, %{}>", binding.0),
                VariableExtent::Unspecified => write!(f, "vla<{element}, *>"),
            },
            Self::Function {
                return_type,
                parameters,
                variadic,
                prototyped,
                convention,
            } => {
                f.write_str("fn")?;
                if *convention != super::CallConv::C {
                    write!(f, " {convention}")?;
                }
                f.write_str("(")?;
                if !prototyped {
                    f.write_str("unprototyped")?;
                } else {
                    for (index, parameter) in parameters.iter().enumerate() {
                        if index != 0 {
                            f.write_str(", ")?;
                        }
                        write!(f, "{parameter}")?;
                    }
                    if *variadic {
                        f.write_str(if parameters.is_empty() {
                            "..."
                        } else {
                            ", ..."
                        })?;
                    }
                }
                write!(
                    f,
                    ") -> {}",
                    return_type
                        .as_ref()
                        .map_or("void".to_owned(), ToString::to_string)
                )
            }
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FixedPointType {
    pub width: u32,
    pub scale: u32,
    pub signed: bool,
    pub saturating: bool,
}

impl FixedPointType {
    pub fn integral_bits(self) -> u32 {
        self.width - self.scale - u32::from(self.signed)
    }

    pub fn storage(self) -> NumericType {
        NumericType::integer(self.width, self.signed)
    }
}

impl fmt::Display for FixedPointType {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(
            f,
            "{}fixed<{}, {}>",
            if self.saturating { "sat_" } else { "" },
            self.storage(),
            self.scale
        )
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum VariableExtent {
    Captured(super::BindingId),
    Unspecified,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum NumericType {
    Integer {
        width: u32,
        signed: bool,
        bit_precise: bool,
    },
    Float(FloatType),
}

impl NumericType {
    pub fn integer(width: u32, signed: bool) -> Self {
        Self::Integer {
            width,
            signed,
            bit_precise: false,
        }
    }

    pub fn bit_precise(width: u32, signed: bool) -> Self {
        Self::Integer {
            width,
            signed,
            bit_precise: true,
        }
    }
}

impl Type {
    pub fn unbind_extents(&mut self, unbind: &impl Fn(super::BindingId) -> bool) {
        match self {
            Self::VariableArray { element, extent } => {
                if matches!(extent, VariableExtent::Captured(id) if unbind(*id)) {
                    *extent = VariableExtent::Unspecified;
                }
                element.unbind_extents(unbind);
            }
            Self::Array { element, .. } => element.unbind_extents(unbind),
            Self::Pointer {
                pointee, space: _, ..
            } => pointee.unbind_extents(unbind),
            Self::BlockPointer { function } => function.unbind_extents(unbind),
            Self::Function {
                return_type,
                parameters,
                variadic: _,
                convention: _,
                ..
            } => {
                if let Some(ty) = return_type {
                    ty.unbind_extents(unbind);
                }
                for ty in parameters {
                    ty.unbind_extents(unbind);
                }
            }
            Self::Void
            | Self::Bool
            | Self::Numeric(_)
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::Sizeless(_)
            | Self::Defined(_) => {}
        }
    }

    pub fn captured_extents(&self, out: &mut Vec<super::BindingId>) {
        match self {
            Self::VariableArray { element, extent } => {
                if let VariableExtent::Captured(id) = extent {
                    out.push(*id);
                }
                element.captured_extents(out);
            }
            Self::Array { element, .. } => element.captured_extents(out),
            Self::Pointer { pointee, .. } => pointee.captured_extents(out),
            Self::BlockPointer { function } => function.captured_extents(out),
            Self::Function {
                return_type,
                parameters,
                ..
            } => {
                if let Some(ty) = return_type {
                    ty.captured_extents(out);
                }
                for ty in parameters {
                    ty.captured_extents(out);
                }
            }
            Self::Void
            | Self::Bool
            | Self::Numeric(_)
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::Sizeless(_)
            | Self::Defined(_) => {}
        }
    }

    pub fn vector(element: NumericType, lanes: u32) -> Self {
        Self::Vector {
            element,
            lanes,
            scalable: None,
        }
    }

    pub fn integer(width: u32, signed: bool) -> Self {
        Self::Numeric(NumericType::integer(width, signed))
    }

    pub fn bit_precise(width: u32, signed: bool) -> Self {
        Self::Numeric(NumericType::bit_precise(width, signed))
    }

    pub fn is_variably_modified(&self) -> bool {
        match self {
            Self::VariableArray { .. } => true,
            Self::Array { element, .. } => element.is_variably_modified(),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only arrays nest a variable extent in the type itself; a record with a VLA member is answered by TypeResolver::has_runtime_size"
            )]
            _ => false,
        }
    }

    pub fn integer_bits(&self) -> Option<(u32, bool)> {
        match self {
            Self::Bool => Some((1, false)),
            Self::Numeric(NumericType::Integer { width, signed, .. }) => Some((*width, *signed)),
            Self::Void
            | Self::Numeric(NumericType::Float(_))
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::Sizeless(_)
            | Self::Defined(_)
            | Self::Pointer { .. }
            | Self::BlockPointer { .. }
            | Self::Array { .. }
            | Self::VariableArray { .. }
            | Self::Function { .. } => None,
        }
    }

    pub fn numeric_domain(&self) -> Option<(NumericType, NumericDomain)> {
        match self {
            Self::Numeric(numeric) => Some((*numeric, NumericDomain::Real)),
            Self::Complex(component) => Some((*component, NumericDomain::Complex)),
            Self::Imaginary(format) => {
                Some((NumericType::Float(*format), NumericDomain::Imaginary))
            }
            Self::Void
            | Self::Bool
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::Sizeless(_)
            | Self::Defined(_)
            | Self::Pointer { .. }
            | Self::BlockPointer { .. }
            | Self::Array { .. }
            | Self::VariableArray { .. }
            | Self::Function { .. } => None,
        }
    }

    pub fn is_void_or_function(&self) -> bool {
        match self {
            Self::Void | Self::Function { .. } => true,
            Self::Bool
            | Self::Numeric(_)
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::Sizeless(_)
            | Self::Defined(_)
            | Self::Pointer { .. }
            | Self::BlockPointer { .. }
            | Self::Array { .. }
            | Self::VariableArray { .. } => false,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[slate::sensitive]
pub enum NumericDomain {
    Real,
    Complex,
    Imaginary,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub enum FloatType {
    BF16,
    F16,
    F32,
    F64,
    F80,
    F128,
    D32,
    D64,
    D128,
}

impl FloatType {
    pub fn is_decimal(self) -> bool {
        matches!(self, Self::D32 | Self::D64 | Self::D128)
    }

    pub fn exact_integer_bits(self) -> u32 {
        match self {
            Self::BF16 => 8,
            Self::F16 => 11,
            Self::F32 => 24,
            Self::F64 => 53,
            Self::F80 => 64,
            Self::F128 => 113,
            Self::D32 => 23,
            Self::D64 => 53,
            Self::D128 => 112,
        }
    }

    pub fn exponent_bits(self) -> u32 {
        match self {
            Self::F16 => 5,
            Self::BF16 | Self::F32 | Self::D32 => 8,
            Self::D64 => 10,
            Self::F64 => 11,
            Self::D128 => 14,
            Self::F80 | Self::F128 => 15,
        }
    }

    pub fn widens_from(self, from: Self) -> bool {
        self.is_decimal() == from.is_decimal()
            && self != from
            && self.exact_integer_bits() >= from.exact_integer_bits()
            && self.exponent_bits() >= from.exponent_bits()
    }
}

impl Number {
    pub fn float_zero(format: FloatType) -> Self {
        if format.is_decimal() {
            Self::DecimalFloat("0".to_owned())
        } else {
            Self::FloatBits(0)
        }
    }
}

impl fmt::Display for FloatType {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::BF16 => "bf16",
            Self::F16 => "f16",
            Self::F32 => "f32",
            Self::F64 => "f64",
            Self::F80 => "f80",
            Self::F128 => "f128",
            Self::D32 => "d32",
            Self::D64 => "d64",
            Self::D128 => "d128",
        })
    }
}

impl fmt::Display for NumericType {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Integer {
                width,
                signed,
                bit_precise,
            } => {
                write!(
                    f,
                    "{}{width}{}",
                    if *signed { 'i' } else { 'u' },
                    if *bit_precise { "b" } else { "" }
                )
            }
            Self::Float(format) => write!(f, "{format}"),
        }
    }
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub enum Overflow {
    #[default]
    Undefined,
    Wrap,
    Trap,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub enum Rounding {
    #[default]
    NearestEven,
    Environment,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub enum Exceptions {
    #[default]
    Ignore,
    Observable,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub struct FloatingSemantics {
    pub rounding: Rounding,
    pub exceptions: Exceptions,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub enum Contraction {
    Off,
    #[default]
    On,
    Fast,
}

#[derive(Default, Debug, Clone, Copy, PartialEq, Eq)]
pub enum ComplexRange {
    Basic,
    Improved,
    #[default]
    Full,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArithOp {
    Add,
    Sub,
    Mul,
    Div,
    Rem,
    And,
    Or,
    Xor,
    Shl,
    Shr,
    MinNum,
    MaxNum,
    Minimum,
    Maximum,
    MinimumNum,
    MaximumNum,
}

impl fmt::Display for ArithOp {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Add => "add",
            Self::Sub => "sub",
            Self::Mul => "mul",
            Self::Div => "div",
            Self::Rem => "rem",
            Self::And => "and",
            Self::Or => "or",
            Self::Xor => "xor",
            Self::Shl => "shl",
            Self::Shr => "shr",
            Self::MinNum => "minnum",
            Self::MaxNum => "maxnum",
            Self::Minimum => "minimum",
            Self::Maximum => "maximum",
            Self::MinimumNum => "minimum_num",
            Self::MaximumNum => "maximum_num",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum UnaryArithOp {
    Neg,
    Not,
    ByteSwap,
}

impl fmt::Display for UnaryArithOp {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Neg => "neg",
            Self::Not => "not",
            Self::ByteSwap => "bswap",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CompareOp {
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
}

impl fmt::Display for CompareOp {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Eq => "eq",
            Self::Ne => "ne",
            Self::Lt => "lt",
            Self::Le => "le",
            Self::Gt => "gt",
            Self::Ge => "ge",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FloatClassTest {
    Nan,
    Infinite,
    Finite,
    Normal,
    Subnormal,
    Zero,
    Signaling,
    SignBit,
}

impl fmt::Display for FloatClassTest {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Nan => "nan",
            Self::Infinite => "infinite",
            Self::Finite => "finite",
            Self::Normal => "normal",
            Self::Subnormal => "subnormal",
            Self::Zero => "zero",
            Self::Signaling => "signaling",
            Self::SignBit => "sign_bit",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LogicalOp {
    And,
    Or,
}

impl fmt::Display for LogicalOp {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::And => "logical_and",
            Self::Or => "logical_or",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArithSema {
    Integer {
        overflow: Overflow,
    },
    Division {
        by_zero: UbPolicy,
        min_by_neg_one: Option<UbPolicy>,
    },
    ShiftLeft {
        overflow: Overflow,
        amount_out_of_range: UbPolicy,
        negative_left: Option<UbPolicy>,
    },
    Floating {
        floating: FloatingSemantics,
        contract: Contraction,
    },
    FixedPoint {
        overflow: FixedOverflow,
        rounding: FixedRounding,
        by_zero: Option<UbPolicy>,
        amount_out_of_range: Option<UbPolicy>,
    },
    ComplexFloating {
        floating: FloatingSemantics,
        range: ComplexRange,
    },
    ComplexInteger {
        overflow: Overflow,
        by_zero: Option<UbPolicy>,
    },
    Exact,
    ShiftRight {
        fill: ShiftFill,
        amount_out_of_range: UbPolicy,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FixedOverflow {
    Undefined,
    Saturate,
}

impl fmt::Display for FixedOverflow {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Undefined => "ub",
            Self::Saturate => "saturate",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FixedRounding {
    TowardZero,
    Down,
}

impl fmt::Display for FixedRounding {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::TowardZero => "toward_zero",
            Self::Down => "down",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum UbPolicy {
    Undefined,
}

impl fmt::Display for UbPolicy {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Undefined => f.write_str("ub"),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ShiftFill {
    SignExtend,
    ZeroExtend,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConversionKind {
    Widen,
    Truncate,
    Reinterpret,
    BitCast,
    FromBool,
    IntToFloat,
    FloatWiden,
    FloatNarrow,
    FloatConvert,
    FloatToInt,
    PointerCast,
    AddressSpaceCast,
    RealToComplex,
    ComplexToReal,
    ComplexToImag,
    ComplexConvert,
    RealToImaginary,
    ImaginaryToReal,
    ImaginaryToComplex,
    ComplexToImaginary,
    ImaginaryConvert,
    VectorSplat,
    VectorBitCast,
    IntToFixed,
    FixedToInt,
    FloatToFixed,
    FixedToFloat,
    FixedConvert,
    EnumToInt,
    IntToEnum,
    PtrToInt,
    IntToPtr,
}

impl fmt::Display for ConversionKind {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Widen => "widen",
            Self::Truncate => "truncate",
            Self::Reinterpret => "reinterpret",
            Self::BitCast => "bit_cast",
            Self::FromBool => "from_bool",
            Self::IntToFloat => "int_to_float",
            Self::FloatWiden => "float_widen",
            Self::FloatNarrow => "float_narrow",
            Self::FloatConvert => "float_convert",
            Self::FloatToInt => "float_to_int",
            Self::PointerCast => "pointer_cast",
            Self::AddressSpaceCast => "address_space_cast",
            Self::RealToComplex => "real_to_complex",
            Self::ComplexToReal => "complex_to_real",
            Self::ComplexToImag => "complex_to_imag",
            Self::ComplexConvert => "complex_convert",
            Self::RealToImaginary => "real_to_imaginary",
            Self::ImaginaryToReal => "imaginary_to_real",
            Self::ImaginaryToComplex => "imaginary_to_complex",
            Self::ComplexToImaginary => "complex_to_imaginary",
            Self::VectorSplat => "vector_splat",
            Self::VectorBitCast => "vector_bit_cast",
            Self::IntToFixed => "int_to_fixed",
            Self::FixedToInt => "fixed_to_int",
            Self::FloatToFixed => "float_to_fixed",
            Self::FixedToFloat => "fixed_to_float",
            Self::FixedConvert => "fixed_convert",
            Self::ImaginaryConvert => "imaginary_convert",
            Self::EnumToInt => "enum_to_int",
            Self::IntToEnum => "int_to_enum",
            Self::PtrToInt => "ptr_to_int",
            Self::IntToPtr => "int_to_ptr",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConversionReason {
    Return,
    Assign,
    Arg,
    Vararg,
    Promotion,
    UsualArith,
    ExcessPrecision,
    Explicit,
}

impl fmt::Display for ConversionReason {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Return => "return",
            Self::Assign => "assign",
            Self::Arg => "arg",
            Self::Vararg => "vararg",
            Self::Promotion => "promotion",
            Self::UsualArith => "usual_arith",
            Self::ExcessPrecision => "excess_precision",
            Self::Explicit => "explicit",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Fits {
    Always,
    Unknown,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConversionSema {
    Exact,
    Fits(Fits),
    IntToFloat {
        exact: bool,
        floating: FloatingSemantics,
    },
    Floating(FloatingSemantics),
    Exceptions(Exceptions),
    FixedPoint {
        overflow: FixedOverflow,
        rounding: FixedRounding,
    },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Number {
    Bool(bool),
    Integer(BigUint),
    SignedInteger(BigInt),
    FloatBits(u128),
    DecimalFloat(String),
}
