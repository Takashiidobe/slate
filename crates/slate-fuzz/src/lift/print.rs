use super::c::{
    Attribute, BinaryOp, CType, Declaration, Designator, Expr, Item, Quals, Section, Signature,
    Stmt, UnaryOp,
};

pub fn print(sections: &[Section]) -> String {
    let mut printer = Printer::default();
    for section in sections.iter().filter(|section| !section.is_empty()) {
        if !printer.lines.is_empty() {
            printer.lines.push(String::new());
        }
        for (index, item) in section.iter().enumerate() {
            let spaced = matches!(
                item,
                Item::Record { .. } | Item::Function(_, Some(_)) | Item::Verbatim(_)
            );
            if index > 0 && spaced {
                printer.lines.push(String::new());
            }
            printer.item(item);
        }
    }
    printer.lines.join("\n") + "\n"
}

pub fn declarator(ty: &CType, inner: &str) -> String {
    declare(ty, Quals::default(), inner)
}

fn quals_text(quals: Quals) -> &'static str {
    match (quals.is_const, quals.volatile) {
        (false, false) => "",
        (true, false) => "const ",
        (false, true) => "volatile ",
        (true, true) => "const volatile ",
    }
}

fn declare(ty: &CType, quals: Quals, inner: &str) -> String {
    match ty {
        CType::Qualified(more, base) => declare(base, quals.union(*more), inner),
        CType::Pointer(pointee) => {
            let star = format!("*{}{inner}", quals_text(quals));
            let star = star.trim_end();
            let star = match pointee.unqualified() {
                CType::Array(..) | CType::Function { .. } => format!("({star})"),
                _ => star.to_owned(),
            };
            declare(pointee, Quals::default(), &star)
        }
        CType::Array(element, length) => {
            let length = length.map(|length| length.to_string()).unwrap_or_default();
            declare(element, quals, &format!("{inner}[{length}]"))
        }
        CType::Function {
            returns,
            parameters,
            variadic,
        } => {
            let list = match parameters {
                None => String::new(),
                Some(parameters) if parameters.is_empty() && !variadic => "void".to_owned(),
                Some(parameters) => {
                    let mut list: Vec<String> = parameters
                        .iter()
                        .map(|parameter| declarator(parameter, ""))
                        .collect();
                    if *variadic {
                        list.push("...".to_owned());
                    }
                    list.join(", ")
                }
            };
            declare(returns, Quals::default(), &format!("{inner}({list})"))
        }
        base => {
            let text = format!("{}{}", quals_text(quals), base_name(base));
            if inner.is_empty() {
                text
            } else {
                format!("{text} {inner}")
            }
        }
    }
}

fn base_name(ty: &CType) -> String {
    match ty {
        CType::Void => "void".to_owned(),
        CType::Named(name) | CType::Record(name) => name.clone(),
        CType::BitInt {
            signed: true,
            width,
        } => format!("_BitInt({width})"),
        CType::BitInt {
            signed: false,
            width,
        } => format!("unsigned _BitInt({width})"),
        CType::Union(fields) => {
            let fields: Vec<String> = fields
                .iter()
                .map(|(ty, name)| format!("{}; ", declarator(ty, name)))
                .collect();
            format!("union {{ {}}}", fields.concat())
        }
        CType::Qualified(..) | CType::Pointer(_) | CType::Array(..) | CType::Function { .. } => {
            declarator(ty, "")
        }
    }
}

fn attributes(attributes: &[Attribute]) -> String {
    if attributes.is_empty() {
        return String::new();
    }
    let list: Vec<String> = attributes
        .iter()
        .map(|attribute| match attribute {
            Attribute::Packed => "packed".to_owned(),
            Attribute::Aligned(align) => format!("aligned({align})"),
        })
        .collect();
    format!(" __attribute__(({}))", list.join(", "))
}

const POSTFIX: u8 = 15;
const UNARY: u8 = 14;
const ASSIGNMENT: u8 = 2;

