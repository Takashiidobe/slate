use crate::ast::{
    AlignAsOperand, ArraySize, Attribute, Decl, DeclKind, Declaration, Declarator, EnumItemKind,
    Expr, ExprKind, Initializer, InitializerItem, Loc, OmpClause, OmpDataSharing, OmpDirective,
    ParameterList, SehHandler, Span, Stmt, StmtKind, StorageClass, TagBody, TagId as AstTagId,
    TagSpecifier, TranslationUnit, TypeName, TypeOfOperand, TypeSpecifier, omp_loop_nest,
};
use crate::compiler_args::CompilerFlavor;
use crate::dialect::Dialect;
use crate::ir::{Binding, BindingId, BindingKind, Reference};
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};

#[derive(Debug, Clone, thiserror::Error)]
pub enum ResolveError {
    #[error("unresolved {namespace} name `{name}`")]
    Unresolved {
        namespace: &'static str,
        name: String,
        loc: Loc,
    },
    #[error("duplicate {namespace} name `{name}`")]
    Duplicate {
        namespace: &'static str,
        name: String,
        loc: Loc,
    },
}

impl ResolveError {
    pub fn loc(&self) -> Loc {
        match self {
            Self::Unresolved { loc, .. } | Self::Duplicate { loc, .. } => *loc,
        }
    }
}

pub struct ItemResolution {
    pub(super) checked: Option<super::hir::Item>,
    pub declared: std::ops::Range<u32>,
    pub references: std::ops::Range<usize>,
    pub(super) nested_references: Vec<(crate::ast::NodeId, std::ops::Range<usize>)>,
    pub errors: Vec<ResolveError>,
}

#[derive(Clone)]
struct Entry {
    id: BindingId,
    kind: BindingKind,
    display_name: String,
}

#[derive(Debug, Clone, Default)]
pub struct NameResolution {
    pub bindings: Vec<Span<Binding>>,
    pub references: Vec<Span<Reference>>,
    pub label_definitions: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub declarations: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub tags: foldhash::HashMap<crate::ast::TagId, BindingId>,
    pub implicit_functions: foldhash::HashSet<BindingId>,
    pub ms_asm_members: foldhash::HashMap<crate::ast::NodeId, BindingId>,
    pub overload_sets: foldhash::HashMap<BindingId, Vec<BindingId>>,
    pub passes_object_size: foldhash::HashSet<BindingId>,
    pub builtin_typedefs: foldhash::HashMap<String, BindingId>,
    pub openmp_outer_references: foldhash::HashMap<crate::ast::NodeId, Vec<Span<BindingId>>>,
    pub openmp_iteration_copies: foldhash::HashMap<BindingId, BindingId>,
    pub block_ranges: foldhash::HashMap<crate::ast::NodeId, std::ops::Range<u32>>,
    pub nested_function_ranges: foldhash::HashMap<crate::ast::NodeId, std::ops::Range<u32>>,
    pub discarded_asserts: foldhash::HashMap<crate::ast::NodeId, crate::ast::DiscardedAssert>,
    pub library_calls: foldhash::HashMap<crate::ast::NodeId, BindingId>,
}

impl std::fmt::Display for NameResolution {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        for binding in &self.bindings {
            writeln!(
                formatter,
                "bind {} {} = %{}",
                kind_name(binding.kind),
                binding.display_name,
                binding.value.id.0
            )?;
        }
        for reference in &self.references {
            writeln!(
                formatter,
                "ref {} {} -> %{}",
                kind_name(reference.kind),
                reference.display_name,
                reference.binding.0
            )?;
        }
        Ok(())
    }
}

fn kind_name(kind: BindingKind) -> &'static str {
    match kind {
        BindingKind::Object => "object",
        BindingKind::Function => "function",
        BindingKind::Parameter => "parameter",
        BindingKind::Typedef => "typedef",
        BindingKind::Enumerator => "enumerator",
        BindingKind::Tag => "tag",
        BindingKind::Label => "label",
    }
}

pub fn resolve_items(unit: &TranslationUnit) -> (NameResolution, Vec<ItemResolution>) {
    let mut resolver = Resolver::new(unit);
    let items = unit.decls.iter().map(|decl| resolver.item(decl)).collect();
    (resolver.resolution, items)
}

struct ScopeStack {
    file: HashMap<String, Entry>,
    nested: Vec<HashMap<String, Entry>>,
}

impl ScopeStack {
    fn new() -> Self {
        Self {
            file: HashMap::new(),
            nested: Vec::new(),
        }
    }

    fn depth(&self) -> usize {
        self.nested.len() + 1
    }

    fn is_file_scope(&self) -> bool {
        self.nested.is_empty()
    }

    fn innermost(&self) -> &HashMap<String, Entry> {
        self.nested.last().unwrap_or(&self.file)
    }

    fn innermost_mut(&mut self) -> &mut HashMap<String, Entry> {
        self.nested.last_mut().unwrap_or(&mut self.file)
    }

    fn file_mut(&mut self) -> &mut HashMap<String, Entry> {
        &mut self.file
    }

    fn push(&mut self) {
        self.nested.push(HashMap::new());
    }

    fn pop(&mut self) {
        self.nested.pop();
    }

    fn truncate_to_file(&mut self) {
        self.nested.clear();
    }

    fn innermost_first(&self) -> impl Iterator<Item = (usize, &HashMap<String, Entry>)> {
        let innermost = self.nested.len();
        self.nested
            .iter()
            .rev()
            .chain(std::iter::once(&self.file))
            .enumerate()
            .map(move |(distance, scope)| (innermost - distance, scope))
    }

    fn lookup(&self, name: &str) -> Option<&Entry> {
        self.innermost_first()
            .find_map(|(_, scope)| scope.get(name))
    }
}

struct Resolver {
    control_scopes: bool,
    resolution: NameResolution,
    nested_references: Vec<(crate::ast::NodeId, std::ops::Range<usize>)>,
    ordinary: ScopeStack,
    tags: ScopeStack,
    labels: HashMap<String, Entry>,
    local_labels: ScopeStack,
    local_label_declarations: HashMap<crate::ast::NodeId, Entry>,
    ms_asm_labels: HashMap<String, Option<Entry>>,
    defined_labels: HashSet<BindingId>,
    collecting_labels: bool,
    collected_tags: HashSet<AstTagId>,
    tag_ids: HashMap<AstTagId, Entry>,
    display_counts: HashMap<String, u32>,
    unit_tags: HashMap<AstTagId, Span<crate::ast::TagDefinition>>,
    linked: HashMap<String, Entry>,
    implicit_builtin_calls: HashMap<&'static str, Vec<Span<()>>>,
    flavor: CompilerFlavor,
    dialect: Dialect,
    next_id: u32,
    errors: Vec<ResolveError>,
    omp_regions: Vec<OmpRegionFrame>,
    discarded_asserts: HashMap<crate::ast::NodeId, crate::ast::DiscardedAssert>,
    library_roots: HashMap<crate::ast::NodeId, String>,
}

struct OnlyVisibleNames<'r>(&'r Resolver);

