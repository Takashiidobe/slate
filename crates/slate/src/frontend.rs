use foldhash::HashSet;
use slate_analysis::transform::{Passes, Slot};
use slate_parser::ast::TranslationUnit;
use slate_parser::compiler_args::CompilerArgs;
use slate_parser::dialect::Dialect;
use slate_parser::files::Files;
use slate_parser::ir::{BindingId, Module};
use slate_parser::parser::{Parser, Preprocessed};
use slate_parser::pp::{DirectiveDiagnostic, PPNode, PreprocessTrace};
use slate_parser::sema::Sema;
use std::path::{Path, PathBuf};
use thiserror::Error;

pub mod c_shim;
pub mod distinct_functions;
pub(crate) mod long_double;
pub mod lowerer;
mod macro_fold;
mod macro_keep;
mod macro_provenance;

use macro_provenance::ProvenanceCheck;

pub struct LoweredModule {
    pub program: crate::backend::rust_ast::Program,
    pub address_taken: HashSet<BindingId>,
}

#[derive(Debug, Error, miette::Diagnostic)]
pub enum Error {
    #[error("invalid slate-parser arguments: {0}")]
    #[diagnostic(transparent)]
    Arguments(#[from] slate_parser::compiler_args::CompilerArgError),
    #[error("parse {path}: {source}")]
    #[diagnostic(forward(source))]
    Parse {
        path: PathBuf,
        #[source]
        source: Box<slate_parser::error::FrontendError>,
    },
    #[error("analyze {path}: {source}")]
    #[diagnostic(forward(source))]
    Analyze {
        path: PathBuf,
        #[source]
        source: Box<slate_parser::sema::SemaErrors>,
    },
    #[error("lower {path} to slate-parser IR: {source}")]
    #[diagnostic(forward(source))]
    Lower {
        path: PathBuf,
        #[source]
        source: Box<slate_parser::sema::SemaErrors>,
    },
    #[error("analyze {path}: {message}")]
    #[diagnostic(forward(source))]
    Directives {
        path: PathBuf,
        message: String,
        #[source]
        source: Box<slate_parser::pp::DirectiveErrors>,
    },
    #[error("{report}")]
    Unsupported {
        barrier: Box<lowerer::Barrier>,
        report: String,
    },
    #[error("{report}")]
    Invalid {
        invalid: Box<lowerer::InvalidIr>,
        report: String,
    },
    #[error(
        "{float_abi}-float calling convention on {triple}: rustc builds this target with the {rust_float_abi}-float one, so float and double arguments would cross calls in different registers"
    )]
    FloatAbiMismatch {
        triple: String,
        float_abi: &'static str,
        rust_float_abi: &'static str,
    },
    #[error(
        "{path}: IR built with macro structure and stripped differs from the IR built without it\n{difference}"
    )]
    MacroStructureChangedIr { path: PathBuf, difference: String },
    #[error("{path}: an IR transform dropped macro provenance\n{lost}")]
    MacroProvenanceLost { path: PathBuf, lost: String },
}

#[derive(Debug, Error, miette::Diagnostic)]
#[error("{message}")]
struct SiteDiagnostic {
    message: String,
    #[source_code]
    code: miette::NamedSource<String>,
    #[label(collection)]
    labels: Vec<miette::LabeledSpan>,
    #[help]
    help: String,
}

pub(crate) fn report_handler() -> miette::GraphicalReportHandler {
    #[cfg(feature = "syntax-highlight")]
    if std::io::IsTerminal::is_terminal(&std::io::stderr()) {
        return miette::GraphicalReportHandler::new_themed(miette::GraphicalTheme::unicode())
            .with_syntax_highlighting(miette::highlighters::SyntectHighlighter::default());
    }
    miette::GraphicalReportHandler::new_themed(miette::GraphicalTheme::unicode_nocolor())
        .without_syntax_highlighting()
}

