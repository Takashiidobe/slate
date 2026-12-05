use super::{
    NULLABLE, NodeKind, OFFSET, Position, Reason, Root, STACK_GROWTH, STACK_RED_ZONE, Sources,
    Walker,
};
use crate::counted_loops::integer_constant;
use crate::heap_ir::{plain_read, read_binding};
use crate::program::ProgramBinding;
use slate_parser::ir::{self, ConversionKind, Place, PlaceKind, Type, Value, ValueKind, Visitor};

struct Effects(bool);

impl Visitor for Effects {
    fn value_kind(&mut self, kind: &ValueKind) {
        self.0 |= matches!(
            kind,
            ValueKind::Call { .. }
                | ValueKind::Store { .. }
                | ValueKind::Update { .. }
                | ValueKind::CompareExchange { .. }
                | ValueKind::Overflow { .. }
                | ValueKind::StatementExpression(_)
                | ValueKind::VaArg { .. }
                | ValueKind::Intrinsic { .. }
        );
    }
}

pub(super) fn has_effects(value: &Value) -> bool {
    let mut effects = Effects(false);
    ir::walk_value(&mut value.clone(), &mut effects);
    effects.0
}

pub(super) fn array_element(value: &Value) -> Option<&Place> {
    let (place, extent, offset) = fixed_array_position(value)?;
    (offset < extent).then_some(place)
}

pub(super) fn part_address(value: &Value) -> bool {
    match &peel_argument(value).node.value {
        ValueKind::AddressOf(place) => {
            matches!(
                place.kind,
                PlaceKind::Field { .. } | PlaceKind::ComplexPart { .. }
            ) || array_element(value).is_some()
        }
        ValueKind::ArrayDecay { place, .. } => matches!(place.kind, PlaceKind::Field { .. }),
        ValueKind::PointerOffset { .. } => array_element(value).is_some(),
        ValueKind::Conditional {
            then_value,
            else_value,
            ..
        } => part_address(then_value) || part_address(else_value),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only fields, complex parts and array elements are borrows of a part of their object"
        )]
        _ => false,
    }
}

pub(super) fn peel_argument(value: &Value) -> &Value {
    match &value.node.value {
        ValueKind::Copy { operand, .. } => peel_argument(operand),
        ValueKind::Convert {
            kind: ConversionKind::PointerCast,
            operand,
            ..
        } if same_pointee(&operand.ty, &value.ty) => peel_argument(operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only copies and same-pointee casts keep an argument's identity"
        )]
        _ => value,
    }
}

pub fn fixed_array_position(value: &Value) -> Option<(&Place, u64, u64)> {
    crate::def_use::deep(|| match &peel_argument(value).node.value {
        ValueKind::ArrayDecay {
            place,
            length: Some(extent),
        } if matches!(place.kind, PlaceKind::Binding(_)) => Some((place, *extent, 0)),
        ValueKind::PointerOffset {
            pointer,
            amount,
            subtract,
            ..
        } if same_pointee(&pointer.ty, &value.ty) => {
            let (place, extent, offset) = fixed_array_position(pointer)?;
            let amount = i128::try_from(integer_constant(amount)?).ok()?;
            let offset = if *subtract {
                i128::from(offset).checked_sub(amount)?
            } else {
                i128::from(offset).checked_add(amount)?
            };
            let offset = u64::try_from(offset).ok()?;
            (offset <= extent).then_some((place, extent, offset))
        }
        ValueKind::AddressOf(place) => {
            let PlaceKind::Deref(pointer) = &place.kind else {
                return None;
            };
            fixed_array_position(pointer)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only fixed array decay and constant element offsets define an array position"
        )]
        _ => None,
    })
}

pub(super) fn pointee(ty: &Type) -> Option<&Type> {
    match ty {
        Type::Pointer {
            pointee, space: _, ..
        } => Some(pointee),
        #[expect(slate::sensitive_wildcard, reason = "only pointers have a pointee")]
        _ => None,
    }
}

pub(super) fn same_pointee(from: &Type, to: &Type) -> bool {
    matches!((from, to), (Type::Pointer { pointee: left, space: _, .. }, Type::Pointer { pointee: right, space: _, .. }) if left == right)
}

impl Walker<'_, '_> {
    pub(super) fn sources(&self, value: &Value) -> Sources {
        let mut out = Sources::default();
        self.collect_sources(value, false, &mut out);
        out
    }

    fn collect_sources(&self, value: &Value, moved: bool, out: &mut Sources) {
        stacker::maybe_grow(STACK_RED_ZONE, STACK_GROWTH, || {
            self.collect_value_sources(value, moved, out)
        })
    }

