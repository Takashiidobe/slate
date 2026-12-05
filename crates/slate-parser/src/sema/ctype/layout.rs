use super::{
    CTypeKind, CTypes, Extent, FixedKind, FixedRank, FixedType, FloatKind, IntRank, QualType,
};
use crate::ir::{
    Access, FixedPointType, FloatType, NumericType, PointerSpace, Type, VariableExtent,
};
use crate::target_info::{LongDoubleFormat, TargetInfo};

impl CTypes {
    pub fn ir_type(&self, q: QualType, target: &TargetInfo) -> Type {
        let q = self.desugar(q);
        match self.kind(q.ty) {
            CTypeKind::Void => Type::Void,
            CTypeKind::Bool => Type::Bool,
            CTypeKind::Char
            | CTypeKind::SChar
            | CTypeKind::UChar
            | CTypeKind::Int { .. }
            | CTypeKind::BitInt { .. }
            | CTypeKind::Float(_) => Type::Numeric(self.numeric(q, target)),
            CTypeKind::Complex(component) => {
                Type::Complex(self.numeric(QualType::new(*component), target))
            }
            CTypeKind::Imaginary(kind) => Type::Imaginary(float_type(*kind, target)),
            CTypeKind::FixedPoint(fixed) => Type::FixedPoint(fixed_point_type(*fixed)),
            CTypeKind::Vector {
                element,
                lanes,
                scalable,
                ..
            } => Type::Vector {
                element: self.numeric(*element, target),
                lanes: *lanes,
                scalable: scalable.map(String::from),
            },
            CTypeKind::VaList => Type::VaList,
            CTypeKind::Sizeless(name) => Type::Sizeless((*name).into()),
            CTypeKind::NullPtr => Type::Pointer {
                pointee: Box::new(Type::Void),
                is_const: false,
                access: Access::default(),
                space: PointerSpace::Default,
            },
            CTypeKind::Record { id, .. } | CTypeKind::Enum(id) => Type::Defined(*id),
            CTypeKind::Pointer(pointee, space) => {
                let quals = self.quals(*pointee);
                Type::Pointer {
                    pointee: Box::new(self.ir_type(*pointee, target)),
                    is_const: quals.is_const,
                    access: self.access(*pointee),
                    space: *space,
                }
            }
            CTypeKind::BlockPointer(function) => Type::BlockPointer {
                function: Box::new(self.ir_type(*function, target)),
            },
            CTypeKind::Array { element, extent } => {
                let element = Box::new(self.ir_type(*element, target));
                match extent {
                    Extent::Incomplete => Type::Array {
                        element,
                        length: None,
                    },
                    Extent::Fixed(length) => Type::Array {
                        element,
                        length: Some(*length),
                    },
                    Extent::Variable(binding) => Type::VariableArray {
                        element,
                        extent: binding
                            .map_or(VariableExtent::Unspecified, VariableExtent::Captured),
                    },
                }
            }
            CTypeKind::Function {
                ret,
                params,
                variadic,
                prototyped,
                convention,
            } => Type::Function {
                return_type: (!self.is_void(*ret)).then(|| Box::new(self.ir_type(*ret, target))),
                parameters: params
                    .iter()
                    .map(|param| self.parameter_ir_type(*param, target))
                    .collect(),
                variadic: *variadic,
                prototyped: *prototyped,
                convention: *convention,
            },
            CTypeKind::Typedef { .. }
            | CTypeKind::TypeOf { .. }
            | CTypeKind::Macro { .. }
            | CTypeKind::AtomicSpecifier(_) => Type::Void,
        }
    }

    pub fn parameter_ir_type(&self, q: QualType, target: &TargetInfo) -> Type {
        let pointee = if let Some((element, _)) = self.element(q) {
            element
        } else if self.is_function(q) {
            q.local_unqualified()
        } else {
            return self.ir_type(q, target);
        };
        Type::Pointer {
            pointee: Box::new(self.ir_type(pointee, target)),
            is_const: self.quals(pointee).is_const,
            access: self.access(pointee),
            space: PointerSpace::Default,
        }
    }