fn render_site(
    site: &lowerer::Site,
    files: &Files,
    message: String,
    label: &str,
    ir: String,
    context: &[lowerer::Context],
    clip_to_first_line: bool,
) -> String {
    let mut help = ir;
    if let Some(spelling) = site.spelling(files) {
        help.push_str(&format!("\nspelled at {spelling}"));
    }
    for context in context
        .iter()
        .filter(|context| context.site.expansion.file != site.expansion.file)
    {
        help.push_str(&format!(
            "\n{} at {}",
            context.label,
            context.site.render(files)
        ));
    }
    let path = files.get_path(site.expansion.file);
    let Some((path, source)) = path.and_then(|path| Some((path, std::fs::read(path).ok()?))) else {
        return format!("{message} at {}\n{help}", site.render(files));
    };
    let source = String::from_utf8_lossy(&source).into_owned();
    let first_line = |offset: usize| {
        let end = source
            .get(offset..)
            .and_then(|rest| rest.find('\n'))
            .unwrap_or(0);
        miette::SourceSpan::from((offset, end))
    };
    let labels = std::iter::once(miette::LabeledSpan::new_primary_with_span(
        Some(label.to_owned()),
        if clip_to_first_line {
            let line = first_line(site.expansion.offset);
            (site.expansion.offset, line.len().min(site.expansion.length)).into()
        } else {
            miette::SourceSpan::from((site.expansion.offset, site.expansion.length))
        },
    ))
    .chain(
        context
            .iter()
            .filter(|context| context.site.expansion.file == site.expansion.file)
            .map(|context| {
                miette::LabeledSpan::new_with_span(
                    Some(context.label.clone()),
                    first_line(context.site.expansion.offset),
                )
            }),
    )
    .collect();
    let diagnostic = SiteDiagnostic {
        message,
        code: miette::NamedSource::new(path.display().to_string(), source).with_language("C"),
        labels,
        help,
    };
    let mut report = String::new();
    let handler = report_handler();
    match handler
        .with_context_lines(2)
        .render_report(&mut report, &diagnostic)
    {
        Ok(()) => report,
        Err(_) => format!(
            "{} at {}\n{}",
            diagnostic.message,
            site.render(files),
            diagnostic.help
        ),
    }
}

fn function_suffix(function: &Option<String>) -> String {
    function
        .as_ref()
        .map(|function| format!(" in {function}"))
        .unwrap_or_default()
}

pub fn lower_module(
    module: &Module,
    files: &Files,
    options: &lowerer::LowerOptions,
    facts: slate_analysis::UnitFacts<'_>,
) -> Result<LoweredModule, Error> {
    reject_float_abi_mismatch(&module.target)?;
    let lowered =
        lowerer::lower(module, files, options, facts).map_err(|invalid| Error::Invalid {
            report: render_site(
                &invalid.site,
                files,
                format!(
                    "invalid slate-parser IR{}",
                    function_suffix(&invalid.function)
                ),
                "broken IR invariant",
                invalid.invariant.to_string(),
                &invalid.context,
                false,
            ),
            invalid: Box::new(invalid),
        })?;
    match lowered.barriers.into_iter().next() {
        Some(barrier) => Err(Error::Unsupported {
            report: render_site(
                &barrier.site,
                files,
                format!(
                    "unsupported slate-parser IR{}",
                    function_suffix(&barrier.function)
                ),
                &barrier.construct.label(),
                barrier.construct.to_string(),
                &barrier.context,
                matches!(
                    barrier.construct,
                    lowerer::Construct::Function { .. } | lowerer::Construct::Return { .. }
                ),
            ),
            barrier: Box::new(barrier),
        }),
        None => Ok(LoweredModule {
            program: lowered.program,
            address_taken: lowered.address_taken,
        }),
    }
}

fn reject_float_abi_mismatch(target: &slate_parser::target_info::TargetInfo) -> Result<(), Error> {
    use slate_parser::target_info::{TargetEnvironment, TargetFamily};
    if target.family != TargetFamily::Arm32 {
        return Ok(());
    }
    let rust_hard_float = match target.environment {
        TargetEnvironment::GnuEabiHf => true,
        TargetEnvironment::GnuEabi => false,
        TargetEnvironment::Gnu
        | TargetEnvironment::Msvc
        | TargetEnvironment::Darwin
        | TargetEnvironment::Android
        | TargetEnvironment::FreeBsd => return Ok(()),
    };
    let hard_float = target.isa.arm_hard_float();
    if hard_float == rust_hard_float {
        return Ok(());
    }
    let name = |hard| if hard { "hard" } else { "soft" };
    Err(Error::FloatAbiMismatch {
        triple: target.triple.clone(),
        float_abi: name(hard_float),
        rust_float_abi: name(rust_hard_float),
    })
}

pub fn lower_single_module(
    module: &Module,
    files: &Files,
    options: &lowerer::LowerOptions,
    unit: &str,
) -> Result<crate::backend::rust_ast::Program, Error> {
    let program = slate_analysis::Program::new(
        [(module, files)],
        |module, function| lowerer::exports_symbol(options, module, function),
        false,
    );
    let facts = slate_analysis::analyze(&program);
    let mut lowered = lower_module(
        module,
        files,
        options,
        facts.unit(slate_analysis::UnitId(0)),
    )?;
    let protected = distinct_functions::mergeable_address_taken(&[distinct_functions::Unit {
        module,
        address_taken: &lowered.address_taken,
    }]);
    crate::backend::place_in_distinct_sections(&mut lowered.program, unit, &protected[0]);
    Ok(lowered.program)
}

