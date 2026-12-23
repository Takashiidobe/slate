use super::*;

pub(super) const BIT_FIELD_GETTER: &str = "__get_";

fn is_null_constant(value: &ir::Value) -> bool {
    match &value.node.value {
        ValueKind::Null => true,
        ValueKind::Convert { operand, .. } => is_null_constant(operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only Null is a null pointer constant; conversions of it are listed"
        )]
        _ => false,
    }
}

pub(super) fn volatile_read(address: Expr) -> Expr {
    Expr::Call {
        func: Box::new(Expr::var("core::ptr::read_volatile".into())),
        args: vec![address],
        binding: CallBinding::Generated,
        unsafe_: rust::Unsafe(true),
    }
}

impl Tables<'_> {
    pub(super) fn array_subscript<'p>(
        &self,
        place: &'p ir::Place,
    ) -> Option<(&'p ir::Place, &'p ir::Value)> {
        let PlaceKind::Deref(pointer) = &place.kind else {
            return None;
        };
        if self.macro_argument(pointer) {
            return None;
        }
        let ValueKind::PointerOffset {
            pointer,
            amount,
            subtract: false,
            element,
            ..
        } = &pointer.node.value
        else {
            return None;
        };
        if self.macro_argument(pointer) {
            return None;
        }
        let ValueKind::ArrayDecay {
            place: array,
            length: Some(_),
        } = &pointer.node.value
        else {
            return None;
        };
        let ir::Type::Array {
            element: array_element,
            length: Some(1..),
        } = self.resolve_type(&array.ty)
        else {
            return None;
        };
        (**array_element == *element && self.indexable_array(array)).then_some((array, amount))
    }

    fn vla_subscript<'p>(&self, place: &'p ir::Place) -> Option<(BindingId, &'p ir::Value)> {
        slate_analysis::vla_element(place).filter(|(id, _)| {
            self.facts
                .binding(*id)
                .is_some_and(|facts| facts.element_accesses_only)
        })
    }

    fn macro_argument(&self, value: &ir::Value) -> bool {
        self.macro_values.get(&value.node.id).is_some_and(|wraps| {
            wraps
                .iter()
                .any(|wrap| matches!(wrap, ir::MacroWrap::Argument { .. }))
        })
    }

    fn constant_index(&self, value: &ir::Value) -> Option<u128> {
        if self.macro_values.contains_key(&value.node.id) {
            return None;
        }
        let ir::Type::Numeric(ir::NumericType::Integer {
            width,
            signed,
            bit_precise: false,
        }) = self.resolve_type(&value.ty)
        else {
            return None;
        };
        let bound = u128::MAX >> (128 - width + u32::from(*signed));
        let constant = if let ValueKind::Constant(Number::Integer(magnitude)) = &value.node.value {
            u128::try_from(magnitude).ok()?
        } else if let ValueKind::Convert {
            kind:
                ir::ConversionKind::Widen
                | ir::ConversionKind::Truncate
                | ir::ConversionKind::Reinterpret,
            operand,
            ..
        } = &value.node.value
        {
            self.constant_index(operand)?
        } else {
            return None;
        };
        (constant <= bound).then_some(constant)
    }

    fn indexable_array(&self, place: &ir::Place) -> bool {
        if self.variably_modified(&place.ty)
            || self
                .atomic_array_align(&place.ty, place.access.atomic)
                .is_some()
        {
            return false;
        }
        match &place.kind {
            PlaceKind::Binding(id) => {
                !self.strings.contains_key(id) && !self.register_globals.contains_key(id)
            }
            PlaceKind::Field {
                base, bits: None, ..
            } => self.indexable_array(base),
            PlaceKind::Deref(_) => self
                .array_subscript(place)
                .is_some_and(|(array, _)| self.indexable_array(array)),
            _ => false,
        }
    }

    pub(super) fn place_is_unsafe(&self, place: &ir::Place) -> bool {
        if let Some((array, _)) = self.array_subscript(place) {
            return self.place_is_unsafe(array);
        }
        if self.vla_subscript(place).is_some() {
            return false;
        }
        match &place.kind {
            PlaceKind::Deref(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. } => true,
            PlaceKind::Binding(_) if self.variably_modified(&place.ty) => true,
            PlaceKind::Lane { base, .. } | PlaceKind::ComplexPart { base, .. } => {
                self.place_is_unsafe(base)
            }
            PlaceKind::Field { base, .. } => self.is_union(&base.ty) || self.place_is_unsafe(base),
            _ => self.place_is_static(place),
        }
    }

    pub(super) fn place_is_read_only(&self, place: &ir::Place) -> bool {
        if let Some((array, _)) = self.array_subscript(place) {
            return self.place_is_read_only(array);
        }
        match &place.kind {
            PlaceKind::Binding(id) => {
                self.read_only.contains(id) || self.read_only_externs.contains(id)
            }
            PlaceKind::Field { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::ComplexPart { base, .. } => self.place_is_read_only(base),
            _ => false,
        }
    }

    pub(super) fn place_is_static(&self, place: &ir::Place) -> bool {
        if let Some((array, _)) = self.array_subscript(place) {
            return self.place_is_static(array);
        }
        match &place.kind {
            PlaceKind::Binding(id) => self.statics.contains(id),
            PlaceKind::CompoundLiteral { storage, .. } => {
                matches!(
                    storage,
                    ir::StorageDuration::Static | ir::StorageDuration::Thread
                )
            }
            PlaceKind::Field { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::ComplexPart { base, .. } => self.place_is_static(base),
            _ => false,
        }
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn place_in_packed(&mut self, place: &ir::Place) -> bool {
        match &place.kind {
            PlaceKind::Field { base, .. } => {
                self.packed_record(&base.ty) || self.place_in_packed(base)
            }
            PlaceKind::Deref(pointer) | PlaceKind::Index { base: pointer, .. } => {
                self.reduced_pointer(pointer)
            }
            _ => false,
        }
    }

    pub(super) fn through_union(&self, place: &ir::Place) -> bool {
        match &place.kind {
            PlaceKind::Field { base, .. } => {
                matches!(
                    self.tables.resolve_type(&base.ty),
                    ir::Type::Defined(id) if matches!(
                        self.tables.types.get(id).map(|definition| &definition.kind),
                        Some(ir::TypeDefinitionKind::Record { kind: ir::RecordKind::Union, .. })
                    )
                ) || self.through_union(base)
            }
            PlaceKind::ComplexPart { base, .. } => self.through_union(base),
            _ => false,
        }
    }

    pub(super) fn misaligned_in_rust(&mut self, place: &ir::Place) -> bool {
        let (PlaceKind::Field { base, .. } | PlaceKind::ComplexPart { base, .. }) = &place.kind
        else {
            return false;
        };
        let pack = match self.tables.resolve_type(&base.ty) {
            ir::Type::Defined(id) if self.lower_type(&base.ty).is_ok() => {
                match self.dependencies.records.get(&id.0) {
                    Some(Record::Built(record)) => record.packed,
                    _ => None,
                }
            }
            _ => None,
        };
        let over = pack.is_some_and(|pack| {
            self.tables
                .storage_of(&place.ty)
                .is_some_and(|(_, align)| align > u64::from(pack))
        });
        over || self.misaligned_in_rust(base)
    }

    fn packed_record(&mut self, ty: &ir::Type) -> bool {
        if self.lower_type(ty).is_err() {
            return false;
        }
        matches!(
            self.tables.resolve_type(ty),
            ir::Type::Defined(id)
                if matches!(
                    self.dependencies.records.get(&id.0),
                    Some(Record::Built(record)) if record.packed.is_some()
                )
        )
    }

    fn erased_field(&self, record: &ir::Type, index: usize) -> bool {
        matches!(
            self.tables.resolve_type(record),
            ir::Type::Defined(id) if self.dependencies.erased_fields.contains(&(id.0, index))
        )
    }

    pub(super) fn in_erased_field(&mut self, place: &ir::Place) -> bool {
        if let Some((copied, _)) = &self.erased_copy
            && std::ptr::eq(*copied, place)
        {
            return false;
        }
        match &place.kind {
            PlaceKind::Field { base, index, .. } => {
                (self.lower_type(&base.ty).is_ok() && self.erased_field(&base.ty, *index))
                    || self.in_erased_field(base)
            }
            PlaceKind::Lane { base, .. } | PlaceKind::ComplexPart { base, .. } => {
                self.in_erased_field(base)
            }
            PlaceKind::Deref(pointer) | PlaceKind::Index { base: pointer, .. } => {
                self.points_into_erased_field(pointer)
            }
            _ => false,
        }
    }

    fn points_into_erased_field(&mut self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::PointerOffset { pointer, .. } => self.points_into_erased_field(pointer),
            ValueKind::Convert { operand, .. }
                if matches!(
                    self.tables.resolve_type(&operand.ty),
                    ir::Type::Pointer { .. }
                ) =>
            {
                self.points_into_erased_field(operand)
            }
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.in_erased_field(place)
            }
            _ => false,
        }
    }

    pub(super) fn reject_unaligned_volatile(&mut self, place: &ir::Place) -> Result<()> {
        let needs_alignment = self
            .tables
            .storage_of(&place.ty)
            .is_some_and(|(_, align)| align > 1);
        if needs_alignment && (self.reduced_place(place) || self.underaligned_member(place)) {
            return Err(Construct::Place {
                ir: place.to_string(),
            }
            .into());
        }
        Ok(())
    }

    fn underaligned_member(&self, place: &ir::Place) -> bool {
        match &place.kind {
            PlaceKind::Field { base, index, .. } => {
                let misplaced = matches!(
                    self.tables.resolve_type(&base.ty),
                    ir::Type::Defined(id) if matches!(
                        self.tables.types.get(id).map(|definition| &definition.kind),
                        Some(ir::TypeDefinitionKind::Record { layout: Some(layout), .. })
                            if layout.underaligned.get(*index) == Some(&true)
                    )
                );
                misplaced || self.underaligned_member(base)
            }
            PlaceKind::Lane { base, .. } | PlaceKind::ComplexPart { base, .. } => {
                self.underaligned_member(base)
            }
            _ => false,
        }
    }

    pub(super) fn reduced_alignment_access(&mut self, place: &ir::Place) -> bool {
        (self.reduced_place(place) || self.in_erased_field(place))
            && !place.access.atomic
            && !place.access.volatile
            && Self::rooted_in_deref(place)
    }

    fn reduced_place(&mut self, place: &ir::Place) -> bool {
        place.access.align.is_some()
            || match &place.kind {
                PlaceKind::Deref(pointer) => {
                    self.reduced_pointer(pointer)
                        || self.pointer_underaligned_for(pointer, &place.ty)
                }
                PlaceKind::Field { base, .. }
                | PlaceKind::Lane { base, .. }
                | PlaceKind::ComplexPart { base, .. } => self.reduced_place(base),
                _ => false,
            }
    }

    fn reduced_pointer(&mut self, value: &ir::Value) -> bool {
        match &value.node.value {
            ValueKind::PointerOffset { pointer, .. } => self.reduced_pointer(pointer),
            ValueKind::Convert { operand, .. }
                if matches!(
                    self.tables.resolve_type(&operand.ty),
                    ir::Type::Pointer { .. }
                ) =>
            {
                self.reduced_pointer(operand)
            }
            ValueKind::ArrayDecay { place, .. } | ValueKind::AddressOf(place) => {
                self.reduced_place(place) || self.place_in_packed(place)
            }
            _ => false,
        }
    }

    fn pointer_underaligned_for(&self, pointer: &ir::Value, ty: &ir::Type) -> bool {
        let Some((_, target_align)) = self.tables.storage_of(ty) else {
            return false;
        };
        if target_align <= 1 {
            return false;
        }
        self.pointer_known_align(pointer)
            .is_some_and(|align| align < target_align)
    }

    fn offset_step_align(&self, base_align: u64, elem_size: u64, index: &ir::Value) -> u64 {
        if elem_size == 0 {
            return base_align;
        }
        let step_align = if let Some(n) = self.tables.fold_integer(index) {
            let offset = n.unsigned_abs().saturating_mul(u128::from(elem_size));
            if offset == 0 {
                base_align
            } else {
                1u64.checked_shl(offset.trailing_zeros())
                    .unwrap_or(u64::MAX)
            }
        } else {
            1u64.checked_shl(elem_size.trailing_zeros())
                .unwrap_or(u64::MAX)
        };
        base_align.min(step_align)
    }

    fn pointer_known_align(&self, value: &ir::Value) -> Option<u64> {
        match &value.node.value {
            ValueKind::Convert { operand, .. }
                if matches!(
                    self.tables.resolve_type(&operand.ty),
                    ir::Type::Pointer { .. }
                ) =>
            {
                self.pointer_known_align(operand)
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                element,
                ..
            } => {
                let base_align = self.pointer_known_align(pointer)?;
                let (size, _) = self.tables.storage_of(element)?;
                Some(self.offset_step_align(base_align, size, amount))
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                self.place_known_align(place)
            }
            _ => None,
        }
    }

    fn place_known_align(&self, place: &ir::Place) -> Option<u64> {
        match &place.kind {
            PlaceKind::Binding(id) => {
                let (_, mut align) = self.tables.storage_of(&place.ty)?;
                match self.tables.over_aligned.get(id) {
                    Some(AlignWrapper::Exact(a)) => align = align.max(*a),
                    Some(AlignWrapper::LargeArray) => {
                        if let Some(a) = self.tables.target.large_array_alignment() {
                            align = align.max(a);
                        }
                    }
                    None => {}
                }
                Some(align)
            }
            PlaceKind::Index { base, index } => {
                let base_align = self.pointer_known_align(base)?;
                let (size, _) = self.tables.storage_of(&place.ty)?;
                Some(self.offset_step_align(base_align, size, index))
            }
            PlaceKind::Deref(pointer) => self.pointer_known_align(pointer),
            _ => self.tables.storage_of(&place.ty).map(|(_, align)| align),
        }
    }

    fn rooted_in_deref(place: &ir::Place) -> bool {
        match &place.kind {
            PlaceKind::Deref(_) | PlaceKind::Index { .. } => true,
            PlaceKind::Field {
                base, bits: None, ..
            }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::ComplexPart { base, .. } => Self::rooted_in_deref(base),
            _ => false,
        }
    }

    pub(super) fn lower_unaligned_read(&mut self, place: &ir::Place) -> Result<Option<Expr>> {
        if !self.reduced_alignment_access(place) || matches!(place.kind, PlaceKind::Lane { .. }) {
            return Ok(None);
        }
        Ok(Some(unsafe_op(Expr::MethodCall {
            recv: Box::new(self.lower_address(place, false)?),
            method: "read_unaligned".into(),
            args: Vec::new(),
            unsafe_: rust::Unsafe(true),
        })))
    }

    pub(super) fn lower_unaligned_write(
        &mut self,
        place: &ir::Place,
        value: &Expr,
    ) -> Result<Option<Stmt>> {
        if !self.reduced_alignment_access(place) || matches!(place.kind, PlaceKind::Lane { .. }) {
            return Ok(None);
        }
        Ok(Some(Stmt::Expr(Expr::MethodCall {
            recv: Box::new(self.lower_address(place, true)?),
            method: "write_unaligned".into(),
            args: vec![value.clone()],
            unsafe_: rust::Unsafe(true),
        })))
    }

    fn unaligned_lane<'p>(
        &mut self,
        place: &'p ir::Place,
    ) -> Option<(&'p ir::Place, &'p ir::Value)> {
        let PlaceKind::Lane { base, index } = &place.kind else {
            return None;
        };
        (matches!(base.kind, PlaceKind::Deref(_) | PlaceKind::Index { .. })
            || matches!(base.kind, PlaceKind::Binding(id) if self.dispatch_bindings.contains(&id))
            || self.reduced_alignment_access(base)
            || self.tables.array_subscript(base).is_some()
            || self.place_in_packed(base))
        .then_some((&**base, &**index))
    }

    pub(super) fn lower_lane_read(&mut self, place: &ir::Place) -> Result<Option<Expr>> {
        let Some((base, index)) = self.unaligned_lane(place) else {
            return Ok(None);
        };
        let vector = Expr::MethodCall {
            recv: Box::new(self.lower_address(base, false)?),
            method: "read_unaligned".into(),
            args: Vec::new(),
            unsafe_: rust::Unsafe(true),
        };
        Ok(Some(unsafe_op(Expr::Index {
            base: Box::new(vector),
            index: Box::new(self.lower_index(index)?),
        })))
    }

    pub(super) fn lower_index(&mut self, index: &ir::Value) -> Result<Expr> {
        let usize_bound = u128::MAX >> (128 - self.tables.target.pointer_width);
        if let Some(constant) = self
            .tables
            .constant_index(index)
            .filter(|constant| *constant <= usize_bound)
        {
            let mut literal = index;
            while let ValueKind::Convert { operand, .. } = &literal.node.value {
                literal = operand;
            }
            return Ok(Expr::Value(
                match literal_radix(&self.tables.module.literal_spellings, literal) {
                    Some(radix) => rust::RustValue::Radix(constant, radix),
                    None => rust::RustValue::U128(constant),
                },
            ));
        }
        Ok(cast_integer(
            self.lower_value(index)?,
            rust::Type::Prim(Prim::Usize),
        ))
    }

    pub(super) fn lower_lane_write(
        &mut self,
        place: &ir::Place,
        value: &Expr,
    ) -> Result<Option<Stmt>> {
        let Some((base, index)) = self.unaligned_lane(place) else {
            return Ok(None);
        };
        let pointer = self.next_temp();
        let vector = self.next_temp();
        let operand = self.next_temp();
        let index = self.lower_index(index)?;
        let pointer_var = || Expr::var(pointer.as_str().into());
        Ok(Some(Stmt::Block(rust::Block {
            stmts: vec![
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    operand.clone(),
                    false,
                    None,
                    Some(value.clone()),
                ),
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    pointer.clone(),
                    false,
                    None,
                    Some(self.lower_address(base, true)?),
                ),
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    vector.clone(),
                    true,
                    None,
                    Some(Expr::MethodCall {
                        recv: Box::new(pointer_var()),
                        method: "read_unaligned".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(true),
                    }),
                ),
                Stmt::Assign {
                    target: Expr::Index {
                        base: Box::new(Expr::var(vector.as_str().into())),
                        index: Box::new(index),
                    },
                    value: Expr::var(operand.as_str().into()),
                },
                Stmt::Expr(Expr::MethodCall {
                    recv: Box::new(pointer_var()),
                    method: "write_unaligned".into(),
                    args: vec![Expr::var(vector.as_str().into())],
                    unsafe_: rust::Unsafe(true),
                }),
            ],
            tail: None,
        })))
    }

    pub(super) fn erased_ancestor<'p>(
        &mut self,
        place: &'p ir::Place,
    ) -> Result<Option<&'p ir::Place>> {
        if self.erased_copy.is_some() {
            return Ok(None);
        }
        let mut current = place;
        while let PlaceKind::Field { base, .. }
        | PlaceKind::Lane { base, .. }
        | PlaceKind::ComplexPart { base, .. } = &current.kind
        {
            let base: &ir::Place = base;
            if self.erased_field_address(base, false)?.is_some() {
                return Ok(Some(base));
            }
            current = base;
        }
        Ok(None)
    }

    pub(super) fn with_erased_copy<T>(
        &mut self,
        erased: &ir::Place,
        lower: impl FnOnce(&mut Self) -> Result<T>,
    ) -> Result<(String, T)> {
        let copy = self.next_temp();
        self.erased_copy = Some((std::ptr::from_ref(erased), copy.clone()));
        let lowered = lower(self);
        self.erased_copy = None;
        Ok((copy, lowered?))
    }

    pub(super) fn erased_field_address(
        &mut self,
        place: &ir::Place,
        mutable: bool,
    ) -> Result<Option<Expr>> {
        let PlaceKind::Field {
            ref base,
            index,
            bits: None,
        } = place.kind
        else {
            return Ok(None);
        };
        let tables = self.tables;
        self.lower_type(&base.ty)?;
        let Some(field) = tables
            .record_fields(&base.ty)
            .and_then(|fields| fields.get(index))
        else {
            return Ok(None);
        };
        if !self.erased_field(&base.ty, index) {
            return Ok(None);
        }
        let writable = !tables.place_is_read_only(place) && !self.shared_root(place);
        Ok(Some(Expr::cast(
            Expr::AddrOf {
                mutable: mutable && writable,
                expr: Box::new(Expr::Field {
                    base: Box::new(self.lower_place(base)?),
                    field: field_name(field, index),
                    union: rust::UnsafeCmp(false),
                }),
            },
            rust::Type::Ptr {
                mutable,
                inner: Box::new(self.lower_type(&place.ty)?),
            },
        )))
    }

    pub(super) fn erased_address(
        &mut self,
        place: &ir::Place,
        mutable: bool,
    ) -> Result<Option<Expr>> {
        if let Some(address) = self.erased_field_address(place, mutable)? {
            return Ok(Some(address));
        }
        let (base, field) = match place.kind {
            PlaceKind::Field {
                ref base,
                index,
                bits: None,
            } => {
                let Some(field) = self
                    .tables
                    .record_fields(&base.ty)
                    .and_then(|fields| fields.get(index))
                else {
                    return Ok(None);
                };
                (base, field_name(field, index))
            }
            PlaceKind::ComplexPart {
                ref base,
                imaginary,
            } => (base, if imaginary { "im" } else { "re" }.into()),
            _ => return Ok(None),
        };
        let Some(address) = self.erased_address(base, mutable)? else {
            return Ok(None);
        };
        Ok(Some(Expr::AddrOf {
            mutable,
            expr: Box::new(Expr::Field {
                base: Box::new(Expr::Unary {
                    op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                    expr: Box::new(address),
                }),
                field,
                union: rust::UnsafeCmp(self.tables.is_union(&base.ty)),
            }),
        }))
    }

    pub(super) fn support_scalar_field(&self, place: &ir::Place) -> bool {
        let PlaceKind::Field {
            ref base,
            index,
            bits: None,
        } = place.kind
        else {
            return false;
        };
        let tables = self.tables;
        let ir::Type::Defined(id) = tables.resolve_type(&base.ty) else {
            return false;
        };
        if self.support_record_path(*id).is_none() {
            return false;
        }
        match tables.resolve_type(&place.ty) {
            ir::Type::Pointer {
                pointee, space: _, ..
            } => {
                matches!(tables.resolve_type(pointee), ir::Type::Void)
            }
            ir::Type::Numeric(ir::NumericType::Integer { .. }) => tables
                .record_fields(&base.ty)
                .and_then(|fields| fields.get(index))
                .and_then(|field| tables.c_types.nodes.get(&field.id).copied())
                .and_then(|c| {
                    super::types::known_c_name(&tables.c_types.types, c, &tables.target.triple)
                })
                .is_some_and(|name| {
                    matches!(
                        name,
                        "size_t" | "ssize_t" | "ptrdiff_t" | "intptr_t" | "uintptr_t"
                    )
                }),
            #[expect(
                slate::sensitive_wildcard,
                reason = "void pointers and pointer-sized integer typedefs are the fields whose libc spelling differs from the C type; any other field reads as itself"
            )]
            _ => false,
        }
    }

    pub(super) fn lower_address(&mut self, place: &ir::Place, mutable: bool) -> Result<Expr> {
        if let Some(address) = self.vla_address(place)? {
            return Ok(address);
        }
        if let Some(address) = self.erased_address(place, mutable)? {
            return Ok(address);
        }
        match &place.kind {
            PlaceKind::Deref(pointer) => self.lower_value(pointer),
            PlaceKind::Field { bits: Some(_), .. } => Err(Construct::Place {
                ir: place.to_string(),
            }
            .into()),
            _ if mutable && (self.tables.place_is_read_only(place) || self.shared_root(place)) => {
                Ok(Expr::MethodCall {
                    recv: Box::new(Expr::AddrOf {
                        mutable: false,
                        expr: Box::new(self.lower_place(place)?),
                    }),
                    method: "cast_mut".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                })
            }
            _ => Ok(Expr::AddrOf {
                mutable,
                expr: Box::new(self.lower_place(place)?),
            }),
        }
    }

    pub(super) fn lower_place(&mut self, place: &ir::Place) -> Result<Expr> {
        if let PlaceKind::Deref(pointer) = &place.kind
            && let ValueKind::PointerOffset { amount, .. } = &pointer.node.value
            && let Some(element) = self.element_reads.remove(&amount.node.id)
        {
            return Ok(Expr::var(element.as_str().into()));
        }
        if let Some(element) = self.heap_element(place) {
            return Ok(self.heap_index(element));
        }
        if let Some(hole) = self.lower_macro_place_wrap(place) {
            return hole;
        }
        if let Some((erased, copy)) = &self.erased_copy
            && std::ptr::eq(*erased, place)
        {
            return Ok(Expr::var(copy.as_str().into()));
        }
        let tables = self.tables;
        if let PlaceKind::Binding(id) = place.kind
            && (tables.stdio.functions.contains_key(&id)
                || tables.stdio.android_streams == Some(id))
        {
            self.dependencies.stdio_layout_used = true;
        }
        if let PlaceKind::Binding(_) = place.kind
            && let Some(address) = self.vla_address(place)?
        {
            return Ok(Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(address),
            });
        }
        if let Some(element) = self.lower_borrowed_place(place)? {
            return Ok(element);
        }
        if let Some((id, index)) = tables.vla_subscript(place) {
            return Ok(Expr::Index {
                base: Box::new(self.lower_binding(id)),
                index: Box::new(self.lower_index(index)?),
            });
        }
        if let Some((binding, index, _)) = self.arch_tuple_element(place) {
            return Ok(Expr::Field {
                base: Box::new(self.lower_binding(binding)),
                field: index.to_string(),
                union: rust::UnsafeCmp(false),
            });
        }
        if let Some((array, index)) = tables.array_subscript(place)
            && self.erased_address(array, false)?.is_none()
        {
            return Ok(Expr::Index {
                base: Box::new(self.lower_place(array)?),
                index: Box::new(self.lower_index(index)?),
            });
        }
        match place.kind {
            PlaceKind::Binding(id) if !tables.register_globals.contains_key(&id) => {
                if tables.strings.contains_key(&id) {
                    self.dependencies.string_statics.insert(id);
                }
                Ok(self.lower_binding(id))
            }
            PlaceKind::Deref(ref pointer) => {
                if is_null_constant(pointer) {
                    self.dependencies.null_deref = true;
                }
                Ok(Expr::Unary {
                    op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                    expr: Box::new(self.lower_value(pointer)?),
                })
            }
            PlaceKind::Index {
                ref base,
                ref index,
            } => Ok(Expr::Index {
                base: Box::new(self.lower_value(base)?),
                index: Box::new(self.lower_value(index)?),
            }),
            PlaceKind::Lane {
                ref base,
                ref index,
            } => Ok(Expr::Index {
                base: Box::new(self.lower_place(base)?),
                index: Box::new(self.lower_index(index)?),
            }),
            PlaceKind::Field {
                ref base,
                index,
                bits: None,
            } if let Some(field) = tables
                .record_fields(&base.ty)
                .and_then(|fields| fields.get(index)) =>
            {
                self.lower_type(&base.ty)?;
                if self.erased_field(&base.ty, index) {
                    return Err(Construct::Place {
                        ir: place.to_string(),
                    }
                    .into());
                }
                Ok(Expr::Field {
                    base: Box::new(self.lower_place(base)?),
                    field: field_name(field, index),
                    union: rust::UnsafeCmp(tables.is_union(&base.ty)),
                })
            }
            PlaceKind::ComplexPart {
                ref base,
                imaginary,
            } => {
                self.lower_type(&base.ty)?;
                Ok(Expr::Field {
                    base: Box::new(self.lower_place(base)?),
                    field: if imaginary { "im" } else { "re" }.into(),
                    union: rust::UnsafeCmp(false),
                })
            }
            PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                ref initializer,
            } => {
                let wrapper = match alignment {
                    None => None,
                    Some(_) => match self.tables.storage_of(&initializer.ty) {
                        Some(_) => self.tables.over_alignment(&initializer.ty, alignment),
                        None => {
                            return Err(Construct::Place {
                                ir: place.to_string(),
                            }
                            .into());
                        }
                    },
                };
                self.lower_compound_literal(object, storage, initializer, wrapper)
            }
            PlaceKind::Temporary {
                object,
                ref initializer,
            } => self.lower_compound_literal(
                object,
                ir::StorageDuration::Automatic,
                initializer,
                None,
            ),
            _ => Err(Construct::Place {
                ir: place.to_string(),
            }
            .into()),
        }
    }

    pub(super) fn lower_binding(&self, id: BindingId) -> Expr {
        if let Some((declaring, false)) = self.declaring.get()
            && declaring == id
        {
            self.declaring.set(Some((id, true)));
        }
        if self.byref.contains(&id) {
            return super::blocks::byref_value(self.byref_pointer(id));
        }
        if let Some(pointer) = self.shared_pointers.get(&id) {
            return Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(Expr::var(pointer.as_str().into())),
            };
        }
        if let Some((storage, _)) = self.dispatch_plain.get(&id) {
            return Expr::var(storage.as_str().into());
        }
        if self.dispatch_bindings.contains(&id) {
            return Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(self.slot_pointer(id)),
            };
        }
        if self.dispatch_vlas.contains(&id) {
            return self.vla_storage(id);
        }
        let mut binding = Expr::Var {
            name: self.binding_name(id).as_str().into(),
            unsafe_: rust::Unsafe(
                self.tables.statics.contains(&id) && !self.tables.read_only.contains(&id),
            ),
        };
        if self.tables.address_images.contains(&id) {
            binding = Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(Expr::cast(
                    Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(binding),
                    },
                    rust::Type::Ptr {
                        mutable: true,
                        inner: Box::new(rust::Type::Custom(super::globals::image_name(
                            &self.binding_name(id),
                        ))),
                    },
                )),
            };
        }
        if self.in_static_initializer && self.tables.weak_address_globals.contains(&id) {
            self.dependencies.weak_addresses.borrow_mut().insert(id);
            return Expr::Var {
                name: super::globals::weak_address_name(&self.binding_name(id))
                    .as_str()
                    .into(),
                unsafe_: rust::Unsafe(true),
            };
        }
        if self.tables.indirect_globals.contains(&id) {
            return Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(binding),
            };
        }
        if let Some(record) = self.tables.flexible_globals.get(&id) {
            return Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(Expr::cast(
                    Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(binding),
                    },
                    rust::Type::Ptr {
                        mutable: true,
                        inner: Box::new(rust::Type::Custom(record.clone())),
                    },
                )),
            };
        }
        if self.tables.over_aligned.contains_key(&id)
            || self.tables.sync_wrapped.contains(&id)
            || self.aligned_locals.contains(&id)
        {
            Expr::TupleField {
                base: Box::new(binding),
                index: 0,
            }
        } else {
            binding
        }
    }

    pub(super) fn bit_unit_in_packed(&mut self, place: &ir::Place) -> bool {
        let PlaceKind::Field {
            base,
            bits: Some(_),
            ..
        } = &place.kind
        else {
            return false;
        };
        let mut current: &ir::Place = base;
        while let PlaceKind::Field { base, .. } = &current.kind {
            if self
                .erased_copy
                .as_ref()
                .is_some_and(|(erased, _)| std::ptr::eq(*erased, current))
            {
                return false;
            }
            if self.packed_record(&base.ty) {
                return true;
            }
            current = base;
        }
        false
    }

    pub(super) fn unaligned_bit_unit_read(storage: Expr) -> Expr {
        unsafe_op(Expr::Call {
            func: Box::new(Expr::var("core::ptr::read_unaligned".into())),
            args: vec![Expr::AddrOf {
                mutable: false,
                expr: Box::new(storage),
            }],
            binding: CallBinding::Generated,
            unsafe_: rust::Unsafe(true),
        })
    }

    pub(super) fn bit_unit_write(
        &mut self,
        place: &ir::Place,
        value: Expr,
        volatile: bool,
    ) -> Result<Option<Stmt>> {
        let Some((storage, setter)) = self.bit_field_accessor(place, "set")? else {
            return Ok(None);
        };
        let (read, write) = if volatile {
            ("core::ptr::read_volatile", "core::ptr::write_volatile")
        } else {
            ("core::ptr::read_unaligned", "core::ptr::write_unaligned")
        };
        let address = Expr::AddrOf {
            mutable: true,
            expr: Box::new(storage),
        };
        let operand = self.next_temp();
        let unit = self.next_temp();
        Ok(Some(Stmt::Scope {
            body: vec![
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    operand.clone(),
                    false,
                    None,
                    Some(value),
                ),
                Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    unit.clone(),
                    true,
                    None,
                    Some(Expr::Call {
                        func: Box::new(Expr::var(read.into())),
                        args: vec![address.clone()],
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(true),
                    }),
                ),
                Stmt::Expr(Expr::MethodCall {
                    recv: Box::new(Expr::var(unit.as_str().into())),
                    method: setter,
                    args: vec![Expr::var(operand.into())],
                    unsafe_: rust::Unsafe(false),
                }),
                Stmt::Expr(Expr::Call {
                    func: Box::new(Expr::var(write.into())),
                    args: vec![address, Expr::var(unit.into())],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(true),
                }),
            ],
        }))
    }

    pub(super) fn bit_field_accessor(
        &mut self,
        place: &ir::Place,
        kind: &str,
    ) -> Result<Option<(Expr, String)>> {
        let PlaceKind::Field {
            ref base,
            index,
            bits: Some(ref bits),
        } = place.kind
        else {
            return Ok(None);
        };
        let field = self
            .tables
            .record_fields(&base.ty)
            .and_then(|fields| fields.get(index))
            .ok_or_else(|| {
                Failure::from(Construct::Place {
                    ir: place.to_string(),
                })
            })?;
        self.lower_type(&base.ty)?;
        let storage = Expr::Field {
            base: Box::new(self.lower_place(base)?),
            field: bit_unit_name(bits.unit),
            union: rust::UnsafeCmp(self.tables.is_union(&base.ty)),
        };
        let storage = if self.tables.place_is_static(base) {
            Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(Expr::AddrOf {
                    mutable: kind == "set",
                    expr: Box::new(storage),
                }),
            }
        } else {
            storage
        };
        Ok(Some((
            storage,
            format!("__{kind}_{}", field_name(field, index)),
        )))
    }

    fn lower_compound_literal(
        &mut self,
        object: BindingId,
        storage: ir::StorageDuration,
        initializer: &ir::Value,
        wrapper: Option<super::globals::AlignWrapper>,
    ) -> Result<Expr> {
        let index = self.local_index(object);
        let persistent = matches!(
            storage,
            ir::StorageDuration::Static | ir::StorageDuration::Thread
        );
        let name = if persistent {
            format!("__slate_compound_{}_{index}", self.owner)
        } else {
            format!("__slate_compound_{index}")
        };
        let ty = self.lower_type(&initializer.ty)?;
        let ty = match wrapper {
            Some(wrapper) => self.align_wrapped(&name, wrapper, ty)?,
            None => ty,
        };
        let slot = match wrapper {
            Some(_) => Expr::Field {
                base: Box::new(Expr::var(name.as_str().into())),
                field: "0".into(),
                union: rust::UnsafeCmp(false),
            },
            None => Expr::var(name.as_str().into()),
        };
        if !persistent
            && let ValueKind::Aggregate { members, .. } = &initializer.node.value
            && self.zeroes_padding(&initializer.ty)
            && !matches!(
                self.tables.resolve_type(&initializer.ty),
                ir::Type::Vector { .. }
            )
        {
            self.hoisted.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                name.clone(),
                true,
                Some(ty),
                Some(zeroed()),
            ));
            let place = slot;
            let mut stmts = Vec::new();
            self.fill_aggregate(&initializer.ty, members, &place, true, &mut stmts)?;
            if let Some(clear) =
                self.clear_padding_at(super::auto_init::bytes_of(place.clone()), &initializer.ty)
            {
                stmts.push(Stmt::Expr(clear));
            }
            return Ok(Expr::Unary {
                op: rust::UnaryOp::Deref(rust::Pointee::Raw),
                expr: Box::new(Expr::Block(Box::new(rust::Block {
                    stmts,
                    tail: Some(Box::new(Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(place),
                    })),
                }))),
            });
        }
        let init = self.lower_value(initializer)?;
        if persistent {
            let emitted =
                self.dependencies.compound_literals.iter().any(
                    |item| matches!(item, Item::Static { name: emitted, .. } if *emitted == name),
                );
            if emitted {
                return Ok(slot);
            }
            let init = match wrapper {
                Some(wrapper) => super::globals::align_wrap(wrapper, init),
                None => init,
            };
            self.dependencies.compound_literals.push(Item::Static {
                comments: Vec::new(),
                attrs: matches!(storage, ir::StorageDuration::Thread)
                    .then_some(rust::Attr::ThreadLocal)
                    .into_iter()
                    .collect(),
                vis: rust::Visibility::Private,
                mutable: true,
                name,
                ty,
                init,
            });
            return Ok(slot);
        }
        self.hoisted.push(Stmt::local(
            rust::LocalOrigin::Synthetic,
            name,
            true,
            Some(ty),
            Some(zeroed()),
        ));
        Ok(Expr::Unary {
            op: rust::UnaryOp::Deref(rust::Pointee::Raw),
            expr: Box::new(Expr::Block(Box::new(rust::Block {
                stmts: vec![Stmt::Assign {
                    target: slot.clone(),
                    value: init,
                }],
                tail: Some(Box::new(Expr::AddrOf {
                    mutable: true,
                    expr: Box::new(slot),
                })),
            }))),
        })
    }
}
