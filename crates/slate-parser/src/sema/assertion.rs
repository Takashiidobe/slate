use super::hir::Site;
use super::names::ItemResolution;
use crate::ast::*;
use crate::compiler_args::CompilerFlavor;
use crate::compiler_options::{ComplexMethod, InlineSemantics};
use crate::const_expr::{AssignOp, BinaryOp, UnaryOp};
use crate::diagnostics::Warning;
use crate::ir::{
    BindingId, BindingKind, ConversionReason, FloatType, Linkage, NameResolution, Number,
    NumericDomain, NumericType, StorageDuration, SymbolAttributes, Type, Value, ValueKind,
};
use crate::target_info::TargetEnvironment;
use crate::visit::{self, Visitor};
use miette::Severity;
use num_bigint::{BigInt, Sign};

use super::attributes::Subject;
use super::ctype::convert::ConversionContext;
use super::ctype::{Extent, QualType, itanium_function_symbol};
use super::entity::ObjectRequest;
use super::expression::statement_expression_parts;
use super::function::{builtin_deallocator, deallocator_argument};
use super::hir::{
    AsmStatement, CheckedStatements, DeclKind as HirDeclKind, ExprId, ExprKind as HirKind,
    Item as HirItem, ItemKind, OmpCanonicalLoop, OmpLoopNest, OmpLoopStart, OmpParallelClauses,
    OmpPrivateVariable, OmpScheduleClause, OmpShape, OmpStatement, SehHandler as HirSehHandler,
    StatementBody, Stmt as HirStmt, StmtId, StmtKind as HirStmtKind,
};
use super::initializer::{ElementError, InitializerSource};
use super::module::{applies, function_symbol, linkage as declared_linkage, symbol_attributes};
use super::numeric::{Context, ResolveError, promoted_complex_format};
use super::pragmas::{FloatingPragmas, FloatingRegion, PragmaPlacement};
use super::seh_scopes::SehScope;
use super::typer::{Slot, Step, StepKind};
use super::types::{Elaborator, TypeResolver};
use super::validate::{SemaError, asm_operand_error, error};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};

