use crate::def_use::DefUse;
use foldhash::{HashMap, HashSet};
use slate_parser::ast::{MacroExpansionId, NodeId, Span};
use slate_parser::ir::{
    BindingId, Function, MacroValues, PlaceKind, Statement, Type, Value, ValueKind, Visitor,
    walk_function_body_with_macros,
};

use super::PassContext;
use super::truth_canonicalize::invert_emptied_then;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let Some(body) = &mut function.body else {
        return;
    };
    let def_use = DefUse::of(body);
    let mut scan = Candidates::default();
    walk_function_body_with_macros(body, &cx.module.macro_values, &mut scan);
    let dead: HashSet<BindingId> = scan
        .temporaries
        .iter()
        .copied()
        .filter(|id| {
            !cx.captured.contains(id)
                && def_use.only_writes(*id, scan.writes.get(id).copied().unwrap_or(0))
        })
        .collect();
    if dead.is_empty() {
        return;
    }
    let mut discard = Discard {
        temporaries: &scan.temporaries,
        dead: &dead,
        macro_values: &cx.module.macro_values,
        empty_then: Vec::new(),
        bindings: Vec::new(),
        nodes: Vec::new(),
        depth: 0,
    };
    walk_function_body_with_macros(body, &cx.module.macro_values, &mut discard);
    let Discard {
        bindings, nodes, ..
    } = discard;
    for binding in bindings {
        cx.module.c_types.bindings.remove(&binding);
    }
    cx.retire(nodes);
}

fn direct_write(statement: &Statement) -> Option<BindingId> {
    let Statement::Write {
        place,
        value,
        ordering: None,
        unsequenced: false,
    } = statement
    else {
        return None;
    };
    match place.kind {
        PlaceKind::Binding(id) if place.access.is_plain() && place.ty == value.ty => Some(id),
        _ => None,
    }
}

#[derive(Default)]
struct Candidates {
    temporaries: HashSet<BindingId>,
    writes: HashMap<BindingId, usize>,
    depth: usize,
}

impl Visitor for Candidates {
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

    fn statement(&mut self, statement: &Statement) {
        if self.depth != 0 {
            return;
        }
        if let Statement::Temporary {
            id,
            ty: Type::Bool | Type::Numeric(_) | Type::Pointer { .. } | Type::Vector { .. },
            unsequenced: false,
            ..
        } = statement
        {
            self.temporaries.insert(*id);
        } else if let Some(id) = direct_write(statement) {
            *self.writes.entry(id).or_default() += 1;
        }
    }
}

struct Discard<'a> {
    temporaries: &'a HashSet<BindingId>,
    dead: &'a HashSet<BindingId>,
    macro_values: &'a MacroValues,
    empty_then: Vec<bool>,
    bindings: Vec<BindingId>,
    nodes: Vec<NodeId>,
    depth: usize,
}

impl Discard<'_> {
    fn generated(&self, value: &Value) -> bool {
        !self.macro_values.contains_key(&value.node.id)
            && match &value.node.value {
                ValueKind::Constant(_) => true,
                ValueKind::Read {
                    place,
                    ordering: None,
                } => {
                    place.access.is_plain()
                        && matches!(place.kind, PlaceKind::Binding(id) if self.temporaries.contains(&id))
                }
                ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
                    self.generated(operand)
                }
                ValueKind::Compare {
                    left,
                    right,
                    exceptions: None,
                    ..
                } => self.generated(left) && self.generated(right),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "any other value may come from the source and is kept"
                )]
                _ => false,
            }
    }
}

impl Visitor for Discard<'_> {
    fn statement(&mut self, statement: &Statement) {
        if let Statement::If { then_body, .. } = statement {
            self.empty_then.push(then_body.is_empty());
        }
    }

    fn rewrite_statement(&mut self, statement: &mut Statement) {
        if !matches!(statement, Statement::If { .. }) {
            return;
        }
        let was_empty = self.empty_then.pop().unwrap_or(true);
        if self.depth == 0 && !was_empty {
            invert_emptied_then(statement, self.macro_values);
        }
        if self.depth == 0
            && let Statement::If { else_body, .. } = statement
            && else_body.as_ref().is_some_and(Vec::is_empty)
        {
            *else_body = None;
        }
    }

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

    fn rewrite_statement_list(&mut self, body: &mut Vec<Span<Statement>>) {
        if self.depth != 0 {
            return;
        }
        body.retain_mut(|statement| {
            if let Statement::Temporary {
                id, initializer, ..
            } = &mut statement.value
                && self.dead.contains(id)
            {
                self.bindings.push(*id);
                self.nodes.push(statement.id);
                match initializer.take() {
                    Some(value) if !self.generated(&value) => {
                        statement.value = Statement::Expression(value);
                    }
                    Some(_) | None => return false,
                }
            } else if direct_write(&statement.value).is_some_and(|id| self.dead.contains(&id))
                && let Statement::Write { value, .. } =
                    std::mem::replace(&mut statement.value, Statement::Null)
            {
                if self.generated(&value) {
                    self.nodes.push(statement.id);
                    return false;
                }
                statement.value = Statement::Expression(value);
            }
            true
        });
    }
}
