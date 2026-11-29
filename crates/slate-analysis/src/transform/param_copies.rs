use super::PassContext;
use crate::def_use::DefUse;
use foldhash::{HashMap, HashSet};
use slate_parser::ast::{MacroExpansionId, NodeId, Span};
use slate_parser::ir::*;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let Some(body) = &mut function.body else {
        return;
    };
    let Parameters::Prototype { fixed, .. } = &function.parameters else {
        return;
    };
    let def_use = DefUse::of(body);
    let parameters: HashSet<BindingId> = fixed
        .iter()
        .map(|parameter| &parameter.value)
        .filter(|parameter| {
            parameter.access.is_plain()
                && !cx.captured.contains(&parameter.id)
                && def_use.never_changes(parameter.id)
        })
        .map(|parameter| parameter.id)
        .collect();
    if parameters.is_empty() {
        return;
    }
    let macro_values = &cx.module.macro_values;
    let mut scan = Scan {
        macro_values,
        parameters: &parameters,
        copies: HashMap::default(),
        in_macro: HashSet::default(),
        depth: 0,
    };
    walk_function_body_with_macros(body, macro_values, &mut scan);
    let Scan {
        mut copies,
        in_macro,
        ..
    } = scan;
    copies.retain(|copy, _| {
        !in_macro.contains(copy) && !cx.captured.contains(copy) && def_use.only_read(*copy)
    });
    if copies.is_empty() {
        return;
    }
    let mut replace = Replace {
        copies: &copies,
        retired: Vec::new(),
    };
    walk_function_body(body, &mut replace);
    let retired = replace.retired;
    for copy in copies.keys() {
        cx.module.c_types.bindings.remove(copy);
    }
    cx.retire(retired);
}

fn copied_place(statement: &Statement) -> Option<(BindingId, &Value, &Place, BindingId)> {
    let Statement::Temporary {
        id,
        ty,
        initializer: Some(value),
        unsequenced: false,
    } = statement
    else {
        return None;
    };
    let ValueKind::Read {
        place,
        ordering: None,
    } = &value.node.value
    else {
        return None;
    };
    let PlaceKind::Binding(source) = place.kind else {
        return None;
    };
    (place.access.is_plain() && value.ty == *ty && place.ty == *ty)
        .then_some((*id, value, place, source))
}

struct Scan<'a> {
    macro_values: &'a MacroValues,
    parameters: &'a HashSet<BindingId>,
    copies: HashMap<BindingId, BindingId>,
    in_macro: HashSet<BindingId>,
    depth: usize,
}

impl Visitor for Scan<'_> {
    fn enter_expansion(&mut self, _: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _: MacroExpansionId) {
        self.depth -= 1;
    }

    fn enter_value_hole(&mut self, expansion: MacroExpansionId) {
        self.enter_expansion(expansion);
    }

    fn leave_value_hole(&mut self, expansion: MacroExpansionId) {
        self.leave_expansion(expansion);
    }

    fn enter_place_hole(&mut self, expansion: MacroExpansionId, _: &Place) {
        self.enter_expansion(expansion);
    }

    fn leave_place_hole(&mut self, expansion: MacroExpansionId) {
        self.leave_expansion(expansion);
    }

    fn statement(&mut self, statement: &Statement) {
        if self.depth == 0
            && let Some((copy, value, place, source)) = copied_place(statement)
            && self.parameters.contains(&source)
            && !self.macro_values.contains_key(&value.node.id)
            && !self.macro_values.contains_key(&place.id)
        {
            self.copies.insert(copy, source);
        }
    }

    fn binding(&mut self, binding: BindingId) {
        if self.depth != 0 {
            self.in_macro.insert(binding);
        }
    }
}

struct Replace<'a> {
    copies: &'a HashMap<BindingId, BindingId>,
    retired: Vec<NodeId>,
}

impl Visitor for Replace<'_> {
    fn rewrite_place(&mut self, place: &mut Place) {
        if let PlaceKind::Binding(binding) = &mut place.kind
            && let Some(source) = self.copies.get(binding)
        {
            *binding = *source;
        }
    }

    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        body.retain(|statement| {
            let Some((copy, value, place, _)) = copied_place(&statement.value) else {
                return true;
            };
            if !self.copies.contains_key(&copy) {
                return true;
            }
            self.retired.extend([statement.id, value.node.id, place.id]);
            false
        });
    }
}
