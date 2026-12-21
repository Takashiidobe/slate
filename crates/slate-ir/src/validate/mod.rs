mod types;

use crate::{
    ast::{Loc, MacroExpansionId, NodeId, Span},
    *,
};
use std::collections::{HashMap, HashSet};
use std::sync::OnceLock;

#[derive(Debug, thiserror::Error, miette::Diagnostic)]
#[error("{function}{location}: {rule}", location=.node.map_or_else(String::new, |n|format!(" node {}",n.0)))]
pub struct Violation {
    pub function: String,
    pub node: Option<NodeId>,
    pub loc: Option<Loc>,
    pub rule: String,
}

pub fn enabled() -> bool {
    static ENABLED: OnceLock<bool> = OnceLock::new();
    *ENABLED.get_or_init(|| std::env::var_os("SLATE_VALIDATE_IR").is_some_and(|v| v != "0"))
}

pub fn validate(module: &Module) -> Result<(), Violation> {
    let mut check = Check {
        module,
        definitions: HashMap::new(),
        functions: HashSet::new(),
        nested: Vec::new(),
        bindings: HashMap::new(),
        locals: Vec::new(),
        scopes: Vec::new(),
        branches: Vec::new(),
        names: Vec::new(),
        atomic_byte: None,
        nodes: HashSet::new(),
        duplicate: None,
        expansions: Vec::new(),
        locs: Vec::new(),
        error: None,
    };
    check.module()?;
    walk_module_ref(module, &mut check);
    check.error.or(check.duplicate).map_or(Ok(()), Err)
}

struct Check<'a> {
    module: &'a Module,
    definitions: HashMap<TypeId, &'a TypeDefinitionKind>,
    functions: HashSet<BindingId>,
    bindings: HashMap<BindingId, Type>,
    locals: Vec<BindingId>,
    nested: Vec<BindingId>,
    scopes: Vec<(usize, usize)>,
    branches: Vec<(NodeId, usize)>,
    names: Vec<String>,
    atomic_byte: Option<NodeId>,
    nodes: HashSet<NodeId>,
    expansions: Vec<MacroExpansionId>,
    locs: Vec<Loc>,
    error: Option<Violation>,
    duplicate: Option<Violation>,
}

