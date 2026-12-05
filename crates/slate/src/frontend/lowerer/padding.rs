use super::*;
use slate_parser::compiler_options::ZeroInitPaddingBits;
use slate_parser::ir::{FloatType, NumericType};
use slate_parser::target_info::Endian;

impl Tables<'_> {
    pub(super) fn padding_keep(&self, ty: &ir::Type) -> Option<Vec<u8>> {
        if !matches!(self.target.endian, Endian::Little) {
            return None;
        }
        let (size, _) = self.storage_of(ty)?;
        let mut keep = vec![0u8; usize::try_from(size).ok()?];
        self.mark_data(ty, 0, &mut keep)?;
        Some(keep)
    }

    fn mark_data(&self, ty: &ir::Type, base: u64, keep: &mut [u8]) -> Option<()> {
        match self.resolve_type(ty) {
            ir::Type::Defined(id) => {
                let ir::TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(layout),
                    ..
                } = &self.types.get(id)?.kind
                else {
                    return None;
                };
                for (index, field) in fields.iter().enumerate() {
                    match (field.bit_width, layout.bit_offsets[index]) {
                        (Some(width), Some(bit_offset)) if field.name.is_some() => {
                            for bit in bit_offset..bit_offset + u64::from(width) {
                                let byte = usize::try_from(base + bit / 8).ok()?;
                                *keep.get_mut(byte)? |= 1 << (bit % 8);
                            }
                        }
                        (Some(_), _) => {}
                        (None, _) => {
                            self.mark_data(&field.ty, base + layout.offsets[index], keep)?;
                        }
                    }
                }
                Some(())
            }
            ir::Type::Array { element, length } => {
                let (stride, _) = self.storage_of(element)?;
                (0..length.unwrap_or(0))
                    .try_for_each(|index| self.mark_data(element, base + index * stride, keep))
            }
            ir::Type::Numeric(NumericType::Float(FloatType::F80))
            | ir::Type::Imaginary(FloatType::F80) => mark_bits(base, X87_DATA_BITS, keep),
            ir::Type::Complex(NumericType::Float(FloatType::F80)) => {
                let (stride, _) =
                    self.storage_of(&ir::Type::Numeric(NumericType::Float(FloatType::F80)))?;
                mark_bits(base, X87_DATA_BITS, keep)?;
                mark_bits(base + stride, X87_DATA_BITS, keep)
            }
            ir::Type::Numeric(NumericType::Integer {
                width,
                bit_precise: true,
                ..
            }) => mark_bits(base, u64::from(*width), keep),
            #[expect(
                slate::sensitive_wildcard,
                reason = "records, arrays, x87 floats and _BitInt are walked; every other type counts as all data bytes"
            )]
            ty => {
                let (size, _) = self.storage_of(ty)?;
                let start = usize::try_from(base).ok()?;
                keep.get_mut(start..start + usize::try_from(size).ok()?)?
                    .fill(0xFF);
                Some(())
            }
        }
    }
}

const X87_DATA_BITS: u64 = 80;

fn mark_bits(base: u64, bits: u64, keep: &mut [u8]) -> Option<()> {
    for bit in 0..bits {
        let byte = usize::try_from(base + bit / 8).ok()?;
        *keep.get_mut(byte)? |= 1 << (bit % 8);
    }
    Some(())
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_clear_padding(
        &mut self,
        value: &ir::Value,
        pointer: &ir::Value,
    ) -> Result<Expr> {
        let ir::Type::Pointer {
            pointee, space: _, ..
        } = self.tables.resolve_type(&pointer.ty)
        else {
            return Err(unsupported_value(value));
        };
        let pointee = pointee.clone();
        let base = self.lower_value(pointer)?;
        self.clear_padding_at(base, &pointee)
            .ok_or_else(|| unsupported_value(value))
    }

    pub(super) fn zeroes_variable_padding(&self, variable: &ir::Variable) -> bool {
        variable.storage == ir::StorageDuration::Automatic
            && variable.initializer.is_some()
            && self.zeroes_padding(&variable.ty)
    }

    #[expect(
        slate::sensitive_wildcard,
        reason = "records and arrays are the aggregates whose padding the flag zeroes; a scalar initializer writes the whole value"
    )]
    pub(super) fn zeroes_padding(&self, ty: &ir::Type) -> bool {
        match self.tables.zero_init_padding_bits {
            ZeroInitPaddingBits::Standard => false,
            ZeroInitPaddingBits::Unions => self.tables.is_union(ty),
            ZeroInitPaddingBits::All => matches!(
                self.tables.resolve_type(ty),
                ir::Type::Defined(_) | ir::Type::Array { .. }
            ),
        }
    }

    pub(super) fn clear_padding_at(&mut self, base: Expr, pointee: &ir::Type) -> Option<Expr> {
        let keep = self.tables.padding_keep(pointee)?;
        let bytes = self.next_temp();
        let byte_pointer = rust::Type::Ptr {
            mutable: true,
            inner: Box::new(rust::Type::Prim(Prim::U8)),
        };
        let mut stmts = vec![Stmt::Let {
            origin: rust::LocalOrigin::Synthetic,
            name: bytes.clone(),
            mutable: false,
            ty: Some(byte_pointer.clone()),
            init: Some(Expr::Cast {
                expr: Box::new(base),
                ty: byte_pointer,
            }),
        }];
        let at = |offset: usize| Expr::MethodCall {
            recv: Box::new(Expr::var(bytes.as_str().into())),
            method: "add".into(),
            args: vec![Expr::Value(rust::RustValue::TypedUInt(
                offset as u128,
                Prim::Usize,
            ))],
            unsafe_: rust::Unsafe(true),
        };
        let mut start = 0;
        while start < keep.len() {
            let mask = keep[start];
            let length = keep[start..]
                .iter()
                .take_while(|&&byte| byte == mask)
                .count();
            match mask {
                0xFF => {}
                0 => stmts.push(Stmt::Expr(Expr::MethodCall {
                    recv: Box::new(at(start)),
                    method: "write_bytes".into(),
                    args: vec![
                        Expr::Value(rust::RustValue::TypedUInt(0, Prim::U8)),
                        Expr::Value(rust::RustValue::TypedUInt(length as u128, Prim::Usize)),
                    ],
                    unsafe_: rust::Unsafe(true),
                })),
                mask => stmts.extend((start..start + length).map(|offset| Stmt::CompoundAssign {
                    target: Expr::Unary {
                        op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                        expr: Box::new(at(offset)),
                    },
                    op: rust::BinOp::BitAnd,
                    value: Expr::Value(rust::RustValue::TypedUInt(mask.into(), Prim::U8)),
                })),
            }
            start += length;
        }
        Some(Expr::Block(Box::new(rust::Block { stmts, tail: None })))
    }
}