impl OnlyVisibleNames<'_> {
    fn calls_builtin(&self, callee: &Expr) -> bool {
        matches!(&callee.value, ExprKind::Identifier(name)
            if name.starts_with("__builtin_")
                && self.0.lookup_ordinary(name).is_none()
                && super::builtins::clang_builtin(name, &self.0.dialect).is_some())
    }
}

impl Visitor for OnlyVisibleNames<'_> {
    type Error = ();

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), ()> {
        match &expr.value {
            ExprKind::Identifier(name) if self.0.lookup_ordinary(name).is_none() => Err(()),
            ExprKind::Call { callee, arguments } if self.calls_builtin(callee) => arguments
                .iter()
                .try_for_each(|argument| self.visit_expr(argument)),
            _ => crate::visit::walk_expr(self, expr),
        }
    }

    fn visit_type_specifier(&mut self, ty: &TypeSpecifier) -> Result<(), ()> {
        match ty {
            TypeSpecifier::Named(name) if self.0.lookup_ordinary(&name.value).is_none() => Err(()),
            TypeSpecifier::Tag(TagSpecifier::Reference { name, .. })
                if self.0.tags.lookup(&name.value).is_none() =>
            {
                Err(())
            }
            TypeSpecifier::Tag(TagSpecifier::Definition(_)) => Err(()),
            _ => crate::visit::walk_type_specifier(self, ty),
        }
    }

    fn visit_declarator(&mut self, declarator: &Declarator) -> Result<(), ()> {
        match declarator {
            Declarator::Function { parameters, .. } if !parameters.parameters().is_empty() => {
                Err(())
            }
            _ => crate::visit::walk_declarator(self, declarator),
        }
    }
}

struct OmpRegionFrame {
    depth: usize,
    outer: Vec<Span<BindingId>>,
}

impl Resolver {
    fn new(unit: &TranslationUnit) -> Self {
        Self {
            control_scopes: unit.dialect.features().control_statement_scopes,
            resolution: NameResolution::default(),
            nested_references: Vec::new(),
            ordinary: ScopeStack::new(),
            tags: ScopeStack::new(),
            labels: HashMap::new(),
            local_labels: ScopeStack::new(),
            local_label_declarations: HashMap::new(),
            ms_asm_labels: HashMap::new(),
            defined_labels: HashSet::new(),
            collecting_labels: false,
            collected_tags: HashSet::new(),
            tag_ids: HashMap::new(),
            display_counts: HashMap::new(),
            unit_tags: unit
                .tags
                .iter()
                .map(|tag| (tag.value.id, tag.clone()))
                .collect(),
            linked: HashMap::new(),
            implicit_builtin_calls: HashMap::new(),
            flavor: unit.dialect.flavor(),
            dialect: unit.dialect.clone(),
            next_id: 0,
            errors: Vec::new(),
            omp_regions: Vec::new(),
            discarded_asserts: unit.discarded_asserts.clone(),
            library_roots: unit
                .macros
                .library_calls()
                .map(|call| (call.root, call.name.to_owned()))
                .collect(),
        }
    }

    fn library_call(&mut self, node: crate::ast::NodeId) {
        let Some(name) = self.library_roots.get(&node) else {
            return;
        };
        if let Some(entry) = self.lookup_ordinary(name)
            && entry.kind == BindingKind::Function
        {
            let function = entry.id;
            self.resolution.library_calls.insert(node, function);
        }
    }

    fn discarded_assert(&mut self, node: crate::ast::NodeId) -> Result<(), ResolveError> {
        if self.collecting_labels || !self.omp_regions.is_empty() {
            return Ok(());
        }
        let Some(assert) = self.discarded_asserts.remove(&node) else {
            return Ok(());
        };
        let Some(condition) = &assert.condition else {
            return Ok(());
        };
        if OnlyVisibleNames(self).visit_expr(condition).is_err() {
            return Ok(());
        }
        let errors = self.errors.len();
        let references = self.resolution.references.len();
        let resolved = self.visit_expr(condition);
        if resolved.is_err() || self.errors.len() != errors {
            self.errors.truncate(errors);
            self.resolution.references.truncate(references);
        } else {
            self.resolution.discarded_asserts.insert(node, assert);
        }
        Ok(())
    }

    fn declaration_node(&mut self, declaration: &Decl) -> Result<(), ResolveError> {
        match &declaration.value {
            DeclKind::Comment(_) | DeclKind::Pragma(_) | DeclKind::Attribute(_) => Ok(()),
            DeclKind::Asm(asm) => {
                let Some(operands) = &asm.operands else {
                    return Ok(());
                };
                for operand in operands.outputs.iter().chain(&operands.inputs) {
                    self.visit_expr(&operand.expr)?;
                }
                Ok(())
            }
            DeclKind::StaticAssert(assertion) => self.visit_expr(&assertion.condition),
            DeclKind::Declaration(inner) => self.declaration(inner, declaration),
            DeclKind::Function(function) => {
                self.type_specifier(&function.specifiers.ty, declaration)?;
                self.attributes(&function.specifiers.attributes)?;
                let definition_parameters = function.declarator.function_parameters();
                self.declarator_layers(&function.declarator, definition_parameters)?;
                let name = function.declarator.name().unwrap_or("<anonymous>");
                let overloadable = overloadable(
                    function
                        .specifiers
                        .attributes_with(&function.declarator, &function.attributes),
                );
                let file_scope = self.ordinary.is_file_scope();
                let forward = self
                    .ordinary
                    .innermost()
                    .get(name)
                    .filter(|existing| !file_scope && existing.kind == BindingKind::Function)
                    .cloned();
                let entry = match forward {
                    Some(existing) => {
                        self.resolution
                            .declarations
                            .insert(declaration.id, existing.id);
                        existing
                    }
                    None => self.bind_function(name, file_scope, overloadable, declaration)?,
                };
                if passes_object_size(&function.declarator) {
                    self.resolution.passes_object_size.insert(entry.id);
                }
                let outer_labels = std::mem::take(&mut self.labels);
                let outer_local_labels =
                    std::mem::replace(&mut self.local_labels, ScopeStack::new());
                let outer_ms_asm_labels = std::mem::take(&mut self.ms_asm_labels);
                self.collect_labels(&function.body)?;
                self.push_scope();
                if let Some(parameters) = definition_parameters {
                    self.bind_parameters(parameters)?;
                }
                for statement in &function.body {
                    self.visit_stmt(statement)?;
                }
                self.pop_scope();
                self.labels = outer_labels;
                self.local_labels = outer_local_labels;
                self.ms_asm_labels = outer_ms_asm_labels;
                Ok(())
            }
        }
    }

