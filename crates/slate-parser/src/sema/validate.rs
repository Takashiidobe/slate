use super::hir::Site;
use crate::ast::*;
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::const_expr::{
    BinaryOp, CharLiteral, Encoding, IntegerLiteral, IntegerSizeSuffix, MicrosoftIntegerSuffix,
    Radix, UnaryOp, WideInt,
};
use crate::diagnostics::{DiagnosticContext, DiagnosticOptions, Warning};
use crate::files::{Files, decode_source_bytes, display_path};
use crate::lexer::EscapeRadix;
use crate::standard_features::{
    Availability, IntegerLiteralRules, MicrosoftIntegerLiterals, StandardFeatures,
};
use crate::target_info::TargetInfo;
use crate::visit::{self, Visitor};
use miette::{Diagnostic, LabeledSpan, NamedSource, Severity, SourceCode, SourceSpan};
use num_bigint::BigUint;
use thiserror::Error;

use super::names::{ItemResolution, ResolveError as NameError};

#[derive(Debug, Error, Clone)]
#[error("{message}")]
pub struct SemaError {
    pub message: String,
    pub severity: Severity,
    pub warning: Option<Warning>,
    pub provenance: Option<Provenance>,
    pub loc: Option<Loc>,
    pub source_code: NamedSource<String>,
    pub span: SourceSpan,
}

impl Diagnostic for SemaError {
    fn severity(&self) -> Option<Severity> {
        Some(self.severity)
    }

    fn code(&self) -> Option<Box<dyn std::fmt::Display + '_>> {
        self.warning
            .map(|warning| Box::new(format!("-W{warning}")) as Box<dyn std::fmt::Display>)
    }

    fn source_code(&self) -> Option<&dyn SourceCode> {
        Some(&self.source_code)
    }

    fn labels(&self) -> Option<Box<dyn Iterator<Item = LabeledSpan> + '_>> {
        Some(Box::new(std::iter::once(LabeledSpan::underline(self.span))))
    }
}

#[derive(Debug, Error, Diagnostic)]
#[error("semantic analysis failed")]
pub struct SemaErrors {
    #[related]
    pub errors: Vec<SemaError>,
}

impl super::Sema<'_> {
    pub fn analyze(&mut self, files: &Files) -> Result<Vec<SemaError>, SemaErrors> {
        analyze(
            self.unit,
            &mut self.types,
            &self.names,
            &mut self.items,
            files,
        )
    }
}

fn analyze(
    unit: &TranslationUnit,
    resolver: &mut super::types::TypeResolver,
    names: &super::names::NameResolution,
    items: &mut [ItemResolution],
    files: &Files,
) -> Result<Vec<SemaError>, SemaErrors> {
    with_sources(
        super::checker::validate(unit, resolver, names, items),
        files,
    )
}

pub(super) fn check_item(
    unit: &TranslationUnit,
    decl: &Decl,
    item: &ItemResolution,
    errors: &mut Vec<SemaError>,
) {
    let (types, literals) = contexts(unit);
    for unresolved in &item.errors {
        if let NameError::Unresolved {
            namespace: "typedef",
            name,
            loc,
        } = unresolved
        {
            errors.push(error(
                decl.provenance,
                *loc,
                format!("unknown type name `{name}`"),
            ));
        }
    }
    match &decl.value {
        DeclKind::Comment(_) | DeclKind::Asm { .. } | DeclKind::Pragma(_) => {}
        DeclKind::Attribute(attributes) => check_attributes(attributes, errors),
        DeclKind::StaticAssert { .. } => {
            visit_literals(decl, literals, errors);
        }
        DeclKind::Function(function) => {
            let provenance = decl.provenance;
            check_attributes(&function.specifiers.attributes, errors);
            check_attributes(&function.attributes, errors);
            check_type(
                &function.specifiers.ty,
                types,
                provenance,
                decl.expansion,
                errors,
            );
            check_declarator(
                &function.declarator,
                types,
                provenance,
                decl.expansion,
                errors,
            );
            check_unnamed_parameters(function, types, errors);
            visit_literals(function, literals, errors);
            check_body_types(function, types, provenance, errors);
        }
        DeclKind::Declaration(_) => {}
    }
    let mut extra_semicolons = Vec::new();
    visit::walk_decl(
        &mut ExtraSemicolonVisitor {
            unit,
            context: types,
            errors: &mut extra_semicolons,
        },
        decl,
    )
    .unwrap_or_else(|never| match never {});
    extra_semicolons.sort_by_key(|diagnostic| diagnostic.loc.map(|loc| (loc.file.0, loc.offset)));
    errors.extend(extra_semicolons);
}

struct ExtraSemicolonVisitor<'a, 'b> {
    unit: &'a TranslationUnit,
    context: TypeContext<'a>,
    errors: &'b mut Vec<SemaError>,
}

impl Visitor for ExtraSemicolonVisitor<'_, '_> {
    type Error = std::convert::Infallible;

    fn visit_type_specifier(&mut self, ty: &TypeSpecifier) -> Result<(), Self::Error> {
        if let TypeSpecifier::Tag(TagSpecifier::Definition(id)) = ty
            && let Some(tag) = self.unit.tag(*id)
        {
            check_extra_semicolons(tag, self.context, self.errors);
            visit::walk_tag_definition(self, tag)?;
        }
        visit::walk_type_specifier(self, ty)
    }
}

fn contexts(unit: &TranslationUnit) -> (TypeContext<'_>, LiteralContext<'_>) {
    let dialect = &unit.dialect;
    let flavor = dialect.flavor();
    let features = dialect.features();
    let literals = LiteralContext {
        target: dialect.target(),
        features,
        diagnostics: &dialect.options().diagnostics,
        standard: dialect.standard(),
        flavor,
    };
    let types = TypeContext {
        features,
        diagnostics: &dialect.options().diagnostics,
        standard: dialect.standard(),
        flavor,
    };
    (types, literals)
}

