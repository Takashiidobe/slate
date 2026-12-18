use crate::def_use::deep;
use foldhash::HashSet;
use slate_parser::ast::Span;
use slate_parser::ir::{
    AsmPiece, BindingId, Fallthrough, Function, Statement, Visitor, walk_function_body,
    walk_function_value,
};

pub(crate) fn unread_captures(function: &Function) -> Option<HashSet<BindingId>> {
    let (Some(body), Some(Fallthrough::Return(value))) = (&function.body, &function.fallthrough)
    else {
        return None;
    };
    let mut exits = Exits::default();
    walk_function_body(&mut body.clone(), &mut exits);
    if exits.completes(body, true) {
        return None;
    }
    let mut captures = Captures::default();
    walk_function_value(&mut value.clone(), &mut captures);
    Some(captures.0)
}

#[derive(Default)]
struct Captures(HashSet<BindingId>);

impl Visitor for Captures {
    fn binding(&mut self, binding: BindingId) {
        self.0.insert(binding);
    }
}

#[derive(Default)]
struct Exits {
    breaks: HashSet<BindingId>,
    defaults: HashSet<BindingId>,
}

impl Visitor for Exits {
    fn statement(&mut self, statement: &Statement) {
        if let Statement::Break(target) = statement {
            self.breaks.insert(*target);
        } else if let Statement::Default { switch, .. } = statement {
            self.defaults.insert(*switch);
        }
    }
}

impl Exits {
    fn completes(&self, body: &[Span<Statement>], entered: bool) -> bool {
        body.iter().fold(entered, |reached, statement| {
            deep(|| self.statement_completes(&statement.value, reached))
        })
    }

    fn statement_completes(&self, statement: &Statement, reached: bool) -> bool {
        match statement {
            Statement::Return(_)
            | Statement::Break(_)
            | Statement::Continue(_)
            | Statement::Goto(_)
            | Statement::ComputedGoto(_)
            | Statement::Assert {
                condition: None,
                debug_only: false,
                ..
            }
            | Statement::SehLeave(_) => false,
            Statement::Block(body) | Statement::MacroExpansion { body, .. } => {
                self.completes(body, reached)
            }
            Statement::LabeledBlock { id, body } => {
                self.completes(body, reached) || self.breaks.contains(id)
            }
            Statement::Label { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. } => self.completes(body, true),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                let then_completes = self.completes(then_body, reached);
                let else_completes = self.completes(else_body.as_deref().unwrap_or(&[]), reached);
                then_completes || else_completes
            }
            Statement::For {
                id,
                condition: None,
                ..
            } => self.breaks.contains(id),
            Statement::Switch { id, body, .. } => {
                self.completes(body, false)
                    || self.breaks.contains(id)
                    || !self.defaults.contains(id)
            }
            Statement::Asm(asm) => {
                reached
                    || asm
                        .pieces
                        .iter()
                        .any(|piece| matches!(piece, AsmPiece::EntryLabel { .. }))
            }
            Statement::While { .. }
            | Statement::DoWhile { .. }
            | Statement::For {
                condition: Some(_), ..
            }
            | Statement::SehTry { .. }
            | Statement::OmpParallel(_)
            | Statement::OmpFor(_) => true,
            Statement::Comment(_)
            | Statement::Null
            | Statement::Temporary { .. }
            | Statement::Let(_)
            | Statement::Write { .. }
            | Statement::Fence { .. }
            | Statement::Assert { .. }
            | Statement::Expression(_)
            | Statement::Defer(_)
            | Statement::NestedFunction(_) => reached,
        }
    }
}
