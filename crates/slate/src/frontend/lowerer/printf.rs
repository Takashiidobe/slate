use slate_analysis::PrintfFormat;
use slate_ir::target_info::TargetOs;

use super::*;
use crate::backend::rust_ast::{Ident, LocalOrigin, Path, Unsafe};

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_print(
        &mut self,
        statement: &slate_parser::ast::Span<ir::Statement>,
    ) -> Result<Option<Vec<Stmt>>> {
        let ir::Statement::Expression(call) = &statement.value else {
            return Ok(None);
        };
        let ValueKind::Call { arguments, .. } = &call.node.value else {
            return Ok(None);
        };
        if !self.tables.runtime.has_std() || self.tables.target.os == TargetOs::Windows {
            return Ok(None);
        }
        let Some(plan) = self.tables.facts.printf_format(call.node.id) else {
            return Ok(None);
        };
        let outer = std::mem::take(&mut self.pending);
        let values = arguments
            .iter()
            .skip(1)
            .map(|argument| self.lower_call_argument(argument, true))
            .collect::<Result<Vec<_>>>();
        let mut lowered = std::mem::replace(&mut self.pending, outer);
        let values = values.map_err(|error| error.used_at(Site::of(statement)))?;
        let print = print_macro(plan, values, !self.macro_template_check, &mut lowered);
        let flushed = leaves_stdout_flushed(&print);
        if self.tables.facts.c_stdout_pending() {
            lowered.push(c_stdout_flush_stmt());
        }
        lowered.push(print);
        if !flushed {
            lowered.push(stdout_flush_stmt());
        }
        Ok(Some(lowered))
    }

    pub(super) fn writes_stdout(&self, statement: &ir::Statement) -> bool {
        let (ir::Statement::Expression(value)
        | ir::Statement::Write { value, .. }
        | ir::Statement::Temporary {
            initializer: Some(value),
            ..
        }
        | ir::Statement::Let(ir::Variable {
            initializer: Some(value),
            ..
        })) = statement
        else {
            return false;
        };
        self.tables.runtime.has_std() && self.tables.facts.flushes_stdout(value.node.id)
    }
}

fn path_call(segments: &[&str], args: Vec<Expr>) -> Expr {
    Expr::Call {
        binding: CallBinding::Generated,
        func: Box::new(Expr::Path(Path::new(
            segments.iter().copied().map(Ident::from),
        ))),
        args,
        unsafe_: Unsafe(false),
    }
}

pub(super) fn stdout_flush_stmt() -> Stmt {
    let stdout_ref = Expr::Ref {
        mutable: true,
        expr: Box::new(path_call(&["std", "io", "stdout"], Vec::new())),
    };
    Stmt::local(
        LocalOrigin::Synthetic,
        "_",
        false,
        None,
        Some(path_call(
            &["std", "io", "Write", "flush"],
            vec![stdout_ref],
        )),
    )
}

pub(super) fn c_stdout_flush_stmt() -> Stmt {
    Stmt::Expr(path_call(
        &["slate_support", "__slate_flush_stdout"],
        Vec::new(),
    ))
}

fn contains_mut_borrow(expr: &Expr) -> bool {
    match expr {
        Expr::Ref { mutable: true, .. } => true,
        Expr::Ref { .. } | Expr::AddrOf { .. } => false,
        Expr::Unary { expr, .. } | Expr::Cast { expr, .. } => contains_mut_borrow(expr),
        Expr::Field { base, .. } | Expr::TupleField { base, .. } => contains_mut_borrow(base),
        Expr::Index { base, index } => contains_mut_borrow(base) || contains_mut_borrow(index),
        Expr::Binary { lhs, rhs, .. } => contains_mut_borrow(lhs) || contains_mut_borrow(rhs),
        Expr::Call { func, args, .. } => {
            contains_mut_borrow(func) || args.iter().any(contains_mut_borrow)
        }
        Expr::MethodCall { method, .. } if method.as_str() == "as_mut_ptr" => true,
        Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
            contains_mut_borrow(recv) || args.iter().any(contains_mut_borrow)
        }
        Expr::Block(block) => block.tail.as_deref().is_some_and(contains_mut_borrow),
        _ => false,
    }
}

fn needs_hoist(expr: &Expr) -> bool {
    !matches!(expr, Expr::Ref { .. }) && contains_mut_borrow(expr)
}

fn push_literal(format: &mut String, literal: &str) {
    for c in literal.chars() {
        if matches!(c, '{' | '}') {
            format.push(c);
        }
        format.push(c);
    }
}

fn print_macro(
    plan: &PrintfFormat,
    values: Vec<Expr>,
    hoist: bool,
    hoisted: &mut Vec<Stmt>,
) -> Stmt {
    let (name, text) = match plan.literal.strip_suffix('\n') {
        Some(text) => ("println", text),
        None => ("print", plan.literal.as_str()),
    };
    let mut format = String::new();
    let mut start = 0;
    for &decimal in &plan.decimals {
        push_literal(&mut format, &text[start..decimal]);
        format.push_str("{}");
        start = decimal + 2;
    }
    push_literal(&mut format, &text[start..]);
    let mut macro_args = vec![Expr::Str(format)];
    for (index, arg) in values.into_iter().enumerate() {
        if hoist && needs_hoist(&arg) {
            let name = format!("__slate_printf_arg{index}");
            hoisted.push(Stmt::local(
                LocalOrigin::Synthetic,
                name.clone(),
                false,
                None,
                Some(arg),
            ));
            macro_args.push(Expr::var(Ident::from(name)));
        } else {
            macro_args.push(arg);
        }
    }
    Stmt::Expr(Expr::Macro {
        name: name.into(),
        args: macro_args,
    })
}

fn leaves_stdout_flushed(stmt: &Stmt) -> bool {
    *stmt == stdout_flush_stmt()
        || matches!(stmt, Stmt::Expr(Expr::Macro { name, .. }) if name == "println")
}

pub(super) fn extend_flushed(result: &mut Vec<Stmt>, stmts: Vec<Stmt>) {
    let flush = stdout_flush_stmt();
    for stmt in stmts {
        if stmt == flush && result.last().is_some_and(leaves_stdout_flushed) {
            continue;
        }
        result.push(stmt);
    }
}
