mod expr;
mod stmt;

use expr::{Arg, exprs};

use super::super::hir::*;
use super::super::typer::{Step, StepKind};
use super::{QualType, ResolveError, TypeResolver};
use crate::ast::StorageClass;
use crate::ir::{BindingId, StorageDuration};
use std::fmt::{Display, Write};

impl super::super::Sema<'_> {
    pub fn dump_hir(&self, show_spans: bool) -> Result<String, ResolveError> {
        let mut p = Printer {
            types: &self.types,
            show_spans,
            output: String::new(),
            depth: 0,
            flat: false,
        };
        p.push("hir");
        p.open();
        for item in &self.items {
            p.item(item.checked_item()?);
        }
        p.close();
        p.push("\n");
        Ok(p.output)
    }
}

struct Printer<'a> {
    types: &'a TypeResolver,
    show_spans: bool,
    output: String,
    depth: usize,
    flat: bool,
}

fn quoted(text: &str) -> String {
    format!("\"{}\"", text.escape_debug())
}

fn storage(duration: StorageDuration) -> &'static str {
    match duration {
        StorageDuration::Automatic => "automatic",
        StorageDuration::Static => "static",
        StorageDuration::Thread => "thread",
    }
}

impl Printer<'_> {
    fn push(&mut self, text: impl Display) {
        let _ = write!(self.output, "{text}");
    }

    fn start(&mut self, text: impl Display) {
        let _ = write!(self.output, "{:width$}{text}", "", width = self.depth * 4);
    }

    fn open(&mut self) {
        self.push(" {\n");
        self.depth += 1;
    }

    fn close(&mut self) {
        self.depth -= 1;
        self.start("}");
    }

    fn end(&mut self) {
        self.push(";\n");
    }

    fn finish(&mut self, block: bool) {
        self.push(if block { "\n" } else { ";\n" })
    }

    fn flag(&mut self, name: &str, enabled: bool) {
        if enabled {
            self.push(format_args!(" [{name}]"))
        }
    }

    fn attr(&mut self, name: &str, value: impl Display) {
        self.push(format_args!(" [{name}={value}]"))
    }

    fn optional(&mut self, name: &str, value: Option<impl Display>) {
        if let Some(value) = value {
            self.attr(name, value)
        }
    }

    fn ids(&mut self, label: &str, ids: &[BindingId]) {
        if ids.is_empty() {
            return;
        }
        self.push(format_args!(" [{label}="));
        for (i, id) in ids.iter().enumerate() {
            self.separator(i);
            self.push(format_args!("%{}", id.0));
        }
        self.push("]");
    }

    fn separator(&mut self, index: usize) {
        if index != 0 {
            self.push(", ")
        }
    }

    fn site_text(site: &Site) -> String {
        let s = site.spelling;
        let e = site.expansion;
        let mut text = format!("@{}:{}+{}", s.file.0, s.offset, s.length);
        if s != e {
            let _ = write!(text, " expanded@{}:{}+{}", e.file.0, e.offset, e.length);
        }
        text
    }

    fn site(&mut self, site: &Site) {
        if self.show_spans {
            self.push(format_args!(" {}", Self::site_text(site)));
        }
    }

    fn other_site(&mut self, site: &Site, shown: &Site) {
        if site.spelling != shown.spelling || site.expansion != shown.expansion {
            self.site(site)
        }
    }

    fn ty(&self, ty: QualType) -> String {
        let t = self.types.render(ty);
        if t.spelling == t.canonical {
            quoted(&t.spelling)
        } else {
            format!("{} aka {}", quoted(&t.spelling), quoted(&t.canonical))
        }
    }

    fn attr_ty(&mut self, name: &str, ty: QualType) {
        let t = self.types.render(ty);
        if t.spelling == t.canonical {
            self.attr(name, quoted(&t.spelling))
        } else {
            self.attr(
                name,
                format_args!("({} aka {})", quoted(&t.spelling), quoted(&t.canonical)),
            )
        }
    }

    fn distinct_type(&mut self, name: &str, ty: QualType, other: QualType) {
        if ty != other {
            self.attr_ty(name, other)
        }
    }

    fn error(&mut self, e: &ResolveError) {
        self.push(format_args!("error({})", quoted(&e.to_string())));
    }

    fn item(&mut self, item: &Item) {
        self.start("");
        let block = match &item.kind {
            ItemKind::Empty => {
                self.push("empty");
                self.site(&item.site);
                false
            }
            ItemKind::Pragma(p) => {
                self.pragma(p);
                self.site(&item.site);
                false
            }
            ItemKind::Asm(Ok(a)) => self.asm(a, &item.site),
            ItemKind::Declaration(Ok(g)) => self.group(g, &item.site),
            ItemKind::Function(Ok(b)) => {
                self.function(&b.header, &b.statements, &b.nested, &item.site);
                true
            }
            ItemKind::Asm(Err(e)) | ItemKind::Declaration(Err(e)) | ItemKind::Function(Err(e)) => {
                self.error(e);
                self.site(&item.site);
                false
            }
        };
        self.finish(block);
    }

    fn class(&mut self, class: StorageClass) {
        if class != StorageClass::None {
            self.attr("class", class.as_str())
        }
    }

    fn function(
        &mut self,
        h: &FunctionHeader,
        body: &CheckedStatements,
        nested: &[NestedScope],
        site: &Site,
    ) {
        self.push(format_args!("fn %{} @{}", h.binding.0, h.name));
        self.parameters(&h.parameters);
        self.push(format_args!(": {}", self.ty(h.ty)));
        self.distinct_type("redeclared", h.ty, h.redeclared);
        self.class(h.storage);
        self.attr("linkage", h.linkage);
        self.facts(&h.facts);
        if !body.local_types.is_empty() {
            self.attr(
                "local_types",
                format_args!("{}..{}", body.local_types.start, body.local_types.end),
            );
        }
        self.site(site);
        self.open();
        for scope in nested {
            self.start(format_args!(
                "nested_scope %{} = %{}..%{}",
                scope.id.0, scope.range.start, scope.range.end
            ));
            self.ids("references", &scope.references);
            self.end();
        }
        self.stmts(&body.ids);
        if let Some(e) = &body.error {
            self.start("");
            self.error(e);
            self.end()
        }
        self.close();
    }

    fn facts(&mut self, f: &FunctionFacts) {
        self.flag("inline", f.inline);
        self.flag("noreturn", f.noreturn);
        self.flag("extern", f.declared_extern);
        self.optional("align", f.alignment);
        for attr in &f.new_rendered_attributes {
            self.attr("attribute", quoted(attr))
        }
    }

    fn parameters(&mut self, params: &Parameters) {
        let Parameters::Prototype {
            forward,
            fixed,
            variadic,
        } = params
        else {
            self.push("(?)");
            return;
        };
        self.push("(");
        for p in forward {
            self.push(format_args!(
                "forward %{}: {}; ",
                p.binding.0,
                self.ty(p.ty)
            ));
        }
        for (i, p) in fixed.iter().enumerate() {
            self.separator(i);
            if let Some(id) = p.binding {
                self.push(format_args!("%{} ", id.0))
            }
            self.push(format_args!(
                "{}: {}",
                p.name.as_deref().unwrap_or("_"),
                self.ty(p.ty)
            ));
            self.flag("register", p.register);
            self.optional("align", p.alignment);
            if let Some(p) = &p.promoted {
                self.attr_ty("promoted", p.ty);
                self.steps("steps", &p.steps);
            }
            self.evaluations(&p.evaluations);
            self.site(&p.site);
        }
        if *variadic {
            self.separator(fixed.len());
            self.push("...")
        }
        self.push(")");
    }

    fn group(&mut self, g: &DeclGroup, outer: &Site) -> bool {
        self.push("decl");
        self.class(g.storage);
        if let Some(id) = g.tag {
            self.attr("tag", format_args!("!{}", id.0));
            self.flag("definition", g.tag_definition.is_some());
        }
        self.evaluations(&g.evaluations);
        self.site(&g.site);
        self.other_site(outer, &g.site);
        if g.declarators.is_empty() {
            return false;
        }
        self.open();
        for &id in &g.declarators {
            let decl = &self.types.hir[id];
            let name = decl.name.as_deref().unwrap_or("_");
            match &decl.kind {
                Err(e) => {
                    self.start(format_args!("{name} = "));
                    self.error(e)
                }
                Ok(DeclKind::Typedef { alias, ty }) => self.start(format_args!(
                    "typedef !{} {name} = {}",
                    alias.0,
                    self.ty(*ty)
                )),
                Ok(DeclKind::Function(f)) => {
                    self.start(format_args!("fn %{} @{name}", f.binding.0));
                    if let Some(params) = &f.parameters {
                        self.parameters(params)
                    }
                    self.push(format_args!(": {}", self.ty(f.ty)));
                    self.distinct_type("redeclared", f.ty, f.redeclared);
                    if let Some(info) = &f.declared {
                        self.attr("linkage", info.linkage);
                        self.facts(&info.facts);
                    }
                }
                Ok(DeclKind::Object(o)) => {
                    let p = &o.properties;
                    self.start(format_args!(
                        "object %{} {name}: {}",
                        o.binding.0,
                        self.ty(o.ty)
                    ));
                    self.distinct_type("merged", o.ty, o.merged);
                    self.attr("storage", storage(p.storage));
                    self.optional("linkage", p.linkage);
                    self.flag("definition", p.definition);
                    self.flag("constexpr", p.constexpr);
                    self.flag("register", p.is_register);
                }
            }
            self.evaluations(&decl.evaluations);
            self.site(&decl.site);
            if let Ok(DeclKind::Object(o)) = &decl.kind {
                match &o.initializer {
                    ObjectInitializer::None => (),
                    ObjectInitializer::ZeroFill => self.push(" = zero_fill"),
                    ObjectInitializer::Plan(plan) => {
                        self.push(" = ");
                        self.plan(plan)
                    }
                }
            }
            self.end();
        }
        self.close();
        true
    }

    fn evaluations(&mut self, evals: &[TypeEvaluation]) {
        for eval in evals {
            match eval {
                TypeEvaluation::Extent(e) => {
                    self.push(format_args!(" [extent %{} = ", e.binding.0));
                    self.expr(e.size)
                }
                TypeEvaluation::Operand(id) => {
                    self.push(" [evaluate ");
                    self.expr(*id)
                }
            }
            self.push("]");
        }
    }

    fn plan(&mut self, plan: &InitializerPlan) {
        self.push("init");
        if plan.writes.is_empty() {
            self.push(" {}");
            return;
        }
        self.open();
        for write in &plan.writes {
            self.start("write $");
            for (target, ty) in &write.path {
                self.push(format_args!(".{target}<{}>", self.ty(*ty)));
            }
            self.push(" = ");
            match &write.value {
                Planned::Element(id) => self.expr(*id),
                Planned::CodeUnits { literal, c } => {
                    self.operation("code_units", &self.ty(*c), &[Arg::Expr(*literal)])
                }
                Planned::Braced(c) => self.push(format_args!("braced<{}>", self.ty(*c))),
                Planned::Open(c) => self.push(format_args!("open<{}>", self.ty(*c))),
                Planned::Complex { c, parts } => {
                    self.operation("complex", &self.ty(*c), &exprs(parts))
                }
            }
            self.end();
        }
        self.close();
    }
}