pub(super) fn check_file_declaration(
    unit: &TranslationUnit,
    decl: &Site,
    declaration: &Declaration,
    errors: &mut Vec<SemaError>,
) {
    let (types, literals) = contexts(unit);
    let provenance = decl.provenance;
    let specifiers = &declaration.specifiers;
    if let TypeSpecifier::Tag(TagSpecifier::Definition(id)) = &specifiers.ty
        && let Some(tag) = unit.tag(*id)
    {
        check_tag_definition(tag, types, decl.expansion, errors);
        visit_literals(tag, literals, errors);
    }
    check_type(&specifiers.ty, types, provenance, decl.expansion, errors);
    check_attributes(&specifiers.attributes, errors);
    visit_literals(declaration, literals, errors);
}

pub(super) fn check_file_declarator(
    unit: &TranslationUnit,
    decl: &Site,
    specifiers: &DeclarationSpecifiers,
    init_declarator: &InitDeclarator,
    errors: &mut Vec<SemaError>,
) {
    let (types, _) = contexts(unit);
    let provenance = decl.provenance;
    let declarator = &init_declarator.declarator;
    if matches!(specifiers.ty, TypeSpecifier::Void)
        && !matches!(
            specifiers.storage,
            StorageClass::Extern | StorageClass::Typedef
        )
        && declares_void_array(declarator)
    {
        errors.push(error(
            provenance,
            decl.expansion,
            "object cannot have type void",
        ));
    }
    check_declarator(
        declarator,
        types,
        init_declarator.provenance,
        decl.expansion,
        errors,
    );
    check_attributes(&init_declarator.attributes, errors);
    if types.flavor.is_clang() {
        check_register_variable(
            unit,
            specifiers,
            init_declarator,
            init_declarator.provenance,
            decl.expansion,
            errors,
        );
    }
}

fn check_extra_semicolons(
    tag: &Span<TagDefinition>,
    context: TypeContext<'_>,
    errors: &mut Vec<SemaError>,
) {
    let TagBody::Record(fields) = &tag.body else {
        return;
    };
    let message = match (context.flavor, tag.kind) {
        (CompilerFlavor::Gcc, _) => "extra semicolon in struct or union specified",
        (_, TagKind::Union) => "extra ';' inside a union",
        _ => "extra ';' inside a struct",
    };
    let mut previous_was_semi = false;
    for item in fields {
        let is_semi = match item.value {
            FieldItemKind::ExtraSemi => true,
            FieldItemKind::Comment(_) => continue,
            _ => false,
        };
        if is_semi && !(previous_was_semi && context.flavor.is_clang()) {
            errors.extend(Warning::ExtraSemi.diagnose(
                message,
                context.diagnostics(),
                item.provenance,
                item.expansion,
            ));
        }
        previous_was_semi = is_semi;
    }
}

pub fn with_sources(
    diagnostics: Vec<SemaError>,
    files: &Files,
) -> Result<Vec<SemaError>, SemaErrors> {
    let mut error_count = 0;
    let mut located = Vec::new();
    for diagnostic in diagnostics {
        if diagnostic.severity == Severity::Error {
            if error_count == ERROR_LIMIT {
                located.push(SemaError::unlocated(
                    "too many errors emitted, stopping now",
                ));
                break;
            }
            error_count += 1;
        }
        located.push(diagnostic.with_source(files));
    }
    if error_count > 0 {
        Err(SemaErrors { errors: located })
    } else {
        Ok(located)
    }
}

impl SemaError {
    pub(super) fn unlocated(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
            severity: Severity::Error,
            warning: None,
            provenance: None,
            loc: None,
            source_code: NamedSource::new("<unknown>", String::new()),
            span: SourceSpan::new(0.into(), 0),
        }
    }

    pub(super) fn resolve_error(error: &super::numeric::ResolveError, files: &Files) -> Self {
        let mut resolved = Self::unlocated(error.to_string());
        resolved.loc = error.loc();
        resolved.with_source(files)
    }

    pub(super) fn invalid_ir(violation: &slate_ir::validate::Violation, files: &Files) -> Self {
        let mut invalid = Self::unlocated(format!("sema produced invalid IR: {violation}"));
        invalid.loc = violation.loc;
        invalid.with_source(files)
    }

    fn with_source(mut self, files: &Files) -> Self {
        let Some(loc) = self.loc else {
            return self;
        };
        let path = files.path(loc.file);
        let source = std::fs::read(path)
            .map(|bytes| decode_source_bytes(&bytes))
            .unwrap_or_default();
        self.source_code = NamedSource::new(display_path(path), source).with_language("C");
        self.span = SourceSpan::new(loc.offset.into(), loc.length.max(1));
        self
    }
}

// an array of void never resolves, so the checker cannot see it as a void object
fn declares_void_array(declarator: &Declarator) -> bool {
    match declarator {
        Declarator::Grouped(inner) | Declarator::Attributed { inner, .. } => {
            declares_void_array(inner)
        }
        Declarator::Array { inner, .. } => !declarator_indirects(inner),
        _ => false,
    }
}

fn declarator_indirects(declarator: &Declarator) -> bool {
    match declarator {
        Declarator::Grouped(inner)
        | Declarator::Attributed { inner, .. }
        | Declarator::Array { inner, .. } => declarator_indirects(inner),
        Declarator::Pointer { .. }
        | Declarator::BlockPointer { .. }
        | Declarator::Function { .. } => true,
        Declarator::Abstract | Declarator::Name(_) => false,
    }
}

