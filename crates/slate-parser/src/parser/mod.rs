mod asm;
mod attributes;
mod context;
mod decl;
mod declarator;
mod discarded;
mod input;
mod macro_nodes;
mod ms_asm;
mod openmp;
mod stmt;
mod undo;

use crate::ast::*;
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::const_expr;
use crate::dialect::Dialect;
use crate::error::{FrontendError, ParseError};
use crate::files::{Files, SearchPaths, decode_source_bytes, display_path};
use crate::lexer::Token;
use crate::pp::{
    DirectiveDiagnostic, DiscardedCondition, MacroEntry, MacroOption, PPNode, PPNodeKind,
    PreprocessTrace, Preprocessor, PreprocessorInputs,
};
use crate::standard_features::StandardFeatures;
pub(crate) use context::ParseContext;
pub(crate) use decl::matching_brace;
pub(crate) use declarator::{DeclaratorParser, builtin_integer_typedef, is_target_builtin_name};
use foldhash::{HashMap, HashMapExt};
use input::{Annotation, ParserInput};
use std::cell::{Cell, RefCell};
use std::hash::{DefaultHasher, Hash, Hasher};
use std::path::Path;
use std::rc::Rc;
use std::sync::Arc;

trait Cursor {
    type Error;

    fn tokens(&self) -> &[Span<Token>];
    fn pos(&self) -> usize;
    fn set_pos(&mut self, pos: usize);

    fn peek(&self) -> Option<&Token> {
        self.tokens().get(self.pos()).map(|span| &span.value)
    }

    fn consume(&mut self, token: Token) -> bool {
        if self.peek() == Some(&token) {
            self.set_pos(self.pos() + 1);
            true
        } else {
            false
        }
    }
}

struct TokenCursor<'p, 'a> {
    parser: &'p Parser,
    tokens: &'a [Span<Token>],
    pos: usize,
}

impl<'p, 'a> TokenCursor<'p, 'a> {
    fn new(parser: &'p Parser, tokens: &'a [Span<Token>], pos: usize) -> Self {
        Self {
            parser,
            tokens,
            pos,
        }
    }

    fn error(&self, message: impl Into<String>) -> ParseError {
        self.parser.error_at_tokens(self.tokens, self.pos, message)
    }

    fn expect(&mut self, token: Token, message: &str) -> Result<(), ParseError> {
        if self.consume(token) {
            Ok(())
        } else {
            Err(self.error(message))
        }
    }

    fn expect_ident(&mut self, message: &str) -> Result<String, ParseError> {
        match self.peek() {
            Some(Token::Ident(name)) => {
                let name = name.to_string();
                self.pos += 1;
                Ok(name)
            }
            _ => Err(self.error(message)),
        }
    }
}

impl<'p, 'a> Cursor for TokenCursor<'p, 'a> {
    type Error = ParseError;

    fn tokens(&self) -> &[Span<Token>] {
        self.tokens
    }

    fn pos(&self) -> usize {
        self.pos
    }

    fn set_pos(&mut self, pos: usize) {
        self.pos = pos;
    }
}

// recursive-descent frames, not source nesting levels; well above C's guaranteed 63 parens / 127 blocks
pub(crate) const NESTING_LIMIT: u32 = 1024;

pub struct Parser {
    search: SearchPaths,
    source_name: String,
    source: String,
    files: Files,
    names: NameEnvironment,
    input: Rc<ParserInput>,
    directive_diagnostics: Vec<DirectiveDiagnostic>,
    defines: Vec<String>,
    preprocessor_inputs: PreprocessorInputs,
    forced_roots: Vec<FileId>,
    all_declarations: bool,
    biggest_alignment: i64,
    dialect: Dialect,
    tags: Rc<RefCell<Vec<Span<TagDefinition>>>>,
    line_starts: HashMap<FileId, std::sync::Arc<[usize]>>,
    nesting: Cell<u32>,
    discarded_asserts: RefCell<HashMap<NodeId, DiscardedAssert>>,
    macros: RefCell<MacroInvocations>,
}