fn binary_precedence(op: BinaryOp) -> u8 {
    match op {
        BinaryOp::Mul | BinaryOp::Div | BinaryOp::Rem => 13,
        BinaryOp::Add | BinaryOp::Sub => 12,
        BinaryOp::Shl | BinaryOp::Shr => 11,
        BinaryOp::Lt | BinaryOp::Le | BinaryOp::Gt | BinaryOp::Ge => 10,
        BinaryOp::Eq | BinaryOp::Ne => 9,
        BinaryOp::BitAnd => 8,
        BinaryOp::BitXor => 7,
        BinaryOp::BitOr => 6,
        BinaryOp::And => 5,
        BinaryOp::Or => 4,
    }
}

fn obscure(op: BinaryOp) -> bool {
    matches!(
        op,
        BinaryOp::Shl
            | BinaryOp::Shr
            | BinaryOp::BitAnd
            | BinaryOp::BitXor
            | BinaryOp::BitOr
            | BinaryOp::And
            | BinaryOp::Or
    )
}

fn precedence(expr: &Expr) -> u8 {
    match expr {
        Expr::Name(_)
        | Expr::Literal(_)
        | Expr::String(_)
        | Expr::InitList(_)
        | Expr::StatementExpression(..)
        | Expr::SizeofType(_)
        | Expr::SizeofValue(_)
        | Expr::AlignofType(_)
        | Expr::Offsetof(..) => 16,
        Expr::Call(..) | Expr::Index(..) | Expr::Member(..) => POSTFIX,
        Expr::Unary(..) | Expr::Cast(..) | Expr::LabelAddress(_) => UNARY,
        Expr::Binary(op, ..) => binary_precedence(*op),
        Expr::Conditional(..) => 3,
        Expr::Assign(..) => ASSIGNMENT,
    }
}

fn binary_symbol(op: BinaryOp) -> &'static str {
    match op {
        BinaryOp::Mul => "*",
        BinaryOp::Div => "/",
        BinaryOp::Rem => "%",
        BinaryOp::Add => "+",
        BinaryOp::Sub => "-",
        BinaryOp::Shl => "<<",
        BinaryOp::Shr => ">>",
        BinaryOp::Lt => "<",
        BinaryOp::Le => "<=",
        BinaryOp::Gt => ">",
        BinaryOp::Ge => ">=",
        BinaryOp::Eq => "==",
        BinaryOp::Ne => "!=",
        BinaryOp::BitAnd => "&",
        BinaryOp::BitXor => "^",
        BinaryOp::BitOr => "|",
        BinaryOp::And => "&&",
        BinaryOp::Or => "||",
    }
}

fn string_literal(text: &str) -> String {
    let mut out = String::from("\"");
    for c in text.chars() {
        match c {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '\n' => out.push_str("\\n"),
            c => out.push(c),
        }
    }
    out.push('"');
    out
}

#[derive(Default)]
struct Printer {
    lines: Vec<String>,
    indent: usize,
}

impl Printer {
    fn line(&mut self, text: impl AsRef<str>) {
        self.lines
            .push(format!("{}{}", "    ".repeat(self.indent), text.as_ref()));
    }

    fn item(&mut self, item: &Item) {
        match item {
            Item::Include(header) => self.line(format!("#include <{header}>")),
            Item::Pragma(pragma) => self.line(format!("#pragma {pragma}")),
            Item::Comment(text) => self.line(format!("// {text}")),
            Item::Guard { condition, message } => {
                self.line(format!("#if {condition}"));
                self.line(format!("#error {message}"));
                self.line("#endif");
            }
            Item::RecordDeclaration(tag) => self.line(format!("{tag};")),
            Item::Record {
                tag,
                fields,
                attributes: record,
            } => {
                self.line(format!("{tag} {{"));
                for field in fields {
                    let bits = field
                        .bits
                        .map(|width| format!(" : {width}"))
                        .unwrap_or_default();
                    self.line(format!(
                        "    {}{bits}{};",
                        declarator(&field.ty, &field.name),
                        attributes(&field.attributes)
                    ));
                }
                self.line(format!("}}{};", attributes(record)));
            }
            Item::StaticAssert(condition, message) => {
                let condition = self.expr(condition, ASSIGNMENT);
                self.line(format!(
                    "_Static_assert({condition}, {});",
                    string_literal(message)
                ));
            }
            Item::Function(signature, None) => {
                let signature = self.signature(signature);
                self.line(format!("{signature};"));
            }
            Item::Function(signature, Some(body)) => {
                let signature = self.signature(signature);
                self.line(format!("{signature} {{"));
                self.body(body);
                self.line("}");
            }
            Item::Variable(declaration) => {
                let declaration = self.declaration(declaration);
                self.line(format!("{declaration};"));
            }
            Item::Verbatim(text) => self.lines.extend(text.lines().map(str::to_owned)),
        }
    }

