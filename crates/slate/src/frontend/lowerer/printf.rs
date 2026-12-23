use slate_analysis::{
    PrintStream, PrintedText, PrintfFormat, PrintfInteger, PrintfPiece, PrintfRadix, PrintfText,
    RustPrinting,
};
use slate_ir::target_info::TargetOs;
use slate_parser::ast::NodeId;

use super::libc_calls::support_call;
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
        if !self.prints_from_rust() {
            return Ok(None);
        }
        let Some(plan) = self.tables.facts.printf_format(call.node.id) else {
            return Ok(None);
        };
        let outer = std::mem::take(&mut self.pending);
        let printed = self.lower_printed(plan, arguments);
        let mut lowered = std::mem::replace(&mut self.pending, outer);
        let printed = printed.map_err(|error| error.used_at(Site::of(statement)))?;
        let print = print_macro(plan, printed);
        let flushed = plan.stream == PrintStream::Stderr || leaves_stdout_flushed(&print);
        if self.tables.facts.stream_printing().of(plan.stream) == RustPrinting::AfterFlush {
            lowered.push(match plan.stream {
                PrintStream::Stdout => c_stdout_flush_stmt(),
                PrintStream::Stderr => support_flush_stmt("__slate_flush_stderr"),
            });
        }
        lowered.push(print);
        if !flushed {
            lowered.push(stdout_flush_stmt());
        }
        Ok(Some(lowered))
    }

    pub(super) fn prints_from_rust(&self) -> bool {
        self.tables.runtime.has_std() && self.tables.target.os != TargetOs::Windows
    }

    fn lower_printed(&mut self, plan: &PrintfFormat, arguments: &[ir::Value]) -> Result<Vec<Expr>> {
        let conversions = plan
            .pieces
            .iter()
            .filter(|piece| !matches!(piece, PrintfPiece::Literal(_)));
        let mut printed = Vec::with_capacity(plan.arguments.len());
        for (&index, piece) in plan.arguments.iter().zip(conversions) {
            let argument = &arguments[index];
            printed.push(match piece {
                PrintfPiece::Text(text) => self.lower_printed_text(&text.text, argument)?,
                PrintfPiece::Integer(integer) => {
                    let value = self.lower_call_argument(argument, true)?;
                    match integer.cast {
                        Some(ty) => Expr::cast(value, self.lower_type(&ir::Type::Numeric(ty))?),
                        None if borrows_place(&value)
                            && self.read_may_change(argument, &arguments[index + 1..]) =>
                        {
                            Expr::Block(Box::new(rust::Block {
                                stmts: Vec::new(),
                                tail: Some(Box::new(value)),
                            }))
                        }
                        None => value,
                    }
                }
                PrintfPiece::Literal(_) => continue,
            });
        }
        Ok(printed)
    }

    fn lower_printed_text(&mut self, text: &PrintedText, value: &ir::Value) -> Result<Expr> {
        let (then_text, else_text) = match text {
            PrintedText::Constant(text) => return Ok(Expr::Str(text.clone())),
            PrintedText::Named { binding, text } => {
                return Ok(self.printed_string(*binding, text));
            }
            PrintedText::Pointer => {
                let pointer = self.lower_call_argument(value, true)?;
                return Ok(support_call("c_text", vec![pointer], true));
            }
            PrintedText::Byte => {
                let value = self.lower_value(low_byte_operand(value, self.tables.macro_values))?;
                let byte = Expr::cast(value, rust::Type::Prim(Prim::U8));
                return Ok(support_call("c_byte", vec![byte], false));
            }
            PrintedText::Choice(then_text, else_text) => (then_text, else_text),
        };
        self.with_inlined_macros(value.node.id, |lowerer| match &value.node.value {
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => Ok(Expr::If {
                cond: Box::new(lowerer.lower_condition(condition)?),
                then_expr: Box::new(lowerer.lower_printed_text(then_text, then_value)?),
                else_expr: Box::new(lowerer.lower_printed_text(else_text, else_value)?),
            }),
            ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
                lowerer.lower_printed_text(text, operand)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "slate-analysis only plans a choice for a conditional"
            )]
            _ => Err(unsupported_value(value)),
        })
    }

    fn read_may_change(&self, argument: &ir::Value, later: &[ir::Value]) -> bool {
        later.iter().any(may_write)
            && read_object(argument)
                .and_then(|object| self.tables.facts.binding(object))
                .and_then(|facts| facts.mutability.as_ref())
                .is_none_or(|fact| fact.exposed)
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
    support_flush_stmt("__slate_flush_stdout")
}

fn support_flush_stmt(function: &str) -> Stmt {
    Stmt::Expr(path_call(&["slate_support", function], Vec::new()))
}

fn element_array(place: &ir::Place) -> Option<(NodeId, &ir::Place)> {
    let mut pointer = match &place.kind {
        PlaceKind::Index { base, .. } | PlaceKind::Deref(base) => base,
        _ => return None,
    };
    loop {
        pointer = match &pointer.node.value {
            ValueKind::ArrayDecay { place, .. } => return Some((pointer.node.id, place)),
            ValueKind::PointerOffset { pointer, .. } => pointer,
            #[expect(
                slate::sensitive_wildcard,
                reason = "an index through any other pointer does not name its array"
            )]
            _ => return None,
        };
    }
}