#[derive(Clone, Copy)]
enum NameBinding {
    Typedef,
    Ordinary,
}

enum NameChange {
    Entered,
    Exited(HashMap<String, NameBinding>),
    Bound {
        name: String,
        previous: Option<NameBinding>,
    },
}

struct NameEnvironment {
    scopes: RefCell<Vec<HashMap<String, NameBinding>>>,
    undo: RefCell<undo::UndoLog<NameChange>>,
}

impl Default for NameEnvironment {
    fn default() -> Self {
        Self {
            scopes: RefCell::new(vec![HashMap::new()]),
            undo: RefCell::default(),
        }
    }
}

pub(super) struct ScopeGuard<'a> {
    names: &'a NameEnvironment,
}

impl Drop for ScopeGuard<'_> {
    fn drop(&mut self) {
        if let Some(scope) = self.names.scopes.borrow_mut().pop() {
            self.names
                .undo
                .borrow_mut()
                .record(|| NameChange::Exited(scope));
        }
    }
}

impl NameEnvironment {
    fn is_typedef(&self, name: &str) -> bool {
        matches!(
            self.scopes
                .borrow()
                .iter()
                .rev()
                .find_map(|scope| scope.get(name)),
            Some(NameBinding::Typedef)
        )
    }

    fn enter(&self) -> ScopeGuard<'_> {
        self.scopes.borrow_mut().push(HashMap::new());
        self.undo.borrow_mut().record(|| NameChange::Entered);
        ScopeGuard { names: self }
    }

    fn bind(&self, name: &str, is_typedef: bool) {
        if let Some(scope) = self.scopes.borrow_mut().last_mut() {
            let previous = scope.insert(
                name.to_string(),
                if is_typedef {
                    NameBinding::Typedef
                } else {
                    NameBinding::Ordinary
                },
            );
            self.undo.borrow_mut().record(|| NameChange::Bound {
                name: name.to_string(),
                previous,
            });
        }
    }

    fn rollback(&self, mark: usize) {
        let undone = self.undo.borrow_mut().rollback(mark);
        let mut scopes = self.scopes.borrow_mut();
        for change in undone {
            match change {
                NameChange::Entered => {
                    scopes.pop();
                }
                NameChange::Exited(scope) => scopes.push(scope),
                NameChange::Bound { name, previous } => {
                    if let Some(scope) = scopes.last_mut() {
                        match previous {
                            Some(binding) => scope.insert(name, binding),
                            None => scope.remove(&name),
                        };
                    }
                }
            }
        }
    }
}

pub(crate) struct ParseCheckpoint<'a> {
    parser: &'a Parser,
    names: usize,
    tags: usize,
    annotations: usize,
    committed: bool,
}

impl ParseCheckpoint<'_> {
    pub(crate) fn commit(mut self) {
        self.committed = true;
    }
}

impl Drop for ParseCheckpoint<'_> {
    fn drop(&mut self) {
        if self.committed {
            self.parser.names.undo.borrow_mut().commit();
            self.parser.input.commit_annotations();
        } else {
            self.parser.names.rollback(self.names);
            self.parser.tags.borrow_mut().truncate(self.tags);
            self.parser.input.rollback_annotations(self.annotations);
        }
    }
}

pub(crate) const FALLBACK_BIGGEST_ALIGNMENT: i64 = 16;

fn resolve_biggest_alignment(
    macros: &foldhash::HashMap<String, MacroEntry>,
    dialect: &Dialect,
) -> i64 {
    macros
        .get("__BIGGEST_ALIGNMENT__")
        .and_then(|entry| const_expr::Parser::evaluate(&entry.definition.replacement, dialect).ok())
        .unwrap_or(FALLBACK_BIGGEST_ALIGNMENT)
}

