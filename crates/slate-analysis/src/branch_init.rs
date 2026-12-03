use crate::counted_loops::{plain_access, plain_local};
use foldhash::HashSet;
use slate_parser::ast::Span;
use slate_parser::ir::{
    BindingId, Function, Place, PlaceKind, ReadVisitor, Statement, Value, ValueKind,
    walk_statements_ref, walk_value_ref,
};

pub(crate) fn analyze(function: &Function, inits: &mut HashSet<BindingId>) {
    let Some(body) = &function.body else {
        return;
    };
    let mut lists = Lists(inits);
    lists.scan(body);
    walk_statements_ref(body, &mut lists);
}

struct Lists<'a>(&'a mut HashSet<BindingId>);

impl Lists<'_> {
    fn scan(&mut self, list: &[Span<Statement>]) {
        for pair in list.windows(2) {
            if let Some(binding) = uninitialized(&pair[0].value)
                && assigned_by_both_branches(binding, &pair[1].value)
            {
                self.0.insert(binding);
            }
        }
    }
}

impl ReadVisitor for Lists<'_> {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::While {
                condition, body, ..
            }
            | Statement::DoWhile {
                condition, body, ..
            } => {
                self.scan(&condition.statements);
                self.scan(body);
            }
            Statement::For {
                init,
                condition,
                increment,
                body,
                ..
            } => {
                self.scan(init);
                for evaluation in condition.iter().chain(increment) {
                    self.scan(&evaluation.statements);
                }
                self.scan(body);
            }
            Statement::MacroExpansion { body, .. }
            | Statement::Block(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => self.scan(body),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                self.scan(then_body);
                if let Some(body) = else_body {
                    self.scan(body);
                }
            }
            Statement::OmpParallel(region) => self.scan(&region.body),
            #[expect(
                slate::sensitive_wildcard,
                reason = "the remaining statements hold no statement list of their own"
            )]
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        if let ValueKind::StatementExpression(evaluation) = &value.node.value {
            self.scan(&evaluation.statements);
        }
    }
}

fn uninitialized(statement: &Statement) -> Option<BindingId> {
    match statement {
        Statement::Temporary {
            id,
            initializer: None,
            ..
        } => Some(*id),
        Statement::Let(variable)
            if variable.initializer.is_none()
                && plain_local(variable)
                && !variable.byref
                && variable.alignment.is_none() =>
        {
            Some(variable.id)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only a declaration without an initializer can take its value from a branch"
        )]
        _ => None,
    }
}

fn assigned_by_both_branches(binding: BindingId, statement: &Statement) -> bool {
    let Statement::If {
        condition,
        then_body,
        else_body: Some(else_body),
        ..
    } = statement
    else {
        return false;
    };
    !value_mentions(condition, binding)
        && closing_write(binding, then_body)
        && closing_write(binding, else_body)
}

fn closing_write(binding: BindingId, body: &[Span<Statement>]) -> bool {
    let Some((last, earlier)) = body.split_last() else {
        return false;
    };
    if let Statement::Block(inner) = &last.value {
        return closing_write(binding, inner) && !statements_mention(earlier, binding);
    }
    let Statement::Write {
        place:
            Place {
                kind: PlaceKind::Binding(target),
                access,
                ..
            },
        value,
        ordering: None,
        ..
    } = &last.value
    else {
        return false;
    };
    *target == binding
        && plain_access(access)
        && !value_mentions(value, binding)
        && !statements_mention(earlier, binding)
}

struct Mentions {
    binding: BindingId,
    found: bool,
}

impl ReadVisitor for Mentions {
    fn binding(&mut self, binding: BindingId) {
        self.found |= binding == self.binding;
    }
}

fn value_mentions(value: &Value, binding: BindingId) -> bool {
    let mut mentions = Mentions {
        binding,
        found: false,
    };
    walk_value_ref(value, &mut mentions);
    mentions.found
}

fn statements_mention(body: &[Span<Statement>], binding: BindingId) -> bool {
    let mut mentions = Mentions {
        binding,
        found: false,
    };
    walk_statements_ref(body, &mut mentions);
    mentions.found
}
