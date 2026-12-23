use super::{
    AllocaLayout, Annotations, ArrayExtent, AsmConstraintLocation, AsmOperandKind, AutoInit,
    BlockLiteral, CTypeTable, Comment, Comments, DllStorage, Evaluation, FloatType, InlineAsm,
    Inlining, Linkage, MemoryEffects, Metadata, Module, NumericType, Parameters, PatternFill,
    RecordKind, SehHandler, Statement, StorageDuration, SymbolAttributes, TargetFeature, TlsModel,
    Type, TypeDefinitionKind, Variable, Visibility,
};
use crate::ReverseOrder;
use crate::{
    Fallthrough,
    ast::{CommentAttach, Loc, MacroInvocations, NodeId, SmeKind, Span},
    options::{StackProtector, ZeroInitPaddingBits},
};
use std::cell::RefCell;
use std::fmt;

pub struct DisplayModule<'a> {
    module: &'a Module,
    show_metadata: bool,
    show_comments: bool,
    show_spans: bool,
    show_macros: bool,
    show_literals: bool,
    show_c_spellings: bool,
    show_sequencing: bool,
    compact: bool,
}

impl Module {
    pub fn display(&self, show_metadata: bool) -> DisplayModule<'_> {
        DisplayModule {
            module: self,
            show_metadata,
            show_comments: false,
            show_spans: false,
            show_macros: false,
            show_literals: false,
            show_c_spellings: true,
            show_sequencing: false,
            compact: false,
        }
    }
}

impl DisplayModule<'_> {
    pub fn with_comments(mut self, show_comments: bool) -> Self {
        self.show_comments = show_comments;
        self
    }

    pub fn compact(mut self) -> Self {
        self.compact = true;
        self
    }

    pub fn with_spans(mut self, show_spans: bool) -> Self {
        self.show_spans = show_spans;
        self
    }

    pub fn with_macros(mut self, show_macros: bool) -> Self {
        self.show_macros = show_macros;
        self
    }

    pub fn with_literals(mut self, show_literals: bool) -> Self {
        self.show_literals = show_literals;
        self
    }

    pub fn with_c_spellings(mut self, show_c_spellings: bool) -> Self {
        self.show_c_spellings = show_c_spellings;
        self
    }

    pub fn with_sequencing(mut self, show_sequencing: bool) -> Self {
        self.show_sequencing = show_sequencing;
        self
    }
}

pub(super) fn locations(f: &mut fmt::Formatter<'_>, spelling: Loc, expansion: Loc) -> fmt::Result {
    write!(
        f,
        " [spelling={}:{}+{}, expansion={}:{}+{}]",
        spelling.file.0,
        spelling.offset,
        spelling.length,
        expansion.file.0,
        expansion.offset,
        expansion.length
    )
}

impl fmt::Display for Linkage {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Internal => "internal",
            Self::External => "external",
        })
    }
}

impl fmt::Display for Visibility {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Default => "default",
            Self::Hidden => "hidden",
            Self::Protected => "protected",
            Self::Internal => "internal",
        })
    }
}

impl fmt::Display for TlsModel {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::GlobalDynamic => "global-dynamic",
            Self::LocalDynamic => "local-dynamic",
            Self::InitialExec => "initial-exec",
            Self::LocalExec => "local-exec",
        })
    }
}

impl fmt::Display for SymbolAttributes {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        if let Some(name) = &self.asm_name {
            write!(f, " [asm_name={name:?}]")?;
        }
        if let Some(visibility) = self.visibility {
            write!(f, " [visibility={visibility}]")?;
        }
        if self.weak {
            f.write_str(" [weak]")?;
        }
        if let Some(target) = &self.alias {
            write!(f, " [alias={target:?}]")?;
        }
        if let Some(target) = &self.weakref {
            write!(f, " [weakref={target:?}]")?;
        }
        if let Some(resolver) = &self.ifunc {
            write!(f, " [ifunc={resolver:?}]")?;
        }
        if let Some(section) = &self.section {
            write!(f, " [section={section:?}]")?;
        }
        if self.used {
            f.write_str(" [used]")?;
        }
        if self.retain {
            f.write_str(" [retain]")?;
        }
        if let Some(model) = self.tls_model {
            write!(f, " [tls_model={model}]")?;
        }
        match self.dll_storage {
            Some(DllStorage::Import) => f.write_str(" [dllimport]")?,
            Some(DllStorage::Export) => f.write_str(" [dllexport]")?,
            None => {}
        }
        if self.selectany {
            f.write_str(" [selectany]")?;
        }
        if let Some(target) = &self.fallback {
            write!(f, " [fallback={target:?}]")?;
        }
        if self.include {
            f.write_str(" [include]")?;
        }
        Ok(())
    }
}

impl fmt::Display for Module {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.display(false).fmt(f)
    }
}

pub(super) fn metadata(
    f: &mut fmt::Formatter<'_>,
    table: Annotations<'_>,
    id: NodeId,
) -> fmt::Result {
    if let Some(entries) = table.metadata.and_then(|table| table.get(&id)) {
        for (key, value) in entries {
            write!(f, " [{key}={value:?}]")?;
        }
    }
    Ok(())
}

pub(super) fn sequencing<T>(
    f: &mut fmt::Formatter<'_>,
    table: Annotations<'_>,
    key: &str,
    span: &Span<T>,
) -> fmt::Result {
    let Some(markers) = span.sequencing.as_ref().filter(|_| table.sequencing) else {
        return Ok(());
    };
    write!(f, " [{key}=\"")?;
    for (index, marker) in markers.iter().enumerate() {
        write!(f, "{}{marker}", if index > 0 { " " } else { "" })?;
    }
    f.write_str("\"]")
}

pub(super) fn macro_sites<T>(
    f: &mut fmt::Formatter<'_>,
    table: Annotations<'_>,
    span: &Span<T>,
) -> fmt::Result {
    let Some(macros) = table.macros else {
        return Ok(());
    };
    for link in span.macro_nesting.iter().flat_map(|nesting| nesting.iter()) {
        let name = &macros.definition(link.expansion).name;
        write!(f, " [macro={name}#{}", link.expansion.0)?;
        macro_site_role(f, link.argument)?;
    }
    Ok(())
}

fn macro_site_role(f: &mut fmt::Formatter<'_>, argument: Option<usize>) -> fmt::Result {
    match argument {
        Some(argument) => write!(f, " arg{argument}]"),
        None => f.write_str(" body]"),
    }
}

