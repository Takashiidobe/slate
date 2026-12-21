mod define;
mod embed;
mod error;
mod expand;
mod has_checks;
mod hide_set;
mod include;
mod invocations;
mod lexed;
mod math;
mod print;
mod syntax;
mod trace;
mod traditional;

use crate::ast::{FileId, HeaderKind, Loc, Provenance, Span};
use crate::attribute_support;
use crate::charset::Charset;
use crate::compiler_args::CompilerFlavor;
use crate::compiler_options::{
    MsvcArchLevel, MsvcArm64Arch, MsvcFavor, MsvcFloatingModel, MsvcRuntimeLibrary, StackProtector,
};
use crate::const_expr;
use crate::diagnostics::{DiagnosticContext, Warning};
use crate::dialect::Dialect;
use crate::files::{Files, SearchPaths, display_path};
use crate::lexer::{Lexer, Token, TokenSpanExt, keyword_token, token_spelling};
use crate::target::isa::TargetIsa;
use crate::target::x86_isa::X86Feature;
use crate::target_info::TargetFamily;
pub use error::{DirectiveDiagnostic, DirectiveErrors, PPError};
use error::{PPErrorKind, PPFailure};
use expand::{PPToken, Piece, Stream};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use hide_set::HideSets;
use include::read_source;
pub(crate) use invocations::DiscardedCondition;
pub use lexed::reuse_lexed_sources;
use miette::Severity;
pub use print::{write_preprocessed, write_trace};
use std::cell::Cell;
use std::path::{Path, PathBuf};
use std::rc::Rc;
use std::time::SystemTime;
use syntax::{Directive, DirectiveName, Line, TokenSource, directive_spelling, identifier};
pub use trace::{
    Arm, ArmState, Branch, Conditional as TracedConditional, ConditionalId, ContextId,
    Dependencies, Expansion, FeatureSet, MacroEvent, MacroEventId, MacroEventKind, MacroRead,
    MacroSet, PreprocessTrace, RootFeatures, TokenTrace,
};

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum MacroOption {
    Define(String),
    Undef(String),
}

#[derive(Debug, Default, Clone, PartialEq, Eq)]
pub struct PreprocessorInputs {
    pub macros: Vec<MacroOption>,
    pub imacros: Vec<PathBuf>,
    pub includes: Vec<PathBuf>,
    pub main_file_name: Option<String>,
    pub macro_declarations: MacroDeclarations,
}

pub type MacroDeclarations = std::sync::Arc<std::collections::BTreeMap<String, String>>;

pub type PPNode = Span<PPNodeKind>;

