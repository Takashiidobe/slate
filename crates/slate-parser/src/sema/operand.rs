use super::ctype::QualType;
use super::ctype::{CTypeKind, ComplexDomain, FixedKind, FixedRank, FixedType, FloatKind, IntRank};
use super::numeric::{Context, ResolveError, conversion};
use super::types::TypeResolver;
use super::validate::MicrosoftLiteralType;
use crate::ast::{Expr, ExprKind, FixedPointKind, FixedPointRank, IntegerRank};
use crate::const_expr::{BinaryOp, CharLiteral, FloatLiteral, FloatSuffix};
use crate::ir::{
    ConversionKind, ConversionReason, ConversionSema, LiteralSpelling, Number, NumericType, Type,
    ValueKind,
};
use crate::ir::{Place, Value};
use crate::standard_features::StandardFeatures;
use crate::target_info::TargetInfo;

pub(super) struct BinaryTypes {
    pub operands: Option<(QualType, QualType)>,
    pub result: QualType,
}

#[derive(Clone, Debug)]
pub(super) struct Operand {
    pub value: Value,
    pub c: QualType,
}

#[derive(Clone, Debug)]
pub(super) struct Lvalue {
    pub place: Place,
    pub c: QualType,
}

impl std::ops::Deref for Operand {
    type Target = Value;

    fn deref(&self) -> &Value {
        &self.value
    }
}

impl std::ops::Deref for Lvalue {
    type Target = Place;

    fn deref(&self) -> &Place {
        &self.place
    }
}

impl TypeResolver {
    fn encoded_character_type(
        &mut self,
        encoding: crate::const_expr::Encoding,
        target: &crate::target_info::TargetInfo,
    ) -> QualType {
        use crate::const_expr::Encoding;
        let kind = match encoding {
            Encoding::Plain => CTypeKind::Char,
            Encoding::Utf8 if !self.features().u8_literals_are_unsigned => CTypeKind::Char,
            Encoding::Utf8 => CTypeKind::UChar,
            Encoding::Utf16 => CTypeKind::Int {
                rank: IntRank::Short,
                signed: false,
            },
            Encoding::Utf32 => CTypeKind::Int {
                rank: IntRank::Int,
                signed: false,
            },
            Encoding::Wide => CTypeKind::Int {
                rank: if target.wchar_width == target.short_width {
                    IntRank::Short
                } else {
                    IntRank::Int
                },
                signed: target.wchar_signed,
            },
        };
        self.ctypes.qual(kind)
    }

    pub(super) fn string_type(&mut self, literal: &crate::const_expr::StringLiteral) -> QualType {
        let target = self.target_info().clone();
        let element = self.encoded_character_type(literal.encoding, &target);
        self.ctypes.qual(CTypeKind::Array {
            element,
            extent: super::ctype::Extent::Fixed(literal.execution_units(&target).len() as u64 + 1),
        })
    }

    pub(super) fn character_constant(
        &mut self,
        literal: &crate::const_expr::CharLiteral,
    ) -> Result<(QualType, crate::ir::Number), ResolveError> {
        let target = self.target_info().clone();
        let value = literal.value(&target)?;
        let number = match u64::try_from(value) {
            Ok(value) => crate::ir::Number::Integer(value.into()),
            Err(_) => crate::ir::Number::SignedInteger(value.into()),
        };
        let c = if literal.encoding == crate::const_expr::Encoding::Plain {
            self.ctypes.int()
        } else {
            self.encoded_character_type(literal.encoding, &target)
        };
        Ok((c, number))
    }

    pub(super) fn operand(
        &self,
        e: &crate::ast::Span<impl Sized>,
        c: QualType,
        kind: ValueKind,
    ) -> Operand {
        Operand {
            value: Value {
                ty: self.ir_type(c),
                node: e.derive(kind),
            },
            c,
        }
    }

    pub(super) fn adjusted_literal(&self, e: &Expr) -> Option<Expr> {
        let ExprKind::FloatLiteral(literal) = &e.value else {
            return None;
        };
        let suffix = if self.pragmas.is_decimal64_literal(e.id) {
            FloatSuffix::DecimalF64
        } else if self.dialect().options().single_precision_constant
            && literal.suffix == FloatSuffix::None
            && literal.fixed_suffix.is_none()
        {
            FloatSuffix::F
        } else {
            return None;
        };
        let literal = FloatLiteral {
            suffix,
            ..literal.clone()
        };
        Some(Box::new(e.derive(ExprKind::FloatLiteral(literal))))
    }

    pub(super) fn literal(&mut self, context: &Context, e: &Expr) -> Result<Operand, ResolveError> {
        let (operand, spelling) = self.literal_constant(context, e)?;
        if let Some(spelling) = spelling {
            self.literal_spellings
                .insert(operand.value.node.id, spelling);
        }
        Ok(operand)
    }

