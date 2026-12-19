use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::operand::Operand;
use super::vector_builtins::LoweredCall;
use crate::ast::Span;
use crate::ir::*;
use num_bigint::BigInt;

impl Lowerer {
    pub(super) fn expand_neon_splat(
        &mut self,
        e: &Span<()>,
        quad: bool,
        (returned, ty, arguments): LoweredCall,
    ) -> Result<Result<Operand, LoweredCall>, ResolveError> {
        let result = self.types.ir_type(returned);
        let constant = |value: &Value| {
            super::fold::integer_constant(value, self.types.fold_target())
                .and_then(|value| u32::try_from(value & BigInt::from(u32::MAX)).ok())
        };
        let (Some(index), Some(source)) = (
            arguments.get(1).and_then(constant),
            arguments.last().and_then(constant).and_then(neon_vector),
        ) else {
            return Ok(Err((returned, ty, arguments)));
        };
        let Type::Vector {
            element,
            lanes,
            scalable: _,
            ..
        } = source
        else {
            return Err(ResolveError::Internal("neon splat vector"));
        };
        let vector = arguments
            .into_iter()
            .next()
            .ok_or(ResolveError::Internal("neon splat operand"))?;
        let vector = self
            .context
            .vector_convert(vector, source, ConversionReason::Explicit)?;
        let bits = if quad { 128 } else { 64 };
        let splat_lanes = bits / element_bits(element);
        let splat = self.shuffle(
            e,
            Type::vector(element, splat_lanes),
            vector,
            None,
            vec![Some(index % lanes); splat_lanes as usize],
        );
        let value = self
            .context
            .vector_convert(splat, result, ConversionReason::Explicit)?;
        Ok(Ok(Operand { c: returned, value }))
    }

    pub(super) fn expand_neon_bfloat_multiply(
        &mut self,
        e: &Span<()>,
        name: &'static str,
        (returned, ty, mut arguments): LoweredCall,
    ) -> Result<Result<Operand, LoweredCall>, ResolveError> {
        let result = self.types.ir_type(returned);
        let single = arguments
            .last()
            .and_then(|code| super::fold::integer_constant(code, self.types.fold_target()))
            .and_then(|code| u32::try_from(code & BigInt::from(u32::MAX)).ok())
            .and_then(neon_vector);
        let Some(
            single @ Type::Vector {
                element: NumericType::Float(FloatType::F32),
                lanes,
                ..
            },
        ) = single
        else {
            return Ok(Err((returned, ty, arguments)));
        };
        let pairs = Type::vector(NumericType::Float(FloatType::BF16), lanes * 2);
        arguments.pop();
        let operands = arguments
            .into_iter()
            .enumerate()
            .map(|(index, value)| {
                let to = if index == 0 { &single } else { &pairs };
                self.context
                    .vector_convert(value, to.clone(), ConversionReason::Explicit)
            })
            .collect::<Result<Vec<_>, _>>()?;
        let computed = self.value(
            e,
            single,
            ValueKind::Intrinsic {
                name: name.into(),
                arguments: operands,
            },
        );
        let value = self
            .context
            .vector_convert(computed, result, ConversionReason::Explicit)?;
        Ok(Ok(Operand { c: returned, value }))
    }
}

fn neon_vector(code: u32) -> Option<Type> {
    let unsigned = code & 0x10 != 0;
    let bits = if code & 0x20 != 0 { 128 } else { 64 };
    let element = match code & 0xf {
        0 => NumericType::integer(8, !unsigned),
        1 => NumericType::integer(16, !unsigned),
        2 => NumericType::integer(32, !unsigned),
        3 => NumericType::integer(64, !unsigned),
        4 => NumericType::integer(8, false),
        5 => NumericType::integer(16, false),
        6 => NumericType::integer(64, false),
        8 => NumericType::Float(FloatType::F16),
        9 => NumericType::Float(FloatType::F32),
        10 => NumericType::Float(FloatType::F64),
        11 => NumericType::Float(FloatType::BF16),
        _ => return None,
    };
    Some(Type::vector(element, bits / element_bits(element)))
}

fn element_bits(element: NumericType) -> u32 {
    match element {
        NumericType::Integer { width, .. } => width,
        NumericType::Float(FloatType::F16 | FloatType::BF16) => 16,
        NumericType::Float(FloatType::F32) => 32,
        NumericType::Float(_) => 64,
    }
}
