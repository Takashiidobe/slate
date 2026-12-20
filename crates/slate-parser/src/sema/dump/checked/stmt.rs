use super::*;
use crate::ast::{
    FloatControl, FloatControlOption, MsStructAction, PragmaKind, PragmaStackAction,
    StdcPragmaOption, StdcPragmaValue,
};
use crate::sema::pragmas::PragmaPlacement;

impl Printer<'_> {
    pub(super) fn stmts(&mut self, ids: &[StmtId]) {
        for &id in ids {
            self.stmt(id)
        }
    }

    pub(super) fn body(&mut self, ids: &[StmtId]) {
        self.open();
        self.stmts(ids);
        self.close();
    }

    fn stmt(&mut self, id: StmtId) {
        use StmtKind::*;
        let stmt = &self.types.hir[id];
        self.start("");
        match &stmt.kind {
            Declaration(g) => self.group(g),
            NestedFunction { header, body } => {
                self.push("nested ");
                self.function(header, body, &[], &stmt.site);
                self.push("\n");
                return;
            }
            Comment(c) => self.push(format_args!("comment {c}")),
            Pragma(p, placement) => {
                self.pragma(p);
                self.attr(
                    "placement",
                    match placement {
                        PragmaPlacement::File => "file",
                        PragmaPlacement::CompoundStart => "compound_start",
                        PragmaPlacement::Misplaced => "misplaced",
                    },
                );
            }
            Fallthrough => self.push("fallthrough"),
            Null => self.push("nop"),
            Expr(e) => self.expr(*e),
            Return(e) => {
                self.push("return");
                if let Some(e) = e {
                    self.push(" ");
                    self.expr(*e)
                }
            }
            Compound(body) => {
                self.push("scope");
                self.body(body)
            }
            MacroRegion {
                expansion,
                statements,
            } => {
                self.push(format_args!("macro #{}", expansion.0));
                self.body(statements)
            }
            If {
                condition,
                then_branch,
                else_branch,
            } => {
                self.push("if ");
                self.expr(*condition);
                self.body(then_branch);
                if let Some(other) = else_branch {
                    self.push(" else");
                    self.body(other)
                }
            }
            While {
                id,
                condition,
                body,
            } => {
                self.push(format_args!("while %{} ", id.0));
                self.expr(*condition);
                self.body(body)
            }
            DoWhile {
                id,
                condition,
                body,
            } => {
                self.push(format_args!("do %{}", id.0));
                self.body(body);
                self.push(" while ");
                self.expr(*condition)
            }
            For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                self.push(format_args!("for %{}", id.0));
                self.open();
                self.stmts(init);
                if let Some(e) = condition {
                    self.start("condition ");
                    self.expr(*e);
                    self.end()
                }
                if let Some(e) = increment {
                    self.start("increment ");
                    self.expr(*e);
                    self.end()
                }
                self.start("body");
                self.body(body);
                self.push("\n");
                self.close();
            }
            Switch {
                id,
                discriminant,
                body,
            } => {
                self.push(format_args!("switch %{} ", id.0));
                self.expr(*discriminant);
                self.body(body)
            }
            Case {
                switch,
                start,
                end,
                body,
            } => {
                self.push(format_args!("case %{} ", switch.0));
                self.expr(*start);
                if let Some(e) = end {
                    self.push(" ..= ");
                    self.expr(*e)
                }
                self.body(body)
            }
            Default { switch, body } => {
                self.push(format_args!("default %{}", switch.0));
                self.body(body)
            }
            Break(b) => self.push(format_args!("break %{}", b.0)),
            Continue(b) => self.push(format_args!("continue %{}", b.0)),
            Label { label, name, body } => {
                self.push(format_args!("label %{} {name}", label.0));
                self.body(body)
            }
            Goto(b) => self.push(format_args!("goto %{}", b.0)),
            ComputedGoto(e) => {
                self.push("goto *");
                self.expr(*e)
            }
            Asm(a) => self.asm(a),
            MsAsm(a) => {
                self.push("ms_asm");
                self.attr("instructions", a.instructions.len());
                self.open();
                let mut names: Vec<_> = a.names.iter().collect();
                names.sort_by_key(|(id, _)| id.0);
                for (id, name) in names {
                    self.start(format_args!("name #{} = ", id.0));
                    match name {
                        Err(e) => self.error(e),
                        Ok(MsAsmName::Object(e)) => self.expr(*e),
                        Ok(MsAsmName::CLabel(b)) => self.push(format_args!("label %{}", b.0)),
                        Ok(MsAsmName::Function(b)) => self.push(format_args!("fn %{}", b.0)),
                        Ok(MsAsmName::Constant(c)) => self.push(c),
                        Ok(MsAsmName::Type(t)) => self.push(self.ty(*t)),
                    }
                    self.end();
                }
                self.close();
            }
            SehTry {
                leave,
                body,
                handler,
            } => {
                self.push(format_args!("seh_try %{}", leave.0));
                self.body(body);
                match handler {
                    SehHandler::Except { filter, body } => {
                        self.push(" except ");
                        self.expr(*filter);
                        self.body(body)
                    }
                    SehHandler::Finally(body) => {
                        self.push(" finally");
                        self.body(body)
                    }
                }
            }
            SehLeave(b) => self.push(format_args!("seh_leave %{}", b.0)),
            Defer(body) => {
                self.push("defer");
                self.body(body)
            }
            Omp(omp) => self.omp(omp),
        }
        if !matches!(&stmt.kind,Declaration(g) if g.site.spelling==stmt.site.spelling && g.site.expansion==stmt.site.expansion)
        {
            self.site(&stmt.site)
        }
        self.end();
    }

    pub(super) fn asm(&mut self, a: &AsmStatement) {
        self.push(format_args!("asm {}", quoted(&a.template)));
        self.flag("volatile", a.volatile);
        self.flag("inline", a.inline);
        self.flag("goto", a.goto);
        self.flag("basic", a.basic);
        self.ids("labels", &a.labels);
        if a.outputs.is_empty() && a.inputs.is_empty() && a.clobbers.is_empty() {
            return;
        }
        self.open();
        for out in &a.outputs {
            self.start(format_args!("out {}", out.constraint));
            self.optional("name", out.name.as_deref());
            self.flag("read_write", out.read_write);
            self.flag("early_clobber", out.early_clobber);
            self.push(" = ");
            self.expr(out.place);
            self.end();
        }
        for input in &a.inputs {
            self.start(format_args!("in {}", input.constraint));
            self.optional("name", input.name.as_deref());
            self.optional("tied", input.tied_output);
            self.push(" = ");
            match &input.operand {
                AsmInputOperand::Value(id) => self.expr(*id),
                AsmInputOperand::Memory { place, value, read } => {
                    self.push(format_args!("memory<{}>(", self.ty(*read)));
                    self.expr(*place);
                    self.push(", ");
                    match value {
                        Ok(id) => self.expr(*id),
                        Err(e) => self.error(e),
                    }
                    self.push(")");
                }
            }
            self.end();
        }
        for c in &a.clobbers {
            self.start(format_args!("clobber {c}"));
            self.end()
        }
        self.close();
    }

    fn omp(&mut self, o: &OmpStatement) {
        let (parallel, nest) = match &o.shape {
            OmpShape::Parallel(p) => (Some(p), None),
            OmpShape::For(n) => (None, Some(n)),
            OmpShape::ParallelFor(p, n) => (Some(p), Some(n)),
        };
        self.push("omp");
        if let Some(p) = parallel {
            self.push(" parallel");
            self.ids("outer", &p.outer);
            if let Some(e) = p.num_threads {
                self.named("num_threads", e)
            }
            if let Some(e) = p.condition {
                self.named("if", e)
            }
        }
        if let Some(n) = nest {
            self.push(format_args!(" for %{}", n.id.0));
            self.flag("nowait", n.nowait);
            if let Some(s) = &n.schedule {
                self.attr("schedule", s.kind.spelling());
                if let Some(m) = s.modifier {
                    self.attr("modifier", m.spelling())
                }
                if let Some(id) = s.chunk {
                    self.named("chunk", id)
                }
            }
        }
        self.open();
        for v in &o.private {
            let kind = if v.firstprivate {
                "firstprivate"
            } else {
                "private"
            };
            self.start(format_args!(
                "{kind} %{} -> %{} {}: {}",
                v.original.0,
                v.copy.0,
                v.name,
                self.ty(v.ty)
            ));
            self.end();
        }
        if let Some(n) = nest {
            for l in &n.loops {
                self.start(format_args!(
                    "loop %{} {}: {}",
                    l.variable.0,
                    l.name,
                    self.ty(l.ty)
                ));
                self.attr("compare", l.compare);
                self.attr("step_type", self.ty(l.step_type));
                self.flag("decrement", l.decrement);
                self.site(&l.site);
                self.open();
                match &l.start {
                    OmpLoopStart::Declared(ids) => self.stmts(ids),
                    OmpLoopStart::Assigned(id) => {
                        self.start("start ");
                        self.expr(*id);
                        self.end()
                    }
                }
                self.start("upper ");
                self.expr(l.upper);
                self.end();
                if let Some(e) = l.step {
                    self.start("step ");
                    self.expr(e);
                    self.end()
                }
                self.close();
                self.push("\n");
            }
        }
        self.stmts(&o.body);
        self.close();
    }

    pub(super) fn pragma(&mut self, p: &PragmaKind) {
        let action = |a: &PragmaStackAction| match a {
            PragmaStackAction::Push => "push",
            PragmaStackAction::Pop => "pop",
            PragmaStackAction::Show => "show",
            PragmaStackAction::Set => "set",
        };
        self.push("pragma ");
        match p {
            PragmaKind::Pack {
                action: a,
                label,
                alignment,
            } => {
                self.push(format_args!("pack {}", action(a)));
                self.optional("label", label.as_deref());
                if let Some(e) = alignment {
                    match crate::const_expr::Parser::evaluate_ast(e) {
                        Ok(n) => self.attr("align", n),
                        Err(_) => self.push(" [invalid_alignment]"),
                    }
                }
            }
            PragmaKind::Weak { name, alias } => {
                self.push(format_args!("weak {name}"));
                self.optional("alias", alias.as_deref())
            }
            PragmaKind::Visibility {
                action: a,
                visibility,
            } => {
                self.push(format_args!("visibility {}", action(a)));
                self.optional("value", visibility.as_deref())
            }
            PragmaKind::Stdc { option, value } => {
                self.push("STDC ");
                self.push(match option {
                    StdcPragmaOption::FenvAccess => "FENV_ACCESS",
                    StdcPragmaOption::FpContract => "FP_CONTRACT",
                    StdcPragmaOption::CxLimitedRange => "CX_LIMITED_RANGE",
                    StdcPragmaOption::FloatConstDecimal64 => "FLOAT_CONST_DECIMAL64",
                });
                self.push(match value {
                    StdcPragmaValue::On => " ON",
                    StdcPragmaValue::Off => " OFF",
                    StdcPragmaValue::Default => " DEFAULT",
                });
            }
            PragmaKind::FloatControl(c) => {
                self.push("float_control ");
                match c {
                    FloatControl::Set {
                        option,
                        enabled,
                        push,
                    } => {
                        self.push(match option {
                            FloatControlOption::Precise => "precise",
                            FloatControlOption::Except => "except",
                        });
                        self.push(if *enabled { " on" } else { " off" });
                        self.flag("push", *push)
                    }
                    FloatControl::Push => self.push("push"),
                    FloatControl::Pop => self.push("pop"),
                    FloatControl::Malformed => self.push("malformed"),
                }
            }
            PragmaKind::MsStruct { action } => {
                self.push("ms_struct ");
                self.push(match action {
                    MsStructAction::On => "on",
                    MsStructAction::Off => "off",
                    MsStructAction::Reset => "reset",
                })
            }
            PragmaKind::Opaque(text) => self.push(quoted(text)),
        }
    }
}