    fn signature(&self, signature: &Signature) -> String {
        let parameters = if signature.parameters.is_empty() {
            "void".to_owned()
        } else {
            let parameters: Vec<String> = signature
                .parameters
                .iter()
                .map(|(ty, name)| declarator(ty, name))
                .collect();
            parameters.join(", ")
        };
        let storage = if signature.is_static { "static " } else { "" };
        format!(
            "{storage}{}",
            declarator(
                &signature.returns,
                &format!("{}({parameters})", signature.name)
            )
        )
    }

    fn declaration(&self, declaration: &Declaration) -> String {
        let storage = if declaration.is_static { "static " } else { "" };
        let align = declaration
            .align
            .map(|align| format!("_Alignas({align}) "))
            .unwrap_or_default();
        let init = declaration
            .init
            .as_ref()
            .map(|init| format!(" = {}", self.expr(init, ASSIGNMENT)))
            .unwrap_or_default();
        format!(
            "{storage}{align}{}{init}",
            declarator(&declaration.ty, &declaration.name)
        )
    }

    fn body(&mut self, body: &[Stmt]) {
        self.indent += 1;
        body.iter().for_each(|stmt| self.stmt(stmt));
        self.indent -= 1;
    }

    fn stmt(&mut self, stmt: &Stmt) {
        match stmt {
            Stmt::Declare(declaration) => {
                let declaration = self.declaration(declaration);
                self.line(format!("{declaration};"));
            }
            Stmt::Expr(expr) => {
                let expr = self.expr(expr, 0);
                self.line(format!("{expr};"));
            }
            Stmt::Return(None) => self.line("return;"),
            Stmt::Return(Some(value)) => {
                let value = self.expr(value, 0);
                self.line(format!("return {value};"));
            }
            Stmt::Block(body) => {
                self.line("{");
                self.body(body);
                self.line("}");
            }
            Stmt::If(condition, then, otherwise) => {
                let condition = self.expr(condition, 0);
                self.line(format!("if ({condition}) {{"));
                self.body(then);
                if let Some(otherwise) = otherwise {
                    self.line("} else {");
                    self.body(otherwise);
                }
                self.line("}");
            }
            Stmt::While(condition, body) => {
                let condition = self.expr(condition, 0);
                self.line(format!("while ({condition}) {{"));
                self.body(body);
                self.line("}");
            }
            Stmt::DoWhile(body, condition) => {
                self.line("do {");
                self.body(body);
                let condition = self.expr(condition, 0);
                self.line(format!("}} while ({condition});"));
            }
            Stmt::For(init, condition, step, body) => {
                let init = match init.as_deref() {
                    Some(Stmt::Declare(declaration)) => self.declaration(declaration),
                    Some(Stmt::Expr(expr)) => self.expr(expr, 0),
                    _ => String::new(),
                };
                let condition = condition
                    .as_ref()
                    .map(|condition| format!(" {}", self.expr(condition, 0)))
                    .unwrap_or_default();
                let step = step
                    .as_ref()
                    .map(|step| format!(" {}", self.expr(step, 0)))
                    .unwrap_or_default();
                self.line(format!("for ({init};{condition};{step}) {{"));
                self.body(body);
                self.line("}");
            }
            Stmt::Switch(discriminant, body) => {
                let discriminant = self.expr(discriminant, 0);
                self.line(format!("switch ({discriminant}) {{"));
                self.body(body);
                self.line("}");
            }
            Stmt::Case(start, end) => {
                let start = self.expr(start, 3);
                let range = end
                    .as_ref()
                    .map(|end| format!(" ... {}", self.expr(end, 3)))
                    .unwrap_or_default();
                self.line(format!("case {start}{range}: ;"));
            }
            Stmt::Default => self.line("default: ;"),
            Stmt::Label(label) => self.line(format!("{label}: ;")),
            Stmt::Goto(label) => self.line(format!("goto {label};")),
            Stmt::ComputedGoto(address) => {
                let address = self.expr(address, UNARY);
                self.line(format!("goto *{address};"));
            }
            Stmt::Break => self.line("break;"),
            Stmt::Continue => self.line("continue;"),
        }
    }