pub struct Preprocessed {
    nodes: Vec<PPNode>,
    files: Files,
    root_file: FileId,
    macros: MacroInvocations,
    discarded: Vec<DiscardedCondition>,
}

impl Preprocessed {
    pub fn nodes(&self) -> &[PPNode] {
        &self.nodes
    }

    pub fn files(&self) -> &Files {
        &self.files
    }

    pub fn discard_token_traces(&mut self) {
        for node in &mut self.nodes {
            if let PPNodeKind::Code { trace, .. } | PPNodeKind::Pragma { trace, .. } =
                &mut node.value
            {
                *trace = Vec::new();
            }
        }
    }
}

fn read_decoded_source(path: &Path) -> Result<String, FrontendError> {
    std::fs::read(path)
        .map(|bytes| decode_source_bytes(&bytes))
        .map_err(|error| {
            FrontendError::Parse(ParseError::new(
                display_path(path),
                "",
                0,
                0,
                format!("failed to read source: {error}"),
            ))
        })
}

impl Parser {
    pub(crate) fn cover_tokens<T>(
        &self,
        value: T,
        tokens: &[Span<Token>],
        start: usize,
        end: usize,
    ) -> Span<T> {
        self.input.cover_tokens(value, tokens, start, end)
    }

    pub(crate) fn note_type_range(&self, tokens: &[Span<Token>], start: usize, end: usize) {
        self.input.note_type_range(tokens, start, end);
    }

    pub(crate) fn type_macro(
        &self,
        tokens: &[Span<Token>],
        start: usize,
        end: usize,
    ) -> Option<Arc<str>> {
        let base = self.input.position(tokens, 0)?;
        let all = &self.input.tokens;
        let (start, end) = (base + start, base + end);
        let body = |token: &Span<Token>, expansion| {
            token
                .macro_nesting
                .as_ref()
                .and_then(|nesting| nesting.site_of(expansion))
                .is_some_and(|site| site.argument.is_none())
        };
        let outside = |position: Option<usize>, expansion| {
            position
                .and_then(|position| all.get(position))
                .is_none_or(|token| {
                    token
                        .macro_nesting
                        .as_ref()
                        .is_none_or(|nesting| nesting.site_of(expansion).is_none())
                })
        };
        let macros = self.macros.borrow();
        all.get(start)?
            .macro_nesting
            .as_ref()?
            .iter()
            .filter(|link| {
                let definition = macros.definition(link.expansion);
                definition.parameters.is_none()
                    && definition.provenance.system_header.is_none()
                    && all[start..end]
                        .iter()
                        .all(|token| body(token, link.expansion))
                    && outside(start.checked_sub(1), link.expansion)
                    && outside(Some(end), link.expansion)
            })
            .last()
            .map(|link| macros.definition(link.expansion).name.clone())
    }

    pub(crate) fn note_type_name(
        &self,
        tokens: &[Span<Token>],
        start: usize,
        end: usize,
        type_name: impl FnOnce() -> TypeName,
    ) {
        self.input.note_type_name(tokens, start, end, type_name);
    }

    pub(crate) fn has_token_slice(&self, tokens: &[Span<Token>]) -> bool {
        self.input.has_token_slice(tokens)
    }