    pub fn access(&self, q: QualType) -> Access {
        let quals = self.quals(q);
        Access {
            volatile: quals.is_volatile,
            atomic: quals.is_atomic,
            align: None,
        }
    }

    fn numeric(&self, q: QualType, target: &TargetInfo) -> NumericType {
        match self.canonical_kind(q) {
            CTypeKind::Char => NumericType::integer(8, target.char_signed),
            CTypeKind::SChar => NumericType::integer(8, true),
            CTypeKind::UChar => NumericType::integer(8, false),
            CTypeKind::Int { rank, signed } => {
                NumericType::integer(rank_width(*rank, target), *signed)
            }
            CTypeKind::BitInt { width, signed } => NumericType::Integer {
                width: *width,
                signed: *signed,
                bit_precise: true,
            },
            CTypeKind::Float(kind) => NumericType::Float(float_type(*kind, target)),
            CTypeKind::Void
            | CTypeKind::Bool
            | CTypeKind::FixedPoint(_)
            | CTypeKind::Complex(_)
            | CTypeKind::Imaginary(_)
            | CTypeKind::Vector { .. }
            | CTypeKind::VaList
            | CTypeKind::NullPtr
            | CTypeKind::Sizeless(_)
            | CTypeKind::Record { .. }
            | CTypeKind::Enum(_)
            | CTypeKind::Pointer(..)
            | CTypeKind::BlockPointer(_)
            | CTypeKind::Array { .. }
            | CTypeKind::Function { .. }
            | CTypeKind::Typedef { .. }
            | CTypeKind::TypeOf { .. }
            | CTypeKind::Macro { .. }
            | CTypeKind::AtomicSpecifier(_) => NumericType::integer(target.int_width, true),
        }
    }
}

// N1169 widths, as clang and gcc resolve them: a _Fract is 8 bits at rank short
// and doubles per rank, an _Accum is twice as wide as the _Fract of its rank,
// and an unsigned type spends the sign bit on another fractional bit
pub fn fixed_point_type(fixed: FixedType) -> FixedPointType {
    let fract_width = 8u32
        << match fixed.rank {
            FixedRank::Short => 0,
            FixedRank::Default => 1,
            FixedRank::Long => 2,
            FixedRank::LongLong => 3,
        };
    let width = match fixed.kind {
        FixedKind::Fract => fract_width,
        FixedKind::Accum => fract_width * 2,
    };
    FixedPointType {
        width,
        scale: fract_width - u32::from(fixed.signed),
        signed: fixed.signed,
        saturating: fixed.saturating,
    }
}

pub fn rank_width(rank: IntRank, target: &TargetInfo) -> u32 {
    match rank {
        IntRank::Short => target.short_width,
        IntRank::Int => target.int_width,
        IntRank::Long => target.long_width,
        IntRank::LongLong => target.long_long_width,
        IntRank::Int128 => 128,
    }
}

pub fn float_type(kind: FloatKind, target: &TargetInfo) -> FloatType {
    match kind {
        FloatKind::BFloat16 => FloatType::BF16,
        FloatKind::Float16 | FloatKind::Fp16 => FloatType::F16,
        FloatKind::Float => FloatType::F32,
        FloatKind::Double => FloatType::F64,
        FloatKind::LongDouble => match target.long_double {
            LongDoubleFormat::Binary64 => FloatType::F64,
            LongDoubleFormat::X87 => FloatType::F80,
            LongDoubleFormat::Binary128 => FloatType::F128,
        },
        FloatKind::Float32 => FloatType::F32,
        FloatKind::Float64 | FloatKind::Float32x => FloatType::F64,
        FloatKind::Float64x => target.float64x_format().unwrap_or(FloatType::F128),
        FloatKind::Float128 => FloatType::F128,
        FloatKind::Decimal32 => FloatType::D32,
        FloatKind::Decimal64 => FloatType::D64,
        FloatKind::Decimal64x | FloatKind::Decimal128 => FloatType::D128,
    }
}
