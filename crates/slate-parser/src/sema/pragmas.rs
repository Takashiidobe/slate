use super::numeric::ResolveError;
use crate::ast::{
    Decl, DeclKind, Declaration, Expr, ExprKind, FloatControl, FloatControlOption,
    FunctionDefinition, MsStructAction, NodeId, Pragma, PragmaKind, PragmaStackAction, SehHandler,
    StdcPragmaOption, StdcPragmaValue, Stmt, StmtKind, TagId, TagSpecifier, TranslationUnit,
    TypeSpecifier, storage_order,
};
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::compiler_options::ComplexMethod;
use crate::ir::{
    Contraction, Exceptions, FloatingSemantics, Rounding, SymbolAttributes, Visibility,
};
use crate::target_info::{Endian, TargetFamily};
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashSet};
use std::convert::Infallible;

#[derive(Debug, Clone, Default)]
pub struct Pragmas {
    pack: HashMap<TagId, u64>,
    ms_struct: HashSet<TagId>,
    storage_order: HashMap<TagId, Endian>,
    visibility: HashMap<String, Visibility>,
    weak: HashMap<String, Option<String>>,
    renamed: HashMap<String, String>,
    fallback: HashMap<String, String>,
    include: HashSet<String>,
    linker_options: Vec<String>,
    decimal64_literals: HashSet<NodeId>,
    gcc_target: HashMap<NodeId, String>,
}

impl Pragmas {
    pub fn is_decimal64_literal(&self, literal: NodeId) -> bool {
        self.decimal64_literals.contains(&literal)
    }

    pub fn max_field_alignment(&self, tag: TagId) -> Option<u64> {
        self.pack.get(&tag).copied()
    }

    pub fn gcc_target(&self, declaration: NodeId) -> Option<&str> {
        self.gcc_target.get(&declaration).map(String::as_str)
    }

    pub fn linker_options(&self) -> &[String] {
        &self.linker_options
    }

    pub fn storage_order(&self, tag: TagId) -> Option<Endian> {
        self.storage_order.get(&tag).copied()
    }

    pub fn is_ms_struct(&self, tag: TagId) -> bool {
        self.ms_struct.contains(&tag)
    }

