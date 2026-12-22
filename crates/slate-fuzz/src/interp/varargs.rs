use super::memory::{decode_ptr, encode_ptr};
use super::{
    AllocId, Byte, FastInt, Int, Interpreter, Observer, Pointer, Provenance, ResolvedPlace, Site,
    Stop, Type, UbKind, Val, ValOutcome, resolve_type, site, unsupported,
};
use slate_ir::{Place, VaConvention, Value, target_info::VaListKind};

#[derive(Clone, Copy)]
struct CursorPlace {
    alloc: AllocId,
    offset: u64,
    width: u32,
}

impl<'m> Interpreter<'m> {
    pub(super) fn save_varargs(&mut self, arguments: Vec<(&'m Type, Val)>) -> Result<(), Stop> {
        self.memory_dirty = true;
        let alloc = self.memory.alloc(0, 1, Byte::UNINIT, true)?;
        self.varargs.insert(alloc, arguments);
        self.frame.varargs = Some(alloc);
        Ok(())
    }

    pub(super) fn free_varargs(&mut self) {
        if let Some(alloc) = self.frame.varargs.take() {
            self.varargs.remove(&alloc);
            self.memory.free(alloc);
        }
        for alloc in self.frame.va_cursors.drain(..) {
            self.memory.free(alloc);
        }
    }

    fn va_list_place(
        &mut self,
        list: &'m Place,
        convention: VaConvention,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(CursorPlace, bool), Stop> {
        let ResolvedPlace::Memory {
            alloc,
            offset,
            size,
        } = self.resolve_place(list, obs)?
        else {
            return unsupported("va_list is not a memory object");
        };
        let width = self.module.target.pointer.size_bytes as u32 * 8;
        if size < u64::from(width / 8) {
            return unsupported("va_list is smaller than a pointer");
        }
        let shared = convention == VaConvention::Target
            && self.module.target.va_list_kind() == VaListKind::X86_64Sysv
            && matches!(resolve_type(self.module, &list.ty)?, Type::VaList);
        Ok((
            CursorPlace {
                alloc,
                offset,
                width,
            },
            shared,
        ))
    }

    fn read_cursor(&mut self, place: CursorPlace, at: &Site) -> Result<Pointer, Stop> {
        let bytes = self
            .memory
            .check_read(
                place.alloc,
                place.offset,
                u64::from(place.width / 8),
                at.clone(),
            )?
            .to_vec();
        decode_ptr(
            &mut self.memory,
            &bytes,
            place.width,
            self.module.target.endian,
            at.clone(),
        )
    }

    fn write_cursor(&mut self, place: CursorPlace, cursor: Pointer, at: &Site) -> Result<(), Stop> {
        let size = place.width / 8;
        let bytes = encode_ptr(cursor, size as usize, self.module.target.endian);
        self.memory
            .check_write(place.alloc, place.offset, u64::from(size), at.clone())?
            .copy_from_slice(&bytes);
        Ok(())
    }

    fn init_cursor(
        &mut self,
        place: CursorPlace,
        shared: bool,
        mut cursor: Pointer,
        at: &Site,
    ) -> Result<(), Stop> {
        // the SysV list decays to a reference when passed to another function
        if shared {
            let size = u64::from(place.width / 8);
            let alloc = self.memory.alloc(size, size, Byte::UNINIT, false)?;
            self.frame.va_cursors.push(alloc);
            self.write_cursor(
                CursorPlace {
                    alloc,
                    offset: 0,
                    ..place
                },
                cursor,
                at,
            )?;
            cursor = Pointer {
                prov: Some(Provenance::Alloc(alloc)),
                offset: 0,
                width: place.width,
            };
        }
        self.write_cursor(place, cursor, at)
    }

    fn active_cursor(
        &mut self,
        mut place: CursorPlace,
        shared: bool,
        at: &Site,
    ) -> Result<(CursorPlace, Pointer, AllocId), Stop> {
        let mut cursor = self.read_cursor(place, at)?;
        let invalid = || Stop::Ub {
            kind: UbKind::InvalidVaList,
            at: at.clone(),
        };
        if shared {
            let Some(Provenance::Alloc(alloc)) = cursor.prov else {
                return Err(invalid());
            };
            if cursor.offset != 0 {
                return Err(invalid());
            }
            place = CursorPlace {
                alloc,
                offset: 0,
                ..place
            };
            cursor = self.read_cursor(place, at)?;
        }
        let Some(Provenance::Alloc(pack)) = cursor.prov else {
            return Err(invalid());
        };
        if !self.varargs.contains_key(&pack) {
            return Err(invalid());
        }
        Ok((place, cursor, pack))
    }

    pub(super) fn va_start(
        &mut self,
        value: &Value,
        list: &'m Place,
        convention: VaConvention,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, "va_start");
        let (place, shared) = self.va_list_place(list, convention, obs)?;
        let alloc = self.frame.varargs.ok_or_else(|| Stop::Ub {
            kind: UbKind::InvalidVaList,
            at: at.clone(),
        })?;
        let cursor = Pointer {
            prov: Some(Provenance::Alloc(alloc)),
            offset: 0,
            width: place.width,
        };
        self.init_cursor(place, shared, cursor, &at)?;
        Ok(None)
    }

    pub(super) fn va_arg(
        &mut self,
        value: &Value,
        list: &'m Place,
        convention: VaConvention,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, "va_arg");
        let (place, shared) = self.va_list_place(list, convention, obs)?;
        let (place, mut cursor, pack) = self.active_cursor(place, shared, &at)?;
        let (ty, argument) = usize::try_from(cursor.offset)
            .ok()
            .and_then(|index| self.varargs[&pack].get(index))
            .ok_or_else(|| Stop::Ub {
                kind: UbKind::VariadicArgumentsExhausted,
                at: at.clone(),
            })?;
        let argument = self.va_arg_value(ty, &value.ty, argument, &at)?;
        cursor.offset += 1;
        self.write_cursor(place, cursor, &at)?;
        Ok(Some(argument))
    }

