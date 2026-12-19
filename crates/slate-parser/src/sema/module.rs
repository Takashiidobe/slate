use super::attributes::{Subject, Use};
use super::ctype::{QualType, itanium_function_symbol};
use super::evaluation_order::EvaluationOrder;
use super::expression::Lowerer;
use super::hir::{StmtId, StmtKind as HirStmtKind};
use super::initializer::InitializerSource;
use super::lower_hir::StatementIndex;
use super::numeric::X87Excess;
use super::numeric::{Context, ResolveError};
use super::operand::Operand;
use super::pragmas::{FloatingPragmas, PragmaPlacement};
use super::typer::Slot;
use super::types::{DeclaredAs, TypeResolver, is_folded};
use super::validate::{ERROR_LIMIT, with_sources};
use super::{SemaError, SemaErrors};
use crate::ast::{
    self, DeclKind, Declarator, NodeId, ParameterList, Span, Stmt, StmtKind, StorageClass,
    TranslationUnit,
};
use crate::compiler_args::CompilerFlavor;
use crate::compiler_options::ComplexMethod;
use crate::const_expr::{IntegerLiteral, IntegerSizeSuffix, IntegerSuffix, Radix};
use crate::diagnostics::Warning;
use crate::ir::*;
use crate::standard_features::StandardFeatures;
use crate::target_info::TargetEnvironment;
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use num_bigint::{BigUint, Sign};

impl super::Sema<'_> {
    pub fn lower(
        self,
        files: &crate::files::Files,
    ) -> Result<(Module, Vec<SemaError>), SemaErrors> {
        resolve_module(self.unit, self.names, self.items, self.types, files)
    }
}

fn resolve_module(
    unit: &TranslationUnit,
    names: NameResolution,
    items: Vec<super::names::ItemResolution>,
    mut types: TypeResolver,
    files: &crate::files::Files,
) -> Result<(Module, Vec<SemaError>), SemaErrors> {
    let context = Context::for_dialect(&unit.dialect);
    types.next_binding = names
        .bindings
        .iter()
        .map(|b| b.value.id.0 + 1)
        .max()
        .unwrap_or(0)
        .max(types.next_binding);
    types.entities = super::entity::Entities::default();
    let mut module = Module::new(context.target.clone());
    module.zero_init_padding_bits = types.dialect().options().codegen.zero_init_padding_bits;
    module.alloca = crate::ir::AllocaLayout::for_dialect(types.dialect());
    module.hosted = types.dialect().options().hosted;
    module.nostdinc = types.dialect().options().nostdinc;
    module.null_pointer_is_valid = !types.dialect().options().codegen.delete_null_pointer_checks;
    module.machine =
        crate::ir::MachineCodegen::from_options(&types.dialect().options().codegen, &module.target);
    module.linker_options = types.pragmas.linker_options().to_vec();
    let defined_symbols = defined_symbols(unit, &names);
    let mut lower = Lowerer {
        types,
        module,
        names,
        defined_symbols,
        function_declarations: HashMap::new(),
        function_target: Vec::new(),
        builtin_declarations: HashMap::new(),
        alias_annotations: HashMap::new(),
        alias_c_types: HashMap::new(),
        break_targets: Vec::new(),
        continue_targets: Vec::new(),
        seh_leave_targets: Vec::new(),
        jump_targets: HashMap::new(),
        switches: Vec::new(),
        in_function: false,
        in_naked_function: false,
        in_constant_initializer: false,
        files: files.clone(),
        return_type: None,
        ms_asm_return: Vec::new(),
        floating_pragmas: FloatingPragmas::new(unit.dialect.flavor(), context.region),
        compound_start: false,
        open_macros: Vec::new(),
        macro_value_hole: None,
        bare_weakrefs: HashSet::new(),
        register_variables: HashMap::new(),
        specializations: Default::default(),
        nested_functions: Vec::new(),
        context,
    };
    let mut poisoned = HashSet::new();
    let mut error_count = 0;
    let mut produced: Vec<Produced> = Vec::with_capacity(unit.decls.len());
    for (declaration, item) in unit.decls.iter().zip(items) {
        if let Some(diagnostics) = lower.types.item_diagnostics.remove(&declaration.id) {
            lower.types.diagnostics.extend(diagnostics);
        }
        let errors: Vec<ResolveError> = if item.errors.is_empty() {
            let mut marks = Marks::default();
            let Err(error) = lower
                .declare_implicit_functions(item.declared.clone())
                .and_then(|()| {
                    marks = Marks::of(&lower);
                    lower_item(&mut lower, declaration, unit.dialect.features())
                })
            else {
                let mut slot = marks.produced(&lower, declaration);
                if slot.functions.is_empty()
                    && (slot.globals.is_empty()
                        || matches!(declaration.value, DeclKind::Function(_)))
                    && defines_symbol(&declaration.value)
                    && let Some(name) = declaration.value.names().first().copied()
                {
                    slot.redefined = lower
                        .module
                        .functions
                        .iter()
                        .find(|function| function.value.name == name)
                        .map(|function| function.id)
                        .or_else(|| {
                            lower
                                .module
                                .globals
                                .iter()
                                .find(|global| global.variable.name == name)
                                .map(|global| global.id)
                        });
                }
                produced.push(slot);
                continue;
            };
            lower.reset_after_failed_item();
            let uses_poisoned = lower.names.references[item.references]
                .iter()
                .any(|reference| poisoned.contains(&reference.binding));
            if uses_poisoned {
                vec![]
            } else {
                vec![error.checked()]
            }
        } else {
            item.errors.into_iter().map(ResolveError::Names).collect()
        };
        produced.push(Produced::default());
        poisoned.extend(item.declared.map(BindingId));
        for error in &errors {
            lower.types.diagnostics.push(item_error(error, declaration));
        }
        error_count += errors.len();
        if error_count > ERROR_LIMIT {
            break;
        }
    }
    if error_count > 0 {
        with_sources(std::mem::take(&mut lower.types.diagnostics), files)?;
    }
    let mut type_nodes = HashMap::new();
    let definitions: Vec<_> = lower.types.spanned_definitions().collect();
    for span in definitions {
        let id = span.value.id;
        if let Some(entries) = lower.alias_annotations.remove(&id) {
            lower.module.annotate(&span, entries);
        }
        if let Some(c) = lower.alias_c_types.remove(&id) {
            lower.types.c_nodes.insert(span.id, c);
        }
        if let Some(inner) = lower.types.inner_comments.remove(&id) {
            lower
                .module
                .comments
                .owned
                .entry(span.id)
                .or_default()
                .inner = inner;
        }
        type_nodes.insert(id, span.id);
        lower.module.types.push(span);
    }
    lower
        .module
        .comments
        .owned
        .extend(std::mem::take(&mut lower.types.comments.owned));
    let record_tags: HashMap<NodeId, String> = lower
        .types
        .definitions
        .iter()
        .filter(|definition| matches!(definition.kind, TypeDefinitionKind::Record { .. }))
        .filter_map(|definition| Some((*type_nodes.get(&definition.id)?, definition.name.clone()?)))
        .collect();
    attach_declaration_comments(
        &mut lower.module.comments,
        unit,
        &produced,
        &type_nodes,
        &record_tags,
    );
    for global in &mut lower.module.globals {
        if global.definition
            && let Type::Array { length, .. } = &mut global.value.variable.ty
            && length.is_none()
        {
            *length = Some(1);
        }
    }
    lower.module.macros = unit.macros.clone();
    lower.finish_module(unit).map_err(|error| SemaErrors {
        errors: vec![SemaError::resolve_error(&error.checked(), files)],
    })?;
    lower.module.c_types.types = lower.types.ctypes;
    lower.module.c_types.definitions = lower.types.definitions;
    lower.module.c_types.record_fields = lower.types.record_fields;
    let diagnostics = with_sources(lower.types.diagnostics, files)?;
    Ok((lower.module, diagnostics))
}

#[derive(Default)]
struct Marks {
    definitions: usize,
    globals: usize,
    functions: usize,
}

impl Marks {
    fn of(lower: &Lowerer) -> Self {
        Self {
            definitions: lower.types.definitions.len(),
            globals: lower.module.globals.len(),
            functions: lower.module.functions.len(),
        }
    }

    fn produced(&self, lower: &Lowerer, declaration: &ast::Decl) -> Produced {
        let mut types: Vec<TypeId> = match &declaration.value {
            DeclKind::Declaration(item) => lower.types.defined_tag_type(&item.specifiers),
            _ => None,
        }
        .into_iter()
        .collect();
        for definition in &lower.types.definitions[self.definitions..] {
            if !types.contains(&definition.id) {
                types.push(definition.id);
            }
        }
        Produced {
            types,
            globals: lower.module.globals[self.globals..]
                .iter()
                .map(|global| global.id)
                .collect(),
            functions: lower.module.functions[self.functions..]
                .iter()
                .map(|function| function.id)
                .collect(),
            redefined: None,
        }
    }
}

#[derive(Default)]
struct Produced {
    types: Vec<TypeId>,
    globals: Vec<NodeId>,
    functions: Vec<NodeId>,
    redefined: Option<NodeId>,
}

fn defined_symbols(unit: &TranslationUnit, names: &NameResolution) -> HashSet<BindingId> {
    let mut defined = HashSet::new();
    for declaration in &unit.decls {
        match &declaration.value {
            DeclKind::Function(_) => defined.extend(names.declarations.get(&declaration.id)),
            DeclKind::Declaration(item) if item.specifiers.storage != StorageClass::Typedef => {
                let tentative = item.specifiers.storage != StorageClass::Extern;
                defined.extend(
                    item.declarators
                        .iter()
                        .filter(|declarator| {
                            declarator.declarator.function_parameters().is_none()
                                && (tentative || declarator.initializer.is_some())
                        })
                        .filter_map(|declarator| names.declarations.get(&declarator.id)),
                );
            }
            _ => {}
        }
    }
    defined
}

fn defines_symbol(declaration: &DeclKind) -> bool {
    match declaration {
        DeclKind::Function(_) => true,
        DeclKind::Declaration(item) => item
            .declarators
            .iter()
            .any(|declarator| declarator.initializer.is_some()),
        _ => false,
    }
}

