use crate::counted_loops::{CountedLoop, integer_constant, plain_access, plain_local};
use crate::def_use::{Access, DefUse};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use slate_parser::ast::{NodeId, Span};
use slate_parser::ir::*;
use std::ops::Range;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Elements {
    pub array: BindingId,
    pub index: NodeId,
}

pub(crate) struct Inputs<'a> {
    pub function_body: &'a [Span<Statement>],
    pub locals: &'a HashMap<BindingId, &'a Variable>,
    pub def_use: &'a DefUse,
    pub macro_values: &'a MacroValues,
}

pub(crate) fn elements(
    inputs: &Inputs,
    counted: &CountedLoop,
    body: &[Span<Statement>],
    body_range: &Range<u32>,
) -> Option<Elements> {
    if counted.inclusive || integer_constant(&counted.start)? != 0.into() {
        return None;
    }
    let end = integer_constant(&counted.end)?;
    let index_uses: Vec<_> = inputs
        .def_use
        .uses(counted.index)
        .iter()
        .filter(|(position, _)| body_range.contains(position))
        .collect();
    if !matches!(index_uses[..], [(_, Access::Read)]) {
        return None;
    }
    let mut in_body = Mentions::new(Some(counted.index));
    walk_statements_ref(body, &mut in_body);
    let [read] = in_body.index_reads[..] else {
        return None;
    };
    let variable = inputs.locals.get(&read.array)?;
    let Type::Array {
        element,
        length: Some(length),
    } = &variable.ty
    else {
        return None;
    };
    if !plain_local(variable)
        || variable.byref
        || !copied_element(element)
        || end != (*length).into()
        || in_body.mentions.get(&read.array) != Some(&1)
        || read
            .nodes
            .iter()
            .any(|node| inputs.macro_values.contains_key(node))
    {
        return None;
    }
    let mut everywhere = Mentions::new(None);
    walk_statements_ref(inputs.function_body, &mut everywhere);
    (everywhere.mentions.get(&read.array) == everywhere.subscripts.get(&read.array)
        && !everywhere.aliased.contains(&read.array))
    .then_some(Elements {
        array: read.array,
        index: read.nodes[2],
    })
}

fn copied_element(ty: &Type) -> bool {
    matches!(
        ty,
        Type::Bool
            | Type::Numeric(
                NumericType::Integer {
                    bit_precise: false,
                    ..
                } | NumericType::Float(FloatType::F32 | FloatType::F64)
            )
    )
}

#[derive(Clone, Copy)]
struct IndexRead {
    array: BindingId,
    nodes: [NodeId; 3],
}

struct Mentions {
    index: Option<BindingId>,
    mentions: HashMap<BindingId, usize>,
    subscripts: HashMap<BindingId, usize>,
    aliased: HashSet<BindingId>,
    index_reads: Vec<IndexRead>,
}

impl Mentions {
    fn new(index: Option<BindingId>) -> Self {
        Mentions {
            index,
            mentions: HashMap::new(),
            subscripts: HashMap::new(),
            aliased: HashSet::new(),
            index_reads: Vec::new(),
        }
    }
}

fn subscript(place: &Place) -> Option<(BindingId, &Value, &Value)> {
    let PlaceKind::Deref(pointer) = &place.kind else {
        return None;
    };
    let ValueKind::PointerOffset {
        pointer: base,
        amount,
        subtract: false,
        ..
    } = &pointer.node.value
    else {
        return None;
    };
    let ValueKind::ArrayDecay {
        place: Place {
            kind: PlaceKind::Binding(array),
            ..
        },
        length: Some(_),
    } = &base.node.value
    else {
        return None;
    };
    Some((*array, pointer, amount))
}

fn reads_binding(value: &Value, id: BindingId) -> bool {
    match &value.node.value {
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
            reads_binding(operand, id)
        }
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(read),
                    access,
                    ..
                },
            ordering: None,
        } => *read == id && plain_access(access),
        #[expect(
            slate::sensitive_wildcard,
            reason = "an element index is the index read, optionally converted; anything else is not the loop index"
        )]
        _ => false,
    }
}

impl ReadVisitor for Mentions {
    fn statement(&mut self, statement: &Statement) {
        if let Statement::NestedFunction(nested) = statement {
            self.aliased
                .extend(nested.captures.iter().map(|capture| capture.id));
        }
    }

    fn place(&mut self, place: &Place) {
        if let Some((array, _, _)) = subscript(place) {
            *self.subscripts.entry(array).or_default() += 1;
        }
    }

    fn value(&mut self, value: &Value) {
        if let ValueKind::AddressOf(place) = &value.node.value
            && let Some((array, _, _)) = subscript(place)
        {
            self.aliased.insert(array);
        }
        if let Some(index) = self.index
            && let ValueKind::Read {
                place,
                ordering: None,
            } = &value.node.value
            && plain_access(&place.access)
            && let Some((array, pointer, amount)) = subscript(place)
            && reads_binding(amount, index)
        {
            self.index_reads.push(IndexRead {
                array,
                nodes: [value.node.id, pointer.node.id, amount.node.id],
            });
        }
    }

    fn binding(&mut self, binding: BindingId) {
        *self.mentions.entry(binding).or_default() += 1;
    }
}