pub(super) fn validate(
    unit: &TranslationUnit,
    types: &mut TypeResolver,
    names: &NameResolution,
    items: &mut [ItemResolution],
) -> Vec<SemaError> {
    let region = Context::for_dialect(&unit.dialect).region;
    types.defined_symbols = defined_symbols(unit, names);
    let mut elaborator = Elaborator::new(types, unit, names);
    let mut checker = Checker {
        unit,
        names,
        types: &mut elaborator,
        errors: Vec::new(),
        structural_errors: Vec::new(),
        context: StatementContext::default(),
        initialized: HashSet::new(),
        inlining: HashMap::new(),
        rejected: HashSet::new(),
        pragmas: FloatingPragmas::new(unit.dialect.flavor(), region),
        region,
        compound_start: false,
        in_function: false,
        item: None,
        unpromoted_division: None,
        unpromoted_divisions: 0,
        block_ranges: Vec::new(),
        for_loops: HashMap::new(),
        msvc_seen_functions: HashSet::new(),
        undiagnosed_implicit_functions: Vec::new(),
        declared_attributes: HashMap::new(),
        unprototyped_declarations: HashMap::new(),
        declared_types: HashMap::new(),
        unsupported_declarations: HashMap::new(),
    };
    for (declaration, item) in unit.decls.iter().zip(items.iter_mut()) {
        checker.item = Some(declaration.id);
        if item.errors.is_empty() {
            checker.undiagnosed_implicit_functions = item
                .declared
                .clone()
                .map(BindingId)
                .filter(|id| names.implicit_functions.contains(id))
                .collect();
        }
        super::validate::check_item(unit, declaration, item, &mut checker.structural_errors);
        for id in item.declared.clone().map(BindingId) {
            if names.implicit_functions.contains(&id) {
                let convention = checker.types.default_convention(None);
                let ty = checker.types.ctypes.implicit_function(convention);
                checker.types.entities.declare(id, ty, false);
                checker.types.entities.merge_declaration(
                    id,
                    Linkage::External,
                    None,
                    false,
                    SymbolAttributes::default(),
                );
            }
        }
        let kind = match &declaration.value {
            DeclKind::StaticAssert(assertion) => {
                checker.assertion(assertion);
                ItemKind::Empty
            }
            DeclKind::Comment(_) => ItemKind::Empty,
            DeclKind::Attribute(attributes) => {
                if checker.types.flavor().is_gcc() {
                    for attribute in attributes {
                        checker.types.warn(
                            Warning::IgnoredAttributes,
                            "attribute ignored",
                            attribute,
                        );
                    }
                }
                ItemKind::Empty
            }
            DeclKind::Pragma(pragma) => {
                checker.pragma(declaration, &pragma.kind, PragmaPlacement::File);
                ItemKind::Pragma(Box::new(pragma.kind.clone()))
            }
            DeclKind::Asm(asm) => ItemKind::Asm(checker.types.asm_node(asm, Vec::new())),
            DeclKind::Declaration(inner) => {
                ItemKind::Declaration(checker.declaration(declaration, inner, true))
            }
            DeclKind::Function(function) => {
                let (statements, header) =
                    checker.function(declaration.id, declaration.derive(()), true, function);
                ItemKind::Function(header.and_then(|header| {
                    super::nested::nested_scopes(names, item).map(|nested| {
                        super::hir::FunctionBody {
                            header,
                            statements,
                            nested,
                        }
                    })
                }))
            }
        };
        for id in std::mem::take(&mut checker.undiagnosed_implicit_functions) {
            checker.implicit_function(id);
        }
        let mut diagnostics = std::mem::take(&mut checker.types.diagnostics);
        if diagnostics.iter().any(|d| d.severity == Severity::Error) {
            checker.errors.append(&mut diagnostics);
        }
        item.checked = Some(HirItem {
            node: declaration.id,
            site: Site::new(declaration),
            kind,
            comment: match &declaration.value {
                DeclKind::Comment(group) => Some(group.into()),
                _ => None,
            },
            defines: defined_name(&declaration.value),
            forward_tag: forward_tag(&declaration.value),
            diagnostics,
        });
    }
    if let Some((item, at)) = checker.unpromoted_division.take() {
        let mut message = "excess precision is requested but the target does not support excess precision which may result in observable differences in complex division behavior".to_owned();
        if checker.unpromoted_divisions > 1 {
            message.push_str(", additional uses where the requested higher precision cannot be honored were found but not diagnosed");
        }
        checker
            .types
            .warn(Warning::HigherPrecisionForComplexDivision, &message, &at);
        let diagnostics = std::mem::take(&mut checker.types.diagnostics);
        if let Some(checked) = items
            .iter_mut()
            .filter_map(|resolution| resolution.checked.as_mut())
            .find(|checked| checked.node == item)
        {
            checked.diagnostics.extend(diagnostics);
        }
    }
    checker.errors.extend(checker.structural_errors);
    checker.errors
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

fn defined_name(declaration: &DeclKind) -> Option<String> {
    let defines = match declaration {
        DeclKind::Function(_) => true,
        DeclKind::Declaration(item) => item
            .declarators
            .iter()
            .any(|declarator| declarator.initializer.is_some()),
        _ => false,
    };
    defines
        .then(|| declaration.names().first().map(|name| (*name).to_owned()))
        .flatten()
}

fn forward_tag(declaration: &DeclKind) -> Option<String> {
    match declaration {
        DeclKind::Declaration(item) => match &item.specifiers.ty {
            TypeSpecifier::Tag(TagSpecifier::Reference { name, .. }) => Some(name.value.clone()),
            _ => None,
        },
        _ => None,
    }
}

struct Checker<'a, 'r> {
    unit: &'a TranslationUnit,
    names: &'a NameResolution,
    types: &'a mut Elaborator<'r>,
    errors: Vec<SemaError>,
    structural_errors: Vec<SemaError>,
    context: StatementContext,
    initialized: HashSet<BindingId>,
    inlining: HashMap<BindingId, bool>,
    rejected: HashSet<NodeId>,
    pragmas: FloatingPragmas,
    region: FloatingRegion,
    compound_start: bool,
    in_function: bool,
    item: Option<NodeId>,
    unpromoted_division: Option<(NodeId, Span<()>)>,
    unpromoted_divisions: usize,
    block_ranges: Vec<std::ops::Range<u32>>,
    for_loops: HashMap<NodeId, Result<StmtId, ResolveError>>,
    msvc_seen_functions: HashSet<String>,
    undiagnosed_implicit_functions: Vec<BindingId>,
    declared_attributes: HashMap<BindingId, Vec<Attribute>>,
    unprototyped_declarations: HashMap<BindingId, Span<()>>,
    declared_types: HashMap<NodeId, QualType>,
    unsupported_declarations: HashMap<NodeId, ResolveError>,
}

#[derive(Default)]
struct StatementContext {
    returns: Returns,
    continue_targets: Vec<BindingId>,
    break_targets: Vec<BindingId>,
    switches: Vec<SwitchTarget>,
    labels: Vec<String>,
    named_targets: Vec<NamedTarget>,
    seh_leaves: Vec<BindingId>,
    seh_except: Option<SehExceptScope>,
    seh_scopes: Vec<SehScope>,
    label_scopes: HashMap<String, Vec<SehScope>>,
    seh_gotos: Vec<SehGoto>,
    finally: Option<FinallyEntry>,
    omp_region: Option<FinallyEntry>,
    defer: Option<FinallyEntry>,
    omp_loop: Option<std::ops::RangeInclusive<usize>>,
    statement_expressions: Vec<usize>,
    next_statement_expression: usize,
    asm_label_scopes: HashMap<BindingId, Vec<usize>>,
    asm_gotos: Vec<AsmGoto>,
}

struct SehGoto {
    at: Span<()>,
    label: String,
    scopes: Vec<SehScope>,
}

struct AsmGoto {
    at: Span<()>,
    scope: Vec<usize>,
    labels: Vec<(Span<String>, Option<BindingId>)>,
}

const OMP_BRANCH: &str = "invalid branch to/from OpenMP structured block";

#[derive(Clone, Copy)]
struct FinallyEntry {
    loops: usize,
    breakables: usize,
    named_targets: usize,
    switches: usize,
    seh_try_bodies: usize,
}

#[derive(Clone, Copy, PartialEq)]
enum SehExceptScope {
    Filter,
    Block,
}

struct NamedTarget {
    labels: Vec<String>,
    id: BindingId,
    is_loop: bool,
}

#[derive(Clone, Copy)]
struct SwitchTarget {
    id: BindingId,
    promoted: Option<QualType>,
}

type Built = Result<Vec<StmtId>, ResolveError>;

enum Elaborated {
    Node(HirStmtKind),
    Inline(Vec<StmtId>),
}

impl CheckedStatements {
    fn append(&mut self, built: Built) {
        if self.error.is_none() {
            match built {
                Ok(ids) => self.ids.extend(ids),
                Err(error) => self.error = Some(Box::new(error)),
            }
        }
    }

    fn finish(self) -> Built {
        match self.error {
            Some(error) => Err(*error),
            None => Ok(self.ids),
        }
    }
}

#[derive(Default, Clone, Copy)]
enum Returns {
    #[default]
    Unknown,
    Void,
    Value(QualType),
    Deduce(Option<QualType>),
}

impl Checker<'_, '_> {
    fn assertion(&mut self, assertion: &StaticAssert) {
        self.expression(&assertion.condition);
        self.errors
            .extend(static_assertion_error(self.types, assertion));
    }

    fn declare_object<T>(
        &mut self,
        at: &Span<T>,
        node: NodeId,
        ty: QualType,
        alignment: Option<u64>,
        linkage: Option<Linkage>,
        register: bool,
    ) -> Result<(), ResolveError> {
        let Some(&declared) = self.types.declarations.get(&node) else {
            return Ok(());
        };
        let mut id = declared;
        if let Some(overloads) = self.types.overload_sets.get(&id).cloned() {
            let passes_object_size = self.types.passes_object_size.contains(&id);
            let earlier = overloads.iter().copied().find(|&other| {
                other != id
                    && self.types.passes_object_size.contains(&other) == passes_object_size
                    && self
                        .types
                        .entities
                        .ty(&other)
                        .is_some_and(|earlier| self.types.ctypes.compatible(earlier, ty))
            });
            if let Some(earlier) = earlier {
                self.types.merge_overload_redeclaration(node, id, earlier);
                id = earlier;
            }
            if matches!(linkage, Some(Linkage::External)) {
                self.types.external_overloads.insert(id);
            }
        }
        let ty = self.types.inherit_convention(id, ty);
        let previous = self.types.entities.ty(&id);
        self.types.entities.declare(id, ty, register);
        let merged = match self.types.merge_redeclaration(id, previous, ty) {
            Ok(Some(message)) => {
                self.types.warn(Warning::ConflictingTypes, message, at);
                Ok(())
            }
            merged => merged.map(drop),
        };
        if self.types.ctypes.is_function(ty)
            && let Some(declared) = self.types.entities.ty(&id)
        {
            self.declared_types.insert(node, declared);
        }
        if let Some(linkage) = linkage {
            self.types.entities.merge_declaration(
                id,
                linkage,
                None,
                false,
                SymbolAttributes::default(),
            );
        }
        let _ = self.types.entities.merge_request(
            id,
            ObjectRequest {
                alignment,
                common: None,
            },
        );
        merged
    }

    fn mangle_external_overload(
        &mut self,
        node: NodeId,
        name: Option<&str>,
        ty: QualType,
        definition: bool,
    ) {
        let (Some(&id), Some(name)) = (self.types.declarations.get(&node), name) else {
            return;
        };
        if !self.types.external_overloads.contains(&id) {
            return;
        }
        if self.types.dialect().target().environment == TargetEnvironment::Msvc {
            if definition {
                self.unsupported_declarations.insert(
                    node,
                    ResolveError::Unimplemented("definition of an extern overloadable function"),
                );
            }
            return;
        }
        let Some((_, params, variadic, _)) = self.types.ctypes.function_parts(ty) else {
            return;
        };
        let params = params.to_vec();
        let resolver: &mut TypeResolver = self.types;
        let mangled = itanium_function_symbol(
            &mut resolver.ctypes,
            &resolver.definitions,
            name,
            &params,
            variadic,
        );
        if mangled.is_none() {
            self.unsupported_declarations.insert(
                node,
                ResolveError::Unimplemented("Itanium mangling of an extern overloadable signature"),
            );
        }
    }

    fn extern_inline_only(
        &self,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
    ) -> bool {
        let dialect = self.types.dialect();
        let microsoft = dialect.target().environment == TargetEnvironment::Msvc;
        specifiers.is_inline
            && specifiers.storage == StorageClass::Extern
            && (attributes
                .iter()
                .any(|attribute| matches!(attribute.value, Attribute::GnuInline))
                || (!microsoft && dialect.inline_semantics() == InlineSemantics::SupressDef))
    }

    fn function(
        &mut self,
        node: NodeId,
        at: Span<()>,
        file_scope: bool,
        function: &FunctionDefinition,
    ) -> (
        CheckedStatements,
        Result<std::sync::Arc<super::hir::FunctionHeader>, ResolveError>,
    ) {
        let enclosing_scope = std::mem::replace(&mut self.in_function, true);
        let attributes = function
            .specifiers
            .attributes_with(&function.declarator, &function.attributes)
            .collect::<Vec<_>>();
        self.function_rules(&at, node, &function.specifiers, &attributes, None);
        self.weakref(&at, attributes.iter().copied(), true, false);
        let symbol = self
            .types
            .check_attributes(attributes.iter().copied(), Subject::Function)
            .and_then(|()| {
                super::module::function_symbol(
                    attributes.iter().copied(),
                    None,
                    self.types.flavor().is_clang(),
                )
            });
        let identifier_list = matches!(
            function.declarator.function_parameters(),
            Some(ParameterList::IdentifierList { .. })
        );
        let (parameter_error, parameters) = self.declare_parameters(
            function.declarator.function_parameters(),
            identifier_list,
            true,
        );
        let mut names = None;
        let mut returns = Returns::Unknown;
        let mut facts = Err(ResolveError::Internal("missing declaration binding"));
        let resolved = self
            .types
            .resolve(&function.specifiers, &function.declarator)
            .and_then(|ty| self.types.apply_convention(ty, &function.attributes));
        self.resolution(&at, &resolved);
        if !identifier_list
            && let Ok(ty) = resolved
            && let Some(id) = self.types.declarations.get(&node).copied()
        {
            self.prototype_conflict(id, ty, &at, true);
        }
        if let Ok(ty) = resolved {
            let linkage = file_scope.then(|| linkage(function.specifiers.storage));
            let declared = self.declare_object(&at, node, ty, None, linkage.flatten(), false);
            self.report(&at, declared);
            if let Some(id) = self.types.declarations.get(&node).copied() {
                facts = self.function_facts(id, node, &function.specifiers, &attributes);
            }
            if let Some(id) = self.types.declarations.get(&node).copied()
                && self.types.external_overloads.contains(&id)
                && self.extern_inline_only(&function.specifiers, &attributes)
            {
                self.types.external_overloads.remove(&id);
            }
            self.mangle_external_overload(node, function.declarator.name(), ty, true);
            let name = function.declarator.name();
            if self.types.features().ms_extensions
                && let Some(name) = name
            {
                self.msvc_seen_functions.insert(name.to_owned());
            }
            names = name.map(|name| self.types.function_names(ty, name));
            if let Some((returned, ..)) = self.types.ctypes.function_parts(ty) {
                if self.types.is_incomplete_record(returned) {
                    self.reject(&at, "incomplete result type in function definition");
                }
                returns = if self.types.ctypes.is_void(returned) {
                    Returns::Void
                } else {
                    Returns::Value(returned)
                };
            }
        }
        let enclosing_context = std::mem::replace(
            &mut self.context,
            StatementContext {
                returns,
                ..StatementContext::default()
            },
        );
        let enclosing = std::mem::replace(&mut self.types.function_names, names);
        let first_local = self.types.definitions.len();
        let mut body = self.compound(&function.body);
        body.local_types = first_local..self.types.definitions.len();
        if let Some(error) = parameter_error {
            body.error = Some(Box::new(error));
        }
        self.asm_goto_scopes();
        self.seh_goto_scopes();
        self.types.function_names = enclosing;
        self.context = enclosing_context;
        self.in_function = enclosing_scope;
        if identifier_list {
            self.types.warn(
                Warning::DeprecatedNonPrototype,
                "a function definition without a prototype is deprecated in all versions of C and is not supported in C23",
                &at,
            );
            if let Ok(ty) = resolved
                && let Some(id) = self.types.declarations.get(&node).copied()
            {
                self.prototype_conflict(id, ty, &at, true);
            }
        }
        let binding = self.types.declarations.get(&node).copied();
        let inherited = match (&resolved, binding) {
            (Ok(ty), Some(id)) => Ok(self.types.inherit_convention(id, *ty)),
            (resolved, _) => resolved.clone(),
        };
        let header = (|| {
            let mut symbol = symbol?;
            let ty = inherited?;
            let name = function
                .declarator
                .name()
                .ok_or(ResolveError::Internal("unnamed function"))?;
            self.types.pragmas.apply(name, &mut symbol);
            let linkage = if file_scope {
                super::module::linkage(function.specifiers.storage)?
            } else {
                Linkage::Internal
            };
            Ok(std::sync::Arc::new(super::hir::FunctionHeader {
                linkage,
                declaration: node,
                redeclared: self.redeclaration(node)?,
                binding: binding.ok_or(ResolveError::Internal("missing declaration binding"))?,
                name: name.to_owned(),
                ty,
                storage: function.specifiers.storage,
                facts: facts?,
                symbol,
                parameters: parameters?,
            }))
        })();
        (body, header)
    }

    fn redeclaration(&mut self, node: NodeId) -> Result<QualType, ResolveError> {
        if let Some(error) = self.unsupported_declarations.remove(&node) {
            return Err(error);
        }
        self.declared_types
            .remove(&node)
            .ok_or(ResolveError::Internal(
                "declaration type not recorded by the checker",
            ))
    }

    fn implicit_function(&mut self, id: BindingId) {
        let Some(binding) = self
            .names
            .bindings
            .iter()
            .find(|binding| binding.value.id == id)
        else {
            return;
        };
        let name = &binding.name;
        let flavor = self.types.dialect().flavor();
        let unknown_builtin = flavor.is_clang() && name.starts_with("__builtin_");
        let message = match flavor {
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
                binding,
            );
        } else {
            self.types
                .warn(Warning::ImplicitFunctionDeclaration, &message, binding);
        }
    }

    fn captured_write(&mut self, target: &Expr) {
        let mut named = target;
        while let ExprKind::Paren(inner) = &named.value {
            named = inner;
        }
        if !matches!(named.value, ExprKind::Identifier(_)) {
            return;
        }
        let (Some(range), Some(&id)) = (
            self.block_ranges.last(),
            self.types.references.get(&named.id),
        ) else {
            return;
        };
        let local = self
            .names
            .bindings
            .get(id.0 as usize)
            .is_some_and(|binding| {
                matches!(binding.kind, BindingKind::Object | BindingKind::Parameter)
            })
            && self.types.entities.linkage(id).is_none()
            && !matches!(
                self.types.entities.storage(id),
                Some(StorageDuration::Static | StorageDuration::Thread)
            );
        if id.0 < range.start && local && !self.types.block_variables.contains(&id) {
            self.reject(
                target,
                "variable is not assignable (missing __block type specifier)",
            );
        }
    }

    fn block_literal(&mut self, expr: &Expr, block: &BlockLiteral) {
        let at = expr.derive(());
        let enclosing_scope = std::mem::replace(&mut self.in_function, true);
        let (parameter_error, parameters) = self.declare_parameters(
            block.signature.declarator.function_parameters(),
            false,
            true,
        );
        let resolved = self
            .types
            .resolve(&block.signature.specifiers, &block.signature.declarator);
        self.resolution(&at, &resolved);
        let mut returns = Returns::Unknown;
        let mut declared = None;
        if let Ok(ty) = resolved
            && let Some((returned, ..)) = self.types.ctypes.function_parts(ty)
        {
            declared = Some(ty);
            returns = if block.deduced_return {
                Returns::Deduce(None)
            } else if self.types.ctypes.is_void(returned) {
                Returns::Void
            } else {
                Returns::Value(returned)
            };
        }
        let enclosing_context = std::mem::replace(
            &mut self.context,
            StatementContext {
                returns,
                ..StatementContext::default()
            },
        );
        let range = self.names.block_ranges.get(&expr.id).cloned();
        self.block_ranges.extend(range.clone());
        let names = declared.map(|ty| self.types.block_function_names(ty));
        let enclosing_names = std::mem::replace(&mut self.types.function_names, names);
        let body = self.compound(&block.body).finish();
        let body = parameter_error.map_or(body, Err);
        self.asm_goto_scopes();
        self.seh_goto_scopes();
        self.types.function_names = enclosing_names;
        if range.is_some() {
            self.block_ranges.pop();
        }
        let returns = std::mem::replace(&mut self.context, enclosing_context).returns;
        self.in_function = enclosing_scope;
        let Some(ty) = declared else {
            return;
        };
        let signature = match returns {
            Returns::Deduce(deduced) => self.types.deduced_block_signature(ty, deduced),
            _ => ty,
        };
        let outer = range.map_or_else(Vec::new, |range| {
            super::block::outer_references(&self.types.references, block, range.start)
        });
        let body = body.and_then(|statements| {
            Ok(super::hir::BlockBody {
                parameters: parameters?,
                statements,
            }
            .into())
        });
        let built = self.types.build_block(expr, signature, outer, body);
        self.report(expr, built);
    }

    fn declare_parameters(
        &mut self,
        parameters: Option<&ParameterList>,
        identifier_list: bool,
        definition: bool,
    ) -> (
        Option<ResolveError>,
        Result<super::hir::Parameters, ResolveError>,
    ) {
        let mut error = None;
        let mut built = Ok(());
        let mut forward_parameters = Vec::new();
        let mut fixed = Vec::new();
        let forward = parameters.map_or(&[][..], ParameterList::forward_parameters);
        let declared = parameters.map_or(&[][..], ParameterList::parameters);
        for (index, parameter) in forward.iter().chain(declared).enumerate() {
            let mut promoted = None;
            let evaluated = definition && index >= forward.len();
            self.types.definition_parameters = evaluated;
            let result = self.parameter_rules(parameter);
            if index >= forward.len() && error.is_none() {
                error = result.err();
            }
            self.specifier(&parameter.specifiers.ty);
            self.declarator(&parameter.declarator);
            if evaluated {
                self.types
                    .bind_declaration_extents(&parameter.specifiers.ty, &parameter.declarator);
            }
            let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
            self.tag(&parameter.specifiers.ty);
            let resolved = self
                .types
                .resolve_parameter(&parameter.specifiers, &parameter.declarator);
            self.types.provisional_extents = provisional;
            self.resolution(parameter, &resolved);
            if let Ok(resolved) = resolved
                && !self.types.ctypes.is_void(resolved)
            {
                let declared_array = parameter.declarator.array_parameter().unwrap_or_default();
                let adjusted = self
                    .types
                    .adjusted_parameter(resolved, declared_array.qualifiers.into());
                if self.types.is_incomplete_record(adjusted) {
                    self.reject(parameter, "variable has incomplete type");
                }
                let register = parameter.specifiers.storage == StorageClass::Register;
                let attributes = parameter
                    .specifiers
                    .attributes_with(&parameter.declarator, &parameter.attributes);
                let alignment = super::types::requested_alignment(self.types, attributes)
                    .ok()
                    .flatten();
                let declared = self.declare_object(
                    parameter,
                    parameter.id,
                    adjusted,
                    alignment,
                    None,
                    register,
                );
                self.report(parameter, declared);
                if identifier_list {
                    match self.types.promoted_parameter_steps(resolved, adjusted) {
                        Ok(steps) => promoted = steps,
                        Err(rejection) => self.reject_with(parameter, rejection),
                    }
                }
            }
            if built.is_err() {
                continue;
            }
            built = if index < forward.len() {
                match (resolved, parameter.declarator.name()) {
                    (Ok(ty), Some(_)) => self
                        .types
                        .declarations
                        .get(&parameter.id)
                        .copied()
                        .ok_or(ResolveError::Internal("missing declaration binding"))
                        .map(|binding| {
                            forward_parameters.push(super::hir::ForwardParameter {
                                binding,
                                ty,
                                array: parameter.declarator.array_parameter().unwrap_or_default(),
                            });
                        }),
                    (Ok(_), None) => Ok(()),
                    (Err(error), _) => Err(error),
                }
            } else {
                self.parameter_decl(parameter, resolved, promoted, evaluated)
                    .map(|decl| fixed.push(decl))
            };
        }
        self.types.definition_parameters = false;
        let parameters = built.and_then(|()| {
            let parameters =
                parameters.ok_or(ResolveError::Internal("missing function parameters"))?;
            Ok(self.parameters_of(parameters, forward_parameters, fixed))
        });
        (error, parameters)
    }

    fn prototype_parameters(
        &mut self,
        list: &ParameterList,
    ) -> Result<super::hir::Parameters, ResolveError> {
        let mut fixed = Vec::new();
        for parameter in list.parameters() {
            let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
            let resolved = self
                .types
                .resolve_parameter(&parameter.specifiers, &parameter.declarator);
            self.types.provisional_extents = provisional;
            fixed.push(self.parameter_decl(parameter, resolved, None, false)?);
        }
        Ok(self.parameters_of(list, Vec::new(), fixed))
    }

    fn parameters_of(
        &self,
        list: &ParameterList,
        forward: Vec<super::hir::ForwardParameter>,
        fixed: Vec<super::hir::ParameterDecl>,
    ) -> super::hir::Parameters {
        if matches!(list, ParameterList::Empty) && !self.types.features().empty_parens_are_prototype
        {
            return super::hir::Parameters::Unprototyped;
        }
        super::hir::Parameters::Prototype {
            forward,
            fixed,
            variadic: list.is_variadic(),
        }
    }

    fn parameter_decl(
        &mut self,
        parameter: &ParameterDeclaration,
        resolved: Result<QualType, ResolveError>,
        promoted: Option<super::hir::PromotedParameter>,
        evaluated: bool,
    ) -> Result<super::hir::ParameterDecl, ResolveError> {
        let attributes = || {
            parameter
                .specifiers
                .attributes_with(&parameter.declarator, &parameter.attributes)
        };
        let alignment = super::types::requested_alignment(self.types, attributes())?;
        if let Some(alignment) = alignment {
            let rejected_by = if attributes()
                .any(|attribute| matches!(&attribute.value, Attribute::AlignAs(_)))
            {
                "clang and gcc"
            } else {
                "gcc"
            };
            self.types.warn(
                Warning::ParameterAlignment,
                &format!(
                    "alignment of {alignment} on a function parameter is rejected by {rejected_by}"
                ),
                parameter,
            );
        }
        let ty = resolved?;
        self.types.check_function_type_attributes(
            attributes(),
            ty,
            super::types::DeclaredAs::Parameter,
        );
        let metadata = self.types.c_attribute_metadata(attributes())?;
        let evaluations = if evaluated {
            self.types
                .declaration_evaluations(Some(&parameter.specifiers.ty), &parameter.declarator)?
        } else {
            Vec::new()
        };
        let name = parameter.declarator.name().map(str::to_owned);
        let binding = self.types.declarations.get(&parameter.id).copied();
        if name.is_some() && binding.is_none() {
            return Err(ResolveError::Internal("named parameter without a binding"));
        }
        Ok(super::hir::ParameterDecl {
            site: Site::new(parameter),
            comments: parameter.comments.clone(),
            evaluations,
            binding,
            name,
            ty,
            array: parameter.declarator.array_parameter().unwrap_or_default(),
            register: parameter.specifiers.storage == StorageClass::Register,
            alignment,
            promoted,
            metadata,
        })
    }

    fn declaration<T>(
        &mut self,
        at: &Span<T>,
        declaration: &Declaration,
        global: bool,
    ) -> super::hir::CheckedGroup {
        let mut group = super::hir::DeclGroup {
            site: Site::new(at),
            storage: declaration.specifiers.storage,
            tag: None,
            tag_definition: None,
            evaluations: Vec::new(),
            declarators: Vec::with_capacity(declaration.declarators.len()),
        };
        if global {
            super::validate::check_file_declaration(
                self.unit,
                &group.site,
                declaration,
                &mut self.structural_errors,
            );
        }
        if declaration.declarators.is_empty() {
            for attribute in &declaration.specifiers.attributes {
                self.types.warn(
                    Warning::IgnoredAttributes,
                    "attribute ignored; place it after the tag keyword to apply it to the type",
                    attribute,
                );
            }
            if !self.types.declare_forward_tag(&declaration.specifiers) {
                self.tag(&declaration.specifiers.ty);
                let resolved = self
                    .types
                    .resolve(&declaration.specifiers, &Declarator::Abstract);
                self.resolution(at, &resolved);
                resolved?;
            }
            group.tag = self.types.defined_tag_type(&declaration.specifiers);
            if let TypeSpecifier::Tag(TagSpecifier::Definition(tag)) = &declaration.specifiers.ty {
                group.tag_definition = self.types.tag_site(*tag);
            }
            if !global
                && let TypeSpecifier::Tag(TagSpecifier::Definition(_)) = &declaration.specifiers.ty
            {
                group.evaluations = self.types.declaration_evaluations(
                    Some(&declaration.specifiers.ty),
                    &Declarator::Abstract,
                )?;
            }
            return Ok(group.into());
        }
        self.specifier(&declaration.specifiers.ty);
        self.tag(&declaration.specifiers.ty);
        group.tag = self.types.defined_tag_type(&declaration.specifiers);
        let inferred = matches!(declaration.specifiers.ty, TypeSpecifier::Inferred);
        if inferred
            && self.types.flavor().is_gcc()
            && let [_, second, ..] = declaration.declarators.as_slice()
        {
            self.reject(second, "'auto' may only be used with a single declarator");
        }
        let mut deduced = None;
        for (index, declarator) in declaration.declarators.iter().enumerate() {
            if global {
                super::validate::check_file_declarator(
                    self.unit,
                    &group.site,
                    &declaration.specifiers,
                    declarator,
                    &mut self.structural_errors,
                );
            }
            let kind =
                self.check_init_declarator(at, declaration, declarator, global, &mut deduced);
            let evaluations = if global || kind.is_err() {
                Ok(Vec::new())
            } else {
                if index == 0 {
                    group.evaluations = self.types.declaration_evaluations(
                        Some(&declaration.specifiers.ty),
                        &Declarator::Abstract,
                    )?;
                }
                self.types
                    .declaration_evaluations(None, &declarator.declarator)
            };
            let (evaluations, kind) = match evaluations {
                Ok(evaluations) => (evaluations, kind),
                Err(error) => (Vec::new(), Err(error)),
            };
            group
                .declarators
                .push(self.types.hir.add_decl(super::hir::Decl {
                    site: Site::new(declarator),
                    name: declarator.declarator.name().map(str::to_owned),
                    evaluations,
                    kind,
                })?);
        }
        Ok(group.into())
    }

    fn check_init_declarator<T>(
        &mut self,
        at: &Span<T>,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        deduced: &mut Option<QualType>,
    ) -> Result<HirDeclKind, ResolveError> {
        self.declarator(&declarator.declarator);
        if (declaration.specifiers.is_block
            || declaration.specifiers.is_thread_local
            || matches!(
                declaration.specifiers.storage,
                StorageClass::Static | StorageClass::Extern
            ))
            && let Some(&id) = self.names.declarations.get(&declarator.id)
        {
            self.types.block_variables.insert(id);
        }
        let name = declarator
            .declarator
            .name()
            .ok_or(ResolveError::Internal("unnamed declaration"))?;
        let mut walked = false;
        let deduced_value = if matches!(declaration.specifiers.ty, TypeSpecifier::Inferred) {
            self.deduction(declaration, declarator, deduced, &mut walked)
        } else {
            None
        };
        let mut initialized = None;
        let provisional = std::mem::replace(&mut self.types.provisional_extents, true);
        let folds_bounds = self
            .types
            .folds_object_bounds(global, declaration.specifiers.storage);
        let folding = std::mem::replace(&mut self.types.fold_const_objects, folds_bounds);
        if !global {
            self.types
                .bind_declaration_extents(&declaration.specifiers.ty, &declarator.declarator);
        }
        let resolved = self
            .types
            .declarator_type(&declaration.specifiers, declarator);
        self.types.fold_const_objects = folding;
        self.types.provisional_extents = provisional;
        self.resolution(at, &resolved);
        let typedef = match resolved {
            Ok(resolved) if declaration.specifiers.storage == StorageClass::Typedef => {
                Some(self.typedef(declaration, declarator, name, resolved))
            }
            _ => None,
        };
        if let (Ok(resolved), Some(value)) = (&resolved, deduced_value) {
            let resolved = *resolved;
            let result = self.types.check_inferred(resolved, value);
            self.report(declarator, result);
        }
        let object = match resolved {
            Ok(ty) if declaration.specifiers.storage != StorageClass::Typedef => {
                self.object_rules(declaration, declarator, global, ty)
            }
            _ => Ok(None),
        };
        if let Ok(resolved) = resolved
            && declaration.specifiers.storage != StorageClass::Typedef
            && (!self.types.ctypes.is_void(resolved)
                || declaration.specifiers.storage == StorageClass::Extern)
        {
            let sized = self.previously_sized(declarator.id, resolved);
            let completed = self
                .types
                .completed_array(sized, declarator.initializer.as_ref());
            if !global
                && declaration.specifiers.storage != StorageClass::Extern
                && self.types.is_incomplete_record(completed)
            {
                self.reject(declarator, "variable has incomplete type");
            }
            let storage = declaration.specifiers.storage;
            let (requested, linkage) = if let Ok(Some(object)) = &object {
                (object.request.alignment, object.linkage)
            } else {
                let attributes = declaration
                    .specifiers
                    .attributes_with(&declarator.declarator, &declarator.attributes);
                let requested = match super::types::requested_alignment(self.types, attributes) {
                    Ok(requested) => requested,
                    Err(error) => {
                        self.report(declarator, Err(error));
                        None
                    }
                };
                let nested_forward =
                    !global && storage == StorageClass::Auto && self.types.flavor().is_gcc();
                (
                    requested,
                    if nested_forward {
                        None
                    } else {
                        linkage(storage)
                    },
                )
            };
            if linkage.is_some()
                && self.types.ctypes.is_function(completed)
                && let Some(&binding) = self.names.declarations.get(&declarator.id)
            {
                self.prototype_conflict(binding, completed, &declarator.derive(()), false);
            }
            let register = storage == StorageClass::Register;
            let declared = self.declare_object(
                declarator,
                declarator.id,
                completed,
                requested,
                linkage,
                register,
            );
            self.report(declarator, declared);
            self.mangle_external_overload(
                declarator.id,
                declarator.declarator.name(),
                completed,
                false,
            );
            if !self.types.ctypes.is_function(completed) && !self.variable_array(completed) {
                initialized = Some(completed);
            }
            if declaration.specifiers.is_constexpr
                && let Some(Initializer::Expr(expr)) = &declarator.initializer
                && ice_shape(self.types, expr).is_constant()
                && let Ok(value) = self.types.constant_value(expr)
            {
                self.types.declare_constant(declarator.id, value);
            }
            if declaration.specifiers.is_constexpr
                && let Some(Initializer::List(items)) = &declarator.initializer
                && items.is_empty()
            {
                let empty = Value {
                    ty: self.types.ir_type(completed),
                    node: declarator.derive(ValueKind::Aggregate {
                        members: Vec::new(),
                        zero_fill: true,
                    }),
                };
                if let Ok(value) =
                    self.types
                        .constant_zero(empty, completed, &Site::new(declarator))
                    && super::types::is_folded(&value)
                {
                    self.types.declare_constant(
                        declarator.id,
                        super::operand::Operand {
                            value,
                            c: completed,
                        },
                    );
                }
            }
            if self.types.flavor().is_clang()
                && let Some(Initializer::Expr(expr)) = &declarator.initializer
                && ice_shape(self.types, expr).is_constant()
                && let Ok(value) = self.types.folded_integer(expr)
            {
                self.types
                    .declare_folded_object(declarator.id, expr, completed, value);
            }
        }
        let mut plan = None;
        if let Some(initializer) = &declarator.initializer {
            if (global || declaration.specifiers.storage == StorageClass::Static)
                && let Err((expr, reason)) = (InvalidConstantArithmetic {
                    types: self.types,
                    flavor: self.unit.dialect.flavor(),
                })
                .visit_initializer(initializer)
            {
                self.errors.push(error(
                    expr.provenance,
                    expr.expansion,
                    format!("initializer element is not a compile-time constant: {reason}"),
                ));
            }
            if !walked {
                self.initializer(initializer);
            }
            if let Some(to) = initialized {
                match self
                    .types
                    .initializer_plan(to, InitializerSource::Initializer(initializer))
                {
                    Ok(recorded) => plan = Some(Ok(recorded)),
                    Err(error) => {
                        plan = Some(Err(error.error.clone()));
                        self.element(declarator, Err(error));
                    }
                }
            }
        }

        typedef.unwrap_or_else(|| {
            let ty = resolved?;
            let binding = self.types.declarations.get(&declarator.id).copied();
            let Some(properties) = object? else {
                return self.function_declaration(declaration, declarator, global, ty, binding);
            };
            let binding = binding.ok_or(ResolveError::Internal("missing declaration binding"))?;
            let merged = self
                .types
                .entities
                .ty(&binding)
                .ok_or(ResolveError::Internal("untyped object"))?;
            let initializer = match (&declarator.initializer, plan) {
                (None, _) => super::hir::ObjectInitializer::None,
                (Some(_), Some(plan)) => super::hir::ObjectInitializer::Plan(plan?),
                (Some(_), None) if self.variable_array(ty) => {
                    super::hir::ObjectInitializer::ZeroFill
                }
                (Some(_), None) => {
                    return Err(ResolveError::Internal(
                        "initializer on an object without an initializable type",
                    ));
                }
            };
            Ok(HirDeclKind::Object(
                super::hir::ObjectDecl {
                    binding,
                    ty,
                    merged,
                    properties,
                    initializer,
                }
                .into(),
            ))
        })
    }

    fn function_declaration(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        ty: QualType,
        binding: Option<BindingId>,
    ) -> Result<HirDeclKind, ResolveError> {
        let specifiers = &declaration.specifiers;
        let parameters = match declarator.declarator.function_parameters() {
            Some(list) if self.types.ctypes.is_function(ty) => {
                Some(self.prototype_parameters(list)?.into())
            }
            _ => None,
        };
        let name = declarator
            .declarator
            .name()
            .ok_or(ResolveError::Internal("unnamed declaration"))?;
        let binding = binding
            .or_else(|| {
                self.names
                    .bindings
                    .iter()
                    .find(|b| b.id == declarator.id && b.name == name)
                    .or_else(|| self.names.bindings.iter().find(|b| b.name == name))
                    .map(|b| b.value.id)
            })
            .ok_or(ResolveError::Internal("missing declaration binding"));
        let ty = match binding {
            Ok(id) => self.types.inherit_convention(id, ty),
            Err(_) => ty,
        };
        let attributes = specifiers
            .attributes_with(&declarator.declarator, &declarator.attributes)
            .collect::<Vec<_>>();
        let is_function = self.types.ctypes.is_function(ty);
        self.types.check_function_type_attributes(
            attributes.iter().copied(),
            ty,
            if is_function {
                super::types::DeclaredAs::Function
            } else {
                super::types::DeclaredAs::Other
            },
        );
        let binding = binding?;
        let nested_forward =
            !global && specifiers.storage == StorageClass::Auto && self.types.flavor().is_gcc();
        let declared = if !is_function || nested_forward {
            None
        } else {
            self.types
                .check_attributes(attributes.iter().copied(), Subject::Function)?;
            let mut symbol = function_symbol(
                attributes.iter().copied(),
                declarator.asm_label.as_ref(),
                self.types.flavor().is_clang(),
            )?;
            self.types.pragmas.apply(name, &mut symbol);
            Some(super::hir::DeclaredFunction {
                linkage: declared_linkage(specifiers.storage)?,
                symbol,
                bare_weakref: attributes
                    .iter()
                    .copied()
                    .any(super::module::is_bare_weakref),
                facts: self.function_facts(binding, declarator.id, specifiers, &attributes)?,
            })
        };
        Ok(HirDeclKind::Function(
            super::hir::FunctionDeclaration {
                node: declarator.id,
                redeclared: self.redeclaration(declarator.id)?,
                binding,
                ty,
                parameters,
                declared,
            }
            .into(),
        ))
    }

    fn typedef(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        name: &str,
        resolved: QualType,
    ) -> Result<HirDeclKind, ResolveError> {
        let attributes = declaration
            .specifiers
            .attributes_with(&declarator.declarator, &declarator.attributes);
        let checked = self
            .types
            .check_attributes(attributes.clone(), Subject::Typedef);
        self.report(declarator, checked.clone());
        if checked.is_ok() {
            self.types.check_function_type_attributes(
                attributes.clone(),
                resolved,
                super::types::DeclaredAs::Other,
            );
        }
        let result = self
            .types
            .reject_variably_modified_redefinition(declarator.id, resolved);
        self.report(declarator, result);
        let explicitly_signed = self.types.explicitly_signed(&declaration.specifiers.ty);
        let alias = self.types.define_alias(
            declarator,
            name.to_owned(),
            resolved,
            explicitly_signed,
            attributes,
        );
        self.report(declarator, alias.clone().map(drop));
        checked.map_err(ResolveError::checked)?;
        Ok(HirDeclKind::Typedef {
            alias: alias.map_err(ResolveError::checked)?,
            ty: resolved,
        })
    }

    fn constexpr_literal_type(&self, c: QualType) -> bool {
        let qualifiers = self.types.ctypes.quals(c);
        if qualifiers.is_volatile || qualifiers.is_atomic || qualifiers.is_restrict {
            return false;
        }
        match self.types.ctypes.canonical_kind(c) {
            super::ctype::CTypeKind::Array { element, .. } => self.constexpr_literal_type(*element),
            super::ctype::CTypeKind::Record { id, .. } => self
                .types
                .record_fields
                .get(id)
                .is_none_or(|fields| fields.iter().all(|c| self.constexpr_literal_type(*c))),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only arrays and records have members whose qualifiers can make a type non-literal; qualifiers on c itself were checked above"
            )]
            _ => true,
        }
    }

    fn constant_literal_initializer(&mut self, initializer: &Initializer, constexpr: bool) {
        match initializer {
            Initializer::List(items) => {
                for item in items {
                    self.constant_literal_initializer(&item.value, constexpr);
                }
            }
            Initializer::Expr(expr) => {
                if let Err((at, reason)) = (InvalidConstantArithmetic {
                    types: self.types,
                    flavor: self.unit.dialect.flavor(),
                })
                .visit_expr(expr)
                {
                    self.errors.push(error(
                        at.provenance,
                        at.expansion,
                        format!("initializer element is not a compile-time constant: {reason}"),
                    ));
                }
                if !literal_initializer_constant(self.types, expr, constexpr) {
                    self.reject(
                        expr,
                        "compound literal initializer is not a constant expression",
                    );
                }
            }
        }
    }

    fn previously_sized(&mut self, node: NodeId, resolved: QualType) -> QualType {
        if !matches!(
            self.types.ctypes.element(resolved),
            Some((_, Extent::Incomplete))
        ) {
            return resolved;
        }
        self.types
            .declarations
            .get(&node)
            .and_then(|id| self.types.entities.ty(id))
            .and_then(|previous| self.types.ctypes.composite(previous, resolved))
            .unwrap_or(resolved)
    }

    fn deduction(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        deduced: &mut Option<QualType>,
        walked: &mut bool,
    ) -> Option<QualType> {
        let binding = *self.types.declarations.get(&declarator.id)?;
        let expr = self.types.deduced_initializer(
            &declaration.specifiers,
            &declarator.declarator,
            declarator.initializer.as_ref(),
            binding,
        );
        let expr = match expr {
            Ok(expr) => expr,
            Err(error) => {
                self.report(declarator, Err(error));
                return None;
            }
        };
        *walked = true;
        self.expression(expr);
        let value = self.types.typed(expr).ok()?.c;
        let (base, value) = match self.types.inferred_base(&declarator.declarator, value) {
            Ok(inferred) => inferred,
            Err(error) => {
                self.report(declarator, Err(error));
                return None;
            }
        };
        let canonical = self.types.ctypes.canonical(base);
        let placeholder = canonical.local_unqualified().with(
            canonical
                .quals
                .without(declaration.specifiers.qualifiers.into()),
        );
        if deduced.is_some_and(|first| first != placeholder) {
            self.reject(
                declarator,
                "'auto' deduced as different types in one declaration",
            );
        }
        *deduced = Some(placeholder);
        Some(value)
    }

    fn object_rules(
        &mut self,
        declaration: &Declaration,
        declarator: &InitDeclarator,
        global: bool,
        resolved: QualType,
    ) -> Result<Option<super::hir::ObjectProperties>, ResolveError> {
        let specifiers = &declaration.specifiers;
        let storage = specifiers.storage;
        let attributes = specifiers.attributes_with(&declarator.declarator, &declarator.attributes);
        let thread = specifiers.is_thread_local
            || attributes
                .clone()
                .any(|attribute| matches!(attribute.value, Attribute::ThreadLocal));
        let initializer = declarator.initializer.as_ref();
        if specifiers.is_constexpr && initializer.is_none() {
            self.reject(declarator, "constexpr object requires an initializer");
        }
        if self.types.ctypes.is_void(resolved) && storage != StorageClass::Extern {
            self.reject(declarator, "object cannot have type void");
            return Ok(None);
        }
        if self.types.ctypes.is_function(resolved) {
            if initializer.is_some() {
                self.reject(declarator, "function initializer");
            }
            if thread {
                self.reject(declarator, "thread-local function");
            }
            if !global && storage == StorageClass::Static {
                self.reject(declarator, "block scope static function");
            }
            if self.types.features().ms_extensions
                && let Some(name) = declarator.declarator.name()
                && self.msvc_seen_functions.insert(name.to_owned())
                && !global
                && self
                    .types
                    .declarations
                    .get(&declarator.id)
                    .is_some_and(|id| self.types.entities.ty(id).is_none())
            {
                self.types.warn(
                    Warning::BlockScopeFunction,
                    "nonstandard extension used: function given file scope",
                    declarator,
                );
            }
            let attributes = specifiers
                .attributes_with(&declarator.declarator, &declarator.attributes)
                .collect::<Vec<_>>();
            self.function_rules(
                declarator,
                declarator.id,
                specifiers,
                &attributes,
                declarator.asm_label.as_ref(),
            );
            self.alloc_size(resolved, &attributes);
            self.weakref(declarator, attributes.iter().copied(), false, false);
            let mut checked = Ok(());
            for parameter in declarator
                .declarator
                .function_parameters()
                .map_or(&[][..], ParameterList::parameters)
            {
                checked = checked.and(self.parameter_rules(parameter));
            }
            return checked.map(|()| None);
        }
        let linked = global || storage == StorageClass::Extern;
        let automatic = !linked && storage != StorageClass::Static;
        if automatic && thread {
            self.reject(declarator, "thread-local automatic variable");
        }
        let subject = Subject::Object { automatic };
        self.types.check_function_type_attributes(
            attributes.clone(),
            resolved,
            super::types::DeclaredAs::Other,
        );
        let checked = self.types.check_attributes(attributes.clone(), subject);
        self.report(declarator, checked.clone());
        if automatic {
            for attribute in attributes.clone() {
                if let Attribute::Cleanup(function) = &attribute.value {
                    self.cleanup(function, resolved);
                }
            }
        }
        if !global && linked && initializer.is_some() {
            self.reject(declarator, "block scope extern initializer");
        }
        self.weakref(declarator, attributes.clone(), initializer.is_some(), true);
        let attributes = || {
            attributes
                .clone()
                .filter(|attribute| applies(attribute, subject))
        };
        let symbol = symbol_attributes(
            attributes(),
            declarator.asm_label.as_ref(),
            self.types.flavor().is_clang(),
        );
        let variable_array = matches!(
            self.types.ctypes.element(resolved),
            Some((_, Extent::Variable(_)))
        );
        if variable_array
            && initializer.is_some_and(
                |initializer| !matches!(initializer, Initializer::List(items) if items.is_empty()),
            )
        {
            self.reject(declarator, "variable length array initializer");
        }
        if variable_array && !automatic {
            self.reject(
                declarator,
                "variable length array with static storage duration",
            );
        }
        let linkage = if !linked {
            Ok(None)
        } else if storage == StorageClass::Register {
            Ok(Some(Linkage::External))
        } else if specifiers.is_constexpr {
            Ok(Some(Linkage::Internal))
        } else {
            declared_linkage(storage).map(Some)
        };
        self.report(
            declarator,
            symbol.as_ref().map(|_| ()).map_err(Clone::clone),
        );
        self.report(declarator, linkage.clone().map(drop));
        let mut symbol = symbol?;
        let linkage = linkage?;
        if let Some(linkage) = linkage {
            if symbol.weakref.is_some() && !matches!(linkage, Linkage::Internal) {
                self.reject(declarator, "weakref without internal linkage");
            }
            if symbol.selectany && !matches!(linkage, Linkage::External) {
                self.reject(declarator, "selectany without external linkage");
            }
            if initializer.is_some()
                && let Some(&id) = self.types.declarations.get(&declarator.id)
                && !self.initialized.insert(id)
            {
                self.reject(declarator, "multiple global initializers");
            }
        }
        checked?;
        if let Some(name) = declarator.declarator.name() {
            self.types.pragmas.apply(name, &mut symbol);
        }
        let definition = !linked
            || (storage != StorageClass::Extern
                && symbol.dll_storage != Some(crate::ir::DllStorage::Import)
                || initializer.is_some()
                || symbol.alias.is_some())
                && symbol.weakref.is_none();
        let duration = if automatic {
            StorageDuration::Automatic
        } else if thread {
            StorageDuration::Thread
        } else {
            StorageDuration::Static
        };
        let request = ObjectRequest {
            alignment: super::types::requested_alignment(self.types, attributes())?,
            common: attributes()
                .filter_map(|attribute| match attribute.value {
                    Attribute::Common => Some(true),
                    Attribute::NoCommon => Some(false),
                    _ => None,
                })
                .max(),
        };
        let cleanup = attributes()
            .find_map(|attribute| match &attribute.value {
                Attribute::Cleanup(function) => Some(
                    self.types
                        .references
                        .get(&function.id)
                        .copied()
                        .ok_or_else(|| {
                            ResolveError::MissingExpressionBinding(function.value.to_string())
                        }),
                ),
                _ => None,
            })
            .transpose()?;
        let register = declarator
            .asm_label
            .as_ref()
            .and_then(|label| match &label.value {
                AsmLabel::Register(register) => Some(super::asm::register(register)),
                _ => None,
            });
        let auto_init = (automatic
            && initializer.is_none()
            && !attributes().any(|a| matches!(a.value, Attribute::Uninitialized)))
        .then(|| self.types.auto_init(resolved))
        .flatten();
        Ok(Some(super::hir::ObjectProperties {
            is_register: storage == StorageClass::Register,
            is_extern: storage == StorageClass::Extern,
            constexpr: specifiers.is_constexpr,
            byref: specifiers.is_block && automatic,
            storage: duration,
            linkage,
            definition,
            symbol,
            request,
            metadata: self
                .types
                .render_c_attributes(attributes().map(|a| &a.value))?,
            bare_weakref: attributes().any(super::module::is_bare_weakref),
            register,
            cleanup,
            auto_init,
        }))
    }

    fn cleanup(&mut self, function: &Expr, object: QualType) {
        if !self.types.function_references.contains(&function.id) {
            return self.reject(function, "'cleanup' argument is not a function");
        }
        let Ok(ty) = self.types.expression_type(function) else {
            return;
        };
        let clang = self.types.flavor().is_clang();
        let parameter = match self.types.ctypes.function_parts(ty) {
            Some((_, &[parameter], _, true)) => parameter,
            Some((_, _, _, false)) if !clang => return,
            _ => return self.reject(function, "'cleanup' function must take 1 parameter"),
        };
        let parameter = self.types.ctypes.unqualified(parameter);
        let address = self.types.ctypes.pointer(object);
        let conversion = self.types.ctypes.classify_conversion(
            address,
            parameter,
            ConversionContext::Arg,
            false,
        );
        match conversion {
            Err(reason) => self.errors.push(error(
                function.provenance,
                function.expansion,
                reason.to_string(),
            )),
            Ok(conversion) => match conversion.warning {
                Some((Warning::IncompatiblePointerTypesDiscardsQualifiers, _)) if clang => {}
                Some(_) if clang => self.reject(
                    function,
                    "'cleanup' function parameter type is incompatible with the variable's address",
                ),
                Some((warning, message)) => self.types.warn(warning, message, function),
                None => {}
            },
        }
    }

    fn deallocator(&mut self, function: &Expr, argument: Option<&Expr>) {
        let ty = if self.types.function_references.contains(&function.id) {
            self.types.expression_type(function)
        } else if let Some((_, signature)) = builtin_deallocator(self.types, function) {
            Ok(signature)
        } else {
            return self.reject(function, "'malloc' argument is not a function");
        };
        let result = ty.and_then(|ty| deallocator_argument(self.types, ty, argument));
        if self.types.flavor().is_clang() {
            self.report(function, result.map(drop));
        }
    }

    fn alloc_size(&mut self, ty: QualType, attributes: &[&Span<Attribute>]) {
        for attribute in attributes {
            if let Attribute::AllocSize(arguments) = &attribute.value {
                self.alloc_size_arguments(ty, arguments);
            }
        }
    }

    fn alloc_size_arguments(&mut self, ty: QualType, arguments: &[Expr]) {
        let clang = self.types.flavor().is_clang();
        let count = match self.types.ctypes.function_parts(ty) {
            Some((_, parameters, _, true)) => parameters.len(),
            Some(_) if !clang => 0,
            _ => return,
        };
        for (position, argument) in arguments.iter().enumerate() {
            let Ok(value) = self.types.constant_integer(argument) else {
                return;
            };
            if value >= BigInt::from(1) && value <= BigInt::from(count) {
                continue;
            }
            let position = position + 1;
            let message = if clang {
                format!("'alloc_size' attribute parameter {position} is out of bounds")
            } else {
                let argument = if arguments.len() > 1 {
                    format!(" {position}")
                } else {
                    String::new()
                };
                let problem = if value.sign() == Sign::NoSign {
                    "does not refer to a function parameter".to_owned()
                } else {
                    format!("exceeds the number of function parameters {count}")
                };
                format!("'alloc_size' attribute argument{argument} value '{value}' {problem}")
            };
            if clang {
                self.errors
                    .push(error(argument.provenance, argument.expansion, message));
            } else {
                self.types
                    .warn(Warning::IgnoredAttributes, &message, argument);
            }
            return;
        }
    }

    fn weakref<'a, T>(
        &mut self,
        at: &Span<T>,
        attributes: impl Iterator<Item = &'a Span<Attribute>> + Clone,
        defined: bool,
        object: bool,
    ) {
        if !attributes
            .clone()
            .any(|attribute| matches!(attribute.value, Attribute::WeakRef(_)))
        {
            return;
        }
        let target = attributes.clone().any(|attribute| {
            matches!(
                attribute.value,
                Attribute::WeakRef(Some(_)) | Attribute::Alias(_)
            )
        });
        let clang = self.types.flavor().is_clang();
        if clang && !target {
            self.reject(at, "weakref declaration must also have an alias attribute");
        } else if defined && (clang || (target && object)) {
            self.reject(at, "weakref declaration cannot be a definition");
        }
    }

    fn function_rules<T>(
        &mut self,
        at: &Span<T>,
        node: NodeId,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
        asm_label: Option<&Span<AsmLabel>>,
    ) {
        let result = self
            .types
            .attribute_error(attributes.iter().copied(), Subject::Function);
        self.report(at, result);
        self.report(
            at,
            function_symbol(
                attributes.iter().copied(),
                asm_label,
                self.types.flavor().is_clang(),
            )
            .map(drop),
        );
        for attribute in attributes {
            if let Attribute::Malloc {
                deallocator: Some(function),
                argument,
            } = &attribute.value
            {
                self.deallocator(function, argument.as_ref());
            }
        }
        let nested_forward = specifiers.storage == StorageClass::Auto
            && self.types.flavor().is_gcc()
            && self.in_function;
        if !nested_forward {
            self.report(at, declared_linkage(specifiers.storage).map(drop));
        }
        let Some(&id) = self.types.declarations.get(&node) else {
            return;
        };
        for attribute in attributes {
            let always = match attribute.value {
                Attribute::AlwaysInline => true,
                Attribute::NoInline => false,
                _ => continue,
            };
            self.inlining.entry(id).or_insert(always);
        }
    }

    fn function_facts(
        &mut self,
        id: BindingId,
        node: NodeId,
        specifiers: &DeclarationSpecifiers,
        attributes: &[&Span<Attribute>],
    ) -> Result<super::hir::FunctionFacts, ResolveError> {
        let mut declared = self.declared_attributes.remove(&id).unwrap_or_default();
        let facts = self
            .types
            .function_facts(&mut declared, specifiers, attributes);
        self.declared_attributes.insert(id, declared);
        let gcc_target = self.types.pragmas.gcc_target(node).map(str::to_owned);
        facts.map(|facts| super::hir::FunctionFacts {
            gcc_target,
            ..facts
        })
    }

    fn parameter_rules(&mut self, parameter: &ParameterDeclaration) -> Result<(), ResolveError> {
        let attributes = parameter
            .specifiers
            .attributes_with(&parameter.declarator, &parameter.attributes);
        let result = self.types.check_attributes(attributes, Subject::Parameter);
        self.report(parameter, result.clone());
        result
    }

    fn variable_array(&self, c: QualType) -> bool {
        matches!(self.types.ctypes.element(c), Some((_, Extent::Variable(_))))
    }

    fn element<T>(&mut self, at: &Span<T>, result: Result<(), ElementError>) {
        let Err(ElementError { at: element, error }) = result else {
            return;
        };
        match element {
            Some(element) => self.report(&element, Err(error)),
            None => self.report(at, Err(error)),
        }
    }

    fn resolution<T>(&mut self, at: &Span<T>, result: &Result<QualType, ResolveError>) {
        if let Err(ResolveError::Rejected(reason)) = result
            && self.rejected.insert(at.id)
        {
            self.reject(at, reason);
        }
    }

    fn report<T>(&mut self, at: &Span<T>, result: Result<(), ResolveError>) {
        if let Err(ResolveError::Rejected(reason)) = result {
            self.reject(at, reason);
        }
    }

    fn tag(&mut self, ty: &TypeSpecifier) {
        let TypeSpecifier::Tag(TagSpecifier::Definition(id)) = ty else {
            return;
        };
        let Some(tag) = self.unit.tag(*id) else {
            return;
        };
        if self.in_function
            && let TagBody::Record(items) = &tag.body
        {
            for item in items {
                if let FieldItemKind::StaticAssert(assertion) = &item.value {
                    self.expression(&assertion.condition);
                }
            }
        }
        if self.in_function
            && self.types.flavor().is_gcc()
            && let Some((_, member)) = super::types::last_field_declarator(tag)
        {
            self.declarator(&member.declarator);
        }
        if let TagBody::Enum {
            enumerators,
            fixed_type,
        } = &tag.body
        {
            let int_ty = self.types.ctypes.int();
            let fixed = fixed_type
                .as_ref()
                .and_then(|ty| self.types.resolve(&ty.specifiers, &ty.declarator).ok());
            let mut previous: Option<BigInt> = Some((-1).into());
            for item in enumerators {
                let EnumItemKind::Enumerator(enumerator) = &item.value else {
                    continue;
                };
                let value = match &enumerator.value {
                    Some(expr) if ice_shape(self.types, expr).is_constant() => {
                        self.types.constant_integer(expr).ok()
                    }
                    Some(_) => None,
                    None => previous.as_ref().map(|value| value + 1),
                };
                previous = value.clone();
                let redeclared = self
                    .types
                    .declarations
                    .get(&item.id)
                    .is_some_and(|binding| self.types.constants.contains_key(binding));
                if let Some(value) = value
                    && !redeclared
                {
                    let c = fixed.unwrap_or(int_ty);
                    let ty = self.types.ir_type(c);
                    let Type::Numeric(NumericType::Integer { width, signed, .. }) = ty else {
                        continue;
                    };
                    let limit = BigInt::from(1u8) << (width - u32::from(signed));
                    let min = if signed { -&limit } else { BigInt::from(0u8) };
                    if value < min || value >= limit {
                        continue;
                    }
                    self.types.declare_constant(
                        item.id,
                        super::operand::Operand {
                            c,
                            value: Value {
                                ty,
                                node: item
                                    .clone()
                                    .derive(ValueKind::Constant(Number::SignedInteger(value))),
                            },
                        },
                    );
                }
            }
        }
        // Failed dependencies remain unavailable; only a consuming assertion diagnoses them.
        let specifiers = DeclarationSpecifiers {
            ty: ty.clone(),
            qualifiers: Qualifiers::default(),
            storage: StorageClass::None,
            is_thread_local: false,
            is_block: false,
            is_inline: false,
            is_noreturn: false,
            is_constexpr: false,
            attributes: Vec::new(),
            type_macro: None,
        };
        let _ = self.types.resolve(&specifiers, &Declarator::Abstract);
    }

    fn compound(&mut self, body: &[Stmt]) -> CheckedStatements {
        let region = self.region;
        self.compound_start = true;
        let statements = self.checked_statements(body);
        self.region = region;
        statements
    }

    fn label_definition(&mut self, label: &Span<String>) {
        let scopes = self.context.seh_scopes.clone();
        self.context
            .label_scopes
            .insert(label.value.clone(), scopes);
        if let Some(&binding) = self.names.label_definitions.get(&label.id) {
            let scope = self.context.statement_expressions.clone();
            self.context.asm_label_scopes.insert(binding, scope);
        }
    }

    fn statement_expression(&mut self, expr: &Expr, body: &[Stmt]) {
        let scope = self.context.next_statement_expression;
        self.context.next_statement_expression += 1;
        self.context.statement_expressions.push(scope);
        let region = self.region;
        self.compound_start = true;
        let (leading, labels, result, trailing) = statement_expression_parts(body);
        let last = leading.len();
        let leading = self.statement_list(leading);
        let labels = if let Some(label) = labels {
            self.result_label(label).map(Some)
        } else {
            if result.is_some() {
                let _ = self.statement(&body[last]);
            }
            Ok(None)
        };
        let trailing = self.statement_list(trailing);
        self.region = region;
        self.context.statement_expressions.pop();

        if let Ok(mut id) = self.types.place_id(expr) {
            if let HirKind::LibraryAssert { expansion, .. }
            | HirKind::DiscardedAssert { expansion, .. }
            | HirKind::LibraryCall { expansion, .. } = self.types.hir[id].kind
            {
                id = expansion;
            }
            if let HirKind::StatementExpression { body, .. } = &mut self.types.hir[id].kind {
                *body = leading.and_then(|leading| {
                    Ok(StatementBody {
                        leading,
                        labels: labels?,
                        trailing: trailing?,
                    })
                });
            }
        }
    }

    fn result_label(&mut self, stmt: &Stmt) -> Result<StmtId, ResolveError> {
        self.types.resolve_region_type_arguments(stmt.id);
        self.compound_start = false;
        let StmtKind::Labeled { label, body } = &stmt.value else {
            self.context.labels.clear();
            if let StmtKind::Expr(result) = &stmt.value {
                self.expression(result);
            }
            return self.add_statement(stmt, HirStmtKind::Null);
        };
        if !self.types.flavor().is_gcc() {
            self.context.labels.clear();
        }
        self.context.labels.push(label.value.clone());
        self.label_definition(label);
        let inner = self.result_label(body);
        self.names
            .label_definitions
            .get(&label.id)
            .copied()
            .ok_or(ResolveError::Internal("missing label binding"))
            .and_then(|binding| {
                let kind = HirStmtKind::Label {
                    label: binding,
                    name: label.value.clone(),
                    body: vec![inner?],
                };
                self.add_statement(stmt, kind)
            })
    }

    fn body(&mut self, body: &Stmt) -> Built {
        self.statement_list(std::slice::from_ref(body))
    }

    fn statement_list(&mut self, body: &[Stmt]) -> Built {
        self.checked_statements(body).finish()
    }

    fn checked_statements(&mut self, body: &[Stmt]) -> CheckedStatements {
        let mut statements = CheckedStatements::default();
        let mut position = 0;
        while position < body.len() {
            position += self.macro_region(&body[position..], 0, &mut statements);
        }
        statements
    }

    fn macro_region(&mut self, body: &[Stmt], level: usize, out: &mut CheckedStatements) -> usize {
        let first = &body[0];
        let Some(region) = self.types.macro_structure.region(first.id, level) else {
            let built = self.statement(first);
            out.append(built);
            return 1;
        };
        let mut inner = CheckedStatements::default();
        let mut position = 0;
        while position < body.len() {
            let start = position;
            let next_level = if start == 0 { level + 1 } else { 0 };
            position += self.macro_region(&body[start..], next_level, &mut inner);
            if body[start..position].iter().any(|s| s.id == region.last) {
                break;
            }
        }
        let built = inner.finish().and_then(|statements| {
            let kind = HirStmtKind::MacroRegion {
                expansion: region.expansion,
                statements,
            };
            self.add_statement(first, kind).map(|id| vec![id])
        });
        out.append(built);
        position
    }

    fn add_statement(&mut self, stmt: &Stmt, kind: HirStmtKind) -> Result<StmtId, ResolveError> {
        self.types.hir.add_stmt(HirStmt {
            site: Site::new(stmt),
            kind,
        })
    }

    fn statement(&mut self, stmt: &Stmt) -> Built {
        let built = match self.statement_shape(stmt) {
            Ok(Elaborated::Inline(statements)) => return Ok(statements),
            Ok(Elaborated::Node(kind)) => self.add_statement(stmt, kind),
            Err(error) => Err(error.at(stmt.expansion)),
        };
        if matches!(stmt.value, StmtKind::For { .. }) {
            self.for_loops.insert(stmt.id, built.clone());
        }
        built.map(|id| vec![id])
    }

    fn pragma<T>(&mut self, at: &Span<T>, pragma: &PragmaKind, placement: PragmaPlacement) {
        let result = self.pragmas.apply(&mut self.region, pragma, placement);
        self.report(at, result);
    }

    fn statement_shape(&mut self, stmt: &Stmt) -> Result<Elaborated, ResolveError> {
        self.types.resolve_region_type_arguments(stmt.id);
        let compound_start = self.compound_start;
        if !matches!(stmt.value, StmtKind::Pragma(_) | StmtKind::Comment(_)) {
            self.compound_start = false;
        }
        let gcc = self.types.flavor().is_gcc();
        let labels = match &stmt.value {
            StmtKind::Labeled { .. }
            | StmtKind::Attributed { .. }
            | StmtKind::Pragma(_)
            | StmtKind::Comment(_) => Vec::new(),
            StmtKind::SwitchLabel { .. } if gcc => Vec::new(),
            _ => std::mem::take(&mut self.context.labels),
        };
        match &stmt.value {
            StmtKind::StaticAssert(assertion) => {
                self.assertion(assertion);
                Ok(Elaborated::Inline(Vec::new()))
            }
            StmtKind::Decl(declaration) => {
                let group = self.declaration(stmt, declaration, false)?;
                Ok(Elaborated::Node(HirStmtKind::Declaration(group)))
            }
            StmtKind::Block(body) => Ok(Elaborated::Node(HirStmtKind::Compound(
                self.compound(body).finish()?,
            ))),
            StmtKind::NestedFunction(function) => {
                if !self.types.flavor().is_gcc() {
                    self.reject(stmt, "function definition is not allowed here");
                }
                let (body, header) = self.function(stmt.id, stmt.derive(()), false, function);
                Ok(Elaborated::Node(HirStmtKind::NestedFunction {
                    header: header?,
                    body,
                }))
            }
            StmtKind::If {
                condition,
                then_branch,
                else_branch,
            } => {
                let condition = self.condition(condition);
                let then_branch = self.body(then_branch);
                let else_branch = else_branch.as_ref().map(|branch| self.body(branch));
                Ok(Elaborated::Node(HirStmtKind::If {
                    condition: condition?,
                    then_branch: then_branch?,
                    else_branch: else_branch.transpose()?,
                }))
            }
            StmtKind::DoWhile { condition, body } => {
                let id = self.types.fresh_binding();
                let body = self.loop_body(id, labels, body);
                let condition = self.condition(condition);
                Ok(Elaborated::Node(HirStmtKind::DoWhile {
                    id,
                    body: body?,
                    condition: condition?,
                }))
            }
            StmtKind::While { condition, body } => {
                let id = self.types.fresh_binding();
                let condition = self.condition(condition);
                let body = self.loop_body(id, labels, body);
                Ok(Elaborated::Node(HirStmtKind::While {
                    id,
                    condition: condition?,
                    body: body?,
                }))
            }
            StmtKind::Switch { discriminant, body } => self
                .switch_statement(stmt, labels, discriminant, body)
                .map(Elaborated::Node),
            StmtKind::IfDeclaration {
                declaration,
                condition,
                then_branch,
                else_branch,
            } => {
                let region = self.region;
                let group = self.declaration(stmt, declaration, false)?;
                let condition = condition
                    .as_ref()
                    .map(|condition| self.condition(condition));
                let then_branch = self.body(then_branch);
                let else_branch = else_branch.as_ref().map(|branch| self.body(branch));
                self.region = region;
                let Some(condition) = condition else {
                    return Err(ResolveError::Unimplemented(
                        "selection statement declarations without a condition",
                    ));
                };
                let kind = HirStmtKind::If {
                    condition: condition?,
                    then_branch: then_branch?,
                    else_branch: else_branch.transpose()?,
                };
                self.selection_declaration(stmt, group, kind)
            }
            StmtKind::SwitchDeclaration {
                declaration,
                discriminant,
                body,
            } => {
                let region = self.region;
                let group = self.declaration(stmt, declaration, false)?;
                let switch = discriminant
                    .as_ref()
                    .map(|discriminant| self.switch_statement(stmt, labels, discriminant, body));
                self.region = region;
                let Some(switch) = switch else {
                    return Err(ResolveError::Unimplemented(
                        "selection statement declarations without a condition",
                    ));
                };
                self.selection_declaration(stmt, group, switch?)
            }
            StmtKind::For {
                init,
                condition,
                increment,
                body,
            } => {
                let id = self.types.fresh_binding();
                let init = init.as_ref().map_or(Ok(Vec::new()), |init| self.body(init));
                let condition = condition
                    .as_ref()
                    .map(|condition| self.condition(condition));
                let increment = increment.as_ref().map(|increment| {
                    let checked = self.checked_expression(increment);
                    self.built_expression(increment, checked, Vec::new())
                });
                let body = self.loop_body(id, labels, body);
                Ok(Elaborated::Node(HirStmtKind::For {
                    id,
                    init: init?,
                    condition: condition.transpose()?,
                    increment: increment.transpose()?,
                    body: body?,
                }))
            }
            StmtKind::SwitchLabel { label, body } => {
                let switch = self.context.switches.last().copied();
                if switch.is_none() {
                    self.reject(stmt, "case or default outside switch");
                } else if self
                    .context
                    .defer
                    .is_some_and(|entry| entry.switches == self.context.switches.len())
                {
                    self.reject(stmt, "cannot jump from switch statement to this case label");
                }
                let (start, end) = match label {
                    SwitchLabel::Case(value) => (
                        Some(self.case_value(stmt, switch, Slot::CaseStart, value)),
                        None,
                    ),
                    SwitchLabel::CaseRange { start, end } => (
                        Some(self.case_value(stmt, switch, Slot::CaseStart, start)),
                        Some(self.case_value(stmt, switch, Slot::CaseEnd, end)),
                    ),
                    SwitchLabel::Default => (None, None),
                };
                let body = self.body(body);
                let switch = switch
                    .ok_or(ResolveError::Internal("case or default outside switch"))?
                    .id;
                let body = body?;
                Ok(Elaborated::Node(match start {
                    None => HirStmtKind::Default { switch, body },
                    Some(start) => HirStmtKind::Case {
                        switch,
                        start: start?,
                        end: end.transpose()?,
                        body,
                    },
                }))
            }
            StmtKind::Break if self.context.break_targets.is_empty() => {
                self.reject(stmt, "break outside loop or switch");
                Err(ResolveError::Internal("break outside loop or switch"))
            }
            StmtKind::Continue if self.context.continue_targets.is_empty() => {
                self.reject(stmt, "continue outside loop");
                Err(ResolveError::Internal("continue outside loop"))
            }
            StmtKind::Break => {
                let breakables = self.context.break_targets.len();
                if !self.types.flavor().is_msvc()
                    && self
                        .context
                        .omp_loop
                        .as_ref()
                        .is_some_and(|range| range.contains(&breakables))
                {
                    self.reject(stmt, "break statement used with OpenMP for loop");
                }
                self.omp_exit(stmt, |entry| entry.breakables == breakables);
                self.finally_exit(stmt, |entry| entry.breakables == breakables);
                self.defer_exit(
                    stmt,
                    |entry| entry.breakables == breakables,
                    "cannot break out of a defer statement",
                );
                let target = self.context.break_targets[breakables - 1];
                Ok(Elaborated::Node(HirStmtKind::Break(target)))
            }
            StmtKind::Continue => {
                let loops = self.context.continue_targets.len();
                self.omp_exit(stmt, |entry| entry.loops == loops);
                self.finally_exit(stmt, |entry| entry.loops == loops);
                self.defer_exit(
                    stmt,
                    |entry| entry.loops == loops,
                    "cannot continue loop outside of enclosing defer statement",
                );
                let target = self.context.continue_targets[loops - 1];
                Ok(Elaborated::Node(HirStmtKind::Continue(target)))
            }
            StmtKind::Omp { directive, body } => {
                let omp = self.omp_region(stmt, directive, body)?;
                Ok(Elaborated::Node(HirStmtKind::Omp(Box::new(omp))))
            }
            StmtKind::Goto(label) => {
                self.context.seh_gotos.push(SehGoto {
                    at: stmt.derive(()),
                    label: label.value.clone(),
                    scopes: self.context.seh_scopes.clone(),
                });
                let binding = self
                    .types
                    .references
                    .get(&label.id)
                    .copied()
                    .ok_or(ResolveError::Internal("missing goto binding"))?;
                Ok(Elaborated::Node(HirStmtKind::Goto(binding)))
            }
            StmtKind::SehLeave => {
                let Some(&leave) = self.context.seh_leaves.last() else {
                    self.reject(stmt, "'__leave' statement not in __try block");
                    return Err(ResolveError::Internal(
                        "'__leave' statement not in __try block",
                    ));
                };
                let try_bodies = self.context.seh_leaves.len();
                self.finally_exit(stmt, |entry| entry.seh_try_bodies == try_bodies);
                self.defer_exit(
                    stmt,
                    |entry| entry.seh_try_bodies == try_bodies,
                    "cannot jump out of a defer statement",
                );
                Ok(Elaborated::Node(HirStmtKind::SehLeave(leave)))
            }
            StmtKind::Defer(body) => {
                let previous = self.context.defer.replace(self.exit_entry());
                self.context.seh_scopes.push(SehScope::defer(stmt.id));
                let body = self.body(body);
                self.context.seh_scopes.pop();
                self.context.defer = previous;
                Ok(Elaborated::Node(HirStmtKind::Defer(body?)))
            }
            StmtKind::SehTry { body, handler } => {
                let scope = |handler, finally| SehScope {
                    node: stmt.id,
                    handler,
                    finally,
                    openmp: false,
                    defer: false,
                };
                let leave = self.types.fresh_binding();
                self.context.seh_leaves.push(leave);
                self.context.seh_scopes.push(scope(false, false));
                let body = self.body(body);
                self.context.seh_scopes.pop();
                self.context.seh_leaves.pop();
                let handler = match handler {
                    SehHandler::Except { filter, body } => {
                        let enclosing = self.context.seh_except.replace(SehExceptScope::Filter);
                        let checked = self.checked_expression(filter);
                        if let Ok(ty) = self.types.operand_type(filter)
                            && !self.types.ctypes.is_integer(ty)
                        {
                            self.reject(filter, "filter expression has non-integral type");
                        }
                        let filter = self.built_expression(filter, checked, Vec::new());
                        self.context.seh_except = Some(SehExceptScope::Block);
                        self.context.seh_scopes.push(scope(true, false));
                        let body = self.body(body);
                        self.context.seh_scopes.pop();
                        self.context.seh_except = enclosing;
                        HirSehHandler::Except {
                            filter: filter?,
                            body: body?,
                        }
                    }
                    SehHandler::Finally(body) => {
                        let entry = self.exit_entry();
                        let enclosing = self.context.finally.replace(entry);
                        self.context.seh_scopes.push(scope(true, true));
                        let body = self.body(body);
                        self.context.seh_scopes.pop();
                        self.context.finally = enclosing;
                        HirSehHandler::Finally(body?)
                    }
                };
                Ok(Elaborated::Node(HirStmtKind::SehTry {
                    leave,
                    body: body?,
                    handler,
                }))
            }
            StmtKind::Attribute(attributes) => {
                if is_fallthrough(attributes) {
                    if !self.context.switches.is_empty() {
                        return Ok(Elaborated::Node(HirStmtKind::Fallthrough));
                    }
                    if !gcc {
                        self.reject(stmt, "fallthrough outside switch");
                    }
                }
                Ok(Elaborated::Node(HirStmtKind::Null))
            }
            StmtKind::Asm(asm) => Ok(Elaborated::Node(HirStmtKind::Asm(Box::new(
                self.asm(stmt, asm)?,
            )))),
            StmtKind::MsAsm(asm) => {
                let names = self.names;
                Ok(Elaborated::Node(HirStmtKind::MsAsm(Box::new(
                    self.types.ms_asm_node(names, asm)?,
                ))))
            }
            StmtKind::Attributed { attributes, body } => {
                if !self.types.flavor().is_gcc() && is_fallthrough(attributes) {
                    self.reject(stmt, "fallthrough attribute on a non-empty statement");
                }
                Ok(Elaborated::Inline(self.body(body)?))
            }
            StmtKind::Labeled { label, body } => {
                if !gcc {
                    self.context.labels.clear();
                }
                self.context.labels.push(label.value.clone());
                self.label_definition(label);
                let body = self.body(body);
                let binding = self
                    .names
                    .label_definitions
                    .get(&label.id)
                    .copied()
                    .ok_or(ResolveError::Internal("missing label binding"));
                Ok(Elaborated::Node(HirStmtKind::Label {
                    label: binding?,
                    name: label.value.clone(),
                    body: body?,
                }))
            }
            StmtKind::NamedBreak(label) => {
                let target = self.named_jump(stmt, label, false)?;
                Ok(Elaborated::Node(HirStmtKind::Break(target)))
            }
            StmtKind::NamedContinue(label) => {
                let target = self.named_jump(stmt, label, true)?;
                Ok(Elaborated::Node(HirStmtKind::Continue(target)))
            }
            StmtKind::Return(expr) => {
                self.omp_exit(stmt, |_| true);
                self.finally_exit(stmt, |_| true);
                self.defer_exit(stmt, |_| true, "cannot return from a defer statement");
                let checked = self.checked_expression(expr);
                let to = match self.context.returns {
                    Returns::Value(to) | Returns::Deduce(Some(to)) => Some(to),
                    Returns::Void => {
                        if let Ok(ty) = self.types.operand_type(expr)
                            && !self.types.ctypes.is_void(ty)
                            && !self.types.features().value_return_in_void
                        {
                            self.reject(stmt, "value return from void function");
                        }
                        None
                    }
                    Returns::Deduce(None) => {
                        let ty = self.types.operand_type(expr).ok();
                        if let Some(ty) = ty {
                            self.context.returns = Returns::Deduce(Some(ty));
                        }
                        ty
                    }
                    Returns::Unknown => None,
                };
                let steps = match to {
                    Some(to) => {
                        self.convert(expr, to, ConversionContext::Return);
                        self.recorded_conversion(expr, to, ConversionReason::Return)
                    }
                    None => Vec::new(),
                };
                let value = self.built_expression(expr, checked, steps)?;
                Ok(Elaborated::Node(HirStmtKind::Return(Some(value))))
            }
            StmtKind::ReturnVoid => {
                self.omp_exit(stmt, |_| true);
                self.finally_exit(stmt, |_| true);
                self.defer_exit(stmt, |_| true, "cannot return from a defer statement");
                let accepted = match self.types.flavor() {
                    CompilerFlavor::Msvc => true,
                    CompilerFlavor::Gcc => self.types.features().valueless_return_in_nonvoid,
                    _ => false,
                };
                if matches!(self.context.returns, Returns::Value(_)) && !accepted {
                    self.reject(stmt, "non-void function should return a value");
                }
                Ok(Elaborated::Node(HirStmtKind::Return(None)))
            }
            StmtKind::ComputedGoto(expr) => {
                let checked = self.checked_expression(expr);
                let mut steps = Vec::new();
                if let Ok(ty) = self.types.operand_type(expr)
                    && !self.types.ctypes.is_pointer(ty)
                {
                    if self.types.null_pointer_constant(expr) {
                        let to = self.types.void_pointer();
                        self.convert(expr, to, ConversionContext::Assign);
                        steps = self.recorded_conversion(expr, to, ConversionReason::Assign);
                    } else {
                        self.reject(stmt, "nonpointer computed goto");
                    }
                }
                let target = self.built_expression(expr, checked, steps)?;
                Ok(Elaborated::Node(HirStmtKind::ComputedGoto(target)))
            }
            StmtKind::Expr(expr) => {
                let checked = self.checked_expression(expr);
                let value = self.built_expression(expr, checked, Vec::new())?;
                Ok(Elaborated::Node(HirStmtKind::Expr(value)))
            }
            StmtKind::Null => Ok(Elaborated::Node(HirStmtKind::Null)),
            StmtKind::LocalLabelDecl(_) => Ok(Elaborated::Inline(Vec::new())),
            StmtKind::Pragma(pragma) => {
                let placement = if compound_start {
                    PragmaPlacement::CompoundStart
                } else {
                    PragmaPlacement::Misplaced
                };
                self.pragma(stmt, &pragma.kind, placement);
                Ok(Elaborated::Node(HirStmtKind::Pragma(
                    Box::new(pragma.kind.clone()),
                    placement,
                )))
            }
            StmtKind::Comment(comment) => {
                Ok(Elaborated::Node(HirStmtKind::Comment(comment.into())))
            }
        }
    }

    fn switch_statement(
        &mut self,
        stmt: &Stmt,
        labels: Vec<String>,
        discriminant: &crate::ast::Expr,
        body: &Stmt,
    ) -> Result<HirStmtKind, ResolveError> {
        let checked = self.checked_expression(discriminant);
        let mut promotion = None;
        if let Ok(ty) = self.types.operand_type(discriminant) {
            if self.types.ctypes.is_integer(ty) {
                promotion = self.types.switch_promotion(discriminant).ok();
            } else {
                self.reject(stmt, "noninteger switch discriminant");
            }
        }
        let discriminant = match promotion {
            Some(step) => self.built_expression(discriminant, checked, vec![step]),
            None => checked.and(Err(ResolveError::Internal(
                "noninteger switch discriminant",
            ))),
        };
        let id = self.types.fresh_binding();
        self.context.break_targets.push(id);
        self.context.switches.push(SwitchTarget {
            id,
            promoted: promotion.map(|step| step.to),
        });
        let body = self.named_target(id, labels, false, body);
        self.context.switches.pop();
        self.context.break_targets.pop();
        Ok(HirStmtKind::Switch {
            id,
            discriminant: discriminant?,
            body: body?,
        })
    }

    fn selection_declaration(
        &mut self,
        stmt: &Stmt,
        group: std::sync::Arc<super::hir::DeclGroup>,
        selection: HirStmtKind,
    ) -> Result<Elaborated, ResolveError> {
        let declaration = self.add_statement(stmt, HirStmtKind::Declaration(group))?;
        let selection = self.add_statement(stmt, selection)?;
        Ok(Elaborated::Node(HirStmtKind::Compound(vec![
            declaration,
            selection,
        ])))
    }

    fn exit_entry(&self) -> FinallyEntry {
        FinallyEntry {
            loops: self.context.continue_targets.len(),
            breakables: self.context.break_targets.len(),
            named_targets: self.context.named_targets.len(),
            switches: self.context.switches.len(),
            seh_try_bodies: self.context.seh_leaves.len(),
        }
    }

    fn defer_exit(
        &mut self,
        stmt: &Stmt,
        leaves: impl Fn(FinallyEntry) -> bool,
        message: &'static str,
    ) {
        if self.context.defer.is_some_and(leaves) {
            self.reject(stmt, message);
        }
    }

    fn omp_exit(&mut self, stmt: &Stmt, leaves: impl Fn(FinallyEntry) -> bool) {
        if self.context.omp_region.is_some_and(leaves) {
            self.reject(stmt, OMP_BRANCH);
        }
    }

    fn omp_region(
        &mut self,
        stmt: &Stmt,
        directive: &Span<OmpDirective>,
        body: &Stmt,
    ) -> Result<OmpStatement, ResolveError> {
        let mut listed = HashSet::new();
        let mut private = Vec::new();
        let mut num_threads = None;
        let mut condition = None;
        let mut schedule = None;
        let mut nowait = false;
        for clause in &directive.value.clauses {
            match &clause.value {
                OmpClause::DataSharing { sharing, variables } => {
                    for variable in variables {
                        self.omp_variable(*sharing, variable, &mut listed);
                        if *sharing != OmpDataSharing::Shared {
                            private.push(self.omp_private(variable, *sharing));
                        }
                    }
                }
                OmpClause::NumThreads(value) => {
                    self.expression(value);
                    let unsigned = self.types.ctypes.unsigned_int();
                    if let Ok(ty) = self.types.operand_type(value) {
                        if self.types.ctypes.is_integer(ty) {
                            self.convert(value, unsigned, ConversionContext::Cast);
                        } else {
                            self.reject(value, "`num_threads` expression must have integral type");
                        }
                    }
                    num_threads = Some(self.recorded_operand(value, unsigned));
                }
                OmpClause::If(value) => condition = Some(self.condition(value)),
                OmpClause::Schedule(clause) => {
                    let chunk = clause.chunk.as_ref().map(|chunk| self.omp_chunk(chunk));
                    schedule = Some((clause.kind, clause.modifier, chunk));
                }
                OmpClause::Collapse(value) => {
                    if self.types.flavor().is_msvc() {
                        self.types
                            .warn(Warning::Openmp, "OpenMP collapse clause ignored", value);
                    } else {
                        self.expression(value);
                    }
                }
                OmpClause::Nowait => nowait = true,
                OmpClause::Default(_) => {}
            }
        }
        let nest = omp_loop_nest(body, directive.value.associated_loops);
        for nested in &nest {
            let StmtKind::For { init, .. } = &nested.value else {
                continue;
            };
            if let Some((target, _)) = super::openmp::assigned_variable(init.as_deref())
                && let Some(copy) = self.types.references.get(&target.id).copied()
                && let Some(original) = self.names.openmp_iteration_copies.get(&copy)
                && let Some(ty) = self.types.entities.ty(original)
            {
                self.types.entities.declare(copy, ty, false);
            }
        }
        let default_none = directive
            .value
            .clauses
            .iter()
            .any(|clause| matches!(clause.value, OmpClause::Default(OmpDefault::None)));
        if default_none {
            let names = self.names;
            for reference in names
                .openmp_outer_references
                .get(&stmt.id)
                .into_iter()
                .flatten()
                .filter(|reference| !listed.contains(&reference.value))
            {
                let name = &names.bindings[reference.value.0 as usize].name;
                self.errors.push(error(
                    reference.provenance,
                    reference.expansion,
                    format!(
                        "variable `{name}` must have explicitly specified data-sharing attributes"
                    ),
                ));
            }
        }
        let entry = self.exit_entry();
        let enclosing = self.context.omp_region.replace(entry);
        let loop_breakables =
            (!nest.is_empty()).then(|| entry.breakables + 1..=entry.breakables + nest.len());
        let enclosing_loop = std::mem::replace(&mut self.context.omp_loop, loop_breakables);
        self.context.seh_scopes.push(SehScope::openmp(stmt.id));
        let built = self.body(body);
        self.context.seh_scopes.pop();
        self.context.omp_loop = enclosing_loop;
        self.context.omp_region = enclosing;
        let mut loops = Vec::new();
        let mut failed = None;
        for nested in &nest {
            let outer: Vec<BindingId> = loops
                .iter()
                .map(|canonical: &OmpCanonicalLoop| canonical.variable)
                .collect();
            match self.omp_canonical_loop(nested, &outer) {
                Ok(canonical) => loops.push(canonical),
                Err(error) => {
                    failed.get_or_insert(error);
                }
            }
        }
        let kind = directive.value.kind;
        let parallel = kind
            .is_parallel()
            .then(|| -> Result<OmpParallelClauses, ResolveError> {
                Ok(OmpParallelClauses {
                    num_threads: num_threads.transpose()?,
                    condition: condition.transpose()?,
                    outer: self
                        .names
                        .openmp_outer_references
                        .get(&stmt.id)
                        .into_iter()
                        .flatten()
                        .map(|reference| reference.value)
                        .collect(),
                })
            })
            .transpose()?;
        let mut private = private.into_iter().collect::<Result<Vec<_>, _>>()?;
        let parallel = match parallel {
            Some(clauses) if !kind.is_loop() => {
                return Ok(OmpStatement {
                    shape: OmpShape::Parallel(clauses),
                    private,
                    body: built?,
                });
            }
            parallel => parallel,
        };
        if nest.len() < directive.value.associated_loops {
            return Err(ResolveError::Unimplemented(
                "imperfectly nested OpenMP collapse loops",
            ));
        }
        if let Some(error) = failed {
            return Err(error);
        }
        let innermost = nest.last().ok_or(ResolveError::Internal(
            "OpenMP loop directive without a loop",
        ))?;
        let (id, body) = match self.hir_for(innermost)? {
            HirStmtKind::For { id, body, .. } => (id, body),
            _ => return Err(ResolveError::Internal("OpenMP loop nest is not a for loop")),
        };
        private.retain(|private| {
            !loops
                .iter()
                .any(|canonical| canonical.variable == private.copy)
        });
        let schedule = schedule
            .map(|(kind, modifier, chunk)| -> Result<_, ResolveError> {
                Ok(OmpScheduleClause {
                    kind,
                    modifier,
                    chunk: chunk.transpose()?,
                })
            })
            .transpose()?;
        let nest = OmpLoopNest {
            id,
            schedule,
            nowait,
            loops,
        };
        Ok(OmpStatement {
            shape: match parallel {
                Some(clauses) => OmpShape::ParallelFor(clauses, nest),
                None => OmpShape::For(nest),
            },
            private,
            body,
        })
    }

    fn hir_for(&self, statement: &Stmt) -> Result<HirStmtKind, ResolveError> {
        let id = self
            .for_loops
            .get(&statement.id)
            .ok_or(ResolveError::Internal(
                "OpenMP loop without a HIR statement",
            ))?
            .clone()?;
        Ok(self.types.hir[id].kind.clone())
    }

    fn recorded_operand(&mut self, expr: &Expr, to: QualType) -> Result<ExprId, ResolveError> {
        let steps = self.recorded_conversion(expr, to, ConversionReason::Explicit);
        self.types
            .operand_id(expr, steps)
            .map_err(|error| error.at(expr.expansion))
    }

    fn omp_chunk(&mut self, chunk: &Expr) -> Result<ExprId, ResolveError> {
        self.expression(chunk);
        let long = self.types.ctypes.long();
        if let Ok(ty) = self.types.operand_type(chunk) {
            if self.types.ctypes.is_integer(ty) {
                let target = self.types.fold_target();
                if self
                    .types
                    .constant_value(chunk)
                    .ok()
                    .and_then(|value| super::fold::integer_constant(&value, target))
                    .is_some_and(|value| value.sign() != Sign::Plus)
                {
                    self.types
                        .warn(Warning::Openmp, "chunk size value must be positive", chunk);
                }
                self.convert(chunk, long, ConversionContext::Cast);
            } else {
                self.reject(chunk, "chunk size expression must have integral type");
            }
        }
        self.recorded_operand(chunk, long)
    }

    fn omp_private(
        &mut self,
        variable: &Expr,
        sharing: OmpDataSharing,
    ) -> Result<OmpPrivateVariable, ResolveError> {
        let ExprKind::Identifier(name) = &variable.value else {
            return Err(ResolveError::Internal(
                "OpenMP clause variable is not a name",
            ));
        };
        let original = self
            .types
            .references
            .get(&variable.id)
            .copied()
            .ok_or_else(|| ResolveError::MissingExpressionBinding(name.clone()))?;
        let copy = *self
            .names
            .declarations
            .get(&variable.id)
            .ok_or(ResolveError::Internal("OpenMP private copy not declared"))?;
        let ty = self
            .types
            .entities
            .ty(&original)
            .ok_or(ResolveError::Internal(
                "OpenMP privatized variable has no type",
            ))?;
        Ok(OmpPrivateVariable {
            original,
            copy,
            name: name.clone(),
            ty,
            firstprivate: sharing == OmpDataSharing::Firstprivate,
        })
    }

    fn omp_canonical_loop(
        &mut self,
        statement: &Stmt,
        outer: &[BindingId],
    ) -> Result<OmpCanonicalLoop, ResolveError> {
        let references = &self.types.references;
        let declarations = &self.types.declarations;
        let canonical = super::openmp::canonical_loop(
            statement,
            |expr| references.get(&expr.id).copied(),
            |declarator| declarations.get(&declarator.id).copied(),
        );
        let canonical = match canonical {
            Ok(canonical) => canonical,
            Err(failure) => {
                let message = ResolveError::Rejected(failure.message).to_string();
                self.errors.push(match failure.expr {
                    Some(expr) => error(expr.provenance, expr.expansion, message),
                    None => error(failure.at.provenance, failure.at.expansion, message),
                });
                return Err(ResolveError::Internal(failure.message));
            }
        };
        if super::openmp::mentions(
            canonical.upper,
            &self.types.references,
            &[canonical.variable],
        ) {
            self.reject(
                canonical.upper,
                "condition expression refers to iteration variable",
            );
        }
        let ty = self
            .types
            .entities
            .ty(&canonical.variable)
            .ok_or(ResolveError::Internal(
                "OpenMP iteration variable has no type",
            ))?;
        let name = self.names.bindings[canonical.variable.0 as usize]
            .name
            .clone();
        if !self.types.ctypes.is_integer(ty) && !self.types.ctypes.is_pointer(ty) {
            self.errors.push(error(
                statement.provenance,
                statement.expansion,
                format!("invalid type for iteration variable `{name}`"),
            ));
            return Err(ResolveError::Internal(
                "invalid type for an OpenMP iteration variable",
            ));
        }
        let ty = self.types.ctypes.unqualified(ty);
        self.convert(canonical.lower, ty, ConversionContext::Cast);
        self.convert(canonical.upper, ty, ConversionContext::Cast);
        let step_type = super::openmp::step_type(self.types, ty);
        let mut integer_step = true;
        if let Some(step) = canonical.step {
            match self.types.operand_type(step) {
                Ok(step_ty) if self.types.ctypes.is_integer(step_ty) => {
                    self.convert(step, step_type, ConversionContext::Cast);
                }
                Ok(_) => {
                    integer_step = false;
                    if !self.types.flavor().is_msvc() {
                        self.reject(step, "invalid increment expression in OpenMP `for` loop");
                    }
                }
                Err(error) => return Err(error.at(step.expansion)),
            }
        }
        let bounds = [Some(canonical.lower), Some(canonical.upper), canonical.step];
        if bounds
            .into_iter()
            .flatten()
            .any(|expr| super::openmp::mentions(expr, &self.types.references, outer))
        {
            return Err(ResolveError::Unimplemented(
                "non-rectangular OpenMP loop nest",
            ));
        }
        if !integer_step {
            return Err(ResolveError::Unimplemented(
                "OpenMP loop step that is not an integer",
            ));
        }
        let HirStmtKind::For { init, .. } = self.hir_for(statement)? else {
            return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
        };
        let StmtKind::For { init: ast_init, .. } = &statement.value else {
            return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
        };
        let start = match ast_init.as_deref().map(|init| &init.value) {
            Some(StmtKind::Decl(_)) => OmpLoopStart::Declared(init),
            _ => OmpLoopStart::Assigned(self.recorded_operand(canonical.lower, ty)?),
        };
        Ok(OmpCanonicalLoop {
            site: Site::new(statement),
            variable: canonical.variable,
            name,
            ty,
            start,
            compare: canonical.compare,
            upper: self.recorded_operand(canonical.upper, ty)?,
            step: canonical
                .step
                .map(|step| self.recorded_operand(step, step_type))
                .transpose()?,
            step_type,
            decrement: canonical.decrement,
        })
    }

    fn omp_variable(
        &mut self,
        sharing: OmpDataSharing,
        variable: &Expr,
        listed: &mut HashSet<BindingId>,
    ) {
        let ExprKind::Identifier(name) = &variable.value else {
            return;
        };
        let Some(&original) = self.types.references.get(&variable.id) else {
            return;
        };
        let reject = |message: String| error(variable.provenance, variable.expansion, message);
        let kind = self
            .names
            .bindings
            .get(original.0 as usize)
            .map(|binding| binding.kind);
        if !matches!(kind, Some(BindingKind::Object | BindingKind::Parameter)) {
            let clause = sharing.spelling();
            self.errors.push(reject(format!(
                "`{name}` is not a variable in clause `{clause}`"
            )));
            return;
        }
        if !listed.insert(original) {
            self.errors.push(reject(format!(
                "`{name}` appears more than once in data-sharing clauses"
            )));
            return;
        }
        if sharing == OmpDataSharing::Shared {
            return;
        }
        let Some(ty) = self.types.entities.ty(&original) else {
            return;
        };
        let message = if sharing == OmpDataSharing::Private && self.types.ctypes.quals(ty).is_const
        {
            Some(format!(
                "const-qualified variable `{name}` cannot be private"
            ))
        } else if self.types.ctypes.is_void(ty) || self.types.is_incomplete_record(ty) {
            Some(format!(
                "variable `{name}` in a privatizing clause has incomplete type"
            ))
        } else if self.types.ctypes.is_variably_modified(ty) {
            Some(format!(
                "privatizing variable-length array `{name}` is not supported yet"
            ))
        } else {
            None
        };
        if let Some(message) = message {
            self.errors.push(reject(message));
        } else if let Some(&copy) = self.names.declarations.get(&variable.id) {
            self.types.entities.declare(copy, ty, false);
        }
    }

    fn finally_exit(&mut self, stmt: &Stmt, leaves: impl Fn(FinallyEntry) -> bool) {
        if self.context.finally.is_some_and(leaves) {
            self.jump_out_of_finally(stmt);
        }
    }

    fn jump_out_of_finally<T>(&mut self, stmt: &Span<T>) {
        self.types.warn(
            Warning::JumpSehFinally,
            "jump out of __finally block has undefined behavior",
            stmt,
        );
    }

    fn seh_goto_scopes(&mut self) {
        for goto in std::mem::take(&mut self.context.seh_gotos) {
            if let Some(target) = self.context.label_scopes.get(&goto.label).cloned() {
                self.seh_goto(&goto.at, &goto.scopes, &target);
            }
        }
    }

    fn seh_goto(&mut self, stmt: &Span<()>, current: &[SehScope], target: &[SehScope]) {
        let common = current
            .iter()
            .zip(target)
            .take_while(|(a, b)| a == b)
            .count();
        let leaves_finally = current[common..].iter().any(|scope| scope.finally);
        let enters_scope = common < target.len();
        let crosses_defer = current[common..]
            .iter()
            .chain(&target[common..])
            .any(|scope| scope.defer);
        if current[common..]
            .iter()
            .chain(&target[common..])
            .any(|scope| scope.openmp)
        {
            return self.reject(stmt, OMP_BRANCH);
        }
        if leaves_finally {
            self.jump_out_of_finally(stmt);
        }
        if enters_scope || crosses_defer {
            self.reject(stmt, "cannot jump from this goto statement to its label");
        }
    }

    fn loop_body(&mut self, id: BindingId, labels: Vec<String>, body: &Stmt) -> Built {
        self.context.continue_targets.push(id);
        self.context.break_targets.push(id);
        let body = self.named_target(id, labels, true, body);
        self.context.break_targets.pop();
        self.context.continue_targets.pop();
        body
    }

    fn named_target(
        &mut self,
        id: BindingId,
        labels: Vec<String>,
        is_loop: bool,
        body: &Stmt,
    ) -> Built {
        if labels.is_empty() {
            return self.body(body);
        }
        self.context.named_targets.push(NamedTarget {
            labels,
            id,
            is_loop,
        });
        let body = self.body(body);
        self.context.named_targets.pop();
        body
    }

    fn named_jump(
        &mut self,
        stmt: &Stmt,
        label: &Span<String>,
        is_continue: bool,
    ) -> Result<BindingId, ResolveError> {
        let position = self
            .context
            .named_targets
            .iter()
            .rposition(|target| target.labels.contains(&label.value));
        let target = position.map(|position| &self.context.named_targets[position]);
        let message = match target {
            Some(target) if !is_continue || target.is_loop => {
                let id = target.id;
                if let Some(position) = position {
                    self.omp_exit(stmt, |entry| position < entry.named_targets);
                    self.finally_exit(stmt, |entry| position < entry.named_targets);
                    self.defer_exit(
                        stmt,
                        |entry| position < entry.named_targets,
                        if is_continue {
                            "cannot continue loop outside of enclosing defer statement"
                        } else {
                            "cannot break out of a defer statement"
                        },
                    );
                }
                return Ok(id);
            }
            Some(_) => format!(
                "`continue` label `{}` names a switch, not a loop",
                label.value
            ),
            None if is_continue => {
                format!(
                    "`continue` label `{}` does not name an enclosing loop",
                    label.value
                )
            }
            None => format!(
                "`break` label `{}` does not name an enclosing loop or switch",
                label.value
            ),
        };
        self.errors
            .push(error(label.provenance, label.expansion, message));
        Err(ResolveError::Internal("unresolved named jump"))
    }

    fn asm(&mut self, stmt: &Stmt, asm: &GnuAsm) -> Result<AsmStatement, ResolveError> {
        let Some(operands) = &asm.operands else {
            return self.types.asm_node(asm, Vec::new());
        };
        let flavor = self.types.flavor();
        for (operand, output) in operands
            .outputs
            .iter()
            .map(|operand| (operand, true))
            .chain(operands.inputs.iter().map(|operand| (operand, false)))
        {
            self.expression(&operand.expr);
            let result = self.types.asm_operand_rule(operand, output);
            self.report(&operand.expr, result);
        }
        if !flavor.is_msvc() {
            if let Some((loc, message)) = asm_operand_error(operands, flavor) {
                self.errors.push(error(stmt.provenance, loc, message));
            } else if let Some(output) = operands.outputs.iter().find(|output| {
                self.types
                    .typed(&output.expr)
                    .is_ok_and(|typed| !typed.lvalue)
            }) {
                if flavor.is_gcc() {
                    self.reject(stmt, "lvalue required in 'asm' statement");
                } else {
                    self.reject(&output.expr, "invalid lvalue in asm output");
                }
            }
            let mut operand_names = HashSet::new();
            for label in &operands.labels {
                if !operand_names.insert(label.value.as_str()) {
                    self.errors.push(error(
                        label.provenance,
                        label.expansion,
                        format!("duplicate use of asm operand name \"{}\"", label.value),
                    ));
                }
            }
        }
        let labels: Vec<_> = operands
            .labels
            .iter()
            .map(|label| (label.clone(), self.types.references.get(&label.id).copied()))
            .collect();
        let bindings = labels
            .iter()
            .map(|(_, binding)| binding.ok_or(ResolveError::Internal("missing asm label binding")))
            .collect::<Result<Vec<_>, _>>();
        if !flavor.is_msvc() && !labels.is_empty() {
            self.context.asm_gotos.push(AsmGoto {
                at: stmt.derive(()),
                scope: self.context.statement_expressions.clone(),
                labels,
            });
        }
        self.types.asm_node(asm, bindings?)
    }

    fn asm_goto_scopes(&mut self) {
        for goto in std::mem::take(&mut self.context.asm_gotos) {
            let mut invalid_jump_scope = false;
            for (label, binding) in &goto.labels {
                match binding.and_then(|binding| self.context.asm_label_scopes.get(&binding)) {
                    None => self.errors.push(error(
                        label.provenance,
                        label.expansion,
                        format!("use of undeclared label '{}'", label.value),
                    )),
                    Some(scope) if !goto.scope.starts_with(scope) => invalid_jump_scope = true,
                    Some(_) => {}
                }
            }
            if invalid_jump_scope {
                self.errors.push(error(
                    goto.at.provenance,
                    goto.at.expansion,
                    "cannot jump from this asm goto statement to one of its possible targets",
                ));
            }
        }
    }

    fn condition(&mut self, condition: &Expr) -> Result<ExprId, ResolveError> {
        let checked = self.checked_condition(condition);
        self.built_expression(condition, checked, Vec::new())
    }

    fn checked_condition(&mut self, condition: &Expr) -> Result<(), ResolveError> {
        let checked = self.checked_expression(condition);
        if let Ok(ty) = self.types.operand_type(condition)
            && !self.types.ctypes.is_scalar(ty)
        {
            self.reject(condition, "non-scalar condition");
        }
        checked
    }

    fn case_value(
        &mut self,
        label: &Stmt,
        switch: Option<SwitchTarget>,
        slot: Slot,
        value: &Expr,
    ) -> Result<ExprId, ResolveError> {
        let checked = self.checked_expression(value);
        if self
            .types
            .folded_integer(value)
            .is_err_and(|error| error.is_rejection())
        {
            self.reject(label, "nonconstant case expression");
        }
        let promoted = switch
            .and_then(|switch| switch.promoted)
            .ok_or(ResolveError::Internal("case value without a switch type"));
        let steps = promoted.and_then(|to| self.types.case_steps(label, slot, value, to));
        if let Err(error) = &steps {
            self.report(label, Err::<(), _>(error.clone()));
        }
        self.built_expression(value, checked, steps?)
    }

    fn reject_with<T>(&mut self, at: &Span<T>, rejection: ResolveError) {
        if rejection.is_rejection() {
            self.errors
                .push(error(at.provenance, at.expansion, rejection.to_string()));
        }
    }

    fn reject<T>(&mut self, at: &Span<T>, reason: &'static str) {
        self.errors.push(error(
            at.provenance,
            at.expansion,
            ResolveError::Rejected(reason).to_string(),
        ));
    }

    fn initializer(&mut self, initializer: &Initializer) {
        match initializer {
            Initializer::Expr(expr) => self.expression(expr),
            Initializer::List(items) => {
                for item in items {
                    self.initializer(&item.value);
                }
            }
        }
    }

    fn complex_division(&mut self, expr: &Expr, left: &Expr, right: &Expr) {
        if self.region.complex_range != ComplexMethod::Promoted {
            return;
        }
        let format = |checker: &mut Self, operand: &Expr| {
            let typed = checker.types.typed(operand).ok()?;
            match checker.types.ir_type(typed.c).numeric_domain() {
                Some((NumericType::Float(format), domain)) => {
                    Some((format, domain != NumericDomain::Real))
                }
                Some((NumericType::Integer { .. }, _)) | None => None,
            }
        };
        let (Some((left, _)), Some((right, true))) = (format(self, left), format(self, right))
        else {
            return;
        };
        let target = self.types.target_info();
        let promotable =
            |format| format == FloatType::F16 || promoted_complex_format(target, format).is_some();
        if promotable(left) && promotable(right) {
            return;
        }
        if let Some(item) = self.item {
            self.unpromoted_division
                .get_or_insert_with(|| (item, expr.derive(())));
            self.unpromoted_divisions += 1;
        }
    }

    fn comparison_warning(&mut self, expr: &Expr, left: &Expr, right: &Expr) {
        let (Ok(lc), Ok(rc)) = (
            self.types.operand_type(left),
            self.types.operand_type(right),
        ) else {
            return;
        };
        if self.types.ctypes.is_nullptr(lc) || self.types.ctypes.is_nullptr(rc) {
            return;
        }
        match (
            self.types.ctypes.is_pointer(lc),
            self.types.ctypes.is_pointer(rc),
        ) {
            (true, true) => {
                if self.types.ctypes.is_void(lc) || self.types.ctypes.is_void(rc) {
                    return;
                }
                if self
                    .types
                    .ctypes
                    .merge_pointer(lc, rc, super::PointerMerge::EXACT)
                    .is_none()
                {
                    self.types.warn(
                        Warning::CompareDistinctPointerTypes,
                        "comparison of distinct pointer types",
                        expr,
                    );
                }
            }
            (true, false) | (false, true) => {
                let (other, oc) = if self.types.ctypes.is_pointer(lc) {
                    (right, rc)
                } else {
                    (left, lc)
                };
                if !(self.types.ctypes.is_integer(oc) && self.types.integer_constant_zero(other)) {
                    self.types.warn(
                        Warning::PointerIntegerCompare,
                        "comparison between pointer and integer",
                        expr,
                    );
                }
            }
            (false, false) => {}
        }
    }

    fn discarded_assert(&mut self, node: NodeId) {
        let names = self.names;
        let Some(condition) = names
            .discarded_asserts
            .get(&node)
            .and_then(|assert| assert.condition.as_ref())
        else {
            return;
        };
        let errors = self.errors.len();
        let diagnostics = self.types.diagnostics.len();
        let division = self.unpromoted_division.clone();
        let divisions = self.unpromoted_divisions;
        let _ = self.checked_condition(condition);
        let rejected = self.errors.len() != errors
            || self.types.diagnostics[diagnostics..]
                .iter()
                .any(|diagnostic| diagnostic.severity == Severity::Error);
        self.errors.truncate(errors);
        self.types.diagnostics.truncate(diagnostics);
        self.unpromoted_division = division;
        self.unpromoted_divisions = divisions;
        if !rejected {
            self.types.checked_discarded_asserts.insert(node);
        }
    }

    fn expression(&mut self, expr: &Expr) {
        let _ = self.checked_expression(expr);
    }

    fn checked_expression(&mut self, expr: &Expr) -> Result<(), ResolveError> {
        self.discarded_assert(expr.id);
        self.subexpressions(expr);
        self.types.rejected_at = None;
        let typed = self.types.typed(expr);
        if let Err(rejection) = &typed
            && rejection.is_rejection()
            && let Some(at) = self.types.rejected_at.take()
            && self.rejected.insert(at.id)
        {
            self.errors
                .push(error(at.provenance, at.expansion, rejection.to_string()));
        }
        if constexpr_literal_root(expr)
            && let Ok(c) = self.types.expression_type(expr)
            && self.types.ctypes.element(c).is_none()
            && let Ok(value) = self.types.constant_value(expr)
        {
            self.types.constexpr_values.insert(expr.id, value);
        }
        if matches!(expr.value, ExprKind::Call { .. }) {
            self.call_without_prototype(expr);
        }
        typed.map(|_| ())
    }

    fn call_without_prototype(&mut self, expr: &Expr) {
        let Some(mut id) = self.types.recorded_expr(expr.id) else {
            return;
        };
        if let HirKind::LibraryAssert { expansion, .. }
        | HirKind::DiscardedAssert { expansion, .. }
        | HirKind::LibraryCall { expansion, .. } = self.types.hir[id].kind
        {
            id = expansion;
        }
        let HirKind::Call {
            callee,
            ref arguments,
            signature,
        } = self.types.hir[id].kind
        else {
            return;
        };
        if arguments.is_empty() {
            return;
        }
        let name = match callee {
            super::hir::Callee::Direct(binding) => {
                if self.names.implicit_functions.contains(&binding) {
                    return;
                }
                self.names
                    .bindings
                    .get(binding.0 as usize)
                    .map(|binding| binding.value.name.clone())
            }
            super::hir::Callee::Indirect(_) => None,
        };
        let Some((_, params, _, false)) = self.types.ctypes.function_parts(signature) else {
            return;
        };
        if !params.is_empty() {
            return;
        }
        let target = match name {
            Some(name) => format!("'{name}'"),
            None => "a function".to_owned(),
        };
        let message = format!(
            "passing arguments to {target} without a prototype is deprecated in all versions of C and is not supported in C23"
        );
        self.types
            .warn(Warning::DeprecatedNonPrototype, &message, expr);
    }

    fn prototype_conflict(
        &mut self,
        binding: BindingId,
        ty: QualType,
        at: &Span<()>,
        definition: bool,
    ) {
        let Some((_, params, _, prototyped)) = self.types.ctypes.function_parts(ty) else {
            return;
        };
        let parameterized = !params.is_empty();
        let unprototyped = !definition && !prototyped && !parameterized;
        if parameterized && let Some(previous) = self.unprototyped_declarations.get(&binding) {
            let subsequent = if definition {
                "definition"
            } else {
                "declaration"
            };
            let message = format!(
                "a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent {subsequent}"
            );
            let previous = previous.clone();
            self.types
                .warn(Warning::DeprecatedNonPrototype, &message, &previous);
        }
        if unprototyped {
            self.unprototyped_declarations.insert(binding, at.clone());
        } else {
            self.unprototyped_declarations.remove(&binding);
        }
    }

    fn built_expression(
        &mut self,
        expr: &Expr,
        checked: Result<(), ResolveError>,
        steps: Vec<Step>,
    ) -> Result<ExprId, ResolveError> {
        checked
            .and_then(|()| self.types.operand_id(expr, steps))
            .map_err(|error| error.at(expr.expansion))
    }

    fn recorded_conversion(
        &self,
        expr: &Expr,
        to: QualType,
        reason: ConversionReason,
    ) -> Vec<Step> {
        self.types
            .conversions
            .get(&expr.id)
            .map(|conversion| Step {
                kind: StepKind::Cast(conversion.kind),
                to,
                reason,
            })
            .into_iter()
            .collect()
    }

    fn subexpressions(&mut self, expr: &Expr) {
        match &expr.value {
            ExprKind::StatementExpression(body) => self.statement_expression(expr, body),
            ExprKind::Block(block) => self.block_literal(expr, block),
            ExprKind::Cast { ty, value }
            | ExprKind::BitCast { ty, value }
            | ExprKind::ConvertVector { ty, value } => {
                self.type_name(ty);
                self.expression(value);
            }
            ExprKind::VaArg { list, ty } => {
                self.expression(list);
                self.type_name(ty);
            }
            ExprKind::SizeOfType { ty }
            | ExprKind::AlignOf { ty, .. }
            | ExprKind::CountOfType { ty }
            | ExprKind::MaxOf { ty }
            | ExprKind::MinOf { ty } => self.type_name(ty),
            ExprKind::OffsetOf { ty, member } => {
                self.type_name(ty);
                self.expression(member);
            }
            ExprKind::TypesCompatible { left_ty, right_ty } => {
                self.type_name(left_ty);
                self.type_name(right_ty);
            }
            ExprKind::Unary {
                op: UnaryOp::PreIncrement | UnaryOp::PreDecrement,
                operand,
            }
            | ExprKind::Postfix { operand, .. } => {
                self.captured_write(operand);
                self.expression(operand);
                self.warn_cast_lvalue(operand);
            }
            ExprKind::Paren(expr)
            | ExprKind::Unary { operand: expr, .. }
            | ExprKind::SizeOfExpr(expr)
            | ExprKind::AlignOfExpr(expr, _)
            | ExprKind::CountOfExpr(expr)
            | ExprKind::Member { base: expr, .. } => self.expression(expr),
            ExprKind::Assign { op, target, value } => {
                let target_expr = target;
                self.captured_write(target);
                self.expression(target);
                self.warn_cast_lvalue(target);
                self.expression(value);
                if *op == AssignOp::DivAssign {
                    self.complex_division(expr, target, value);
                }
                if *op != AssignOp::Assign
                    && let Ok(target) = self.types.typed(target)
                    && target.lvalue
                    && let Ok(from) = self.types.operand_type(value)
                {
                    let updated = self.types.ctypes.unqualified(target.c);
                    if let Ok(conversion) =
                        self.types
                            .compound_conversion(*op, target_expr, from, updated)
                        && let Some((warning, message)) = conversion.warning
                    {
                        self.types.warn(warning, message, expr);
                    }
                }
            }
            ExprKind::Binary {
                op:
                    BinaryOp::Equal
                    | BinaryOp::NotEqual
                    | BinaryOp::Less
                    | BinaryOp::LessEqual
                    | BinaryOp::Greater
                    | BinaryOp::GreaterEqual,
                left,
                right,
            } => {
                self.expression(left);
                self.expression(right);
                self.comparison_warning(expr, left, right);
            }
            ExprKind::Binary { op, left, right } => {
                self.expression(left);
                self.expression(right);
                if *op == BinaryOp::Div {
                    self.complex_division(expr, left, right);
                }
            }
            ExprKind::Comma { left, right }
            | ExprKind::Index {
                base: left,
                index: right,
            } => {
                self.expression(left);
                self.expression(right);
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                self.expression(condition);
                if let Some(expr) = then_value {
                    self.expression(expr);
                }
                self.expression(else_value);
                let then_value: &Expr = match then_value {
                    Some(then_value) => then_value,
                    None => condition,
                };
                if let (Ok(left), Ok(right)) = (
                    self.types.operand_type(then_value),
                    self.types.operand_type(else_value),
                ) && self.types.ctypes.is_pointer(left)
                    && self.types.ctypes.is_pointer(right)
                    && let Ok((_, Some(warning))) = self
                        .types
                        .conditional_pointers(then_value, left, else_value, right)
                {
                    self.types.warn(
                        warning,
                        "pointer type mismatch in conditional expression",
                        expr,
                    );
                }
            }
            ExprKind::Call { callee, arguments } => {
                if let Some(&id) = self.types.references.get(&callee.id)
                    && let Some(index) = self
                        .undiagnosed_implicit_functions
                        .iter()
                        .position(|&implicit| implicit == id)
                {
                    self.undiagnosed_implicit_functions.remove(index);
                    self.implicit_function(id);
                }
                if !self.types.unbound_builtin_name(callee) {
                    self.expression(callee);
                }
                for argument in arguments {
                    self.expression(argument);
                }
                self.seh_builtin_scope(callee);
            }
            ExprKind::CompoundLiteral { ty, initializer } => {
                self.type_name(ty);
                let global = !self.in_function;
                let specifiers = &ty.specifiers;
                let storage = if specifiers.is_thread_local {
                    crate::ir::StorageDuration::Thread
                } else if global || specifiers.storage == StorageClass::Static {
                    crate::ir::StorageDuration::Static
                } else {
                    crate::ir::StorageDuration::Automatic
                };
                if global && specifiers.storage == StorageClass::Register {
                    self.reject(expr, "register compound literal at file scope");
                }
                if specifiers.is_thread_local
                    && ((!global && specifiers.storage != StorageClass::Static)
                        || specifiers.storage == StorageClass::Register
                        || specifiers.is_constexpr)
                {
                    self.reject(
                        expr,
                        "invalid storage-class combination for thread-local compound literal",
                    );
                }
                for item in initializer {
                    self.initializer(&item.value);
                }
                if let Ok(literal) = self.types.typed(expr) {
                    let alignas = specifiers.attributes.iter().filter(|attribute| {
                        matches!(attribute.value, crate::ast::Attribute::AlignAs(_))
                    });
                    let alignment = super::types::requested_alignment(self.types, alignas);
                    let alignment = alignment.unwrap_or_else(|error| {
                        self.report(expr, Err(error));
                        None
                    });
                    if specifiers.is_constexpr && !self.constexpr_literal_type(literal.c) {
                        self.reject(expr, "constexpr compound literal has volatile, atomic, or restrict-qualified type");
                    }
                    if self.variable_array(literal.c) {
                        self.reject(expr, "compound literal has variable length array type");
                    } else {
                        let result = self.types.complete_compound_literal(
                            expr,
                            literal.c,
                            InitializerSource::CompoundLiteral(initializer),
                            storage,
                            specifiers.storage == StorageClass::Register,
                            alignment,
                        );
                        self.element(expr, result);
                        if specifiers.is_constexpr
                            || storage != crate::ir::StorageDuration::Automatic
                        {
                            for item in initializer {
                                self.constant_literal_initializer(
                                    &item.value,
                                    specifiers.is_constexpr,
                                );
                            }
                        }
                    }
                }
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                match controlling {
                    GenericControl::Expr(expr) => self.expression(expr),
                    GenericControl::Type { ty } => self.type_name(ty),
                }
                for association in associations {
                    match association {
                        GenericAssociation::Type { ty, value } => {
                            self.type_name(ty);
                            self.expression(value);
                        }
                        GenericAssociation::Default(value) => self.expression(value),
                    }
                }
            }
            ExprKind::StaticAssert(assertion) => self.assertion(assertion),
            _ => {}
        }
    }

    fn convert(&mut self, expr: &Expr, to: QualType, context: ConversionContext) {
        if let Ok(from) = self.types.operand_type(expr) {
            self.convert_at(expr, expr, from, to, context);
        }
    }

    fn convert_at(
        &mut self,
        at: &Expr,
        expr: &Expr,
        from: QualType,
        to: QualType,
        context: ConversionContext,
    ) {
        if let Err(reason) = self.types.record_conversion(expr, from, to, context) {
            self.errors
                .push(error(at.provenance, at.expansion, reason.to_string()));
        }
    }

    fn warn_cast_lvalue(&mut self, target: &Expr) {
        if !self.types.features().ms_extensions {
            return;
        }
        let mut cast = target;
        while let ExprKind::Paren(inner) = &cast.value {
            cast = inner;
        }
        if matches!(cast.value, ExprKind::Cast { .. })
            && self.types.typed(cast).is_ok_and(|typed| typed.lvalue)
        {
            self.types.warn(
                Warning::CastLvalue,
                "nonstandard extension used: cast on lvalue",
                cast,
            );
        }
    }

    fn seh_builtin_scope(&mut self, callee: &Expr) {
        let ExprKind::Identifier(name) = &callee.value else {
            return;
        };
        if !self.types.features().microsoft_extensions {
            return;
        }
        let in_except = self.context.seh_except.is_some();
        let in_filter = self.context.seh_except == Some(SehExceptScope::Filter);
        let (allowed, rejection) = match name.as_str() {
            "_exception_code" => (
                in_except,
                "'_exception_code' only allowed in __except block or filter expression",
            ),
            "__exception_code" => (
                in_except,
                "'__exception_code' only allowed in __except block or filter expression",
            ),
            "_exception_info" => (
                in_filter,
                "'_exception_info' only allowed in __except filter expression",
            ),
            "__exception_info" => (
                in_filter,
                "'__exception_info' only allowed in __except filter expression",
            ),
            _ => return,
        };
        if !allowed {
            self.reject(callee, rejection);
        }
    }

    fn declarator(&mut self, declarator: &Declarator) {
        match declarator {
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. } => self.declarator(inner),
            Declarator::Array { inner, size, .. } => {
                self.declarator(inner);
                if let ArraySize::Expression(size) = size {
                    self.expression(size);
                    if let Err(rejection) = self.types.record_extent(size) {
                        self.reject_with(size, rejection);
                    }
                }
            }
            Declarator::Function { inner, parameters } => {
                self.declarator(inner);
                let enclosing_scope = std::mem::replace(&mut self.in_function, true);
                for parameter in parameters.parameters() {
                    self.specifier(&parameter.specifiers.ty);
                    self.declarator(&parameter.declarator);
                }
                self.in_function = enclosing_scope;
            }
            Declarator::Abstract | Declarator::Name(_) => {}
        }
    }

    fn specifier(&mut self, ty: &TypeSpecifier) {
        match ty {
            TypeSpecifier::TypeOf(TypeOfOperand::Expression(operand))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(operand)) => {
                self.expression(operand);
                let result = self.types.typeof_expression(operand).map(drop);
                self.report(operand, result);
            }
            TypeSpecifier::TypeOf(TypeOfOperand::Type(operand))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(operand)) => self.type_name(operand),
            _ => {}
        }
    }

    fn type_name(&mut self, ty: &TypeName) {
        self.specifier(&ty.specifiers.ty);
        self.declarator(&ty.declarator);
        self.tag(&ty.specifiers.ty);
        let _ = self.types.resolve_type_name(ty);
        if !self.types.flavor().is_gcc() {
            for attribute in &ty.specifiers.attributes {
                if matches!(attribute.value, Attribute::Aligned(_)) {
                    self.types.warn(
                        Warning::IgnoredAttributes,
                        "'aligned' attribute ignored when parsing type",
                        attribute,
                    );
                }
            }
        }
    }
}