fn may_write(value: &ir::Value) -> bool {
    #[derive(Default)]
    struct Writes {
        elements: HashSet<NodeId>,
        found: bool,
    }

    impl ir::ReadVisitor for Writes {
        fn place(&mut self, place: &ir::Place) {
            self.elements
                .extend(element_array(place).map(|(decay, _)| decay));
        }

        fn value(&mut self, value: &ir::Value) {
            self.found |= match &value.node.value {
                ValueKind::Call { .. } | ValueKind::Store { .. } | ValueKind::AddressOf(_) => true,
                ValueKind::ArrayDecay { .. } => !self.elements.contains(&value.node.id),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "other values neither write nor take an address themselves"
                )]
                _ => false,
            };
        }
    }

    let mut writes = Writes::default();
    ir::walk_value_ref(value, &mut writes);
    writes.found
}

fn read_object(value: &ir::Value) -> Option<BindingId> {
    match &value.node.value {
        ValueKind::Read { place, .. } => {
            let mut place = place;
            loop {
                place = match &place.kind {
                    PlaceKind::Field { base, .. } => base,
                    PlaceKind::Index { .. } | PlaceKind::Deref(_) => element_array(place)?.1,
                    _ => return asm::root_object(place),
                };
            }
        }
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
            read_object(operand)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "other values are not read from an object the macro could borrow"
        )]
        _ => None,
    }
}

fn borrows_place(expr: &Expr) -> bool {
    match expr {
        Expr::Var { unsafe_, .. } => !unsafe_.0,
        Expr::Field { base, .. } | Expr::TupleField { base, .. } | Expr::Index { base, .. } => {
            borrows_place(base)
        }
        Expr::Unary {
            op: rust::UnaryOp::Deref(_),
            ..
        } => true,
        _ => false,
    }
}

fn push_literal(format: &mut String, literal: &str) {
    for c in literal.chars() {
        if matches!(c, '{' | '}') {
            format.push(c);
        }
        format.push(c);
    }
}

fn push_integer(format: &mut String, integer: &PrintfInteger) {
    let mut specification = String::new();
    if integer.left && integer.width > 0 {
        specification.push('<');
    }
    if integer.plus {
        specification.push('+');
    }
    if integer.width > 0 {
        if integer.zero {
            specification.push('0');
        }
        specification.push_str(&integer.width.to_string());
    }
    specification.push_str(match integer.radix {
        PrintfRadix::Decimal => "",
        PrintfRadix::LowerHex => "x",
        PrintfRadix::UpperHex => "X",
        PrintfRadix::Octal => "o",
    });
    format.push('{');
    if !specification.is_empty() {
        format.push(':');
        format.push_str(&specification);
    }
    format.push('}');
}

fn low_byte_operand<'v>(value: &'v ir::Value, macro_values: &ir::MacroValues) -> &'v ir::Value {
    match &value.node.value {
        ValueKind::Convert { operand, .. }
            if !macro_values.contains_key(&value.node.id)
                && matches!(
                    operand.ty,
                    ir::Type::Numeric(ir::NumericType::Integer {
                        bit_precise: false,
                        ..
                    })
                ) =>
        {
            low_byte_operand(operand, macro_values)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only integer conversions keep the low byte"
        )]
        _ => value,
    }
}

fn push_text(format: &mut String, text: &PrintfText) {
    let mut specification = String::new();
    if text.width > 0 {
        specification.push(if text.left { '<' } else { '>' });
        specification.push_str(&text.width.to_string());
    }
    if let Some(precision) = text.precision {
        specification.push('.');
        specification.push_str(&precision.to_string());
    }
    format.push('{');
    if !specification.is_empty() {
        format.push(':');
        format.push_str(&specification);
    }
    format.push('}');
}

fn print_macro(plan: &PrintfFormat, values: Vec<Expr>) -> Stmt {
    let mut format = String::new();
    for piece in &plan.pieces {
        match piece {
            PrintfPiece::Literal(literal) => push_literal(&mut format, literal),
            PrintfPiece::Integer(integer) => push_integer(&mut format, integer),
            PrintfPiece::Text(text) => push_text(&mut format, text),
        }
    }
    let line = format.ends_with('\n');
    if line {
        format.pop();
    }
    let name = match (plan.prints_bytes(), plan.stream, line) {
        (false, PrintStream::Stdout, true) => "println",
        (false, PrintStream::Stdout, false) => "print",
        (false, PrintStream::Stderr, true) => "eprintln",
        (false, PrintStream::Stderr, false) => "eprint",
        (true, PrintStream::Stdout, true) => "slate_support::c_println",
        (true, PrintStream::Stdout, false) => "slate_support::c_print",
        (true, PrintStream::Stderr, true) => "slate_support::c_eprintln",
        (true, PrintStream::Stderr, false) => "slate_support::c_eprint",
    };
    Stmt::Expr(Expr::Macro {
        name: name.into(),
        args: (!line || !format.is_empty())
            .then_some(Expr::Str(format))
            .into_iter()
            .chain(values)
            .collect(),
    })
}

fn leaves_stdout_flushed(stmt: &Stmt) -> bool {
    *stmt == stdout_flush_stmt()
        || matches!(
            stmt,
            Stmt::Expr(Expr::Macro { name, .. })
                if matches!(name.as_str(), "println" | "slate_support::c_println")
        )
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
