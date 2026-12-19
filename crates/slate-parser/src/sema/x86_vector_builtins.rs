use super::builtins::Expansion;
use super::ctype::QualType;
use super::effects::repeatable;
use super::expression::Lowerer;
use super::numeric::{ResolveError, conversion};
use super::operand::Operand;
use super::vector_builtins::LoweredCall;
use crate::ast::Span;
use crate::ir::*;
use num_bigint::{BigInt, BigUint};

type Captures = Vec<(BindingId, Value)>;

impl Lowerer {
    pub(super) fn expand_x86_vector(
        &mut self,
        e: &Span<()>,
        expansion: Expansion,
        signature: QualType,
        (returned, ty, arguments): LoweredCall,
    ) -> Result<Result<Operand, LoweredCall>, ResolveError> {
        let result = self.types.ir_type(returned);
        let immediate = |index: usize| {
            arguments
                .get(index)
                .and_then(|value| super::fold::integer_constant(value, self.types.fold_target()))
                .and_then(|value| u32::try_from(value & BigInt::from(0xff)).ok())
        };
        let value = match expansion {
            Expansion::Zero => {
                let zero = self.zero(e, &result)?;
                match arguments.into_iter().next() {
                    Some(argument) if super::effects::has_effects(&argument) => self.value(
                        e,
                        result,
                        ValueKind::Sequence {
                            left: Box::new(argument),
                            right: Box::new(zero),
                        },
                    ),
                    _ => zero,
                }
            }
            Expansion::XopRotate => {
                let Some(amount) = immediate(1) else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let vector = arguments
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("vector rotate operand"))?;
                let mut captures = Vec::new();
                let place = self
                    .bind_all(signature, vec![vector], &mut captures)?
                    .into_iter()
                    .next()
                    .ok_or(ResolveError::Internal("vector rotate operand"))?;
                let amount = self.splat_constant(e, &place.ty, BigUint::from(amount));
                let (high, low) = (self.read_place(e, &place), self.read_place(e, &place));
                let rotated = self.value(
                    e,
                    place.ty.clone(),
                    intrinsic("llvm.fshl", vec![high, low, amount]),
                );
                let rotated = if rotated.ty == result {
                    rotated
                } else {
                    self.context
                        .vector_convert(rotated, result, ConversionReason::Explicit)?
                };
                self.captured(e, captures, rotated)
            }
            Expansion::XopCompare { unsigned } => {
                let Some(predicate) = immediate(2) else {
                    return Ok(Err((returned, ty, arguments)));
                };
                let predicate = [1, 2, 6, 5, 0, 4, 3, 7][(predicate & 7) as usize];
                let mut captures = Vec::new();
                let (left, right) = self.bind_pair(signature, arguments, &mut captures)?;
                let mask = self.integer_predicate_mask(e, predicate, &left, &right, unsigned)?;
                if matches!(predicate, 3 | 7) {
                    captures.retain(|(_, operand)| !repeatable(operand));
                }
                let mask = if mask.ty == result {
                    mask
                } else {
                    self.context
                        .vector_convert(mask, result, ConversionReason::Explicit)?
                };
                self.captured(e, captures, mask)
            }
            _ => return Err(ResolveError::Internal("x86 vector expansion")),
        };
        Ok(Ok(Operand { c: returned, value }))
    }

    fn bind_pair(
        &mut self,
        signature: QualType,
        arguments: Vec<Value>,
        captures: &mut Captures,
    ) -> Result<(Place, Place), ResolveError> {
        let mut places = self
            .bind_all(signature, arguments.into_iter().take(2).collect(), captures)?
            .into_iter();
        match (places.next(), places.next()) {
            (Some(left), Some(right)) => Ok((left, right)),
            _ => Err(ResolveError::Internal("vector operand pair")),
        }
    }

    pub(super) fn bind_all(
        &mut self,
        signature: QualType,
        arguments: Vec<Value>,
        captures: &mut Captures,
    ) -> Result<Vec<Place>, ResolveError> {
        let parameters = self
            .types
            .ctypes
            .function_parts(signature)
            .map(|(_, params, _, _)| params.to_vec())
            .unwrap_or_default();
        if parameters.len() < arguments.len() {
            return Err(ResolveError::Internal("vector builtin operands"));
        }
        Ok(parameters
            .into_iter()
            .zip(arguments)
            .map(|(c, value)| self.bind_once(Operand { c, value }, captures))
            .collect())
    }

    fn integer_predicate_mask(
        &mut self,
        e: &Span<()>,
        predicate: u32,
        left: &Place,
        right: &Place,
        unsigned: bool,
    ) -> Result<Value, ResolveError> {
        let Type::Vector {
            element: NumericType::Integer { width, .. },
            lanes,
            scalable: _,
            ..
        } = left.ty
        else {
            return Err(ResolveError::Internal("integer vector compare operand"));
        };
        let operand = Type::vector(NumericType::integer(width, !unsigned), lanes);
        let mask = Type::vector(NumericType::integer(width, true), lanes);
        let op = match predicate & 7 {
            0 => CompareOp::Eq,
            1 => CompareOp::Lt,
            2 => CompareOp::Le,
            3 => return self.zero(e, &mask),
            4 => CompareOp::Ne,
            5 => CompareOp::Ge,
            6 => CompareOp::Gt,
            _ => {
                let zero = self.zero(e, &mask)?;
                return Ok(self.not(e, zero));
            }
        };
        let read = |this: &mut Self, place: &Place| {
            let value = this.read_place(e, place);
            if value.ty == operand {
                Ok(value)
            } else {
                this.context
                    .vector_convert(value, operand.clone(), ConversionReason::Explicit)
            }
        };
        let (x, y) = (read(self, left)?, read(self, right)?);
        Ok(self.value(
            e,
            mask,
            ValueKind::Compare {
                op,
                left: Box::new(x),
                right: Box::new(y),
                exceptions: None,
                reason: None,
            },
        ))
    }

    fn splat_constant(&mut self, e: &Span<()>, ty: &Type, value: BigUint) -> Value {
        let Type::Vector {
            element,
            scalable: _,
            ..
        } = ty
        else {
            return self.mask_constant(e, ty, value);
        };
        let scalar = self.mask_constant(e, &Type::Numeric(*element), value);
        conversion(
            scalar,
            ty.clone(),
            ConversionKind::VectorSplat,
            ConversionReason::Explicit,
            ConversionSema::Exact,
        )
    }

    pub(super) fn read_place(&mut self, e: &Span<()>, place: &Place) -> Value {
        self.value(
            e,
            place.ty.clone(),
            ValueKind::Read {
                place: place.clone(),
                ordering: None,
            },
        )
    }

    fn not(&mut self, e: &Span<()>, operand: Value) -> Value {
        let ty = operand.ty.clone();
        self.value(
            e,
            ty,
            ValueKind::Unary {
                op: UnaryArithOp::Not,
                operand: Box::new(operand),
                semantics: ArithSema::Exact,
            },
        )
    }

    pub(super) fn shuffle(
        &mut self,
        e: &Span<()>,
        ty: Type,
        left: Value,
        right: Option<Value>,
        lanes: Vec<Option<u32>>,
    ) -> Value {
        self.value(
            e,
            ty,
            ValueKind::Shuffle {
                left: Box::new(left),
                right: right.map(Box::new),
                mask: ShuffleMask::Lanes(lanes),
            },
        )
    }

    fn mask_constant(&mut self, e: &Span<()>, ty: &Type, value: BigUint) -> Value {
        self.value(e, ty.clone(), ValueKind::Constant(Number::Integer(value)))
    }

    pub(super) fn zero<T>(
        &mut self,
        e: &crate::ast::Span<T>,
        ty: &Type,
    ) -> Result<Value, ResolveError> {
        let scalar = |element: NumericType| match element {
            NumericType::Float(_) => Number::FloatBits(0),
            NumericType::Integer { .. } => Number::Integer(0u32.into()),
        };
        Ok(match ty {
            Type::Vector {
                element,
                scalable: _,
                ..
            } => {
                let zero = self.value(
                    e,
                    Type::Numeric(*element),
                    ValueKind::Constant(scalar(*element)),
                );
                conversion(
                    zero,
                    ty.clone(),
                    ConversionKind::VectorSplat,
                    ConversionReason::Explicit,
                    ConversionSema::Exact,
                )
            }
            Type::Numeric(element) => {
                self.value(e, ty.clone(), ValueKind::Constant(scalar(*element)))
            }
            _ => return Err(ResolveError::Internal("zero value type")),
        })
    }
}

fn intrinsic(name: &str, arguments: Vec<Value>) -> ValueKind {
    ValueKind::Intrinsic {
        name: name.into(),
        arguments,
    }
}