fn extension_warning(
    ty: &TypeSpecifier,
    features: StandardFeatures,
) -> Option<(Warning, &'static str)> {
    match ty {
        TypeSpecifier::Integer(IntegerType::Ranked {
            rank: IntegerRank::LongLong,
            ..
        }) if features.long_long_type != Availability::Standard => Some((
            Warning::LongLong,
            "'long long' is an extension when C99 mode is not enabled",
        )),
        TypeSpecifier::Mode(mode) => extension_warning(&mode.base, features),
        TypeSpecifier::Integer(IntegerType::BitInt { .. })
            if features.bit_int_type != Availability::Standard =>
        {
            Some((
                Warning::BitIntExtension,
                "'_BitInt' is an extension before C23",
            ))
        }
        _ => None,
    }
}

fn check_unnamed_parameters(
    function: &FunctionDefinition,
    context: TypeContext<'_>,
    errors: &mut Vec<SemaError>,
) {
    if context.features.unnamed_definition_parameters == Availability::Standard {
        return;
    }
    let parameters = function
        .declarator
        .function_parameters()
        .map_or(&[][..], ParameterList::parameters);
    for parameter in parameters {
        if parameter.declarator.name().is_some() {
            continue;
        }
        errors.extend(Warning::C23Extensions.diagnose(
            "omitting the parameter name in a function definition is a C23 extension",
            context.diagnostics(),
            parameter.provenance,
            parameter.expansion,
        ));
    }
}

fn check_extensions(
    ty: &TypeSpecifier,
    context: TypeContext<'_>,
    provenance: Provenance,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    let Some((warning, message)) = extension_warning(ty, context.features) else {
        return;
    };
    errors.extend(warning.diagnose(message, context.diagnostics(), provenance, loc));
}

#[derive(Clone, Copy)]
struct TypeContext<'a> {
    features: StandardFeatures,
    diagnostics: &'a DiagnosticOptions,
    standard: LanguageStandard,
    flavor: CompilerFlavor,
}

impl<'a> TypeContext<'a> {
    fn diagnostics(&self) -> DiagnosticContext<'a> {
        DiagnosticContext {
            options: self.diagnostics,
            standard: self.standard,
            flavor: self.flavor,
        }
    }
}

fn check_declarator(
    declarator: &Declarator,
    context: TypeContext<'_>,
    provenance: Provenance,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    match declarator {
        Declarator::Function {
            parameters, inner, ..
        } => {
            check_declarator(inner, context, provenance, loc, errors);
            for parameter in parameters.parameters() {
                check_type(&parameter.specifiers.ty, context, provenance, loc, errors);
                check_attributes(&parameter.attributes, errors);
                check_declarator(&parameter.declarator, context, provenance, loc, errors);
            }
        }
        Declarator::Attributed { inner, attributes } => {
            check_attributes(attributes, errors);
            check_declarator(inner, context, provenance, loc, errors);
        }
        Declarator::Pointer {
            inner, attributes, ..
        }
        | Declarator::BlockPointer {
            inner, attributes, ..
        } => {
            check_attributes(attributes, errors);
            check_declarator(inner, context, provenance, loc, errors);
        }
        Declarator::Grouped(inner) | Declarator::Array { inner, .. } => {
            check_declarator(inner, context, provenance, loc, errors)
        }
        Declarator::Abstract | Declarator::Name(_) => {}
    }
}

fn check_attributes(attributes: &[Span<Attribute>], errors: &mut Vec<SemaError>) {
    for attribute in attributes {
        if let Attribute::Invalid { name, .. } = &attribute.value {
            errors.push(error(
                attribute.provenance,
                attribute.expansion,
                format!("invalid arguments for attribute `{name}`"),
            ));
        }
        if let Attribute::AllocSize(expressions) = &attribute.value
            && !(1..=2).contains(&expressions.len())
        {
            errors.push(error(
                attribute.provenance,
                attribute.expansion,
                "alloc_size expects one or two arguments",
            ));
        }
    }
}

fn check_tag_definition(
    tag: &Span<TagDefinition>,
    context: TypeContext<'_>,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    let provenance = tag.provenance;
    check_attributes(&tag.attributes, errors);
    let fields = match &tag.body {
        TagBody::Record(fields) => fields,
        TagBody::Enum {
            fixed_type,
            enumerators,
        } => {
            if let Some(fixed_type) = fixed_type {
                check_type_name(fixed_type, context, provenance, loc, errors);
            }
            for item in enumerators {
                if let EnumItemKind::Enumerator(enumerator) = &item.value {
                    check_attributes(&enumerator.attributes, errors);
                }
            }
            return;
        }
    };
    for field_item in fields {
        let FieldItemKind::Field(field) = &field_item.value else {
            continue;
        };
        check_type(
            &field.specifiers.ty,
            context,
            field_item.provenance,
            field_item.expansion,
            errors,
        );
        let attributes = field.specifiers.attributes.iter().chain(
            field
                .declarators
                .iter()
                .flat_map(|declarator| &declarator.attributes),
        );
        check_attributes(&attributes.cloned().collect::<Vec<_>>(), errors);
    }
}

fn check_type(
    ty: &TypeSpecifier,
    context: TypeContext<'_>,
    provenance: Provenance,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    check_extensions(ty, context, provenance, loc, errors);
    match ty {
        TypeSpecifier::Tag(TagSpecifier::Reference {
            fixed_type: Some(fixed_type),
            ..
        }) => check_type_name(fixed_type, context, provenance, loc, errors),
        TypeSpecifier::Atomic(ty) => check_type_name(ty, context, provenance, loc, errors),
        TypeSpecifier::Vector(vector) => {
            check_type(&vector.element, context, provenance, loc, errors)
        }
        TypeSpecifier::Mode(mode) => check_type(&mode.base, context, provenance, loc, errors),
        TypeSpecifier::TypeOf(TypeOfOperand::Type(ty))
        | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(ty)) => {
            check_type_name(ty, context, provenance, loc, errors)
        }
        TypeSpecifier::Imaginary(ty) => check_type(ty, context, provenance, loc, errors),
        TypeSpecifier::Void
        | TypeSpecifier::Bool
        | TypeSpecifier::Integer(_)
        | TypeSpecifier::Floating(_)
        | TypeSpecifier::Complex(_)
        | TypeSpecifier::FixedPoint(_)
        | TypeSpecifier::TypeOf(TypeOfOperand::Expression(_))
        | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(_))
        | TypeSpecifier::TargetBuiltin(_)
        | TypeSpecifier::Inferred
        | TypeSpecifier::Named(_)
        | TypeSpecifier::Tag(_) => {}
    }
}

