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

    pub(super) fn operation(&mut self, name: &str, ty: &str, args: &[ExprId]) {
        self.push(format_args!("{name}<{ty}>("));
        let multiline = args.len() > 1
            || (args.len() == 1
                && self
                    .output
                    .rsplit('\n')
                    .next()
                    .is_some_and(|line| line.len() > self.depth * 4 + 80));
        if multiline {
            self.depth += 1;
            for (i, &id) in args.iter().enumerate() {
                self.push(if i == 0 { "\n" } else { ",\n" });
                self.start("");
                self.expr(id);
            }
            self.depth -= 1;
            self.push("\n");
            self.start(")");
        } else {
            self.arguments(args);
            self.push(")");
        }
    }

    fn arguments(&mut self, args: &[ExprId]) {
        for (i, id) in args.iter().enumerate() {
            self.separator(i);
            self.expr(*id);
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
            Constant {
                value,
                x87_extended,
                ..
            } => {
                match &value.value.node.value {
                    ValueKind::Constant(Number::Integer(n)) => {
                        self.push(format_args!("const<{ty}>({n})"))
                    }
                    ValueKind::Constant(Number::SignedInteger(n)) => {
                        self.push(format_args!("const<{ty}>({n})"))
                    }
                    ValueKind::Constant(Number::Bool(b)) => {
                        self.push(format_args!("const<{ty}>({b})"))
                    }
                    ValueKind::Constant(Number::FloatBits(bits)) => {
                        self.push(format_args!("const<{ty}>(bits={bits:#x})"))
                    }
                    ValueKind::Constant(Number::DecimalFloat(s)) => {
                        self.push(format_args!("const<{ty}>({s})"))
                    }
                    _ => self.push(format_args!(
                        "constant<{ty}>({})",
                        value.value.display(false)
                    )),
                }
                if let Some(bits) = x87_extended {
                    self.attr("x87", format_args!("{bits:#x}"))
                }
            }
            Null => self.push(format_args!("null<{ty}>")),
            StringLiteral(s) => self.push(format_args!("string<{ty}>({})", list(s))),
            PredefinedName(s) => self.push(format_args!("predefined_name<{ty}>({})", list(s))),
            Convert { step, operand } => {
                self.operation(
                    "convert",
                    &format!(
                        "{ty}, kind={}, reason={}",
                        step_kind(step.kind),
                        step.reason
                    ),
                    &[*operand],
                );
                self.distinct_type("to", e.ty, step.to);
            }
            Load(x) => self.operation("load", &ty, &[*x]),
            Decay(x) => self.operation("decay", &ty, &[*x]),
            Unary { op, operand } => {
                let name = match op {
                    UnaryArith::Plus => "plus",
                    UnaryArith::Minus => "neg",
                    UnaryArith::BitNot => "bit_not",
                    UnaryArith::Real => "real",
                    UnaryArith::Imag => "imag",
                };
                self.operation(name, &ty, &[*operand]);
            }
            Not(x) => self.operation("not", &ty, &[*x]),
            Binary { op, left, right } => self.operation(
                "binary",
                &format!("{ty}, op=\"{}\"", <&str>::from(*op)),
                &[*left, *right],
            ),
            Assign {
                target,
                value,
                stored_bits,
            } => {
                self.operation("assign", &ty, &[*target, *value]);
                self.optional("stored_bits", *stored_bits)
            }
            Update(u) => {
                self.push(format_args!(
                    "update<{ty}, op=\"{}\", computation={}>(",
                    <&str>::from(u.op),
                    self.ty(u.computation)
                ));
                self.expr(u.target);
                if let Some(x) = u.value {
                    self.push(", ");
                    self.expr(x)
                }
                self.push(")");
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
                self.push(format_args!("select<{ty}>("));
                self.expr(*condition);
                self.push(", ");
                if let Some(x) = then_value {
                    self.expr(*x)
                } else {
                    self.push("shared");
                    self.steps("steps", shared)
                }
                self.push(", ");
                self.expr(*else_value);
                self.push(")");
            }
            Comma { left, right } => self.operation("comma", &ty, &[*left, *right]),
            Call {
                callee,
                arguments,
                signature,
            } => {
                self.push(format_args!(
                    "call<{ty}, signature={}>(",
                    self.ty(*signature)
                ));
                match callee {
                    Callee::Direct(b) => self.push(format_args!("%{}", b.0)),
                    Callee::Indirect(x) => self.expr(*x),
                }
                if !arguments.is_empty() {
                    self.push(", ");
                    self.arguments(arguments)
                }
                self.push(")");
            }
            Builtin { builtin, arguments } => {
                self.push(format_args!("builtin<{ty}"));
                if let CheckedBuiltin::Clang {
                    signature: Some(t), ..
                } = builtin
                {
                    self.push(format_args!(", signature={}", self.ty(*t)))
                }
                self.push(">(@");
                match builtin {
                    CheckedBuiltin::Clang { builtin, .. } => self.push(builtin.name),
                    CheckedBuiltin::Custom { name, .. } | CheckedBuiltin::Fact { name, .. } => {
                        self.push(name)
                    }
                    CheckedBuiltin::Atomic { builtin, .. } => self.push(builtin),
                    CheckedBuiltin::Va { builtin, microsoft } => {
                        if *microsoft {
                            self.push("ms_")
                        }
                        self.push(match builtin {
                            VaBuiltin::Start => "va_start",
                            VaBuiltin::End => "va_end",
                            VaBuiltin::Copy => "va_copy",
                        });
                    }
                    CheckedBuiltin::SourceLocation { builtin, .. } => self.push(match builtin {
                        SourceLocationBuiltin::File => "file",
                        SourceLocationBuiltin::FileName => "file_name",
                        SourceLocationBuiltin::Function => "function",
                        SourceLocationBuiltin::Line => "line",
                        SourceLocationBuiltin::Column => "column",
                    }),
                    CheckedBuiltin::ConstantP { .. } => self.push("__builtin_constant_p"),
                }
                if !arguments.is_empty() {
                    self.push(", ");
                    self.arguments(arguments)
                }
                self.push(")");
                self.builtin_facts(builtin);
            }
            Deref(x) => self.operation("deref", &ty, &[*x]),
            AddressOf(x) => self.operation("address_of", &ty, &[*x]),
            LvalueCast { source, read } => {
                self.operation("lvalue_cast", &ty, &[*source]);
                self.steps("read", read)
            }
            Field {
                base,
                path,
                bit_width,
            } => {
                self.operation("field", &format!("{ty}, path={}", list(path)), &[*base]);
                self.optional("width", *bit_width)
            }
            Offset {
                pointer,
                index,
                index_first,
                negate,
                subscript,
            } => {
                self.operation("offset", &ty, &[*pointer, *index]);
                self.flag("index_first", *index_first);
                self.flag("negate", *negate);
                self.flag("subscript", *subscript);
            }
            VectorElement { vector, lane } => {
                self.operation("vector_element", &ty, &[*vector, *lane])
            }
            Swizzle { vector, lanes: map } => self.operation(
                "swizzle",
                &format!("{ty}, lanes={}", lanes(map)),
                &[*vector],
            ),
            Cast {
                operand,
                evaluations,
            } => {
                self.operation("cast", &ty, &[*operand]);
                self.evaluations(evaluations)
            }
            UnionCast {
                member,
                operand,
                evaluations,
            } => {
                self.operation("union_cast", &format!("{ty}, member={member}"), &[*operand]);
                self.evaluations(evaluations)
            }
            PendingCompoundLiteral { evaluations, plan } => {
                self.push(format_args!("pending_compound_literal<{ty}>"));
                self.evaluations(evaluations);
                if let Some(plan) = plan {
                    self.recorded_plan(plan)
                }
            }
            CompoundLiteral(c) => {
                self.push(format_args!("compound_literal<{ty}>"));
                self.attr("storage", storage(c.storage));
                self.flag("register", c.register);
                self.optional("align", c.alignment);
                self.evaluations(&c.evaluations);
                self.recorded_plan(&c.plan)
            }
            Layout { value, annotation } => {
                self.push(format_args!("layout<{ty}>("));
                match value {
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
                if let Some((key, value)) = annotation {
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
                    operand.as_slice(),
                );
                self.evaluations(evaluations);
            }
            OffsetOf {
                offset,
                detail,
                runtime_indices,
            } => {
                self.push(format_args!("offsetof<{ty}>({}, {offset}", quoted(detail)));
                for (index, stride) in runtime_indices {
                    self.push(", ");
                    self.expr(*index);
                    self.push(format_args!(" * {stride}"))
                }
                self.push(")");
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
                self.operation("va_arg", &format!("{ty}, abi={abi}"), &[*list]);
                self.evaluations(evaluations)
            }
            BitCast(x) => self.operation("bit_cast", &ty, &[*x]),
            ConvertVector { operand } => self.operation("convert_vector", &ty, &[*operand]),
            LabelAddress(b) => self.push(format_args!("label_address<{ty}>(%{})", b.0)),
            StatementExpression { body, result } => {
                self.push(format_args!("statement_expr<{ty}>"));
                match body {
                    Ok(b) => {
                        self.open();
                        self.stmts(&b.leading);
                        self.stmts(b.labels.as_slice());
                        if let Some(x) = result {
                            self.start("yield ");
                            self.expr(*x);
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
            BlockLiteral {
                signature,
                outer,
                body,
            } => {
                self.push(format_args!(
                    "block<{ty}, signature={}>",
                    self.ty(*signature)
                ));
                self.ids("outer", outer);
                match body {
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
            LibraryAssert { assert, expansion } => {
                self.operation("library_assert", &ty, &[*expansion]);
                self.assertion(assert)
            }
            DiscardedAssert { assert, expansion } => {
                self.operation("discarded_assert", &ty, &[*expansion]);
                if let Some(a) = assert {
                    self.assertion(a)
                }
            }
            LibraryCall {
                function,
                signature,
                returned,
                arguments,
                expansion,
            } => {
                self.operation(
                    "library_call",
                    &format!(
                        "{ty}, fn=%{}, signature={}, returned={}",
                        function.0,
                        self.ty(*signature),
                        self.ty(*returned)
                    ),
                    arguments,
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
                    self.attr("shuffle", self.ty(*ty));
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
                self.push(" [source_location]");
                self.site(callee)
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
