use foldhash::HashMap;
use slate_ir::target_info::TargetInfo;
use slate_ir::*;

pub(super) fn transform(module: &mut Module) {
    let reversed = |definition: &TypeDefinition| {
        matches!(
            &definition.kind,
            TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            } if matches!(layout.reverse_order, Some(ReverseOrder::Members(_)))
        )
    };
    if !module
        .types
        .iter()
        .any(|definition| reversed(&definition.value))
    {
        return;
    }
    let Module {
        types,
        target,
        globals,
        functions,
        c_types,
        ..
    } = module;
    let mut swap = Swap {
        orders: Orders {
            types: types
                .iter()
                .map(|definition| (definition.value.id, &definition.value.kind))
                .collect(),
            target,
        },
        c_types,
    };
    for global in globals {
        if let Some(initializer) = &mut global.value.variable.initializer {
            walk_value(initializer, &mut swap);
        }
    }
    for function in functions {
        if let Some(body) = &mut function.value.body {
            walk_body(body, &mut swap);
        }
    }
    for definition in types {
        if let TypeDefinitionKind::Record {
            layout: Some(layout),
            ..
        } = &mut definition.value.kind
            && let Some(order) = &mut layout.reverse_order
        {
            *order = ReverseOrder::BitFields(order.endian());
        }
    }
}

struct Orders<'a> {
    types: HashMap<TypeId, &'a TypeDefinitionKind>,
    target: &'a TargetInfo,
}

impl Orders<'_> {
    fn resolve<'t>(&'t self, mut ty: &'t Type) -> &'t Type {
        while let Type::Defined(id) = ty
            && let Some(TypeDefinitionKind::Alias(inner)) = self.types.get(id)
        {
            ty = inner;
        }
        ty
    }

    fn reversed_fields(&self, ty: &Type) -> Option<&[slate_parser::ast::Span<Field>]> {
        let Type::Defined(id) = self.resolve(ty) else {
            return None;
        };
        match self.types.get(id) {
            Some(TypeDefinitionKind::Record {
                fields: Some(fields),
                layout: Some(layout),
                ..
            }) if matches!(layout.reverse_order, Some(ReverseOrder::Members(_))) => Some(fields),
            _ => None,
        }
    }

    fn swapped(&self, ty: &Type) -> bool {
        let ty = match self.resolve(ty) {
            Type::Defined(id) => match self.types.get(id) {
                Some(TypeDefinitionKind::Enum {
                    underlying: Some(underlying),
                    ..
                }) => self.resolve(underlying),
                _ => return false,
            },
            ty => ty,
        };
        let element = match ty {
            Type::Complex(component) => Type::Numeric(*component),
            Type::Numeric(_) | Type::Bool | Type::FixedPoint(_) => ty.clone(),
            #[expect(
                slate::sensitive_wildcard,
                reason = "gcc applies the storage order to arithmetic scalars only"
            )]
            _ => return false,
        };
        self.target
            .storage_of(element)
            .is_ok_and(|storage| storage.size_bytes > 1)
    }

    fn place(&self, place: &Place) -> bool {
        self.swapped(&place.ty) && self.member(place)
    }

    fn member(&self, place: &Place) -> bool {
        match &place.kind {
            PlaceKind::Field {
                base, bits: None, ..
            } => self.reversed_fields(&base.ty).is_some(),
            PlaceKind::ComplexPart { base, .. } => self.member(base),
            PlaceKind::Deref(pointer) => self.element(pointer),
            PlaceKind::Index { base, .. } => self.element(base),
            PlaceKind::Field { bits: Some(_), .. }
            | PlaceKind::Binding(_)
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => false,
        }
    }

    fn element(&self, pointer: &Value) -> bool {
        match &pointer.node.value {
            ValueKind::PointerOffset { pointer, .. } => self.element(pointer),
            ValueKind::ArrayDecay { place, .. } => self.member(place),
            _ => false,
        }
    }
}

struct Swap<'a> {
    orders: Orders<'a>,
    c_types: &'a mut CTypeTable,
}