fn check_type_name(
    type_name: &TypeName,
    context: TypeContext<'_>,
    provenance: Provenance,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    check_type(&type_name.specifiers.ty, context, provenance, loc, errors);
    check_declarator(&type_name.declarator, context, provenance, loc, errors);
}

impl Warning {
    pub(super) fn diagnose(
        self,
        message: impl Into<String>,
        diagnostics: DiagnosticContext<'_>,
        provenance: Provenance,
        loc: Loc,
    ) -> Option<SemaError> {
        self.diagnose_with(diagnostics.severity(self), message, provenance, loc)
    }

    pub(super) fn diagnose_with(
        self,
        severity: Option<Severity>,
        message: impl Into<String>,
        provenance: Provenance,
        loc: Loc,
    ) -> Option<SemaError> {
        let severity = severity?;
        let mut diagnostic = error(provenance, loc, message);
        diagnostic.severity = severity;
        diagnostic.warning = Some(self);
        Some(diagnostic)
    }
}

pub(super) fn error(provenance: Provenance, loc: Loc, message: impl Into<String>) -> SemaError {
    SemaError {
        message: message.into(),
        severity: Severity::Error,
        warning: None,
        provenance: Some(provenance),
        loc: Some(loc),
        source_code: NamedSource::new("<unknown>", String::new()),
        span: SourceSpan::new(0.into(), 0),
    }
}

pub(super) const BIT_INT_MAX_WIDTH: u32 = 8_388_608;

pub(super) const ERROR_LIMIT: usize = 20;

pub(super) fn bit_int_literal_width(literal: &IntegerLiteral) -> Option<u32> {
    let signed = !literal.suffix.unsigned;
    let width = literal.value.bits() + u64::from(signed);
    let width = u32::try_from(width.max(1 + u64::from(signed))).ok()?;
    (width <= BIT_INT_MAX_WIDTH).then_some(width)
}

pub(super) fn integer_rank_width(rank: IntegerRank, target: &TargetInfo) -> u32 {
    match rank {
        IntegerRank::Short => target.short_width,
        IntegerRank::Int => target.int_width,
        IntegerRank::Long => target.long_width,
        IntegerRank::LongLong => target.long_long_width,
        IntegerRank::Int128 => 128,
    }
}

pub(super) fn fits_rank(value: &BigUint, width: u32, signed: bool) -> bool {
    let limit = BigUint::from(1u32) << (width - u32::from(signed));
    *value < limit
}