impl Check<'_> {
    fn definition(&self, t: &Type) -> Option<&TypeDefinitionKind> {
        let Type::Defined(id) = t else { return None };
        self.definitions.get(id).copied()
    }

    fn size(&self, t: &Type) -> Option<u64> {
        match self.definition(t) {
            Some(TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            }) => Some(layout.size),
            Some(TypeDefinitionKind::Enum {
                layout: Some(layout),
                ..
            }) => Some(layout.size_bytes),
            _ => match t {
                Type::Array {
                    element,
                    length: Some(n),
                } => self.size(element)?.checked_mul(*n),
                Type::Pointer { space, .. } => {
                    Some(self.module.target.pointer_storage(*space).size_bytes)
                }
                _ => self
                    .module
                    .target
                    .storage_of(t.clone())
                    .ok()
                    .map(|l| l.size_bytes),
            },
        }
    }

    fn module(&mut self) -> Result<(), Violation> {
        let m = self.module;
        let pointer = m.target.pointer;
        if pointer.size_bytes.checked_mul(8) != Some(m.target.pointer_width.into())
            || !pointer.alignment_bytes.is_power_of_two()
            || !m.alloca.alignment.is_power_of_two()
        {
            return Err(Violation {
                function: "module".into(),
                node: None,
                loc: None,
                rule: "invalid pointer or alloca layout".into(),
            });
        }
        for d in &m.types {
            self.node(d.id);
            if self.definitions.insert(d.value.id, &d.kind).is_some() {
                self.fail(d.id, "duplicate type id")
            }
        }
        for d in &m.types {
            if let TypeDefinitionKind::Record {
                kind,
                fields: Some(fields),
                layout: Some(l),
            } = &d.kind
            {
                let ms_empty = m.target.os == target_info::TargetOs::Windows
                    && l.size == 4
                    && fields.iter().all(|f| {
                        matches!(
                            f.ty,
                            Type::Array {
                                length: Some(0),
                                ..
                            }
                        )
                    });
                if !l.align.is_power_of_two()
                    || (!ms_empty && !l.size.is_multiple_of(l.align))
                    || l.offsets.len() != fields.len()
                    || l.offsets.iter().any(|&o| o > l.size)
                {
                    self.fail(d.id, "invalid record alignment, size or field offsets")
                }
                for (f, &offset) in fields.iter().zip(&l.offsets) {
                    self.node(f.id);
                    if matches!(kind, RecordKind::Union) && offset != 0 {
                        self.fail(f.id, "nonzero union field offset");
                    }
                    if f.bit_width.is_none()
                        && let Some(size) = self.size(&f.ty)
                        && size > l.size.saturating_sub(offset)
                    {
                        self.fail(
                            f.id,
                            format!("field {} at {offset} exceeds record size {}", f.ty, l.size),
                        );
                    }
                }
                if l.bit_units
                    .iter()
                    .any(|u| u.offset > l.size || u.size > l.size - u.offset)
                    || l.field_units
                        .iter()
                        .flatten()
                        .any(|&index| index >= l.bit_units.len())
                {
                    self.fail(d.id, "invalid bit-field storage unit")
                }
            }
        }
        let mut defined = HashSet::new();
        for d in &m.types {
            if let TypeDefinitionKind::Enum {
                enumerators: Some(enumerators),
                ..
            } = &d.kind
            {
                for e in enumerators {
                    if !defined.insert(e.value.id) {
                        self.fail(e.id, format!("binding %{} defined twice", e.value.id.0));
                    }
                }
            }
        }
        for g in &m.globals {
            self.node(g.id);
            if !defined.insert(g.variable.id) {
                self.fail(g.id, format!("binding %{} defined twice", g.variable.id.0));
            }
            self.bindings.insert(g.variable.id, g.variable.ty.clone());
        }
        for f in &m.functions {
            self.node(f.id);
            if !defined.insert(f.value.id) {
                self.fail(f.id, format!("binding %{} defined twice", f.value.id.0));
            }
            self.functions.insert(f.value.id);
        }
        self.error.take().map_or(Ok(()), Err)
    }

    fn fail(&mut self, id: NodeId, rule: impl Into<String>) {
        self.error.get_or_insert_with(|| Violation {
            function: self
                .names
                .last()
                .cloned()
                .unwrap_or_else(|| "module".into()),
            node: Some(id),
            loc: self.locs.last().copied(),
            rule: rule.into(),
        });
    }

    fn node(&mut self, id: NodeId) {
        if !self.nodes.insert(id) && self.duplicate.is_none() {
            self.duplicate = Some(Violation {
                function: self
                    .names
                    .last()
                    .cloned()
                    .unwrap_or_else(|| "module".into()),
                node: Some(id),
                loc: self.locs.last().copied(),
                rule: "duplicate node id".into(),
            });
        }
    }

    fn enter(&mut self, id: NodeId) {
        self.node(id);
        if let Some(wraps) = self.module.macro_values.get(&id) {
            for &wrap in wraps.iter().rev() {
                match wrap {
                    MacroWrap::Value(e) => self.expand(id, e),
                    MacroWrap::Argument { expansion, .. }
                        if !self.expansions.contains(&expansion)
                            && !self.module.macro_rejections.contains_key(&expansion) =>
                    {
                        self.fail(
                            id,
                            format!("macro argument outside expansion {expansion:?}"),
                        )
                    }
                    _ => {}
                }
            }
        }
    }

    fn exit(&mut self, id: NodeId) {
        if let Some(wraps) = self.module.macro_values.get(&id) {
            for wrap in wraps {
                if matches!(wrap, MacroWrap::Value(_)) {
                    self.expansions.pop();
                }
            }
        }
    }

    fn expand(&mut self, id: NodeId, e: MacroExpansionId) {
        if e.0 as usize >= self.module.macros.expansions.len() || self.expansions.contains(&e) {
            self.fail(id, "invalid macro expansion")
        }
        self.expansions.push(e);
    }

    fn bind(&mut self, id: BindingId, ty: &Type) {
        self.locals.push(id);
        self.bindings.insert(id, ty.clone());
    }

    fn declarations(&mut self, body: &[Span<Statement>]) {
        // nested functions can have forward declarations that are absent from IR
        for s in body {
            if let Statement::NestedFunction(n) = &s.value
                && self.functions.insert(n.function.id)
            {
                self.nested.push(n.function.id);
            }
        }
    }

    fn open(&mut self) {
        self.scopes.push((self.locals.len(), self.nested.len()));
    }
    fn close(&mut self) {
        let Some((mark, functions)) = self.scopes.pop() else {
            return;
        };
        for f in self.nested.drain(functions..) {
            self.functions.remove(&f);
        }
        self.retire(mark);
    }

    fn retire(&mut self, mark: usize) {
        for local in self.locals.drain(mark.min(self.locals.len())..) {
            self.bindings.remove(&local);
        }
    }
}

