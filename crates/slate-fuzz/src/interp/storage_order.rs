//! Members of records in reverse storage order.
use super::memory::resolve_type;
use super::{Byte, Interpreter, ResolvedPlace, Stop, unsupported};
use slate_ir::target_info::Endian;
use slate_ir::{
    Module, Place, PlaceKind, RecordLayout, ReverseOrder, Type, TypeDefinitionKind, Value,
    ValueKind,
};

pub(super) fn has_reversed_members(module: &Module) -> bool {
    module.types.iter().any(|definition| {
        matches!(
            &definition.value.kind,
            TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            } if reverses_members(layout)
        )
    })
}

pub(super) fn reverses_members(layout: &RecordLayout) -> bool {
    matches!(layout.reverse_order, Some(ReverseOrder::Members(_)))
}

pub(super) fn bit_endian(module: &Module, layout: &RecordLayout) -> Endian {
    layout
        .reverse_order
        .map_or(module.target.endian, ReverseOrder::endian)
}

pub(super) fn reverse_units(bytes: &mut [Byte], unit: u64) {
    for scalar in bytes.chunks_exact_mut(unit as usize) {
        scalar.reverse();
    }
}

impl Interpreter<'_> {
    pub(super) fn in_storage_order(
        &self,
        place: &Place,
        resolved: ResolvedPlace,
    ) -> Result<ResolvedPlace, Stop> {
        if !self.reversed_members {
            return Ok(resolved);
        }
        let ResolvedPlace::Memory {
            alloc,
            offset,
            size,
        } = resolved
        else {
            return Ok(resolved);
        };
        Ok(match self.swap_unit(&place.ty)? {
            Some(unit) if self.is_reversed(place)? => ResolvedPlace::Reversed {
                alloc,
                offset,
                size,
                unit,
            },
            _ => resolved,
        })
    }

    /// The size of the scalars that a reversed member of this type swaps.
    fn swap_unit(&self, ty: &Type) -> Result<Option<u64>, Stop> {
        let scalar = match resolve_type(self.module, ty)? {
            Type::Complex(component) => &Type::Numeric(*component),
            ty @ (Type::Numeric(_) | Type::Bool | Type::FixedPoint(_)) => ty,
            ty @ Type::Defined(_) if self.int_type(ty).is_ok() => ty,
            _ => return Ok(None),
        };
        let size = self.layout(scalar)?.size;
        Ok((size > 1).then_some(size))
    }

    fn is_reversed(&self, place: &Place) -> Result<bool, Stop> {
        match &place.kind {
            PlaceKind::Field { base, .. } => {
                let layout = super::memory::record_layout(self.module, &base.ty)?;
                Ok(reverses_members(layout))
            }
            PlaceKind::ComplexPart { base, .. } => self.is_reversed(base),
            PlaceKind::Deref(pointer) => self.is_reversed_element(pointer),
            PlaceKind::Index { base, .. } => self.is_reversed_element(base),
            PlaceKind::Binding(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => Ok(false),
        }
    }

    fn is_reversed_element(&self, pointer: &Value) -> Result<bool, Stop> {
        match &pointer.node.value {
            ValueKind::PointerOffset { pointer, .. } => self.is_reversed_element(pointer),
            ValueKind::ArrayDecay { place, .. } => self.is_reversed(place),
            _ => Ok(false),
        }
    }

    pub(super) fn reverse_member(&self, ty: &Type, bytes: &mut [Byte]) -> Result<(), Stop> {
        if let Some(unit) = self.swap_unit(ty)? {
            reverse_units(bytes, unit);
        } else if let Type::Array { element, .. } = resolve_type(self.module, ty)? {
            let Ok(size @ 1..) = usize::try_from(self.layout(element)?.size) else {
                return unsupported("array of empty elements in reverse storage order");
            };
            for element_bytes in bytes.chunks_exact_mut(size) {
                self.reverse_member(element, element_bytes)?;
            }
        }
        Ok(())
    }
}