    pub(super) fn literal_constant(
        &mut self,
        context: &Context,
        e: &Expr,
    ) -> Result<(Operand, Option<LiteralSpelling>), ResolveError> {
        if let Some(decimal) = self.adjusted_literal(e) {
            return self.literal_constant(context, &decimal);
        }
        let c = self.literal_type(&context.target, context.features, e)?;
        let value = context.resolve_literal(e)?;
        let spelling = match &e.value {
            ExprKind::IntegerLiteral(literal) => LiteralSpelling::integer(literal),
            ExprKind::FloatLiteral(literal) => Some(LiteralSpelling::float(literal)),
            _ => None,
        }
        .filter(|_| matches!(value.node.value, ValueKind::Constant(_)));
        Ok((Operand { value, c }, spelling))
    }

    pub(super) fn character_operand(
        &mut self,
        e: &Expr,
        literal: &CharLiteral,
        c: QualType,
        number: Number,
    ) -> Operand {
        let operand = self.operand(e, c, ValueKind::Constant(number));
        self.literal_spellings
            .insert(operand.value.node.id, LiteralSpelling::character(literal));
        operand
    }

    pub(super) fn real_floating_component(
        &mut self,
        c: QualType,
    ) -> Result<QualType, ResolveError> {
        let c = self.ctypes.arithmetic_component(c);
        if !self.ctypes.is_floating(c) {
            return Err(ResolveError::Rejected(
                "floating classification builtin operand",
            ));
        }
        Ok(c)
    }

    pub(super) fn complex_of(&mut self, real: QualType) -> QualType {
        let component = self.ctypes.unqualified(real).ty;
        self.ctypes.qual(CTypeKind::Complex(component))
    }

    pub(super) fn literal_type(
        &mut self,
        target: &TargetInfo,
        features: StandardFeatures,
        e: &Expr,
    ) -> Result<QualType, ResolveError> {
        if let Some(decimal) = self.adjusted_literal(e) {
            return self.literal_type(target, features, &decimal);
        }
        let kind = match &e.value {
            ExprKind::IntegerLiteral(literal) => {
                let component = if let crate::const_expr::IntegerSizeSuffix::Microsoft(suffix) =
                    literal.suffix.size
                {
                    let microsoft =
                        super::validate::microsoft_literal(literal, suffix, target, features)
                            .ok_or_else(|| {
                                ResolveError::IntegerLiteral(literal.spelling.clone())
                            })?;
                    match microsoft.ty {
                        MicrosoftLiteralType::Char => CTypeKind::Char,
                        MicrosoftLiteralType::UnsignedChar => CTypeKind::UChar,
                        MicrosoftLiteralType::Ranked(rank) => CTypeKind::Int {
                            rank: int_rank(rank),
                            signed: microsoft.signed,
                        },
                    }
                } else if literal.suffix.size == crate::const_expr::IntegerSizeSuffix::BitInt {
                    let width = super::validate::bit_int_literal_width(literal)
                        .ok_or_else(|| ResolveError::IntegerLiteral(literal.spelling.clone()))?;
                    CTypeKind::BitInt {
                        width,
                        signed: !literal.suffix.unsigned,
                    }
                } else {
                    let selection =
                        super::validate::select_integer_candidate(literal, target, features)
                            .ok_or_else(|| {
                                ResolveError::IntegerLiteral(literal.spelling.clone())
                            })?;
                    CTypeKind::Int {
                        rank: int_rank(selection.rank),
                        signed: selection.signed,
                    }
                };
                if literal.imaginary {
                    CTypeKind::Complex(self.ctypes.intern(component))
                } else {
                    component
                }
            }
            ExprKind::FloatLiteral(literal) => {
                if let Some(suffix) = literal.fixed_suffix {
                    CTypeKind::FixedPoint(FixedType {
                        kind: match suffix.kind {
                            FixedPointKind::Fract => FixedKind::Fract,
                            FixedPointKind::Accum => FixedKind::Accum,
                        },
                        rank: match suffix.rank {
                            FixedPointRank::Short => FixedRank::Short,
                            FixedPointRank::Default => FixedRank::Default,
                            FixedPointRank::Long => FixedRank::Long,
                            FixedPointRank::LongLong => FixedRank::LongLong,
                        },
                        signed: !suffix.unsigned,
                        saturating: false,
                    })
                } else {
                    let kind = match literal.suffix {
                        FloatSuffix::BF16 => FloatKind::BFloat16,
                        FloatSuffix::F16 => FloatKind::Float16,
                        FloatSuffix::F => FloatKind::Float,
                        FloatSuffix::None => FloatKind::Double,
                        FloatSuffix::L | FloatSuffix::W => FloatKind::LongDouble,
                        FloatSuffix::F32 => FloatKind::Float32,
                        FloatSuffix::F64 => FloatKind::Float64,
                        FloatSuffix::F32x => FloatKind::Float32x,
                        FloatSuffix::F64x if target.float64x_format().is_some() => {
                            FloatKind::Float64x
                        }
                        FloatSuffix::F64x => {
                            return Err(ResolveError::Rejected(
                                "floating type is not supported on this target",
                            ));
                        }
                        FloatSuffix::F128 | FloatSuffix::Q => FloatKind::Float128,
                        FloatSuffix::DecimalF32 => FloatKind::Decimal32,
                        FloatSuffix::DecimalF64 => FloatKind::Decimal64,
                        FloatSuffix::DecimalF64x => FloatKind::Decimal64x,
                        FloatSuffix::DecimalF128 => FloatKind::Decimal128,
                    };
                    let component = CTypeKind::Float(kind);
                    if literal.imaginary {
                        CTypeKind::Complex(self.ctypes.intern(component))
                    } else {
                        component
                    }
                }
            }
            ExprKind::BoolLiteral(_) => CTypeKind::Bool,
            _ => return Err(ResolveError::Rejected("nonliteral numeric expression")),
        };
        Ok(self.ctypes.qual(kind))
    }

