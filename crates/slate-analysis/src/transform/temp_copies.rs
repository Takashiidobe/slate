use super::PassContext;
use crate::def_use::DefUse;
use foldhash::{HashMap, HashSet};
use slate_parser::ast::{MacroExpansionId, NodeId, Span};
use slate_parser::ir::*;

const MAX_DISTANCE: usize = 32;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let Some(body) = &mut function.body else {
        return;
    };
    let parameters: HashSet<BindingId> = match &function.parameters {
        Parameters::Prototype { fixed, .. } => fixed
            .iter()
            .map(|parameter| &parameter.value)
            .filter(|parameter| parameter.access.is_plain() && !cx.captured.contains(&parameter.id))
            .map(|parameter| parameter.id)
            .collect(),
        Parameters::Unprototyped => HashSet::default(),
    };
    while forward(body, &parameters, cx) {}
}

fn forward(
    body: &mut Vec<Span<Statement>>,
    parameters: &HashSet<BindingId>,
    cx: &mut PassContext,
) -> bool {
    let def_use = DefUse::of(body);
    let macro_values = &cx.module.macro_values;
    let mut scan = Scan {
        macro_values,
        candidates: HashMap::default(),
        locals: HashSet::default(),
        in_macro: HashSet::default(),
        depth: 0,
    };
    walk_function_body_with_macros(body, macro_values, &mut scan);
    let Scan {
        mut candidates,
        locals,
        in_macro,
        ..
    } = scan;
    candidates.retain(|copy, _| {
        !in_macro.contains(copy) && !cx.captured.contains(copy) && def_use.only_read(*copy)
    });
    if candidates.is_empty() {
        return false;
    }
    let mut select = Select {
        candidates: &candidates,
        parameters,
        locals: &locals,
        captured: cx.captured,
        def_use: &def_use,
        copies: HashMap::default(),
        sources: HashSet::default(),
    };
    walk_function_body(body, &mut select);
    let copies = select.copies;
    if copies.is_empty() {
        return false;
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
    true
}

struct Select<'a> {
    candidates: &'a HashMap<BindingId, BindingId>,
    parameters: &'a HashSet<BindingId>,
    locals: &'a HashSet<BindingId>,
    captured: &'a HashSet<BindingId>,
    def_use: &'a DefUse,
    copies: HashMap<BindingId, BindingId>,
    sources: HashSet<BindingId>,
}

impl Select<'_> {
    fn stable(&self, copy: BindingId, source: BindingId, following: &[Span<Statement>]) -> bool {
        if self.parameters.contains(&source) && self.def_use.never_changes(source) {
            return true;
        }
        if !self.parameters.contains(&source) && !self.locals.contains(&source)
            || self.captured.contains(&source)
            || !self.def_use.private(source)
        {
            return false;
        }
        let mut pending = self.def_use.reads(copy);
        for statement in following.iter().take(MAX_DISTANCE) {
            let uses = DefUse::of(std::slice::from_ref(statement));
            if !uses.never_changes(source) || !uses.whole_body_structured() {
                return false;
            }
            pending = pending.saturating_sub(uses.reads(copy));
            if pending == 0 {
                return true;
            }
        }
        false
    }
}

impl Visitor for Select<'_> {
    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        for (index, statement) in body.iter().enumerate() {
            let Some((copy, ..)) = copied_place(&statement.value) else {
                continue;
            };
            if let Some(&source) = self.candidates.get(&copy)
                && !self.copies.contains_key(&source)
                && !self.sources.contains(&copy)
                && self.stable(copy, source, &body[index + 1..])
            {
                self.copies.insert(copy, source);
                self.sources.insert(source);
            }
        }
    }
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
    candidates: HashMap<BindingId, BindingId>,
    locals: HashSet<BindingId>,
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
        if let Statement::Let(variable) = statement
            && variable.storage == StorageDuration::Automatic
            && variable.access.is_plain()
            && !variable.byref
        {
            self.locals.insert(variable.id);
        } else if let Statement::Temporary { id, .. } = statement {
            self.locals.insert(*id);
        }
        if self.depth == 0
            && let Some((copy, value, place, source)) = copied_place(statement)
            && !self.macro_values.contains_key(&value.node.id)
            && !self.macro_values.contains_key(&place.id)
        {
            self.candidates.insert(copy, source);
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