    fn declaration<T>(
        &mut self,
        declaration: &Declaration,
        span: &Span<T>,
    ) -> Result<(), ResolveError> {
        if declaration.declarators.is_empty()
            && let TypeSpecifier::Tag(TagSpecifier::Reference {
                name, fixed_type, ..
            }) = &declaration.specifiers.ty
        {
            self.declare_incomplete_tag(&name.value, name)?;
            if let Some(fixed_type) = fixed_type {
                self.type_name(fixed_type, span)?;
            }
            return Ok(());
        }
        self.type_specifier(&declaration.specifiers.ty, span)?;
        self.attributes(&declaration.specifiers.attributes)?;
        let base_kind = if declaration.specifiers.storage == StorageClass::Typedef {
            BindingKind::Typedef
        } else {
            BindingKind::Object
        };
        for declarator in &declaration.declarators {
            self.visit_declarator(&declarator.declarator)?;
            self.attributes(&declarator.attributes)?;
            let kind = if base_kind == BindingKind::Object
                && declarator.declarator.function_parameters().is_some()
            {
                BindingKind::Function
            } else {
                base_kind
            };
            if !self.collecting_labels
                && let Some(name) = declarator.declarator.name()
            {
                let linked = kind != BindingKind::Typedef
                    && (self.ordinary.is_file_scope()
                        || declaration.specifiers.storage == StorageClass::Extern
                        || (kind == BindingKind::Function
                            && declaration.specifiers.storage == StorageClass::None));
                if kind == BindingKind::Function {
                    let overloadable = overloadable(
                        declaration
                            .specifiers
                            .attributes_with(&declarator.declarator, &declarator.attributes),
                    );
                    let entry = self.bind_function(name, linked, overloadable, declarator)?;
                    if passes_object_size(&declarator.declarator) {
                        self.resolution.passes_object_size.insert(entry.id);
                    }
                } else {
                    let entry = self.bind_ordinary(name, kind, linked, declarator)?;
                    if kind == BindingKind::Typedef
                        && self.ordinary.is_file_scope()
                        && if self.flavor.is_gcc() {
                            crate::sema::is_gcc_aarch64_tuple_name(name)
                        } else {
                            BUILTIN_TYPEDEFS.contains(&name)
                                || (self.flavor.is_msvc()
                                    && super::builtins::MSVC_BUILTIN_TYPEDEFS
                                        .binary_search(&name)
                                        .is_ok())
                        }
                    {
                        self.resolution
                            .builtin_typedefs
                            .insert(name.into(), entry.id);
                    }
                }
            }
            if let Some(initializer) = &declarator.initializer {
                self.visit_initializer(initializer)?;
            }
        }
        Ok(())
    }

    fn statement(&mut self, statement: &Stmt) -> Result<(), ResolveError> {
        let scoped = self.control_scopes
            && matches!(
                statement.value,
                StmtKind::If { .. }
                    | StmtKind::IfDeclaration { .. }
                    | StmtKind::SwitchDeclaration { .. }
                    | StmtKind::While { .. }
                    | StmtKind::DoWhile { .. }
                    | StmtKind::For { .. }
                    | StmtKind::Switch { .. }
            );
        if scoped {
            self.push_scope();
        }
        let result = self.statement_contents(statement);
        if scoped {
            self.pop_scope();
        }
        result
    }

    fn control_body(&mut self, body: &Stmt) -> Result<(), ResolveError> {
        if let StmtKind::Attributed { body, .. } = &body.value {
            return self.control_body(body);
        }
        let scoped = self.control_scopes && !matches!(body.value, StmtKind::Block(_));
        if scoped {
            self.push_scope();
        }
        let result = self.visit_stmt(body);
        if scoped {
            self.pop_scope();
        }
        result
    }

    fn statement_contents(&mut self, statement: &Stmt) -> Result<(), ResolveError> {
        match &statement.value {
            StmtKind::Null
            | StmtKind::Comment(_)
            | StmtKind::ReturnVoid
            | StmtKind::Attribute(_)
            | StmtKind::NamedBreak(_)
            | StmtKind::NamedContinue(_)
            | StmtKind::Break
            | StmtKind::Continue
            | StmtKind::SehLeave
            | StmtKind::Pragma(_) => Ok(()),
            StmtKind::SehTry { body, handler } => {
                self.visit_stmt(body)?;
                match handler {
                    SehHandler::Except { filter, body } => {
                        self.visit_expr(filter)?;
                        self.visit_stmt(body)
                    }
                    SehHandler::Finally(body) => self.visit_stmt(body),
                }
            }
            StmtKind::LocalLabelDecl(labels) => {
                for label in labels {
                    self.declare_local_label(label)?;
                }
                Ok(())
            }
            StmtKind::Omp { directive, body } => self.omp_region(statement, directive, body),
            StmtKind::Attributed { body, .. } => self.visit_stmt(body),
            StmtKind::Defer(body) => {
                let scoped = !matches!(body.value, StmtKind::Block(_));
                if scoped {
                    self.push_scope();
                }
                let result = self.visit_stmt(body);
                if scoped {
                    self.pop_scope();
                }
                result
            }
            StmtKind::Return(value) | StmtKind::Expr(value) | StmtKind::ComputedGoto(value) => {
                self.visit_expr(value)
            }
            StmtKind::Decl(declaration) => self.declaration(declaration, statement),
            StmtKind::StaticAssert(assertion) => self.visit_expr(&assertion.condition),
            StmtKind::Block(body) => self.scoped_statements(body),
            StmtKind::If {
                condition,
                then_branch,
                else_branch,
            } => {
                self.visit_expr(condition)?;
                self.control_body(then_branch)?;
                if let Some(branch) = else_branch {
                    self.control_body(branch)?;
                }
                Ok(())
            }
            StmtKind::IfDeclaration {
                declaration,
                condition,
                then_branch,
                else_branch,
            } => {
                self.declaration(declaration, &**declaration)?;
                if let Some(condition) = condition {
                    self.visit_expr(condition)?;
                }
                self.control_body(then_branch)?;
                if let Some(branch) = else_branch {
                    self.control_body(branch)?;
                }
                Ok(())
            }
            StmtKind::SwitchDeclaration {
                declaration,
                discriminant,
                body,
            } => {
                self.declaration(declaration, &**declaration)?;
                if let Some(discriminant) = discriminant {
                    self.visit_expr(discriminant)?;
                }
                self.control_body(body)
            }
            StmtKind::While { condition, body } => {
                self.visit_expr(condition)?;
                self.control_body(body)
            }
            StmtKind::DoWhile { body, condition } => {
                self.control_body(body)?;
                self.visit_expr(condition)
            }
            StmtKind::For {
                init,
                condition,
                increment,
                body,
            } => {
                if let Some(init) = init {
                    self.visit_stmt(init)?;
                }
                if let Some(condition) = condition {
                    self.visit_expr(condition)?;
                }
                if let Some(increment) = increment {
                    self.visit_expr(increment)?;
                }
                self.control_body(body)?;
                Ok(())
            }
            StmtKind::Switch { discriminant, body } => {
                self.visit_expr(discriminant)?;
                self.control_body(body)
            }
            StmtKind::Labeled { label, body } => {
                if self.collecting_labels {
                    let entry = self.bind_label(label)?;
                    self.resolution.label_definitions.insert(label.id, entry.id);
                }
                self.visit_stmt(body)
            }
            StmtKind::SwitchLabel { label, body } => {
                match label {
                    crate::ast::SwitchLabel::Case(value) => self.visit_expr(value)?,
                    crate::ast::SwitchLabel::CaseRange { start, end } => {
                        self.visit_expr(start)?;
                        self.visit_expr(end)?;
                    }
                    crate::ast::SwitchLabel::Default => {}
                }
                self.visit_stmt(body)
            }
            StmtKind::Asm(asm) => {
                if let Some(operands) = &asm.operands {
                    for operand in operands.outputs.iter().chain(&operands.inputs) {
                        self.visit_expr(&operand.expr)?;
                    }
                    for label in &operands.labels {
                        self.reference_label(label)?;
                    }
                }
                Ok(())
            }
            StmtKind::MsAsm(asm) => self.ms_asm(asm),
            StmtKind::Goto(label) => self.reference_label(label),
            StmtKind::NestedFunction(_) if self.collecting_labels => Ok(()),
            StmtKind::NestedFunction(function) => {
                let fake = statement
                    .clone()
                    .with_value(DeclKind::Function((**function).clone()));
                let first_binding = self.next_id;
                let first_reference = self.resolution.references.len();
                self.declaration_node(&fake)?;
                self.nested_references.push((
                    statement.id,
                    first_reference..self.resolution.references.len(),
                ));
                self.resolution
                    .nested_function_ranges
                    .insert(statement.id, first_binding..self.next_id);
                Ok(())
            }
        }
    }

