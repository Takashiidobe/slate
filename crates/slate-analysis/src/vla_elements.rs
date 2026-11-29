use crate::counted_loops::{for_each_let, plain_local};
use foldhash::{HashMap, HashMapExt, HashSet};
use slate_parser::ast::MacroExpansionId;
use slate_parser::ir::*;

fn primitive(ty: &Type) -> bool {
    match ty {
        Type::Numeric(NumericType::Integer {
            width,
            bit_precise: false,
            ..
        }) => matches!(width, 8 | 16 | 32 | 64),
        Type::Numeric(NumericType::Float(float)) => {
            matches!(float, FloatType::F32 | FloatType::F64)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only standard integers and binary floats are stored as Rust primitives"
        )]
        _ => false,
    }
}

fn candidate(variable: &Variable) -> bool {
    plain_local(variable)
        && !variable.byref
        && !matches!(variable.auto_init, Some(AutoInit::Pattern(_)))
        && matches!(
            &variable.ty,
            Type::VariableArray {
                element,
                extent: VariableExtent::Captured(_),
            } if primitive(element)
        )
}

pub(crate) fn analyze(
    function: &Function,
    macro_values: &MacroValues,
    out: &mut HashSet<BindingId>,
) {
    let Some(body) = &function.body else {
        return;
    };
    let mut candidates = HashSet::default();
    for_each_let(body, &mut |variable| {
        if candidate(variable) {
            candidates.insert(variable.id);
        }
    });
    if candidates.is_empty() {
        return;
    }
    let mut uses = Uses {
        macro_values,
        candidates: &candidates,
        depth: 0,
        mentions: HashMap::new(),
        elements: HashMap::new(),
    };
    walk_function_body_with_macros(&mut body.clone(), macro_values, &mut uses);
    let Uses {
        mentions, elements, ..
    } = uses;
    out.extend(
        candidates
            .into_iter()
            .filter(|binding| mentions.get(binding) == elements.get(binding)),
    );
}

pub fn vla_element(place: &Place) -> Option<(BindingId, &Value)> {
    let PlaceKind::Deref(pointer) = &place.kind else {
        return None;
    };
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
    let ValueKind::ArrayDecay {
        place: array,
        length: None,
    } = &pointer.node.value
    else {
        return None;
    };
    match (&array.kind, &array.ty) {
        (
            PlaceKind::Binding(id),
            Type::VariableArray {
                element: array_element,
                ..
            },
        ) if **array_element == *element && place.ty == *element && place.access.is_plain() => {
            Some((*id, amount))
        }
        _ => None,
    }
}

fn mentions(value: &Value, binding: BindingId) -> bool {
    struct Mentions {
        binding: BindingId,
        found: bool,
    }
    impl ReadVisitor for Mentions {
        fn binding(&mut self, binding: BindingId) {
            self.found |= binding == self.binding;
        }
    }
    let mut mentions = Mentions {
        binding,
        found: false,
    };
    walk_value_ref(value, &mut mentions);
    mentions.found
}

struct Uses<'a> {
    macro_values: &'a MacroValues,
    candidates: &'a HashSet<BindingId>,
    depth: usize,
    mentions: HashMap<BindingId, usize>,
    elements: HashMap<BindingId, usize>,
}

impl Uses<'_> {
    fn mention(&mut self, binding: BindingId) {
        if self.candidates.contains(&binding) {
            *self.mentions.entry(binding).or_default() += 1;
        }
    }

    fn wrapped(&self, place: &Place) -> bool {
        if self.macro_values.contains_key(&place.id) {
            return true;
        }
        match &place.kind {
            PlaceKind::Deref(value) => self.value_wrapped(value),
            #[expect(
                slate::sensitive_wildcard,
                reason = "an element place is a dereference, and its array is a binding"
            )]
            _ => false,
        }
    }

    fn value_wrapped(&self, value: &Value) -> bool {
        self.macro_values.contains_key(&value.node.id)
            || match &value.node.value {
                ValueKind::PointerOffset { pointer, .. } => self.value_wrapped(pointer),
                ValueKind::ArrayDecay { place, .. } => self.wrapped(place),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "an element address is an offset from a decayed array"
                )]
                _ => false,
            }
    }

    fn access(&mut self, place: &Place, writes: bool) {
        if self.depth == 0
            && !self.wrapped(place)
            && let Some((binding, index)) = vla_element(place)
            && self.candidates.contains(&binding)
            && !(writes && mentions(index, binding))
        {
            *self.elements.entry(binding).or_default() += 1;
        }
    }
}

impl Visitor for Uses<'_> {
    fn enter_expansion(&mut self, _: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _: MacroExpansionId) {
        self.depth -= 1;
    }

    fn binding(&mut self, binding: BindingId) {
        self.mention(binding);
    }

    fn capture(&mut self, binding: BindingId, _: CaptureKind) {
        self.mention(binding);
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Write {
                place,
                ordering: None,
                ..
            } => self.access(place, true),
            Statement::OmpParallel(parallel) => {
                for shared in &parallel.shared {
                    self.mention(shared.binding);
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a plain write and an OpenMP sharing clause name an array outside a value"
            )]
            _ => {}
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        match kind {
            ValueKind::Read {
                place,
                ordering: None,
            } => self.access(place, false),
            ValueKind::Store {
                place,
                ordering: None,
                ..
            }
            | ValueKind::Update {
                place,
                ordering: None,
                ..
            } => self.access(place, true),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only plain element reads, stores and updates are direct accesses"
            )]
            _ => {}
        }
    }
}