fn attach_declaration_comments(
    comments: &mut Comments,
    unit: &TranslationUnit,
    produced: &[Produced],
    type_nodes: &HashMap<TypeId, NodeId>,
    record_tags: &HashMap<NodeId, String>,
) {
    let mut siblings = Vec::new();
    let mut placed = Vec::new();
    let mut seen = HashSet::new();
    for (index, (declaration, produced)) in unit.decls.iter().zip(produced).enumerate() {
        if let DeclKind::Comment(group) = &declaration.value {
            siblings.push(Sibling::Comment(declaration.derive(Comment::from(group))));
            continue;
        }
        let nodes: Vec<NodeId> = produced
            .types
            .iter()
            .filter_map(|id| type_nodes.get(id).copied())
            .chain(produced.functions.iter().copied())
            .chain(produced.globals.iter().copied())
            .collect();
        let fresh: Vec<NodeId> = nodes
            .iter()
            .copied()
            .filter(|node| seen.insert(*node))
            .collect();
        let forward = match &declaration.value {
            DeclKind::Declaration(item) => match &item.specifiers.ty {
                ast::TypeSpecifier::Tag(ast::TagSpecifier::Reference { name, .. }) => {
                    Some(name.value.clone())
                }
                _ => None,
            },
            _ => None,
        };
        siblings.push(
            match (
                fresh.first().filter(|_| produced.redefined.is_none()),
                fresh.last().filter(|_| produced.redefined.is_none()),
                nodes.first(),
                produced.redefined,
                forward,
            ) {
                (Some(&first), Some(&last), _, _, _) => match record_tags.get(&first) {
                    Some(tag) => Sibling::Record {
                        first,
                        last,
                        tag: tag.clone(),
                    },
                    None => Sibling::Node { first, last },
                },
                (None, _, Some(&node), None, _) | (None, _, _, Some(node), _) => {
                    Sibling::Definition {
                        node,
                        tag: record_tags.get(&node).cloned(),
                    }
                }
                (None, _, None, None, Some(tag)) => Sibling::Forward { tag },
                _ => Sibling::Skipped,
            },
        );
        if let Some(Sibling::Definition { node, .. }) = siblings.last() {
            placed.push((*node, declaration.expansion.file, index));
        }
        placed.extend(
            fresh
                .into_iter()
                .map(|node| (node, declaration.expansion.file, index)),
        );
    }
    let mut last_placement = HashMap::new();
    for (position, (node, _, _)) in placed.iter().enumerate() {
        last_placement.insert(*node, position);
    }
    let order: Vec<_> = placed
        .into_iter()
        .enumerate()
        .filter(|(position, (node, _, _))| last_placement[node] == *position)
        .map(|(_, entry)| entry)
        .collect();
    let positions: Vec<usize> = (0..=siblings.len())
        .map(|index| order.iter().filter(|(_, _, decl)| *decl < index).count())
        .collect();
    for (index, comment) in comments.distribute(siblings) {
        comments.detached.push(Detached {
            comment,
            position: positions[index],
        });
    }
    comments.order = order
        .into_iter()
        .map(|(node, file, _)| (node, file))
        .collect();
}

fn item_error(error: &ResolveError, item: &ast::Decl) -> SemaError {
    super::validate::error(
        item.provenance,
        error.loc().unwrap_or(item.expansion),
        error.to_string(),
    )
}

impl Lowerer {
    fn finish_module(&mut self, unit: &TranslationUnit) -> Result<(), ResolveError> {
        self.resolve_object_requests(unit)?;
        self.finish_functions(unit.dialect.inline_semantics())?;
        self.complete_declaration_abis()?;
        self.constant_asm_operands();
        self.mark_folded_branches();
        let declared: Vec<_> = self.types.entities.types().collect();
        let access = declared
            .iter()
            .map(|(id, c)| (*id, self.types.access_of(*c)))
            .collect();
        self.module.c_types.nodes = std::mem::take(&mut self.types.c_nodes);
        self.module.literal_spellings = std::mem::take(&mut self.types.literal_spellings);
        self.module.c_types.bindings = declared
            .into_iter()
            .chain(self.types.locals.iter().map(|(id, c)| (*id, *c)))
            .collect();
        let flavor = self.types.flavor();
        let order = if flavor.is_gcc() {
            EvaluationOrder::Gcc {
                arguments_reversed: self.context.target.family.is_x86(),
            }
        } else {
            EvaluationOrder::Clang
        };
        super::effects_statements::normalize(
            &mut self.module,
            self.types.next_binding,
            access,
            order,
        )
    }

    fn complete_declaration_abis(&mut self) -> Result<(), ResolveError> {
        for index in 0..self.module.functions.len() {
            let function = &self.module.functions[index].value;
            if function.abi.is_some() {
                continue;
            }
            let signature = self
                .types
                .entities
                .ty(&function.id)
                .ok_or(ResolveError::Internal("missing function type"))?;
            let ty = self.types.ir_type(signature);
            let id = self.module.functions[index].value.id;
            let features = self.declared_target(id);
            self.module.functions[index].value.abi =
                self.declaration_abi(signature, &ty, &features)?;
        }
        Ok(())
    }

    fn declare_implicit_functions(
        &mut self,
        declared: std::ops::Range<u32>,
    ) -> Result<(), ResolveError> {
        for id in declared.map(BindingId) {
            if self.names.implicit_functions.contains(&id) {
                self.declare_implicit_function(id)?;
            }
        }
        Ok(())
    }

    fn declare_implicit_function(&mut self, id: BindingId) -> Result<(), ResolveError> {
        let binding = self
            .names
            .bindings
            .iter()
            .find(|binding| binding.value.id == id)
            .ok_or(ResolveError::Internal("missing declaration binding"))?
            .clone();
        let convention = self.types.default_convention(None);
        let resolved = self.types.ctypes.implicit_function(convention);
        let ty = self.types.ir_type(resolved);
        let abi = Some(self.c_abi_signature(resolved, &ty, None, &[])?);
        self.types.entities.declare(id, resolved, false);
        self.record_implicit_function(id);
        let mut symbol = SymbolAttributes::default();
        self.types.pragmas.apply(&binding.name, &mut symbol);
        let function = binding.derive(Function {
            id,
            name: binding.name.clone(),
            parameters: Parameters::Unprototyped,
            return_type: Some(self.context.int_type()),
            abi,
            linkage: Linkage::External,
            symbol,
            semantics: Default::default(),
            body: None,
            fallthrough: None,
        });
        let name = &binding.name;
        let unknown_builtin =
            self.types.dialect().flavor().is_clang() && name.starts_with("__builtin_");
        let message = match self.types.dialect().flavor() {
            CompilerFlavor::Clang if unknown_builtin => format!("use of unknown builtin '{name}'"),
            CompilerFlavor::Msvc => {
                format!("implicit declaration of function '{name}'; assuming extern returning int")
            }
            CompilerFlavor::Clang if self.types.dialect().standard().at_least_c99() => format!(
                "call to undeclared function '{name}'; ISO C99 and later do not support implicit function declarations"
            ),
            CompilerFlavor::Clang | CompilerFlavor::Gcc => {
                format!("implicit declaration of function '{name}'")
            }
        };
        if unknown_builtin {
            self.types.warn_error_by_default(
                Warning::ImplicitFunctionDeclaration,
                &message,
                &function,
            );
        } else {
            self.warn(Warning::ImplicitFunctionDeclaration, &message, &function);
        }
        let mut metadata = vec![("c_implicit".into(), "true".into())];
        metadata.extend(self.types.render(resolved).entries());
        self.module.annotate(&function, metadata);
        self.types.record_c_type(&function, resolved);
        self.declare_function(function)
    }

    fn reset_after_failed_item(&mut self) {
        self.break_targets.clear();
        self.continue_targets.clear();
        self.seh_leave_targets.clear();
        self.switches.clear();
        self.ms_asm_return.clear();
        self.in_function = false;
        self.in_naked_function = false;
        self.types.function_names = None;
        self.return_type = None;
        self.compound_start = false;
    }
}

fn lower_item(
    lower: &mut Lowerer,
    declaration: &ast::Decl,
    features: StandardFeatures,
) -> Result<(), ResolveError> {
    match &declaration.value {
        DeclKind::Comment(_) => {}
        DeclKind::StaticAssert(_) => {}
        DeclKind::Attribute(attributes) => {
            if lower.types.flavor().is_gcc() {
                for attribute in attributes {
                    lower.warn(Warning::IgnoredAttributes, "attribute ignored", attribute);
                }
            }
        }
        DeclKind::Pragma(pragma) => {
            lower.floating_pragmas.apply(
                &mut lower.context.region,
                &pragma.kind,
                PragmaPlacement::File,
            )?;
        }
        DeclKind::Asm(asm) => {
            let lowered = declaration.derive(lower.asm(asm)?);
            lower.module.asm.push(lowered);
        }
        DeclKind::Declaration(item) => {
            lower.declaration(item, true)?;
        }
        DeclKind::Function(function) => {
            let lowered = lower.function_definition(
                declaration.id,
                &declaration.derive(()),
                function,
                features.main_implicit_return_zero,
                false,
            )?;
            lower.declare_function(lowered)?;
        }
    }
    Ok(())
}

impl Lowerer {
    pub(super) fn function_definition(
        &mut self,
        node: ast::NodeId,
        declaration: &Span<()>,
        function: &ast::FunctionDefinition,
        main_returns_zero: bool,
        nested: bool,
    ) -> Result<Span<Function>, ResolveError> {
        if !nested && self.types.flavor().is_gcc() {
            self.analyze_nested_functions(&function.body)?;
        }
        let attributes = function
            .specifiers
            .attributes_with(&function.declarator, &function.attributes)
            .collect::<Vec<_>>();
        self.types
            .check_attributes(attributes.iter().copied(), Subject::Function)
            .map_err(ResolveError::checked)?;
        let mut symbol = function_symbol(
            attributes.iter().copied(),
            None,
            self.types.flavor().is_clang(),
        )
        .map_err(ResolveError::checked)?;
        let name = function
            .declarator
            .name()
            .ok_or(ResolveError::Internal("unnamed function"))?;
        self.types.pragmas.apply(name, &mut symbol);
        let id = self.declaration_id(node, name)?;
        self.record_function(id, node, &function.specifiers, &attributes, true, true)
            .map_err(ResolveError::checked)?;
        let resolved = self.resolve_type(&function.specifiers, &function.declarator)?;
        let resolved = self
            .types
            .apply_convention(resolved, &function.attributes)?;
        let resolved = self.types.inherit_convention(id, resolved);
        let (return_c, ..) = self
            .types
            .ctypes
            .function_parts(resolved)
            .ok_or(ResolveError::Internal("function definition declarator"))?;
        let c_return = self.types.render(return_c).spelling;
        let ty = self.types.object_type(resolved, "void function type")?;
        let Type::Function {
            return_type,
            variadic: _,
            convention: _,
            ..
        } = &ty
        else {
            return Err(ResolveError::Internal("function definition declarator"));
        };
        let return_type = return_type.as_ref().map(|ty| (**ty).clone());
        let target = self.declared_target(id);
        let abi = Some(self.c_abi_signature(resolved, &ty, None, &target)?);
        self.redeclared(node, id)?;
        let mut metadata = vec![
            (
                "c_storage".into(),
                function.specifiers.storage.as_str().into(),
            ),
            ("c_return".into(), c_return),
        ];
        metadata.extend(self.types.render(resolved).entries());
        let params = function
            .declarator
            .function_parameters()
            .ok_or(ResolveError::Internal("missing function parameters"))?;
        if matches!(params, ParameterList::IdentifierList { .. }) {
            self.warn(
            Warning::DeprecatedNonPrototype,
            "a function definition without a prototype is deprecated in all versions of C and is not supported in C23",
            declaration,
        );
        }
        let mut prologue = Vec::new();
        self.in_function = true;
        self.function_target = target;
        self.in_naked_function = self.is_naked(id);
        self.types.function_names = Some(self.types.function_names(resolved, name));
        self.return_type = return_type.as_ref().map(|_| return_c);
        let body = self
            .parameters(params, Some(&mut prologue))
            .and_then(|parameters| {
                let body = self.compound(|lower| {
                    lower.statements(&function.body, return_type.as_ref().map(|_| return_c))
                })?;
                prologue.extend(body);
                Ok((parameters, prologue))
            });
        self.in_function = false;
        self.function_target = Vec::new();
        self.in_naked_function = false;
        self.types.function_names = None;
        self.return_type = None;
        let (parameters, mut body) = body?;
        let asm_return =
            self.finish_ms_asm_return(&declaration.derive(()), return_type.as_ref(), &mut body)?;
        let fallthrough = if let Some(value) = asm_return {
            Fallthrough::Return(Box::new(value))
        } else if name == "main"
            && return_type == Some(self.context.int_type())
            && main_returns_zero
        {
            Fallthrough::ReturnZero
        } else if return_type.is_none() {
            Fallthrough::ReturnVoid
        } else {
            Fallthrough::UndefinedIfUsed
        };
        let lowered = declaration.derive(Function {
            id,
            name: name.into(),
            parameters,
            return_type,
            abi,
            linkage: if nested {
                Linkage::Internal
            } else {
                linkage(function.specifiers.storage).map_err(ResolveError::checked)?
            },
            symbol,
            semantics: Default::default(),
            body: Some(body),
            fallthrough: Some(fallthrough),
        });
        self.module.annotate(&lowered, metadata);
        self.types.record_c_type(&lowered, resolved);
        Ok(lowered)
    }
}