impl Swap<'_> {
    fn stored(&self, value: &mut Value) {
        if is_zero(value) {
            return;
        }
        let kind = std::mem::replace(&mut value.node.value, ValueKind::Void);
        let ty = value.ty.clone();
        let node = value.node.derive(ValueKind::Void);
        let operand = Value {
            ty: ty.clone(),
            node: std::mem::replace(&mut value.node, node).with_value(kind),
        };
        value.node.value = byte_swap(operand);
        value.ty = ty;
    }

    fn loaded(&mut self, value: &mut Value) {
        let kind = std::mem::replace(&mut value.node.value, ValueKind::Void);
        let operand = Value {
            ty: value.ty.clone(),
            node: value.node.derive(kind),
        };
        if let Some(&c) = self.c_types.nodes.get(&value.node.id) {
            self.c_types.nodes.insert(operand.node.id, c);
        }
        value.node.value = byte_swap(operand);
    }

    fn initializer(&self, ty: &Type, value: &mut Value) {
        if self.orders.swapped(ty) {
            self.stored(value);
            return;
        }
        let Type::Array { element, .. } = self.orders.resolve(ty) else {
            return;
        };
        match &mut value.node.value {
            ValueKind::Aggregate { members, .. } => {
                for member in members {
                    self.initializer(element, &mut member.value);
                }
            }
            // gcc leaves these unswapped, which is gcc PR 129277
            ValueKind::CodeUnits(units) if self.orders.swapped(element) => {
                let element = self.orders.resolve(element).clone();
                let wide = self
                    .orders
                    .target
                    .storage_of(element)
                    .is_ok_and(|storage| storage.size_bytes == 4);
                for unit in units {
                    *unit = unit.swap_bytes() >> if wide { 0 } else { 16 };
                }
            }
            _ => {}
        }
    }
}

impl Visitor for Swap<'_> {
    fn rewrite_value(&mut self, value: &mut Value) {
        match &mut value.node.value {
            ValueKind::Read { place, .. } if self.orders.place(place) => self.loaded(value),
            ValueKind::Store {
                place,
                value: stored,
                ..
            } if self.orders.place(place) => {
                self.stored(stored);
                self.loaded(value);
            }
            ValueKind::Update {
                place, computation, ..
            } if self.orders.place(place) => {
                walk_value(
                    computation,
                    &mut OldValues {
                        swap: self,
                        nested: 0,
                    },
                );
                self.stored(computation);
                self.loaded(value);
            }
            ValueKind::Aggregate { members, .. } => {
                let Some(fields) = self.orders.reversed_fields(&value.ty) else {
                    return;
                };
                for member in members {
                    if let AggregateTarget::Field(index) = member.target
                        && let Some(field) = fields.get(index)
                        && field.bit_width.is_none()
                    {
                        self.initializer(&field.ty, &mut member.value);
                    }
                }
            }
            ValueKind::Sequence { left, .. } => discard(left),
            _ => {}
        }
    }

    fn rewrite_statement(&mut self, statement: &mut Statement) {
        match statement {
            Statement::Write { place, value, .. } if self.orders.place(place) => {
                self.stored(value);
            }
            Statement::Expression(value) => discard(value),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only writes store a value and only expression statements discard one"
            )]
            _ => {}
        }
    }
}

struct OldValues<'a, 'b> {
    swap: &'a mut Swap<'b>,
    nested: usize,
}

impl Visitor for OldValues<'_, '_> {
    fn value_kind(&mut self, kind: &ValueKind) {
        if matches!(kind, ValueKind::Update { .. }) {
            self.nested += 1;
        }
    }

    fn rewrite_value(&mut self, value: &mut Value) {
        match &value.node.value {
            ValueKind::Update { .. } => self.nested -= 1,
            ValueKind::OldValue if self.nested == 0 => self.swap.loaded(value),
            _ => {}
        }
    }
}

fn byte_swap(operand: Value) -> ValueKind {
    ValueKind::Unary {
        op: UnaryArithOp::ByteSwap,
        operand: Box::new(operand),
        semantics: ArithSema::Exact,
    }
}

fn is_zero(value: &Value) -> bool {
    match &value.node.value {
        ValueKind::Constant(Number::Integer(magnitude)) => magnitude.bits() == 0,
        ValueKind::Constant(Number::FloatBits(bits)) => *bits == 0,
        _ => false,
    }
}

fn discard(value: &mut Value) {
    if let ValueKind::Unary {
        op: UnaryArithOp::ByteSwap,
        operand,
        ..
    } = &mut value.node.value
        && matches!(
            operand.node.value,
            ValueKind::Store { .. } | ValueKind::Update { .. }
        )
    {
        value.node.value = std::mem::replace(&mut operand.node.value, ValueKind::Void);
    }
}
