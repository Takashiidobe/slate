use super::memory::{Layout, padding_keep};
use super::{Byte, Interpreter, Span, Stop, Type, check_alloc_size, float, resolve_type};
use slate_ir::{
    AutoInit, Field, FloatType, NumericType, PatternFill, RecordKind, TypeDefinitionKind,
};

impl Interpreter<'_> {
    pub(super) fn auto_init_bytes(
        &self,
        ty: &Type,
        layout: Layout,
        init: AutoInit,
    ) -> Result<Vec<Byte>, Stop> {
        let size = check_alloc_size(layout.size, "allocation")?;
        let mut bytes = vec![0u8; size];
        match init {
            AutoInit::Zero => {}
            AutoInit::Pattern(PatternFill::ValueBits(byte)) => {
                self.fill_value_bits(ty, byte, &mut bytes)?;
            }
            AutoInit::Pattern(PatternFill::Typed { integer, floating }) => {
                bytes.fill(integer);
                self.fill_floats(ty, floating, &mut bytes)?;
            }
        }
        Ok(bytes.into_iter().map(Byte::bits).collect())
    }

    fn fill_value_bits(&self, ty: &Type, byte: u8, bytes: &mut [u8]) -> Result<(), Stop> {
        if let Type::VariableArray { element, .. } | Type::Array { element, .. } =
            resolve_type(self.module, ty)?
        {
            return self.each_element(element, bytes, |element, bytes| {
                self.fill_value_bits(element, byte, bytes)
            });
        }
        let mut keep = padding_keep(self.module, ty)?;
        self.widen_union_bits(ty, &mut keep)?;
        for (out, keep) in bytes.iter_mut().zip(keep) {
            *out = byte & keep;
        }
        Ok(())
    }

    fn each_element(
        &self,
        element: &Type,
        bytes: &mut [u8],
        fill: impl Fn(&Type, &mut [u8]) -> Result<(), Stop>,
    ) -> Result<(), Stop> {
        let stride = check_alloc_size(self.layout(element)?.size, "element")?;
        if stride == 0 {
            return Ok(());
        }
        let (first, rest) = bytes.split_at_mut(stride.min(bytes.len()));
        if first.len() == stride {
            fill(element, first)?;
        }
        for next in rest.chunks_exact_mut(stride) {
            next.copy_from_slice(first);
        }
        Ok(())
    }

    /// A bit-field directly in a union covers whole bytes.
    fn widen_union_bits(&self, ty: &Type, keep: &mut [u8]) -> Result<(), Stop> {
        let Type::Defined(id) = resolve_type(self.module, ty)? else {
            return Ok(());
        };
        let definition = self.module.types.iter().find(|t| t.value.id == *id);
        let Some(TypeDefinitionKind::Record {
            kind,
            fields: Some(fields),
            layout: Some(layout),
            ..
        }) = definition.map(|definition| &definition.kind)
        else {
            return Ok(());
        };
        for (index, field) in fields.iter().enumerate() {
            match field.bit_width {
                Some(width) if matches!(kind, RecordKind::Union) && field.name.is_some() => {
                    let whole = (width as usize).div_ceil(8);
                    keep.iter_mut().take(whole).for_each(|byte| *byte = 0xFF);
                }
                Some(_) => {}
                None => {
                    let start = layout.offsets.get(index).copied().unwrap_or(0) as usize;
                    let size = self.layout(&field.ty)?.size as usize;
                    if let Some(keep) = keep.get_mut(start..start + size) {
                        self.widen_union_bits(&field.ty, keep)?;
                    }
                }
            }
        }
        Ok(())
    }

    fn fill_floats(&self, ty: &Type, floating: u8, bytes: &mut [u8]) -> Result<(), Stop> {
        let scalar = |format: FloatType, bytes: &mut [u8]| {
            let value = float::value_bytes(format).min(bytes.len());
            bytes[..value].fill(floating);
            bytes[value..].fill(0);
        };
        match resolve_type(self.module, ty)? {
            Type::Numeric(NumericType::Float(format)) | Type::Imaginary(format) => {
                scalar(*format, bytes);
                Ok(())
            }
            Type::Complex(NumericType::Float(format))
            | Type::Vector {
                element: NumericType::Float(format),
                ..
            } => {
                let element = Type::Numeric(NumericType::Float(*format));
                self.each_element(&element, bytes, |_, bytes| {
                    scalar(*format, bytes);
                    Ok(())
                })
            }
            Type::Array { element, .. } | Type::VariableArray { element, .. } => {
                self.each_element(element, bytes, |element, bytes| {
                    self.fill_floats(element, floating, bytes)
                })
            }
            Type::Defined(id) => {
                let definition = self.module.types.iter().find(|t| t.value.id == *id);
                let Some(TypeDefinitionKind::Record {
                    kind,
                    fields: Some(fields),
                    layout: Some(layout),
                    ..
                }) = definition.map(|definition| &definition.kind)
                else {
                    return Ok(());
                };
                let only = match kind {
                    RecordKind::Union => Some(self.storage_member(fields)?),
                    _ => None,
                };
                for (index, field) in fields.iter().enumerate() {
                    if field.bit_width.is_some() || only.is_some_and(|only| only != Some(index)) {
                        continue;
                    }
                    let start = layout.offsets.get(index).copied().unwrap_or(0) as usize;
                    let size = self.layout(&field.ty)?.size as usize;
                    if let Some(bytes) = bytes.get_mut(start..start + size) {
                        self.fill_floats(&field.ty, floating, bytes)?;
                    }
                }
                Ok(())
            }
            _ => Ok(()),
        }
    }

    fn storage_member(&self, fields: &[Span<Field>]) -> Result<Option<usize>, Stop> {
        let mut best = None;
        for (index, field) in fields.iter().enumerate() {
            let rank = match field.bit_width {
                Some(width) => {
                    let size = u64::from(width).div_ceil(8).next_power_of_two();
                    (size, size)
                }
                None => {
                    let layout = self.layout(&field.ty)?;
                    (layout.align, layout.size)
                }
            };
            if best.is_none_or(|(_, highest)| rank > highest) {
                best = Some((index, rank));
            }
        }
        Ok(best.map(|(index, _)| index))
    }
}