    pub(super) fn arithmetic_conversion(
        &mut self,
        context: &Context,
        operand: Operand,
        c: QualType,
        reason: ConversionReason,
    ) -> Result<Operand, ResolveError> {
        let operand = self.enum_operand(operand);
        let c = self.ctypes.unqualified(c);
        if let Some(underlying) = self.ctypes.enum_underlying(c) {
            let value = context.emit_arithmetic_conversion(
                operand.value,
                self.ir_type(underlying),
                reason,
            )?;
            let node = value.node.clone();
            let converted = Operand {
                c,
                value: Value {
                    ty: self.ir_type(c),
                    node: node.derive(ValueKind::Convert {
                        kind: crate::ir::ConversionKind::IntToEnum,
                        operand: Box::new(value),
                        reason,
                        semantics: crate::ir::ConversionSema::Exact,
                    }),
                },
            };
            self.record_operand_c_type(&converted);
            return Ok(converted);
        }
        let to = self.ir_type(c);
        let value = match self.kept_integer_conversion(&operand, c) {
            Some((kind, semantics)) => conversion(operand.value, to, kind, reason, semantics),
            None => context.emit_arithmetic_conversion(operand.value, to, reason)?,
        };
        let converted = Operand { value, c };
        self.record_operand_c_type(&converted);
        Ok(converted)
    }

    pub(super) fn kept_integer_conversion(
        &mut self,
        operand: &Operand,
        c: QualType,
    ) -> Option<(ConversionKind, ConversionSema)> {
        let to = self.ir_type(c);
        let Type::Numeric(NumericType::Integer {
            bit_precise: false, ..
        }) = &to
        else {
            return None;
        };
        let from = self.ctypes.unqualified(operand.c);
        (operand.value.ty == to && self.ctypes.without_macro(from) != self.ctypes.without_macro(c))
            .then_some((ConversionKind::Reinterpret, ConversionSema::Exact))
    }

    pub(super) fn arithmetic_type(
        &mut self,
        left: QualType,
        right: QualType,
    ) -> Result<QualType, ResolveError> {
        if self.ctypes.is_fixed_point(left) || self.ctypes.is_fixed_point(right) {
            return self.ctypes.usual_fixed_type(left, right);
        }
        let target = self.target_info().clone();
        let component = self.ctypes.usual_real_type(left, right, &target)?;
        let domain = match (
            self.ctypes.canonical_kind(left).complex_domain(),
            self.ctypes.canonical_kind(right).complex_domain(),
        ) {
            (Some(ComplexDomain::Imaginary), Some(ComplexDomain::Imaginary)) => 1,
            (Some(_), _) | (_, Some(_)) => 2,
            (None, None) => 0,
        };
        self.arithmetic_domain(component, domain)
    }

    fn arithmetic_domain(
        &mut self,
        component: QualType,
        domain: u8,
    ) -> Result<QualType, ResolveError> {
        Ok(match domain {
            2 => self.ctypes.qual(CTypeKind::Complex(component.ty)),
            1 => {
                let CTypeKind::Float(kind) = self.ctypes.canonical_kind(component) else {
                    return Err(ResolveError::Internal("imaginary component"));
                };
                self.ctypes.qual(CTypeKind::Imaginary(*kind))
            }
            _ => component,
        })
    }