    fn operand(&self, parent: BinaryOp, operand: &Expr, minimum: u8) -> String {
        let clarify = matches!(operand, Expr::Binary(op, ..)
            if *op != parent && (obscure(*op) || obscure(parent)));
        if clarify {
            format!("({})", self.expr(operand, 0))
        } else {
            self.expr(operand, minimum)
        }
    }

    fn expr(&self, expr: &Expr, minimum: u8) -> String {
        let text = match expr {
            Expr::Name(name) | Expr::Literal(name) => name.clone(),
            Expr::String(text) => string_literal(text),
            Expr::Unary(op, operand) => {
                let symbol = match op {
                    UnaryOp::Neg => "-",
                    UnaryOp::BitNot => "~",
                    UnaryOp::Not => "!",
                    UnaryOp::Deref => "*",
                    UnaryOp::AddressOf => "&",
                };
                let operand = self.expr(operand, UNARY);
                if operand.starts_with(symbol) {
                    format!("{symbol}({operand})")
                } else {
                    format!("{symbol}{operand}")
                }
            }
            Expr::Binary(op, left, right) => {
                let precedence = binary_precedence(*op);
                format!(
                    "{} {} {}",
                    self.operand(*op, left, precedence),
                    binary_symbol(*op),
                    self.operand(*op, right, precedence + 1)
                )
            }
            Expr::Assign(place, value) => format!(
                "{} = {}",
                self.expr(place, UNARY),
                self.expr(value, ASSIGNMENT)
            ),
            Expr::Conditional(condition, then, otherwise) => format!(
                "{} ? {} : {}",
                self.expr(condition, 4),
                self.expr(then, ASSIGNMENT),
                self.expr(otherwise, 3)
            ),
            Expr::Cast(ty, operand) => {
                format!("({}){}", declarator(ty, ""), self.expr(operand, UNARY))
            }
            Expr::Call(callee, arguments) => {
                let arguments: Vec<String> = arguments
                    .iter()
                    .map(|argument| self.expr(argument, ASSIGNMENT))
                    .collect();
                format!("{}({})", self.expr(callee, POSTFIX), arguments.join(", "))
            }
            Expr::Index(base, index) => {
                format!("{}[{}]", self.expr(base, POSTFIX), self.expr(index, 0))
            }
            Expr::Member(base, name) => format!("{}.{name}", self.expr(base, POSTFIX)),
            Expr::SizeofType(ty) => format!("sizeof({})", declarator(ty, "")),
            Expr::SizeofValue(operand) => format!("sizeof({})", self.expr(operand, 0)),
            Expr::AlignofType(ty) => format!("_Alignof({})", declarator(ty, "")),
            Expr::Offsetof(ty, member) => {
                format!("__builtin_offsetof({}, {member})", declarator(ty, ""))
            }
            Expr::LabelAddress(label) => format!("&&{label}"),
            Expr::InitList(members) => {
                let members: Vec<String> = members
                    .iter()
                    .map(|(designator, value)| {
                        let value = self.expr(value, ASSIGNMENT);
                        match designator {
                            Designator::None => value,
                            Designator::Field(name) => format!(".{name} = {value}"),
                            Designator::Index(index) => format!("[{index}] = {value}"),
                            Designator::Range(start, end) => {
                                format!("[{start} ... {end}] = {value}")
                            }
                        }
                    })
                    .collect();
                format!("{{{}}}", members.join(", "))
            }
            Expr::StatementExpression(body, value) => {
                let mut inner = Printer {
                    lines: Vec::new(),
                    indent: self.indent + 1,
                };
                body.iter().for_each(|stmt| inner.stmt(stmt));
                inner.stmt(&Stmt::Expr((**value).clone()));
                format!(
                    "({{\n{}\n{}}})",
                    inner.lines.join("\n"),
                    "    ".repeat(self.indent)
                )
            }
        };
        if precedence(expr) < minimum {
            format!("({text})")
        } else {
            text
        }
    }
}