fn scoped(s: &Statement) -> bool {
    use Statement::*;
    matches!(
        s,
        Block(_)
            | LabeledBlock { .. }
            | If { .. }
            | For { .. }
            | While { .. }
            | DoWhile { .. }
            | Switch { .. }
            | OmpParallel(_)
            | OmpFor(_)
            | Defer(_)
            | SehTry { .. }
    )
}

impl ReadVisitor for Check<'_> {
    fn function(&mut self, f: &Function, _: &[BlockCapture]) {
        self.names.push(format!("@{}", f.name));
        self.open();
        if let Some(body) = &f.body {
            self.declarations(body)
        }
        if let Parameters::Prototype { fixed, .. } = &f.parameters {
            for p in fixed {
                self.node(p.id);
                self.bind(p.value.id, &p.ty);
            }
        }
    }

    fn leave_function(&mut self, _: &Function) {
        self.close();
        self.names.pop();
    }

    fn enter_span(&mut self, s: &Span<Statement>) {
        self.locs.push(s.expansion);
        self.node(s.id);
        if let Some(&(first, mark)) = self.branches.last()
            && first == s.id
        {
            self.retire(mark);
            self.branches.pop();
        }
        if scoped(s) {
            self.open()
        }
        match &s.value {
            Statement::Let(v) => self.bind(v.id, &v.ty),
            Statement::Temporary { id, ty, .. } => self.bind(*id, ty),
            Statement::If {
                init, else_body, ..
            } => {
                walk_statements_ref(init, self);
                if let Some(first) = else_body.as_ref().and_then(|body| body.first()) {
                    self.branches.push((first.id, self.locals.len()));
                }
            }
            Statement::Switch { init, .. } => walk_statements_ref(init, self),
            Statement::MacroExpansion { expansion, body } => {
                self.expand(s.id, *expansion);
                self.declarations(body)
            }
            Statement::Block(body) | Statement::LabeledBlock { body, .. } => {
                self.declarations(body)
            }
            Statement::NestedFunction(n) if self.functions.insert(n.function.id) => {
                self.nested.push(n.function.id)
            }
            Statement::OmpFor(omp) => {
                for private in &omp.private {
                    self.bind(private.copy.id, &private.copy.ty)
                }
                for l in &omp.loops {
                    self.bind(l.variable.id, &l.variable.ty)
                }
            }
            Statement::OmpParallel(omp) => {
                for private in &omp.private {
                    self.bind(private.copy.id, &private.copy.ty)
                }
            }
            _ => {}
        }
    }

    fn leave_span(&mut self, s: &Span<Statement>) {
        self.locs.pop();
        if scoped(s) {
            self.close()
        }
        if matches!(s.value, Statement::MacroExpansion { .. }) {
            self.expansions.pop();
        }
    }

    fn value(&mut self, v: &Value) {
        self.locs.push(v.node.expansion);
        self.enter(v.node.id);
        self.check_value(v);
    }

    fn leave_value(&mut self, v: &Value) {
        if matches!(
            v.node.value,
            ValueKind::StatementExpression(_) | ValueKind::Capture { .. }
        ) {
            self.close()
        }
        self.exit(v.node.id);
        self.locs.pop();
    }

    fn place(&mut self, p: &Place) {
        self.enter(p.id);
        self.check_place(p);
    }

    fn leave_place(&mut self, p: &Place) {
        self.exit(p.id)
    }
}