    fn statements(&mut self, statements: &[Stmt]) -> Result<(), ResolveError> {
        for statement in statements {
            self.visit_stmt(statement)?;
        }
        Ok(())
    }

    fn scoped_statements(&mut self, statements: &[Stmt]) -> Result<(), ResolveError> {
        self.push_scope();
        let result = self.statements(statements);
        self.pop_scope();
        result
    }

    fn expr(&mut self, expr: &Expr) -> Result<(), ResolveError> {
        self.discarded_assert(expr.id)?;
        self.library_call(expr.id);
        match &expr.value {
            ExprKind::Identifier(name)
                if !self.collecting_labels
                    && self.lookup_ordinary(name).is_none()
                    && let Some(library) =
                        super::builtins::library_function_builtin(name, &self.dialect) =>
            {
                let visible = self.lookup_ordinary(library.name).cloned();
                self.reference_library_function(library.name, visible, expr);
                Ok(())
            }
            ExprKind::Identifier(name) => self.reference_ordinary(name, expr),
            ExprKind::Cast { ty, value }
            | ExprKind::BitCast { ty, value }
            | ExprKind::ConvertVector { ty, value }
            | ExprKind::VaArg { list: value, ty } => {
                self.type_name(ty, expr)?;
                self.visit_expr(value)
            }
            ExprKind::Call { callee, arguments } => {
                let implicit_builtin = self.implicit_builtin(callee, Some(arguments.len()));
                if !implicit_builtin && !super::expression::specially_lowered(callee, arguments) {
                    match &callee.value {
                        ExprKind::Identifier(name)
                            if (!self.flavor.is_clang()
                                || !self.dialect.standard().at_least_c23())
                                && !self.collecting_labels
                                && self.lookup_ordinary(name).is_none()
                                && !super::expression::predefined_function_name(name) =>
                        {
                            self.declare_implicit_function(name, callee);
                        }
                        _ => self.visit_expr(callee)?,
                    }
                }
                for argument in arguments {
                    self.visit_expr(argument)?;
                }
                Ok(())
            }
            ExprKind::CompoundLiteral { ty, initializer } => {
                self.type_name(ty, expr)?;
                for item in initializer {
                    self.visit_initializer_item(item)?;
                }
                Ok(())
            }
            ExprKind::SizeOfType { ty }
            | ExprKind::AlignOf { ty, .. }
            | ExprKind::CountOfType { ty }
            | ExprKind::MaxOf { ty }
            | ExprKind::MinOf { ty } => self.type_name(ty, expr),
            ExprKind::OffsetOf { ty, member } => {
                self.type_name(ty, expr)?;
                self.offsetof_member(member)
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                match controlling {
                    crate::ast::GenericControl::Expr(value) => self.visit_expr(value)?,
                    crate::ast::GenericControl::Type { ty } => self.type_name(ty, expr)?,
                }
                for association in associations {
                    match association {
                        crate::ast::GenericAssociation::Type { ty, value } => {
                            self.type_name(ty, expr)?;
                            self.visit_expr(value)?;
                        }
                        crate::ast::GenericAssociation::Default(value) => self.visit_expr(value)?,
                    }
                }
                Ok(())
            }
            ExprKind::TypesCompatible { left_ty, right_ty } => {
                self.type_name(left_ty, expr)?;
                self.type_name(right_ty, expr)
            }
            ExprKind::LabelAddress(label) => self.reference_label(label),
            ExprKind::StatementExpression(body) => self.scoped_statements(body),
            ExprKind::Block(block) => self.block_literal(expr.id, block, expr),
            _ => crate::visit::walk_expr(self, expr),
        }
    }

    fn block_literal<T>(
        &mut self,
        node: crate::ast::NodeId,
        block: &crate::ast::BlockLiteral,
        span: &Span<T>,
    ) -> Result<(), ResolveError> {
        if self.collecting_labels {
            return Ok(());
        }
        let signature = &block.signature;
        self.type_specifier(&signature.specifiers.ty, span)?;
        let first_binding = self.next_id;
        let parameters = signature.declarator.function_parameters();
        self.declarator_layers(&signature.declarator, parameters)?;
        let outer_labels = std::mem::take(&mut self.labels);
        let outer_local_labels = std::mem::replace(&mut self.local_labels, ScopeStack::new());
        let outer_ms_asm_labels = std::mem::take(&mut self.ms_asm_labels);
        self.collect_labels(&block.body)?;
        self.push_scope();
        if let Some(parameters) = parameters {
            self.bind_parameters(parameters)?;
        }
        for statement in &block.body {
            self.visit_stmt(statement)?;
        }
        self.pop_scope();
        self.labels = outer_labels;
        self.local_labels = outer_local_labels;
        self.ms_asm_labels = outer_ms_asm_labels;
        self.resolution
            .block_ranges
            .insert(node, first_binding..self.next_id);
        Ok(())
    }

    fn offsetof_member(&mut self, member: &Expr) -> Result<(), ResolveError> {
        match &member.value {
            ExprKind::Identifier(_) => Ok(()),
            ExprKind::Member { base, .. } => self.offsetof_member(base),
            ExprKind::Index { base, index } => {
                self.offsetof_member(base)?;
                self.visit_expr(index)
            }
            _ => self.visit_expr(member),
        }
    }

    /// Binds an undeclared builtin named by `function` as a call would.
    fn implicit_builtin(&mut self, function: &Expr, argument_count: Option<usize>) -> bool {
        let ExprKind::Identifier(name) = &function.value else {
            return false;
        };
        if self.lookup_ordinary(name).is_some() {
            return false;
        }
        let Some(builtin) = super::builtins::clang_builtin(name, &self.dialect) else {
            return false;
        };
        if self.flavor.is_gcc()
            && name == builtin.name
            && argument_count.is_some_and(|count| builtin.library_arity_mismatch(count).is_some())
            && !self.linked.contains_key(name)
        {
            return false;
        }
        // GCC's `__builtin_exit` calls whatever `exit` is declared
        // in scope, so bind the prefixed spelling to it.
        let visible = (builtin.name != name)
            .then(|| self.lookup_ordinary(builtin.name))
            .flatten()
            .cloned();
        self.reference_library_function(builtin.name, visible, function);
        true
    }