#[derive(Debug, Clone, PartialEq, Hash)]
pub enum PPNodeKind {
    Comment {
        text: String,
        provenance: Provenance,
        layout: CommentLayout,
    },
    Code {
        tokens: Vec<Span<Token>>,
        provenance: Provenance,
        trace: Vec<TokenTrace>,
    },
    Pragma {
        text: String,
        tokens: Vec<Span<Token>>,
        provenance: Provenance,
        trace: Vec<TokenTrace>,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct CommentLayout {
    pub placement: CommentPlacement,
    pub column: usize,
    pub follower: CommentFollower,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum CommentPlacement {
    OwnLine,
    AfterCode,
    Directive,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum CommentFollower {
    SameLineComment,
    NextLineComment,
    Code,
    Separated,
}

impl CommentLayout {
    fn scan(source: &str, loc: Loc, directive: bool) -> Self {
        let bytes = source.as_bytes();
        let start = loc.offset.min(bytes.len());
        let line_start = bytes[..start]
            .iter()
            .rposition(|&byte| byte == b'\n')
            .map_or(0, |newline| newline + 1);
        let placement = if directive {
            CommentPlacement::Directive
        } else if bytes[line_start..start].iter().all(u8::is_ascii_whitespace) {
            CommentPlacement::OwnLine
        } else {
            CommentPlacement::AfterCode
        };
        let mut index = (loc.offset + loc.length).min(bytes.len());
        let mut newlines = 0;
        while let Some(&byte) = bytes.get(index) {
            match byte {
                b'#' if conditional_directive(&source[index + 1..]) => {
                    index += bytes[index..]
                        .iter()
                        .position(|&byte| byte == b'\n')
                        .unwrap_or(bytes.len() - index);
                }
                b'\n' => newlines += 1,
                b'\\' if matches!(bytes.get(index + 1), Some(b'\n' | b'\r')) => {}
                _ if byte.is_ascii_whitespace() => {}
                _ => break,
            }
            index += 1;
        }
        let follower = match (newlines, bytes.get(index..index + 2)) {
            (2.., _) | (_, None) => CommentFollower::Separated,
            (0, Some(b"/*" | b"//")) => CommentFollower::SameLineComment,
            (_, Some(b"/*" | b"//")) => CommentFollower::NextLineComment,
            (_, Some([b'#' | b'}', _])) => CommentFollower::Separated,
            _ => CommentFollower::Code,
        };
        Self {
            placement,
            column: start - line_start,
            follower,
        }
    }
}

fn conditional_directive(rest: &str) -> bool {
    let name = rest
        .trim_start_matches([' ', '\t'])
        .split(|c: char| !c.is_ascii_alphanumeric() && c != '_')
        .next()
        .unwrap_or("");
    DirectiveName::from_spelling(name).is_conditional()
}

const GNU_COMPATIBILITY_MACROS: &[(&str, &str)] = &[
    ("__GNUC__", "4"),
    ("__GNUC_MINOR__", "2"),
    ("__GNUC_PATCHLEVEL__", "1"),
    ("__GXX_ABI_VERSION", "1002"),
];

const CLANG_FIXED_POINT_MACROS: &[(&str, &str)] = &[
    ("__ACCUM_EPSILON__", "0.000030517578125K"),
    ("__ACCUM_FBIT__", "15"),
    ("__ACCUM_IBIT__", "16"),
    ("__ACCUM_MAX__", "65535.999969482421875K"),
    ("__ACCUM_MIN__", "(-32768.0K-32768.0K)"),
    ("__FRACT_EPSILON__", "0.000030517578125R"),
    ("__FRACT_FBIT__", "15"),
    ("__FRACT_MAX__", "0.999969482421875R"),
    ("__FRACT_MIN__", "(-0.5R-0.5R)"),
    ("__LACCUM_EPSILON__", "0.0000000004656612873077392578125LK"),
    ("__LACCUM_FBIT__", "31"),
    ("__LACCUM_IBIT__", "32"),
    (
        "__LACCUM_MAX__",
        "4294967295.9999999995343387126922607421875LK",
    ),
    ("__LACCUM_MIN__", "(-2147483648.0LK-2147483648.0LK)"),
    ("__LFRACT_EPSILON__", "0.0000000004656612873077392578125LR"),
    ("__LFRACT_FBIT__", "31"),
    ("__LFRACT_MAX__", "0.9999999995343387126922607421875LR"),
    ("__LFRACT_MIN__", "(-0.5LR-0.5LR)"),
    ("__SACCUM_EPSILON__", "0.0078125HK"),
    ("__SACCUM_FBIT__", "7"),
    ("__SACCUM_IBIT__", "8"),
    ("__SACCUM_MAX__", "255.9921875HK"),
    ("__SACCUM_MIN__", "(-128.0HK-128.0HK)"),
    ("__SFRACT_EPSILON__", "0.0078125HR"),
    ("__SFRACT_FBIT__", "7"),
    ("__SFRACT_MAX__", "0.9921875HR"),
    ("__SFRACT_MIN__", "(-0.5HR-0.5HR)"),
    ("__UACCUM_EPSILON__", "0.0000152587890625UK"),
    ("__UACCUM_FBIT__", "16"),
    ("__UACCUM_IBIT__", "16"),
    ("__UACCUM_MAX__", "65535.9999847412109375UK"),
    ("__UFRACT_EPSILON__", "0.0000152587890625UR"),
    ("__UFRACT_FBIT__", "16"),
    ("__UFRACT_MAX__", "0.9999847412109375UR"),
    (
        "__ULACCUM_EPSILON__",
        "0.00000000023283064365386962890625ULK",
    ),
    ("__ULACCUM_FBIT__", "32"),
    ("__ULACCUM_IBIT__", "32"),
    (
        "__ULACCUM_MAX__",
        "4294967295.99999999976716935634613037109375ULK",
    ),
    (
        "__ULFRACT_EPSILON__",
        "0.00000000023283064365386962890625ULR",
    ),
    ("__ULFRACT_FBIT__", "32"),
    ("__ULFRACT_MAX__", "0.99999999976716935634613037109375ULR"),
    ("__USACCUM_EPSILON__", "0.00390625UHK"),
    ("__USACCUM_FBIT__", "8"),
    ("__USACCUM_IBIT__", "8"),
    ("__USACCUM_MAX__", "255.99609375UHK"),
    ("__USFRACT_EPSILON__", "0.00390625UHR"),
    ("__USFRACT_FBIT__", "8"),
    ("__USFRACT_MAX__", "0.99609375UHR"),
];

// expanded by expand_builtin_macro; msvc lacks the gnu-only ones
const BUILTIN_MACROS: &[&str] = &[
    "__LINE__",
    "__FILE__",
    "__COUNTER__",
    "__DATE__",
    "__TIME__",
    "__TIMESTAMP__",
];
const GNU_BUILTIN_MACROS: &[&str] = &["__FILE_NAME__", "__BASE_FILE__", "__INCLUDE_LEVEL__"];
const MSVC_BUILTIN_MACROS: &[&str] = &["__FUNCTION__"];

const STDC_PREDEF_MACROS: &[&str] = &[
    "_STDC_PREDEF_H",
    "__STDC_IEC_559__",
    "__STDC_IEC_559_COMPLEX__",
    "__STDC_IEC_60559_BFP__",
    "__STDC_IEC_60559_COMPLEX__",
    "__STDC_ISO_10646__",
];

const MSC_VERSION_MACROS: &[&str] = &[
    "_MSC_VER",
    "_MSC_FULL_VER",
    "_MSC_BUILD",
    "_MSVC_CONSTEXPR_ATTRIBUTE",
    "_CRT_USE_BUILTIN_OFFSETOF",
];

const MSVC_UNDEFINABLE_PREDEFINES: &[&str] = &[
    "_MSC_VER",
    "_MSC_FULL_VER",
    "_MSC_BUILD",
    "_MT",
    "_DLL",
    "_DEBUG",
    "_VC_NODEFAULTLIB",
    "_CHAR_UNSIGNED",
    "_ISO_VOLATILE",
    "_WIN32",
    "_WIN64",
    "_M_X64",
    "_M_AMD64",
    "_M_IX86",
    "_M_IX86_FP",
    "_M_ARM64",
    "_M_ARM64_EXTENSION",
    "_CMMN_INTRIN_FUNC",
    "_M_FP_PRECISE",
    "_M_FP_STRICT",
    "_M_FP_FAST",
    "_M_FP_CONTRACT",
    "_M_FP_EXCEPT",
];

fn string_spelling(text: &str) -> String {
    text.replace('\\', "\\\\").replace('"', "\\\"")
}

fn survives_undef(name: &str) -> bool {
    name.starts_with("__STDC") || name == "_STDC_PREDEF_H"
}

fn is_msvc_undefinable_predefine(name: &str) -> bool {
    MSVC_UNDEFINABLE_PREDEFINES.contains(&name) || name.starts_with("__ARM_")
}

#[derive(Debug, Clone, PartialEq)]
pub struct MacroDef {
    pub parameters: Option<Vec<String>>,
    pub variadic: bool,
    pub replacement: Vec<Span<Token>>,
    pub builtin: bool,
    pub from_source: bool,
    pub comments: Vec<Loc>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct MacroEntry {
    pub definition: Rc<MacroDef>,
    pub provenance: Provenance,
    pub trace_event: Option<MacroEventId>,
}

struct Conditional {
    opening: Loc,
    in_else: bool,
    taken: bool,
}

impl Conditional {
    fn new(directive: &Directive) -> Self {
        Self {
            opening: directive.loc,
            in_else: false,
            taken: false,
        }
    }

    fn advance(&mut self, directive: &Directive) -> Result<(), PPFailure> {
        match directive.name {
            DirectiveName::Else if self.in_else => {
                Err(PPFailure::at(directive.loc, PPErrorKind::MultipleElse))
            }
            DirectiveName::Else => {
                self.in_else = true;
                Ok(())
            }
            name if self.in_else => Err(PPFailure::at(
                directive.loc,
                PPErrorKind::ElifAfterElse(directive_spelling(name)),
            )),
            _ => Ok(()),
        }
    }
}

pub(super) struct FileInput<'s> {
    source: TokenSource<'s>,
    conditionals: Vec<Conditional>,
    group: Group,
}

enum GuardScan {
    Start,
    Open(String),
    Closed(String),
    Unguarded,
}

// the physical lines one text line's expansion read, and what they carried besides code
#[derive(Default)]
struct Group {
    start: Option<Loc>,
    end: Option<Loc>,
    trailing: Vec<Span<String>>,
    deferred: Vec<PPNode>,
}

impl Group {
    fn extend(&mut self, tokens: &[Span<Token>]) {
        if let (Some(first), Some(last)) = (tokens.first(), tokens.last()) {
            self.start.get_or_insert(first.spelling);
            self.end = Some(last.spelling);
        }
    }

    fn loc(&self) -> Option<Loc> {
        Some(self.start?.through(self.end?))
    }
}

#[derive(Debug, Clone)]
struct LineOverride {
    at_line: usize,
    presumed_line: i64,
    presumed_file: String,
}

pub struct Preprocessor<'a> {
    pub files: Files,
    pub macros: foldhash::HashMap<String, MacroEntry>,
    pub main_file: Option<FileId>,
    outermost_system_header: Option<FileId>,
    search: &'a SearchPaths,
    open_stack: Vec<PathBuf>,
    sources: HashMap<FileId, String>,
    pub(crate) line_starts: HashMap<FileId, std::sync::Arc<[usize]>>,
    pragma_once: HashSet<PathBuf>,
    included_files: HashSet<PathBuf>,
    source_files: HashSet<FileId>,
    include_guards: HashMap<FileId, String>,
    pushed_macros: HashMap<String, Vec<Option<MacroEntry>>>,
    poisoned: HashSet<String>,
    math: math::PragmaMath,
    assertions: HashMap<String, Vec<Answer>>,
    pub directive_diagnostics: Vec<DirectiveDiagnostic>,
    line_overrides: HashMap<FileId, Vec<LineOverride>>,
    presumed_names: HashMap<FileId, String>,
    counter: Cell<i64>,
    source_position: Option<Loc>,
    hide_sets: HideSets,
    build_time: SystemTime,
    dialect: &'a Dialect,
    trace: Option<Box<PreprocessTrace>>,
    invocations: invocations::InvocationRecorder,
    define_comments: Vec<Loc>,
    pub macro_declarations: MacroDeclarations,
}

impl<'a> Preprocessor<'a> {
    fn lex(&self, src: &str) -> Vec<Span<Token>> {
        Lexer::new(FileId(0), src, self.dialect.features()).tokenize()
    }

    pub fn new(search: &'a SearchPaths, dialect: &'a Dialect) -> Result<Self, PPError> {
        let mut preprocessor = Preprocessor {
            files: Files::new(),
            macros: foldhash::HashMap::default(),
            main_file: None,
            outermost_system_header: None,
            search,
            open_stack: Vec::new(),
            sources: HashMap::new(),
            line_starts: HashMap::new(),
            pragma_once: HashSet::new(),
            included_files: HashSet::new(),
            source_files: HashSet::new(),
            include_guards: HashMap::new(),
            pushed_macros: HashMap::new(),
            poisoned: HashSet::new(),
            math: math::PragmaMath::new(
                dialect.options().math,
                dialect.options().codegen.optimization,
            ),
            assertions: HashMap::new(),
            directive_diagnostics: Vec::new(),
            line_overrides: HashMap::new(),
            presumed_names: HashMap::new(),
            counter: Cell::new(0),
            source_position: None,
            hide_sets: HideSets::new(),
            trace: None,
            invocations: invocations::InvocationRecorder::default(),
            define_comments: Vec::new(),
            macro_declarations: MacroDeclarations::default(),
            build_time: build_time(),
            dialect,
        };
        preprocessor.configure()?;
        Ok(preprocessor)
    }

    fn seed_builtin_macros(
        &mut self,
        target: &crate::target_info::TargetInfo,
        flavor: CompilerFlavor,
    ) -> Result<(), PPError> {
        let Some(predefines) = target.profile.predefines(flavor) else {
            return Err(
                self.render_error(PPFailure::unlocated(PPErrorKind::Directive(format!(
                    "no predefines for {flavor:?} on {}",
                    target.triple
                )))),
            );
        };
        let gnu_namespace = if self.dialect.standard().is_gnu() {
            predefines.gnu_namespace
        } else {
            ""
        };
        for (name, source) in [
            (predefines.name, predefines.source),
            ("<slate-target-defaults>", predefines.defaults),
            ("<slate-gnu-namespace-predefines>", gnu_namespace),
        ]
        .into_iter()
        .filter(|(_, source)| !source.is_empty())
        {
            let file = self.files.intern(PathBuf::from(name), HeaderKind::System);
            let Ok(nodes) = self.parse_source(source, file) else {
                continue;
            };
            if !nodes.is_empty() {
                continue;
            }
        }
        if flavor.is_clang() {
            self.seed_microsoft_mode_predefines(target)?;
        }
        self.seed_standard_predefines()
    }

    fn seed_microsoft_mode_predefines(
        &mut self,
        target: &crate::target_info::TargetInfo,
    ) -> Result<(), PPError> {
        let captured = target.environment == crate::target_info::TargetEnvironment::Msvc;
        let features = self.dialect.features();
        let mut defines = Vec::new();
        let mut removed = Vec::new();
        let stdc = !features.microsoft_compatibility;
        let gnuc_version = self.dialect.options().gnuc_version;
        let gnu = gnuc_version.map_or(stdc, |version| version != [0; 3]);
        match (stdc, captured) {
            (false, false) => removed.push("__STDC__".to_owned()),
            (true, true) => defines.push(("__STDC__".into(), "1".into())),
            _ => {}
        }
        match (gnu, captured) {
            (false, false) => {
                removed.extend(
                    GNU_COMPATIBILITY_MACROS
                        .iter()
                        .map(|(name, _)| name.to_string()),
                );
                removed.extend(
                    self.macros
                        .keys()
                        .filter(|name| name.starts_with("__GCC_ATOMIC_"))
                        .cloned(),
                );
            }
            (true, true) => {
                defines.extend(
                    GNU_COMPATIBILITY_MACROS
                        .iter()
                        .map(|&(name, value)| (name.into(), value.into())),
                );
                defines.push(("__GCC_ATOMIC_TEST_AND_SET_TRUEVAL".into(), "1".into()));
                for name in self.macros.keys() {
                    if let Some(kind) = name.strip_prefix("__CLANG_ATOMIC_")
                        && let Some(value) = self.scalar_macro_spelling(name)
                    {
                        defines.push((format!("__GCC_ATOMIC_{kind}"), value));
                    }
                }
            }
            _ => {}
        }
        if let (true, Some(version)) = (gnu, gnuc_version) {
            for (name, part) in ["__GNUC__", "__GNUC_MINOR__", "__GNUC_PATCHLEVEL__"]
                .into_iter()
                .zip(version)
            {
                removed.push(name.to_owned());
                defines.retain(|(defined, _)| defined != name);
                defines.push((name.into(), part.to_string()));
            }
        }
        let i686 = target.family == crate::target_info::TargetFamily::X86;
        match (features.microsoft_extensions, captured) {
            (true, false) if i686 => defines.push(("_M_IX86_FP".into(), "2".into())),
            (false, true) => removed.extend(["_MSC_EXTENSIONS".into(), "_M_IX86_FP".into()]),
            _ => {}
        }
        if captured && self.dialect.options().microsoft.extensions == Some(false) {
            removed.extend(MSC_VERSION_MACROS.iter().copied().map(String::from));
        } else if let (true, Some([major, minor, build])) =
            (captured, self.dialect.options().msc_version)
        {
            let msc_ver = u64::from(major) * 100 + u64::from(minor);
            removed.extend([
                "_MSC_VER".into(),
                "_MSC_FULL_VER".into(),
                "_MSC_BUILD".into(),
            ]);
            defines.push(("_MSC_VER".into(), msc_ver.to_string()));
            defines.push((
                "_MSC_FULL_VER".into(),
                (msc_ver * 100_000 + u64::from(build)).to_string(),
            ));
            defines.push(("_MSC_BUILD".into(), "1".into()));
        }
        for name in &removed {
            self.macros.remove(name);
        }
        if defines.is_empty() {
            return Ok(());
        }
        let source: String = defines
            .iter()
            .map(|(name, value)| format!("#define {name} {value}\n"))
            .collect();
        let file = self
            .files
            .intern(PathBuf::from("<microsoft modes>"), HeaderKind::System);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    fn seed_standard_predefines(&mut self) -> Result<(), PPError> {
        match (
            self.dialect
                .standard()
                .predefined_stdc_version(self.dialect.flavor()),
            self.macros.get_mut("__STDC_VERSION__"),
        ) {
            (Some(version), Some(entry)) => {
                let replacement = &mut Rc::make_mut(&mut entry.definition).replacement;
                if let Some(token) = replacement.first_mut() {
                    token.value = Token::IntLit(format!("{version}L").into());
                    replacement.truncate(1);
                }
            }
            (None, _) => {
                self.macros.remove("__STDC_VERSION__");
            }
            (Some(_), None) => {}
        }

        let mut defines = Vec::new();
        if !self.dialect.standard().is_gnu() && !self.dialect.features().microsoft_compatibility {
            defines.push(("__STRICT_ANSI__".to_string(), "1".to_string()));
        }
        if self.macros.contains_key("__GNUC__") {
            let inline_semantics = if self.dialect.standard().at_least_c99() {
                "__GNUC_STDC_INLINE__"
            } else {
                "__GNUC_GNU_INLINE__"
            };
            defines.push((inline_semantics.to_string(), "1".to_string()));
        }
        if self
            .dialect
            .standard()
            .stdc_version()
            .is_some_and(|version| version >= 202311)
        {
            defines.extend(self.c23_predefines());
        }
        let standard = self.dialect.standard();
        if self.dialect.flavor().is_gcc()
            && !standard.at_least_c11()
            && standard != crate::compiler_args::LanguageStandard::Gnu99
        {
            self.macros.remove("__STDC_UTF_16__");
            self.macros.remove("__STDC_UTF_32__");
        }

        for name in [
            "__STRICT_ANSI__",
            "__GNUC_STDC_INLINE__",
            "__GNUC_GNU_INLINE__",
            "__BOOL_DEFINED",
            "__CHAR8_TYPE__",
            "__CLANG_ATOMIC_CHAR8_T_LOCK_FREE",
            "__GCC_ATOMIC_CHAR8_T_LOCK_FREE",
        ] {
            self.macros.remove(name);
        }
        for name in self
            .macros
            .keys()
            .filter(|name| Self::is_binary_format_macro(name))
            .cloned()
            .collect::<Vec<_>>()
        {
            self.macros.remove(&name);
        }

        if defines.is_empty() {
            return Ok(());
        }
        let source: String = defines
            .iter()
            .map(|(name, value)| format!("#define {name} {value}\n"))
            .collect();
        let file = self
            .files
            .intern(PathBuf::from("<standard predefines>"), HeaderKind::System);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    fn is_binary_format_macro(name: &str) -> bool {
        name.ends_with("_FMTb__") || name.ends_with("_FMTB__")
    }

    fn c23_predefines(&self) -> Vec<(String, String)> {
        let mut defines = vec![("__CHAR8_TYPE__".to_string(), "unsigned char".to_string())];
        if self.macros.contains_key("_MSC_VER") {
            defines.push(("__BOOL_DEFINED".to_string(), "1".to_string()));
        }
        for prefix in ["__CLANG_ATOMIC", "__GCC_ATOMIC"] {
            if let Some(value) = self.scalar_macro_spelling(&format!("{prefix}_CHAR_LOCK_FREE")) {
                defines.push((format!("{prefix}_CHAR8_T_LOCK_FREE"), value));
            }
        }
        for (hex, binary) in [('x', 'b'), ('X', 'B')] {
            let suffix = format!("_FMT{hex}__");
            for name in self.macros.keys().filter(|name| name.ends_with(&suffix)) {
                let Some(format) = self.string_macro_text(name) else {
                    continue;
                };
                let Some(modifier) = format.strip_suffix(hex) else {
                    continue;
                };
                defines.push((
                    format!("{}_FMT{binary}__", &name[..name.len() - suffix.len()]),
                    format!("\"{modifier}{binary}\""),
                ));
            }
        }
        defines
    }

    fn scalar_macro_spelling(&self, name: &str) -> Option<String> {
        match self.macros.get(name)?.definition.replacement.as_slice() {
            [only] => match &only.value {
                Token::IntLit(text) => Some(text.to_string()),
                _ => None,
            },
            _ => None,
        }
    }

    fn string_macro_text(&self, name: &str) -> Option<String> {
        match self.macros.get(name)?.definition.replacement.as_slice() {
            [only] => match &only.value {
                Token::StringLit(text) => Some(text.to_string()),
                _ => None,
            },
            _ => None,
        }
    }

    pub fn define_all(&mut self, defines: &[String]) -> Result<(), PPError> {
        let source: String = defines
            .iter()
            .map(|define| {
                let define = define.trim_start_matches("-D");
                match define.split_once('=') {
                    Some((name, value)) => format!("#define {name} {value}\n"),
                    None => format!("#define {define} 1\n"),
                }
            })
            .collect();
        let file = self
            .files
            .intern(PathBuf::from("<command line>"), HeaderKind::User);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    pub fn apply_macro_options(&mut self, options: &[MacroOption]) -> Result<(), PPError> {
        let source: String = options
            .iter()
            .map(|option| match option {
                MacroOption::Define(define) => match define.split_once('=') {
                    Some((name, value)) => format!("#define {name} {value}\n"),
                    None => format!("#define {define} 1\n"),
                },
                MacroOption::Undef(name) => format!("#undef {name}\n"),
            })
            .collect();
        let file = self
            .files
            .intern(PathBuf::from("<command line>"), HeaderKind::User);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    pub fn process_forced_file(&mut self, path: &Path) -> Result<(FileId, Vec<PPNode>), PPError> {
        let file = self
            .files
            .intern(PathBuf::from("<command line>"), HeaderKind::User);
        let include = include::IncludeDirective::Quoted(path.to_string_lossy().into_owned());
        let (resolved, kind) = self.resolve_include(&include, file).ok_or_else(|| {
            self.render_error(PPFailure::unlocated(PPErrorKind::HeaderNotFound(
                include.to_string(),
            )))
        })?;
        let included = self.files.intern(resolved, kind);
        let nodes = self
            .resolve_and_parse_include(&include, Loc::new(file, 0, 0))
            .map_err(|failure| self.render_error(failure))?;
        Ok((included, nodes))
    }

    pub fn predeclared_typedefs(&mut self) -> Result<Vec<PPNode>, PPError> {
        let mut source = String::new();
        if self.dialect.flavor() == CompilerFlavor::Clang {
            source.push_str(
                "struct __NSConstantString_tag { const int *isa; int flags; const char *str; long length; };\n\
                 typedef struct __NSConstantString_tag __NSConstantString;\n",
            );
        }
        if self.dialect.flavor() == CompilerFlavor::Gcc
            && self.dialect.target().family == TargetFamily::AArch64
        {
            source.push_str(&crate::sema::gcc_aarch64_tuple_declarations());
        }
        if self.dialect.features().microsoft_compatibility {
            source.push_str(&self.size_type_declaration());
        }
        if source.is_empty() {
            return Ok(Vec::new());
        }
        let file = self
            .files
            .intern(PathBuf::from("<built-in>"), HeaderKind::System);
        self.parse_source(&source, file)
            .map_err(|failure| self.render_error(failure))
    }

    fn size_type_declaration(&self) -> String {
        let target = self.dialect.target();
        let size_type = if target.pointer_width == target.int_width {
            "unsigned int"
        } else if target.pointer_width == target.long_width {
            "unsigned long"
        } else {
            "unsigned long long"
        };
        format!("typedef {size_type} size_t;\n")
    }

    fn seed_builtin_names(&mut self, flavor: CompilerFlavor) {
        let file = self
            .files
            .intern(PathBuf::from("<built-in>"), HeaderKind::System);
        let provenance = self.provenance(Loc::new(file, 0, 0));
        let gnu = match flavor {
            CompilerFlavor::Msvc => MSVC_BUILTIN_MACROS,
            CompilerFlavor::Clang | CompilerFlavor::Gcc => GNU_BUILTIN_MACROS,
        };
        for name in BUILTIN_MACROS.iter().chain(gnu) {
            let definition = MacroDef {
                parameters: None,
                variadic: false,
                replacement: Vec::new(),
                builtin: true,
                from_source: false,
                comments: Vec::new(),
            };
            self.macros.insert(
                name.to_string(),
                MacroEntry {
                    definition: Rc::new(definition),
                    provenance,
                    trace_event: None,
                },
            );
        }
    }

    // msvc ignores #define and #undef of its builtin macros (warning C4117)
    fn is_reserved_macro(&self, name: &str) -> bool {
        self.dialect.flavor().is_msvc()
            && (name == "defined"
                || self.macros.get(name).is_some_and(|entry| {
                    entry.definition.builtin || MSVC_RESERVED_PREDEFINES.contains(&name)
                }))
    }

    fn seed_gnu_linux_assertions(
        &mut self,
        family: crate::target_info::TargetFamily,
    ) -> Result<(), PPError> {
        use crate::target_info::TargetFamily;
        let machine = match family {
            TargetFamily::X86_64 => Some("x86_64"),
            TargetFamily::X86 => Some("i386"),
            TargetFamily::Arm32 => Some("arm"),
            TargetFamily::AArch64 => None,
        };
        let mut source =
            String::from("#assert system(linux)\n#assert system(unix)\n#assert system(posix)\n");
        if let Some(machine) = machine {
            source.push_str(&format!(
                "#assert cpu({machine})\n#assert machine({machine})\n"
            ));
        }
        let file = self
            .files
            .intern(PathBuf::from("<target assertions>"), HeaderKind::System);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    fn configure(&mut self) -> Result<(), PPError> {
        let dialect = self.dialect;
        let (target, options, flavor) = (dialect.target(), dialect.options(), dialect.flavor());
        self.seed_builtin_names(flavor);
        self.seed_builtin_macros(target, flavor)?;
        if flavor.is_gcc()
            && matches!(
                target.os,
                crate::target_info::TargetOs::Linux | crate::target_info::TargetOs::Android
            )
        {
            self.seed_gnu_linux_assertions(target.family)?;
        }
        if self.macros.contains_key("__GNUC__") {
            use crate::compiler_options::InlineSemantics;
            let (selected, other) = match dialect.inline_semantics() {
                InlineSemantics::SupressDef => ("__GNUC_GNU_INLINE__", "__GNUC_STDC_INLINE__"),
                InlineSemantics::ProvideDef => ("__GNUC_STDC_INLINE__", "__GNUC_GNU_INLINE__"),
            };
            if let Some(entry) = self.macros.remove(other) {
                self.macros.insert(selected.to_owned(), entry);
            }
        }
        let mut defines = if target.os == crate::target_info::TargetOs::Windows && flavor.is_msvc()
        {
            Vec::new()
        } else {
            let mut defines = target.long_double.predefines();
            defines.extend(target.isa.predefines(
                target.family,
                flavor,
                !self.dialect.standard().is_gnu() || options.iso_flt_eval_method,
            ));
            defines
        };
        if flavor.is_msvc()
            && options.explicit_standard
            && let Some(version) = self.dialect.standard().stdc_version()
        {
            let version = if version == 202311 { 202312 } else { version };
            defines.push(format!("__STDC_VERSION__={version}L"));
            if version >= 201112 {
                let atomics = (!options.microsoft.c11_atomics).then_some("__STDC_NO_ATOMICS__");
                defines.extend(
                    atomics
                        .into_iter()
                        .chain(["__STDC_NO_COMPLEX__", "__STDC_NO_VLA__"])
                        .map(|name| format!("{name}=1")),
                );
            }
        }
        if self.dialect.features().blocks {
            defines.push("__BLOCKS__=1".to_owned());
        }
        if self.dialect.features().defer_ts {
            defines.push("__STDC_DEFER_TS25755__=1".to_owned());
        }
        if self.dialect.features().pascal_strings {
            defines.push("__PASCAL_STRINGS__=1".to_owned());
        }
        if flavor.is_clang() && self.dialect.features().fixed_point_keywords {
            defines.extend(
                CLANG_FIXED_POINT_MACROS
                    .iter()
                    .map(|(name, value)| format!("{name}={value}")),
            );
        }
        if flavor.is_msvc() && options.layout.char_signed == Some(false) {
            defines.push("_CHAR_UNSIGNED=1".to_owned());
        }
        if let (true, Some(level)) = (flavor.is_msvc(), options.microsoft.warning_level)
            && self.macros.contains_key("_MSVC_WARNING_LEVEL")
        {
            defines.push(format!("_MSVC_WARNING_LEVEL={level}L"));
        }
        if let (true, Some(charset)) = (flavor.is_msvc(), options.microsoft.execution_charset)
            && self.macros.contains_key("_MSVC_EXECUTION_CHARACTER_SET")
        {
            defines.push(format!(
                "_MSVC_EXECUTION_CHARACTER_SET={}",
                charset.code_page()
            ));
        }
        if flavor.is_msvc() && options.microsoft.utf8 {
            defines.push("_UTF8=1".to_owned());
        }
        if flavor.is_msvc() && self.macros.contains_key("_MSC_VER") {
            let floating_point = options.microsoft.floating_point;
            defines.extend(
                [
                    (
                        "_M_FP_PRECISE",
                        floating_point.model == Some(MsvcFloatingModel::Precise),
                    ),
                    (
                        "_M_FP_STRICT",
                        floating_point.model == Some(MsvcFloatingModel::Strict),
                    ),
                    (
                        "_M_FP_FAST",
                        floating_point.model == Some(MsvcFloatingModel::Fast),
                    ),
                    ("_M_FP_CONTRACT", floating_point.contracts()),
                    ("_M_FP_EXCEPT", floating_point.exceptions()),
                ]
                .into_iter()
                .filter(|(_, defined)| *defined)
                .map(|(name, _)| format!("{name}=1")),
            );
            defines.extend(self.msvc_arch_predefines());
            defines.extend(self.msvc_option_predefines());
        }
        if !flavor.is_msvc() {
            defines.extend(self.option_predefines());
            self.math_predefines(&mut defines);
            if !options.implicit_stdc_predef {
                defines.retain(|define| {
                    define
                        .split_once('=')
                        .is_none_or(|(name, _)| !STDC_PREDEF_MACROS.contains(&name))
                });
            }
        }
        for define in &defines {
            if let Some((name, _)) = define.split_once('=') {
                self.macros.remove(name);
            }
        }
        if flavor.is_msvc() && options.microsoft.undefine_predefined {
            self.macros
                .retain(|name, _| !is_msvc_undefinable_predefine(name));
            defines.retain(|define| {
                define
                    .split_once('=')
                    .is_none_or(|(name, _)| !is_msvc_undefinable_predefine(name))
            });
        }
        if options.undef_predefines {
            self.macros
                .retain(|name, entry| entry.definition.builtin || survives_undef(name));
            defines.retain(|define| {
                define
                    .split_once('=')
                    .is_none_or(|(name, _)| survives_undef(name))
            });
        }
        if defines.is_empty() {
            return Ok(());
        }
        let source: String = defines
            .iter()
            .enumerate()
            .filter_map(|(index, define)| {
                let (name, value) = define.split_once('=')?;
                let redefined = defines[index + 1..].iter().any(|later| {
                    later
                        .split_once('=')
                        .is_some_and(|(later, _)| later == name)
                });
                (!redefined).then(|| format!("#define {name} {value}\n"))
            })
            .collect();
        let file = self
            .files
            .intern(PathBuf::from("<target options>"), HeaderKind::User);
        self.parse_source(&source, file)
            .map(drop)
            .map_err(|failure| self.render_error(failure))
    }

    fn msvc_arm64_predefines(&mut self, arch: MsvcArm64Arch) -> Vec<String> {
        let mut defines = Vec::new();
        if (arch.major, arch.minor) != (8, 0) {
            defines.push(format!(
                "__ARM_ARCH={}",
                u32::from(arch.major) * 100 + u32::from(arch.minor)
            ));
            if arch.major == 8 {
                defines.push(format!("_M_ARM64_EXTENSION={}", 80 + arch.minor));
            } else {
                self.macros.remove("_M_ARM64_EXTENSION");
            }
        }
        if arch.lse {
            defines.push("__ARM_FEATURE_ATOMICS=1".to_owned());
        }
        if arch.rcpc > 0 {
            defines.push(format!("__ARM_FEATURE_RCPC={}", arch.rcpc));
        }
        defines
    }

    fn msvc_option_predefines(&mut self) -> Vec<String> {
        let microsoft = self.dialect.options().microsoft;
        let library = microsoft.runtime_library;
        let debug = microsoft.debug_dll
            || matches!(
                library,
                Some(MsvcRuntimeLibrary::StaticDebug | MsvcRuntimeLibrary::DynamicDebug)
            );
        let static_release = match library {
            Some(library) => library == MsvcRuntimeLibrary::Static,
            None => !debug,
        };
        if !static_release {
            self.macros.remove("_MSVC_MT");
        }
        if microsoft.iso_volatile == Some(false) {
            self.macros.remove("_ISO_VOLATILE");
        }
        if !self.dialect.features().ms_extensions {
            self.macros.remove("_MSC_EXTENSIONS");
        }
        let mut defines: Vec<String> = [
            ("_DEBUG", debug),
            (
                "_DLL",
                matches!(
                    library,
                    Some(MsvcRuntimeLibrary::Dynamic | MsvcRuntimeLibrary::DynamicDebug)
                ),
            ),
            ("_MSVC_MD", library == Some(MsvcRuntimeLibrary::Dynamic)),
            ("__MSVC_RUNTIME_CHECKS", microsoft.runtime_checks.is_some()),
            (
                "_RTC_CONVERSION_CHECKS_ENABLED",
                microsoft
                    .runtime_checks
                    .is_some_and(|checks| checks.conversion),
            ),
            ("_ISO_VOLATILE", microsoft.iso_volatile == Some(true)),
            ("_GUARDOVERFLOW_CRT_ALLOCATORS", microsoft.sdl),
            ("_KERNEL_MODE", microsoft.kernel),
            ("__SANITIZE_ADDRESS__", microsoft.address_sanitizer),
            ("_CONTROL_FLOW_GUARD", microsoft.control_flow_guard),
            ("_VC_NODEFAULTLIB", microsoft.no_default_lib),
            ("__ATOM__", microsoft.favor == Some(MsvcFavor::Atom)),
            ("_NO_PREFETCHW", microsoft.favor == Some(MsvcFavor::Intel64)),
            ("__STDC__", microsoft.strict_ansi || microsoft.stdc_macro),
        ]
        .into_iter()
        .filter(|(_, defined)| *defined)
        .map(|(name, _)| format!("{name}=1"))
        .collect();
        if let Some(intel) = microsoft.intel_float_conversions {
            defines.push(format!("__FPCVT_IA__={}", u8::from(intel)));
        }
        defines
    }

    fn msvc_arch_predefines(&mut self) -> Vec<String> {
        let microsoft = &self.dialect.options().microsoft;
        if let Some(arch) = microsoft.arm64_arch {
            return self.msvc_arm64_predefines(arch);
        }
        let x64 = self.dialect.target().family == crate::target_info::TargetFamily::X86_64;
        let mut names = Vec::new();
        if microsoft.apx {
            names.extend([
                "__APX_F__",
                "__EGPR__",
                "__PUSH2POP2__",
                "__PPX__",
                "__NDD__",
                "__CCMP__",
                "__NF__",
                "__CF__",
                "__ZU__",
            ]);
        }
        let Some(arch) = microsoft.arch else {
            return names.iter().map(|name| format!("{name}=1")).collect();
        };
        if x64 {
            names.push("_NO_PREFETCHW");
        }
        for (level, macros) in [
            (MsvcArchLevel::Avx, &["__AVX__"][..]),
            (MsvcArchLevel::Avx2, &["__AVX2__"]),
            (
                MsvcArchLevel::Avx512,
                &[
                    "__AVX512F__",
                    "__AVX512CD__",
                    "__AVX512BW__",
                    "__AVX512DQ__",
                    "__AVX512VL__",
                ],
            ),
        ] {
            if arch.level >= level {
                names.extend(macros);
            }
        }
        let mut defines: Vec<String> = names.iter().map(|name| format!("{name}=1")).collect();
        if let Some(version) = arch.avx10 {
            defines.push(format!("__AVX10_VER__={version}"));
        }
        let fp = match arch.level {
            MsvcArchLevel::Ia32 => Some(0),
            MsvcArchLevel::Sse => Some(1),
            _ => None,
        };
        if let Some(fp) = fp
            && self.macros.contains_key("_M_IX86_FP")
        {
            defines.push(format!("_M_IX86_FP={fp}"));
        }
        defines
    }

    fn option_predefines(&mut self) -> Vec<String> {
        let dialect = self.dialect;
        let (target, options) = (dialect.target(), dialect.options());
        let mut removed = Vec::new();
        let mut defines = Vec::new();
        if !options.hosted {
            defines.push("__STDC_HOSTED__=0".to_owned());
        }
        if !options.implicit_stdc_predef {
            removed.extend(STDC_PREDEF_MACROS);
        }
        if !options.asynchronous_unwind_tables {
            removed.push("__GCC_HAVE_DWARF2_CFI_ASM");
        }
        if options.layout.char_signed.is_some() {
            let msvc_environment =
                target.environment == crate::target_info::TargetEnvironment::Msvc;
            let names = ["__CHAR_UNSIGNED__", "_CHAR_UNSIGNED"];
            let names = &names[..if msvc_environment { 2 } else { 1 }];
            if target.char_signed {
                removed.extend(names);
            } else {
                defines.extend(names.iter().map(|name| format!("{name}=1")));
            }
        }
        let wchar_size = (target.wchar_width / 8).to_string();
        if options.layout.short_wchar.is_some()
            && self.scalar_macro_spelling("__SIZEOF_WCHAR_T__") != Some(wchar_size)
        {
            if target.wchar_signed {
                removed.push("__WCHAR_UNSIGNED__");
            }
            defines.extend(self.wchar_predefines(target.wchar_width == target.short_width));
        }
        if dialect.flavor().is_gcc() {
            if let Some((_, name)) = &options.gnu_charsets.execution {
                defines.push(format!("__GNUC_EXECUTION_CHARSET_NAME=\"{name}\""));
            }
            if let Some((_, name)) = &options.gnu_charsets.wide_execution {
                defines.push(format!("__GNUC_WIDE_EXECUTION_CHARSET_NAME=\"{name}\""));
            }
        }
        let codegen = &options.codegen;
        let gcc = dialect.flavor().is_gcc();
        if !gcc && !matches!(target.isa, TargetIsa::X86(_)) {
            defines.push("__FLT_EVAL_METHOD__=0".to_owned());
        }
        defines.extend(
            codegen
                .sanitizers
                .predefines()
                .map(|name| format!("{name}=1")),
        );
        if let Some(pic) = codegen.pic {
            removed.extend(["__pic__", "__PIC__", "__pie__", "__PIE__"]);
            let level = pic.level;
            if level > 0 {
                defines.extend([format!("__pic__={level}"), format!("__PIC__={level}")]);
            }
            if pic.executable {
                defines.extend([format!("__pie__={level}"), format!("__PIE__={level}")]);
            }
            if gcc && target.family == TargetFamily::AArch64 && level == 1 {
                removed.push("__AARCH64_CMODEL_SMALL__");
            }
        }
        if let Some(protector) = codegen.stack_protector {
            removed.extend([
                "__SSP__",
                "__SSP_STRONG__",
                "__SSP_ALL__",
                "__SSP_EXPLICIT__",
            ]);
            defines.extend(
                match (protector, gcc) {
                    (StackProtector::Off, _) => None,
                    (StackProtector::On, _) => Some("__SSP__=1"),
                    (StackProtector::Strong, false) => Some("__SSP_STRONG__=2"),
                    (StackProtector::All, false) => Some("__SSP_ALL__=3"),
                    (StackProtector::Strong, true) => Some("__SSP_STRONG__=3"),
                    (StackProtector::All, true) => Some("__SSP_ALL__=2"),
                    (StackProtector::Explicit, _) => Some("__SSP_EXPLICIT__=4"),
                }
                .map(str::to_owned),
            );
        }
        if let TargetIsa::X86(isa) = target.isa {
            removed.extend(isa.disabled_macros(dialect.flavor()));
            if let Some(cet) = codegen.cf_protection {
                removed.push("__CET__");
                if cet != 0 {
                    defines.push(format!("__CET__={cet}"));
                }
            }
            if !gcc && !isa.features.contains(X86Feature::Sse2) {
                self.macros.retain(|name, _| !name.starts_with("__FLT16_"));
            }
            if gcc && codegen.three_dnow > 0 && isa.features.contains(X86Feature::Mmx) {
                defines.push("__3dNOW__=1".to_owned());
                if codegen.three_dnow > 1 {
                    defines.push("__3dNOW_A__=1".to_owned());
                }
            }
        }
        for name in removed {
            self.macros.remove(name);
        }
        defines
    }

    fn wchar_predefines(&self, short: bool) -> Vec<String> {
        let gcc = self.dialect.flavor().is_gcc();
        let (size, width, encoding) = if short { (2, 16, "16") } else { (4, 32, "32") };
        let (max, min, ty) = match (short, gcc) {
            (true, true) => ("0xffff", "0", "short unsigned int"),
            (true, false) => ("65535", "0", "unsigned short"),
            (false, true) => ("0x7fffffff", "(-__WCHAR_MAX__ - 1)", "int"),
            (false, false) => ("2147483647", "(-__WCHAR_MAX__ - 1)", "int"),
        };
        let mut defines = vec![
            format!("__SIZEOF_WCHAR_T__={size}"),
            format!("__WCHAR_WIDTH__={width}"),
            format!("__WCHAR_MAX__={max}"),
            format!("__WCHAR_TYPE__={ty}"),
        ];
        if self.macros.contains_key("__WCHAR_MIN__") {
            defines.push(format!("__WCHAR_MIN__={min}"));
        }
        if gcc {
            defines.push(format!(
                "__GNUC_WIDE_EXECUTION_CHARSET_NAME=\"UTF-{encoding}LE\""
            ));
        } else {
            defines.push(format!(
                "__clang_wide_literal_encoding__=\"UTF-{encoding}\""
            ));
            if short {
                defines.push("__WCHAR_UNSIGNED__=1".to_owned());
            }
        }
        if self.macros.contains_key("__ARM_SIZEOF_WCHAR_T") {
            defines.push(format!("__ARM_SIZEOF_WCHAR_T={size}"));
        }
        defines
    }

    pub fn parse_file(&mut self, path: &Path) -> Result<Vec<PPNode>, PPError> {
        let canon = path.canonicalize().unwrap_or_else(|_| path.to_path_buf());
        let src =
            read_source(&canon).map_err(|kind| self.render_error(PPFailure::unlocated(kind)))?;
        self.parse_file_with_source(path, None, &src)
    }

    pub fn parse_file_with_source(
        &mut self,
        path: &Path,
        spelled: Option<&str>,
        src: &str,
    ) -> Result<Vec<PPNode>, PPError> {
        let canon = path.canonicalize().unwrap_or_else(|_| path.to_path_buf());
        let named = std::path::absolute(path).unwrap_or_else(|_| canon.clone());
        let file = self.files.intern(named, HeaderKind::User);
        self.presumed_names.insert(
            file,
            spelled.map_or_else(|| display_path(path), str::to_owned),
        );
        self.main_file = Some(file);
        self.source_files.insert(file);
        self.open_stack.push(canon);
        let nodes = self
            .parse_source(src, file)
            .map_err(|failure| self.render_error(failure))?;
        self.open_stack.pop();
        Ok(nodes)
    }

    pub fn parse_str(&mut self, name: &str, src: &str) -> Result<Vec<PPNode>, PPError> {
        let file = self.files.intern(PathBuf::from(name), HeaderKind::User);
        self.main_file = Some(file);
        self.source_files.insert(file);
        self.parse_source(src, file)
            .map_err(|failure| self.render_error(failure))
    }

    fn parse_source(&mut self, src: &str, file: FileId) -> Result<Vec<PPNode>, PPFailure> {
        self.sources.insert(file, src.to_string());
        let starts: std::sync::Arc<[usize]> = std::iter::once(0)
            .chain(src.match_indices('\n').map(|(index, _)| index + 1))
            .collect();
        self.files
            .set_line_starts(file, std::sync::Arc::clone(&starts));
        self.line_starts.insert(file, starts);
        let charset = match src.starts_with('\u{feff}') {
            true => Charset::Utf8,
            false => self.dialect.source_charset(),
        };
        let tokens = lexed::lexed_tokens(file, src, self.dialect.features(), charset);
        let elifdef_directives = self.dialect.features().elifdef_directives;
        self.process(
            file,
            TokenSource::new(src, tokens, file, elifdef_directives),
        )
    }

    fn source(&self, file: FileId) -> &str {
        self.sources.get(&file).map_or("", String::as_str)
    }

    fn line_number(&self, loc: Loc) -> usize {
        self.line_starts.get(&loc.file).map_or(0, |starts| {
            starts
                .partition_point(|&start| start <= loc.offset)
                .saturating_sub(1)
        })
    }

    fn provenance(&self, loc: Loc) -> Provenance {
        Provenance {
            file: loc.file,
            kind: self.files.kind(loc.file),
            line: self.line_number(loc),
            system_header: self.outermost_system_header,
        }
    }

    pub(super) fn presumed_location(&self, loc: Loc) -> (i64, String) {
        let actual = self.line_number(loc);
        let overrides = self.line_overrides.get(&loc.file);
        let applicable = overrides.and_then(|overrides| {
            let index = overrides.partition_point(|entry| entry.at_line <= actual);
            index.checked_sub(1).map(|index| &overrides[index])
        });
        match applicable {
            Some(entry) => (
                entry.presumed_line + (actual - entry.at_line) as i64,
                entry.presumed_file.clone(),
            ),
            None => (
                actual as i64 + 1,
                string_spelling(&self.presumed_name(loc.file)),
            ),
        }
    }

    pub(super) fn presumed_base_file(&self, loc: Loc) -> String {
        string_spelling(&self.presumed_name(self.main_file.unwrap_or(loc.file)))
    }

    pub(super) fn presumed_name(&self, file: FileId) -> String {
        self.presumed_names
            .get(&file)
            .cloned()
            .unwrap_or_else(|| display_path(self.files.path(file)))
    }

    fn push_line_override(&mut self, loc: Loc, presumed_line: i64, presumed_file: String) {
        let at_line = self.line_number(loc) + 1;
        self.line_overrides
            .entry(loc.file)
            .or_default()
            .push(LineOverride {
                at_line,
                presumed_line,
                presumed_file,
            });
    }

    fn record_line_directive(&mut self, directive: &Directive) -> Result<(), PPFailure> {
        let expanded = self.expand_macros(&directive.arguments)?;
        let Some(Span {
            value: Token::IntLit(number),
            ..
        }) = expanded.first()
        else {
            return Err(PPFailure::at(
                directive.arguments_loc(),
                PPErrorKind::InvalidLineDirective,
            ));
        };
        let digits = number.replace('\'', "");
        if !digits.bytes().all(|byte| byte.is_ascii_digit()) {
            return Err(PPFailure::at(
                directive.arguments_loc(),
                PPErrorKind::InvalidLineDirective,
            ));
        }
        let presumed_line = match self.dialect.flavor() {
            CompilerFlavor::Gcc => Some(i64::from(digits.bytes().fold(0u32, |line, digit| {
                line.wrapping_mul(10).wrapping_add(u32::from(digit - b'0'))
            }))),
            CompilerFlavor::Clang => digits.parse::<u32>().ok().map(i64::from),
            CompilerFlavor::Msvc => digits
                .parse::<u64>()
                .ok()
                .map(|line| i64::from(line as u32 as i32)),
        };
        let Some(presumed_line) = presumed_line else {
            return Err(PPFailure::at(
                directive.arguments_loc(),
                PPErrorKind::LineNumberOutOfRange,
            ));
        };
        let presumed_file = match expanded.get(1) {
            Some(Span {
                value: Token::StringLit(name),
                ..
            }) => name.to_string(),
            _ => self.presumed_location(directive.loc).1,
        };
        self.push_line_override(directive.loc, presumed_line, presumed_file);
        Ok(())
    }

    fn record_line_marker(&mut self, directive: &Directive) {
        let Ok(presumed_line) = self
            .spelling(directive.name_loc)
            .replace('\'', "")
            .parse::<i64>()
        else {
            return;
        };
        let presumed_file = match directive.arguments.first() {
            Some(Span {
                value: Token::StringLit(name),
                ..
            }) => name.to_string(),
            _ => self.presumed_location(directive.loc).1,
        };
        self.push_line_override(directive.loc, presumed_line, presumed_file);
    }

    fn process(&mut self, id: FileId, source: TokenSource<'_>) -> Result<Vec<PPNode>, PPFailure> {
        let mut nodes = Vec::new();
        let mut file = FileInput {
            source,
            conditionals: Vec::new(),
            group: Group::default(),
        };
        let mut guard = GuardScan::Start;
        while let Some(line) = file.source.next_line() {
            let line = match line {
                Line::Directive(directive, comments) => {
                    if directive.name == DirectiveName::Define
                        && self.provenance(directive.loc).system_header.is_none()
                    {
                        self.define_comments = self.leading_comments(&nodes, directive.loc);
                        self.define_comments
                            .extend(comments.iter().map(|comment| comment.spelling));
                    }
                    if !directive.name.is_conditional() {
                        self.push_comments(&mut nodes, comments, true);
                    }
                    self.source_position = Some(directive.loc);
                    self.warn_traditional_directive(&directive);
                    let name = directive.name;
                    let depth = file.conditionals.len();
                    let guard_macro = match guard {
                        GuardScan::Start => self
                            .guard_macro(&directive)
                            .filter(|guard| !self.is_defined(guard)),
                        _ => None,
                    };
                    self.directive(
                        &mut file.source,
                        &mut file.conditionals,
                        directive,
                        &mut nodes,
                    )?;
                    self.define_comments.clear();
                    guard = match guard {
                        GuardScan::Start if depth == 0 && file.conditionals.len() == 1 => {
                            guard_macro.map_or(GuardScan::Unguarded, GuardScan::Open)
                        }
                        GuardScan::Open(_)
                            if depth == 1
                                && matches!(
                                    name,
                                    DirectiveName::Elif
                                        | DirectiveName::Elifdef
                                        | DirectiveName::Elifndef
                                        | DirectiveName::Else
                                ) =>
                        {
                            GuardScan::Unguarded
                        }
                        GuardScan::Open(guard) if file.conditionals.is_empty() => {
                            GuardScan::Closed(guard)
                        }
                        GuardScan::Open(guard) => GuardScan::Open(guard),
                        _ => GuardScan::Unguarded,
                    };
                    continue;
                }
                Line::Text(line) => line,
            };
            let first_code = line.tokens.first().map(|token| token.spelling.offset);
            let (leading, after_code): (Vec<_>, Vec<_>) =
                line.comments.into_iter().partition(|comment| {
                    first_code.is_none_or(|first| comment.spelling.offset < first)
                });
            self.push_comments(&mut nodes, leading, false);
            if line.tokens.is_empty() {
                continue;
            }
            file.group.trailing.splice(0..0, after_code);
            if !matches!(guard, GuardScan::Open(_)) {
                guard = GuardScan::Unguarded;
            }
            self.reject_poisoned(&line.tokens)?;
            file.group.extend(&line.tokens);
            self.source_position = line.tokens.last().map(|token| token.spelling);
            let trace = self.trace_context();
            let tokens = line
                .tokens
                .into_iter()
                .map(|token| PPToken::from(token).with_trace(trace))
                .collect();
            let mut stream = Stream::new(tokens, Some(&mut file));
            let mut pieces = Vec::new();
            while self.read_piece(&mut stream, &mut pieces)? {}
            let group = std::mem::take(&mut file.group);
            if let Some(loc) = group.loc() {
                nodes.extend(self.emit_line(loc, pieces));
            }
            self.push_comments(&mut nodes, group.trailing, false);
            nodes.extend(group.deferred);
        }
        if let Some(open) = file.conditionals.last() {
            return Err(PPFailure::at(
                open.opening,
                PPErrorKind::UnterminatedConditional,
            ));
        }
        if let GuardScan::Closed(guard) = guard {
            self.include_guards.insert(id, guard);
        }
        Ok(nodes)
    }

    fn guard_macro(&self, directive: &Directive) -> Option<String> {
        let source = self.source(directive.loc.file);
        let name = match (directive.name, directive.arguments.as_slice()) {
            (DirectiveName::Ifndef, [name]) => name,
            (DirectiveName::If, [bang, defined, name])
                if bang.value == Token::Bang
                    && identifier(source, defined).as_deref() == Some("defined") =>
            {
                name
            }
            (DirectiveName::If, [bang, defined, open, name, close])
                if bang.value == Token::Bang
                    && identifier(source, defined).as_deref() == Some("defined")
                    && open.value == Token::LParen
                    && close.value == Token::RParen =>
            {
                name
            }
            _ => return None,
        };
        identifier(source, name)
    }

    fn directive(
        &mut self,
        source: &mut TokenSource<'_>,
        conditionals: &mut Vec<Conditional>,
        directive: Directive,
        nodes: &mut Vec<PPNode>,
    ) -> Result<(), PPFailure> {
        match directive.name {
            DirectiveName::If | DirectiveName::Ifdef | DirectiveName::Ifndef => {
                let mut open = Conditional::new(&directive);
                self.trace_open();
                open.taken = self.branch_taken(&directive)?;
                self.trace_arm(&directive, Some(open.taken));
                if open.taken || !self.skip_group(source, &mut open)? {
                    conditionals.push(open);
                }
            }
            DirectiveName::Elif
            | DirectiveName::Elifdef
            | DirectiveName::Elifndef
            | DirectiveName::Else => {
                if self.dialect.flavor().is_clang() {
                    self.reject_poisoned(&directive.arguments)?;
                }
                let Some(mut open) = conditionals.pop() else {
                    return Err(PPFailure::at(
                        directive.loc,
                        PPErrorKind::UnexpectedConditional,
                    ));
                };
                open.advance(&directive)?;
                self.trace_arm(&directive, None);
                if !self.skip_group(source, &mut open)? {
                    conditionals.push(open);
                }
            }
            DirectiveName::Endif => {
                if conditionals.pop().is_none() {
                    return Err(PPFailure::at(
                        directive.loc,
                        PPErrorKind::UnexpectedConditional,
                    ));
                }
                self.trace_close();
            }
            _ => self.run_directive(&directive, nodes)?,
        }
        Ok(())
    }

    // scans a group whose branch is not taken; true when it ends at #endif, false when a later branch is taken
    fn skip_group(
        &mut self,
        source: &mut TokenSource<'_>,
        open: &mut Conditional,
    ) -> Result<bool, PPFailure> {
        let mut nested: Vec<Conditional> = Vec::new();
        loop {
            let Some(directive) = source.next_directive() else {
                let innermost = nested.last().unwrap_or(open);
                return Err(PPFailure::at(
                    innermost.opening,
                    PPErrorKind::UnterminatedConditional,
                ));
            };
            self.warn_traditional_directive(&directive);
            match directive.name {
                DirectiveName::If | DirectiveName::Ifdef | DirectiveName::Ifndef => {
                    nested.push(Conditional::new(&directive));
                    self.trace_open();
                    self.trace_arm(&directive, None);
                }
                DirectiveName::Elif
                | DirectiveName::Elifdef
                | DirectiveName::Elifndef
                | DirectiveName::Else => match nested.last_mut() {
                    Some(inner) => {
                        inner.advance(&directive)?;
                        self.trace_arm(&directive, None);
                    }
                    None => {
                        open.advance(&directive)?;
                        let evaluate = !open.taken;
                        self.trace_begin_arm();
                        let taken = evaluate && self.branch_taken(&directive)?;
                        self.trace_arm(&directive, evaluate.then_some(taken));
                        if taken {
                            open.taken = true;
                            return Ok(false);
                        }
                    }
                },
                DirectiveName::Endif => {
                    self.trace_close();
                    if nested.pop().is_none() {
                        return Ok(true);
                    }
                }
                DirectiveName::Define => {
                    self.trace_skipped_macro(&directive, MacroEventKind::Define);
                }
                DirectiveName::Undef => {
                    self.trace_skipped_macro(&directive, MacroEventKind::Undef);
                }
                _ => {}
            }
        }
    }

    fn branch_taken(&mut self, directive: &Directive) -> Result<bool, PPFailure> {
        self.reject_poisoned(&directive.arguments)?;
        match directive.name {
            DirectiveName::Ifdef | DirectiveName::Elifdef => self.names_defined_macro(directive),
            DirectiveName::Ifndef | DirectiveName::Elifndef => {
                Ok(!self.names_defined_macro(directive)?)
            }
            DirectiveName::Else => Ok(true),
            _ => self.evaluate_condition(directive, directive_spelling(directive.name)),
        }
    }

    fn leading_comments(&self, nodes: &[PPNode], directive: Loc) -> Vec<Loc> {
        let source = self.source(directive.file);
        let mut next = directive.offset;
        let mut leading = Vec::new();
        for node in nodes.iter().rev() {
            let PPNodeKind::Comment { layout, .. } = &node.value else {
                break;
            };
            let loc = node.spelling;
            let end = loc.offset + loc.length;
            let adjacent = loc.file == directive.file
                && layout.placement == CommentPlacement::OwnLine
                && source.get(end..next).is_some_and(|gap| {
                    gap.chars().all(|c| c.is_whitespace() || c == '#')
                        && gap.matches('\n').count() <= 1
                });
            if !adjacent {
                break;
            }
            leading.push(loc);
            next = loc.offset;
        }
        leading.reverse();
        leading
    }

    fn push_comments(&self, nodes: &mut Vec<PPNode>, comments: Vec<Span<String>>, directive: bool) {
        for comment in comments {
            let provenance = self.provenance(comment.spelling);
            let layout = CommentLayout::scan(
                self.source(comment.spelling.file),
                comment.spelling,
                directive,
            );
            nodes.push(
                Span::new(
                    PPNodeKind::Comment {
                        text: comment.value,
                        provenance,
                        layout,
                    },
                    comment.spelling,
                    comment.spelling,
                )
                .with_provenance(provenance),
            );
        }
    }

    fn run_directive(
        &mut self,
        directive: &Directive,
        nodes: &mut Vec<PPNode>,
    ) -> Result<(), PPFailure> {
        match directive.name {
            DirectiveName::Define | DirectiveName::Undef => {
                self.reject_poisoned(&directive.arguments)?
            }
            DirectiveName::Pragma if !self.is_poison_pragma(directive) => {
                self.reject_poisoned(&directive.arguments)?
            }
            DirectiveName::Error | DirectiveName::Warning if self.dialect.flavor().is_gcc() => {
                self.reject_poisoned(&directive.arguments)?
            }
            _ => {}
        }
        match directive.name {
            DirectiveName::Define => self.record_define(directive)?,
            DirectiveName::Include | DirectiveName::IncludeNext => {
                let include = self.expanded_include_target(directive)?;
                nodes.extend(self.resolve_and_parse_include(&include, directive.arguments_loc())?);
            }
            DirectiveName::Import if !self.dialect.flavor().is_msvc() => {
                let include = self.expanded_include_target(directive)?;
                nodes.extend(self.resolve_and_parse_import(&include, directive.arguments_loc())?);
            }
            DirectiveName::Embed => nodes.push(self.expand_embed(directive)?),
            DirectiveName::Undef => self.record_undef(directive)?,
            DirectiveName::Pragma => {
                self.record_pragma(directive)?;
                nodes.push(self.pragma_node(directive)?);
            }
            DirectiveName::Error => self.record_directive_diagnostic(directive, Severity::Error),
            DirectiveName::Warning => {
                self.record_directive_diagnostic(directive, Severity::Warning)
            }
            DirectiveName::Line => self.record_line_directive(directive)?,
            DirectiveName::LineMarker => self.record_line_marker(directive),
            DirectiveName::Ident | DirectiveName::Null => {}
            DirectiveName::Assert | DirectiveName::Unassert if self.dialect.flavor().is_gcc() => {
                let spelling = if directive.name == DirectiveName::Assert {
                    "#assert"
                } else {
                    "#unassert"
                };
                self.warn(
                    directive.name_loc,
                    Warning::Deprecated,
                    format!("'{spelling}' is a deprecated GCC extension"),
                    true,
                );
                self.record_assertion(directive)?
            }
            _ => {
                return Err(PPFailure::at(
                    directive.name_loc,
                    PPErrorKind::UnsupportedDirective,
                ));
            }
        }
        Ok(())
    }

    fn emit_line(&self, loc: Loc, pieces: Vec<Piece>) -> Vec<PPNode> {
        let provenance = self.provenance(loc);
        let finish = |token: Span<Token>| self.classify_keyword(token).with_provenance(provenance);
        let tracing = self.trace.is_some();
        let code_node = |code: Vec<Span<Token>>, trace: Vec<TokenTrace>| {
            Span::new(
                PPNodeKind::Code {
                    tokens: code,
                    provenance,
                    trace,
                },
                loc,
                loc,
            )
            .with_provenance(provenance)
        };
        let mut nodes = Vec::new();
        let mut code = Vec::new();
        let mut code_trace = Vec::new();
        for piece in pieces {
            match piece {
                Piece::Code(token, trace) => {
                    code.push(finish(token));
                    if tracing {
                        code_trace.push(trace);
                    }
                }
                Piece::Pragma {
                    tokens,
                    spelling,
                    expansion,
                    trace,
                } => {
                    if !code.is_empty() {
                        nodes.push(code_node(
                            std::mem::take(&mut code),
                            std::mem::take(&mut code_trace),
                        ));
                    }
                    let text = tokens_source(tokens.values());
                    let pragma_trace = if tracing {
                        vec![trace; tokens.len()]
                    } else {
                        Vec::new()
                    };
                    nodes.push(
                        Span::new(
                            PPNodeKind::Pragma {
                                text,
                                tokens: tokens.into_iter().map(finish).collect(),
                                provenance,
                                trace: pragma_trace,
                            },
                            spelling,
                            expansion,
                        )
                        .with_provenance(provenance),
                    );
                }
            }
        }
        if !code.is_empty() {
            nodes.push(code_node(code, code_trace));
        }
        nodes
    }

    fn names_defined_macro(&mut self, directive: &Directive) -> Result<bool, PPFailure> {
        let (name, _) = self.macro_name(directive, directive_spelling(directive.name))?;
        self.trace_read_macro(&name);
        Ok(self.is_defined(&name))
    }

    fn is_defined(&self, name: &str) -> bool {
        self.macros.contains_key(name) || is_defined_operator(name, self.dialect.flavor())
    }

    fn evaluate_condition(
        &mut self,
        directive: &Directive,
        name: &'static str,
    ) -> Result<bool, PPFailure> {
        let (expanded, assertion_tests) = self.expand_assertions(directive)?;
        if directive.name == DirectiveName::If {
            for test in assertion_tests {
                self.warn(
                    test,
                    Warning::Deprecated,
                    "assertions are a deprecated extension".into(),
                    true,
                );
            }
        }
        let expanded = self.expand_condition(&expanded)?;
        let expanded = self.expand_has_embed(&expanded, directive.loc.file)?;
        let expanded = self.expand_has_include(&expanded, directive.loc.file);
        let expanded = expand_has_checks(&expanded, self.dialect);
        if self.dialect.flavor().is_msvc()
            && !self.dialect.features().dollars_in_identifiers
            && let Some(token) = expanded
                .iter()
                .find(|token| token.value.is_dollar_identifier())
        {
            return Err(PPFailure::at(
                token.expansion,
                PPErrorKind::DollarIdentifier,
            ));
        }
        self.trace_condition_names(&expanded);
        for token in &expanded {
            self.warn_traditional_literal(token);
        }
        let unary_plus_uses = std::cell::RefCell::new(Vec::new());
        let trailing_tokens = std::cell::Cell::new(None);
        let evaluated = const_expr::Parser::evaluate_with_defined(
            &expanded,
            self.dialect,
            &|macro_name| self.is_defined(macro_name),
            Some(&unary_plus_uses),
            Some(&trailing_tokens),
        );
        for loc in unary_plus_uses.into_inner() {
            self.warn_traditional(loc, "traditional C rejects the unary plus operator".into());
        }
        if let Some(token) = trailing_tokens.get().and_then(|index| expanded.get(index)) {
            self.warn(
                token.expansion,
                Warning::ExtraTokens,
                "unexpected tokens following preprocessor directive - expected a newline".into(),
                false,
            );
        }
        evaluated.map(|value| value != 0).map_err(|located| {
            let loc = match located.token {
                Some(index) => expanded
                    .get(index)
                    .map_or_else(|| directive.end_loc(), |token| token.expansion),
                None => directive.arguments_loc(),
            };
            PPFailure::at(
                loc,
                PPErrorKind::InvalidExpression {
                    directive: name,
                    message: located.error.to_string(),
                },
            )
        })
    }

    fn record_assertion(&mut self, directive: &Directive) -> Result<(), PPFailure> {
        let usage = if directive.name == DirectiveName::Assert {
            AssertionUse::Assert
        } else {
            AssertionUse::Unassert
        };
        let (predicate, answer, _) = parse_assertion(
            self.source(directive.loc.file),
            &directive.arguments,
            0,
            usage,
            directive.end_loc(),
        )?;
        let answers = self.assertions.entry(predicate).or_default();
        match (usage, answer) {
            (AssertionUse::Assert, Some(answer)) if !answers.contains(&answer) => {
                answers.push(answer)
            }
            (AssertionUse::Unassert, Some(answer)) => answers.retain(|known| *known != answer),
            (AssertionUse::Unassert, None) => answers.clear(),
            _ => {}
        }
        Ok(())
    }

    fn expand_assertions(
        &self,
        directive: &Directive,
    ) -> Result<(Vec<Span<Token>>, Vec<Loc>), PPFailure> {
        let tokens = &directive.arguments;
        if !self.dialect.flavor().is_gcc() {
            return Ok((tokens.clone(), Vec::new()));
        }
        let src = self.source(directive.loc.file);
        let mut expanded = Vec::with_capacity(tokens.len());
        let mut tests = Vec::new();
        let mut index = 0;
        while index < tokens.len() {
            if tokens[index].value != Token::Hash {
                expanded.push(tokens[index].clone());
                index += 1;
                continue;
            }
            let (predicate, answer, next) = parse_assertion(
                src,
                tokens,
                index + 1,
                AssertionUse::If,
                directive.end_loc(),
            )?;
            let answers = self.assertions.get(&predicate);
            let holds = match answer {
                Some(answer) => answers.is_some_and(|answers| answers.contains(&answer)),
                None => answers.is_some_and(|answers| !answers.is_empty()),
            };
            tests.push(tokens[index].spelling);
            expanded.push(
                tokens[index]
                    .clone()
                    .with_value(Token::IntLit((holds as i64).to_string().into())),
            );
            index = next;
        }
        Ok((expanded, tests))
    }

    fn expand_has_include(&self, tokens: &[Span<Token>], from: FileId) -> Vec<Span<Token>> {
        let mut expanded = Vec::with_capacity(tokens.len());
        let mut index = 0;
        while index < tokens.len() {
            let next_kind = match tokens.value_at(index) {
                Some(Token::Ident(name)) if name == "__has_include" => Some(false),
                Some(Token::Ident(name)) if name == "__has_include_next" => Some(true),
                _ => None,
            };
            let parsed = next_kind
                .filter(|_| tokens.value_at(index + 1) == Some(&Token::LParen))
                .and_then(|is_next| {
                    parse_header_name(tokens, index + 2).map(|(h, e)| (is_next, h, e))
                });
            if let Some((is_next, header, end)) = parsed {
                let directive = match (is_next, header) {
                    (true, HeaderName::Angled(name)) => include::IncludeDirective::Next(name, true),
                    (true, HeaderName::Quoted(name)) => {
                        include::IncludeDirective::Next(name, false)
                    }
                    (false, HeaderName::Angled(name)) => include::IncludeDirective::Angled(name),
                    (false, HeaderName::Quoted(name)) => include::IncludeDirective::Quoted(name),
                };
                let found = self.resolve_include(&directive, from).is_some();
                expanded.push(
                    tokens[index]
                        .clone()
                        .with_value(Token::IntLit((found as i64).to_string().into())),
                );
                index = end;
            } else {
                expanded.push(tokens[index].clone());
                index += 1;
            }
        }
        expanded
    }

    fn record_directive_diagnostic(&mut self, directive: &Directive, severity: Severity) {
        let is_warning = severity == Severity::Warning;
        let severity = if is_warning {
            let context = DiagnosticContext {
                options: &self.dialect.options().diagnostics,
                standard: self.dialect.standard(),
                flavor: self.dialect.flavor(),
            };
            let Some(resolved) = context.severity(Warning::Cpp) else {
                return;
            };
            resolved
        } else {
            severity
        };
        let keyword = if is_warning { "#warning" } else { "#error" };
        let text = if directive.arguments.is_empty() {
            String::new()
        } else {
            self.spelling(directive.arguments_loc()).to_string()
        };
        let message = if text.is_empty() {
            keyword.to_string()
        } else {
            format!("{keyword} {text}")
        };
        let error = self.render_error(PPFailure::at(
            directive.loc,
            PPErrorKind::Directive(message),
        ));
        self.directive_diagnostics.push(DirectiveDiagnostic {
            severity,
            text,
            error,
            warning: None,
        });
    }

    pub(super) fn warn(&mut self, loc: Loc, warning: Warning, message: String, pedantic: bool) {
        if self.files.kind(loc.file) == HeaderKind::System {
            return;
        }
        let context = DiagnosticContext {
            options: &self.dialect.options().diagnostics,
            standard: self.dialect.standard(),
            flavor: self.dialect.flavor(),
        };
        let Some(severity) = context.severity_as(warning, pedantic) else {
            return;
        };
        let error = self.render_error(PPFailure::at(loc, PPErrorKind::Directive(message)));
        self.directive_diagnostics.push(DirectiveDiagnostic {
            severity,
            text: String::new(),
            error,
            warning: Some(warning),
        });
    }

    fn record_pragma(&mut self, directive: &Directive) -> Result<(), PPFailure> {
        let pragma = directive
            .arguments
            .first()
            .and_then(|token| identifier(self.source(directive.loc.file), token));
        match pragma.as_deref() {
            _ if self.is_poison_pragma(directive) => self.poison(directive)?,
            Some("push_macro") => self.push_macro(directive),
            Some("pop_macro") => self.pop_macro(directive),
            Some("once") => {
                let path = self.files.path(directive.loc.file);
                let key = path.canonicalize().unwrap_or_else(|_| path.to_path_buf());
                self.pragma_once.insert(key);
            }
            Some("GCC") => self.gcc_options_pragma(directive)?,
            _ => {}
        }
        Ok(())
    }

    fn pragma_node(&mut self, directive: &Directive) -> Result<PPNode, PPFailure> {
        let provenance = self.provenance(directive.loc);
        let arguments = match directive.arguments.split_first() {
            Some((omp, operands))
                if self.dialect.options().openmp
                    && identifier(self.source(directive.loc.file), omp).as_deref()
                        == Some("omp") =>
            {
                let mut expanded = vec![omp.clone()];
                expanded.extend(self.expand_macros(operands)?);
                expanded
            }
            _ => directive.arguments.clone(),
        };
        let trace = self.trace_of_tokens(arguments.len());
        Ok(Span::new(
            PPNodeKind::Pragma {
                text: self.spelling(directive.loc).to_string(),
                tokens: arguments
                    .into_iter()
                    .map(|token| self.classify_keyword(token))
                    .collect(),
                provenance,
                trace,
            },
            directive.loc,
            directive.loc,
        )
        .with_provenance(provenance))
    }

    fn classify_keyword(&self, token: Span<Token>) -> Span<Token> {
        match &token.value {
            Token::Ident(word) => match keyword_token(word, &self.dialect.features()) {
                Some(keyword) => token.with_value(keyword),
                None => token,
            },
            _ => token,
        }
    }

    fn spelling(&self, loc: Loc) -> &str {
        self.source(loc.file)
            .get(loc.offset..loc.offset + loc.length)
            .unwrap_or_default()
    }
}

enum HeaderName {
    Angled(String),
    Quoted(String),
}

type Answer = Vec<(Token, bool)>;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum AssertionUse {
    If,
    Assert,
    Unassert,
}

fn parse_assertion(
    src: &str,
    tokens: &[Span<Token>],
    start: usize,
    usage: AssertionUse,
    end: Loc,
) -> Result<(String, Option<Answer>, usize), PPFailure> {
    let Some(predicate) = tokens.get(start) else {
        return Err(PPFailure::at(
            end,
            PPErrorKind::Assertion("assertion without predicate"),
        ));
    };
    let Some(name) = identifier(src, predicate) else {
        return Err(PPFailure::at(
            predicate.spelling,
            PPErrorKind::Assertion("predicate must be an identifier"),
        ));
    };
    let mut index = start + 1;
    if tokens.value_at(index) != Some(&Token::LParen) {
        let optional =
            usage == AssertionUse::If || usage == AssertionUse::Unassert && index == tokens.len();
        if optional {
            return Ok((name, None, index));
        }
        return Err(PPFailure::at(
            predicate.spelling,
            PPErrorKind::Assertion("missing `(` after predicate"),
        ));
    }
    index += 1;
    let mut answer = Vec::new();
    loop {
        let Some(token) = tokens.get(index) else {
            return Err(PPFailure::at(
                end,
                PPErrorKind::Assertion("missing `)` to complete answer"),
            ));
        };
        if token.value == Token::RParen {
            break;
        }
        let spaced = token.leading_space && !answer.is_empty();
        answer.push((token.value.clone(), spaced));
        index += 1;
    }
    if answer.is_empty() {
        return Err(PPFailure::at(
            tokens[index].spelling,
            PPErrorKind::Assertion("predicate's answer is empty"),
        ));
    }
    Ok((name, Some(answer), index + 1))
}

fn parse_header_name(tokens: &[Span<Token>], start: usize) -> Option<(HeaderName, usize)> {
    if let Some(Token::StringLit(text)) = tokens.value_at(start) {
        return (tokens.value_at(start + 1) == Some(&Token::RParen))
            .then_some((HeaderName::Quoted(text.to_string()), start + 2));
    }
    if tokens.value_at(start) != Some(&Token::Less) {
        return None;
    }
    let mut text = String::new();
    let mut index = start + 1;
    loop {
        match tokens.value_at(index) {
            Some(Token::Greater) => break,
            Some(Token::Ident(part)) => text.push_str(part),
            Some(Token::Keyword(keyword)) => text.push_str(<&str>::from(*keyword)),
            Some(Token::Dot) => text.push('.'),
            Some(Token::Slash) => text.push('/'),
            Some(Token::Minus) => text.push('-'),
            _ => return None,
        }
        index += 1;
    }
    (tokens.value_at(index + 1) == Some(&Token::RParen))
        .then_some((HeaderName::Angled(text), index + 2))
}

fn expand_has_checks(tokens: &[Span<Token>], dialect: &Dialect) -> Vec<Span<Token>> {
    let (flavor, standard, target) = (dialect.flavor(), dialect.standard(), dialect.target());
    let microsoft = dialect.features().microsoft_extensions;
    let has_attribute = |name: &str| attribute_support::has_attribute(name, flavor, target) as i64;
    let has_c_attribute =
        |name: &str| attribute_support::has_c_attribute(name, flavor, standard, target);
    let has_cpp_attribute = |name: &str| match has_c_attribute(name) {
        0 if !name.contains("::") => has_attribute(name),
        value => value,
    };
    let has_builtin = |name: &str| has_checks::has_builtin(name, flavor) as i64;
    let sanitizers = dialect.options().codegen.sanitizers;
    let has_feature =
        |name: &str| has_checks::has_feature(name, flavor, standard, sanitizers) as i64;
    let has_extension =
        |name: &str| has_checks::has_extension(name, flavor, standard, sanitizers) as i64;
    let has_declspec_attribute = |name: &str| {
        (microsoft && attribute_support::declspec_registered(name, flavor, target)) as i64
    };
    let has_constexpr_builtin = |name: &str| {
        has_checks::has_constexpr_builtin(name, dialect.target().family, microsoft) as i64
    };
    let has_warning = |option: &str| has_checks::has_warning(option) as i64;
    let gnu_keywords = dialect.features().keyword_asm.is_accepted();
    let is_identifier =
        |name: &str| has_checks::is_identifier(name, standard, microsoft, gnu_keywords) as i64;
    let triple = dialect.target().triple.as_str();
    let mut expanded = Vec::with_capacity(tokens.len());
    let mut index = 0;
    while index < tokens.len() {
        let target_check = match tokens.value_at(index) {
            Some(Token::Ident(name)) if flavor.is_clang() => {
                has_checks::TargetCheck::from_macro(name)
            }
            _ => None,
        };
        let is_target =
            |name: &str| target_check.is_some_and(|check| check.matches(triple, name)) as i64;
        let check: Option<&dyn Fn(&str) -> i64> = match tokens.value_at(index) {
            _ if target_check.is_some() => Some(&is_target),
            Some(Token::Ident(name)) if is_defined_operator(name, flavor) => match name.as_ref() {
                "__has_attribute" => Some(&has_attribute),
                "__has_c_attribute" => Some(&has_c_attribute),
                "__has_cpp_attribute" => Some(&has_cpp_attribute),
                "__has_builtin" => Some(&has_builtin),
                "__has_constexpr_builtin" => Some(&has_constexpr_builtin),
                "__has_feature" => Some(&has_feature),
                "__has_extension" => Some(&has_extension),
                "__has_declspec_attribute" => Some(&has_declspec_attribute),
                "__has_warning" => Some(&has_warning),
                "__is_identifier" => Some(&is_identifier),
                _ => None,
            },
            _ => None,
        };
        let scoped = matches!(
            tokens.value_at(index),
            Some(Token::Ident(name)) if name == "__has_c_attribute" || name == "__has_cpp_attribute"
        );
        let argument = if tokens.value_at(index) == Some(&Token::Ident("__has_warning".into())) {
            has_check_string_argument(tokens, index + 1)
        } else {
            has_check_argument(tokens, index + 1, scoped)
        };
        if let Some(check) = check
            && let Some((name, end)) = argument
        {
            expanded.push(
                tokens[index]
                    .clone()
                    .with_value(Token::IntLit(check(&name).to_string().into())),
            );
            index = end;
        } else {
            expanded.push(tokens[index].clone());
            index += 1;
        }
    }
    expanded
}

// the `__has_*` operators slate evaluates that each compiler also reports to `#ifdef`
const MSVC_RESERVED_PREDEFINES: &[&str] = &[
    "__STDC_VERSION__",
    "__STDC_HOSTED__",
    "__STDC_NO_ATOMICS__",
    "__STDC_NO_COMPLEX__",
    "__STDC_NO_VLA__",
    "_INTEGRAL_MAX_BITS",
    "__FUNCTION__",
];

fn is_defined_operator(name: &str, flavor: CompilerFlavor) -> bool {
    match flavor {
        CompilerFlavor::Msvc => matches!(name, "__has_include" | "__has_c_attribute"),
        CompilerFlavor::Clang | CompilerFlavor::Gcc => {
            matches!(
                name,
                "__has_include"
                    | "__has_include_next"
                    | "__has_embed"
                    | "__has_attribute"
                    | "__has_c_attribute"
                    | "__has_builtin"
                    | "__has_feature"
                    | "__has_extension"
            ) || match flavor {
                CompilerFlavor::Clang => matches!(
                    name,
                    "__building_module"
                        | "__has_constexpr_builtin"
                        | "__has_declspec_attribute"
                        | "__has_warning"
                        | "__is_identifier"
                        | "__is_target_arch"
                        | "__is_target_vendor"
                        | "__is_target_os"
                        | "__is_target_environment"
                        | "__is_target_variant_os"
                        | "__is_target_variant_environment"
                ),
                _ => name == "__has_cpp_attribute",
            }
        }
    }
}

fn has_check_string_argument(tokens: &[Span<Token>], start: usize) -> Option<(String, usize)> {
    match (
        tokens.value_at(start),
        tokens.value_at(start + 1),
        tokens.value_at(start + 2),
    ) {
        (Some(Token::LParen), Some(Token::StringLit(option)), Some(Token::RParen)) => {
            Some((option.to_string(), start + 3))
        }
        _ => None,
    }
}

fn has_check_argument(
    tokens: &[Span<Token>],
    start: usize,
    scoped: bool,
) -> Option<(String, usize)> {
    let word = |index: usize| match tokens.value_at(index) {
        Some(Token::Ident(name)) => Some(name.to_string()),
        Some(Token::Keyword(keyword)) => Some(<&str>::from(*keyword).to_string()),
        Some(
            token @ (Token::Sizeof
            | Token::Alignof
            | Token::GnuAlignof
            | Token::Countof
            | Token::Maxof
            | Token::Minof),
        ) => Some(String::from(token)),
        _ => None,
    };
    if tokens.value_at(start) != Some(&Token::LParen) {
        return None;
    }
    let mut name = word(start + 1)?;
    let mut end = start + 2;
    if scoped && let Some(scope_len) = tokens.scope_len_at(end) {
        name = format!("{name}::{}", word(end + scope_len)?);
        end += scope_len + 1;
    }
    (tokens.value_at(end) == Some(&Token::RParen)).then_some((name, end + 1))
}

fn tokens_source<'a>(tokens: impl IntoIterator<Item = &'a Token>) -> String {
    tokens
        .into_iter()
        .map(String::from)
        .collect::<Vec<_>>()
        .join(" ")
}

fn is_quoted_literal(token: &Token) -> bool {
    matches!(
        token,
        Token::CharLit(..)
            | Token::Utf8CharLit(..)
            | Token::Utf16CharLit(..)
            | Token::Utf32CharLit(..)
            | Token::WideCharLit(..)
            | Token::StringLit(_)
            | Token::Utf8StringLit(_)
            | Token::Utf16StringLit(_)
            | Token::Utf32StringLit(_)
            | Token::WideStringLit(_)
    )
}

fn stringized_source<'t>(
    tokens: impl IntoIterator<Item = &'t Span<Token>>,
    drop_unescaped_final_backslash: bool,
) -> String {
    let mut text = String::new();
    let mut previous: Option<&Span<Token>> = None;
    for token in tokens {
        if previous.is_some() && token.leading_space {
            text.push(' ');
        }
        let spelling = token_spelling(token);
        if is_quoted_literal(&token.value) {
            text.extend(spelling.chars().flat_map(|c| match c {
                '"' | '\\' => vec!['\\', c],
                _ => vec![c],
            }));
        } else {
            text.push_str(&spelling);
        }
        previous = Some(token);
    }
    if drop_unescaped_final_backslash
        && text.chars().rev().take_while(|&c| c == '\\').count() % 2 == 1
    {
        text.pop();
    }
    text
}

fn build_time() -> SystemTime {
    #[cfg(all(target_arch = "wasm32", target_os = "unknown"))]
    {
        let seconds = js_sys::Date::now() / 1000.0;
        SystemTime::UNIX_EPOCH + std::time::Duration::from_secs_f64(seconds)
    }
    #[cfg(not(all(target_arch = "wasm32", target_os = "unknown")))]
    {
        SystemTime::now()
    }
}