    pub fn apply(&self, name: &str, symbol: &mut SymbolAttributes) {
        if let (None, Some(visibility)) = (symbol.visibility, self.visibility.get(name)) {
            symbol.visibility = Some(*visibility);
        }
        if let Some(alias) = self.weak.get(name) {
            symbol.weak = true;
            if symbol.alias.is_none() {
                symbol.alias = alias.clone();
            }
        }
        if let (None, Some(target)) = (&symbol.asm_name, self.renamed.get(name)) {
            symbol.asm_name = Some(target.clone());
        }
        if let Some(target) = self.fallback.get(name) {
            symbol.fallback = Some(target.clone());
        }
        if self.include.contains(name) {
            symbol.include = true;
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FloatingRegion {
    pub floating: FloatingSemantics,
    pub contract: Contraction,
    pub complex_range: ComplexMethod,
    pub precise: bool,
}

impl Default for FloatingRegion {
    fn default() -> Self {
        Self {
            floating: FloatingSemantics::default(),
            contract: Contraction::On,
            complex_range: ComplexMethod::Full,
            precise: true,
        }
    }
}

pub fn default_contraction(flavor: CompilerFlavor, standard: LanguageStandard) -> Contraction {
    match flavor {
        CompilerFlavor::Gcc if standard.is_gnu() => Contraction::Fast,
        CompilerFlavor::Gcc | CompilerFlavor::Msvc => Contraction::Off,
        CompilerFlavor::Clang => Contraction::On,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PragmaPlacement {
    File,
    CompoundStart,
    Misplaced,
}

#[derive(Debug, Clone)]
pub struct FloatingPragmas {
    flavor: CompilerFlavor,
    defaults: FloatingRegion,
    stack: Vec<FloatingRegion>,
}

impl FloatingPragmas {
    pub fn new(flavor: CompilerFlavor, defaults: FloatingRegion) -> Self {
        Self {
            flavor,
            defaults,
            stack: Vec::new(),
        }
    }

    pub fn apply(
        &mut self,
        region: &mut FloatingRegion,
        pragma: &PragmaKind,
        placement: PragmaPlacement,
    ) -> Result<(), ResolveError> {
        // gcc implements none of these pragmas and ignores them with a warning
        if self.flavor.is_gcc() {
            return Ok(());
        }
        let control = match pragma {
            PragmaKind::Stdc {
                option: StdcPragmaOption::FloatConstDecimal64,
                ..
            } => return Ok(()),
            PragmaKind::Stdc { option, value } => {
                if placement == PragmaPlacement::Misplaced {
                    return Err(misplaced());
                }
                return self.stdc(region, *option, *value);
            }
            PragmaKind::FloatControl(control) => *control,
            _ => return Ok(()),
        };
        match control {
            FloatControl::Malformed => Err(ResolveError::Rejected(
                "pragma float_control is malformed; use 'float_control({push|pop})' or 'float_control({precise|except}, {on|off} [,push])'",
            )),
            FloatControl::Push | FloatControl::Pop | FloatControl::Set { push: true, .. }
                if placement != PragmaPlacement::File =>
            {
                Err(ResolveError::Rejected(
                    "'#pragma float_control push/pop' can only appear at file scope",
                ))
            }
            FloatControl::Set { .. } if placement == PragmaPlacement::Misplaced => Err(misplaced()),
            FloatControl::Push => {
                self.stack.push(*region);
                Ok(())
            }
            FloatControl::Pop => {
                // popping an empty stack is diagnosed and ignored
                if let Some(previous) = self.stack.pop() {
                    *region = previous;
                }
                Ok(())
            }
            FloatControl::Set {
                option,
                enabled,
                push,
            } => {
                if push {
                    self.stack.push(*region);
                }
                float_control(region, option, enabled)
            }
        }
    }

    fn stdc(
        &self,
        region: &mut FloatingRegion,
        option: StdcPragmaOption,
        value: StdcPragmaValue,
    ) -> Result<(), ResolveError> {
        let on = value == StdcPragmaValue::On;
        match option {
            StdcPragmaOption::FenvAccess => {
                if on && !region.precise {
                    return Err(ResolveError::Rejected(
                        "'#pragma STDC FENV_ACCESS ON' is illegal when precise is disabled",
                    ));
                }
                // off restores exceptions but not -frounding-math, as in clang
                region.floating = if on {
                    FloatingSemantics {
                        rounding: Rounding::Environment,
                        exceptions: Exceptions::Observable,
                    }
                } else {
                    FloatingSemantics {
                        rounding: Rounding::NearestEven,
                        exceptions: self.defaults.floating.exceptions,
                    }
                };
            }
            StdcPragmaOption::FpContract => {
                region.contract = match value {
                    StdcPragmaValue::On => Contraction::On,
                    StdcPragmaValue::Off => Contraction::Off,
                    StdcPragmaValue::Default => self.defaults.contract,
                };
            }
            StdcPragmaOption::CxLimitedRange => {
                region.complex_range = match value {
                    StdcPragmaValue::On => ComplexMethod::Basic,
                    StdcPragmaValue::Off => ComplexMethod::Full,
                    StdcPragmaValue::Default => self.defaults.complex_range,
                };
            }
            StdcPragmaOption::FloatConstDecimal64 => {}
        }
        Ok(())
    }
}

fn misplaced() -> ResolveError {
    ResolveError::Rejected(
        "floating-point pragma can only appear at file scope or at the start of a compound statement",
    )
}

fn float_control(
    region: &mut FloatingRegion,
    option: FloatControlOption,
    enabled: bool,
) -> Result<(), ResolveError> {
    match (option, enabled) {
        (FloatControlOption::Precise, true) => {
            region.precise = true;
            region.contract = Contraction::On;
        }
        (FloatControlOption::Precise, false) => {
            if region.floating.exceptions == Exceptions::Observable {
                return Err(ResolveError::Rejected(
                    "'#pragma float_control(precise, off)' is illegal when except is enabled",
                ));
            }
            region.precise = false;
            region.contract = Contraction::Fast;
        }
        (FloatControlOption::Except, true) => {
            if !region.precise {
                return Err(ResolveError::Rejected(
                    "'#pragma float_control(except, on)' is illegal when precise is disabled",
                ));
            }
            region.floating.exceptions = Exceptions::Observable;
        }
        (FloatControlOption::Except, false) => {
            region.floating.exceptions = Exceptions::Ignore;
        }
    }
    Ok(())
}

pub fn collect(unit: &TranslationUnit) -> Pragmas {
    let initial_pack = unit.dialect.options().layout.default_max_field_alignment;
    let mut walk = Walk {
        unit,
        initial_pack,
        pack: initial_pack,
        pack_stack: Vec::new(),
        ms_struct: false,
        storage_order: None,
        visibility: Vec::new(),
        gcc_target: Vec::new(),
        gcc_target_stack: Vec::new(),
        pragmas: Pragmas::default(),
    };
    for declaration in &unit.decls {
        match &declaration.value {
            DeclKind::Pragma(pragma) => walk.pragma(pragma),
            DeclKind::Function(function) => {
                walk.gcc_target_applies(declaration.id);
                walk.function(function);
            }
            DeclKind::Declaration(inner) => {
                for declarator in &inner.declarators {
                    walk.gcc_target_applies(declarator.id);
                }
                walk.declaration(inner);
            }
            DeclKind::Comment(_)
            | DeclKind::StaticAssert(_)
            | DeclKind::Asm(_)
            | DeclKind::Attribute(_) => {}
        }
        for name in declaration.value.names() {
            walk.symbol(name);
        }
    }
    if unit.dialect.flavor().is_gcc() {
        let mut literals = Decimal64Literals::default();
        let Ok(()) = literals.visit_translation_unit(unit);
        walk.pragmas.decimal64_literals = literals.found;
    }
    walk.pragmas
}

#[derive(Default)]
struct Decimal64Literals {
    on: bool,
    compound_start: bool,
    found: HashSet<NodeId>,
}

impl Decimal64Literals {
    fn pragma(&mut self, pragma: &Pragma) {
        if let PragmaKind::Stdc {
            option: StdcPragmaOption::FloatConstDecimal64,
            value,
        } = pragma.kind
        {
            self.on = value == StdcPragmaValue::On;
        }
    }

    fn compound(&mut self, body: &[Stmt]) {
        let on = self.on;
        self.compound_start = true;
        let Ok(()) = visit::walk_stmts(self, body);
        self.on = on;
        self.compound_start = false;
    }
}

impl Visitor for Decimal64Literals {
    type Error = Infallible;

    fn visit_decl(&mut self, decl: &Decl) -> Result<(), Self::Error> {
        if let DeclKind::Pragma(pragma) = &decl.value {
            self.pragma(pragma);
        }
        visit::walk_decl(self, decl)
    }

    fn visit_function(&mut self, function: &FunctionDefinition) -> Result<(), Self::Error> {
        visit::walk_specifiers(self, &function.specifiers)?;
        self.visit_declarator(&function.declarator)?;
        visit::walk_attributes(self, &function.attributes)?;
        self.compound(&function.body);
        Ok(())
    }

    fn visit_stmt(&mut self, stmt: &Stmt) -> Result<(), Self::Error> {
        match &stmt.value {
            StmtKind::Pragma(pragma) if self.compound_start => self.pragma(pragma),
            StmtKind::Pragma(_) | StmtKind::Comment(_) => {}
            StmtKind::Block(body) => self.compound(body),
            _ => {
                self.compound_start = false;
                visit::walk_stmt(self, stmt)?;
            }
        }
        Ok(())
    }

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Self::Error> {
        match &expr.value {
            ExprKind::FloatLiteral(literal) if self.on && literal.is_unsuffixed_decimal() => {
                self.found.insert(expr.id);
                Ok(())
            }
            ExprKind::StatementExpression(body) => {
                self.compound(body);
                Ok(())
            }
            _ => visit::walk_expr(self, expr),
        }
    }
}

struct Walk<'a> {
    unit: &'a TranslationUnit,
    initial_pack: Option<u64>,
    pack: Option<u64>,
    pack_stack: Vec<(Option<String>, Option<u64>)>,
    ms_struct: bool,
    storage_order: Option<Endian>,
    visibility: Vec<Visibility>,
    gcc_target: Vec<String>,
    gcc_target_stack: Vec<Vec<String>>,
    pragmas: Pragmas,
}

impl Walk<'_> {
    fn pragma(&mut self, pragma: &Pragma) {
        match &pragma.kind {
            PragmaKind::Pack {
                action,
                label,
                alignment,
            } => {
                let requested =
                    pack_request(alignment.as_ref()).map(|value| value.or(self.initial_pack));
                match action {
                    PragmaStackAction::Push => {
                        self.pack_stack.push((label.clone(), self.pack));
                        if let (true, Some(value)) = (alignment.is_some(), requested) {
                            self.pack = value;
                        }
                    }
                    PragmaStackAction::Pop => {
                        let entry = match label {
                            Some(label) => self
                                .pack_stack
                                .iter()
                                .rposition(|(slot, _)| slot.as_ref() == Some(label))
                                .map(|index| self.pack_stack.split_off(index).swap_remove(0)),
                            None => self.pack_stack.pop(),
                        };
                        if let Some((_, previous)) = entry {
                            self.pack = previous;
                        }
                    }
                    PragmaStackAction::Set => {
                        if let Some(value) = requested {
                            self.pack = value;
                        }
                    }
                    PragmaStackAction::Show => {}
                }
            }
            PragmaKind::MsStruct { action } => {
                self.ms_struct = match action {
                    MsStructAction::On => true,
                    // reset restores the -mms-bitfields default, which is off
                    // for every target this front end models
                    MsStructAction::Off | MsStructAction::Reset => false,
                };
            }
            PragmaKind::Visibility { action, visibility } => match action {
                PragmaStackAction::Push => {
                    if let Some(value) = visibility.as_deref().and_then(visibility_named) {
                        self.visibility.push(value);
                    }
                }
                PragmaStackAction::Pop => {
                    self.visibility.pop();
                }
                PragmaStackAction::Set | PragmaStackAction::Show => {}
            },
            PragmaKind::Weak { name, alias } => {
                self.pragmas.weak.insert(name.clone(), alias.clone());
            }
            PragmaKind::Opaque(text) => {
                if self.unit.dialect.flavor().is_gcc() {
                    self.gcc_options(text);
                    if let Some(order) = text.strip_prefix("scalar_storage_order ") {
                        let order: String = order.split_whitespace().collect();
                        match order.as_str() {
                            "default" => self.storage_order = None,
                            order => {
                                self.storage_order = storage_order(order).or(self.storage_order);
                            }
                        }
                    }
                }
                if self.unit.dialect.flavor() == CompilerFlavor::Msvc {
                    let undecorated = |symbol: &str| {
                        if self.unit.dialect.target().family == TargetFamily::X86 {
                            symbol.strip_prefix('_').unwrap_or(symbol).to_string()
                        } else {
                            symbol.to_string()
                        }
                    };
                    for option in linker_comment(text) {
                        if let Some((from, to)) = option
                            .strip_prefix("/alternatename:")
                            .and_then(|pair| pair.split_once('='))
                        {
                            self.pragmas
                                .fallback
                                .insert(undecorated(from), undecorated(to));
                            self.pragmas.include.insert(undecorated(to));
                            self.pragmas.linker_options.push(option.to_string());
                        } else if let Some(symbol) = option.strip_prefix("/include:") {
                            self.pragmas.include.insert(undecorated(symbol));
                        } else {
                            if let Some(entry) = option
                                .get(.."/entry:".len())
                                .filter(|prefix| prefix.eq_ignore_ascii_case("/entry:"))
                                .map(|_| &option["/entry:".len()..])
                            {
                                self.pragmas.include.insert(undecorated(entry));
                            }
                            if let Some(export) = option.strip_prefix("/export:") {
                                let name = export.split(',').next().unwrap_or(export);
                                let internal =
                                    name.split_once('=').map_or(name, |(_, internal)| internal);
                                self.pragmas.include.insert(undecorated(internal));
                            }
                            if PASSTHROUGH_LINKER_OPTIONS.iter().any(|name| {
                                option
                                    .get(..name.len())
                                    .is_some_and(|prefix| prefix.eq_ignore_ascii_case(name))
                            }) {
                                self.pragmas.linker_options.push(option.to_string());
                            }
                        }
                    }
                }
                if let ["redefine_extname", from, to] =
                    text.split_whitespace().collect::<Vec<_>>()[..]
                {
                    self.pragmas
                        .renamed
                        .insert(from.to_string(), to.to_string());
                }
            }
            PragmaKind::Stdc { .. } | PragmaKind::FloatControl { .. } => {}
        }
    }

    fn gcc_options(&mut self, text: &str) {
        let mut words = text.split_whitespace();
        if words.next() != Some("GCC") {
            return;
        }
        match words.next() {
            Some("target") => self.gcc_target.extend(
                text.split('"')
                    .skip(1)
                    .step_by(2)
                    .filter(|spec| !spec.is_empty())
                    .map(str::to_string),
            ),
            Some("push_options") => self.gcc_target_stack.push(self.gcc_target.clone()),
            Some("pop_options") => {
                if let Some(saved) = self.gcc_target_stack.pop() {
                    self.gcc_target = saved;
                }
            }
            Some("reset_options") => self.gcc_target.clear(),
            _ => {}
        }
    }

    fn gcc_target_applies(&mut self, declaration: NodeId) {
        if !self.gcc_target.is_empty() {
            self.pragmas
                .gcc_target
                .insert(declaration, self.gcc_target.join(","));
        }
    }

    fn symbol(&mut self, name: &str) {
        if let Some(visibility) = self.visibility.last() {
            self.pragmas
                .visibility
                .entry(name.to_string())
                .or_insert(*visibility);
        }
    }

    fn record_tags(&mut self, collect: impl FnOnce(&mut TagCollector<'_, '_>)) {
        let mut tags = TagCollector {
            unit: self.unit,
            found: Vec::new(),
            walk: self,
        };
        collect(&mut tags);
    }

    fn declaration(&mut self, declaration: &Declaration) {
        self.record_tags(|tags| {
            let _ = tags.visit_declaration(declaration);
        });
    }

    fn function(&mut self, function: &FunctionDefinition) {
        self.record_tags(|tags| {
            let _ = visit::walk_specifiers(tags, &function.specifiers);
            let _ = tags.visit_declarator(&function.declarator);
        });
        self.statements(&function.body);
    }

    fn statements(&mut self, body: &[Stmt]) {
        for statement in body {
            self.statement(statement);
        }
    }

    fn statement(&mut self, statement: &Stmt) {
        match &statement.value {
            StmtKind::Pragma(pragma) => self.pragma(pragma),
            StmtKind::Decl(declaration) => {
                self.declaration(declaration);
                for name in declaration.names() {
                    self.symbol(name);
                }
            }
            StmtKind::NestedFunction(function) => self.function(function),
            StmtKind::Block(body) => self.statements(body),
            StmtKind::Attributed { body, .. }
            | StmtKind::Labeled { body, .. }
            | StmtKind::SwitchLabel { body, .. }
            | StmtKind::While { body, .. }
            | StmtKind::DoWhile { body, .. }
            | StmtKind::Switch { body, .. } => self.statement(body),
            StmtKind::If {
                then_branch,
                else_branch,
                ..
            } => {
                self.statement(then_branch);
                if let Some(branch) = else_branch {
                    self.statement(branch);
                }
            }
            StmtKind::IfDeclaration {
                declaration,
                then_branch,
                else_branch,
                ..
            } => {
                self.declaration(declaration);
                for name in declaration.names() {
                    self.symbol(name);
                }
                self.statement(then_branch);
                if let Some(branch) = else_branch {
                    self.statement(branch);
                }
            }
            StmtKind::SwitchDeclaration {
                declaration, body, ..
            } => {
                self.declaration(declaration);
                for name in declaration.names() {
                    self.symbol(name);
                }
                self.statement(body);
            }
            StmtKind::For { init, body, .. } => {
                if let Some(init) = init {
                    self.statement(init);
                }
                self.statement(body);
            }
            StmtKind::SehTry { body, handler } => {
                self.statement(body);
                match handler {
                    SehHandler::Except { body, .. } | SehHandler::Finally(body) => {
                        self.statement(body);
                    }
                }
            }
            StmtKind::Omp { body, .. } | StmtKind::Defer(body) => self.statement(body),
            StmtKind::SehLeave
            | StmtKind::Comment(_)
            | StmtKind::Null
            | StmtKind::Return(_)
            | StmtKind::ReturnVoid
            | StmtKind::Expr(_)
            | StmtKind::StaticAssert(_)
            | StmtKind::Attribute(_)
            | StmtKind::LocalLabelDecl(_)
            | StmtKind::Asm(_)
            | StmtKind::MsAsm(_)
            | StmtKind::Goto(_)
            | StmtKind::ComputedGoto(_)
            | StmtKind::NamedBreak(_)
            | StmtKind::NamedContinue(_)
            | StmtKind::Break
            | StmtKind::Continue => {}
        }
    }
}

fn pack_request(alignment: Option<&crate::ast::Expr>) -> Option<Option<u64>> {
    let Some(expression) = alignment else {
        return Some(None);
    };
    let value = crate::const_expr::Parser::evaluate_ast(expression)
        .ok()
        .and_then(|value| u64::try_from(value).ok())?;
    match value {
        0 => Some(None),
        1 | 2 | 4 | 8 | 16 => Some(Some(value)),
        // a pack that is not a small power of two is diagnosed and ignored,
        // leaving the alignment already in effect alone
        _ => None,
    }
}

fn visibility_named(name: &str) -> Option<Visibility> {
    match name {
        "default" => Some(Visibility::Default),
        "hidden" => Some(Visibility::Hidden),
        "protected" => Some(Visibility::Protected),
        "internal" => Some(Visibility::Internal),
        _ => None,
    }
}

struct TagCollector<'a, 'w> {
    unit: &'a TranslationUnit,
    found: Vec<TagId>,
    walk: &'w mut Walk<'a>,
}

impl Visitor for TagCollector<'_, '_> {
    type Error = Infallible;

    fn visit_field_pragma(&mut self, pragma: &Pragma) -> Result<(), Self::Error> {
        self.walk.pragma(pragma);
        Ok(())
    }

    fn visit_type_specifier(&mut self, ty: &TypeSpecifier) -> Result<(), Self::Error> {
        if let TypeSpecifier::Tag(TagSpecifier::Definition(id)) = ty
            && !self.found.contains(id)
        {
            self.found.push(*id);
            if let Some(alignment) = self.walk.pack {
                self.walk.pragmas.pack.insert(*id, alignment);
            }
            if self.walk.ms_struct {
                self.walk.pragmas.ms_struct.insert(*id);
            }
            if let Some(order) = self.walk.storage_order {
                self.walk.pragmas.storage_order.insert(*id, order);
            }
            if let Some(tag) = self.unit.tag(*id) {
                visit::walk_tag_definition(self, tag)?;
            }
        }
        visit::walk_type_specifier(self, ty)
    }
}

const PASSTHROUGH_LINKER_OPTIONS: &[&str] = &[
    "/export:",
    "/defaultlib:",
    "/nodefaultlib:",
    "/merge:",
    "/section:",
    "/entry:",
    "/manifestdependency:",
];

fn linker_comment(text: &str) -> Vec<String> {
    let Some(rest) = text
        .strip_prefix("comment")
        .map(str::trim_start)
        .and_then(|rest| rest.strip_prefix('('))
        .map(str::trim_start)
        .and_then(|rest| rest.strip_prefix("linker"))
        .map(str::trim_start)
        .and_then(|rest| rest.strip_prefix(','))
        .map(str::trim)
    else {
        return Vec::new();
    };
    let body = rest
        .trim_end_matches(')')
        .trim()
        .strip_prefix('"')
        .and_then(|body| body.strip_suffix('"'))
        .unwrap_or(rest);
    let mut unescaped = String::new();
    let mut chars = body.chars();
    while let Some(c) = chars.next() {
        match (c, chars.clone().next()) {
            ('\\', Some(escaped @ ('"' | '\\'))) => {
                unescaped.push(escaped);
                chars.next();
            }
            _ => unescaped.push(c),
        }
    }
    let mut options = Vec::new();
    let mut current = String::new();
    let mut quoted = false;
    for c in unescaped.chars() {
        match c {
            '"' => {
                quoted = !quoted;
                current.push(c);
            }
            c if c.is_whitespace() && !quoted => {
                if !current.is_empty() {
                    options.push(std::mem::take(&mut current));
                }
            }
            c => current.push(c),
        }
    }
    if !current.is_empty() {
        options.push(current);
    }
    options
}