pub(super) fn integer_candidates(
    literal: &IntegerLiteral,
    features: StandardFeatures,
) -> Vec<(IntegerRank, bool)> {
    use IntegerRank::{Int, Long, LongLong};
    let size = literal.suffix.size;
    if size == IntegerSizeSuffix::BitInt {
        return Vec::new();
    }
    let rules = features.integer_literal_rules;
    let unsigned_only = literal.suffix.unsigned;
    if rules == IntegerLiteralRules::Msvc && size == IntegerSizeSuffix::LongLong && !unsigned_only {
        return vec![(LongLong, true)];
    }
    let signed_only = !unsigned_only && literal.radix == Radix::Decimal;
    let push = |candidates: &mut Vec<(IntegerRank, bool)>, rank| {
        if !unsigned_only {
            candidates.push((rank, true));
        }
        if !signed_only {
            candidates.push((rank, false));
        }
    };
    let long_long = features.long_long_type.is_accepted() || size == IntegerSizeSuffix::LongLong;
    let c90_decimal_rules =
        rules == IntegerLiteralRules::Msvc || features.long_long_type != Availability::Standard;
    let mut candidates = Vec::new();
    if size == IntegerSizeSuffix::None {
        push(&mut candidates, Int);
    }
    if size != IntegerSizeSuffix::LongLong {
        push(&mut candidates, Long);
        if signed_only && long_long && c90_decimal_rules {
            candidates.push((Long, false));
        }
    }
    if long_long {
        push(&mut candidates, LongLong);
    }
    if signed_only && (rules != IntegerLiteralRules::Gcc || c90_decimal_rules) {
        candidates.push((if long_long { LongLong } else { Long }, false));
    }
    candidates
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum MicrosoftLiteralType {
    Char,
    UnsignedChar,
    Ranked(IntegerRank),
}

pub(super) struct MicrosoftLiteral {
    pub ty: MicrosoftLiteralType,
    pub width: u32,
    pub signed: bool,
    pub value: crate::ir::Number,
}

pub(super) fn microsoft_literal(
    literal: &IntegerLiteral,
    suffix: MicrosoftIntegerSuffix,
    target: &TargetInfo,
    features: StandardFeatures,
) -> Option<MicrosoftLiteral> {
    let width = suffix.width();
    if features.microsoft_integer_literals != MicrosoftIntegerLiterals::Wrapping
        && literal.value.bits() > u64::from(width)
    {
        return None;
    }
    let (ty, signed) = if suffix == MicrosoftIntegerSuffix::Int8 && !literal.suffix.unsigned {
        (MicrosoftLiteralType::Char, target.char_signed)
    } else {
        let rank = [
            IntegerRank::Short,
            IntegerRank::Int,
            IntegerRank::Long,
            IntegerRank::LongLong,
            IntegerRank::Int128,
        ]
        .into_iter()
        .find(|rank| integer_rank_width(*rank, target) == width);
        match rank {
            Some(rank) => (MicrosoftLiteralType::Ranked(rank), !literal.suffix.unsigned),
            None if width == 8 => (MicrosoftLiteralType::UnsignedChar, false),
            None => return None,
        }
    };
    let wrapped = WideInt::wrap(
        num_bigint::BigInt::from(literal.value.clone()),
        width,
        signed,
    );
    let value = match wrapped.value.to_biguint() {
        Some(value) => crate::ir::Number::Integer(value),
        None => crate::ir::Number::SignedInteger(wrapped.value),
    };
    Some(MicrosoftLiteral {
        ty,
        width,
        signed,
        value,
    })
}

pub(super) struct IntegerLiteralSelection {
    pub rank: IntegerRank,
    pub signed: bool,
    pub value: crate::ir::Number,
    pub truncated: bool,
    pub exceeds_intmax: bool,
}

// gcc evaluates literals in intmax_t precision and warns; clang rejects, so the gcc value wins.
pub(super) fn select_integer_candidate(
    literal: &IntegerLiteral,
    target: &TargetInfo,
    features: StandardFeatures,
) -> Option<IntegerLiteralSelection> {
    let intmax_width = target.long_long_width;
    let rules = features.integer_literal_rules;
    let truncated = literal.value.bits() > u64::from(intmax_width);
    if truncated && rules == IntegerLiteralRules::Msvc {
        return None;
    }
    let value = if truncated {
        &literal.value % (BigUint::from(1u32) << intmax_width)
    } else {
        literal.value.clone()
    };
    let exceeds_intmax = rules == IntegerLiteralRules::Gcc
        && !truncated
        && !literal.suffix.unsigned
        && literal.radix == Radix::Decimal
        && !fits_rank(&value, intmax_width, true);
    let candidate = integer_candidates(literal, features)
        .into_iter()
        .find(|(rank, signed)| {
            let width = integer_rank_width(*rank, target);
            width > 0 && fits_rank(&value, width, *signed)
        });
    let wrapped = |value: BigUint, rank, signed| {
        let width = integer_rank_width(rank, target);
        if !signed || fits_rank(&value, width, true) {
            crate::ir::Number::Integer(value)
        } else {
            crate::ir::Number::SignedInteger(
                num_bigint::BigInt::from(value) - (num_bigint::BigInt::from(1u32) << width),
            )
        }
    };
    let (rank, signed, value) = match candidate {
        Some((rank, signed)) => (rank, signed, crate::ir::Number::Integer(value)),
        None if rules == IntegerLiteralRules::Gcc => {
            let rank = if target.pointer_width >= 64 {
                IntegerRank::Int128
            } else {
                IntegerRank::LongLong
            };
            let signed = !literal.suffix.unsigned;
            (rank, signed, wrapped(value, rank, signed))
        }
        None if rules == IntegerLiteralRules::Msvc
            && literal.suffix.size == IntegerSizeSuffix::LongLong
            && !literal.suffix.unsigned =>
        {
            (
                IntegerRank::LongLong,
                true,
                wrapped(value, IntegerRank::LongLong, true),
            )
        }
        None => return None,
    };
    Some(IntegerLiteralSelection {
        rank,
        signed,
        value,
        truncated,
        exceeds_intmax,
    })
}

fn integer_literal_warnings(
    literal: &IntegerLiteral,
    selection: &IntegerLiteralSelection,
    features: StandardFeatures,
) -> Vec<(Warning, String)> {
    let IntegerLiteralSelection {
        rank,
        signed,
        truncated,
        exceeds_intmax,
        ..
    } = *selection;
    let mut warnings = Vec::new();
    if features.integer_literal_rules == IntegerLiteralRules::Msvc {
        return warnings;
    }
    if truncated {
        warnings.push((
            Warning::IntegerLiteralTooLarge,
            "integer constant is too large for its type".to_string(),
        ));
    } else if exceeds_intmax {
        warnings.push((
            Warning::ImplicitlyUnsignedLiteral,
            "integer constant is so large that it is unsigned".to_string(),
        ));
    }
    if rank == IntegerRank::LongLong && features.long_long_type != Availability::Standard {
        warnings.push((
            Warning::LongLong,
            "'long long' is an extension when C99 mode is not enabled".to_string(),
        ));
    }
    if !literal.suffix.unsigned && literal.radix == Radix::Decimal && !signed {
        warnings.push(
            if features.integer_literal_rules == IntegerLiteralRules::Gcc {
                (
                    Warning::ImplicitlyUnsignedLiteral,
                    "this decimal constant is unsigned only in ISO C90".to_string(),
                )
            } else if rank == IntegerRank::Long {
                (
                Warning::C99Compat,
                "integer literal is too large to be represented in type 'long', interpreting as \
                 'unsigned long' per C89; this literal will have type 'long long' in C99 onwards"
                    .to_string(),
            )
            } else {
                (
                    Warning::ImplicitlyUnsignedLiteral,
                    "integer literal is too large to be represented in a signed integer type, \
                 interpreting as unsigned"
                        .to_string(),
                )
            },
        );
    }
    warnings
}

fn integer_literal_diagnostics(
    literal: &IntegerLiteral,
    context: LiteralContext<'_>,
) -> Vec<(Option<Warning>, String)> {
    if literal.suffix.size == IntegerSizeSuffix::BitInt {
        return match bit_int_literal_width(literal) {
            Some(_) => Vec::new(),
            None => vec![(
                None,
                format!(
                    "integer literal `{}` is too large to be represented in any _BitInt type",
                    literal.spelling
                ),
            )],
        };
    }
    let fits = match literal.suffix.size {
        IntegerSizeSuffix::Microsoft(suffix) => {
            microsoft_literal(literal, suffix, context.target, context.features).map(|_| Vec::new())
        }
        _ => select_integer_candidate(literal, context.target, context.features).map(|selection| {
            integer_literal_warnings(literal, &selection, context.features)
                .into_iter()
                .map(|(warning, message)| (Some(warning), message))
                .collect()
        }),
    };
    match fits {
        Some(warnings) => warnings,
        None => vec![(
            None,
            format!(
                "integer literal `{}` is too large to be represented in any integer type",
                literal.spelling
            ),
        )],
    }
}

fn char_literal_max(encoding: Encoding, target: &TargetInfo) -> u32 {
    match encoding {
        Encoding::Plain | Encoding::Utf8 => 0xFF,
        Encoding::Utf16 => 0xFFFF,
        Encoding::Utf32 => u32::MAX,
        Encoding::Wide => {
            if target.wchar_width >= 32 {
                u32::MAX
            } else {
                0xFFFF
            }
        }
    }
}

fn char_literal_diagnostics(
    literal: &CharLiteral,
    target: &TargetInfo,
    flavor: CompilerFlavor,
) -> Vec<(Option<Warning>, String)> {
    let error = |message: &str| vec![(None, message.to_string())];
    let gcc_keeps_last_unit = |message: &str| {
        vec![(
            Some(Warning::PrefixedCharacterConstant),
            message.to_string(),
        )]
    };
    if literal.encoding == Encoding::Plain {
        if flavor.is_clang() && literal.execution_units(target).len() > literal.code_units.len() {
            return error("character too large for enclosing character literal type");
        }
        return Vec::new();
    }
    let last_unit_kept = literal.gcc_keeps_last_unit(flavor);
    if literal.code_units.len() > 1 {
        if last_unit_kept {
            return gcc_keeps_last_unit("multi-character literal cannot have an encoding prefix");
        }
        return error(match literal.encoding {
            Encoding::Wide => "wide character literals may not contain multiple characters",
            _ => "Unicode character literals may not contain multiple characters",
        });
    }
    let gcc_truncates_escape = flavor.is_gcc() && !literal.out_of_range_escapes(target).is_empty();
    if let [unit] = literal.code_units.as_slice()
        && *unit > char_literal_max(literal.encoding, target)
        && !gcc_truncates_escape
    {
        if last_unit_kept && char::from_u32(*unit).is_some() {
            return gcc_keeps_last_unit("character not encodable in a single code unit");
        }
        return error("character too large for enclosing character literal type");
    }
    Vec::new()
}

#[derive(Clone, Copy)]
struct LiteralContext<'a> {
    target: &'a TargetInfo,
    features: StandardFeatures,
    diagnostics: &'a DiagnosticOptions,
    standard: LanguageStandard,
    flavor: CompilerFlavor,
}

