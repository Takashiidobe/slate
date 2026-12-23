use super::memory::Layout;
use super::{
    Byte, FastInt, Interpreter, SlotState, Stop, UbKind, Val, layout_of, resolve_type, site,
    unsupported,
};
use slate_ir::{
    AggregateTarget, BindingId, Type, TypeDefinitionKind, Value, ValueKind, Variable,
    VariableExtent,
};

impl<'m> Interpreter<'m> {
    pub(super) fn layout(&self, ty: &Type) -> Result<Layout, Stop> {
        let resolved = resolve_type(self.module, ty)?;
        match resolved {
            Type::VariableArray { element, extent } => {
                let VariableExtent::Captured(id) = extent else {
                    return unsupported(format!("layout of {ty}"));
                };
                self.repeated(ty, element, self.extent(*id)?)
            }
            Type::Array {
                element,
                length: Some(length),
            } => self.repeated(ty, element, *length),
            Type::Array {
                element,
                length: None,
            } => Ok(Layout {
                size: 0,
                align: self.layout(element)?.align,
            }),
            Type::Void => Ok(Layout { size: 1, align: 1 }),
            Type::Defined(_) => {
                let fixed = layout_of(self.module, resolved)?;
                let Some((offset, member)) = self.variable_tail(resolved) else {
                    return Ok(fixed);
                };
                let end = offset + self.layout(member)?.size;
                Ok(Layout {
                    size: end.next_multiple_of(fixed.align.max(1)),
                    align: fixed.align,
                })
            }
            _ => layout_of(self.module, resolved),
        }
    }

    fn repeated(&self, ty: &Type, element: &Type, count: u64) -> Result<Layout, Stop> {
        let element = self.layout(element)?;
        let size = element.size.checked_mul(count);
        Ok(Layout {
            size: size.ok_or_else(|| Stop::Unsupported(format!("array size overflow for {ty}")))?,
            align: element.align,
        })
    }

    fn last_field(&self, ty: &Type) -> Option<(u64, &'m Type)> {
        let Type::Defined(id) = resolve_type(self.module, ty).ok()? else {
            return None;
        };
        let definition = self.module.types.iter().find(|t| t.value.id == *id)?;
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            layout: Some(layout),
            ..
        } = &definition.kind
        else {
            return None;
        };
        Some((
            *layout.offsets.get(fields.len().checked_sub(1)?)?,
            &fields.last()?.ty,
        ))
    }

    fn variable_tail(&self, ty: &Type) -> Option<(u64, &'m Type)> {
        self.last_field(ty).filter(|(_, ty)| self.is_variable(ty))
    }

    fn is_variable(&self, ty: &Type) -> bool {
        match resolve_type(self.module, ty) {
            Ok(Type::VariableArray { .. }) => true,
            Ok(Type::Array { element, .. }) => self.is_variable(element),
            _ => false,
        }
    }

    pub(super) fn has_runtime_size(&self, ty: &Type) -> bool {
        self.is_variable(ty) || self.variable_tail(ty).is_some()
    }

    /// The object's size, which an initialized flexible array member extends.
    pub(super) fn object_layout(&self, variable: &Variable) -> Result<Layout, Stop> {
        let mut layout = self.layout(&variable.ty)?;
        if let Some(init) = &variable.initializer {
            layout.size += self.flexible_size(init)?;
        }
        Ok(layout)
    }

    fn flexible_size(&self, init: &Value) -> Result<u64, Stop> {
        match &init.node.value {
            ValueKind::Copy { operand, .. } => self.flexible_size(operand),
            ValueKind::Aggregate { members, .. } => {
                let Some((_, last)) = self.last_field(&init.ty) else {
                    return Ok(0);
                };
                let Some(member) = members.last() else {
                    return Ok(0);
                };
                if matches!(
                    resolve_type(self.module, last)?,
                    Type::Array { length: None, .. }
                ) && matches!(member.target, AggregateTarget::Field(_))
                    && self.field_is_flexible(&init.ty, member.target)
                {
                    return Ok(self.layout(&member.value.ty)?.size);
                }
                self.flexible_size(&member.value)
            }
            _ => Ok(0),
        }
    }

    fn field_is_flexible(&self, ty: &Type, target: AggregateTarget) -> bool {
        let (AggregateTarget::Field(index), Ok(Type::Defined(id))) =
            (target, resolve_type(self.module, ty))
        else {
            return false;
        };
        let definition = self.module.types.iter().find(|t| t.value.id == *id);
        let Some(TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        }) = definition.map(|definition| &definition.kind)
        else {
            return false;
        };
        fields.get(index).is_some_and(|field| {
            matches!(
                resolve_type(self.module, &field.ty),
                Ok(Type::Array { length: None, .. })
            )
        })
    }

    pub(super) fn extent(&self, id: BindingId) -> Result<u64, Stop> {
        if let Some(&extent) = self.frame.extents.get(&id) {
            return Ok(extent);
        }
        let extent = |int: &FastInt| {
            u64::try_from(int.to_bigint()).map_err(|_| Stop::Unsupported("array extent".into()))
        };
        if let Some(slot) = self.slot_of(id)
            && let SlotState::Init(Val::Int(int)) = &self.frame.slots[slot]
        {
            return extent(int);
        }
        let bytes = self
            .lookup_binding(id)
            .ok()
            .and_then(|alloc| self.memory.get(alloc))
            .map(|alloc| alloc.bytes.as_slice());
        let Some(bytes) = bytes else {
            return unsupported(format!("array extent %{} is not bound", id.0));
        };
        let mut value = 0u64;
        for (index, byte) in bytes.iter().enumerate() {
            let Byte::Bits {
                value: byte,
                init: 0xFF,
            } = *byte
            else {
                return unsupported(format!("array extent %{} is not initialized", id.0));
            };
            let place = match self.module.target.endian {
                slate_ir::target_info::Endian::Little => index,
                slate_ir::target_info::Endian::Big => bytes.len() - 1 - index,
            };
            value |= u64::from(byte) << (8 * place);
        }
        Ok(value)
    }

    pub(super) fn bind_extent(&mut self, id: BindingId, value: FastInt) -> Result<(), Stop> {
        let value = u64::try_from(value.to_bigint())
            .map_err(|_| Stop::Unsupported("array extent".into()))?;
        self.frame.extents.insert(id, value);
        Ok(())
    }

    pub(super) fn check_extents(&self, variable: &'m Variable) -> Result<(), Stop> {
        let sign = 1u64 << (self.module.target.pointer.size_bytes * 8 - 1);
        let mut ty = resolve_type(self.module, &variable.ty)?;
        loop {
            match ty {
                Type::VariableArray { element, extent } => {
                    if let VariableExtent::Captured(id) = extent
                        && !(1..sign).contains(&self.extent(*id)?)
                    {
                        let at = match &variable.initializer {
                            Some(init) => site(init, "variable-length array"),
                            None => super::Site {
                                op: format!("declaration of {}", variable.name),
                                loc: None,
                            },
                        };
                        return Err(Stop::Ub {
                            kind: UbKind::ArrayExtent,
                            at,
                        });
                    }
                    ty = resolve_type(self.module, element)?;
                }
                Type::Array { element, .. } => ty = resolve_type(self.module, element)?,
                _ => return Ok(()),
            }
        }
    }
}
