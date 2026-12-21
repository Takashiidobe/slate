use super::*;
use crate::ir::{LayoutQuery, Number, VaConvention, ValueKind};
use crate::sema::ctype::convert::{CastKind, EnumTail};
use crate::sema::expression::{SourceLocationBuiltin, VaBuiltin};
use crate::sema::hir::Builtin as CheckedBuiltin;
use crate::sema::initializer::RecordedPlan;

fn step_kind(kind: StepKind) -> &'static str {
    match kind {
        StepKind::Arithmetic => "arithmetic",
        StepKind::Cast(k) => match k {
            CastKind::Identity => "cast.identity",
            CastKind::RecordCopy => "cast.record_copy",
            CastKind::Arithmetic => "cast.arithmetic",
            CastKind::Vector => "cast.vector",
            CastKind::EnumToInt(tail) => match tail {
                EnumTail::Identity => "cast.enum_to_int",
                EnumTail::Arithmetic => "cast.enum_to_int.arithmetic",
                EnumTail::Vector => "cast.enum_to_int.vector",
                EnumTail::IntToEnum => "cast.enum_to_int.int_to_enum",
                EnumTail::IntToPtr => "cast.enum_to_int.int_to_ptr",
            },
            CastKind::IntToEnum => "cast.int_to_enum",
            CastKind::Pointer => "cast.pointer",
            CastKind::PtrToInt => "cast.ptr_to_int",
            CastKind::PtrToBool => "cast.ptr_to_bool",
            CastKind::IntToPtr => "cast.int_to_ptr",
            CastKind::NullPointer => "cast.null_pointer",
        },
    }
}

fn list(values: impl IntoIterator<Item = impl Display>) -> String {
    let mut out = String::from("[");
    for (i, v) in values.into_iter().enumerate() {
        if i != 0 {
            out.push_str(", ")
        }
        let _ = write!(out, "{v}");
    }
    out.push(']');
    out
}

const WIDTH: usize = 100;

pub(super) enum Arg<'a> {
    Expr(ExprId),
    Text(String),
    Scaled(ExprId, u64),
    Shared(&'a [Step]),
}

pub(super) fn exprs(ids: &[ExprId]) -> Vec<Arg<'static>> {
    ids.iter().copied().map(Arg::Expr).collect()
}

fn code_units(units: &[u32]) -> String {
    match units
        .iter()
        .map(|&u| char::from_u32(u).filter(char::is_ascii))
        .collect::<Option<String>>()
    {
        Some(text) => quoted(&text),
        None => list(units),
    }
}

fn lanes(values: &[Option<u32>]) -> String {
    list(
        values
            .iter()
            .map(|v| v.map_or_else(|| "_".into(), |n| n.to_string())),
    )
}