    fn collect_value_sources(&self, value: &Value, moved: bool, out: &mut Sources) {
        match &value.node.value {
            ValueKind::Read { place, .. } => self.collect_read_sources(place, moved, out),
            ValueKind::Copy { operand, .. } => self.collect_sources(operand, moved, out),
            ValueKind::Convert { kind, operand, .. } => match kind {
                ConversionKind::PointerCast | ConversionKind::AddressSpaceCast => {
                    out.retyped |= !same_pointee(&operand.ty, &value.ty);
                    self.collect_sources(operand, moved, out)
                }
                _ => out.opaque = true,
            },
            ValueKind::PointerOffset { pointer, .. } => self.collect_sources(pointer, true, out),
            ValueKind::Conditional {
                then_value,
                else_value,
                ..
            } => {
                self.collect_sources(then_value, moved, out);
                self.collect_sources(else_value, moved, out);
            }
            ValueKind::Sequence { right, .. } => self.collect_sources(right, moved, out),
            ValueKind::Store { value, .. } => self.collect_sources(value, moved, out),
            ValueKind::StatementExpression(evaluation) => {
                self.collect_sources(&evaluation.value, moved, out)
            }
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                self.collect_address_sources(place, moved, out)
            }
            ValueKind::Null | ValueKind::Constant(_) => out.null = true,
            ValueKind::Call { .. } => match self.result_nodes.get(&value.node.id) {
                Some(&node) => out.roots.push((node, moved)),
                None => out.opaque = true,
            },
            ValueKind::LayoutQuery { .. }
            | ValueKind::LabelAddress(_)
            | ValueKind::Seh(_)
            | ValueKind::Void
            | ValueKind::CodeUnits(_)
            | ValueKind::Aggregate { .. }
            | ValueKind::FunctionDecay { .. }
            | ValueKind::Update { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. }
            | ValueKind::Assert { .. }
            | ValueKind::OldValue
            | ValueKind::PointerDifference { .. }
            | ValueKind::VaArg { .. }
            | ValueKind::Block(_)
            | ValueKind::Capture { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. }
            | ValueKind::Arith { .. }
            | ValueKind::Overflow { .. }
            | ValueKind::Unary { .. }
            | ValueKind::Compare { .. }
            | ValueKind::Logical { .. }
            | ValueKind::FloatClass { .. }
            | ValueKind::Lane { .. }
            | ValueKind::Shuffle { .. }
            | ValueKind::Intrinsic { .. } => out.opaque = true,
        }
    }

    fn collect_read_sources(&self, place: &Place, moved: bool, out: &mut Sources) {
        match &place.kind {
            PlaceKind::Binding(binding) => match self.node(*binding) {
                Some(node) => out.roots.push((node, moved)),
                None => out.opaque = true,
            },
            PlaceKind::Deref(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::ComplexPart { .. }
            | PlaceKind::Field { .. }
            | PlaceKind::Index { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => out.opaque = true,
        }
    }

    pub(super) fn collect_address_sources(&self, place: &Place, moved: bool, out: &mut Sources) {
        match &place.kind {
            PlaceKind::Deref(pointer) => self.collect_sources(pointer, moved, out),
            PlaceKind::Index { base, .. } => self.collect_sources(base, true, out),
            PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Field { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.collect_address_sources(base, true, out),
            PlaceKind::Binding(binding) => {
                out.objects.push(*binding);
                out.opaque = true;
            }
            PlaceKind::CompoundLiteral { .. } | PlaceKind::Temporary { .. } => out.opaque = true,
        }
    }

    pub(super) fn through_macro_argument(&self, value: &Value) -> bool {
        if self.is_macro_argument(value.node.id) {
            return true;
        }
        match &value.node.value {
            ValueKind::Copy { operand, .. }
            | ValueKind::Convert { operand, .. }
            | ValueKind::PointerOffset {
                pointer: operand, ..
            }
            | ValueKind::Sequence { right: operand, .. }
            | ValueKind::Store { value: operand, .. } => self.through_macro_argument(operand),
            ValueKind::Conditional {
                then_value,
                else_value,
                ..
            } => self.through_macro_argument(then_value) || self.through_macro_argument(else_value),
            ValueKind::StatementExpression(evaluation) => {
                self.through_macro_argument(&evaluation.value)
            }
            ValueKind::AddressOf(Place {
                kind: PlaceKind::Deref(pointer) | PlaceKind::Index { base: pointer, .. },
                ..
            }) => self.through_macro_argument(pointer),
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other value has no tracked pointer operand that keeps its identity"
            )]
            _ => false,
        }
    }

    pub(super) fn assign(&mut self, destination: u32, value: &Value) {
        if self.macro_depth > 0 && self.through_macro_argument(value) {
            self.make_raw(destination, Reason::MacroArgument);
        }
        let sources = self.sources(value);
        for (source, moved) in sources.roots {
            if source != destination {
                self.unions.push((destination, source));
                self.copies.push((source, destination));
            }
            if moved {
                self.make_raw(destination, Reason::Moved);
            } else if self.nodes[source as usize].kind == NodeKind::Return
                || (self.nodes[source as usize].kind == NodeKind::Temporary
                    && !self.call_results.contains(&source))
            {
                self.make_raw(destination, Reason::TemporarySource);
            }
        }
        if sources.opaque {
            self.make_raw(destination, Reason::OpaqueValue);
        } else if sources.retyped {
            self.make_raw(destination, Reason::Retyped);
        }
        if sources.null {
            self.flag(destination, NULLABLE);
        }
        for object in sources.objects {
            if self.mutable_statics.contains(&ProgramBinding {
                unit: self.unit,
                binding: object,
            }) {
                self.derived.push((destination, object));
            } else {
                self.leaked.insert(object);
            }
        }
    }

    pub(super) fn element_of(&self, value: &Value) -> Option<u32> {
        let mut value = value;
        while let ValueKind::Copy { operand, .. }
        | ValueKind::Convert {
            kind: ConversionKind::PointerCast,
            operand,
            ..
        } = &value.node.value
            && same_pointee(&operand.ty, &value.ty)
        {
            value = operand;
        }
        let pointer = match &value.node.value {
            ValueKind::AddressOf(Place {
                kind: PlaceKind::Deref(pointer),
                ..
            }) => match &pointer.node.value {
                ValueKind::PointerOffset {
                    pointer,
                    subtract: false,
                    ..
                } => pointer,
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "only an offset element of a binding is a derived borrow"
                )]
                _ => return None,
            },
            ValueKind::AddressOf(Place {
                kind: PlaceKind::Index { base, .. },
                ..
            }) => base,
            ValueKind::PointerOffset {
                pointer,
                subtract: false,
                ..
            } => pointer,
            #[expect(
                slate::sensitive_wildcard,
                reason = "only an offset element of a binding is a derived borrow"
            )]
            _ => return None,
        };
        self.node(read_binding(pointer)?)
    }

    pub(super) fn projection(&self, pointer: &Value) -> u64 {
        match &pointer.node.value {
            ValueKind::Copy { operand, .. }
            | ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand,
                ..
            } => self.projection(operand),
            ValueKind::AddressOf(place) | ValueKind::ArrayDecay { place, .. } => {
                self.place_projection(place)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only addresses of fields have a constant distance from their pointer; offsets are marked OFFSET"
            )]
            _ => 0,
        }
    }

    fn place_projection(&self, place: &Place) -> u64 {
        match &place.kind {
            PlaceKind::Deref(pointer) => self.projection(pointer),
            PlaceKind::Field { base, index, .. } => self
                .program
                .field_offset(self.unit, &base.ty, *index)
                .map_or(u64::MAX, |offset| {
                    self.place_projection(base).saturating_add(offset)
                }),
            PlaceKind::ComplexPart { base, .. } => self.place_projection(base),
            PlaceKind::Binding(_)
            | PlaceKind::Index { .. }
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => 0,
        }
    }

    pub(super) fn position(&self, value: &Value) -> Option<Position> {
        let value = peel_argument(value);
        match &value.node.value {
            ValueKind::Read { .. } => Some(Position {
                root: Root::Node(self.node(plain_read(value)?)?),
                offset: 0,
            }),
            ValueKind::AddressOf(place)
            | ValueKind::ArrayDecay {
                place,
                length: Some(_),
            } => self.place_position(place),
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract: false,
                ..
            } if same_pointee(&pointer.ty, &value.ty)
                && matches!(
                    peel_argument(pointer).node.value,
                    ValueKind::ArrayDecay { .. }
                ) =>
            {
                let size = self.program.size_of(self.unit, pointee(&value.ty)?)?;
                let amount = u64::try_from(integer_constant(amount)?).ok()?;
                self.position(pointer)?.advance(size.checked_mul(amount)?)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only reads, addresses and constant array elements have a constant distance from their root"
            )]
            _ => None,
        }
    }

    fn place_position(&self, place: &Place) -> Option<Position> {
        match &place.kind {
            PlaceKind::Binding(binding) => Some(Position {
                root: Root::Object(*binding),
                offset: 0,
            }),
            PlaceKind::Deref(pointer) => self.position(pointer),
            PlaceKind::Field {
                base,
                index,
                bits: None,
            } if !self.program.is_union(self.unit, &base.ty) => {
                let offset = self.program.field_offset(self.unit, &base.ty, *index)?;
                self.place_position(base)?.advance(offset)
            }
            PlaceKind::Field { .. }
            | PlaceKind::ComplexPart { .. }
            | PlaceKind::Index { .. }
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => None,
        }
    }

    pub(super) fn rebase(&mut self, place: &Place) {
        match &place.kind {
            PlaceKind::Binding(binding) => {
                if let Some(node) = self.node(*binding) {
                    self.make_raw(node, Reason::Rebased);
                    self.flag(node, OFFSET);
                }
            }
            PlaceKind::Deref(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::ComplexPart { .. }
            | PlaceKind::Field { .. }
            | PlaceKind::Index { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => {}
        }
    }
}