pub(super) fn linkage(storage: StorageClass) -> Result<Linkage, ResolveError> {
    match storage {
        StorageClass::Static => Ok(Linkage::Internal),
        StorageClass::None | StorageClass::Extern => Ok(Linkage::External),
        _ => Err(ResolveError::Rejected("linkage storage class")),
    }
}

pub(super) fn applies(attribute: &Span<ast::Attribute>, subject: Subject) -> bool {
    !matches!(
        super::attributes::declaration_use(&attribute.value, subject),
        Use::Inapplicable { .. }
    )
}

pub(super) fn symbol_attributes<'a>(
    attributes: impl IntoIterator<Item = &'a Span<ast::Attribute>>,
    asm_label: Option<&Span<ast::AsmLabel>>,
    clang: bool,
) -> Result<SymbolAttributes, ResolveError> {
    let mut symbol = SymbolAttributes::default();
    let mut weakref = false;
    if let Some(label) = asm_label
        && let ast::AsmLabel::Symbol(name) = &label.value
    {
        symbol.asm_name = Some(name.clone());
    }
    for attribute in attributes {
        match &attribute.value {
            ast::Attribute::Visibility(name) => match name.as_str() {
                "default" => symbol.visibility = Some(Visibility::Default),
                "hidden" => symbol.visibility = Some(Visibility::Hidden),
                "protected" => symbol.visibility = Some(Visibility::Protected),
                "internal" => symbol.visibility = Some(Visibility::Internal),
                _ if clang => {}
                _ => return Err(ResolveError::Rejected("visibility")),
            },
            ast::Attribute::TlsModel(name) => {
                symbol.tls_model = Some(match name.as_str() {
                    "global-dynamic" => TlsModel::GlobalDynamic,
                    "local-dynamic" => TlsModel::LocalDynamic,
                    "initial-exec" => TlsModel::InitialExec,
                    "local-exec" => TlsModel::LocalExec,
                    _ => return Err(ResolveError::Rejected("tls_model")),
                });
            }
            ast::Attribute::Weak => symbol.weak = true,
            ast::Attribute::Alias(target) => symbol.alias = Some(target.clone()),
            ast::Attribute::Section(name) => symbol.section = Some(name.clone()),
            ast::Attribute::Used => symbol.used = true,
            ast::Attribute::Retain => symbol.retain = true,
            ast::Attribute::DllImport => {
                symbol.dll_storage = symbol.dll_storage.or(Some(DllStorage::Import));
            }
            ast::Attribute::DllExport => symbol.dll_storage = Some(DllStorage::Export),
            ast::Attribute::WeakRef(target) => {
                weakref = true;
                symbol.weakref = symbol.weakref.take().or(target.clone());
            }
            ast::Attribute::Ifunc(resolver) => symbol.ifunc = Some(resolver.clone()),
            ast::Attribute::SelectAny => symbol.selectany = true,
            ast::Attribute::ThreadLocal
            | ast::Attribute::Aligned(_)
            | ast::Attribute::AlignAs(_)
            | ast::Attribute::Common
            | ast::Attribute::NoCommon => {}
            _ => {}
        }
    }
    if weakref {
        let alias = symbol.alias.take();
        symbol.weakref = symbol.weakref.take().or(alias);
    }
    Ok(symbol)
}

fn is_bare_weakref(attribute: &Span<ast::Attribute>) -> bool {
    matches!(attribute.value, ast::Attribute::WeakRef(None))
}

// gcc: a bare weakref takes an alias from any redeclaration; ignored on a definition.
fn weak_reference(mut symbol: SymbolAttributes, bare: bool, defined: bool) -> SymbolAttributes {
    if defined {
        symbol.weakref = None;
    } else if bare && symbol.weakref.is_none() {
        symbol.weakref = symbol.alias.take();
    }
    symbol
}

pub(super) fn function_symbol<'a>(
    attributes: impl IntoIterator<Item = &'a Span<ast::Attribute>> + Clone,
    asm_label: Option<&Span<ast::AsmLabel>>,
    clang: bool,
) -> Result<SymbolAttributes, ResolveError> {
    if matches!(
        asm_label.map(|label| &label.value),
        Some(ast::AsmLabel::Register(_))
    ) {
        return Err(ResolveError::Rejected("register asm label on function"));
    }
    if attributes
        .clone()
        .into_iter()
        .any(|attribute| matches!(&attribute.value, ast::Attribute::ThreadLocal))
    {
        return Err(ResolveError::Rejected("thread-local function"));
    }
    symbol_attributes(
        attributes.into_iter().filter(|attribute| {
            matches!(
                &attribute.value,
                ast::Attribute::Visibility(_)
                    | ast::Attribute::Weak
                    | ast::Attribute::Alias(_)
                    | ast::Attribute::WeakRef(_)
                    | ast::Attribute::Ifunc(_)
                    | ast::Attribute::Section(_)
                    | ast::Attribute::Used
                    | ast::Attribute::Retain
                    | ast::Attribute::DllImport
                    | ast::Attribute::DllExport
            )
        }),
        asm_label,
        clang,
    )
}