impl Printer<'_> {
    pub(super) fn steps(&mut self, name: &str, steps: &[Step]) {
        if steps.is_empty() {
            return;
        }
        self.push(format_args!(" [{name}="));
        for (i, s) in steps.iter().enumerate() {
            self.separator(i);
            self.push(format_args!(
                "{}<{}, reason={}>",
                step_kind(s.kind),
                self.ty(s.to),
                s.reason
            ));
        }
        self.push("]");
    }

    pub(super) fn operation(&mut self, name: &str, ty: &str, args: &[Arg]) {
        let start = self.output.len();
        let line = self.output[..start].rfind('\n').map_or(0, |n| n + 1);
        let flat = self.flat;
        self.flat = true;
        self.push(format_args!("{name}<{ty}>("));
        for (i, arg) in args.iter().enumerate() {
            self.separator(i);
            self.arg(arg);
        }
        self.push(")");
        self.flat = flat;
        if flat || (!self.output[start..].contains('\n') && self.output.len() - line <= WIDTH) {
            return;
        }
        self.output.truncate(start);
        self.push(format_args!("{name}<{ty}>("));
        self.depth += 1;
        for (i, arg) in args.iter().enumerate() {
            self.push(if i == 0 { "\n" } else { ",\n" });
            self.start("");
            self.arg(arg);
        }
        self.depth -= 1;
        self.push("\n");
        self.start(")");
    }

    fn arg(&mut self, arg: &Arg) {
        match arg {
            Arg::Expr(id) => self.expr(*id),
            Arg::Text(text) => self.push(text),
            Arg::Scaled(id, stride) => {
                self.expr(*id);
                self.push(format_args!(" * {stride}"))
            }
            Arg::Shared(steps) => {
                self.push("shared");
                self.steps("steps", steps)
            }
        }
    }

    pub(super) fn named(&mut self, name: &str, id: ExprId) {
        self.push(format_args!(" [{name}="));
        self.expr(id);
        self.push("]");
    }

    pub(super) fn expr(&mut self, id: ExprId) {
        use ExprKind::*;
        let e = &self.types.hir[id];
        let mut ty = self.ty(e.ty);
        if e.category == Category::LValue {
            ty.push_str(", lvalue")
        }
        match &e.kind {
            Var(b) => self.push(format_args!("var<{ty}>(%{})", b.0)),
            Function(b) => self.push(format_args!("fn_ref<{ty}>(%{})", b.0)),
            Constant(constant) => {
                let text = match &constant.value.value.node.value {
                    ValueKind::Constant(Number::Integer(n)) => n.to_string(),
                    ValueKind::Constant(Number::SignedInteger(n)) => n.to_string(),
                    ValueKind::Constant(Number::Bool(b)) => b.to_string(),
                    ValueKind::Constant(Number::FloatBits(bits)) => {
                        crate::ir::float_text(&constant.value.value.ty, *bits)
                    }
                    ValueKind::Constant(Number::DecimalFloat(s)) => s.clone(),
                    _ => constant.value.value.display(false).to_string(),
                };
                self.push(format_args!("const<{ty}>({text})"));
                if let Some(bits) = constant.x87_extended {
                    self.attr("x87", format_args!("{bits:#x}"))
                }
            }
            Null => self.push(format_args!("null<{ty}>")),
            StringLiteral(s) => self.push(format_args!("string<{ty}>({})", code_units(s))),
            PredefinedName(s) => {
                self.push(format_args!("predefined_name<{ty}>({})", code_units(s)))
            }
            Convert { step, operand } => {
                self.operation(
                    "convert",
                    &format!(
                        "{ty}, kind={}, reason={}",
                        step_kind(step.kind),
                        step.reason
                    ),
                    &[Arg::Expr(*operand)],
                );
                self.distinct_type("to", e.ty, step.to);
            }
            Load(x) => self.operation("load", &ty, &[Arg::Expr(*x)]),
            Decay(x) => self.operation("decay", &ty, &[Arg::Expr(*x)]),
            Unary { op, operand } => {
                let name = match op {
                    UnaryArith::Plus => "plus",
                    UnaryArith::Minus => "neg",
                    UnaryArith::BitNot => "bit_not",
                    UnaryArith::Real => "real",
                    UnaryArith::Imag => "imag",
                };
                self.operation(name, &ty, &[Arg::Expr(*operand)]);
            }
            Not(x) => self.operation("not", &ty, &[Arg::Expr(*x)]),
            Binary { op, left, right } => self.operation(
                "binary",
                &format!("{ty}, op=\"{}\"", <&str>::from(*op)),
                &[Arg::Expr(*left), Arg::Expr(*right)],
            ),
            Assign {
                target,
                value,
                stored_bits,
            } => {
                self.operation("assign", &ty, &[Arg::Expr(*target), Arg::Expr(*value)]);
                self.optional("stored_bits", *stored_bits)
            }
            Update(u) => {
                let mut args = vec![Arg::Expr(u.target)];
                args.extend(u.value.map(Arg::Expr));
                self.operation(
                    "update",
                    &format!(
                        "{ty}, op=\"{}\", computation={}",
                        <&str>::from(u.op),
                        self.ty(u.computation)
                    ),
                    &args,
                );
                self.flag("postfix", u.postfix);
                self.optional("stored_bits", u.stored_bits);
                self.steps("old", &u.old);
                self.steps("right", &u.right);
                self.steps("back", &[u.back]);
            }
            Conditional {
                condition,
                then_value,
                shared,
                else_value,
            } => {
                let then = match then_value {
                    Some(x) => Arg::Expr(*x),
                    None => Arg::Shared(shared),
                };
                self.operation(
                    "select",
                    &ty,
                    &[Arg::Expr(*condition), then, Arg::Expr(*else_value)],
                )
            }
            Comma { left, right } => {
                self.operation("comma", &ty, &[Arg::Expr(*left), Arg::Expr(*right)])
            }
            Call {
                callee,
                arguments,
                signature,
            } => {
                let mut args = vec![match callee {
                    Callee::Direct(b) => Arg::Text(format!("%{}", b.0)),
                    Callee::Indirect(x) => Arg::Expr(*x),
                }];
                args.extend(exprs(arguments));
                self.operation(
                    "call",
                    &format!("{ty}, signature={}", self.ty(*signature)),
                    &args,
                )
            }
            Builtin(builtin) => {
                let mut header = ty.clone();
                if let CheckedBuiltin::Clang {
                    signature: Some(t), ..
                } = &builtin.builtin
                {
                    let _ = write!(header, ", signature={}", self.ty(*t));
                }
                let mut args = vec![Arg::Text(format!("@{}", builtin_name(&builtin.builtin)))];
                args.extend(exprs(&builtin.arguments));
                self.operation("builtin", &header, &args);
                self.builtin_facts(&builtin.builtin);
            }
            Deref(x) => self.operation("deref", &ty, &[Arg::Expr(*x)]),
            AddressOf(x) => self.operation("address_of", &ty, &[Arg::Expr(*x)]),
            LvalueCast { source, read } => {
                self.operation("lvalue_cast", &ty, &[Arg::Expr(*source)]);
                self.steps("read", read)
            }
            Field {
                base,
                path,
                bit_width,
            } => {
                self.operation(
                    "field",
                    &format!("{ty}, path={}", list(path)),
                    &[Arg::Expr(*base)],
                );
                self.optional("width", *bit_width)
            }
            Offset {
                pointer,
                index,
                index_first,
                negate,
                subscript,
            } => {
                self.operation("offset", &ty, &[Arg::Expr(*pointer), Arg::Expr(*index)]);
                self.flag("index_first", *index_first);
                self.flag("negate", *negate);
                self.flag("subscript", *subscript);
            }
            VectorElement { vector, lane } => self.operation(
                "vector_element",
                &ty,
                &[Arg::Expr(*vector), Arg::Expr(*lane)],
            ),
            Swizzle { vector, lanes: map } => self.operation(
                "swizzle",
                &format!("{ty}, lanes={}", lanes(map)),
                &[Arg::Expr(*vector)],
            ),
            Cast {
                operand,
                evaluations,
            } => {
                self.operation("cast", &ty, &[Arg::Expr(*operand)]);
                self.evaluations(evaluations)
            }
            UnionCast {
                member,
                operand,
                evaluations,
            } => {
                self.operation(
                    "union_cast",
                    &format!("{ty}, member={member}"),
                    &[Arg::Expr(*operand)],
                );
                self.evaluations(evaluations)
            }
            PendingCompoundLiteral(pending) => {
                self.push(format_args!("pending_compound_literal<{ty}>"));
                self.evaluations(&pending.evaluations);
                self.recorded_plan(&pending.plan)
            }
            CompoundLiteral(c) => {
                self.push(format_args!("compound_literal<{ty}>"));
                self.attr("storage", storage(c.storage));
                self.flag("register", c.register);
                self.optional("align", c.alignment);
                self.evaluations(&c.evaluations);
                self.recorded_plan(&c.plan)
            }
            Layout(layout) => {
                self.push(format_args!("layout<{ty}>("));
                match &layout.value {
                    ValueKind::LayoutQuery { query, amount } => {
                        match query {
                            LayoutQuery::SizeOf { c, .. } => {
                                self.push(format_args!("sizeof({})", self.ty(*c)))
                            }
                            LayoutQuery::AlignOf { c, .. } => {
                                self.push(format_args!("alignof({})", self.ty(*c)))
                            }
                            LayoutQuery::OffsetOf { c, members, .. } => self.push(format_args!(
                                "offsetof({}, {})",
                                self.ty(*c),
                                members.join(".")
                            )),
                        }
                        self.push(format_args!(" = {amount}"));
                    }
                    ValueKind::Constant(Number::Integer(n)) => self.push(n),
                    _ => self.error(&ResolveError::Internal("unexpected HIR layout value")),
                }
                self.push(")");
                if let Some((key, value)) = &layout.annotation {
                    self.attr(key, quoted(value))
                }
            }
            VlaSize {
                of,
                measure,
                operand,
                evaluations,
            } => {
                let op = match measure {
                    Measure::Size => "vla_size",
                    Measure::Count => "vla_count",
                };
                self.operation(
                    op,
                    &format!("{ty}, of={}", self.ty(*of)),
                    &exprs(operand.as_slice()),
                );
                self.evaluations(evaluations);
            }
            OffsetOf(offsetof) => {
                let mut args = vec![
                    Arg::Text(quoted(&offsetof.detail)),
                    Arg::Text(offsetof.offset.to_string()),
                ];
                args.extend(
                    offsetof
                        .runtime_indices
                        .iter()
                        .map(|(index, stride)| Arg::Scaled(*index, *stride)),
                );
                self.operation("offsetof", &ty, &args)
            }
            VaArg {
                list,
                convention,
                evaluations,
            } => {
                let abi = match convention {
                    VaConvention::Target => "target",
                    VaConvention::Win64 => "win64",
                };
                self.operation("va_arg", &format!("{ty}, abi={abi}"), &[Arg::Expr(*list)]);
                self.evaluations(evaluations)
            }
            BitCast(x) => self.operation("bit_cast", &ty, &[Arg::Expr(*x)]),
            ConvertVector { operand } => {
                self.operation("convert_vector", &ty, &[Arg::Expr(*operand)])
            }
            LabelAddress(b) => self.push(format_args!("label_address<{ty}>(%{})", b.0)),
            StatementExpression(statement) => {
                self.push(format_args!("statement_expr<{ty}>"));
                match &statement.body {
                    Ok(b) => {
                        self.open();
                        self.stmts(&b.leading);
                        self.stmts(b.labels.as_slice());
                        if let Some(x) = statement.result {
                            self.start("yield ");
                            self.expr(x);
                            self.end()
                        }
                        self.stmts(&b.trailing);
                        self.close();
                    }
                    Err(e) => {
                        self.push(" ");
                        self.error(e)
                    }
                }
            }
            BlockLiteral(block) => {
                self.push(format_args!(
                    "block<{ty}, signature={}>",
                    self.ty(block.signature)
                ));
                self.ids("outer", &block.outer);
                match &block.body {
                    Ok(b) => {
                        self.parameters(&b.parameters);
                        self.body(&b.statements)
                    }
                    Err(e) => {
                        self.push(" ");
                        self.error(e)
                    }
                }
            }
            LibraryAssert(assert) => {
                self.operation("library_assert", &ty, &[Arg::Expr(assert.expansion)]);
                self.assertion(&assert.assert)
            }
            DiscardedAssert(assert) => {
                self.operation("discarded_assert", &ty, &[Arg::Expr(assert.expansion)]);
                if let Some(a) = &assert.assert {
                    self.assertion(a)
                }
            }
            LibraryCall(call) => {
                let super::super::hir::LibraryCall {
                    function,
                    signature,
                    returned,
                    arguments,
                    expansion,
                } = call.as_ref();
                self.operation(
                    "library_call",
                    &format!(
                        "{ty}, fn=%{}, signature={}, returned={}",
                        function.0,
                        self.ty(*signature),
                        self.ty(*returned)
                    ),
                    &exprs(arguments),
                );
                self.named("expansion", *expansion)
            }
        }
        self.site(&e.site);
    }

    fn recorded_plan(&mut self, plan: &RecordedPlan) {
        self.push(" ");
        match plan {
            Ok(p) => self.plan(p),
            Err(e) => self.error(e),
        }
    }

    fn assertion(&mut self, a: &Assert) {
        self.attr("spelling", quoted(&a.spelling));
        if let Some(s) = &a.message {
            self.attr("message", quoted(s))
        }
        self.flag("debug_only", a.debug_only);
        if let Some(x) = a.condition {
            self.named("condition", x)
        }
    }

    fn builtin_facts(&mut self, builtin: &CheckedBuiltin) {
        match builtin {
            CheckedBuiltin::Custom { .. } | CheckedBuiltin::Va { .. } => (),
            CheckedBuiltin::Clang {
                declaration,
                fold,
                literal,
                ..
            } => {
                if let Some(id) = declaration {
                    self.attr("declaration", format_args!("%{}", id.0))
                }
                if let Some(f) = fold {
                    self.attr(
                        "fold",
                        match f {
                            BuiltinFold::Bit(_) => "bit",
                            BuiltinFold::Constant(_) => "constant",
                            BuiltinFold::NonLiteralString => "nonliteral",
                        },
                    )
                }
                self.flag("literal", literal.is_some());
            }
            CheckedBuiltin::Fact { fact, .. } => match fact {
                FactCall::CfString(s) => self.flag("cf_string_literal", s.is_some()),
                FactCall::ObjectSize { kind, counted, .. } => {
                    self.attr("object_size", kind);
                    if let Some(c) = counted {
                        self.counted(c)
                    }
                }
                FactCall::CountedByRef(c) => {
                    self.push(" [counted_by_ref]");
                    if let Some(c) = c {
                        self.counted(c)
                    }
                }
                FactCall::Shuffle { ty, lanes: map } => {
                    self.attr_ty("shuffle", *ty);
                    if let Some(l) = map {
                        self.attr("lanes", lanes(l))
                    }
                }
            },
            CheckedBuiltin::ConstantP { comma, constant } => {
                self.flag("comma", *comma);
                self.attr("constant", constant)
            }
            CheckedBuiltin::Atomic { metadata, .. } => {
                for (k, v) in metadata {
                    self.attr(k, quoted(v))
                }
            }
            CheckedBuiltin::SourceLocation { callee, .. } => {
                if self.show_spans {
                    self.push(format_args!(" [callee{}]", Self::site_text(callee)))
                }
            }
        }
    }

    fn counted(&mut self, c: &CountedArgument) {
        self.attr("counter", list(&c.counter));
        self.named("member", c.member);
        self.named("base", c.base);
        if let Some(i) = c.index {
            self.named("index", i)
        }
    }
}

fn builtin_name(builtin: &CheckedBuiltin) -> String {
    match builtin {
        CheckedBuiltin::Clang { builtin, .. } => builtin.name.to_string(),
        CheckedBuiltin::Custom { name, .. } | CheckedBuiltin::Fact { name, .. } => name.to_string(),
        CheckedBuiltin::Atomic { builtin, .. } => builtin.to_string(),
        CheckedBuiltin::Va { builtin, microsoft } => format!(
            "__builtin_{}va_{}",
            if *microsoft { "ms_" } else { "" },
            match builtin {
                VaBuiltin::Start => "start",
                VaBuiltin::End => "end",
                VaBuiltin::Copy => "copy",
            }
        ),
        CheckedBuiltin::SourceLocation { builtin, .. } => match builtin {
            SourceLocationBuiltin::File => "__builtin_FILE",
            SourceLocationBuiltin::FileName => "__builtin_FILE_NAME",
            SourceLocationBuiltin::Function => "__builtin_FUNCTION",
            SourceLocationBuiltin::Line => "__builtin_LINE",
            SourceLocationBuiltin::Column => "__builtin_COLUMN",
        }
        .to_string(),
        CheckedBuiltin::ConstantP { .. } => "__builtin_constant_p".to_string(),
    }
}