    fn reference_library_function(
        &mut self,
        library: &'static str,
        visible: Option<Entry>,
        function: &Expr,
    ) {
        match visible
            .or_else(|| self.linked.get(library).cloned())
            .filter(|entry| entry.kind == BindingKind::Function)
        {
            Some(entry) => self.push_reference(library, entry, function),
            None => self
                .implicit_builtin_calls
                .entry(library)
                .or_default()
                .push(copy_span(function, ())),
        }
    }

    fn attributes(&mut self, attributes: &[Span<Attribute>]) -> Result<(), ResolveError> {
        for attribute in attributes {
            match &attribute.value {
                Attribute::AlignAs(AlignAsOperand::Type { ty }) => self.type_name(ty, attribute)?,
                Attribute::Malloc {
                    deallocator: Some(function),
                    argument,
                } => {
                    if !self.implicit_builtin(function, None) {
                        self.visit_expr(function)?;
                    }
                    if let Some(argument) = argument {
                        self.visit_expr(argument)?;
                    }
                }
                value => self.visit_attribute(value)?,
            }
        }
        Ok(())
    }

    fn type_name<T>(&mut self, ty: &TypeName, span: &Span<T>) -> Result<(), ResolveError> {
        self.type_specifier(&ty.specifiers.ty, span)?;
        self.attributes(&ty.specifiers.attributes)?;
        self.visit_declarator(&ty.declarator)
    }

    fn declarator_layers(
        &mut self,
        declarator: &Declarator,
        definition: Option<&ParameterList>,
    ) -> Result<(), ResolveError> {
        match declarator {
            Declarator::Abstract | Declarator::Name(_) => Ok(()),
            Declarator::Grouped(inner) => self.declarator_layers(inner, definition),
            Declarator::Attributed { inner, attributes }
            | Declarator::Pointer {
                inner, attributes, ..
            }
            | Declarator::BlockPointer {
                inner, attributes, ..
            } => {
                self.declarator_layers(inner, definition)?;
                self.attributes(attributes)
            }
            Declarator::Array { inner, size, .. } => {
                self.declarator_layers(inner, definition)?;
                if let ArraySize::Expression(value) = size {
                    self.visit_expr(value)?;
                }
                Ok(())
            }
            Declarator::Function { inner, parameters } => {
                self.declarator_layers(inner, definition)?;
                // a definition binds its own parameters in the body scope instead
                if definition.is_some_and(|definition| std::ptr::eq(definition, parameters)) {
                    return Ok(());
                }
                if !parameters.parameters().is_empty() {
                    self.push_scope();
                    let result = self.bind_parameters(parameters);
                    self.pop_scope();
                    result?;
                }
                Ok(())
            }
        }
    }