impl<'a> LiteralContext<'a> {
    fn diagnostics(&self) -> DiagnosticContext<'a> {
        DiagnosticContext {
            options: self.diagnostics,
            standard: self.standard,
            flavor: self.flavor,
        }
    }
}

fn check_literal_expr(expr: &Expr, context: LiteralContext<'_>) -> Vec<(Option<Warning>, String)> {
    match &expr.value {
        ExprKind::IntegerLiteral(literal) => integer_literal_diagnostics(literal, context),
        ExprKind::CharLiteral(literal) => {
            char_literal_diagnostics(literal, context.target, context.flavor)
        }
        ExprKind::FloatLiteral(literal) => {
            if literal.fixed_suffix.is_some() {
                if context.flavor.is_clang() && !context.features.fixed_point_keywords {
                    let suffix = literal
                        .spelling
                        .trim_end_matches(|c: char| c.is_ascii_alphabetic());
                    let suffix = &literal.spelling[suffix.len()..];
                    return vec![(
                        None,
                        format!("invalid suffix '{suffix}' on floating constant"),
                    )];
                }
                return Vec::new();
            }
            super::numeric::resolve_float_literal(literal, context.target)
                .err()
                .map(|error| (None, error.to_string()))
                .into_iter()
                .collect()
        }
        ExprKind::CompoundLiteral { ty, .. }
            if ty.specifiers.has_storage_class()
                && context.features.compound_literal_storage == Availability::Extension =>
        {
            vec![(
                Some(Warning::C11C23Compat),
                "ISO C forbids storage class specifiers in compound literals before C23".to_owned(),
            )]
        }
        _ => Vec::new(),
    }
}

fn push_literal_diagnostics(
    expr: &Expr,
    context: LiteralContext<'_>,
    provenance: Provenance,
    errors: &mut Vec<SemaError>,
) {
    for (warning, message) in check_literal_expr(expr, context) {
        match warning {
            None => errors.push(error(provenance, expr.expansion, message)),
            Some(warning) => errors.extend(warning.diagnose(
                message,
                context.diagnostics(),
                provenance,
                expr.expansion,
            )),
        }
    }
    if context.flavor.is_gcc() {
        push_escape_range_warnings(expr, context, provenance, errors);
    }
    let pieces: Vec<(Loc, Vec<u32>)> = match &expr.value {
        ExprKind::CharLiteral(literal) => {
            vec![(
                expr.expansion,
                literal.unrepresentable_characters(context.target),
            )]
        }
        ExprKind::StringLiteral(literal) => literal
            .unrepresentable_characters(context.target)
            .map(|(piece, characters)| (piece.expansion, characters))
            .collect(),
        _ => Vec::new(),
    };
    for (loc, character) in pieces
        .into_iter()
        .flat_map(|(loc, characters)| characters.into_iter().map(move |c| (loc, c)))
    {
        if context.flavor.is_gcc() {
            errors.push(error(
                provenance,
                loc,
                "converting to execution character set: Invalid or incomplete multibyte or wide \
                 character"
                    .to_owned(),
            ));
            continue;
        }
        errors.extend(Warning::UnrepresentableCharacter.diagnose(
            unrepresentable_character_message(character, context.target),
            context.diagnostics(),
            provenance,
            loc,
        ));
    }
}