    pub(crate) fn checkpoint(&self) -> ParseCheckpoint<'_> {
        ParseCheckpoint {
            parser: self,
            names: self.names.undo.borrow_mut().mark(),
            tags: self.tags.borrow().len(),
            annotations: self.input.mark_annotations(),
            committed: false,
        }
    }

    pub(crate) fn is_typedef(&self, name: &str) -> bool {
        self.names.is_typedef(name)
    }

    pub(super) fn enter_scope(&self) -> ScopeGuard<'_> {
        self.names.enter()
    }

    pub(crate) fn nesting(&self) -> &Cell<u32> {
        &self.nesting
    }

    pub fn new(search: SearchPaths, dialect: Dialect) -> Self {
        Self {
            search,
            source_name: "<source>".into(),
            source: String::new(),
            files: Files::new(),
            names: NameEnvironment::default(),
            input: Rc::default(),
            directive_diagnostics: Vec::new(),
            defines: Vec::new(),
            preprocessor_inputs: PreprocessorInputs::default(),
            forced_roots: Vec::new(),
            all_declarations: false,
            biggest_alignment: FALLBACK_BIGGEST_ALIGNMENT,
            dialect,
            tags: Rc::default(),
            line_starts: HashMap::new(),
            nesting: Cell::new(0),
            discarded_asserts: RefCell::default(),
            macros: RefCell::default(),
        }
    }

    pub fn with_defines(mut self, defines: impl IntoIterator<Item = String>) -> Self {
        self.defines = defines.into_iter().collect();
        self
    }

    pub fn with_preprocessor_inputs(mut self, inputs: PreprocessorInputs) -> Self {
        self.preprocessor_inputs = inputs;
        self
    }

    pub fn with_all_declarations(mut self, enabled: bool) -> Self {
        self.all_declarations = enabled;
        self
    }

    fn prepare_preprocessor(
        &mut self,
        pp: &mut Preprocessor<'_>,
    ) -> Result<Vec<PPNode>, FrontendError> {
        self.forced_roots.clear();
        let options = self
            .defines
            .iter()
            .cloned()
            .map(MacroOption::Define)
            .chain(self.preprocessor_inputs.macros.iter().cloned())
            .collect::<Vec<_>>();
        pp.apply_macro_options(&options)
            .map_err(FrontendError::PP)?;
        pp.macro_declarations = self.preprocessor_inputs.macro_declarations.clone();
        for path in &self.preprocessor_inputs.imacros {
            pp.process_forced_file(path).map_err(FrontendError::PP)?;
        }
        let mut nodes = Vec::new();
        for path in &self.preprocessor_inputs.includes {
            let (file, included) = pp.process_forced_file(path).map_err(FrontendError::PP)?;
            self.forced_roots.push(file);
            nodes.extend(included);
        }
        Ok(nodes)
    }

    pub fn dialect(&self) -> &Dialect {
        &self.dialect
    }

    pub fn flavor(&self) -> CompilerFlavor {
        self.dialect.flavor()
    }

    pub fn standard(&self) -> LanguageStandard {
        self.dialect.standard()
    }

    pub fn features(&self) -> StandardFeatures {
        self.dialect.features()
    }

    pub fn directive_diagnostics(&self) -> &[DirectiveDiagnostic] {
        &self.directive_diagnostics
    }

    pub fn parse_source(&mut self, src: &str) -> Result<TranslationUnit, FrontendError> {
        self.source_name = "<main>".into();
        self.source = src.into();
        let search = self.search.clone();
        let dialect = self.dialect.clone();
        let mut pp = Preprocessor::new(&search, &dialect).map_err(FrontendError::PP)?;
        let mut nodes = pp.predeclared_typedefs().map_err(FrontendError::PP)?;
        nodes.extend(self.prepare_preprocessor(&mut pp)?);
        nodes.extend(pp.parse_str("<main>", src).map_err(FrontendError::PP)?);
        self.directive_diagnostics = std::mem::take(&mut pp.directive_diagnostics);
        self.biggest_alignment = resolve_biggest_alignment(&pp.macros, &dialect);
        self.line_starts = pp.line_starts.clone();
        let root_file = pp.main_file.ok_or_else(|| {
            FrontendError::Parse(ParseError::new(
                self.source_name.clone(),
                self.source.clone(),
                0,
                0,
                "preprocessor did not produce a main file",
            ))
        })?;
        let macros = pp.take_macro_invocations();
        let discarded = pp.take_discarded_conditions();
        self.parse_input(ParserInput::new(nodes), root_file, macros, discarded)
            .map_err(FrontendError::Parse)
    }

    pub fn parse_file(&mut self, path: &Path) -> Result<(TranslationUnit, Files), FrontendError> {
        let preprocessed = self.preprocess_for_parse(path)?;
        self.parse_preprocessed(preprocessed)
    }

    pub fn parse_file_with_source(
        &mut self,
        path: &Path,
        source: String,
    ) -> Result<(TranslationUnit, Files), FrontendError> {
        let preprocessed = self.preprocess_source(path, source)?;
        self.parse_preprocessed(preprocessed)
    }

    pub fn preprocess_for_parse(&mut self, path: &Path) -> Result<Preprocessed, FrontendError> {
        let source = read_decoded_source(path)?;
        self.preprocess_source(path, source)
    }

    pub fn preprocess_for_parse_traced(
        &mut self,
        path: &Path,
    ) -> Result<(Preprocessed, PreprocessTrace), FrontendError> {
        let source = read_decoded_source(path)?;
        let (preprocessed, trace) = self.run_preprocessor(path, source, true)?;
        let trace = trace.ok_or_else(|| {
            FrontendError::Parse(ParseError::new(
                display_path(path),
                "",
                0,
                0,
                "preprocessor did not produce a trace",
            ))
        })?;
        Ok((preprocessed, trace))
    }

    fn preprocess_source(
        &mut self,
        path: &Path,
        source: String,
    ) -> Result<Preprocessed, FrontendError> {
        self.run_preprocessor(path, source, false)
            .map(|(preprocessed, _)| preprocessed)
    }

    fn run_preprocessor(
        &mut self,
        path: &Path,
        source: String,
        traced: bool,
    ) -> Result<(Preprocessed, Option<PreprocessTrace>), FrontendError> {
        self.source_name = display_path(path);
        self.source = source;
        let search = self.search.clone();
        let dialect = self.dialect.clone();
        let mut pp = Preprocessor::new(&search, &dialect).map_err(FrontendError::PP)?;
        let mut nodes = pp.predeclared_typedefs().map_err(FrontendError::PP)?;
        if traced {
            pp.enable_trace();
        }
        nodes.extend(self.prepare_preprocessor(&mut pp)?);
        nodes.extend(
            pp.parse_file_with_source(
                path,
                self.preprocessor_inputs.main_file_name.as_deref(),
                &self.source,
            )
            .map_err(FrontendError::PP)?,
        );
        self.files = pp.files.clone();
        self.directive_diagnostics = std::mem::take(&mut pp.directive_diagnostics);
        self.biggest_alignment = resolve_biggest_alignment(&pp.macros, &dialect);
        self.line_starts = pp.line_starts.clone();
        let root_file = pp.main_file.ok_or_else(|| {
            FrontendError::Parse(ParseError::new(
                self.source_name.clone(),
                self.source.clone(),
                0,
                0,
                "preprocessor did not produce a main file",
            ))
        })?;
        let trace = pp.take_trace();
        let macros = pp.take_macro_invocations();
        let discarded = pp.take_discarded_conditions();
        Ok((
            Preprocessed {
                nodes,
                files: pp.files,
                root_file,
                macros,
                discarded,
            },
            trace,
        ))
    }

    pub fn parse_preprocessed(
        &mut self,
        preprocessed: Preprocessed,
    ) -> Result<(TranslationUnit, Files), FrontendError> {
        let Preprocessed {
            nodes,
            files,
            root_file,
            macros,
            discarded,
        } = preprocessed;
        self.parse_input(ParserInput::new(nodes), root_file, macros, discarded)
            .map(|ast| (ast, files))
            .map_err(FrontendError::Parse)
    }

    pub fn preprocessed_fingerprint(&self, preprocessed: &Preprocessed) -> u64 {
        let mut hasher = DefaultHasher::new();
        preprocessed.nodes.hash(&mut hasher);
        preprocessed.macros.hash(&mut hasher);
        preprocessed.discarded.hash(&mut hasher);
        preprocessed
            .files
            .paths()
            .for_each(|path| path.hash(&mut hasher));
        self.biggest_alignment.hash(&mut hasher);
        for diagnostic in &self.directive_diagnostics {
            diagnostic.text.hash(&mut hasher);
        }
        hasher.finish()
    }

    pub fn preprocess_file(&mut self, path: &Path) -> Result<(Vec<PPNode>, Files), FrontendError> {
        let search = self.search.clone();
        let dialect = self.dialect.clone();
        let mut pp = Preprocessor::new(&search, &dialect).map_err(FrontendError::PP)?;
        let mut nodes = self.prepare_preprocessor(&mut pp)?;
        let main = pp.parse_file(path);
        self.directive_diagnostics = std::mem::take(&mut pp.directive_diagnostics);
        nodes.extend(main.map_err(FrontendError::PP)?);
        Ok((nodes, pp.files))
    }

    pub fn preprocess_file_traced(
        &mut self,
        path: &Path,
    ) -> Result<(Vec<PPNode>, Files, PreprocessTrace), FrontendError> {
        let search = self.search.clone();
        let dialect = self.dialect.clone();
        let mut pp = Preprocessor::new(&search, &dialect).map_err(FrontendError::PP)?;
        pp.enable_trace();
        let mut nodes = self.prepare_preprocessor(&mut pp)?;
        let main = pp.parse_file(path);
        self.directive_diagnostics = std::mem::take(&mut pp.directive_diagnostics);
        nodes.extend(main.map_err(FrontendError::PP)?);
        let trace = pp.take_trace().ok_or_else(|| {
            FrontendError::Parse(ParseError::new(
                display_path(path),
                "",
                0,
                0,
                "preprocessor did not produce a trace",
            ))
        })?;
        Ok((nodes, pp.files, trace))
    }

    fn error_at_tokens(
        &self,
        tokens: &[Span<Token>],
        position: usize,
        message: impl Into<String>,
    ) -> ParseError {
        let message = message.into();
        let end = position.saturating_add(1).min(tokens.len());
        for token in tokens[..end].iter().rev() {
            let loc = token.expansion;
            let Some(path) = self.files.get_path(loc.file) else {
                continue;
            };
            let Ok(source) = std::fs::read(path).map(|bytes| decode_source_bytes(&bytes)) else {
                continue;
            };
            if loc.offset >= source.len() {
                continue;
            }
            let length = loc.length.max(1).min(source.len() - loc.offset);
            return ParseError::new(display_path(path), source, loc.offset, length, message);
        }
        let offset = self.source.len().saturating_sub(1);
        ParseError::new(
            self.source_name.clone(),
            self.source.clone(),
            offset,
            usize::from(!self.source.is_empty()),
            message,
        )
    }

    pub(crate) fn define_tag(&self, mut definition: Span<TagDefinition>) -> TagId {
        let mut tags = self.tags.borrow_mut();
        let id = TagId(tags.len());
        definition.value.id = id;
        tags.push(definition);
        id
    }
}

pub(crate) fn string_literal_content(token: &Token) -> Option<&str> {
    match token {
        Token::StringLit(value)
        | Token::Utf8StringLit(value)
        | Token::Utf16StringLit(value)
        | Token::Utf32StringLit(value)
        | Token::WideStringLit(value) => Some(value),
        _ => None,
    }
}

pub(crate) fn span_tokens<T>(
    value: T,
    tokens: &[Span<Token>],
    context: ParseContext<'_>,
) -> Span<T> {
    match context.parser() {
        Some(parser) => parser.cover_tokens(value, tokens, 0, tokens.len()),
        None => Span::cover(value, tokens),
    }
}

fn synthetic_span<T>(value: T) -> Span<T> {
    let loc = crate::ast::Loc::new(FileId(0), 0, 0);
    Span::new(value, loc, loc)
}