    fn type_specifier<T>(
        &mut self,
        ty: &TypeSpecifier,
        span: &Span<T>,
    ) -> Result<(), ResolveError> {
        match ty {
            TypeSpecifier::Named(name) => self.reference_typedef(&name.value, name),
            TypeSpecifier::Tag(TagSpecifier::Reference {
                name, fixed_type, ..
            }) => {
                self.reference_tag(&name.value, name)?;
                if let Some(fixed_type) = fixed_type {
                    self.type_name(fixed_type, span)?;
                }
                Ok(())
            }
            TypeSpecifier::Tag(TagSpecifier::Definition(id)) => self.define_tag(*id, span),
            TypeSpecifier::Atomic(ty) => self.type_name(ty, span),
            TypeSpecifier::Complex(inner) | TypeSpecifier::Imaginary(inner) => {
                self.type_specifier(inner, span)
            }
            TypeSpecifier::TypeOf(TypeOfOperand::Expression(value))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(value)) => {
                self.visit_expr(value)
            }
            TypeSpecifier::TypeOf(TypeOfOperand::Type(ty))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(ty)) => self.type_name(ty, span),
            TypeSpecifier::Integer(crate::ast::IntegerType::BitInt { width, .. }) => {
                self.visit_expr(width)
            }
            TypeSpecifier::Mode(mode) => self.type_specifier(&mode.base, span),
            TypeSpecifier::Vector(vector) => {
                self.type_specifier(&vector.element, span)?;
                match &vector.size {
                    crate::ast::VectorSize::Bytes(value)
                    | crate::ast::VectorSize::Lanes(value)
                    | crate::ast::VectorSize::SveBits(value) => self.visit_expr(value),
                }
            }
            _ => Ok(()),
        }
    }

    fn define_tag<T>(&mut self, id: AstTagId, span: &Span<T>) -> Result<(), ResolveError> {
        if self.tag_ids.contains_key(&id)
            || (self.collecting_labels && !self.collected_tags.insert(id))
        {
            return Ok(());
        }
        let Some(tag) = self.unit_tags.get(&id).cloned() else {
            return Ok(());
        };
        let name = tag
            .name
            .clone()
            .unwrap_or_else(|| format!("<anonymous:{}>", id.0));
        if !self.collecting_labels {
            let declared = tag
                .name
                .is_some()
                .then(|| self.tags.innermost().get(&name).cloned())
                .flatten();
            let entry = match declared {
                Some(entry) => entry,
                None => {
                    let entry = self.new_entry(&name, BindingKind::Tag, span);
                    if tag.name.is_some() {
                        self.tags
                            .innermost_mut()
                            .insert(name.clone(), entry.clone());
                    }
                    entry
                }
            };
            self.resolution.tags.insert(id, entry.id);
            self.tag_ids.insert(id, entry);
        }
        self.attributes(&tag.attributes)?;
        match &tag.body {
            TagBody::Enum {
                enumerators,
                fixed_type,
            } => {
                if let Some(fixed_type) = fixed_type {
                    self.type_name(fixed_type, span)?;
                }
                for item in enumerators {
                    if let EnumItemKind::Enumerator(enumerator) = &item.value {
                        if let Some(value) = &enumerator.value {
                            self.visit_expr(value)?;
                        }
                        if !self.collecting_labels {
                            self.bind_ordinary(
                                &enumerator.name,
                                BindingKind::Enumerator,
                                false,
                                item,
                            )?;
                        }
                    }
                }
            }
            TagBody::Record(fields) => {
                for field in fields {
                    if let crate::ast::FieldItemKind::StaticAssert(assertion) = &field.value {
                        self.visit_expr(&assertion.condition)?;
                    }
                    if let crate::ast::FieldItemKind::Field(field) = &field.value {
                        self.type_specifier(&field.specifiers.ty, &tag)?;
                        self.attributes(&field.specifiers.attributes)?;
                        for declarator in &field.declarators {
                            self.visit_declarator(&declarator.declarator)?;
                            if let Some(width) = &declarator.bit_width {
                                self.visit_expr(width)?;
                            }
                            self.attributes(&declarator.attributes)?;
                        }
                    }
                }
            }
        }
        Ok(())
    }

    fn collect_labels(&mut self, statements: &[Stmt]) -> Result<(), ResolveError> {
        let first_binding = self.next_id;
        self.collecting_labels = true;
        let result = self.scoped_statements(statements);
        self.collecting_labels = false;
        result?;
        for binding in &self.resolution.bindings {
            if binding.value.id.0 >= first_binding
                && binding.kind == BindingKind::Label
                && !self.defined_labels.contains(&binding.value.id)
            {
                self.errors.push(ResolveError::Unresolved {
                    namespace: "label",
                    name: binding.name.clone(),
                    loc: binding.expansion,
                });
            }
        }
        Ok(())
    }

    fn declare_local_label(&mut self, label: &Span<String>) -> Result<(), ResolveError> {
        let entry = if self.collecting_labels {
            if self.local_labels.innermost().contains_key(&label.value) {
                return Err(ResolveError::Duplicate {
                    namespace: "label",
                    name: label.value.clone(),
                    loc: label.expansion,
                });
            }
            let entry = self.new_entry(&label.value, BindingKind::Label, label);
            self.local_label_declarations
                .insert(label.id, entry.clone());
            entry
        } else {
            self.local_label_declarations
                .get(&label.id)
                .cloned()
                .ok_or_else(|| ResolveError::Unresolved {
                    namespace: "label",
                    name: label.value.clone(),
                    loc: label.expansion,
                })?
        };
        self.local_labels
            .innermost_mut()
            .insert(label.value.clone(), entry);
        Ok(())
    }

    fn bind_parameters(&mut self, parameters: &ParameterList) -> Result<(), ResolveError> {
        let mut forward = Vec::new();
        for parameter in parameters.forward_parameters() {
            self.type_specifier(&parameter.specifiers.ty, parameter)?;
            self.visit_declarator(&parameter.declarator)?;
            if self.collecting_labels {
                continue;
            }
            let Some(name) = parameter.declarator.name() else {
                continue;
            };
            match self.forward_parameter(&forward, name) {
                Some(index) => {
                    let id = forward[index].id;
                    self.resolution.declarations.insert(parameter.id, id);
                }
                None => forward.push(self.bind_ordinary(
                    name,
                    BindingKind::Parameter,
                    false,
                    parameter,
                )?),
            }
        }
        for parameter in parameters.parameters() {
            self.type_specifier(&parameter.specifiers.ty, parameter)?;
            self.visit_declarator(&parameter.declarator)?;
            if self.collecting_labels {
                continue;
            }
            let Some(name) = parameter.declarator.name() else {
                continue;
            };
            match self.forward_parameter(&forward, name) {
                Some(index) => {
                    let entry = forward.swap_remove(index);
                    self.resolution.declarations.insert(parameter.id, entry.id);
                }
                None => {
                    self.bind_ordinary(name, BindingKind::Parameter, false, parameter)?;
                }
            }
        }
        Ok(())
    }

    fn forward_parameter(&self, forward: &[Entry], name: &str) -> Option<usize> {
        let current = self.ordinary.innermost().get(name)?;
        forward.iter().position(|entry| entry.id == current.id)
    }

    fn bind_ordinary<T>(
        &mut self,
        name: &str,
        kind: BindingKind,
        linked: bool,
        span: &Span<T>,
    ) -> Result<Entry, ResolveError> {
        if let Some(existing) = self.ordinary.innermost().get(name).cloned() {
            let file_scope = self.ordinary.is_file_scope();
            if (file_scope || linked || kind == BindingKind::Typedef)
                && redeclares(existing.kind, kind)
            {
                self.resolution.declarations.insert(span.id, existing.id);
                return Ok(existing);
            }
            return Err(ResolveError::Duplicate {
                namespace: "ordinary",
                name: name.into(),
                loc: span.expansion,
            });
        }
        let entry = match self.linked.get(name) {
            Some(entry) if linked && redeclares(entry.kind, kind) => entry.clone(),
            _ => self.new_entry(name, kind, span),
        };
        if linked {
            self.linked.insert(name.into(), entry.clone());
            if kind == BindingKind::Function
                && let Some(calls) = self.implicit_builtin_calls.remove(name)
            {
                for call in calls {
                    self.push_reference(name, entry.clone(), &call);
                }
            }
        }
        self.ordinary
            .innermost_mut()
            .insert(name.into(), entry.clone());
        self.resolution.declarations.insert(span.id, entry.id);
        Ok(entry)
    }

    fn bind_function<T>(
        &mut self,
        name: &str,
        linked: bool,
        overloadable: bool,
        span: &Span<T>,
    ) -> Result<Entry, ResolveError> {
        let existing = self
            .ordinary
            .innermost()
            .get(name)
            .filter(|existing| existing.kind == BindingKind::Function)
            .cloned();
        let Some(existing) = existing else {
            let entry = self.bind_ordinary(name, BindingKind::Function, linked, span)?;
            if overloadable {
                self.resolution
                    .overload_sets
                    .entry(entry.id)
                    .or_insert_with(|| vec![entry.id]);
            }
            return Ok(entry);
        };
        let earlier = self.resolution.overload_sets.get(&existing.id).cloned();
        if !overloadable && earlier.is_none() {
            return self.bind_ordinary(name, BindingKind::Function, linked, span);
        }
        let entry = self.new_entry(name, BindingKind::Function, span);
        let mut overloads = earlier.unwrap_or_else(|| vec![existing.id]);
        overloads.push(entry.id);
        self.resolution.overload_sets.insert(entry.id, overloads);
        if linked {
            self.linked.insert(name.into(), entry.clone());
        }
        self.ordinary
            .innermost_mut()
            .insert(name.into(), entry.clone());
        self.resolution.declarations.insert(span.id, entry.id);
        Ok(entry)
    }

    fn bind_label(&mut self, label: &Span<String>) -> Result<Entry, ResolveError> {
        if let Some(entry) = self.local_labels.lookup(&label.value).cloned() {
            if !self.defined_labels.insert(entry.id) {
                return Err(ResolveError::Duplicate {
                    namespace: "label",
                    name: label.value.clone(),
                    loc: label.expansion,
                });
            }
            return Ok(entry);
        }
        if self.labels.contains_key(&label.value)
            || (self.flavor.is_msvc()
                && self.ms_asm_labels.contains_key(&label.value.to_lowercase()))
        {
            return Err(ResolveError::Duplicate {
                namespace: "label",
                name: label.value.clone(),
                loc: label.expansion,
            });
        }
        let entry = self.new_entry(&label.value, BindingKind::Label, label);
        self.defined_labels.insert(entry.id);
        self.labels.insert(label.value.clone(), entry.clone());
        Ok(entry)
    }

    fn new_entry<T>(&mut self, name: &str, kind: BindingKind, span: &Span<T>) -> Entry {
        let id = BindingId(self.next_id);
        self.next_id += 1;
        let count = self.display_counts.entry(name.into()).or_default();
        let display_name = if *count == 0 {
            name.into()
        } else {
            format!("{name}#{count}")
        };
        *count += 1;
        let entry = Entry {
            id,
            kind,
            display_name: display_name.clone(),
        };
        self.resolution.bindings.push(copy_span(
            span,
            Binding {
                id,
                kind,
                name: name.into(),
                display_name,
            },
        ));
        entry
    }

    fn reference_ordinary<T>(&mut self, name: &str, span: &Span<T>) -> Result<(), ResolveError> {
        if self.collecting_labels {
            return Ok(());
        }
        if super::expression::predefined_function_name(name) && self.lookup_ordinary(name).is_none()
        {
            return Ok(());
        }
        let Some(entry) = self.lookup_ordinary(name).cloned() else {
            self.errors.push(ResolveError::Unresolved {
                namespace: "ordinary",
                name: name.into(),
                loc: span.expansion,
            });
            return Ok(());
        };
        self.push_reference(name, entry, span);
        self.record_omp_reference(name, span);
        Ok(())
    }

    fn declare_implicit_function(&mut self, name: &str, callee: &Expr) {
        let entry = match self.linked.get(name) {
            Some(entry) if entry.kind == BindingKind::Function => entry.clone(),
            _ => {
                let entry = self.new_entry(name, BindingKind::Function, callee);
                self.resolution.implicit_functions.insert(entry.id);
                self.linked.insert(name.into(), entry.clone());
                entry
            }
        };
        if let Some(calls) = self.implicit_builtin_calls.remove(name) {
            for call in calls {
                self.push_reference(name, entry.clone(), &call);
            }
        }
        self.ordinary.file_mut().insert(name.into(), entry.clone());
        self.push_reference(name, entry, callee);
    }

    fn lookup_ordinary(&self, name: &str) -> Option<&Entry> {
        self.ordinary.lookup(name)
    }

    fn omp_region(
        &mut self,
        statement: &Stmt,
        directive: &Span<OmpDirective>,
        body: &Stmt,
    ) -> Result<(), ResolveError> {
        let parallel = directive.value.kind.is_parallel();
        let combined = parallel && directive.value.kind.is_loop();
        for clause in &directive.value.clauses {
            if !combined || !matches!(clause.value, OmpClause::Schedule(_)) {
                visit::walk_omp_clause(self, &clause.value)?;
            }
        }
        if parallel {
            self.omp_regions.push(OmpRegionFrame {
                depth: self.ordinary.depth(),
                outer: Vec::new(),
            });
        }
        if combined {
            for clause in &directive.value.clauses {
                if matches!(clause.value, OmpClause::Schedule(_)) {
                    visit::walk_omp_clause(self, &clause.value)?;
                }
            }
        }
        self.push_scope();
        if !self.collecting_labels {
            for clause in &directive.value.clauses {
                let OmpClause::DataSharing { sharing, variables } = &clause.value else {
                    continue;
                };
                if *sharing == OmpDataSharing::Shared {
                    continue;
                }
                for variable in variables {
                    let ExprKind::Identifier(name) = &variable.value else {
                        continue;
                    };
                    let entry = self.new_entry(name, BindingKind::Object, variable);
                    self.resolution.declarations.insert(variable.id, entry.id);
                    self.ordinary.innermost_mut().insert(name.clone(), entry);
                }
            }
            for nested in omp_loop_nest(body, directive.value.associated_loops) {
                let StmtKind::For { init, .. } = &nested.value else {
                    continue;
                };
                if let Some((target, _)) = super::openmp::assigned_variable(init.as_deref()) {
                    self.privatize_iteration_variable(target);
                }
            }
        }
        let result = self.visit_stmt(body);
        let frame = parallel.then(|| self.omp_regions.pop()).flatten();
        self.pop_scope();
        if let Some(frame) = frame
            && !self.collecting_labels
        {
            self.resolution
                .openmp_outer_references
                .insert(statement.id, frame.outer);
        }
        result
    }

    fn privatize_iteration_variable(&mut self, target: &Expr) {
        let ExprKind::Identifier(name) = &target.value else {
            return;
        };
        let construct = self.ordinary.depth() - 1;
        let Some((depth, original, kind)) = self
            .ordinary
            .innermost_first()
            .find_map(|(depth, scope)| scope.get(name).map(|entry| (depth, entry.id, entry.kind)))
        else {
            return;
        };
        if depth == construct || !matches!(kind, BindingKind::Object | BindingKind::Parameter) {
            return;
        }
        let entry = self.new_entry(name, BindingKind::Object, target);
        self.resolution
            .openmp_iteration_copies
            .insert(entry.id, original);
        self.ordinary.innermost_mut().insert(name.clone(), entry);
    }

    fn record_omp_reference<T>(&mut self, name: &str, span: &Span<T>) {
        let Some((depth, entry)) = self
            .ordinary
            .innermost_first()
            .find_map(|(depth, scope)| scope.get(name).map(|entry| (depth, entry)))
        else {
            return;
        };
        if !matches!(entry.kind, BindingKind::Object | BindingKind::Parameter) {
            return;
        }
        let id = entry.id;
        for frame in &mut self.omp_regions {
            if depth < frame.depth && !frame.outer.iter().any(|outer| outer.value == id) {
                frame.outer.push(copy_span(span, id));
            }
        }
    }

    fn reference_typedef<T>(&mut self, name: &str, span: &Span<T>) -> Result<(), ResolveError> {
        if self.collecting_labels {
            return Ok(());
        }
        let Some(entry) = self
            .ordinary
            .lookup(name)
            .filter(|entry| entry.kind == BindingKind::Typedef)
            .cloned()
        else {
            self.errors.push(ResolveError::Unresolved {
                namespace: "typedef",
                name: name.into(),
                loc: span.expansion,
            });
            return Ok(());
        };
        self.push_reference(name, entry, span);
        Ok(())
    }

    fn declare_incomplete_tag<T>(
        &mut self,
        name: &str,
        span: &Span<T>,
    ) -> Result<(), ResolveError> {
        if self.collecting_labels {
            return Ok(());
        }
        if self.tags.innermost().contains_key(name) {
            return self.reference_tag(name, span);
        }
        let entry = self.declare_tag_in_scope(name, span);
        self.resolution.declarations.insert(span.id, entry.id);
        Ok(())
    }

    fn reference_tag<T>(&mut self, name: &str, span: &Span<T>) -> Result<(), ResolveError> {
        if self.collecting_labels {
            return Ok(());
        }
        let visible = self.tags.lookup(name).cloned();
        let entry = match visible {
            Some(entry) => entry,
            None => self.declare_tag_in_scope(name, span),
        };
        self.push_reference(name, entry, span);
        Ok(())
    }

    fn declare_tag_in_scope<T>(&mut self, name: &str, span: &Span<T>) -> Entry {
        let entry = self.new_entry(name, BindingKind::Tag, span);
        self.tags
            .innermost_mut()
            .insert(name.to_owned(), entry.clone());
        entry
    }

    fn reference_label<T>(&mut self, label: &Span<T>) -> Result<(), ResolveError>
    where
        T: AsRef<str>,
    {
        if self.collecting_labels {
            return Ok(());
        }
        let name = label.value.as_ref();
        let Some(entry) = self
            .local_labels
            .lookup(name)
            .or_else(|| self.labels.get(name))
            .or_else(|| {
                (self.flavor.is_msvc())
                    .then(|| {
                        self.ms_asm_labels
                            .get(&name.to_lowercase())
                            .and_then(Option::as_ref)
                    })
                    .flatten()
            })
            .cloned()
        else {
            self.errors.push(ResolveError::Unresolved {
                namespace: "label",
                name: name.into(),
                loc: label.expansion,
            });
            return Ok(());
        };
        self.push_reference(name, entry, label);
        Ok(())
    }

    fn ms_asm(&mut self, asm: &crate::ast::MsAsm) -> Result<(), ResolveError> {
        for instruction in &asm.instructions {
            if self.collecting_labels {
                if let Some(label) = &instruction.value.label {
                    let name = label.value.to_lowercase();
                    if self.flavor.is_msvc() {
                        if self.labels.contains_key(&label.value)
                            || self.ms_asm_labels.contains_key(&name)
                        {
                            return Err(ResolveError::Duplicate {
                                namespace: "label",
                                name: label.value.clone(),
                                loc: label.expansion,
                            });
                        }
                        let entry = self.new_entry(&label.value, BindingKind::Label, label);
                        self.defined_labels.insert(entry.id);
                        self.resolution.label_definitions.insert(label.id, entry.id);
                        self.ms_asm_labels.insert(name, Some(entry));
                    } else {
                        self.ms_asm_labels.insert(name, None);
                    }
                }
                continue;
            }
            for operand in &instruction.value.operands {
                self.ms_asm_expr(operand)?;
            }
        }
        Ok(())
    }

    fn ms_asm_expr(&mut self, expr: &Span<crate::ast::MsAsmExpr>) -> Result<(), ResolveError> {
        use crate::ast::MsAsmExpr;
        match &expr.value {
            MsAsmExpr::Name(name) if self.lookup_ordinary(name).is_some() => {
                self.reference_ordinary(name, expr)
            }
            MsAsmExpr::Name(name) if self.ms_asm_labels.contains_key(&name.to_lowercase()) => {
                Ok(())
            }
            MsAsmExpr::Name(name) if self.flavor.is_msvc() => {
                self.reference_label(&expr.clone().with_value(name.clone()))
            }
            MsAsmExpr::Name(name) => {
                self.errors.push(ResolveError::Unresolved {
                    namespace: "label",
                    name: name.clone(),
                    loc: expr.expansion,
                });
                Ok(())
            }
            MsAsmExpr::Register(_)
            | MsAsmExpr::SegmentRegister(_)
            | MsAsmExpr::St(_)
            | MsAsmExpr::Number(_)
            | MsAsmExpr::TypeKeyword(_) => Ok(()),
            MsAsmExpr::Member { base, field } => {
                self.resolution
                    .ms_asm_members
                    .insert(field.id, BindingId(self.next_id));
                self.ms_asm_expr(base)
            }
            MsAsmExpr::Index { base, index } => {
                self.ms_asm_expr(base)?;
                self.ms_asm_expr(index)
            }
            MsAsmExpr::Binary { lhs, rhs, .. } => {
                self.ms_asm_expr(lhs)?;
                self.ms_asm_expr(rhs)
            }
            MsAsmExpr::Bracket(operand)
            | MsAsmExpr::Negate(operand)
            | MsAsmExpr::Ptr { operand, .. }
            | MsAsmExpr::Segment { operand, .. }
            | MsAsmExpr::Decorated { operand, .. }
            | MsAsmExpr::Operator { operand, .. } => self.ms_asm_expr(operand),
        }
    }

    fn push_reference<T>(&mut self, name: &str, entry: Entry, span: &Span<T>) {
        self.resolution.references.push(copy_span(
            span,
            Reference {
                binding: entry.id,
                kind: entry.kind,
                name: name.into(),
                display_name: entry.display_name,
            },
        ));
    }

    fn item(&mut self, decl: &Decl) -> ItemResolution {
        let first_binding = self.next_id;
        let first_reference = self.resolution.references.len();
        if let Err(error) = self.visit_decl(decl) {
            self.errors.push(error);
            self.reset_to_file_scope();
        }
        ItemResolution {
            checked: None,
            declared: first_binding..self.next_id,
            references: first_reference..self.resolution.references.len(),
            nested_references: std::mem::take(&mut self.nested_references),
            errors: std::mem::take(&mut self.errors),
        }
    }

    fn reset_to_file_scope(&mut self) {
        self.ordinary.truncate_to_file();
        self.tags.truncate_to_file();
        self.local_labels = ScopeStack::new();
        self.labels.clear();
        self.ms_asm_labels.clear();
        self.collecting_labels = false;
    }

    fn push_scope(&mut self) {
        self.ordinary.push();
        self.tags.push();
        self.local_labels.push();
    }
    fn pop_scope(&mut self) {
        self.ordinary.pop();
        self.tags.pop();
        self.local_labels.pop();
    }
}

