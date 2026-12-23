use slate_analysis::{
    PrintStream, PrintfFormat, PrintfInteger, PrintfPiece, PrintfRadix, RustPrinting,
};
use slate_ir::target_info::TargetOs;
use slate_parser::ast::NodeId;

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
            .skip(plan.first_argument)
            .map(|argument| self.lower_call_argument(argument, true))
            .collect::<Result<Vec<_>>>();
        let mut lowered = std::mem::replace(&mut self.pending, outer);
        let values = values.map_err(|error| error.used_at(Site::of(statement)))?;
        let integers = plan.pieces.iter().filter_map(|piece| match piece {
            PrintfPiece::Integer(integer) => Some(integer),
            PrintfPiece::Literal(_) => None,
        });
        let arguments = &arguments[plan.first_argument..];
        let mut printed = Vec::with_capacity(values.len());
        for (index, (value, integer)) in values.into_iter().zip(integers).enumerate() {
            printed.push(match integer.cast {
                Some(ty) => Expr::cast(value, self.lower_type(&ir::Type::Numeric(ty))?),
                None if borrows_place(&value)
                    && self.read_may_change(&arguments[index], &arguments[index + 1..]) =>
                {
                    Expr::Block(Box::new(rust::Block {
                        stmts: Vec::new(),
                        tail: Some(Box::new(value)),
                    }))
                }
                None => value,
            });
        }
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

fn print_macro(plan: &PrintfFormat, values: Vec<Expr>) -> Stmt {
    let mut format = String::new();
    for piece in &plan.pieces {
        match piece {
            PrintfPiece::Literal(literal) => push_literal(&mut format, literal),
            PrintfPiece::Integer(integer) => push_integer(&mut format, integer),
        }
    }
    let line = format.ends_with('\n');
    if line {
        format.pop();
    }
    let name = match (plan.stream, line) {
        (PrintStream::Stdout, true) => "println",
        (PrintStream::Stdout, false) => "print",
        (PrintStream::Stderr, true) => "eprintln",
        (PrintStream::Stderr, false) => "eprint",
    };
    Stmt::Expr(Expr::Macro {
        name: name.into(),
        args: (!format.is_empty())
            .then_some(Expr::Str(format))
            .into_iter()
            .chain(values)
            .collect(),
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