pub fn parse_module_with_args(path: &Path, args: &[String]) -> Result<(Module, Files), Error> {
    parse_module_with_passes(path, args, &Passes::default())
}

pub fn parse_module_with_compiler_args(
    path: &Path,
    args: CompilerArgs,
) -> Result<(Module, Files), Error> {
    let (module, files, diagnostics) =
        parse_module_from_args(path, None, args, &mut Vec::new(), &Passes::default())?;
    reject_directive_errors(path, &diagnostics)?;
    Ok((module, files))
}

pub fn parse_module_with_passes(
    path: &Path,
    args: &[String],
    passes: &Passes,
) -> Result<(Module, Files), Error> {
    let args = crate::target::parse_args(args)?;
    let (module, files, diagnostics) =
        parse_module_from_args(path, None, args, &mut Vec::new(), passes)?;
    reject_directive_errors(path, &diagnostics)?;
    Ok((module, files))
}

pub fn parse_module_with_source(
    path: &Path,
    source: Option<String>,
    args: &[String],
) -> Result<(Module, Files, Vec<DirectiveDiagnostic>), Error> {
    parse_module_with_diagnostics(path, source, args, &mut Vec::new())
}

pub fn parse_module_with_diagnostics(
    path: &Path,
    source: Option<String>,
    args: &[String],
    diagnostics: &mut Vec<serde_json::Value>,
) -> Result<(Module, Files, Vec<DirectiveDiagnostic>), Error> {
    let args = crate::target::parse_args(args)?;
    parse_module_from_args(path, source, args, diagnostics, &Passes::default())
}

fn parser_from_args(mut args: CompilerArgs) -> Result<Parser, Error> {
    let search = args.search_paths()?;
    if let Some(declarations) = lowerer::stdarch_macro_declarations(&args.target, args.flavor) {
        args.preprocessor_inputs.macro_declarations = declarations;
    }
    let dialect = Dialect::new(args.flavor, args.standard, args.target, args.options);
    Ok(Parser::new(search, dialect).with_preprocessor_inputs(args.preprocessor_inputs))
}

pub fn preprocess_traced(
    path: &Path,
    args: CompilerArgs,
) -> Result<(PreprocessedUnit, PreprocessTrace), Error> {
    let mut parser = parser_from_args(args)?;
    let (preprocessed, trace) =
        parser
            .preprocess_for_parse_traced(path)
            .map_err(|error| Error::Parse {
                path: path.to_path_buf(),
                source: Box::new(error),
            })?;
    Ok((
        PreprocessedUnit {
            parser,
            preprocessed,
            path: path.to_path_buf(),
        },
        trace,
    ))
}

pub struct PreprocessedUnit {
    parser: Parser,
    preprocessed: Preprocessed,
    path: PathBuf,
}

impl PreprocessedUnit {
    pub fn path(&self) -> &Path {
        &self.path
    }

    pub fn nodes(&self) -> &[PPNode] {
        self.preprocessed.nodes()
    }

    pub fn files(&self) -> &Files {
        self.preprocessed.files()
    }

    pub fn diagnostics(&self) -> &[DirectiveDiagnostic] {
        self.parser.directive_diagnostics()
    }

    pub fn discard_token_traces(&mut self) {
        self.preprocessed.discard_token_traces();
    }

    pub fn fingerprint(&self) -> u64 {
        self.parser.preprocessed_fingerprint(&self.preprocessed)
    }

    pub fn parse_module_all_declarations(mut self) -> Result<(Module, Files), Error> {
        self.parser = self.parser.with_all_declarations(true);
        self.parse_module()
    }

    pub fn parse_module(self) -> Result<(Module, Files), Error> {
        let Self {
            mut parser,
            preprocessed,
            path,
        } = self;
        let parsed = parser
            .parse_preprocessed(preprocessed)
            .map_err(|error| Error::Parse {
                path: path.clone(),
                source: Box::new(error),
            })?;
        let (module, files, diagnostics) =
            lower_parsed(&path, &parser, parsed, &mut Vec::new(), &Passes::default())?;
        reject_directive_errors(&path, &diagnostics)?;
        Ok((module, files))
    }
}

pub fn preprocess_unit(path: &Path, args: CompilerArgs) -> Result<PreprocessedUnit, Error> {
    let mut parser = parser_from_args(args)?;
    let preprocessed = parser
        .preprocess_for_parse(path)
        .map_err(|error| Error::Parse {
            path: path.to_path_buf(),
            source: Box::new(error),
        })?;
    Ok(PreprocessedUnit {
        parser,
        preprocessed,
        path: path.to_path_buf(),
    })
}

