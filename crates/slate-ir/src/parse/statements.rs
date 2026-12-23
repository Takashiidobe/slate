use super::Parser;
use super::cursor::Result;
use super::span;
use crate::ast::Span;
use crate::{Access, Evaluation, Number, Statement};
use num_bigint::{BigInt, BigUint};

const UNSUPPORTED_STATEMENTS: &[&str] = &[
    "asm",
    "omp_parallel",
    "omp_for",
    "seh_try",
    "macro_body",
    "nested_fn",
    "block_fn",
    "comment",
];

impl Parser<'_> {
    pub(super) fn body(&mut self, indent: usize) -> Result<Vec<Span<Statement>>> {
        let mut statements = Vec::new();
        loop {
            self.cur.skip_blank_lines();
            match self.cur.line_indent() {
                Some(found) if found == indent && !self.cur.line_at(indent, "yield ") => {
                    statements.push(self.statement(indent)?);
                }
                Some(found) if found > indent => {
                    return Err(self.cur.error(format!(
                        "expected a line indented {indent} spaces, found {found}"
                    )));
                }
                _ => return Ok(statements),
            }
        }
    }

    fn header_end(&mut self) -> Result<()> {
        self.skip_metadata()?;
        self.cur.newline()
    }

    fn section(&mut self, indent: usize, name: &str) -> Result<()> {
        self.cur.indent(indent)?;
        self.cur.expect(name)?;
        self.cur.expect(":")
    }

    fn evaluation(&mut self, indent: usize) -> Result<Evaluation> {
        if !self.cur.eat("{") {
            return Ok(self.value()?.into());
        }
        self.cur.newline()?;
        let statements = self.body(indent + 4)?;
        self.cur.indent(indent + 4)?;
        self.cur.expect_word("yield")?;
        let value = self.value()?;
        self.cur.expect(";")?;
        self.cur.newline()?;
        self.cur.indent(indent)?;
        self.cur.expect("}")?;
        Ok(Evaluation { statements, value })
    }

    fn optional_evaluation(&mut self, indent: usize) -> Result<Option<Evaluation>> {
        if self.cur.eat_word("omitted") {
            Ok(None)
        } else {
            self.evaluation(indent).map(Some)
        }
    }

    fn init_section(&mut self, indent: usize) -> Result<Vec<Span<Statement>>> {
        if !self.cur.line_at(indent + 4, "init:") {
            return Ok(Vec::new());
        }
        self.section(indent + 4, "init")?;
        self.cur.newline()?;
        self.body(indent + 8)
    }

    fn folded_number(&mut self) -> Result<Option<Number>> {
        if !self.cur.eat("[folded=") {
            return Ok(None);
        }
        let text = self.cur.until(&[']']).trim();
        let number = if text.starts_with('-') {
            Number::SignedInteger(
                text.parse::<BigInt>()
                    .map_err(|_| self.cur.error("bad folded value"))?,
            )
        } else {
            Number::Integer(
                text.parse::<BigUint>()
                    .map_err(|_| self.cur.error("bad folded value"))?,
            )
        };
        self.cur.expect("]")?;
        Ok(Some(number))
    }

    fn braced_body(&mut self, indent: usize) -> Result<Vec<Span<Statement>>> {
        self.header_end()?;
        let body = self.body(indent + 4)?;
        self.cur.indent(indent)?;
        self.cur.expect("}")?;
        self.cur.newline()?;
        Ok(body)
    }

    fn statement(&mut self, indent: usize) -> Result<Span<Statement>> {
        let outer = self.statement_sequencing.len();
        let mut statement = self.statement_core(indent)?;
        statement.sequencing = self.statement_sequencing.drain(outer..).next();
        Ok(statement)
    }

    fn statement_core(&mut self, indent: usize) -> Result<Span<Statement>> {
        self.cur.indent(indent)?;
        let start = self.cur.pos();
        if self.cur.eat(";") {
            self.cur.newline()?;
            return Ok(span(Statement::Null));
        }
        if self.cur.eat("{") {
            return Ok(span(Statement::Block(self.braced_body(indent)?)));
        }
        let word = self.cur.word()?;
        if UNSUPPORTED_STATEMENTS.contains(&word) {
            self.cur.reset(start);
            return Err(self.cur.unsupported(format!("statement `{word}`")));
        }
        let statement = match word {
            "let" => {
                let save = self.cur.pos();
                let id = self.binding()?;
                if self.cur.eat(":") {
                    let ty = self.ty()?;
                    self.cur.expect("[synthetic")?;
                    let unsequenced = self.cur.eat(", unsequenced");
                    self.cur.expect("]")?;
                    self.bind(id, ty.clone(), Access::default());
                    let initializer = if self.cur.eat("=") {
                        Some(self.value()?)
                    } else {
                        None
                    };
                    Statement::Temporary {
                        id,
                        ty,
                        initializer,
                        unsequenced,
                    }
                } else {
                    self.cur.reset(save);
                    Statement::Let(self.variable()?)
                }
            }
            "write" => {
                let ty = self.type_argument()?;
                let mut access = self.access()?;
                let unsequenced = self.cur.eat(", unsequenced");
                let ordering = self.ordering(&mut access)?;
                self.cur.expect(">")?;
                self.cur.expect("(")?;
                let place = self.place(Some((ty, access)))?;
                self.cur.expect(",")?;
                let value = self.value()?;
                self.cur.expect(")")?;
                Statement::Write {
                    place,
                    value,
                    ordering,
                    unsequenced,
                }
            }
            "fence" => {
                let (ordering, scope) = self.fence()?;
                Statement::Fence { ordering, scope }
            }
            "assert" | "debug_assert" => {
                let (condition, message) = self.assert_arguments()?;
                Statement::Assert {
                    condition,
                    message,
                    debug_only: word == "debug_assert",
                }
            }
            "return" => {
                if self.cur.peek(";") || self.cur.peek("[") {
                    Statement::Return(None)
                } else {
                    Statement::Return(Some(self.value()?))
                }
            }
            "break" => Statement::Break(self.binding()?),
            "continue" => Statement::Continue(self.binding()?),
            "seh_leave" => Statement::SehLeave(self.binding()?),
            "goto" => {
                if self.cur.eat("*") {
                    Statement::ComputedGoto(self.value()?)
                } else {
                    Statement::Goto(self.binding()?)
                }
            }
            "if" => {
                let condition = self.value()?;
                let folded = if self.cur.eat("[folded=") {
                    let folded = self.cur.boolean()?;
                    self.cur.expect("]")?;
                    Some(folded)
                } else {
                    None
                };
                self.header_end()?;
                let init = self.init_section(indent)?;
                let then_body = self.body(indent + 4)?;
                let else_body =
                    if self.cur.line_at(indent, "else\n") || self.cur.line_at(indent, "else\r\n") {
                        self.cur.indent(indent)?;
                        self.cur.expect_word("else")?;
                        self.cur.newline()?;
                        Some(self.body(indent + 4)?)
                    } else {
                        None
                    };
                return Ok(span(Statement::If {
                    init,
                    condition,
                    then_body,
                    else_body,
                    folded,
                }));
            }
            "while" => {
                let id = self.binding()?;
                let condition = self.evaluation(indent)?;
                self.header_end()?;
                let body = self.body(indent + 4)?;
                return Ok(span(Statement::While {
                    id,
                    condition,
                    body,
                }));
            }
            "do" => {
                let id = self.binding()?;
                self.header_end()?;
                let body = self.body(indent + 4)?;
                self.cur.indent(indent)?;
                self.cur.expect_word("while")?;
                let condition = self.evaluation(indent)?;
                self.cur.expect(";")?;
                self.cur.newline()?;
                return Ok(span(Statement::DoWhile {
                    id,
                    body,
                    condition,
                }));
            }
            "for" => {
                let id = self.binding()?;
                self.header_end()?;
                self.section(indent + 4, "init")?;
                self.cur.newline()?;
                let init = self.body(indent + 8)?;
                self.section(indent + 4, "condition")?;
                let condition = self.optional_evaluation(indent + 4)?;
                self.cur.newline()?;
                self.section(indent + 4, "increment")?;
                let increment = self.optional_evaluation(indent + 4)?;
                self.cur.newline()?;
                self.section(indent + 4, "body")?;
                self.cur.newline()?;
                let body = self.body(indent + 8)?;
                return Ok(span(Statement::For {
                    id,
                    init,
                    condition,
                    increment,
                    body,
                }));
            }
            "switch" => {
                let id = self.binding()?;
                let discriminant = self.value()?;
                let folded = self.folded_number()?;
                self.header_end()?;
                let init = self.init_section(indent)?;
                let body = self.body(indent + 4)?;
                return Ok(span(Statement::Switch {
                    id,
                    init,
                    discriminant,
                    body,
                    folded,
                }));
            }
            "case" => {
                let switch = self.binding()?;
                let start = self.value()?;
                let end = if self.cur.eat("...") {
                    Some(self.value()?)
                } else {
                    None
                };
                self.cur.expect(":")?;
                self.header_end()?;
                let body = self.body(indent + 4)?;
                return Ok(span(Statement::Case {
                    switch,
                    start,
                    end,
                    body,
                }));
            }
            "default" => {
                let switch = self.binding()?;
                self.cur.expect(":")?;
                self.header_end()?;
                let body = self.body(indent + 4)?;
                return Ok(span(Statement::Default { switch, body }));
            }
            "label" => {
                let id = self.binding()?;
                let name = self.cur.until(&[':', '\n']).trim().to_owned();
                self.cur.expect(":")?;
                self.header_end()?;
                let body = self.body(indent + 4)?;
                self.bind(id, crate::Type::Void, Access::default());
                return Ok(span(Statement::Label { id, name, body }));
            }
            "defer" => {
                self.cur.expect("{")?;
                return Ok(span(Statement::Defer(self.braced_body(indent)?)));
            }
            "block" => {
                let id = self.binding()?;
                self.cur.expect("{")?;
                let body = self.braced_body(indent)?;
                return Ok(span(Statement::LabeledBlock { id, body }));
            }
            _ => {
                self.cur.reset(start);
                Statement::Expression(self.value()?)
            }
        };
        self.statement_end()?;
        Ok(span(statement))
    }
}