fn push_escape_range_warnings(
    expr: &Expr,
    context: LiteralContext<'_>,
    provenance: Provenance,
    errors: &mut Vec<SemaError>,
) {
    let pieces: Vec<(Loc, Vec<EscapeRadix>)> = match &expr.value {
        ExprKind::CharLiteral(literal) => {
            vec![(expr.expansion, literal.out_of_range_escapes(context.target))]
        }
        ExprKind::StringLiteral(literal) => literal
            .out_of_range_escapes(context.target)
            .map(|(piece, escapes)| (piece.expansion, escapes))
            .collect(),
        _ => Vec::new(),
    };
    for (loc, radix) in pieces
        .into_iter()
        .flat_map(|(loc, escapes)| escapes.into_iter().map(move |radix| (loc, radix)))
    {
        let message = match radix {
            EscapeRadix::Hex => "hex escape sequence out of range",
            EscapeRadix::Octal => "octal escape sequence out of range",
        };
        errors.extend(Warning::EscapeOutOfRange.diagnose(
            message.to_owned(),
            context.diagnostics(),
            provenance,
            loc,
        ));
    }
}

fn unrepresentable_character_message(character: u32, target: &TargetInfo) -> String {
    let name = match character {
        0..=0xFFFF => format!("\\u{character:04X}"),
        _ => format!("\\U{character:08X}"),
    };
    format!(
        "character represented by universal-character-name '{name}' cannot be represented in \
         the current code page ({})",
        target.execution_charset.code_page()
    )
}

struct LiteralVisitor<'a, 'b> {
    context: LiteralContext<'a>,
    errors: &'b mut Vec<SemaError>,
}

impl Visitor for LiteralVisitor<'_, '_> {
    type Error = std::convert::Infallible;

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Self::Error> {
        push_literal_diagnostics(expr, self.context, expr.provenance, self.errors);
        visit::walk_expr(self, expr)
    }
}

trait LiteralVisitable {
    fn visit_literals(&self, visitor: &mut LiteralVisitor<'_, '_>);
}

impl LiteralVisitable for Decl {
    fn visit_literals(&self, visitor: &mut LiteralVisitor<'_, '_>) {
        visitor
            .visit_decl(self)
            .unwrap_or_else(|never| match never {});
    }
}

impl LiteralVisitable for FunctionDefinition {
    fn visit_literals(&self, visitor: &mut LiteralVisitor<'_, '_>) {
        visitor
            .visit_function(self)
            .unwrap_or_else(|never| match never {});
    }
}

impl LiteralVisitable for Declaration {
    fn visit_literals(&self, visitor: &mut LiteralVisitor<'_, '_>) {
        visitor
            .visit_declaration(self)
            .unwrap_or_else(|never| match never {});
    }
}

impl LiteralVisitable for Span<TagDefinition> {
    fn visit_literals(&self, visitor: &mut LiteralVisitor<'_, '_>) {
        visitor
            .visit_tag_definition(self)
            .unwrap_or_else(|never| match never {});
    }
}

fn visit_literals<T: LiteralVisitable + ?Sized>(
    node: &T,
    context: LiteralContext<'_>,
    errors: &mut Vec<SemaError>,
) {
    node.visit_literals(&mut LiteralVisitor { context, errors });
}

fn check_body_types(
    function: &FunctionDefinition,
    context: TypeContext<'_>,
    provenance: Provenance,
    errors: &mut Vec<SemaError>,
) {
    let mut visitor = BodyTypeVisitor {
        context,
        provenance,
        errors,
        loc: None,
    };
    visit::walk_stmts(&mut visitor, &function.body).unwrap_or_else(|never| match never {});
}

struct BodyTypeVisitor<'a, 'b> {
    context: TypeContext<'a>,
    provenance: Provenance,
    errors: &'b mut Vec<SemaError>,
    loc: Option<Loc>,
}

impl Visitor for BodyTypeVisitor<'_, '_> {
    type Error = std::convert::Infallible;

    fn visit_stmt(&mut self, stmt: &Stmt) -> Result<(), Self::Error> {
        let outer = self.loc.replace(stmt.expansion);
        let result = visit::walk_stmt(self, stmt);
        self.loc = outer;
        result
    }

    fn visit_type_specifier(&mut self, ty: &TypeSpecifier) -> Result<(), Self::Error> {
        if let Some(loc) = self.loc {
            check_extensions(ty, self.context, self.provenance, loc, self.errors);
        }
        visit::walk_type_specifier(self, ty)
    }
}

pub(super) fn asm_operand_error(
    operands: &AsmOperands,
    flavor: CompilerFlavor,
) -> Option<(Loc, String)> {
    for output in &operands.outputs {
        if flavor.is_gcc() {
            if !is_gcc_output_lvalue(&output.expr) {
                return Some((
                    output.expr.expansion,
                    "lvalue required in 'asm' statement".into(),
                ));
            }
            continue;
        }
        match output_lvalue(&output.expr) {
            OutputLvalue::Valid => {}
            OutputLvalue::Cast => {
                return Some((
                    output.expr.expansion,
                    "invalid use of a cast in an inline asm context requiring an lvalue".into(),
                ));
            }
            OutputLvalue::Invalid => {
                return Some((output.expr.expansion, "invalid lvalue in asm output".into()));
            }
        }
    }
    let mut expected = None;
    for operand in operands.outputs.iter().chain(&operands.inputs) {
        let count = operand.constraint.alternatives.len();
        match expected {
            None => expected = Some(count),
            Some(expected) if expected != count => {
                let message = if flavor.is_gcc() {
                    "operand constraints for 'asm' differ in number of alternatives".into()
                } else {
                    format!(
                        "asm constraint has an unexpected number of alternatives: {expected} vs {count}"
                    )
                };
                return Some((operand.expr.expansion, message));
            }
            Some(_) => {}
        }
    }
    None
}

enum OutputLvalue {
    Valid,
    Cast,
    Invalid,
}