impl Visitor for Resolver {
    type Error = ResolveError;

    fn visit_decl(&mut self, decl: &Decl) -> Result<(), Self::Error> {
        self.declaration_node(decl)
    }

    fn visit_stmt(&mut self, stmt: &Stmt) -> Result<(), Self::Error> {
        self.statement(stmt)
    }

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Self::Error> {
        self.expr(expr)
    }

    fn visit_initializer(&mut self, initializer: &Initializer) -> Result<(), Self::Error> {
        crate::visit::walk_initializer(self, initializer)
    }

    fn visit_initializer_item(&mut self, item: &InitializerItem) -> Result<(), Self::Error> {
        crate::visit::walk_initializer_item(self, item)
    }

    fn visit_declarator(&mut self, declarator: &Declarator) -> Result<(), Self::Error> {
        self.declarator_layers(declarator, None)
    }
}

fn overloadable<'a>(mut attributes: impl Iterator<Item = &'a Span<Attribute>>) -> bool {
    attributes.any(|attribute| attribute.value == Attribute::Overloadable)
}

const BUILTIN_TYPEDEFS: &[&str] = &[
    "FILE",
    "jmp_buf",
    "sigjmp_buf",
    "ucontext_t",
    "__NSConstantString",
];

fn passes_object_size(declarator: &Declarator) -> bool {
    declarator.function_parameters().is_some_and(|parameters| {
        parameters.parameters().iter().any(|parameter| {
            parameter
                .specifiers
                .attributes
                .iter()
                .chain(&parameter.attributes)
                .chain(parameter.declarator.layer_attributes())
                .any(|attribute| matches!(attribute.value, Attribute::PassObjectSize { .. }))
        })
    })
}

fn redeclares(existing: BindingKind, declared: BindingKind) -> bool {
    let has_linkage = |kind| matches!(kind, BindingKind::Object | BindingKind::Function);
    existing == declared || (has_linkage(existing) && has_linkage(declared))
}

fn copy_span<T, U>(span: &Span<T>, value: U) -> Span<U> {
    Span {
        id: span.id,
        value,
        spelling: span.spelling,
        expansion: span.expansion,
        provenance: span.provenance,
        macro_origin: span.macro_origin.clone(),
        macro_nesting: span.macro_nesting.clone(),
        sequencing: None,
        leading_space: span.leading_space,
        digraph: span.digraph,
    }
}