fn macro_table(f: &mut fmt::Formatter<'_>, macros: &MacroInvocations) -> fmt::Result {
    for (index, definition) in macros.definitions.iter().enumerate() {
        write!(f, "    macro_definition #{index} {}", definition.name)?;
        if let Some(parameters) = &definition.parameters {
            write!(f, "({})", parameters.join(", "))?;
        }
        if definition.variadic {
            f.write_str(" [variadic]")?;
        }
        writeln!(
            f,
            " [defined={}:{}] = {:?};",
            definition.provenance.file.0, definition.provenance.line, definition.replacement
        )?;
    }
    for (index, expansion) in macros.expansions.iter().enumerate() {
        write!(
            f,
            "    macro_expansion #{index} {} [definition=#{}]",
            macros.definitions[expansion.definition.0 as usize].name, expansion.definition.0
        )?;
        if let Some(spelled) = &expansion.spelled {
            let site = spelled.site;
            write!(f, " [site={}:{}+{}]", site.file.0, site.offset, site.length)?;
            if !spelled.arguments.is_empty() {
                let ranges = spelled
                    .arguments
                    .iter()
                    .map(|argument| format!("{}+{}", argument.offset, argument.length))
                    .collect::<Vec<_>>();
                write!(f, " [arguments={}]", ranges.join(", "))?;
            }
        }
        if let Some(parent) = expansion.parent {
            write!(f, " [parent=#{}]", parent.0)?;
        }
        if expansion.empty {
            f.write_str(" [empty]")?;
        }
        if let Some(condition) = &expansion.asserted {
            write!(f, " [asserts={condition:?}]")?;
        }
        if let Some(cover) = &expansion.cover {
            write!(f, " [covers={}]", cover.label())?;
        }
        for argument in &expansion.argument_uses {
            write!(f, " [arg{}={}]", argument.argument, argument.cover.label())?;
        }
        writeln!(f, ";")?;
    }
    Ok(())
}

fn asm_attributes(f: &mut fmt::Formatter<'_>, asm: &InlineAsm) -> fmt::Result {
    if let Some(dialect) = asm.dialect {
        write!(f, " [dialect={}]", dialect.as_str())?;
    }
    if let Some(options) = asm.options.map(|options| options.to_string())
        && !options.is_empty()
    {
        write!(f, " [options={options}]")?;
    }
    let alternatives = asm
        .operands
        .first()
        .map_or(0, |operand| operand.constraint.alternatives.len());
    match asm.alternative {
        Some(alternative) if alternatives > 1 => write!(f, " [alternative={alternative}]"),
        None if alternatives > 0 => f.write_str(" [alternative=none]"),
        _ => Ok(()),
    }
}

struct Printer<'a> {
    metadata: Option<&'a Metadata>,
    macros: Option<&'a MacroInvocations>,
    c_types: Option<&'a CTypeTable>,
    comments: Option<&'a Comments>,
    show_comments: bool,
    sequencing: bool,
    compact: bool,
    block_functions: RefCell<Vec<String>>,
}

impl DisplayModule<'_> {
    fn metadata(&self) -> Metadata {
        let mut table = if self.show_metadata {
            self.module.metadata.clone()
        } else {
            Metadata::default()
        };
        let c_types = &self.module.c_types;
        for (id, c) in c_types.nodes.iter().filter(|_| self.show_c_spellings) {
            let shown = table
                .get(id)
                .is_some_and(|entries| entries.iter().any(|(key, _)| key == "c"));
            if !shown && let Some(spelling) = c_types.written_spelling(*c) {
                table.entry(*id).or_default().push(("c".into(), spelling));
            }
        }
        if self.show_literals {
            for (id, spelling) in &self.module.literal_spellings {
                table
                    .entry(*id)
                    .or_default()
                    .push(("literal".into(), spelling.text.clone()));
            }
        }
        if self.show_macros {
            for (id, cast) in &self.module.macro_written_casts {
                table
                    .entry(*id)
                    .or_default()
                    .push(("macro_cast".into(), cast.ty.to_string()));
            }
            for (id, wraps) in &self.module.macro_values {
                let entries = table.entry(*id).or_default();
                for wrap in wraps {
                    entries.push(match wrap {
                        super::MacroWrap::Value(expansion) => {
                            ("macro_value".into(), format!("#{}", expansion.0))
                        }
                        super::MacroWrap::Argument {
                            expansion,
                            argument,
                        } => ("macro_arg".into(), format!("#{}.{argument}", expansion.0)),
                    });
                }
            }
        }
        table
    }

    fn printer<'a>(&'a self, metadata: &'a Metadata) -> Printer<'a> {
        Printer {
            metadata: Some(metadata),
            macros: self.show_macros.then_some(&self.module.macros),
            c_types: self.show_c_spellings.then_some(&self.module.c_types),
            comments: self.show_comments.then_some(&self.module.comments),
            show_comments: self.show_comments,
            sequencing: self.show_sequencing,
            compact: self.compact,
            block_functions: RefCell::default(),
        }
    }
}

pub(super) fn block_function(
    block: &BlockLiteral,
    table: Annotations<'_>,
    compact: bool,
) -> String {
    struct Rendered<'a> {
        block: &'a BlockLiteral,
        printer: Printer<'a>,
    }
    impl fmt::Display for Rendered<'_> {
        fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
            let function = &self.block.function;
            write!(f, "block_fn %{}(", function.id.0)?;
            parameter_list(f, &function.parameters, self.printer.table())?;
            f.write_str(") -> ")?;
            match &function.return_type {
                Some(ty) => write!(f, "{ty}")?,
                None => f.write_str("void")?,
            }
            writeln!(f, " {{")?;
            self.printer
                .statements(f, function.body.as_deref().unwrap_or_default(), 4)?;
            f.write_str("}")
        }
    }
    Rendered {
        block,
        printer: Printer {
            metadata: table.metadata,
            macros: table.macros,
            c_types: None,
            comments: None,
            show_comments: false,
            sequencing: table.sequencing,
            compact,
            block_functions: RefCell::default(),
        },
    }
    .to_string()
}

pub struct DisplayStatement<'a> {
    statement: &'a Span<Statement>,
}

impl Span<Statement> {
    pub fn display(&self) -> DisplayStatement<'_> {
        DisplayStatement { statement: self }
    }
}

struct StatementLines<'a>(&'a Span<Statement>);

impl fmt::Display for StatementLines<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        Printer {
            metadata: None,
            macros: None,
            c_types: None,
            comments: None,
            show_comments: false,
            sequencing: false,
            compact: false,
            block_functions: RefCell::default(),
        }
        .statements(f, std::slice::from_ref(self.0), 0)
    }
}