fn output_lvalue(expr: &Expr) -> OutputLvalue {
    match &expr.value {
        ExprKind::Identifier(_)
        | ExprKind::StringLiteral(_)
        | ExprKind::Unary {
            op: UnaryOp::Deref, ..
        }
        | ExprKind::Index { .. }
        | ExprKind::Member { arrow: true, .. }
        | ExprKind::CompoundLiteral { .. }
        | ExprKind::Generic { .. } => OutputLvalue::Valid,
        ExprKind::Paren(inner)
        | ExprKind::Unary {
            op: UnaryOp::Real | UnaryOp::Imag,
            operand: inner,
        } => output_lvalue(inner),
        ExprKind::Member { base, .. } => match output_lvalue(base) {
            OutputLvalue::Valid => OutputLvalue::Valid,
            OutputLvalue::Cast | OutputLvalue::Invalid => OutputLvalue::Invalid,
        },
        ExprKind::Cast { value, .. } | ExprKind::BitCast { value, .. } => {
            match output_lvalue(value) {
                OutputLvalue::Invalid => OutputLvalue::Invalid,
                OutputLvalue::Valid | OutputLvalue::Cast => OutputLvalue::Cast,
            }
        }
        _ => OutputLvalue::Invalid,
    }
}

// gcc strips same-mode casts and folds before its lvalue check, which needs types this pass lacks.
fn is_gcc_output_lvalue(expr: &Expr) -> bool {
    match &expr.value {
        ExprKind::Identifier(_)
        | ExprKind::Unary {
            op: UnaryOp::Deref, ..
        }
        | ExprKind::Index { .. }
        | ExprKind::Member { arrow: true, .. }
        | ExprKind::CompoundLiteral { .. }
        | ExprKind::Generic { .. }
        | ExprKind::StatementExpression(_) => true,
        ExprKind::Paren(inner)
        | ExprKind::Unary {
            op: UnaryOp::Real | UnaryOp::Imag,
            operand: inner,
        }
        | ExprKind::Member { base: inner, .. }
        | ExprKind::Cast { value: inner, .. }
        | ExprKind::BitCast { value: inner, .. }
        | ExprKind::Comma { right: inner, .. } => is_gcc_output_lvalue(inner),
        ExprKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            is_gcc_output_lvalue(then_value.as_ref().unwrap_or(condition))
                && is_gcc_output_lvalue(else_value)
        }
        ExprKind::Binary { op, left, right } => match (
            identity_operand(*op, right, true),
            identity_operand(*op, left, false),
        ) {
            (true, _) => is_gcc_output_lvalue(left),
            (_, true) => is_gcc_output_lvalue(right),
            _ => false,
        },
        _ => false,
    }
}

fn identity_operand(op: BinaryOp, operand: &Expr, on_right: bool) -> bool {
    let ExprKind::IntegerLiteral(literal) = &operand.value else {
        return false;
    };
    let identity = match op {
        BinaryOp::Add | BinaryOp::BitOr | BinaryOp::BitXor => 0u32,
        BinaryOp::Sub | BinaryOp::ShiftLeft | BinaryOp::ShiftRight if on_right => 0,
        BinaryOp::Mul => 1,
        BinaryOp::Div if on_right => 1,
        _ => return false,
    };
    literal.value == BigUint::from(identity)
}

fn check_register_variable(
    unit: &TranslationUnit,
    specifiers: &DeclarationSpecifiers,
    declarator: &InitDeclarator,
    provenance: Provenance,
    loc: Loc,
    errors: &mut Vec<SemaError>,
) {
    if !matches!(specifiers.storage, StorageClass::Register) {
        return;
    }
    let Some(label) = &declarator.asm_label else {
        errors.push(error(
            provenance,
            loc,
            "illegal storage class on file-scoped variable",
        ));
        return;
    };
    let AsmLabel::Register(register) = &label.value else {
        return;
    };
    match register {
        Register::Other(_) => {}
        Register::X86(x86)
            if !unit
                .dialect
                .options()
                .fixed_registers
                .contains(&x86.spelling)
                && !matches!(x86.spelling.as_str(), "rsp" | "rbp" | "esp" | "ebp") =>
        {
            errors.push(error(
                provenance,
                label.expansion,
                format!(
                    "register '{}' unsuitable for global register variables on this target",
                    x86.spelling
                ),
            ));
        }
        Register::X86(_) | Register::Aarch64(_) | Register::Arm(_) => {}
    }
    if !is_register_variable_type(unit, specifiers, &declarator.declarator) {
        errors.push(error(
            provenance,
            loc,
            "unsupported type for named register variable",
        ));
    }
}

fn is_register_variable_type(
    unit: &TranslationUnit,
    specifiers: &DeclarationSpecifiers,
    declarator: &Declarator,
) -> bool {
    match declarator {
        Declarator::Pointer { .. } | Declarator::BlockPointer { .. } => true,
        Declarator::Array { .. } | Declarator::Function { .. } => false,
        Declarator::Name(_) | Declarator::Abstract => is_register_scalar_type(&specifiers.ty, unit),
        Declarator::Grouped(inner) | Declarator::Attributed { inner, .. } => {
            is_register_variable_type(unit, specifiers, inner)
        }
    }
}

fn is_register_scalar_type(ty: &TypeSpecifier, unit: &TranslationUnit) -> bool {
    match ty {
        TypeSpecifier::Atomic(ty) => {
            is_register_variable_type(unit, &ty.specifiers, &ty.declarator)
        }
        TypeSpecifier::Void
        | TypeSpecifier::Floating(_)
        | TypeSpecifier::Complex(_)
        | TypeSpecifier::Imaginary(_)
        | TypeSpecifier::FixedPoint(_)
        | TypeSpecifier::Vector(_)
        | TypeSpecifier::Tag(TagSpecifier::Reference {
            kind: TagKind::Struct | TagKind::Union,
            ..
        }) => false,
        TypeSpecifier::Tag(TagSpecifier::Definition(id)) => unit
            .tag(*id)
            .is_none_or(|tag| tag.value.kind == TagKind::Enum),
        _ => true,
    }
}
