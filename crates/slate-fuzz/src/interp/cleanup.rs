use super::memory::Pointer;
use super::{
    BindingId, Flow, Interpreter, JumpStep, Observer, Provenance, Span, Statement, Stop, Val,
    unsupported,
};

type Body = [Span<Statement>];

/// The statements inside `statement` that share the scope around it.
fn same_scope(statement: &Statement) -> &Body {
    match statement {
        Statement::MacroExpansion { body, .. }
        | Statement::Case { body, .. }
        | Statement::Default { body, .. }
        | Statement::Label { body, .. } => body,
        _ => &[],
    }
}

fn declares(statement: &Statement, cleanup: &Statement) -> bool {
    std::ptr::eq(statement, cleanup)
        || same_scope(statement)
            .iter()
            .any(|inner| declares(&inner.value, cleanup))
}

fn declares_from(body: &Body, target: &[JumpStep], cleanup: &Statement) -> bool {
    let Some((&JumpStep::Index(index), rest)) = target.split_first() else {
        return false;
    };
    let Some((first, later)) = body.get(index..).and_then(|body| body.split_first()) else {
        return false;
    };
    let in_first = if rest.is_empty() {
        declares(&first.value, cleanup)
    } else {
        declares_from(same_scope(&first.value), rest, cleanup)
    };
    in_first || later.iter().any(|span| declares(&span.value, cleanup))
}

impl<'m> Interpreter<'m> {
    pub(super) fn enter_scope(&mut self) -> usize {
        self.frame.push_scope();
        self.cleanups.len()
    }

    pub(super) fn leave_scope(
        &mut self,
        scope: usize,
        result: Result<Flow, Stop>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let result = result.and_then(|flow| {
            self.run_cleanups(scope, obs)?;
            Ok(flow)
        });
        self.frame.pop_scope(&mut self.memory);
        result
    }

    pub(super) fn is_declared(&self, id: BindingId) -> bool {
        self.frame
            .locals
            .get(&id)
            .and_then(|alloc| self.memory.get(*alloc))
            .is_some_and(|alloc| alloc.live)
    }

    pub(super) fn register_cleanup(&mut self, statement: &'m Statement) {
        let needed = match statement {
            Statement::Let(variable) => variable.cleanup.is_some(),
            _ => true,
        };
        let registered = |cleanups: &[&Statement]| {
            cleanups
                .iter()
                .any(|cleanup| std::ptr::eq(*cleanup, statement))
        };
        if needed && !registered(&self.cleanups[self.frame.first_cleanup..]) {
            self.cleanups.push(statement);
        }
    }

    pub(super) fn run_cleanups(
        &mut self,
        until: usize,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        while self.cleanups.len() > until {
            if let Some(cleanup) = self.cleanups.pop() {
                self.run_cleanup(cleanup, obs)?;
            }
        }
        Ok(())
    }

    /// A backward jump leaves the scope of what is declared after its target.
    pub(super) fn leave_declarations(
        &mut self,
        body: &'m Body,
        target: &[JumpStep],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        while self.cleanups.len() > self.frame.first_cleanup
            && let Some(&cleanup) = self.cleanups.last()
            && declares_from(body, target, cleanup)
        {
            self.run_cleanups(self.cleanups.len() - 1, obs)?;
        }
        Ok(())
    }

    fn run_cleanup(
        &mut self,
        cleanup: &'m Statement,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        match cleanup {
            Statement::Defer(body) => match self.scoped_block(body, obs)? {
                Flow::Next => Ok(()),
                _ => unsupported("jump out of a deferred statement"),
            },
            Statement::Let(variable) => {
                let Some(function) = variable.cleanup else {
                    return Ok(());
                };
                let Some(&function) = self.functions.get(&function) else {
                    return unsupported(format!("cleanup of {}", variable.name));
                };
                let argument = Val::Ptr(Pointer {
                    prov: Some(Provenance::Alloc(self.lookup_binding(variable.id)?)),
                    offset: 0,
                    width: self.module.target.pointer.size_bytes as u32 * 8,
                });
                self.call(function, vec![argument], &[], obs)?;
                Ok(())
            }
            _ => unsupported("scope exit statement"),
        }
    }
}
