use super::super::hir::*;
use super::super::typer::{Step, StepKind};
use super::{QualType, ResolveError, TypeResolver};
use crate::ast::Loc;
use std::fmt::{Display, Write};

impl super::super::Sema<'_> {
    pub fn dump_hir(&self, show_spans: bool) -> Result<String, ResolveError> {
        let mut printer = Printer {
            types: &self.types,
            show_spans,
            output: String::from("hir\n"),
        };
        for item in &self.items {
            printer.item(item.checked_item()?);
        }
        Ok(printer.output)
    }
}

struct Printer<'a> {
    types: &'a TypeResolver,
    show_spans: bool,
    output: String,
}

impl Printer<'_> {
    fn line(&mut self, depth: usize, text: impl Display) {
        let _ = writeln!(self.output, "{:width$}{text}", "", width = depth * 2);
    }

    fn site(&self, site: &Site) -> String {
        if !self.show_spans {
            return String::new();
        }
        fn loc(l: Loc) -> String {
            format!("{}:{}+{}", l.file.0, l.offset, l.length)
        }
        let mut s = format!(" @{}", loc(site.spelling));
        if site.expansion != site.spelling {
            s.push_str(&format!(" expanded@{}", loc(site.expansion)));
        }
        s
    }

    fn ty(&self, ty: QualType) -> String {
        let t = self.types.render(ty);
        if t.spelling == t.canonical {
            format!("{:?}", t.spelling)
        } else {
            format!("{:?}={:?}", t.spelling, t.canonical)
        }
    }

    fn item(&mut self, item: &Item) {
        let site = self.site(&item.site);
        match &item.kind {
            ItemKind::Empty => self.line(1, format!("Empty{site}")),
            ItemKind::Pragma(p) => self.line(1, format!("Pragma {p:?}{site}")),
            ItemKind::Asm(asm) => {
                self.line(1, format!("Asm{site}"));
                match asm {
                    Ok(a) => self.asm(2, a),
                    Err(e) => self.error(2, e),
                }
            }
            ItemKind::Declaration(group) => {
                self.line(1, format!("Declaration{site}"));
                match group {
                    Ok(g) => self.group(2, g),
                    Err(e) => self.error(2, e),
                }
            }
            ItemKind::Function(body) => {
                self.line(1, format!("Function{site}"));
                match body {
                    Ok(b) => {
                        self.function(2, &b.header, &b.statements);
                        for scope in &b.nested {
                            self.line(
                                2,
                                format!(
                                    "NestedScope %{} {:?} references={:?}",
                                    scope.id.0, scope.range, scope.references
                                ),
                            );
                        }
                    }
                    Err(e) => self.error(2, e),
                }
            }
        }
    }

    fn error(&mut self, d: usize, error: &ResolveError) {
        self.line(d, format!("Error {error}"))
    }

    fn function(&mut self, d: usize, h: &FunctionHeader, body: &CheckedStatements) {
        self.line(
            d,
            format!(
                "Header %{} {} {} redeclared={} {:?} {:?}",
                h.binding.0,
                h.name,
                self.ty(h.ty),
                self.ty(h.redeclared),
                h.storage,
                h.linkage
            ),
        );
        self.facts(d + 1, &h.facts);
        self.parameters(d + 1, &h.parameters);
        self.line(d, format!("Body local_types={:?}", body.local_types));
        self.stmts(d + 1, &body.ids);
        if let Some(e) = &body.error {
            self.error(d + 1, e)
        }
    }

    fn facts(&mut self, d: usize, f: &FunctionFacts) {
        self.line(
            d,
            format!(
                "Facts inline={} noreturn={} extern={} align={:?} attributes={:?}",
                f.inline, f.noreturn, f.declared_extern, f.alignment, f.new_rendered_attributes
            ),
        );
    }

    fn parameters(&mut self, d: usize, params: &Parameters) {
        let Parameters::Prototype {
            forward,
            fixed,
            variadic,
        } = params
        else {
            self.line(d, "Unprototyped");
            return;
        };
        self.line(d, format!("Prototype variadic={variadic}"));
        for p in forward {
            self.line(d + 1, format!("Forward %{} {}", p.binding.0, self.ty(p.ty)));
        }
        for p in fixed {
            let id = p.binding.map_or(String::new(), |b| format!(" %{}", b.0));
            self.line(
                d + 1,
                format!(
                    "Parameter{id} {} {} register={}{}",
                    p.name.as_deref().unwrap_or("_"),
                    self.ty(p.ty),
                    p.register,
                    self.site(&p.site)
                ),
            );
            self.evaluations(d + 2, &p.evaluations);
            if let Some(p) = &p.promoted {
                self.line(d + 2, format!("Promoted {}", self.ty(p.ty)));
                self.steps(d + 3, "step", &p.steps);
            }
        }
    }

    fn group(&mut self, d: usize, g: &DeclGroup) {
        let tag = g.tag.map_or(String::new(), |t| {
            format!(" tag={} definition={}", t.0, g.tag_definition.is_some())
        });
        self.line(
            d,
            format!("DeclGroup {:?}{tag}{}", g.storage, self.site(&g.site)),
        );
        self.evaluations(d + 1, &g.evaluations);
        for &id in &g.declarators {
            let decl = &self.types.hir[id];
            self.line(
                d + 1,
                format!(
                    "Decl {}{}",
                    decl.name.as_deref().unwrap_or("_"),
                    self.site(&decl.site)
                ),
            );
            self.evaluations(d + 2, &decl.evaluations);
            match &decl.kind {
                Err(e) => self.error(d + 2, e),
                Ok(DeclKind::Typedef { alias, ty }) => {
                    self.line(d + 2, format!("Typedef {} {}", alias.0, self.ty(*ty)))
                }
                Ok(DeclKind::Function(f)) => {
                    self.line(
                        d + 2,
                        format!(
                            "Function %{} {} redeclared={}",
                            f.binding.0,
                            self.ty(f.ty),
                            self.ty(f.redeclared)
                        ),
                    );
                    if let Some(info) = &f.declared {
                        self.line(d + 3, format!("Declared {:?}", info.linkage));
                        self.facts(d + 4, &info.facts);
                    }
                    if let Some(params) = &f.parameters {
                        self.parameters(d + 3, params)
                    }
                }
                Ok(DeclKind::Object(o)) => {
                    let p = &o.properties;
                    self.line(d+2,format!("Object %{} {} merged={} {:?} linkage={:?} definition={} constexpr={} register={}",o.binding.0,self.ty(o.ty),self.ty(o.merged),p.storage,p.linkage,p.definition,p.constexpr,p.is_register));
                    match &o.initializer {
                        ObjectInitializer::None => self.line(d + 3, "NoInitializer"),
                        ObjectInitializer::ZeroFill => self.line(d + 3, "ZeroFill"),
                        ObjectInitializer::Plan(plan) => self.plan(d + 3, plan),
                    }
                }
            }
        }
    }

    fn evaluations(&mut self, d: usize, evals: &[TypeEvaluation]) {
        for eval in evals {
            match eval {
                TypeEvaluation::Extent(extent) => {
                    self.line(d, format!("Extent %{}", extent.binding.0));
                    self.expr(d + 1, extent.size);
                }
                TypeEvaluation::Operand(id) => self.child(d, "Operand", *id),
            }
        }
    }

    fn plan(&mut self, d: usize, plan: &InitializerPlan) {
        self.line(d, "InitializerPlan");
        for write in &plan.writes {
            let mut path = String::from("Write $");
            for (target, ty) in &write.path {
                let _ = write!(path, ".{target}:{}", self.ty(*ty));
            }
            self.line(d + 1, path);
            match &write.value {
                Planned::Element(id) => self.child(d + 2, "Element", *id),
                Planned::CodeUnits { literal, c } => {
                    self.line(d + 2, format!("CodeUnits {}", self.ty(*c)));
                    self.expr(d + 3, *literal);
                }
                Planned::Braced(c) => self.line(d + 2, format!("Braced {}", self.ty(*c))),
                Planned::Open(c) => self.line(d + 2, format!("Open {}", self.ty(*c))),
                Planned::Complex { c, parts } => {
                    self.line(d + 2, format!("Complex {}", self.ty(*c)));
                    self.args(d + 3, parts);
                }
            }
        }
    }

    fn stmts(&mut self, d: usize, ids: &[StmtId]) {
        for &id in ids {
            self.stmt(d, id)
        }
    }

    fn branch(&mut self, d: usize, label: &str, ids: &[StmtId]) {
        self.line(d, label);
        self.stmts(d + 1, ids);
    }

    fn stmt(&mut self, depth: usize, id: StmtId) {
        use StmtKind::*;
        let stmt = &self.types.hir[id];
        let site = self.site(&stmt.site);
        let d = depth + 1;
        macro_rules! node {
            ($($arg:tt)*) => { self.line(depth, format_args!("{}{site}",format_args!($($arg)*))) };
        }
        match &stmt.kind {
            Declaration(g) => {
                node!("Declaration");
                self.group(d, g)
            }
            NestedFunction { header, body } => {
                node!("NestedFunction");
                self.function(d, header, body)
            }
            Comment(_) => node!("Comment"),
            Pragma(p, placement) => node!("Pragma {placement:?} {p:?}"),
            Fallthrough => node!("Fallthrough"),
            Null => node!("Null"),
            Expr(e) => {
                node!("Expr");
                self.expr(d, *e)
            }
            Return(e) => {
                node!("Return");
                if let Some(e) = e {
                    self.expr(d, *e)
                }
            }
            Compound(body) => {
                node!("Compound");
                self.stmts(d, body)
            }
            MacroRegion {
                expansion,
                statements,
            } => {
                node!("MacroRegion {expansion:?}");
                self.stmts(d, statements)
            }
            If {
                condition,
                then_branch,
                else_branch,
            } => {
                node!("If");
                self.expr(d, *condition);
                self.branch(d, "Then", then_branch);
                if let Some(other) = else_branch {
                    self.branch(d, "Else", other)
                }
            }
            While {
                id,
                condition,
                body,
            } => {
                node!("While %{}", id.0);
                self.expr(d, *condition);
                self.branch(d, "Body", body)
            }
            DoWhile {
                id,
                condition,
                body,
            } => {
                node!("DoWhile %{}", id.0);
                self.branch(d, "Body", body);
                self.expr(d, *condition)
            }
            For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                node!("For %{}", id.0);
                self.branch(d, "Init", init);
                if let Some(e) = condition {
                    self.child(d, "Condition", *e)
                }
                if let Some(e) = increment {
                    self.child(d, "Increment", *e)
                }
                self.branch(d, "Body", body);
            }
            Switch {
                id,
                discriminant,
                body,
            } => {
                node!("Switch %{}", id.0);
                self.expr(d, *discriminant);
                self.branch(d, "Body", body)
            }
            Case {
                switch,
                start,
                end,
                body,
            } => {
                node!("Case %{}", switch.0);
                self.expr(d, *start);
                if let Some(e) = end {
                    self.child(d, "End", *e)
                }
                self.branch(d, "Body", body)
            }
            Default { switch, body } => {
                node!("Default %{}", switch.0);
                self.stmts(d, body)
            }
            Break(b) => node!("Break %{}", b.0),
            Continue(b) => node!("Continue %{}", b.0),
            Label { label, name, body } => {
                node!("Label %{} {name}", label.0);
                self.stmts(d, body)
            }
            Goto(b) => node!("Goto %{}", b.0),
            ComputedGoto(e) => {
                node!("ComputedGoto");
                self.expr(d, *e)
            }
            Asm(a) => {
                node!("Asm");
                self.asm(d, a)
            }
            MsAsm(a) => {
                node!("MsAsm instructions={}", a.instructions.len());
                let mut names: Vec<_> = a.names.iter().collect();
                names.sort_by_key(|(id, _)| id.0);
                for (id, name) in names {
                    let n = id.0;
                    match name {
                        Err(e) => self.error(d, e),
                        Ok(MsAsmName::Object(e)) => self.child(d, &format!("Object {n}"), *e),
                        Ok(MsAsmName::CLabel(b)) => self.line(d, format!("CLabel {n} %{}", b.0)),
                        Ok(MsAsmName::Function(b)) => {
                            self.line(d, format!("Function {n} %{}", b.0))
                        }
                        Ok(MsAsmName::Constant(c)) => self.line(d, format!("Constant {n} {c}")),
                        Ok(MsAsmName::Type(t)) => self.line(d, format!("Type {n} {}", self.ty(*t))),
                    }
                }
            }
            SehTry {
                leave,
                body,
                handler,
            } => {
                node!("SehTry %{}", leave.0);
                self.branch(d, "Body", body);
                match handler {
                    SehHandler::Except { filter, body } => {
                        self.child(d, "Filter", *filter);
                        self.branch(d, "Except", body)
                    }
                    SehHandler::Finally(body) => self.branch(d, "Finally", body),
                }
            }
            SehLeave(b) => node!("SehLeave %{}", b.0),
            Defer(body) => {
                node!("Defer");
                self.stmts(d, body)
            }
            Omp(omp) => {
                node!("Omp");
                self.omp(d, omp)
            }
        }
    }

    fn asm(&mut self, d: usize, a: &AsmStatement) {
        self.line(
            d,
            format!(
                "Template {:?} volatile={} inline={} goto={} basic={} labels={:?}",
                a.template, a.volatile, a.inline, a.goto, a.basic, a.labels
            ),
        );
        for out in &a.outputs {
            self.line(
                d,
                format!(
                    "Output {:?} {:?} read_write={} early_clobber={}",
                    out.name, out.constraint, out.read_write, out.early_clobber
                ),
            );
            self.expr(d + 1, out.place)
        }
        for input in &a.inputs {
            self.line(
                d,
                format!(
                    "Input {:?} {:?} tied={:?}",
                    input.name, input.constraint, input.tied_output
                ),
            );
            match &input.operand {
                AsmInputOperand::Value(id) => self.expr(d + 1, *id),
                AsmInputOperand::Memory { place, value, read } => {
                    self.line(d + 1, format!("Memory {}", self.ty(*read)));
                    self.expr(d + 2, *place);
                    match value {
                        Ok(id) => self.expr(d + 2, *id),
                        Err(e) => self.error(d + 2, e),
                    }
                }
            }
        }
    }

    fn omp(&mut self, d: usize, o: &OmpStatement) {
        let (parallel, nest) = match &o.shape {
            OmpShape::Parallel(p) => (Some(p), None),
            OmpShape::For(n) => (None, Some(n)),
            OmpShape::ParallelFor(p, n) => (Some(p), Some(n)),
        };
        if let Some(p) = parallel {
            self.line(d, format!("Parallel outer={:?}", p.outer));
            if let Some(e) = p.num_threads {
                self.child(d + 1, "NumThreads", e)
            }
            if let Some(e) = p.condition {
                self.child(d + 1, "Condition", e)
            }
        }
        for v in &o.private {
            self.line(
                d,
                format!(
                    "Private %{} -> %{} {} {} firstprivate={}",
                    v.original.0,
                    v.copy.0,
                    v.name,
                    self.ty(v.ty),
                    v.firstprivate
                ),
            );
        }
        if let Some(n) = nest {
            self.line(d, format!("For %{} nowait={}", n.id.0, n.nowait));
            if let Some(s) = &n.schedule {
                self.line(d + 1, format!("Schedule {:?} {:?}", s.kind, s.modifier));
                if let Some(id) = s.chunk {
                    self.child(d + 2, "Chunk", id)
                }
            }
            for l in &n.loops {
                self.line(
                    d + 1,
                    format!(
                        "Loop %{} {} {} {:?} step={} decrement={}{}",
                        l.variable.0,
                        l.name,
                        self.ty(l.ty),
                        l.compare,
                        self.ty(l.step_type),
                        l.decrement,
                        self.site(&l.site)
                    ),
                );
                match &l.start {
                    OmpLoopStart::Declared(ids) => self.branch(d + 2, "Declared", ids),
                    OmpLoopStart::Assigned(id) => self.child(d + 2, "Assigned", *id),
                }
                self.child(d + 2, "Upper", l.upper);
                if let Some(e) = l.step {
                    self.child(d + 2, "Step", e)
                }
            }
        }
        self.branch(d, "Body", &o.body)
    }

    fn step(&self, step: &Step) -> String {
        let kind = match step.kind {
            StepKind::Arithmetic => "Arithmetic".to_string(),
            StepKind::Cast(k) => format!("Cast({k:?})"),
        };
        format!("{kind} {:?} -> {}", step.reason, self.ty(step.to))
    }

    fn steps(&mut self, d: usize, label: &str, steps: &[Step]) {
        for step in steps {
            self.line(d, format!("{label} {}", self.step(step)))
        }
    }

    fn child(&mut self, d: usize, label: &str, id: ExprId) {
        self.line(d, label);
        self.expr(d + 1, id)
    }

    fn args(&mut self, d: usize, ids: &[ExprId]) {
        for &id in ids {
            self.expr(d, id)
        }
    }

    fn expr(&mut self, depth: usize, id: ExprId) {
        use ExprKind::*;
        let e = &self.types.hir[id];
        let ty = self.ty(e.ty);
        let site = self.site(&e.site);
        let d = depth + 1;
        macro_rules! node {
            ($($arg:tt)*) => { self.line(depth, format_args!("{} : {ty} {:?}{site}",format_args!($($arg)*),e.category)) };
        }
        match &e.kind {
            Var(b) => node!("Var %{}", b.0),
            Function(b) => node!("Function %{}", b.0),
            Constant {
                value,
                x87_extended,
                ..
            } => {
                node!("Constant {}", value.value.display(false));
                if let Some(bits) = x87_extended {
                    self.line(d, format!("x87 {bits:#x}"))
                }
            }
            Null => node!("Null"),
            StringLiteral(s) => node!("StringLiteral {s:?}"),
            PredefinedName(s) => node!("PredefinedName {s:?}"),
            Convert { step, operand } => {
                node!("Convert {}", self.step(step));
                self.expr(d, *operand)
            }
            Load(x) => {
                node!("Load");
                self.expr(d, *x)
            }
            Decay(x) => {
                node!("Decay");
                self.expr(d, *x)
            }
            Unary { op, operand } => {
                node!("Unary {op:?}");
                self.expr(d, *operand)
            }
            Not(x) => {
                node!("Not");
                self.expr(d, *x)
            }
            Binary { op, left, right } => {
                node!("Binary {op:?}");
                self.args(d, &[*left, *right])
            }
            Assign {
                target,
                value,
                stored_bits,
            } => {
                node!("Assign stored_bits={stored_bits:?}");
                self.args(d, &[*target, *value])
            }
            Update(u) => {
                node!(
                    "Update {:?} postfix={} computation={} stored_bits={:?}",
                    u.op,
                    u.postfix,
                    self.ty(u.computation),
                    u.stored_bits
                );
                self.expr(d, u.target);
                self.steps(d, "old", &u.old);
                if let Some(x) = u.value {
                    self.expr(d, x)
                }
                self.steps(d, "right", &u.right);
                self.line(d, format!("back {}", self.step(&u.back)));
            }
            Conditional {
                condition,
                then_value,
                shared,
                else_value,
            } => {
                node!("Conditional");
                self.expr(d, *condition);
                if let Some(x) = then_value {
                    self.child(d, "Then", *x)
                } else {
                    self.line(d, "Shared");
                    self.steps(d + 1, "step", shared);
                }
                self.child(d, "Else", *else_value)
            }
            Comma { left, right } => {
                node!("Comma");
                self.args(d, &[*left, *right])
            }
            Call {
                callee,
                arguments,
                signature,
            } => {
                match callee {
                    Callee::Direct(b) => node!("Call %{} {}", b.0, self.ty(*signature)),
                    Callee::Indirect(x) => {
                        node!("Call indirect {}", self.ty(*signature));
                        self.child(d, "Callee", *x)
                    }
                }
                self.args(d, arguments);
            }
            Builtin {
                builtin,
                arguments,
                signature,
                facts,
            } => {
                let name = match builtin {
                    BuiltinCallee::Clang(b) => b.name.to_owned(),
                    BuiltinCallee::Custom { name, .. } => name.to_string(),
                    BuiltinCallee::Atomic(a) => format!("{a:?}"),
                    BuiltinCallee::Va { builtin, microsoft } => {
                        format!("Va{builtin:?} microsoft={microsoft}")
                    }
                    BuiltinCallee::SourceLocation(b) => format!("SourceLocation {b:?}"),
                    BuiltinCallee::ConstantP => "ConstantP".into(),
                };
                let sig = signature.map_or(String::new(), |t| format!(" {}", self.ty(t)));
                node!("Builtin {name}{sig}");
                self.builtin_facts(d, facts);
                self.args(d, arguments)
            }
            Deref(x) => {
                node!("Deref");
                self.expr(d, *x)
            }
            AddressOf(x) => {
                node!("AddressOf");
                self.expr(d, *x)
            }
            LvalueCast { source, read } => {
                node!("LvalueCast");
                self.expr(d, *source);
                self.steps(d, "read", read)
            }
            Field {
                base,
                path,
                bit_width,
            } => {
                node!("Field {path:?} width={bit_width:?}");
                self.expr(d, *base)
            }
            Offset {
                pointer,
                index,
                index_first,
                negate,
                subscript,
            } => {
                node!("Offset index_first={index_first} negate={negate} subscript={subscript}");
                self.args(d, &[*pointer, *index])
            }
            VectorElement { vector, lane } => {
                node!("VectorElement");
                self.args(d, &[*vector, *lane])
            }
            Swizzle { vector, lanes } => {
                node!("Swizzle {lanes:?}");
                self.expr(d, *vector)
            }
            Cast {
                operand,
                evaluations,
            } => {
                node!("Cast");
                self.evaluations(d, evaluations);
                self.expr(d, *operand)
            }
            UnionCast {
                member,
                operand,
                evaluations,
            } => {
                node!("UnionCast member={member}");
                self.evaluations(d, evaluations);
                self.expr(d, *operand)
            }
            PendingCompoundLiteral { evaluations, plan } => {
                node!("PendingCompoundLiteral");
                self.evaluations(d, evaluations);
                if let Some(plan) = plan {
                    self.recorded_plan(d, plan)
                }
            }
            CompoundLiteral(c) => {
                node!(
                    "CompoundLiteral {:?} register={} align={:?}",
                    c.storage,
                    c.register,
                    c.alignment
                );
                self.evaluations(d, &c.evaluations);
                self.recorded_plan(d, &c.plan)
            }
            Layout { value, annotation } => node!("Layout {value:?} {annotation:?}"),
            VlaSize {
                of,
                measure,
                operand,
                evaluations,
            } => {
                node!("VlaSize {measure:?} {}", self.ty(*of));
                self.evaluations(d, evaluations);
                if let Some(x) = operand {
                    self.expr(d, *x)
                }
            }
            OffsetOf {
                offset,
                detail,
                runtime_indices,
            } => {
                node!("OffsetOf {offset} {detail:?}");
                for (index, stride) in runtime_indices {
                    self.child(d, &format!("Index stride={stride}"), *index)
                }
            }
            VaArg {
                list,
                convention,
                evaluations,
            } => {
                node!("VaArg {convention:?}");
                self.evaluations(d, evaluations);
                self.expr(d, *list)
            }
            BitCast(x) => {
                node!("BitCast");
                self.expr(d, *x)
            }
            ConvertVector { operand } => {
                node!("ConvertVector");
                self.expr(d, *operand)
            }
            LabelAddress(b) => node!("LabelAddress %{}", b.0),
            StatementExpression { body, result } => {
                node!("StatementExpression");
                match body {
                    Ok(b) => {
                        self.branch(d, "Leading", &b.leading);
                        if let Some(label) = b.labels {
                            self.stmt(d, label)
                        }
                        if let Some(x) = result {
                            self.child(d, "Result", *x)
                        }
                        self.branch(d, "Trailing", &b.trailing);
                    }
                    Err(e) => self.error(d, e),
                }
            }
            BlockLiteral {
                signature,
                outer,
                body,
            } => {
                node!("BlockLiteral {} outer={outer:?}", self.ty(*signature));
                match body {
                    Ok(b) => {
                        self.parameters(d, &b.parameters);
                        self.branch(d, "Body", &b.statements)
                    }
                    Err(e) => self.error(d, e),
                }
            }
            LibraryAssert { assert, expansion } => {
                node!("LibraryAssert");
                self.assertion(d, assert);
                self.child(d, "Expansion", *expansion)
            }
            DiscardedAssert { assert, expansion } => {
                node!("DiscardedAssert");
                if let Some(a) = assert {
                    self.assertion(d, a)
                }
                self.child(d, "Expansion", *expansion)
            }
            LibraryCall {
                function,
                signature,
                returned,
                arguments,
                expansion,
            } => {
                node!(
                    "LibraryCall %{} {} returned={}",
                    function.0,
                    self.ty(*signature),
                    self.ty(*returned)
                );
                self.args(d, arguments);
                self.child(d, "Expansion", *expansion)
            }
        }
    }

    fn recorded_plan(&mut self, d: usize, plan: &super::super::initializer::RecordedPlan) {
        match plan {
            Ok(p) => self.plan(d, p),
            Err(e) => self.error(d, e),
        }
    }

    fn assertion(&mut self, d: usize, a: &Assert) {
        self.line(
            d,
            format!(
                "Assert {:?} message={:?} debug_only={}",
                a.spelling, a.message, a.debug_only
            ),
        );
        if let Some(x) = a.condition {
            self.expr(d + 1, x)
        }
    }

    fn builtin_facts(&mut self, d: usize, facts: &BuiltinFacts) {
        match facts {
            BuiltinFacts::None => (),
            BuiltinFacts::Clang {
                declaration,
                fold,
                literal,
            } => {
                let fold = match fold {
                    None => "none",
                    Some(BuiltinFold::Bit(_)) => "bit",
                    Some(BuiltinFold::Constant(_)) => "constant",
                    Some(BuiltinFold::NonLiteralString) => "nonliteral",
                };
                self.line(
                    d,
                    format!(
                        "Clang declaration={declaration:?} fold={fold} literal={}",
                        literal.is_some()
                    ),
                );
            }
            BuiltinFacts::CfString(s) => self.line(d, format!("CfString literal={}", s.is_some())),
            BuiltinFacts::ObjectSize { kind, counted } => {
                self.line(d, format!("ObjectSize {kind}"));
                if let Some(c) = counted {
                    self.counted(d + 1, c)
                }
            }
            BuiltinFacts::CountedByRef(c) => {
                self.line(d, "CountedByRef");
                if let Some(c) = c {
                    self.counted(d + 1, c)
                }
            }
            BuiltinFacts::Shuffle { ty, lanes } => {
                self.line(d, format!("Shuffle {} {lanes:?}", self.ty(*ty)))
            }
            BuiltinFacts::ConstantP { comma, constant } => {
                self.line(d, format!("ConstantP comma={comma} constant={constant}"))
            }
            BuiltinFacts::Atomic(a) => self.line(d, format!("Atomic {a:?}")),
            BuiltinFacts::SourceLocation(s) => {
                self.line(d, format!("SourceLocation{}", self.site(s)))
            }
        }
    }

    fn counted(&mut self, d: usize, c: &CountedArgument) {
        self.line(d, format!("Counter {:?}", c.counter));
        self.child(d + 1, "Member", c.member);
        self.child(d + 1, "Base", c.base);
        if let Some(i) = c.index {
            self.child(d + 1, "Index", i)
        }
    }
}