    pub(super) fn va_end(
        &mut self,
        value: &Value,
        list: &'m Place,
        convention: VaConvention,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, "va_end");
        let (place, shared) = self.va_list_place(list, convention, obs)?;
        let (place, _, _) = self.active_cursor(place, shared, &at)?;
        self.write_cursor(place, Pointer::null(place.width), &at)?;
        Ok(None)
    }

    pub(super) fn va_copy(
        &mut self,
        value: &Value,
        destination: &'m Place,
        source: &'m Place,
        convention: VaConvention,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let at = site(value, "va_copy");
        let (dest, dest_shared) = self.va_list_place(destination, convention, obs)?;
        let (source, source_shared) = self.va_list_place(source, convention, obs)?;
        let (_, cursor, _) = self.active_cursor(source, source_shared, &at)?;
        self.init_cursor(dest, dest_shared, cursor, &at)?;
        Ok(None)
    }

    fn va_arg_value(
        &self,
        actual: &Type,
        wanted: &Type,
        argument: &Val,
        at: &Site,
    ) -> Result<Val, Stop> {
        if self.va_compatible(actual, wanted)? {
            return Ok(argument.clone());
        }
        if let Val::Int(int) = argument
            && let Ok(target) = self.int_type(wanted)
            && (super::IntType {
                signed: !int.ty.signed,
                ..int.ty
            }) == target
        {
            let integer = int.to_bigint();
            if target.fits(&integer) {
                return Ok(Val::Int(FastInt::from_int(&Int::new(integer, target))));
            }
        }
        if let (
            Type::Pointer {
                pointee: a,
                space: x,
                ..
            },
            Type::Pointer {
                pointee: b,
                space: y,
                ..
            },
        ) = (
            resolve_type(self.module, actual)?,
            resolve_type(self.module, wanted)?,
        ) {
            let a = resolve_type(self.module, a)?;
            let b = resolve_type(self.module, b)?;
            let char_type = |ty: &Type| {
                matches!(
                    ty,
                    Type::Numeric(slate_ir::NumericType::Integer {
                        width: 8,
                        bit_precise: false,
                        ..
                    })
                )
            };
            if x == y && ((a == &Type::Void && char_type(b)) || (b == &Type::Void && char_type(a)))
            {
                return Ok(argument.clone());
            }
        }
        Err(Stop::Ub {
            kind: UbKind::VariadicArgumentType,
            at: at.clone(),
        })
    }

    fn va_compatible(&self, actual: &Type, wanted: &Type) -> Result<bool, Stop> {
        let actual = resolve_type(self.module, actual)?;
        let wanted = resolve_type(self.module, wanted)?;
        if actual == wanted {
            return Ok(true);
        }
        match (actual, wanted) {
            (
                Type::Pointer {
                    pointee: a,
                    space: x,
                    is_const: c,
                    access: u,
                },
                Type::Pointer {
                    pointee: b,
                    space: y,
                    is_const: d,
                    access: v,
                },
            ) if x == y && c == d && u == v => self.va_compatible(a, b),
            _ => Ok(false),
        }
    }
}