impl Lowerer {
    fn c_attribute_metadata<'a>(
        &mut self,
        attributes: impl IntoIterator<Item = &'a Span<ast::Attribute>>,
    ) -> Result<Option<(String, String)>, ResolveError> {
        self.render_c_attributes(attributes.into_iter().map(|attribute| &attribute.value))
    }

    pub(super) fn render_c_attributes<'a>(
        &mut self,
        attributes: impl IntoIterator<Item = &'a ast::Attribute>,
    ) -> Result<Option<(String, String)>, ResolveError> {
        let mut folded = Vec::new();
        for attribute in attributes {
            folded.push(self.fold_c_attribute(attribute)?);
        }
        Ok((!folded.is_empty()).then(|| ("c_attributes".into(), format!("{folded:?}"))))
    }

    fn fold_attribute_expr(&mut self, expression: &ast::Expr) -> Result<ast::Expr, ResolveError> {
        let value = self.types.constant_integer(expression)?;
        let magnitude = value.magnitude().clone();
        let literal = Box::new(
            expression.derive(ast::ExprKind::IntegerLiteral(IntegerLiteral {
                spelling: magnitude.to_string(),
                value: magnitude,
                radix: Radix::Decimal,
                suffix: IntegerSuffix {
                    unsigned: false,
                    size: IntegerSizeSuffix::None,
                },
                imaginary: false,
            })),
        );
        if value.sign() == Sign::Minus {
            Ok(Box::new(expression.derive(ast::ExprKind::Unary {
                op: crate::const_expr::UnaryOp::Minus,
                operand: literal,
            })))
        } else {
            Ok(literal)
        }
    }

    fn fold_c_attribute(
        &mut self,
        attribute: &ast::Attribute,
    ) -> Result<ast::Attribute, ResolveError> {
        let fold = |this: &mut Self, expression: &ast::Expr| this.fold_attribute_expr(expression);
        Ok(match attribute {
            ast::Attribute::AddressSpace(expression) => {
                ast::Attribute::AddressSpace(fold(self, expression)?)
            }
            ast::Attribute::PassObjectSize { size_type, dynamic } => {
                ast::Attribute::PassObjectSize {
                    size_type: fold(self, size_type)?,
                    dynamic: *dynamic,
                }
            }
            ast::Attribute::Aligned(expression) => ast::Attribute::Aligned(fold(self, expression)?),
            ast::Attribute::AlignAs(ast::AlignAsOperand::Expr(expression)) => {
                ast::Attribute::AlignAs(ast::AlignAsOperand::Expr(fold(self, expression)?))
            }
            ast::Attribute::VectorSize(expression) => {
                ast::Attribute::VectorSize(fold(self, expression)?)
            }
            ast::Attribute::AssumeAligned(expressions) => ast::Attribute::AssumeAligned(
                expressions
                    .iter()
                    .map(|expression| fold(self, expression))
                    .collect::<Result<_, _>>()?,
            ),
            ast::Attribute::AllocSize(expressions) => ast::Attribute::AllocSize(
                expressions
                    .iter()
                    .map(|expression| fold(self, expression))
                    .collect::<Result<_, _>>()?,
            ),
            ast::Attribute::AllocAlign(expression) => {
                ast::Attribute::AllocAlign(fold(self, expression)?)
            }
            ast::Attribute::Malloc {
                deallocator,
                argument,
            } => ast::Attribute::Malloc {
                deallocator: deallocator.clone(),
                argument: argument
                    .as_ref()
                    .map(|argument| fold(self, argument))
                    .transpose()?,
            },
            ast::Attribute::ExtVectorType(expression) => {
                ast::Attribute::ExtVectorType(fold(self, expression)?)
            }
            ast::Attribute::NeonVectorType(expression) => {
                ast::Attribute::NeonVectorType(fold(self, expression)?)
            }
            ast::Attribute::ArmSveVectorBits(expression) => {
                ast::Attribute::ArmSveVectorBits(fold(self, expression)?)
            }
            ast::Attribute::CallingConvention(ast::CallingConvention::RegParm(expression)) => {
                ast::Attribute::CallingConvention(ast::CallingConvention::RegParm(fold(
                    self, expression,
                )?))
            }
            attribute => attribute.clone(),
        })
    }

    fn resolve_object_requests(&mut self, unit: &TranslationUnit) -> Result<(), ResolveError> {
        let msvc_target = self.context.target.environment == TargetEnvironment::Msvc;
        for function in &mut self.module.functions {
            let id = function.value.id;
            if let Some(linkage) = self.types.entities.linkage(id) {
                function.value.linkage = linkage;
            }
            if let Some(symbol) = self.types.entities.symbol(id) {
                function.value.symbol = weak_reference(
                    symbol.clone(),
                    self.bare_weakrefs.contains(&id),
                    function.value.body.is_some(),
                );
            }
        }
        for global in &mut self.module.globals {
            let loc = global.expansion;
            let global = &mut global.value;
            let id = global.variable.id;
            if let Some(linkage) = self.types.entities.linkage(id) {
                global.linkage = linkage;
                if let Some(storage) = self.types.entities.storage(id) {
                    global.variable.storage = storage;
                }
                global.definition = self.types.entities.definition(id);
                if let Some(symbol) = self.types.entities.symbol(id) {
                    global.symbol = weak_reference(
                        symbol.clone(),
                        self.bare_weakrefs.contains(&id),
                        global.variable.initializer.is_some(),
                    );
                    global.definition &= global.symbol.weakref.is_none();
                }
            }
            let request = self.types.entities.request(&global.variable.id);
            global.variable.alignment = self
                .types
                .object_alignment_override(
                    &global.variable.ty,
                    self.types.entities.ty(&id),
                    request.alignment,
                )
                .map_err(|error| error.checked().at(loc))?;
            if global.variable.access.atomic
                && let Some(atomic) = self
                    .types
                    .atomic_object_alignment(&global.variable.ty)
                    .map_err(|error| error.checked().at(loc))?
            {
                global.variable.alignment = Some(
                    global
                        .variable
                        .alignment
                        .map_or(atomic, |alignment| alignment.max(atomic)),
                );
            }
            let symbol = &global.symbol;
            let tentative = global.definition
                && global.variable.initializer.is_none()
                && matches!(global.linkage, Linkage::External)
                && global.variable.storage == StorageDuration::Static
                && symbol.alias.is_none()
                && symbol.section.is_none()
                && !symbol.weak
                && !symbol.selectany
                && !(msvc_target && request.alignment.is_some());
            global.common = tentative && request.common.unwrap_or(unit.dialect.options().common);
        }
        Ok(())
    }

    fn redeclared(&mut self, node: ast::NodeId, id: BindingId) -> Result<(), ResolveError> {
        if let Some(error) = self.types.unsupported_declarations.get(&node) {
            return Err(error.clone());
        }
        let recorded = *self
            .types
            .declared_types
            .get(&node)
            .ok_or(ResolveError::Internal(
                "declaration type not recorded by the checker",
            ))?;
        self.types.entities.declare(id, recorded, false);
        Ok(())
    }

    fn declare_global(&mut self, global: Span<Global>) -> Result<(), ResolveError> {
        let id = global.value.variable.id;
        self.types.entities.merge_declaration(
            id,
            global.value.linkage,
            Some(global.value.variable.storage),
            global.value.definition,
            global.value.symbol.clone(),
        );
        let Some(index) = self
            .module
            .globals
            .iter()
            .position(|existing| existing.value.variable.id == id)
        else {
            self.module.globals.push(global);
            return Ok(());
        };
        let merged = self
            .types
            .entities
            .ty(&id)
            .ok_or(ResolveError::Internal("untyped global redeclaration"))?;
        let merged_ty = self.types.ir_type(merged);
        let merged_quals = self.types.ctypes.quals(merged);
        let merged_access = self.types.access_of(merged);
        let existing = &mut self.module.globals[index];
        if global.value.variable.initializer.is_some()
            || global.value.definition && !existing.value.definition
        {
            existing.spelling = global.spelling;
            existing.expansion = global.expansion;
            existing.provenance = global.provenance;
            existing.macro_origin = global.macro_origin;
            existing.macro_nesting = global.macro_nesting;
            existing.leading_space = global.leading_space;
        }
        let global = global.value;
        let existing = &mut existing.value;
        existing.definition |= global.definition;
        existing.variable.ty = merged_ty;
        existing.variable.restrict = merged_quals.is_restrict;
        existing.variable.is_const = merged_quals.is_const;
        existing.variable.access = merged_access;
        if global.variable.initializer.is_some() {
            if existing.variable.initializer.is_some() {
                return Err(ResolveError::Internal("multiple global initializers"));
            }
            existing.variable.initializer = global.variable.initializer;
        }
        Ok(())
    }

    fn declare_function(&mut self, function: Span<Function>) -> Result<(), ResolveError> {
        let id = function.value.id;
        self.types.entities.merge_declaration(
            id,
            function.value.linkage,
            None,
            function.value.body.is_some(),
            function.value.symbol.clone(),
        );
        let Some(index) = self
            .module
            .functions
            .iter()
            .position(|existing| existing.value.id == id)
        else {
            self.module.functions.push(function);
            return Ok(());
        };
        let existing = &self.module.functions[index];
        let parameterized = matches!(&function.value.parameters, Parameters::Prototype { fixed, .. } if !fixed.is_empty());
        if parameterized
            && existing.value.body.is_none()
            && matches!(existing.value.parameters, Parameters::Unprototyped)
        {
            let subsequent = if function.value.body.is_some() {
                "definition"
            } else {
                "declaration"
            };
            let message = format!(
                "a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent {subsequent}"
            );
            let anchor = existing.derive(());
            self.warn(Warning::DeprecatedNonPrototype, &message, &anchor);
        }
        let existing = &mut self.module.functions[index];
        if function.value.body.is_some() {
            *existing = Span {
                id: existing.id,
                ..function
            };
        } else if existing.value.body.is_none()
            && matches!(existing.value.parameters, Parameters::Unprototyped)
        {
            existing.value = function.value;
        }
        Ok(())
    }

    pub(super) fn parameters(
        &mut self,
        params: &ParameterList,
        mut prologue: Option<&mut Vec<Span<Statement>>>,
    ) -> Result<Parameters, ResolveError> {
        if matches!(params, ParameterList::Empty)
            && !self.types.features().empty_parens_are_prototype
        {
            return Ok(Parameters::Unprototyped);
        }
        if prologue.is_some() {
            for parameter in params.forward_parameters() {
                let Some(name) = parameter.declarator.name() else {
                    continue;
                };
                let resolved =
                    self.resolve_parameter_type(&parameter.specifiers, &parameter.declarator)?;
                let declared_array = parameter.declarator.array_parameter().unwrap_or_default();
                let adjusted = self
                    .types
                    .parameter_shape(resolved, declared_array)?
                    .adjusted;
                let id = self.declaration_id(parameter.id, name)?;
                self.types.entities.declare(id, adjusted, false);
            }
        }
        let mut fixed = Vec::new();
        for parameter in params.parameters() {
            let attributes = || {
                parameter
                    .specifiers
                    .attributes_with(&parameter.declarator, &parameter.attributes)
            };
            self.types
                .check_attributes(attributes(), Subject::Parameter)
                .map_err(ResolveError::checked)?;
            let alignment = super::types::requested_alignment(&mut self.types, attributes())?;
            if let Some(alignment) = alignment {
                let rejected_by = if attributes()
                    .any(|attribute| matches!(&attribute.value, ast::Attribute::AlignAs(_)))
                {
                    "clang and gcc"
                } else {
                    "gcc"
                };
                self.warn(
                    Warning::ParameterAlignment,
                    &format!(
                        "alignment of {alignment} on a function parameter is rejected by {rejected_by}"
                    ),
                    parameter,
                );
            }
            if let Some(prologue) = prologue.as_deref_mut() {
                let anchor = parameter.derive(());
                self.capture_extents(
                    Some(&parameter.specifiers.ty),
                    &parameter.declarator,
                    &anchor,
                    prologue,
                )?;
            }
            let resolved =
                self.resolve_parameter_type(&parameter.specifiers, &parameter.declarator)?;
            self.types.check_function_type_attributes(
                attributes(),
                resolved,
                DeclaredAs::Parameter,
            );
            let declared_array = parameter.declarator.array_parameter().unwrap_or_default();
            let shape = self.types.parameter_shape(resolved, declared_array)?;
            let adjusted = shape.adjusted;
            let name = parameter.declarator.name();
            let id = match (prologue.is_some(), name) {
                (true, Some(name)) => self.declaration_id(parameter.id, name)?,
                _ => self.fresh(),
            };
            self.types.entities.declare(
                id,
                adjusted,
                parameter.specifiers.storage == StorageClass::Register,
            );
            self.types.entities.merge_request(
                id,
                super::entity::ObjectRequest {
                    alignment,
                    common: None,
                },
            )?;
            let promoted = self.types.promoted_parameters.get(&parameter.id).copied();
            if let (Some(promoted), Some(prologue)) = (promoted, prologue.as_deref_mut()) {
                let slot = self.fresh();
                self.types.entities.declare(slot, promoted, false);
                let ty = self.types.ir_type(promoted);
                let passed = Operand {
                    value: Value {
                        ty: ty.clone(),
                        node: parameter.derive(ValueKind::Read {
                            place: Place::new(
                                ty.clone(),
                                PlaceKind::Binding(slot),
                                Access::default(),
                            ),
                            ordering: None,
                        }),
                    },
                    c: promoted,
                };
                let initializer = self.converted_at(parameter, Slot::Parameter, passed)?;
                let local = parameter.derive(Statement::Let(Variable {
                    id,
                    name: name.unwrap_or_default().into(),
                    ty: shape.ty,
                    storage: StorageDuration::Automatic,
                    restrict: shape.qualifiers.is_restrict,
                    is_const: shape.qualifiers.is_const,
                    access: Access {
                        volatile: shape.qualifiers.is_volatile,
                        atomic: shape.qualifiers.is_atomic,
                        align: None,
                    },
                    constexpr: false,
                    alignment: None,
                    cleanup: None,
                    register: None,
                    initializer: Some(initializer.value),
                    auto_init: None,
                    byref: false,
                }));
                self.module
                    .annotate(&local, self.types.render(resolved).entries());
                self.types.record_c_type(&local, resolved);
                prologue.push(local);
                let slot = parameter.derive(Parameter {
                    id: slot,
                    name: name.map(str::to_owned),
                    ty,
                    restrict: false,
                    is_const: false,
                    access: Access::default(),
                    array: None,
                });
                self.module
                    .annotate(&slot, self.types.render(promoted).entries());
                self.types.record_c_type(&slot, promoted);
                self.module
                    .comments
                    .own_groups(slot.id, &parameter.comments);
                fixed.push(slot);
                continue;
            }
            let lowered = parameter.derive(Parameter {
                id,
                name: name.map(str::to_owned),
                ty: shape.ty,
                restrict: shape.qualifiers.is_restrict,
                is_const: shape.qualifiers.is_const,
                access: Access {
                    volatile: shape.qualifiers.is_volatile,
                    atomic: shape.qualifiers.is_atomic,
                    align: None,
                },
                array: shape.array,
            });
            let mut c_entries = self.types.render(resolved).entries();
            if let Some(metadata) = self.c_attribute_metadata(attributes())? {
                c_entries.push(metadata);
            }
            self.module.annotate(&lowered, c_entries);
            self.types.record_c_type(&lowered, resolved);
            self.module
                .comments
                .own_groups(lowered.id, &parameter.comments);
            fixed.push(lowered);
        }
        Ok(Parameters::Prototype {
            fixed,
            variadic: params.is_variadic(),
        })
    }

    fn declaration(
        &mut self,
        item: &ast::Declaration,
        global: bool,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        let mut statements = Vec::new();
        if item.declarators.is_empty() {
            for attribute in &item.specifiers.attributes {
                self.warn(
                    Warning::IgnoredAttributes,
                    "attribute ignored; place it after the tag keyword to apply it to the type",
                    attribute,
                );
            }
            if !self.types.declare_forward_tag(&item.specifiers) {
                self.resolve_type(&item.specifiers, &Declarator::Abstract)?;
            }
            if !global
                && let ast::TypeSpecifier::Tag(ast::TagSpecifier::Definition(tag)) =
                    &item.specifiers.ty
                && let Some(anchor) = self.types.tag_span(*tag)
            {
                self.capture_extents(
                    Some(&item.specifiers.ty),
                    &Declarator::Abstract,
                    &anchor,
                    &mut statements,
                )?;
            }
        }
        let storage_class = item.specifiers.storage;
        let inferred = matches!(item.specifiers.ty, ast::TypeSpecifier::Inferred);
        if inferred && self.types.flavor().is_gcc() && item.declarators.len() > 1 {
            return Err(ResolveError::Internal(
                "'auto' may only be used with a single declarator",
            ));
        }
        let mut deduced = None;
        for (index, declarator) in item.declarators.iter().enumerate() {
            let attributes = item
                .specifiers
                .attributes_with(&declarator.declarator, &declarator.attributes);
            if storage_class == StorageClass::Typedef {
                self.types
                    .check_attributes(attributes.clone(), Subject::Typedef)
                    .map_err(ResolveError::checked)?;
            }
            let thread = item.specifiers.is_thread_local
                || attributes
                    .clone()
                    .any(|attribute| matches!(&attribute.value, ast::Attribute::ThreadLocal));
            let name = declarator
                .declarator
                .name()
                .ok_or(ResolveError::Internal("unnamed declaration"))?;
            let folds_bounds = self.types.folds_object_bounds(global, storage_class);
            if !global {
                let anchor = declarator.derive(());
                let folding = std::mem::replace(&mut self.types.fold_const_objects, folds_bounds);
                let captured = self.capture_extents(
                    (index == 0).then_some(&item.specifiers.ty),
                    &declarator.declarator,
                    &anchor,
                    &mut statements,
                );
                self.types.fold_const_objects = folding;
                captured?;
            }
            let value = if inferred {
                let binding = self.declaration_id(declarator.id, name)?;
                let (base, value) = self.infer_type(
                    &item.specifiers,
                    &declarator.declarator,
                    declarator.initializer.as_ref(),
                    binding,
                )?;
                let canonical = self.types.ctypes.canonical(base);
                let placeholder = canonical
                    .local_unqualified()
                    .with(canonical.quals.without(item.specifiers.qualifiers.into()));
                if deduced.is_some_and(|first| first != placeholder) {
                    return Err(ResolveError::Internal(
                        "'auto' deduced as different types in one declaration",
                    ));
                }
                deduced = Some(placeholder);
                self.types.inferred = Some(base);
                Some(value)
            } else {
                None
            };
            let resolved = self
                .types
                .declarator_types
                .get(&declarator.id)
                .cloned()
                .ok_or(ResolveError::Internal(
                    "declarator type not recorded by the checker",
                ))??;
            let resolved = match self.declaration_id(declarator.id, name) {
                Ok(id) => self.types.inherit_convention(id, resolved),
                Err(_) => resolved,
            };
            self.types.check_function_type_attributes(
                attributes.clone(),
                resolved,
                if storage_class != StorageClass::Typedef && self.types.ctypes.is_function(resolved)
                {
                    DeclaredAs::Function
                } else {
                    DeclaredAs::Other
                },
            );
            if let Some(value) = value {
                self.types
                    .check_inferred(resolved, value)
                    .map_err(ResolveError::checked)?;
            }
            let mut c_entries = self.types.render(resolved).entries();
            if item.specifiers.storage == StorageClass::Typedef {
                let explicitly_signed = self.types.explicitly_signed(&item.specifiers.ty);
                let alias = self.types.define_alias(
                    declarator,
                    name.into(),
                    resolved,
                    explicitly_signed,
                    attributes.clone(),
                )?;
                self.alias_annotations.insert(alias, c_entries);
                self.alias_c_types.insert(alias, resolved);
                continue;
            }
            let qualifiers = self.types.ctypes.quals(resolved);
            if item.specifiers.is_constexpr && declarator.initializer.is_none() {
                return Err(ResolveError::Internal(
                    "constexpr object requires an initializer",
                ));
            }
            let ty = match self.types.layout(resolved) {
                Some(ty) => ty,
                None if storage_class == StorageClass::Extern => self.types.ir_type(resolved),
                None => return Err(ResolveError::Internal("object cannot have type void")),
            };
            let id = self.declaration_id(declarator.id, name)?;
            self.types
                .entities
                .declare(id, resolved, storage_class == StorageClass::Register);
            if let Type::Function {
                return_type,
                parameters: parameter_types,
                variadic,
                prototyped,
                convention: _,
                ..
            } = &ty
            {
                if declarator.initializer.is_some() {
                    return Err(ResolveError::Internal("function initializer"));
                }
                if thread {
                    return Err(ResolveError::Internal("thread-local function"));
                }
                if !global && storage_class == StorageClass::Static {
                    return Err(ResolveError::Internal("block scope static function"));
                }
                if !global && storage_class == StorageClass::Auto && self.types.flavor().is_gcc() {
                    self.redeclared(declarator.id, id)?;
                    continue;
                }
                let attributes = item
                    .specifiers
                    .attributes_with(&declarator.declarator, &declarator.attributes)
                    .collect::<Vec<_>>();
                self.types
                    .check_attributes(attributes.iter().copied(), Subject::Function)
                    .map_err(ResolveError::checked)?;
                let mut symbol = function_symbol(
                    attributes.iter().copied(),
                    declarator.asm_label.as_ref(),
                    self.types.flavor().is_clang(),
                )
                .map_err(ResolveError::checked)?;
                if attributes.iter().copied().any(is_bare_weakref) {
                    self.bare_weakrefs.insert(id);
                }
                self.types.pragmas.apply(name, &mut symbol);
                self.record_function(
                    id,
                    declarator.id,
                    &item.specifiers,
                    &attributes,
                    false,
                    global,
                )
                .map_err(ResolveError::checked)?;
                let parameters = match declarator.declarator.function_parameters() {
                    Some(params) => self.parameters(params, None)?,
                    None if !prototyped => Parameters::Unprototyped,
                    None => Parameters::Prototype {
                        fixed: parameter_types
                            .iter()
                            .map(|ty| {
                                Span::new(
                                    Parameter {
                                        id: self.fresh(),
                                        name: None,
                                        ty: ty.clone(),
                                        restrict: false,
                                        is_const: false,
                                        access: Access::default(),
                                        array: None,
                                    },
                                    declarator.spelling,
                                    declarator.expansion,
                                )
                                .with_provenance(declarator.provenance)
                            })
                            .collect(),
                        variadic: *variadic,
                    },
                };
                let features = self.declared_target(id);
                let abi = self.declaration_abi(resolved, &ty, &features)?;
                let lowered = declarator.derive(Function {
                    id,
                    name: name.into(),
                    parameters,
                    return_type: return_type.as_ref().map(|ty| (**ty).clone()),
                    abi,
                    linkage: linkage(storage_class).map_err(ResolveError::checked)?,
                    symbol,
                    semantics: Default::default(),
                    body: None,
                    fallthrough: None,
                });
                self.module.annotate(&lowered, c_entries);
                self.types.record_c_type(&lowered, resolved);
                self.redeclared(declarator.id, id)?;
                self.declare_function(lowered)?;
                continue;
            }
            let linked = global || storage_class == StorageClass::Extern;
            let storage = if !linked && storage_class != StorageClass::Static {
                if thread {
                    return Err(ResolveError::Internal("thread-local automatic variable"));
                }
                StorageDuration::Automatic
            } else if thread {
                StorageDuration::Thread
            } else {
                StorageDuration::Static
            };
            let subject = Subject::Object {
                automatic: storage == StorageDuration::Automatic,
            };
            self.types
                .check_attributes(attributes.clone(), subject)
                .map_err(ResolveError::checked)?;
            let attributes = || attributes.clone().filter(|a| applies(a, subject));
            if let Some(metadata) = self.c_attribute_metadata(attributes())? {
                c_entries.push(metadata);
            }
            if !global && linked && declarator.initializer.is_some() {
                return Err(ResolveError::Internal("block scope extern initializer"));
            }
            let mut symbol = symbol_attributes(
                attributes(),
                declarator.asm_label.as_ref(),
                self.types.flavor().is_clang(),
            )
            .map_err(ResolveError::checked)?;
            if attributes().any(is_bare_weakref) {
                self.bare_weakrefs.insert(id);
            }
            self.types.pragmas.apply(name, &mut symbol);
            let request = super::entity::ObjectRequest {
                alignment: super::types::requested_alignment(&mut self.types, attributes())?,
                common: if attributes()
                    .any(|attribute| matches!(&attribute.value, ast::Attribute::Common))
                {
                    Some(true)
                } else if attributes()
                    .any(|attribute| matches!(&attribute.value, ast::Attribute::NoCommon))
                {
                    Some(false)
                } else {
                    None
                },
            };
            self.types.entities.merge_request(id, request)?;
            let (ty, initializer) = match &declarator.initializer {
                None => (ty, None),
                Some(initializer) if matches!(ty, Type::VariableArray { .. }) => {
                    if !matches!(initializer, ast::Initializer::List(items) if items.is_empty()) {
                        return Err(ResolveError::Internal("variable length array initializer"));
                    }
                    let value = Value {
                        ty: ty.clone(),
                        node: declarator.derive(ValueKind::Aggregate {
                            members: Vec::new(),
                            zero_fill: true,
                        }),
                    };
                    (ty, Some(value))
                }
                Some(initializer) => {
                    let anchor = declarator.derive(());
                    let region = self.context.region;
                    let x87 = self.context.x87;
                    let in_constant_initializer = self.in_constant_initializer;
                    if storage != StorageDuration::Automatic {
                        self.context.region.floating = FloatingSemantics::default();
                        self.context.region.complex_range = ComplexMethod::Full;
                        self.context.x87 = x87.map(X87Excess::in_constant_initializer);
                        self.in_constant_initializer = true;
                    }
                    let value = self.initializer_value(
                        declarator.id,
                        InitializerSource::Initializer(initializer),
                        &anchor,
                    );
                    self.context.region = region;
                    self.context.x87 = x87;
                    self.in_constant_initializer = in_constant_initializer;
                    let mut value = value?;
                    if self.types.flavor().is_msvc()
                        && (global || storage_class == StorageClass::Static)
                    {
                        super::fold::fold_msvc_static_divisions(&mut value);
                    }
                    let ty = match ty {
                        Type::Array { length: None, .. } => value.ty.clone(),
                        ty => ty,
                    };
                    let completed = self.with_length(resolved, &ty);
                    self.types.entities.declare(
                        id,
                        completed,
                        storage_class == StorageClass::Register,
                    );
                    (ty, Some(value))
                }
            };
            if item.specifiers.is_constexpr
                && let Some(value) = &initializer
                && is_folded(value)
            {
                self.types.constants.insert(
                    id,
                    super::operand::Operand {
                        value: value.clone(),
                        c: resolved,
                    },
                );
            }
            let automatic_alignment = if storage == StorageDuration::Automatic {
                self.types
                    .object_alignment_override(&ty, Some(resolved), request.alignment)?
            } else {
                None
            };
            let variable = Variable {
                id,
                name: name.into(),
                ty,
                storage,
                restrict: qualifiers.is_restrict,
                is_const: qualifiers.is_const,
                access: Access {
                    volatile: qualifiers.is_volatile,
                    atomic: qualifiers.is_atomic,
                    align: None,
                },
                constexpr: item.specifiers.is_constexpr,
                alignment: automatic_alignment,
                cleanup: attributes()
                    .find_map(|attribute| match &attribute.value {
                        ast::Attribute::Cleanup(function) => Some(self.reference(function)),
                        _ => None,
                    })
                    .transpose()?,
                register: declarator
                    .asm_label
                    .as_ref()
                    .and_then(|label| match &label.value {
                        ast::AsmLabel::Register(register) => Some(super::asm::register(register)),
                        _ => None,
                    }),
                auto_init: (storage == StorageDuration::Automatic
                    && initializer.is_none()
                    && !attributes()
                        .any(|attribute| matches!(attribute.value, ast::Attribute::Uninitialized)))
                .then(|| self.types.auto_init(resolved))
                .flatten(),
                initializer,
                byref: item.specifiers.is_block && storage == StorageDuration::Automatic,
            };
            if storage != StorageDuration::Automatic
                && matches!(variable.ty, Type::VariableArray { .. })
            {
                return Err(ResolveError::Internal(
                    "variable length array with static storage duration",
                ));
            }
            if let Some(register) = &variable.register {
                self.register_variables.insert(id, register.clone());
            }
            if variable.is_const && !variable.access.volatile {
                match &variable.initializer {
                    Some(value) => self.types.entities.record_constant(id, value.clone()),
                    None if storage != StorageDuration::Automatic
                        && storage_class != StorageClass::Extern
                        && self.types.flavor().is_gcc() =>
                    {
                        let zero = ValueKind::Aggregate {
                            members: Vec::new(),
                            zero_fill: true,
                        };
                        self.types.entities.record_tentative_constant(
                            id,
                            Value {
                                ty: variable.ty.clone(),
                                node: declarator.derive(zero),
                            },
                        );
                    }
                    None => {}
                }
            }
            if linked {
                let declared_linkage = if storage_class == StorageClass::Register {
                    Linkage::External
                } else if item.specifiers.is_constexpr {
                    Linkage::Internal
                } else {
                    linkage(storage_class).map_err(ResolveError::checked)?
                };
                if symbol.weakref.is_some() && !matches!(declared_linkage, Linkage::Internal) {
                    return Err(ResolveError::Internal("weakref without internal linkage"));
                }
                if symbol.selectany && !matches!(declared_linkage, Linkage::External) {
                    return Err(ResolveError::Internal("selectany without external linkage"));
                }
                let definition = (storage_class != StorageClass::Extern
                    && symbol.dll_storage != Some(DllStorage::Import)
                    || variable.initializer.is_some()
                    || symbol.alias.is_some())
                    && symbol.weakref.is_none();
                let global = declarator.derive(Global {
                    variable,
                    linkage: declared_linkage,
                    symbol,
                    definition,
                    common: false,
                });
                self.module.annotate(&global, c_entries);
                self.types.record_c_type(&global, resolved);
                self.redeclared(declarator.id, id)?;
                self.declare_global(global)?;
            } else if storage == StorageDuration::Automatic {
                let binding = declarator.derive(Statement::Let(variable));
                self.module.annotate(&binding, c_entries);
                self.types.record_c_type(&binding, resolved);
                statements.push(binding);
            } else {
                let global = declarator.derive(Global {
                    variable,
                    linkage: Linkage::Internal,
                    symbol,
                    definition: true,
                    common: false,
                });
                self.types.entities.merge_declaration(
                    global.value.variable.id,
                    global.value.linkage,
                    Some(global.value.variable.storage),
                    global.value.definition,
                    global.value.symbol.clone(),
                );
                self.module.annotate(&global, c_entries);
                self.types.record_c_type(&global, resolved);
                self.module.globals.push(global);
            }
        }
        Ok(statements)
    }

    fn capture_extents(
        &mut self,
        specifier: Option<&ast::TypeSpecifier>,
        declarator: &Declarator,
        anchor: &Span<()>,
        out: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let mut extents = Vec::new();
        if let Some(specifier) = specifier {
            self.typeof_evaluations(specifier, &mut extents)?;
        }
        self.extents(declarator, &mut extents)?;
        out.extend(extents.into_iter().map(|(id, count)| {
            anchor.derive(Statement::Temporary {
                id,
                ty: count.ty.clone(),
                initializer: Some(count),
                unsequenced: false,
            })
        }));
        Ok(())
    }

    pub(super) fn extents(
        &mut self,
        declarator: &Declarator,
        out: &mut Vec<(BindingId, Value)>,
    ) -> Result<(), ResolveError> {
        match declarator {
            Declarator::Abstract | Declarator::Name(_) => Ok(()),
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. }
            | Declarator::Function { inner, .. } => self.extents(inner, out),
            Declarator::Array { inner, size, .. } => {
                self.extents(inner, out)?;
                let ast::ArraySize::Expression(expr) = size else {
                    return Ok(());
                };
                if self.types.constant_integer(expr).is_ok() {
                    return Ok(());
                }
                let count = self.root(expr)?;
                let count = self.converted(expr, Slot::Extent, count)?;
                let extent_type = count.c;
                let id = match self.types.bound_extents.get(&expr.id) {
                    Some(&id) => id,
                    None => self.fresh(),
                };
                self.types.entities.declare(id, extent_type, false);
                self.types.extents.insert(expr.id, id);
                out.push((id, count.value));
                Ok(())
            }
        }
    }

    pub(super) fn compound<T>(
        &mut self,
        lower: impl FnOnce(&mut Self) -> Result<T, ResolveError>,
    ) -> Result<T, ResolveError> {
        let region = self.context.region;
        self.compound_start = true;
        let result = lower(self);
        self.context.region = region;
        result
    }

    fn case_value(
        &mut self,
        label: &Stmt,
        slot: Slot,
        expr: &ast::Expr,
    ) -> Result<Value, ResolveError> {
        let value = self
            .types
            .folding_const_objects(|types| types.constant_value(expr))?;
        let value = self.converted_at(label, slot, value)?;
        let Some(number) = super::fold::integer_constant(&value, self.types.fold_target()) else {
            return Err(ResolveError::Internal("nonconstant case expression"));
        };
        let spelling = signed_literal(&value)
            .filter(|(_, magnitude)| *magnitude == number.magnitude())
            .and_then(|(id, _)| self.types.literal_spellings.get(&id).cloned());
        let folded = self.value(
            expr,
            value.ty.clone(),
            ValueKind::Constant(super::fold::integer_number(&value.ty, number)),
        );
        if let Some(spelling) = spelling {
            self.types
                .literal_spellings
                .insert(folded.node.id, spelling);
        }
        Ok(folded)
    }

    fn jump_target(&mut self, statement: StmtId) -> BindingId {
        let id = self.fresh();
        self.jump_targets.insert(statement, id);
        id
    }

    fn ast_jump_target(&mut self, statement: &Stmt) -> Result<BindingId, ResolveError> {
        let id = *self
            .types
            .stmt_ids
            .get(&statement.id)
            .ok_or(ResolveError::Internal(
                "jump target without a HIR statement",
            ))?;
        Ok(self.jump_target(id))
    }

    fn named_jump_target(&self, jump: &Stmt) -> Result<BindingId, ResolveError> {
        self.types
            .named_jumps
            .get(&jump.id)
            .and_then(|target| self.types.stmt_ids.get(target))
            .and_then(|target| self.jump_targets.get(target))
            .copied()
            .ok_or(ResolveError::Internal("unresolved named jump"))
    }

    fn omp_parallel(
        &mut self,
        statement: &Stmt,
        directive: &ast::OmpDirective,
        body: &Stmt,
        return_type: Option<QualType>,
    ) -> Result<Statement, ResolveError> {
        let mut num_threads = None;
        let mut condition = None;
        let mut private = Vec::new();
        for clause in &directive.clauses {
            match &clause.value {
                ast::OmpClause::NumThreads(expr) => {
                    let value = self.root(expr)?;
                    let unsigned = self.types.ctypes.unsigned_int();
                    let value =
                        self.convert_recorded(expr, value, unsigned, ConversionReason::Explicit)?;
                    num_threads = Some(value.value);
                }
                ast::OmpClause::If(expr) => {
                    let value = self.root(expr)?;
                    condition = Some(self.condition(value.value, None)?);
                }
                ast::OmpClause::DataSharing { sharing, variables }
                    if *sharing != ast::OmpDataSharing::Shared =>
                {
                    for variable in variables {
                        private.push(self.omp_private(variable, *sharing)?);
                    }
                }
                ast::OmpClause::DataSharing { .. }
                | ast::OmpClause::Default(_)
                | ast::OmpClause::Schedule(_)
                | ast::OmpClause::Collapse(_)
                | ast::OmpClause::Nowait => {}
            }
        }
        let body = if directive.kind.is_loop() {
            let variables = self.omp_loop_variables(directive, body);
            private.retain(|private| !variables.contains(&private.copy.id));
            vec![statement.derive(self.omp_for(directive, body, return_type)?)]
        } else {
            self.statements(std::slice::from_ref(body), return_type)?
        };
        let shared = self
            .names
            .openmp_outer_references
            .get(&statement.id)
            .into_iter()
            .flatten()
            .map(|reference| reference.value)
            .filter(|id| {
                self.types.entities.linkage(*id).is_none()
                    && !matches!(
                        self.types.entities.storage(*id),
                        Some(StorageDuration::Static | StorageDuration::Thread)
                    )
            })
            .map(|binding| {
                let ty = self
                    .types
                    .entities
                    .ty(&binding)
                    .ok_or(ResolveError::Internal("OpenMP shared variable has no type"))?;
                Ok(OmpShared {
                    binding,
                    ty: self.types.ir_type(ty),
                })
            })
            .collect::<Result<_, ResolveError>>()?;
        Ok(Statement::OmpParallel(Box::new(OmpParallel {
            num_threads,
            condition,
            shared,
            private,
            body,
        })))
    }

    fn omp_private(
        &mut self,
        variable: &ast::Expr,
        sharing: ast::OmpDataSharing,
    ) -> Result<OmpPrivate, ResolveError> {
        let ast::ExprKind::Identifier(name) = &variable.value else {
            return Err(ResolveError::Internal(
                "OpenMP clause variable is not a name",
            ));
        };
        let original = self.reference(variable)?;
        let copy = *self
            .names
            .declarations
            .get(&variable.id)
            .ok_or(ResolveError::Internal("OpenMP private copy not declared"))?;
        let c = self
            .types
            .entities
            .ty(&original)
            .ok_or(ResolveError::Internal(
                "OpenMP privatized variable has no type",
            ))?;
        self.types.entities.declare(copy, c, false);
        Ok(OmpPrivate {
            original,
            copy: self.omp_local(copy, name, c),
            firstprivate: sharing == ast::OmpDataSharing::Firstprivate,
        })
    }

    fn omp_local(&mut self, id: BindingId, name: &str, c: QualType) -> Variable {
        let qualifiers = self.types.ctypes.quals(c);
        Variable {
            id,
            name: name.into(),
            ty: self.types.ir_type(c),
            storage: StorageDuration::Automatic,
            restrict: qualifiers.is_restrict,
            is_const: qualifiers.is_const,
            access: self.types.access_of(c),
            constexpr: false,
            alignment: None,
            cleanup: None,
            register: None,
            initializer: None,
            auto_init: None,
            byref: false,
        }
    }

    fn omp_loop_variables(&self, directive: &ast::OmpDirective, body: &Stmt) -> Vec<BindingId> {
        ast::omp_loop_nest(body, directive.associated_loops)
            .into_iter()
            .filter_map(|nested| {
                super::openmp::canonical_loop(
                    nested,
                    |expr| self.types.references.get(&expr.id).copied(),
                    |declarator| self.types.declarations.get(&declarator.id).copied(),
                )
                .ok()
            })
            .map(|canonical| canonical.variable)
            .collect()
    }

    fn omp_for(
        &mut self,
        directive: &ast::OmpDirective,
        body: &Stmt,
        return_type: Option<QualType>,
    ) -> Result<Statement, ResolveError> {
        let mut schedule = None;
        let mut nowait = false;
        let mut private = Vec::new();
        for clause in &directive.clauses {
            match &clause.value {
                ast::OmpClause::Schedule(clause) => {
                    let chunk = match &clause.chunk {
                        Some(expr) => {
                            let value = self.root(expr)?;
                            let long = self.types.ctypes.long();
                            Some(
                                self.convert_recorded(
                                    expr,
                                    value,
                                    long,
                                    ConversionReason::Explicit,
                                )?
                                .value,
                            )
                        }
                        None => None,
                    };
                    schedule = Some(OmpSchedule {
                        kind: clause.kind,
                        modifier: clause.modifier,
                        chunk,
                    });
                }
                ast::OmpClause::Nowait => nowait = true,
                ast::OmpClause::DataSharing { sharing, variables }
                    if directive.kind == ast::OmpDirectiveKind::For
                        && *sharing != ast::OmpDataSharing::Shared =>
                {
                    for variable in variables {
                        private.push(self.omp_private(variable, *sharing)?);
                    }
                }
                _ => {}
            }
        }
        let nest = ast::omp_loop_nest(body, directive.associated_loops);
        if nest.len() < directive.associated_loops {
            return Err(ResolveError::Unimplemented(
                "imperfectly nested OpenMP collapse loops",
            ));
        }
        let mut loops = Vec::new();
        let mut variables = Vec::new();
        for nested in &nest {
            let canonical = super::openmp::canonical_loop(
                nested,
                |expr| self.types.references.get(&expr.id).copied(),
                |declarator| self.types.declarations.get(&declarator.id).copied(),
            )
            .map_err(|failure| ResolveError::Internal(failure.message))?;
            let bounds = [Some(canonical.lower), Some(canonical.upper), canonical.step];
            if bounds
                .into_iter()
                .flatten()
                .any(|expr| super::openmp::mentions(expr, &self.types.references, &variables))
            {
                return Err(ResolveError::Unimplemented(
                    "non-rectangular OpenMP loop nest",
                ));
            }
            let StmtKind::For { init, .. } = &nested.value else {
                return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
            };
            let declared = match init.as_deref().map(|init| &init.value) {
                Some(StmtKind::Decl(item)) => {
                    let mut lowered = self.declaration(item, false)?;
                    match lowered.pop().map(|statement| statement.value) {
                        Some(Statement::Let(variable)) if lowered.is_empty() => Some(variable),
                        _ => {
                            return Err(ResolveError::Unimplemented(
                                "OpenMP iteration variable declaration with setup statements",
                            ));
                        }
                    }
                }
                _ => {
                    if let Some(original) =
                        self.names.openmp_iteration_copies.get(&canonical.variable)
                    {
                        let c = self
                            .types
                            .entities
                            .ty(original)
                            .ok_or(ResolveError::Internal(
                                "OpenMP iteration variable has no type",
                            ))?;
                        self.types.entities.declare(canonical.variable, c, false);
                    }
                    None
                }
            };
            let c = self
                .types
                .entities
                .ty(&canonical.variable)
                .ok_or(ResolveError::Internal(
                    "OpenMP iteration variable has no type",
                ))?;
            let c = self.types.ctypes.unqualified(c);
            let (variable, lower) = match declared {
                Some(mut variable) => {
                    let lower = variable.initializer.take().ok_or(ResolveError::Internal(
                        "OpenMP iteration variable declaration has no initializer",
                    ))?;
                    (variable, lower)
                }
                None => {
                    let lower = self.root(canonical.lower)?;
                    let name = self.names.bindings[canonical.variable.0 as usize]
                        .name
                        .clone();
                    (
                        self.omp_local(canonical.variable, &name, c),
                        self.convert_recorded(
                            canonical.lower,
                            lower,
                            c,
                            ConversionReason::Explicit,
                        )?
                        .value,
                    )
                }
            };
            let upper = self.root(canonical.upper)?;
            let upper =
                self.convert_recorded(canonical.upper, upper, c, ConversionReason::Explicit)?;
            let step_type =
                *self
                    .types
                    .openmp_step_types
                    .get(&nested.id)
                    .ok_or(ResolveError::Internal(
                        "OpenMP loop step type was not checked",
                    ))?;
            let step = match canonical.step {
                Some(expr) => {
                    let value = self.root(expr)?;
                    if !self.types.ctypes.is_integer(value.c) {
                        return Err(ResolveError::Unimplemented(
                            "OpenMP loop step that is not an integer",
                        ));
                    }
                    self.convert_recorded(expr, value, step_type, ConversionReason::Explicit)?
                }
                None => {
                    let ty = self.types.ir_type(step_type);
                    let one = super::fold::integer_number(&ty, 1.into());
                    self.operand(*nested, step_type, ValueKind::Constant(one))
                }
            };
            loops.push(OmpLoop {
                variable,
                lower,
                compare: canonical.compare,
                upper: upper.value,
                step: step.value,
                decrement: canonical.decrement,
            });
            variables.push(canonical.variable);
        }
        let innermost = nest.last().ok_or(ResolveError::Internal(
            "OpenMP loop directive without a loop",
        ))?;
        let StmtKind::For { body: inner, .. } = &innermost.value else {
            return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
        };
        let id = self.ast_jump_target(innermost)?;
        let body = self.loop_body(id, inner, return_type)?;
        private.retain(|private| !variables.contains(&private.copy.id));
        Ok(Statement::OmpFor(Box::new(OmpFor {
            id,
            schedule,
            nowait,
            private,
            loops,
            body,
        })))
    }

    fn loop_body(
        &mut self,
        id: BindingId,
        body: &Stmt,
        return_type: Option<QualType>,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        self.break_targets.push(id);
        self.continue_targets.push(id);
        let result = self.statements(std::slice::from_ref(body), return_type);
        self.continue_targets.pop();
        self.break_targets.pop();
        result
    }

    pub(super) fn statements(
        &mut self,
        body: &[Stmt],
        return_type: Option<QualType>,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        let mut result = Vec::new();
        let mut position = 0;
        while position < body.len() {
            position += self.macro_region(&body[position..], 0, return_type, &mut result)?;
        }
        Ok(result)
    }

    fn macro_region(
        &mut self,
        body: &[Stmt],
        level: usize,
        return_type: Option<QualType>,
        result: &mut Vec<Span<Statement>>,
    ) -> Result<usize, ResolveError> {
        let first = &body[0];
        let Some(region) = self.types.macro_structure.region(first.id, level) else {
            self.statement(first, return_type, result)
                .map_err(|error| error.at(first.expansion))?;
            return Ok(1);
        };
        self.open_macros.push(region.expansion);
        self.copy_macro_type_arguments(region.expansion);
        let mut inner = Vec::new();
        let mut position = 0;
        while position < body.len() {
            let start = position;
            let next_level = if start == 0 { level + 1 } else { 0 };
            position += self.macro_region(&body[start..], next_level, return_type, &mut inner)?;
            if body[start..position].iter().any(|s| s.id == region.last) {
                break;
            }
        }
        self.open_macros.pop();
        result.push(first.derive(Statement::MacroExpansion {
            expansion: region.expansion,
            body: inner,
        }));
        Ok(position)
    }

    fn statement(
        &mut self,
        statement: &Stmt,
        return_type: Option<QualType>,
        result: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let Some(&id) = self.types.stmt_ids.get(&statement.id) else {
            if let Some(error) = self.types.stmt_errors.get(&statement.id) {
                return Err(error.clone());
            }
            return self.ast_statement(statement, return_type, result);
        };
        if matches!(self.types.hir[id].kind, HirStmtKind::Ast(_)) {
            return self.ast_statement(statement, return_type, result);
        }
        let index = self.types.statement_index(statement);
        self.hir_statement(&index, id, return_type, result)
    }

    fn hir_statements(
        &mut self,
        ast: &StatementIndex,
        statements: &[StmtId],
        return_type: Option<QualType>,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        let mut result = Vec::new();
        for &id in statements {
            let expansion = self.types.hir[id].site.expansion;
            self.hir_statement(ast, id, return_type, &mut result)
                .map_err(|error| error.at(expansion))?;
        }
        Ok(result)
    }

    fn hir_loop_body(
        &mut self,
        ast: &StatementIndex,
        id: BindingId,
        body: &[StmtId],
        return_type: Option<QualType>,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        self.break_targets.push(id);
        self.continue_targets.push(id);
        let result = self.hir_statements(ast, body, return_type);
        self.continue_targets.pop();
        self.break_targets.pop();
        result
    }

    fn hir_statement(
        &mut self,
        ast: &StatementIndex,
        id: StmtId,
        return_type: Option<QualType>,
        result: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        let site = self.types.hir[id].site.clone();
        let kind = self.types.hir[id].kind.clone();
        if !matches!(kind, HirStmtKind::Ast(_)) {
            self.compound_start = false;
        }
        let kind = match kind {
            HirStmtKind::Ast(node) => {
                return self.ast_statement(ast.stmt(node)?, return_type, result);
            }
            HirStmtKind::Null => Statement::Null,
            HirStmtKind::Expr(value) => Statement::Expression(self.expr(&ast.exprs, value)?.value),
            HirStmtKind::Return(Some(value)) => {
                let value = self.expr(&ast.exprs, value)?;
                match return_type {
                    Some(_) => Statement::Return(Some(value.value)),
                    None if self.types.ctypes.is_void(value.c)
                        || self.types.features().value_return_in_void =>
                    {
                        result.push(site.derive(Statement::Expression(value.value)));
                        Statement::Return(None)
                    }
                    None => {
                        return Err(ResolveError::Internal("value return from void function"));
                    }
                }
            }
            HirStmtKind::Return(None) => match self.types.flavor() {
                _ if return_type.is_none() => Statement::Return(None),
                CompilerFlavor::Msvc => Statement::Return(None),
                CompilerFlavor::Gcc if self.types.features().valueless_return_in_nonvoid => {
                    Statement::Return(None)
                }
                _ => {
                    return Err(ResolveError::Internal(
                        "non-void function should return a value",
                    ));
                }
            },
            HirStmtKind::Compound(statements) => Statement::Block(
                self.compound(|lower| lower.hir_statements(ast, &statements, return_type))?,
            ),
            HirStmtKind::MacroRegion {
                expansion,
                statements,
            } => {
                self.open_macros.push(expansion);
                self.copy_macro_type_arguments(expansion);
                let body = self.hir_statements(ast, &statements, return_type);
                self.open_macros.pop();
                Statement::MacroExpansion {
                    expansion,
                    body: body?,
                }
            }
            HirStmtKind::If {
                condition,
                then_branch,
                else_branch,
            } => {
                let value = self.expr(&ast.exprs, condition)?;
                Statement::If {
                    init: Vec::new(),
                    condition: self.condition(value.value, None)?,
                    then_body: self.hir_statements(ast, &then_branch, return_type)?,
                    else_body: else_branch
                        .map(|body| self.hir_statements(ast, &body, return_type))
                        .transpose()?,
                    folded: None,
                }
            }
            HirStmtKind::While { condition, body } => {
                let target = self.jump_target(id);
                let value = self.expr(&ast.exprs, condition)?;
                let condition = self.condition(value.value, None)?;
                let body = self.hir_loop_body(ast, target, &body, return_type)?;
                Statement::While {
                    id: target,
                    condition: condition.into(),
                    body,
                }
            }
            HirStmtKind::DoWhile { body, condition } => {
                let target = self.jump_target(id);
                let body = self.hir_loop_body(ast, target, &body, return_type)?;
                let value = self.expr(&ast.exprs, condition)?;
                Statement::DoWhile {
                    id: target,
                    body,
                    condition: self.condition(value.value, None)?.into(),
                }
            }
            HirStmtKind::For {
                init,
                condition,
                increment,
                body,
            } => {
                let target = self.jump_target(id);
                let init = self.hir_statements(ast, &init, return_type)?;
                let condition = condition
                    .map(|condition| {
                        let value = self.expr(&ast.exprs, condition)?;
                        self.condition(value.value, None)
                    })
                    .transpose()?;
                let increment = increment
                    .map(|increment| self.expr(&ast.exprs, increment))
                    .transpose()?;
                let body = self.hir_loop_body(ast, target, &body, return_type)?;
                Statement::For {
                    id: target,
                    init,
                    condition: condition.map(Into::into),
                    increment: increment.map(|value| value.value.into()),
                    body,
                }
            }
            HirStmtKind::Label { label, name, body } => Statement::Label {
                id: label,
                name,
                body: self.hir_statements(ast, &body, return_type)?,
            },
            HirStmtKind::Goto(label) => Statement::Goto(label),
            HirStmtKind::ComputedGoto(target) => {
                Statement::ComputedGoto(self.expr(&ast.exprs, target)?.value)
            }
        };
        result.push(site.derive(kind));
        Ok(())
    }

    fn ast_statement(
        &mut self,
        statement: &Stmt,
        return_type: Option<QualType>,
        result: &mut Vec<Span<Statement>>,
    ) -> Result<(), ResolveError> {
        match &statement.value {
            StmtKind::Pragma(pragma) => {
                let placement = if self.compound_start {
                    PragmaPlacement::CompoundStart
                } else {
                    PragmaPlacement::Misplaced
                };
                self.floating_pragmas
                    .apply(&mut self.context.region, &pragma.kind, placement)?;
                return Ok(());
            }
            StmtKind::Comment(comment) => {
                result.push(statement.derive(Statement::Comment(comment.into())));
                return Ok(());
            }
            _ => self.compound_start = false,
        }
        let mut annotations = Vec::new();
        let kind = match &statement.value {
            StmtKind::Comment(_) | StmtKind::StaticAssert(_) | StmtKind::Pragma(_) => return Ok(()),
            StmtKind::Decl(item) => {
                result.extend(self.declaration(item, false)?);
                return Ok(());
            }
            StmtKind::Break => Statement::Break(
                *self
                    .break_targets
                    .last()
                    .ok_or(ResolveError::Internal("break outside loop or switch"))?,
            ),
            StmtKind::Continue => Statement::Continue(
                *self
                    .continue_targets
                    .last()
                    .ok_or(ResolveError::Internal("continue outside loop"))?,
            ),
            StmtKind::SehTry { body, handler } => {
                let id = self.ast_jump_target(statement)?;
                self.seh_leave_targets.push(id);
                let body = self.statements(std::slice::from_ref(body), return_type);
                self.seh_leave_targets.pop();
                let handler = match handler {
                    ast::SehHandler::Except { filter, body } => {
                        let mut filter = self.root(filter)?.value;
                        if self.enum_underlying(&filter.ty).is_some() {
                            filter = self.enum_integer(filter);
                        }
                        if filter.ty.integer_bits().is_none() {
                            return Err(ResolveError::Internal(
                                "filter expression has non-integral type",
                            ));
                        }
                        SehHandler::Except {
                            filter: filter.into(),
                            body: self.statements(std::slice::from_ref(body), return_type)?,
                        }
                    }
                    ast::SehHandler::Finally(body) => SehHandler::Finally(
                        self.statements(std::slice::from_ref(body), return_type)?,
                    ),
                };
                Statement::SehTry {
                    id,
                    body: body?,
                    handler,
                }
            }
            StmtKind::Omp { directive, body } if directive.value.kind.is_parallel() => {
                self.omp_parallel(statement, &directive.value, body, return_type)?
            }
            StmtKind::Omp { directive, body } => {
                self.omp_for(&directive.value, body, return_type)?
            }
            StmtKind::SehLeave => Statement::SehLeave(*self.seh_leave_targets.last().ok_or(
                ResolveError::Internal("'__leave' statement not in __try block"),
            )?),
            StmtKind::Defer(body) => Statement::Defer(self.compound(|lower| {
                let stmts = match &body.value {
                    StmtKind::Block(stmts) => stmts.as_slice(),
                    _ => std::slice::from_ref(body.as_ref()),
                };
                lower.statements(stmts, return_type)
            })?),
            StmtKind::Switch { discriminant, body } => {
                let value = self.root(discriminant)?;
                let discriminant = self.converted_at(statement, Slot::Discriminant, value)?;
                if !matches!(discriminant.ty, Type::Numeric(NumericType::Integer { .. })) {
                    return Err(ResolveError::Internal("noninteger switch discriminant"));
                }
                let id = self.ast_jump_target(statement)?;
                self.break_targets.push(id);
                self.switches.push(id);
                let body = self.statements(std::slice::from_ref(body), return_type);
                self.switches.pop();
                self.break_targets.pop();
                Statement::Switch {
                    id,
                    init: Vec::new(),
                    discriminant: discriminant.value,
                    body: body?,
                    folded: None,
                }
            }
            StmtKind::SwitchLabel { label, body } => {
                let switch = *self
                    .switches
                    .last()
                    .ok_or(ResolveError::Internal("case or default outside switch"))?;
                match label {
                    ast::SwitchLabel::Default => Statement::Default {
                        switch,
                        body: self.statements(std::slice::from_ref(body), return_type)?,
                    },
                    ast::SwitchLabel::Case(start) => Statement::Case {
                        switch,
                        start: self.case_value(statement, Slot::CaseStart, start)?,
                        end: None,
                        body: self.statements(std::slice::from_ref(body), return_type)?,
                    },
                    ast::SwitchLabel::CaseRange { start, end } => Statement::Case {
                        switch,
                        start: self.case_value(statement, Slot::CaseStart, start)?,
                        end: Some(self.case_value(statement, Slot::CaseEnd, end)?),
                        body: self.statements(std::slice::from_ref(body), return_type)?,
                    },
                }
            }
            StmtKind::Attribute(attributes)
                if attributes
                    .iter()
                    .any(|a| matches!(&a.value, ast::Attribute::Fallthrough)) =>
            {
                if !self.switches.is_empty() {
                    annotations.push(("c_attribute".into(), "fallthrough".into()));
                } else if !self.types.flavor().is_gcc() {
                    return Err(ResolveError::Internal("fallthrough outside switch"));
                }
                Statement::Null
            }
            StmtKind::Attribute(_) => Statement::Null,
            StmtKind::LocalLabelDecl(_) => return Ok(()),
            StmtKind::IfDeclaration {
                declaration,
                condition: Some(condition),
                then_branch,
                else_branch,
            } => Statement::Block(self.compound(|lower| {
                let mut body = lower.declaration(declaration, false)?;
                let value = lower.root(condition)?;
                let condition = lower.condition(value.value, None)?;
                let then_body = lower.statements(std::slice::from_ref(then_branch), return_type)?;
                let else_body = else_branch
                    .as_ref()
                    .map(|branch| lower.statements(std::slice::from_ref(branch), return_type))
                    .transpose()?;
                body.push(statement.derive(Statement::If {
                    init: Vec::new(),
                    condition,
                    then_body,
                    else_body,
                    folded: None,
                }));
                Ok(body)
            })?),
            StmtKind::SwitchDeclaration {
                declaration,
                discriminant: Some(discriminant),
                body,
            } => Statement::Block(self.compound(|lower| {
                let mut statements = lower.declaration(declaration, false)?;
                let value = lower.root(discriminant)?;
                let discriminant = lower.converted_at(statement, Slot::Discriminant, value)?;
                if !matches!(discriminant.ty, Type::Numeric(NumericType::Integer { .. })) {
                    return Err(ResolveError::Internal("noninteger switch discriminant"));
                }
                let id = lower.ast_jump_target(statement)?;
                lower.break_targets.push(id);
                lower.switches.push(id);
                let body = lower.statements(std::slice::from_ref(body), return_type);
                lower.switches.pop();
                lower.break_targets.pop();
                statements.push(statement.derive(Statement::Switch {
                    id,
                    init: Vec::new(),
                    discriminant: discriminant.value,
                    body: body?,
                    folded: None,
                }));
                Ok(statements)
            })?),
            StmtKind::IfDeclaration { .. } | StmtKind::SwitchDeclaration { .. } => {
                return Err(ResolveError::Unimplemented(
                    "selection statement declarations without a condition",
                ));
            }
            StmtKind::NamedBreak(_) => Statement::Break(self.named_jump_target(statement)?),
            StmtKind::NamedContinue(_) => Statement::Continue(self.named_jump_target(statement)?),
            StmtKind::Asm(asm) => Statement::Asm(Box::new(self.asm_statement(asm)?)),
            StmtKind::MsAsm(asm) => Statement::Asm(Box::new(self.ms_asm(asm)?)),
            StmtKind::Null
            | StmtKind::Expr(_)
            | StmtKind::Return(_)
            | StmtKind::ReturnVoid
            | StmtKind::Block(_)
            | StmtKind::If { .. }
            | StmtKind::While { .. }
            | StmtKind::DoWhile { .. }
            | StmtKind::For { .. }
            | StmtKind::Labeled { .. }
            | StmtKind::Goto(_)
            | StmtKind::ComputedGoto(_) => {
                return Err(ResolveError::Internal(
                    "statement lowered from the AST without a HIR node",
                ));
            }
            StmtKind::Attributed { attributes, body } => {
                if !self.types.flavor().is_gcc()
                    && attributes
                        .iter()
                        .any(|a| matches!(&a.value, ast::Attribute::Fallthrough))
                {
                    return Err(ResolveError::Internal(
                        "fallthrough attribute on a non-empty statement",
                    ));
                }
                result.extend(self.statements(std::slice::from_ref(body), return_type)?);
                return Ok(());
            }
            StmtKind::NestedFunction(function) => {
                if !self.types.flavor().is_gcc() {
                    return Err(ResolveError::Internal(
                        "function definition is not allowed here",
                    ));
                }
                Statement::NestedFunction(Box::new(self.nested_function(statement, function)?))
            }
        };
        let lowered = statement.derive(kind);
        self.module.annotate(&lowered, annotations);
        result.push(lowered);
        Ok(())
    }
}