fn parse_module_from_args(
    path: &Path,
    source: Option<String>,
    args: CompilerArgs,
    diagnostics: &mut Vec<serde_json::Value>,
    passes: &Passes,
) -> Result<(Module, Files, Vec<DirectiveDiagnostic>), Error> {
    let mut parser = parser_from_args(args)?;
    let parsed = match source {
        Some(source) => parser.parse_file_with_source(path, source),
        None => parser.parse_file(path),
    }
    .map_err(|error| {
        crate::diagnostics::collect(&error, diagnostics);
        Error::Parse {
            path: path.to_path_buf(),
            source: Box::new(error),
        }
    })?;
    lower_parsed(path, &parser, parsed, diagnostics, passes)
}

fn lower_parsed(
    path: &Path,
    parser: &Parser,
    (unit, files): (TranslationUnit, Files),
    diagnostics: &mut Vec<serde_json::Value>,
    passes: &Passes,
) -> Result<(Module, Files, Vec<DirectiveDiagnostic>), Error> {
    let mut sema = Sema::new(&unit).with_macro_structure(true);
    let warnings = sema.analyze(&files).map_err(|error| {
        crate::diagnostics::collect(&error, diagnostics);
        Error::Analyze {
            path: path.to_path_buf(),
            source: Box::new(error),
        }
    })?;
    for warning in warnings {
        crate::diagnostics::collect(&warning, diagnostics);
    }
    for diagnostic in parser.directive_diagnostics() {
        crate::diagnostics::collect(diagnostic, diagnostics);
    }
    let (mut module, warnings) = sema.lower(&files).map_err(|error| {
        crate::diagnostics::collect(&error, diagnostics);
        Error::Lower {
            path: path.to_path_buf(),
            source: Box::new(error),
        }
    })?;
    for warning in warnings {
        crate::diagnostics::collect(&warning, diagnostics);
    }
    let folded = macro_fold::fold_hoisted_runs(&mut module);
    let checking = std::env::var_os("SLATE_CHECK_MACRO_STRUCTURE").is_some();
    let mut provenance = checking.then(|| ProvenanceCheck::new(&module));
    let mut observe = |step: &'static str, module: &Module| {
        if let Some(check) = &mut provenance {
            check.after(step, module);
        }
    };
    passes.run_observed(&mut module, Slot::BeforeMacroKeep, &mut observe);
    let kept = macro_keep::kept_expansions(&mut module);
    macro_fold::unfold_rejected(&mut module, folded, &kept);
    module.strip_macro_structure(|expansion| kept.contains(&expansion));
    macro_keep::pass_caller_locals(&mut module);
    observe("macro-keep", &module);
    passes.run_observed(&mut module, Slot::AfterMacroStrip, &mut observe);
    if checking {
        check_macro_structure(path, &unit, &files)?;
    }
    if let Some(lost) = provenance.and_then(|check| check.report(&module)) {
        return Err(Error::MacroProvenanceLost {
            path: path.to_path_buf(),
            lost,
        });
    }
    Ok((module, files, parser.directive_diagnostics().to_vec()))
}

fn check_macro_structure(path: &Path, unit: &TranslationUnit, files: &Files) -> Result<(), Error> {
    let print = |structure: bool| -> Option<String> {
        let mut sema = Sema::new(unit).with_macro_structure(structure);
        sema.analyze(files).ok()?;
        let (mut module, _) = sema.lower(files).ok()?;
        module.strip_macro_structure(|_| false);
        Some(module.display(true).to_string())
    };
    let plain = print(false);
    let stripped = print(true);
    let (Some(plain), Some(stripped)) = (plain, stripped) else {
        return Ok(());
    };
    if plain == stripped {
        return Ok(());
    }
    let difference = plain
        .lines()
        .zip(stripped.lines())
        .enumerate()
        .find(|(_, (left, right))| left != right)
        .map_or_else(
            || "the printed modules differ in length".to_string(),
            |(line, (left, right))| {
                format!("line {}:\n  without: {left}\n  stripped: {right}", line + 1)
            },
        );
    Err(Error::MacroStructureChangedIr {
        path: path.to_path_buf(),
        difference,
    })
}

pub fn reject_directive_errors(
    path: &Path,
    diagnostics: &[DirectiveDiagnostic],
) -> Result<(), Error> {
    let errors: Vec<_> = diagnostics
        .iter()
        .filter(|diagnostic| diagnostic.severity != miette::Severity::Warning)
        .cloned()
        .collect();
    if errors.is_empty() {
        return Ok(());
    }
    Err(Error::Directives {
        path: path.to_path_buf(),
        message: errors
            .iter()
            .map(ToString::to_string)
            .collect::<Vec<_>>()
            .join("\n"),
        source: Box::new(slate_parser::pp::DirectiveErrors { errors }),
    })
}