    pub(super) fn binary_types(
        &mut self,
        op: BinaryOp,
        left: QualType,
        right: QualType,
    ) -> Result<BinaryTypes, ResolveError> {
        let comparison = matches!(
            op,
            BinaryOp::Equal
                | BinaryOp::NotEqual
                | BinaryOp::Less
                | BinaryOp::LessEqual
                | BinaryOp::Greater
                | BinaryOp::GreaterEqual
                | BinaryOp::And
                | BinaryOp::Or
        );
        let shift = matches!(op, BinaryOp::ShiftLeft | BinaryOp::ShiftRight);
        let vector = matches!(self.ctypes.canonical_kind(left), CTypeKind::Vector { .. })
            || matches!(self.ctypes.canonical_kind(right), CTypeKind::Vector { .. });
        let (operands, result) = if vector {
            if let (
                CTypeKind::Vector {
                    scalable: left_scalable,
                    ..
                },
                CTypeKind::Vector {
                    scalable: right_scalable,
                    ..
                },
            ) = (
                self.ctypes.canonical_kind(left),
                self.ctypes.canonical_kind(right),
            ) && left_scalable.is_some() != right_scalable.is_some()
            {
                return Err(ResolveError::Rejected(
                    "cannot combine GNU and SVE vectors in a binary operation",
                ));
            }
            let c = if matches!(self.ctypes.canonical_kind(left), CTypeKind::Vector { .. }) {
                left
            } else {
                right
            };
            let c = if comparison {
                let CTypeKind::Vector {
                    element,
                    lanes,
                    bytes,
                    scalable: _,
                    ..
                } = self.ctypes.canonical_kind(c).clone()
                else {
                    return Err(ResolveError::Internal("comparison mask of nonvector"));
                };
                let element = match self.ctypes.canonical_kind(element) {
                    CTypeKind::Float(_) => {
                        let target = self.target_info().clone();
                        let width = target.storage_of(self.ir_type(element))?.size_bytes * 8;
                        let rank = if width == u64::from(target.short_width) {
                            IntRank::Short
                        } else if width == u64::from(target.int_width) {
                            IntRank::Int
                        } else if width == u64::from(target.long_width) {
                            IntRank::Long
                        } else if width == u64::from(target.long_long_width) {
                            IntRank::LongLong
                        } else {
                            IntRank::Int128
                        };
                        self.ctypes.qual(CTypeKind::Int { rank, signed: true })
                    }
                    _ => self.ctypes.integer_signedness(element, true)?,
                };
                self.ctypes.qual(CTypeKind::Vector {
                    element,
                    lanes,
                    bytes,
                    scalable: None,
                })
            } else {
                c
            };
            (None, c)
        } else if shift || matches!(op, BinaryOp::And | BinaryOp::Or) {
            (None, left)
        } else if self.ctypes.is_fixed_point(left) || self.ctypes.is_fixed_point(right) {
            let c = self.ctypes.usual_fixed_type(left, right)?;
            (Some((c, c)), c)
        } else {
            let target = self.target_info().clone();
            let component = self.ctypes.usual_real_type(left, right, &target)?;
            let domain = |c| match self.ctypes.canonical_kind(c).complex_domain() {
                Some(ComplexDomain::Complex) => 2,
                Some(ComplexDomain::Imaginary) => 1,
                None => 0,
            };
            let ld = domain(left);
            let rd = domain(right);
            let result_domain = if ld == 2 || rd == 2 {
                2
            } else if matches!(op, BinaryOp::Mul | BinaryOp::Div) {
                u8::from(ld != rd)
            } else if ld == rd {
                ld
            } else {
                2
            };
            let lc = self.arithmetic_domain(component, ld)?;
            let rc = self.arithmetic_domain(component, rd)?;
            let result = self.arithmetic_domain(component, result_domain)?;
            (Some((lc, rc)), result)
        };
        let result = if comparison && !vector {
            self.ctypes.int()
        } else {
            result
        };
        Ok(BinaryTypes { operands, result })
    }

    pub(super) fn enum_operand(&self, operand: Operand) -> Operand {
        let Some(c) = self.ctypes.enum_underlying(operand.c) else {
            return operand;
        };
        let node = operand.value.node.clone();
        Operand {
            c,
            value: Value {
                ty: self.ir_type(c),
                node: node.derive(ValueKind::Convert {
                    kind: crate::ir::ConversionKind::EnumToInt,
                    operand: Box::new(operand.value),
                    reason: ConversionReason::Promotion,
                    semantics: crate::ir::ConversionSema::Exact,
                }),
            },
        }
    }
}

fn int_rank(rank: IntegerRank) -> IntRank {
    match rank {
        IntegerRank::Short => IntRank::Short,
        IntegerRank::Int => IntRank::Int,
        IntegerRank::Long => IntRank::Long,
        IntegerRank::LongLong => IntRank::LongLong,
        IntegerRank::Int128 => IntRank::Int128,
    }
}