fn signed_literal(mut value: &Value) -> Option<(NodeId, &BigUint)> {
    loop {
        match &value.node.value {
            ValueKind::Constant(Number::Integer(magnitude)) => {
                return Some((value.node.id, magnitude));
            }
            ValueKind::Constant(Number::SignedInteger(number)) => {
                return Some((value.node.id, number.magnitude()));
            }
            ValueKind::Convert { operand, .. }
            | ValueKind::Unary {
                op: UnaryArithOp::Neg,
                operand,
                ..
            } => value = operand,
            _ => return None,
        }
    }
}

pub(super) fn mangle_external_overload(types: &mut TypeResolver, function: &mut Function) {
    if !function.semantics.overloadable
        || function.semantics.inline_only
        || !matches!(function.linkage, Linkage::External)
        || function.symbol.asm_name.is_some()
        || types.dialect().target().environment == TargetEnvironment::Msvc
    {
        return;
    }
    let Some(ty) = types.entities.ty(&function.id) else {
        return;
    };
    let Some((_, params, variadic, _)) = types.ctypes.function_parts(ty) else {
        return;
    };
    let params = params.to_vec();
    function.symbol.asm_name = itanium_function_symbol(
        &mut types.ctypes,
        &types.definitions,
        &function.name,
        &params,
        variadic,
    );
}