struct InvalidConstantArithmetic<'a, 'r> {
    types: &'a mut Elaborator<'r>,
    flavor: crate::compiler_args::CompilerFlavor,
}

impl Visitor for InvalidConstantArithmetic<'_, '_> {
    type Error = (Expr, &'static str);

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Self::Error> {
        match &expr.value {
            ExprKind::Binary {
                op: BinaryOp::Div | BinaryOp::Rem,
                right,
                ..
            } if self.flavor != crate::compiler_args::CompilerFlavor::Msvc
                && self
                    .types
                    .constant_integer(right)
                    .is_ok_and(|value| value == 0.into()) =>
            {
                Err((expr.clone(), "division by zero"))
            }
            ExprKind::Binary {
                op: BinaryOp::ShiftLeft,
                left,
                right,
                ..
            } if self.flavor == crate::compiler_args::CompilerFlavor::Gcc
                && self
                    .types
                    .constant_integer(right)
                    .is_ok_and(|value| value.sign() == Sign::Minus)
                && self
                    .types
                    .constant_integer(left)
                    .is_ok_and(|value| value.sign() != Sign::NoSign) =>
            {
                Err((expr.clone(), "negative shift count"))
            }
            ExprKind::Binary {
                op: BinaryOp::And | BinaryOp::Or,
                left,
                right,
            } => {
                self.visit_expr(left)?;
                let truth = self
                    .types
                    .constant_integer(left)
                    .ok()
                    .map(|value| value.sign() != Sign::NoSign);
                if truth
                    != Some(matches!(
                        expr.value,
                        ExprKind::Binary {
                            op: BinaryOp::Or,
                            ..
                        }
                    ))
                {
                    self.visit_expr(right)?;
                }
                Ok(())
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                self.visit_expr(condition)?;
                match self
                    .types
                    .constant_integer(condition)
                    .ok()
                    .map(|value| value.sign() != Sign::NoSign)
                {
                    Some(true) => {
                        if let Some(value) = then_value {
                            self.visit_expr(value)?;
                        }
                    }
                    Some(false) => self.visit_expr(else_value)?,
                    None => {
                        if let Some(value) = then_value {
                            self.visit_expr(value)?;
                        }
                        self.visit_expr(else_value)?;
                    }
                }
                Ok(())
            }
            ExprKind::SizeOfExpr(_) | ExprKind::AlignOfExpr(..) | ExprKind::CountOfExpr(_) => {
                Ok(())
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                if let Ok(selected) = self.types.generic_selection(controlling, associations) {
                    self.visit_expr(selected)?;
                }
                Ok(())
            }
            ExprKind::Binary { left, right, .. } => {
                self.operand(left)?;
                self.operand(right)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Unary {
                op: UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot,
                operand,
            } => {
                self.operand(operand)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Index { index, .. } => {
                self.operand(index)?;
                visit::walk_expr(self, expr)
            }
            ExprKind::Cast { value, .. } => {
                self.operand(value)?;
                visit::walk_expr(self, expr)
            }
            _ => visit::walk_expr(self, expr),
        }
    }
}

impl InvalidConstantArithmetic<'_, '_> {
    fn operand(&mut self, expr: &Expr) -> Result<(), (Expr, &'static str)> {
        let mut inner = expr;
        while let ExprKind::Paren(value) | ExprKind::Cast { value, .. } = &inner.value {
            inner = value;
        }
        if matches!(inner.value, ExprKind::Identifier(_))
            && self.types.references.contains_key(&inner.id)
            && self.types.constant_value(inner).is_err()
            && self.types.expression_type(inner).is_ok_and(|c| {
                !self.types.ctypes.is_function(c)
                    && self.types.ctypes.element(c).is_none()
                    && !self.types.ctypes.quals(c).is_const
            })
        {
            return Err((inner.clone(), "reads a variable"));
        }
        Ok(())
    }
}

// Fold evaluates executed IR only, so enforce the supported ICE syntax separately.
#[derive(Clone, Copy)]
enum Shape<'e> {
    Constant,
    Skip,
    NotConstant(&'e Expr),
}

impl<'e> Shape<'e> {
    fn and(self, other: Self) -> Self {
        match (self, other) {
            (Shape::NotConstant(expr), _) | (_, Shape::NotConstant(expr)) => {
                Shape::NotConstant(expr)
            }
            (Shape::Constant, Shape::Constant) => Shape::Constant,
            _ => Shape::Skip,
        }
    }

    fn opaque(self) -> Self {
        self.and(Shape::Skip)
    }

    fn unevaluated(self) -> Self {
        match self {
            Shape::NotConstant(_) => Shape::Skip,
            shape => shape,
        }
    }

    fn is_constant(self) -> bool {
        matches!(self, Shape::Constant)
    }
}

fn evaluated_shape<'e>(types: &mut Elaborator<'_>, expr: &'e Expr, evaluated: bool) -> Shape<'e> {
    let shape = ice_shape(types, expr);
    if evaluated {
        shape
    } else {
        shape.unevaluated()
    }
}

fn constant_truth(types: &mut Elaborator<'_>, expr: &Expr, shape: Shape) -> Option<bool> {
    if !shape.is_constant() {
        return None;
    }
    types
        .constant_integer(expr)
        .ok()
        .map(|value| value.sign() != Sign::NoSign)
}

fn call_shape<'e>(expr: &'e Expr, callee: &Expr, arguments: &'e [Expr]) -> Shape<'e> {
    if super::expression::constant_p_operand(callee, arguments).is_some()
        || super::builtins::BitBuiltin::of_call(callee, arguments).is_some()
        || super::builtins::ConstantBuiltin::of_call(callee, arguments).is_some()
        || matches!(&callee.value, ExprKind::Identifier(name) if super::builtins::mask_register_builtin(name).is_some())
    {
        return Shape::Constant;
    }
    if super::expression::choose_expr_operands(callee, arguments).is_some() {
        return Shape::Skip;
    }
    let mut callee = callee;
    while let ExprKind::Paren(inner) = &callee.value {
        callee = inner;
    }
    match &callee.value {
        ExprKind::Identifier(name)
            if matches!(
                name.as_str(),
                "__builtin_add_overflow_p"
                    | "__builtin_sub_overflow_p"
                    | "__builtin_mul_overflow_p"
            ) =>
        {
            Shape::Constant
        }
        ExprKind::Identifier(name) if super::builtins::is_foldable_builtin(name) => Shape::Skip,
        _ => Shape::NotConstant(expr),
    }
}

pub(super) fn static_assertion_error(
    types: &mut Elaborator<'_>,
    assertion: &StaticAssert,
) -> Option<SemaError> {
    let condition = &assertion.condition;
    match ice_shape(types, condition) {
        Shape::Constant => {}
        Shape::Skip => return None,
        Shape::NotConstant(call) => {
            return Some(error(
                call.provenance,
                call.expansion,
                "static assertion requires an integer constant expression: call to a function that cannot be constant folded",
            ));
        }
    }
    let target = types.fold_target();
    let result = types
        .constant_value(condition)
        .and_then(|value| match value.ty {
            Type::Bool | Type::Numeric(NumericType::Integer { .. }) => {
                super::fold::integer_constant(&value, target).ok_or(ResolveError::Rejected(
                    "nonconstant or undefined integer expression",
                ))
            }
            _ => Err(ResolveError::Rejected("non-integer constant expression")),
        })
        .map_err(|error| error.to_string());
    let message = match result {
        Ok(value) if value.sign() != Sign::NoSign => return None,
        Ok(_) => assertion.message.as_ref().map_or_else(
            || "static assertion failed".to_owned(),
            |message| format!("static assertion failed: {message}"),
        ),
        Err(reason) => {
            format!("static assertion requires an integer constant expression: {reason}")
        }
    };
    Some(error(condition.provenance, condition.expansion, message))
}

fn constexpr_literal_root(expr: &Expr) -> bool {
    match &expr.value {
        ExprKind::Paren(inner) => constexpr_literal_root(inner),
        ExprKind::Member {
            base, arrow: false, ..
        } => constexpr_literal_root(base),
        ExprKind::CompoundLiteral { ty, .. } => ty.specifiers.is_constexpr,
        _ => false,
    }
}

fn literal_initializer_constant(types: &mut Elaborator<'_>, expr: &Expr, constexpr: bool) -> bool {
    if types.constant_value(expr).is_ok() {
        return true;
    }
    match &expr.value {
        ExprKind::Paren(inner) | ExprKind::Cast { value: inner, .. } => {
            literal_initializer_constant(types, inner, constexpr)
        }
        ExprKind::StringLiteral(_) => true,
        ExprKind::Call { callee, arguments } => {
            !matches!(call_shape(expr, callee, arguments), Shape::NotConstant(_))
        }
        ExprKind::CompoundLiteral { initializer, .. } if !constexpr => initializer
            .iter()
            .all(|item| literal_initializer_list(types, &item.value, false)),
        ExprKind::Unary {
            op: UnaryOp::AddrOf,
            operand,
        } if !constexpr => constant_literal_address(types, operand),
        ExprKind::Identifier(_) | ExprKind::Member { .. } | ExprKind::Index { .. }
            if !constexpr =>
        {
            types
                .expression_type(expr)
                .is_ok_and(|c| types.ctypes.is_function(c) || types.ctypes.element(c).is_some())
                && constant_literal_address(types, expr)
        }
        ExprKind::Unary {
            op: UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot,
            operand,
        } => literal_initializer_constant(types, operand, constexpr),
        ExprKind::Binary { left, right, .. } => {
            literal_initializer_constant(types, left, constexpr)
                && literal_initializer_constant(types, right, constexpr)
        }
        ExprKind::Conditional {
            condition,
            then_value,
            else_value,
        } => match types.constant_integer(condition) {
            Ok(value) if value.sign() == Sign::NoSign => {
                literal_initializer_constant(types, else_value, constexpr)
            }
            Ok(_) => then_value
                .as_ref()
                .is_none_or(|value| literal_initializer_constant(types, value, constexpr)),
            Err(_) => false,
        },
        _ => false,
    }
}

fn literal_initializer_list(
    types: &mut Elaborator<'_>,
    initializer: &Initializer,
    constexpr: bool,
) -> bool {
    match initializer {
        Initializer::Expr(expr) => literal_initializer_constant(types, expr, constexpr),
        Initializer::List(items) => items
            .iter()
            .all(|item| literal_initializer_list(types, &item.value, constexpr)),
    }
}

fn constant_literal_address(types: &mut Elaborator<'_>, expr: &Expr) -> bool {
    match &expr.value {
        ExprKind::Paren(inner) => constant_literal_address(types, inner),
        ExprKind::Identifier(_) => types.references.get(&expr.id).is_some_and(|id| {
            types.entities.storage(*id) == Some(crate::ir::StorageDuration::Static)
                || types.entities.linkage(*id).is_some()
        }),
        ExprKind::StringLiteral(_) => true,
        ExprKind::Member {
            base, arrow: false, ..
        } => constant_literal_address(types, base),
        ExprKind::Index { base, index } => {
            constant_literal_address(types, base) && types.constant_integer(index).is_ok()
        }
        ExprKind::CompoundLiteral { .. } => {
            types.compound_literal_storage(expr) == Some(crate::ir::StorageDuration::Static)
        }
        _ => false,
    }
}

fn ice_shape<'e>(types: &mut Elaborator<'_>, expr: &'e Expr) -> Shape<'e> {
    match &expr.value {
        ExprKind::CompoundLiteral { ty, .. } if ty.specifiers.is_constexpr => Shape::Constant,
        ExprKind::Member { .. } | ExprKind::Index { .. } if types.constant_value(expr).is_ok() => {
            Shape::Constant
        }
        ExprKind::IntegerLiteral(_)
        | ExprKind::FloatLiteral(_)
        | ExprKind::CharLiteral(_)
        | ExprKind::BoolLiteral(_)
        | ExprKind::Identifier(_)
        | ExprKind::SizeOfType { .. }
        | ExprKind::AlignOf { .. }
        | ExprKind::SizeOfExpr(_)
        | ExprKind::AlignOfExpr(..)
        | ExprKind::MaxOf { .. }
        | ExprKind::MinOf { .. }
        | ExprKind::CountOfType { .. }
        | ExprKind::CountOfExpr(_)
        | ExprKind::OffsetOf { .. }
        | ExprKind::TypesCompatible { .. } => Shape::Constant,
        ExprKind::Call { callee, arguments } => call_shape(expr, callee, arguments),
        ExprKind::Paren(expr) | ExprKind::Cast { value: expr, .. } => ice_shape(types, expr),
        ExprKind::Unary { op, operand } => {
            let shape = ice_shape(types, operand);
            if matches!(
                op,
                UnaryOp::Plus | UnaryOp::Minus | UnaryOp::Not | UnaryOp::BitNot
            ) {
                shape
            } else {
                shape.opaque()
            }
        }
        ExprKind::Binary {
            op: op @ (BinaryOp::And | BinaryOp::Or),
            left,
            right,
        } => {
            let left_shape = ice_shape(types, left);
            let short_circuits = constant_truth(types, left, left_shape)
                .map(|truth| truth == matches!(op, BinaryOp::Or));
            left_shape.and(evaluated_shape(types, right, short_circuits == Some(false)))
        }
        ExprKind::Binary { left, right, .. } => ice_shape(types, left).and(ice_shape(types, right)),
        ExprKind::Comma { left, right } => {
            ice_shape(types, left).and(ice_shape(types, right)).opaque()
        }
        ExprKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            let condition_shape = ice_shape(types, condition);
            let truth = constant_truth(types, condition, condition_shape);
            let then_shape = then_value.as_ref().map_or(Shape::Constant, |value| {
                evaluated_shape(types, value, truth == Some(true))
            });
            let else_shape = evaluated_shape(types, else_value, truth == Some(false));
            condition_shape.and(then_shape).and(else_shape)
        }
        ExprKind::Generic {
            controlling,
            associations,
        } => types
            .generic_selection(controlling, associations)
            .map_or(Shape::Skip, |selected| ice_shape(types, selected)),
        _ => Shape::Skip,
    }
}

fn is_fallthrough(attributes: &[Span<Attribute>]) -> bool {
    attributes
        .iter()
        .any(|attribute| matches!(attribute.value, Attribute::Fallthrough))
}

fn linkage(storage: StorageClass) -> Option<Linkage> {
    match storage {
        StorageClass::Static => Some(Linkage::Internal),
        StorageClass::None | StorageClass::Extern => Some(Linkage::External),
        _ => None,
    }
}
