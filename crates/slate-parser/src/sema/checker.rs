mod constant;
mod declarations;
mod expressions;
mod statements;

use super::names::NameResolution;
pub(super) use constant::static_assertion_error;
#[cfg(feature = "test-hooks")]
pub(super) use constant::{IntegerConstant, integer_constant_expression};
use constant::{
    InvalidConstantArithmetic, constexpr_literal_root, is_integer_constant,
    literal_initializer_constant,
};

use super::hir::Site;
use super::names::ItemResolution;
use crate::ast::*;
use crate::compiler_args::CompilerFlavor;
use crate::compiler_options::{ComplexMethod, InlineSemantics};
use crate::const_expr::{AssignOp, BinaryOp, UnaryOp};
use crate::diagnostics::Warning;
use crate::ir::{
    BindingId, BindingKind, ConversionReason, FloatType, Linkage, Number, NumericDomain,
    NumericType, StorageDuration, SymbolAttributes, Type, Value, ValueKind,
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
        unevaluated: 0,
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
    unevaluated: u32,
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