impl fmt::Display for DisplayStatement<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(StatementLines(self.statement).to_string().trim_end())
    }
}

impl Printer<'_> {
    fn table(&self) -> Annotations<'_> {
        Annotations {
            metadata: self.metadata,
            macros: self.macros,
            sequencing: self.sequencing,
            block_functions: Some(&self.block_functions),
        }
    }

    fn statement_annotations(
        &self,
        f: &mut fmt::Formatter<'_>,
        statement: &Span<Statement>,
    ) -> fmt::Result {
        metadata(f, self.table(), statement.id)?;
        macro_sites(f, self.table(), statement)?;
        sequencing(f, self.table(), "statement_sequencing", statement)
    }

    fn owned(
        &self,
        f: &mut fmt::Formatter<'_>,
        id: NodeId,
        indent: usize,
        owner: Option<&str>,
    ) -> fmt::Result {
        let Some(owned) = self.comments.and_then(|comments| comments.owned.get(&id)) else {
            return Ok(());
        };
        for comment in owned.iter() {
            write!(f, "{:indent$}", "")?;
            if let Some(owner) = owner {
                write!(f, "{owner} ")?;
            }
            write!(f, "{}", comment.value)?;
            locations(f, comment.spelling, comment.expansion)?;
            writeln!(f, ";")?;
        }
        Ok(())
    }

    fn variable(&self, f: &mut fmt::Formatter<'_>, variable: &Variable) -> fmt::Result {
        write!(
            f,
            "%{} {}: {}{} [storage={}]",
            variable.id.0,
            variable.name,
            variable.access.prefix(),
            variable.ty,
            match variable.storage {
                StorageDuration::Automatic => "automatic",
                StorageDuration::Static => "static",
                StorageDuration::Thread => "thread",
            }
        )?;
        if variable.restrict {
            f.write_str(" [restrict]")?;
        }
        if variable.is_const {
            f.write_str(" [const]")?;
        }
        if variable.constexpr {
            f.write_str(" [constexpr]")?;
        }
        if variable.byref {
            f.write_str(" [byref]")?;
        }
        if let Some(alignment) = variable.alignment {
            write!(f, " [align={alignment}]")?;
        }
        if let Some(function) = variable.cleanup {
            write!(f, " [cleanup=%{}]", function.0)?;
        }
        if let Some(register) = &variable.register {
            write!(f, " [register={:?}]", register.spelling)?;
        }
        match variable.auto_init {
            Some(AutoInit::Zero) => f.write_str(" [auto_init=zero]")?,
            Some(AutoInit::Pattern(PatternFill::Typed { integer, floating })) => write!(
                f,
                " [auto_init=pattern(typed, integer={integer:#04x}, floating={floating:#04x})]"
            )?,
            Some(AutoInit::Pattern(PatternFill::ValueBits(byte))) => {
                write!(f, " [auto_init=pattern(value_bits={byte:#04x})]")?;
            }
            None => {}
        }
        if let Some(value) = &variable.initializer {
            write!(
                f,
                " = {}",
                value
                    .display_metadata(false, self.table())
                    .with_compact(self.compact)
            )?;
        }
        Ok(())
    }

    fn evaluation(
        &self,
        f: &mut fmt::Formatter<'_>,
        evaluation: &Evaluation,
        indent: usize,
    ) -> fmt::Result {
        if evaluation.statements.is_empty() {
            return write!(
                f,
                "{}",
                evaluation
                    .value
                    .display_metadata(false, self.table())
                    .with_compact(self.compact)
            );
        }
        writeln!(f, "{{")?;
        self.statements(f, &evaluation.statements, indent + 4)?;
        writeln!(
            f,
            "{:width$}yield {};",
            "",
            evaluation
                .value
                .display_metadata(false, self.table())
                .with_compact(self.compact),
            width = indent + 4
        )?;
        write!(f, "{:indent$}}}", "")
    }

    fn asm_sections(
        &self,
        f: &mut fmt::Formatter<'_>,
        asm: &InlineAsm,
        indent: usize,
    ) -> fmt::Result {
        if !asm.pieces.is_empty() {
            write!(f, "{:indent$}template:", "")?;
            for piece in &asm.pieces {
                write!(f, " {piece}")?;
            }
            writeln!(f, ";")?;
        }
        for (index, operand) in asm.operands.iter().enumerate() {
            write!(f, "{:indent$}{} {index}", "", operand.direction().as_str())?;
            if let Some(name) = &operand.name {
                write!(f, " [{name}]")?;
            }
            if !operand.constraint.alternatives.is_empty() {
                write!(f, " {} [", operand.constraint)?;
                for (index, alternative) in operand.constraint.alternatives.iter().enumerate() {
                    if index > 0 {
                        f.write_str(", ")?;
                    }
                    write!(f, "{alternative}")?;
                }
                f.write_str("]")?;
            }
            let chosen = asm
                .alternative
                .and_then(|alternative| operand.constraint.alternatives.get(alternative));
            let offered = chosen.map_or(0, |alternative| match &alternative.location {
                AsmConstraintLocation::Letters { classes, .. } => classes.len(),
                AsmConstraintLocation::HardRegister(_) | AsmConstraintLocation::Matching(_) => 1,
            });
            let pinned = matches!(operand.selected, Some(super::AsmOperandClass::Explicit(_)))
                && chosen.is_some_and(|alternative| match &alternative.location {
                    AsmConstraintLocation::Letters { classes, .. } => !classes
                        .iter()
                        .any(|class| matches!(class, super::AsmOperandClass::Explicit(_))),
                    _ => false,
                });
            if let Some(selected) = &operand.selected
                && (offered > 1 || pinned)
            {
                write!(f, " -> {selected}")?;
            }
            if let Some(width) = operand.width {
                write!(f, " width {width}")?;
            }
            if let Some(address) = operand.address {
                write!(f, " at<offset={}>(%{})", address.offset, address.binding.0)?;
            }
            let (place, input) = match &operand.kind {
                AsmOperandKind::In(value) => (None, Some(value)),
                AsmOperandKind::InPlace(place) => (Some(place), None),
                AsmOperandKind::Symbol(symbol) => {
                    writeln!(f, " sym<offset={}>(%{});", symbol.offset, symbol.binding.0)?;
                    continue;
                }
                AsmOperandKind::Out { place, .. } => (Some(place), None),
                AsmOperandKind::Memory { place, access } => {
                    write!(f, " mem<{}>", access.as_str())?;
                    (Some(place), None)
                }
                AsmOperandKind::InOut { place, input, .. } => {
                    (Some(place), input.as_ref().map(|input| &input.value))
                }
            };
            if let Some(place) = place {
                write!(
                    f,
                    " place<{}{}>({})",
                    place.ty,
                    place.access,
                    place.display_mode(self.compact, self.table())
                )?;
            }
            if let Some(value) = input {
                write!(
                    f,
                    "{} {}",
                    if place.is_some() { " from" } else { "" },
                    value
                        .display_metadata(false, self.table())
                        .with_compact(self.compact)
                )?;
            }
            writeln!(f, ";")?;
        }
        if !asm.rejected.is_empty() {
            write!(f, "{:indent$}rejected:", "")?;
            for (index, rejection) in asm.rejected.iter().enumerate() {
                write!(f, "{} {rejection}", if index > 0 { "," } else { "" })?;
            }
            writeln!(f, ";")?;
        }
        if !asm.clobbers.is_empty() {
            write!(f, "{:indent$}clobbers:", "")?;
            for (index, clobber) in asm.clobbers.iter().enumerate() {
                write!(f, "{} {clobber}", if index > 0 { "," } else { "" })?;
            }
            writeln!(f, ";")?;
        }
        if !asm.labels.is_empty() {
            write!(f, "{:indent$}labels:", "")?;
            for (index, label) in asm.labels.iter().enumerate() {
                write!(f, "{} %{}", if index > 0 { "," } else { "" }, label.0)?;
            }
            writeln!(f, ";")?;
        }
        Ok(())
    }

    fn statements(
        &self,
        f: &mut fmt::Formatter<'_>,
        body: &[Span<Statement>],
        indent: usize,
    ) -> fmt::Result {
        let mut pending = None;
        for statement in body {
            if let Some(mark) = pending.take() {
                self.block_functions_since(f, mark, indent)?;
            }
            if matches!(statement.value, Statement::Comment(_)) && !self.show_comments {
                continue;
            }
            pending = Some(self.block_functions.borrow().len());
            write!(f, "{:indent$}", "")?;
            match &statement.value {
                Statement::Comment(comment) => {
                    write!(f, "{comment}")?;
                    locations(f, statement.spelling, statement.expansion)?;
                }
                Statement::Temporary {
                    id,
                    ty,
                    initializer,
                    unsequenced,
                } => {
                    let order = if *unsequenced { ", unsequenced" } else { "" };
                    write!(f, "let %{}: {} [synthetic{order}]", id.0, ty)?;
                    if let Some(value) = initializer {
                        write!(
                            f,
                            " = {}",
                            value
                                .display_metadata(false, self.table())
                                .with_compact(self.compact)
                        )?;
                    }
                }
                Statement::Let(variable) => {
                    f.write_str("let ")?;
                    self.variable(f, variable)?;
                }
                Statement::Write {
                    place,
                    value,
                    ordering,
                    unsequenced,
                } => {
                    write!(f, "write<{}{}", place.ty, place.access)?;
                    if *unsequenced {
                        f.write_str(", unsequenced")?;
                    }
                    super::atomic::format_ordering(f, ordering.as_ref(), self.compact)?;
                    write!(
                        f,
                        ">({}, {})",
                        place.display_mode(self.compact, self.table()),
                        value
                            .display_metadata(false, self.table())
                            .with_compact(self.compact)
                    )?;
                    if let Some(spelling) = self.c_types.and_then(|table| {
                        table.place(place).and_then(|c| table.written_spelling(c))
                    }) {
                        write!(f, " [c={spelling:?}]")?;
                    }
                }
                Statement::Fence { ordering, scope } => write!(
                    f,
                    "fence<scope={scope}, order={}{}>",
                    ordering.order.display_mode(self.compact),
                    super::atomic::SyncScopeAttribute(&ordering.scope, self.compact)
                )?,
                Statement::Assert {
                    condition,
                    message,
                    debug_only,
                } => {
                    f.write_str(if *debug_only {
                        "debug_assert("
                    } else {
                        "assert("
                    })?;
                    match condition {
                        Some(condition) => write!(
                            f,
                            "{}",
                            condition
                                .display_metadata(false, self.table())
                                .with_compact(self.compact)
                        )?,
                        None => f.write_str("false")?,
                    }
                    if let Some(message) = message {
                        write!(f, ", {message:?}")?;
                    }
                    f.write_str(")")?;
                }
                Statement::Expression(value) => write!(
                    f,
                    "{}",
                    value
                        .display_metadata(false, self.table())
                        .with_compact(self.compact)
                )?,
                Statement::Return(Some(value)) => write!(
                    f,
                    "return {}",
                    value
                        .display_metadata(false, self.table())
                        .with_compact(self.compact)
                )?,
                Statement::Return(None) => f.write_str("return")?,
                Statement::If {
                    init,
                    condition,
                    then_body,
                    else_body,
                    folded,
                } => {
                    write!(
                        f,
                        "if {}",
                        condition
                            .display_metadata(false, self.table())
                            .with_compact(self.compact)
                    )?;
                    if let Some(folded) = folded {
                        write!(f, " [folded={folded}]")?;
                    }
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    if !init.is_empty() {
                        writeln!(f, "{:indent$}    init:", "")?;
                        self.statements(f, init, indent + 8)?;
                    }
                    self.statements(f, then_body, indent + 4)?;
                    if let Some(body) = else_body {
                        writeln!(f, "{:indent$}else", "")?;
                        self.statements(f, body, indent + 4)?;
                    }
                    continue;
                }
                Statement::While {
                    id,
                    condition,
                    body,
                } => {
                    write!(f, "while %{} ", id.0)?;
                    self.evaluation(f, condition, indent)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    continue;
                }
                Statement::DoWhile {
                    id,
                    body,
                    condition,
                } => {
                    write!(f, "do %{}", id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    write!(f, "{:indent$}while ", "")?;
                    self.evaluation(f, condition, indent)?;
                    writeln!(f, ";")?;
                    continue;
                }
                Statement::For {
                    id,
                    init,
                    condition,
                    increment,
                    body,
                } => {
                    write!(f, "for %{}", id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    writeln!(f, "{:indent$}    init:", "")?;
                    self.statements(f, init, indent + 8)?;
                    write!(f, "{:indent$}    condition: ", "")?;
                    if let Some(value) = condition {
                        self.evaluation(f, value, indent + 4)?;
                    } else {
                        f.write_str("omitted")?;
                    }
                    writeln!(f)?;
                    write!(f, "{:indent$}    increment: ", "")?;
                    if let Some(value) = increment {
                        self.evaluation(f, value, indent + 4)?;
                    } else {
                        f.write_str("omitted")?;
                    }
                    writeln!(f)?;
                    writeln!(f, "{:indent$}    body:", "")?;
                    self.statements(f, body, indent + 8)?;
                    continue;
                }
                Statement::Break(id) => write!(f, "break %{}", id.0)?,
                Statement::Continue(id) => write!(f, "continue %{}", id.0)?,
                Statement::Switch {
                    id,
                    init,
                    discriminant,
                    body,
                    folded,
                } => {
                    write!(
                        f,
                        "switch %{} {}",
                        id.0,
                        discriminant
                            .display_metadata(false, self.table())
                            .with_compact(self.compact)
                    )?;
                    match folded {
                        Some(super::Number::Integer(value)) => write!(f, " [folded={value}]")?,
                        Some(super::Number::SignedInteger(value)) => {
                            write!(f, " [folded={value}]")?
                        }
                        Some(_) | None => {}
                    }
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    if !init.is_empty() {
                        writeln!(f, "{:indent$}    init:", "")?;
                        self.statements(f, init, indent + 8)?;
                    }
                    self.statements(f, body, indent + 4)?;
                    continue;
                }
                Statement::Case {
                    switch,
                    start,
                    end,
                    body,
                } => {
                    write!(
                        f,
                        "case %{} {}",
                        switch.0,
                        start
                            .display_metadata(false, self.table())
                            .with_compact(self.compact)
                    )?;
                    if let Some(end) = end {
                        write!(
                            f,
                            " ... {}",
                            end.display_metadata(false, self.table())
                                .with_compact(self.compact)
                        )?;
                    }
                    f.write_str(":")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    continue;
                }
                Statement::Default { switch, body } => {
                    write!(f, "default %{}:", switch.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    continue;
                }
                Statement::Null => {}
                Statement::Goto(id) => write!(f, "goto %{}", id.0)?,
                Statement::ComputedGoto(value) => write!(
                    f,
                    "goto *{}",
                    value
                        .display_metadata(false, self.table())
                        .with_compact(self.compact)
                )?,
                Statement::Label { id, name, body } => {
                    write!(f, "label %{} {name}:", id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    continue;
                }
                Statement::SehTry { id, body, handler } => {
                    write!(f, "seh_try %{}", id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    writeln!(f, "{:indent$}    body:", "")?;
                    self.statements(f, body, indent + 8)?;
                    match handler {
                        SehHandler::Except { filter, body } => {
                            write!(f, "{:indent$}    except ", "")?;
                            self.evaluation(f, filter, indent + 4)?;
                            writeln!(f, ":")?;
                            self.statements(f, body, indent + 8)?;
                        }
                        SehHandler::Finally(body) => {
                            writeln!(f, "{:indent$}    finally:", "")?;
                            self.statements(f, body, indent + 8)?;
                        }
                    }
                    continue;
                }
                Statement::SehLeave(id) => write!(f, "seh_leave %{}", id.0)?,
                Statement::OmpParallel(region) => {
                    f.write_str("omp_parallel")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    for (label, value) in [
                        ("num_threads", &region.num_threads),
                        ("if", &region.condition),
                    ] {
                        if let Some(value) = value {
                            writeln!(
                                f,
                                "{:indent$}    {label}: {}",
                                "",
                                value
                                    .display_metadata(false, self.table())
                                    .with_compact(self.compact)
                            )?;
                        }
                    }
                    if !region.shared.is_empty() {
                        let shared = region
                            .shared
                            .iter()
                            .map(|shared| format!("%{}", shared.binding.0))
                            .collect::<Vec<_>>()
                            .join(", ");
                        writeln!(f, "{:indent$}    shared: {shared}", "")?;
                    }
                    for private in &region.private {
                        let kind = if private.firstprivate {
                            "firstprivate"
                        } else {
                            "private"
                        };
                        write!(f, "{:indent$}    {kind} %{}: ", "", private.original.0)?;
                        self.variable(f, &private.copy)?;
                        writeln!(f)?;
                    }
                    writeln!(f, "{:indent$}    body:", "")?;
                    self.statements(f, &region.body, indent + 8)?;
                    continue;
                }
                Statement::OmpFor(region) => {
                    write!(f, "omp_for %{}", region.id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    let value = |value: &super::Value| {
                        value
                            .display_metadata(false, self.table())
                            .with_compact(self.compact)
                            .to_string()
                    };
                    if let Some(schedule) = &region.schedule {
                        write!(
                            f,
                            "{:indent$}    schedule: {}",
                            "",
                            schedule.kind.spelling()
                        )?;
                        if let Some(modifier) = schedule.modifier {
                            write!(f, " {}", modifier.spelling())?;
                        }
                        if let Some(chunk) = &schedule.chunk {
                            write!(f, ", chunk {}", value(chunk))?;
                        }
                        writeln!(f)?;
                    }
                    if region.nowait {
                        writeln!(f, "{:indent$}    nowait", "")?;
                    }
                    for private in &region.private {
                        let kind = if private.firstprivate {
                            "firstprivate"
                        } else {
                            "private"
                        };
                        write!(f, "{:indent$}    {kind} %{}: ", "", private.original.0)?;
                        self.variable(f, &private.copy)?;
                        writeln!(f)?;
                    }
                    for nested in &region.loops {
                        write!(f, "{:indent$}    loop ", "")?;
                        self.variable(f, &nested.variable)?;
                        writeln!(f)?;
                        writeln!(f, "{:indent$}        lower: {}", "", value(&nested.lower))?;
                        writeln!(
                            f,
                            "{:indent$}        condition: {} {}",
                            "",
                            nested.compare,
                            value(&nested.upper)
                        )?;
                        let direction = if nested.decrement { "sub" } else { "add" };
                        writeln!(
                            f,
                            "{:indent$}        step: {direction} {}",
                            "",
                            value(&nested.step)
                        )?;
                    }
                    writeln!(f, "{:indent$}    body:", "")?;
                    self.statements(f, &region.body, indent + 8)?;
                    continue;
                }
                Statement::Asm(asm) => {
                    f.write_str("asm")?;
                    if asm.volatile {
                        f.write_str(" volatile")?;
                    }
                    if asm.inline {
                        f.write_str(" inline")?;
                    }
                    if asm.goto {
                        f.write_str(" goto")?;
                    }
                    write!(f, " {:?}", asm.template)?;
                    asm_attributes(f, asm)?;
                    if !asm.has_sections() {
                        self.statement_annotations(f, statement)?;
                        writeln!(f, ";")?;
                        continue;
                    }
                    f.write_str(" {")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.asm_sections(f, asm, indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
                Statement::MacroExpansion { expansion, body } => {
                    write!(f, "macro_body #{} {{", expansion.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
                Statement::Block(body) => {
                    f.write_str("{")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
                Statement::Defer(body) => {
                    f.write_str("defer {")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
                Statement::LabeledBlock { id, body } => {
                    write!(f, "block %{} {{", id.0)?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, body, indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
                Statement::NestedFunction(nested) => {
                    let function = &nested.function;
                    write!(f, "nested_fn %{} @{}(", function.id.0, function.name)?;
                    parameter_list(f, &function.parameters, self.table())?;
                    f.write_str(") -> ")?;
                    match &function.return_type {
                        Some(ty) => write!(f, "{ty}")?,
                        None => f.write_str("void")?,
                    }
                    f.write_str(" [captures=")?;
                    for (index, capture) in nested.captures.iter().enumerate() {
                        if index > 0 {
                            f.write_str(", ")?;
                        }
                        write!(f, "%{}: {}", capture.id.0, capture.ty)?;
                    }
                    f.write_str("] {")?;
                    self.statement_annotations(f, statement)?;
                    writeln!(f)?;
                    self.statements(f, function.body.as_deref().unwrap_or_default(), indent + 4)?;
                    writeln!(f, "{:indent$}}}", "")?;
                    continue;
                }
            }
            self.statement_annotations(f, statement)?;
            writeln!(f, ";")?;
        }
        if let Some(mark) = pending {
            self.block_functions_since(f, mark, indent)?;
        }
        Ok(())
    }

    fn block_functions_since(
        &self,
        f: &mut fmt::Formatter<'_>,
        mark: usize,
        indent: usize,
    ) -> fmt::Result {
        let rendered: Vec<String> = self.block_functions.borrow_mut().drain(mark..).collect();
        for function in rendered {
            for line in function.lines() {
                writeln!(f, "{:indent$}{line}", "")?;
            }
        }
        Ok(())
    }
}

fn parameter_list(
    f: &mut fmt::Formatter<'_>,
    parameters: &Parameters,
    table: Annotations<'_>,
) -> fmt::Result {
    match parameters {
        Parameters::Unprototyped => f.write_str("unprototyped")?,
        Parameters::Prototype { fixed, variadic } => {
            for (index, parameter) in fixed.iter().enumerate() {
                if index != 0 {
                    f.write_str(", ")?;
                }
                write!(
                    f,
                    "%{} {}: {}{}",
                    parameter.value.id.0,
                    parameter.name.as_deref().unwrap_or("<unnamed>"),
                    parameter.access.prefix(),
                    parameter.ty
                )?;
                if parameter.restrict {
                    f.write_str(" [restrict]")?;
                }
                if parameter.value.is_const {
                    f.write_str(" [const]")?;
                }
                if let Some(array) = parameter.value.array
                    && (array.guaranteed || array.extent != ArrayExtent::Unspecified)
                {
                    write!(f, " {array}")?;
                }
                metadata(f, table, parameter.id)?;
            }
            if *variadic {
                write!(f, "{}...", if fixed.is_empty() { "" } else { ", " })?;
            }
        }
    }
    Ok(())
}

impl fmt::Display for Comment {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let attach = match self.attach {
            CommentAttach::Leading => "leading",
            CommentAttach::Trailing => "trailing",
            CommentAttach::Detached => "detached",
        };
        let doc = if self.doc { " doc" } else { "" };
        write!(f, "comment {attach}{doc} {:?}", self.text.join("\n"))
    }
}

impl fmt::Display for DisplayModule<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let table = self.metadata();
        let printer = self.printer(&table);
        writeln!(f, "module {{")?;
        if self.show_comments {
            for detached in &self.module.comments.detached {
                let comment = &detached.comment;
                write!(f, "    {}", comment.value)?;
                locations(f, comment.spelling, comment.expansion)?;
                writeln!(f, ";")?;
            }
        }
        let target = &self.module.target;
        writeln!(f, "    target \"{}\" {{", target.triple)?;
        writeln!(f, "        endian = {};", target.endian.as_str())?;
        writeln!(
            f,
            "        pointer [size={}, align={}];",
            target.pointer.size_bytes, target.pointer.alignment_bytes
        )?;
        writeln!(
            f,
            "        stack_alignment = {};",
            target.abi.preferred_stack_alignment
        )?;
        if target.code16 {
            writeln!(f, "        code16;")?;
        }
        if let Some(alignment) = target.nondefault_bit_precise_alignment() {
            writeln!(f, "        bit_precise_align = {alignment};")?;
        }
        writeln!(
            f,
            "        long_double = {};",
            target.long_double.float_type()
        )?;
        for (names, ty) in [
            ("bool", Type::Bool),
            ("i8, u8", Type::integer(8, true)),
            ("i16, u16", Type::integer(16, true)),
            ("i32, u32", Type::integer(32, true)),
            ("i64, u64", Type::integer(64, true)),
            ("i128, u128", Type::integer(128, true)),
            ("bf16", Type::Numeric(NumericType::Float(FloatType::BF16))),
            ("f16", Type::Numeric(NumericType::Float(FloatType::F16))),
            ("f32", Type::Numeric(NumericType::Float(FloatType::F32))),
            ("f64", Type::Numeric(NumericType::Float(FloatType::F64))),
            ("f80", Type::Numeric(NumericType::Float(FloatType::F80))),
            ("f128", Type::Numeric(NumericType::Float(FloatType::F128))),
            ("d32", Type::Numeric(NumericType::Float(FloatType::D32))),
            ("d64", Type::Numeric(NumericType::Float(FloatType::D64))),
            ("d128", Type::Numeric(NumericType::Float(FloatType::D128))),
        ] {
            if let Ok(layout) = target.storage_of(ty) {
                writeln!(
                    f,
                    "        storage {names} [size={}, align={}];",
                    layout.size_bytes, layout.alignment_bytes
                )?;
            }
        }
        writeln!(f, "    }}")?;
        if !self.module.hosted {
            writeln!(f, "    freestanding;")?;
        }
        if self.module.nostdinc {
            writeln!(f, "    nostdinc;")?;
        }
        if self.module.null_pointer_is_valid {
            writeln!(f, "    null_pointer_is_valid;")?;
        }
        if self.module.zero_init_padding_bits != ZeroInitPaddingBits::Standard {
            writeln!(
                f,
                "    zero_init_padding_bits = {};",
                self.module.zero_init_padding_bits.spelling()
            )?;
        }
        writeln!(
            f,
            "    atomic_layout = {};",
            self.module.atomic_layout.spelling()
        )?;
        if self.module.alloca != AllocaLayout::default() {
            writeln!(
                f,
                "    alloca [padding={}, align={}];",
                self.module.alloca.padding, self.module.alloca.alignment
            )?;
        }
        let machine = self.module.machine;
        let facts: Vec<String> = [
            machine
                .code_model
                .map(|model| format!("code_model={}", model.spelling())),
            machine.pic.map(|pic| match pic.level {
                0 => "pic=none".to_string(),
                level if pic.executable => format!("pie={level}"),
                level => format!("pic={level}"),
            }),
            machine
                .red_zone
                .map(|on| format!("red_zone={}", if on { "on" } else { "off" })),
            machine
                .omit_frame_pointer
                .map(|omit| format!("frame_pointer={}", if omit { "omit" } else { "keep" })),
            machine.cf_protection.map(|bits| {
                let level = ["none", "branch", "return", "full"][usize::from(bits & 3)];
                match bits & 8 {
                    0 => format!("cf_protection={level}"),
                    _ if bits & 3 == 0 => "cf_protection=check".to_string(),
                    _ => format!("cf_protection={level}+check"),
                }
            }),
            machine
                .indirect_branch_cs_prefix
                .then(|| "indirect_branch_cs_prefix".to_string()),
            machine.retpoline.then(|| "retpoline".to_string()),
            machine
                .function_return_thunk_extern
                .then(|| "function_return=thunk_extern".to_string()),
            machine.stack_protector.map(|level| {
                let level = match level {
                    StackProtector::Off => "off",
                    StackProtector::On => "on",
                    StackProtector::Strong => "strong",
                    StackProtector::All => "all",
                    StackProtector::Explicit => "explicit",
                };
                format!("stack_protector={level}")
            }),
            machine
                .stack_protector_guard
                .then(|| "stack_protector_guard".to_string()),
            machine
                .sanitize
                .map(|sanitizer| format!("sanitize={}", sanitizer.name())),
            machine
                .reg_struct_return
                .then(|| "reg_struct_return".to_string()),
            (machine.regparm > 0).then(|| format!("regparm={}", machine.regparm)),
        ]
        .into_iter()
        .flatten()
        .collect();
        if !facts.is_empty() {
            writeln!(f, "    machine [{}];", facts.join(", "))?;
        }
        for asm in &self.module.asm {
            write!(f, "    asm {:?}", asm.template)?;
            asm_attributes(f, asm)?;
            if asm.has_sections() {
                f.write_str(" {")?;
                metadata(f, printer.table(), asm.id)?;
                writeln!(f)?;
                printer.asm_sections(f, asm, 8)?;
                writeln!(f, "    }}")?;
            } else {
                metadata(f, printer.table(), asm.id)?;
                writeln!(f, ";")?;
            }
        }
        for option in &self.module.linker_options {
            writeln!(f, "    linker {option:?};")?;
        }
        for definition in &self.module.types {
            printer.owned(f, definition.id, 4, None)?;
            write!(f, "    type @type{}", definition.value.id.0)?;
            if let Some(name) = &definition.name {
                write!(f, " {name}")?;
            }
            match &definition.kind {
                TypeDefinitionKind::Alias(ty) => write!(f, " = {ty}")?,
                TypeDefinitionKind::Record {
                    kind,
                    fields,
                    layout,
                } => {
                    write!(
                        f,
                        " = {}",
                        match kind {
                            RecordKind::Struct => "struct",
                            RecordKind::Union => "union",
                        }
                    )?;
                    if let Some(fields) = fields {
                        writeln!(f, " {{")?;
                        for (index, field) in fields.iter().enumerate() {
                            printer.owned(f, field.id, 8, None)?;
                            write!(
                                f,
                                "        field{index} {}: {}{}{}",
                                field.name.as_deref().unwrap_or("<anonymous>"),
                                if field.is_const { "const " } else { "" },
                                field.access.prefix(),
                                field.ty
                            )?;
                            if let Some(width) = field.bit_width {
                                write!(f, " : {width}")?;
                            }
                            metadata(f, printer.table(), field.id)?;
                            writeln!(f, ";")?;
                        }
                        f.write_str("    }")?;
                    } else {
                        f.write_str(" incomplete")?;
                    }
                    if let Some(layout) = layout {
                        write!(
                            f,
                            " [size={}, align={}, offsets={:?}",
                            layout.size, layout.align, layout.offsets
                        )?;
                        if layout.bit_offsets.iter().any(Option::is_some) {
                            write!(f, ", bit_offsets={:?}", layout.bit_offsets)?;
                        }
                        if !layout.bit_units.is_empty() {
                            let units: Vec<_> = layout
                                .bit_units
                                .iter()
                                .map(|unit| (unit.offset, unit.size))
                                .collect();
                            write!(f, ", bit_units={units:?}")?;
                        }
                        if layout.field_units.iter().any(Option::is_some) {
                            write!(f, ", field_units={:?}", layout.field_units)?;
                        }
                        if layout.underaligned.contains(&true) {
                            let fields: Vec<_> = layout
                                .underaligned
                                .iter()
                                .enumerate()
                                .filter_map(|(index, &under)| under.then_some(index))
                                .collect();
                            write!(f, ", underaligned={fields:?}")?;
                        }
                        if let Some(order) = layout.reverse_order {
                            let key = match order {
                                ReverseOrder::Members(_) => "order",
                                ReverseOrder::BitFields(_) => "bit_order",
                            };
                            write!(f, ", {key}={}", order.endian().as_str())?;
                        }
                        f.write_str("]")?;
                    }
                }
                TypeDefinitionKind::Enum {
                    underlying,
                    enumerators,
                    layout,
                } => {
                    f.write_str(" = enum")?;
                    if let Some(underlying) = underlying {
                        write!(f, " : {underlying}")?;
                    }
                    if let Some(enumerators) = enumerators {
                        writeln!(f, " {{")?;
                        for enumerator in enumerators {
                            printer.owned(f, enumerator.id, 8, None)?;
                            write!(
                                f,
                                "        %{} {} = {}",
                                enumerator.value.id.0,
                                enumerator.name,
                                enumerator
                                    .value
                                    .value
                                    .display_metadata(false, printer.table())
                                    .with_compact(self.compact)
                            )?;
                            metadata(f, printer.table(), enumerator.id)?;
                            writeln!(f, ";")?;
                        }
                        f.write_str("    }")?;
                    } else {
                        f.write_str(" incomplete")?;
                    }
                    if let Some(layout) = layout {
                        write!(
                            f,
                            " [size={}, align={}]",
                            layout.size_bytes, layout.alignment_bytes
                        )?;
                    }
                }
            }
            metadata(f, printer.table(), definition.id)?;
            if self.show_spans {
                locations(f, definition.spelling, definition.expansion)?;
            }
            writeln!(f, ";")?;
        }
        for global in &self.module.globals {
            printer.owned(f, global.id, 4, None)?;
            write!(
                f,
                "    {} ",
                if global.definition {
                    "global"
                } else {
                    "extern"
                }
            )?;
            printer.variable(f, &global.variable)?;
            write!(f, " [linkage={}]{}", global.linkage, global.symbol)?;
            if global.common {
                f.write_str(" [common]")?;
            }
            metadata(f, printer.table(), global.id)?;
            if self.show_spans {
                locations(f, global.spelling, global.expansion)?;
            }
            writeln!(f, ";")?;
            printer.block_functions_since(f, 0, 4)?;
        }
        for function in &self.module.functions {
            printer.owned(f, function.id, 4, None)?;
            if let Parameters::Prototype { fixed, .. } = &function.parameters {
                for parameter in fixed {
                    let owner =
                        format!("param {}", parameter.name.as_deref().unwrap_or("<unnamed>"));
                    printer.owned(f, parameter.id, 4, Some(&owner))?;
                }
            }
            write!(f, "    fn %{} @{}(", function.value.id.0, function.name)?;
            parameter_list(f, &function.parameters, printer.table())?;
            f.write_str(") -> ")?;
            match &function.return_type {
                Some(ty) => write!(f, "{ty}")?,
                None => f.write_str("void")?,
            }
            write!(f, " [linkage={}]{}", function.linkage, function.symbol)?;
            if let Some(inlining) = function.semantics.inlining {
                write!(
                    f,
                    " [inline={}]",
                    match inlining {
                        Inlining::Hint => "hint",
                        Inlining::Always => "always",
                        Inlining::Never => "never",
                    }
                )?;
            }
            if function.body.is_some() && function.semantics.inlining.is_some() {
                write!(
                    f,
                    " [definition={}]",
                    if function.semantics.inline_only {
                        "inline_only"
                    } else if function.semantics.discardable {
                        "discardable"
                    } else if function.semantics.weak_odr {
                        "weak_odr"
                    } else {
                        "emitted"
                    }
                )?;
            }
            if function.semantics.noreturn {
                f.write_str(" [noreturn]")?;
            }
            if function.semantics.cold {
                f.write_str(" [cold]")?;
            }
            if function.semantics.naked {
                f.write_str(" [naked]")?;
            }
            if let Some(priority) = function.semantics.constructor {
                write!(f, " [constructor={priority}]")?;
            }
            if let Some(priority) = function.semantics.destructor {
                write!(f, " [destructor={priority}]")?;
            }
            if function.semantics.interrupt {
                f.write_str(" [interrupt]")?;
            }
            if function.semantics.overloadable {
                f.write_str(" [overloadable]")?;
            }
            if !function.semantics.target.is_empty() {
                f.write_str(" [target=")?;
                for (index, feature) in function.semantics.target.iter().enumerate() {
                    if index > 0 {
                        f.write_str(",")?;
                    }
                    match feature {
                        TargetFeature::Enable(name) => write!(f, "+{name}")?,
                        TargetFeature::Disable(name) => write!(f, "-{name}")?,
                        TargetFeature::Arch(cpu) => write!(f, "arch={cpu}")?,
                        TargetFeature::Tune(cpu) => write!(f, "tune={cpu}")?,
                        TargetFeature::BranchProtection(kind) => {
                            write!(f, "branch-protection={kind}")?
                        }
                    }
                }
                f.write_str("]")?;
            }
            for sme in &function.semantics.sme {
                let kind = match sme.kind {
                    SmeKind::Streaming => "streaming",
                    SmeKind::StreamingCompatible => "streaming_compatible",
                    SmeKind::LocallyStreaming => "locally_streaming",
                    SmeKind::New => "new",
                    SmeKind::In => "in",
                    SmeKind::Out => "out",
                    SmeKind::InOut => "inout",
                    SmeKind::Preserves => "preserves",
                };
                write!(f, " [sme={kind}")?;
                if !sme.states.is_empty() {
                    write!(f, "({})", sme.states.join(","))?;
                }
                f.write_str("]")?;
            }
            match function.semantics.memory {
                Some(MemoryEffects::None) => f.write_str(" [memory=none]")?,
                Some(MemoryEffects::Read) => f.write_str(" [memory=read]")?,
                None => {}
            }
            for deallocator in &function.semantics.deallocators {
                write!(
                    f,
                    " [deallocator=%{}, argument={}]",
                    deallocator.function.0, deallocator.argument
                )?;
            }
            match &function.abi {
                Some(abi) if abi.has_nontrivial_pass() => write!(f, " [abi={abi}]")?,
                Some(_) => {}
                None => f.write_str(" [abi=incomplete]")?,
            }
            if let Some(fallthrough) = &function.fallthrough {
                f.write_str(" [fallthrough=")?;
                match fallthrough {
                    Fallthrough::Return(value) => write!(
                        f,
                        "ret({})",
                        value
                            .display_metadata(false, printer.table())
                            .with_compact(self.compact)
                    )?,
                    Fallthrough::Undefined => f.write_str("ub")?,
                    Fallthrough::ReturnZero => f.write_str("ret_zero")?,
                    Fallthrough::ReturnVoid => f.write_str("ret_void")?,
                    Fallthrough::UndefinedIfUsed => f.write_str("ub_if_used")?,
                }
                f.write_str("]")?;
            }
            metadata(f, printer.table(), function.id)?;
            if self.show_spans {
                locations(f, function.spelling, function.expansion)?;
            }
            if let Some(body) = &function.body {
                writeln!(f, " {{")?;
                printer.statements(f, body, 8)?;
                writeln!(f, "    }}")?;
            } else {
                writeln!(f, ";")?;
            }
        }
        if self.show_macros {
            macro_table(f, &self.module.macros)?;
        }
        writeln!(f, "}}")
    }
}
