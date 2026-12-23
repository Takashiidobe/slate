use crate::compiler_args::CompilerArgParser;
use crate::dialect::Dialect;
use crate::parser::Parser;
use crate::pp::{DirectiveDiagnostic, DirectiveErrors, write_preprocessed, write_trace};
use crate::render::{Renderer, SExprRenderer};
use miette::Severity;
use std::fs;
use std::io;
use std::path::Path;

pub const STACK_SIZE: usize = 256 << 20;

pub fn disable_diagnostics_color() {
    let _ = miette::set_hook(Box::new(|_| {
        Box::new(
            miette::MietteHandlerOpts::new()
                .color(false)
                .unicode(true)
                .terminal_links(false)
                .without_syntax_highlighting()
                .width(80)
                .build(),
        )
    }));
}

fn check_roundtrip(module: &slate_ir::Module) -> miette::Result<()> {
    let display = || module.display(false).with_sequencing(true);
    let printed = display().to_string();
    let expected = display().with_c_spellings(false).to_string();
    let parsed = match slate_ir::parse::parse_module(&printed) {
        Ok(parsed) => parsed,
        Err(error @ slate_ir::parse::ParseError::Unsupported { .. }) => {
            if let Some(log) = std::env::var_os("SLATE_IR_ROUNDTRIP_LOG") {
                use std::io::Write;
                let _ = fs::OpenOptions::new()
                    .create(true)
                    .append(true)
                    .open(log)
                    .and_then(|mut file| writeln!(file, "{error}"));
            }
            return Ok(());
        }
        Err(error) => {
            return Err(miette::Report::new(error)
                .wrap_err("printed IR does not parse")
                .with_source_code(printed));
        }
    };
    let reprinted = parsed.display(false).with_sequencing(true).to_string();
    if let Some((line, (want, got))) = expected
        .lines()
        .zip(reprinted.lines())
        .enumerate()
        .find(|(_, (want, got))| want != got)
    {
        return Err(miette::miette!(
            "IR changes when printed, parsed and printed again, at line {}:\n  printed:  {want}\n  reparsed: {got}",
            line + 1
        ));
    }
    if expected.lines().count() != reprinted.lines().count() {
        return Err(miette::miette!(
            "IR changes when printed, parsed and printed again: {} lines became {}",
            expected.lines().count(),
            reprinted.lines().count()
        ));
    }
    Ok(())
}

pub fn run_captured(
    args: &[String],
    stdout: &mut impl io::Write,
    stderr: &mut impl io::Write,
) -> miette::Result<()> {
    let (result, unsupported_flags) = crate::sysroot::with_pinned(|| {
        crate::compiler_args::with_captured_unsupported_flags(|| {
            run_with_writers(args, stdout, stderr)
        })
    });
    for flag in unsupported_flags {
        let _ = writeln!(stderr, "  ⚠ unsupported compiler flag `{flag}` ignored");
    }
    result
}

pub fn run_with_writers(
    args: &[String],
    stdout: &mut impl io::Write,
    stderr: &mut impl io::Write,
) -> miette::Result<()> {
    let mut args = args.iter();
    let command = args.next().map(String::as_str);
    if !matches!(command, Some("parse" | "ir" | "pp")) {
        return Err(miette::miette!(
            "usage: slate-parser <parse|ir|pp> <source.c> (ir also takes printed IR, <file.ir>) [-DNAME] [-UNAME] [-include <file>] [-imacros <file>] [-target=<triple>|-target <triple>] [--flavor=gcc|clang|msvc] [-std=<C standard>] [-I<dir>] [-iquote <dir>] [-isystem <dir>] [-idirafter <dir>] [-nostdlibinc] [-isysroot <dir>|--sysroot=<dir>] [--trace] [--all-declarations] [--show-comments] [--show-ids] [--parse-only] [--sexpr] [--dump-hir] [--dump-ir] [--dump-ir-types] [--dump-ir-expressions] [--dump-ir-names] [--show-spans] [--show-macros] [--show-literals] [--show-sequencing] [--show-metadata] [--compact-ir] [--check-ir-roundtrip]"
        ));
    }
    let path = args
        .next()
        .ok_or_else(|| miette::miette!("missing source path"))?;
    let mut parse_only = false;
    let mut all_declarations = false;
    let mut sexpr = false;
    let mut show_comments = false;
    let mut show_macros = false;
    let mut show_literals = false;
    let mut show_sequencing = false;
    let mut show_ids = false;
    let mut dump_hir = false;
    let mut dump_ir_expressions = false;
    let mut dump_ir_names = false;
    let mut dump_ir_types = false;
    let mut dump_ir = command == Some("ir");
    let mut show_spans = false;
    let mut show_metadata = false;
    let mut compact_ir = false;
    let mut check_ir_roundtrip = false;
    let mut trace = false;
    let remaining: Vec<String> = args
        .filter(|arg| {
            if *arg == "--all-declarations" {
                all_declarations = true;
                false
            } else if *arg == "--trace" {
                trace = true;
                false
            } else if *arg == "--sexpr" {
                sexpr = true;
                false
            } else if *arg == "--parse-only" {
                parse_only = true;
                false
            } else if *arg == "--show-metadata" {
                show_metadata = true;
                false
            } else if *arg == "--compact-ir" {
                compact_ir = true;
                false
            } else if *arg == "--check-ir-roundtrip" {
                check_ir_roundtrip = true;
                false
            } else if *arg == "--dump-hir" {
                dump_hir = true;
                false
            } else if *arg == "--dump-ir" {
                dump_ir = true;
                false
            } else if *arg == "--dump-ir-types" {
                dump_ir_types = true;
                false
            } else if *arg == "--show-spans" {
                show_spans = true;
                false
            } else if *arg == "--show-macros" {
                show_macros = true;
                false
            } else if *arg == "--show-literals" {
                show_literals = true;
                false
            } else if *arg == "--show-sequencing" {
                show_sequencing = true;
                false
            } else if *arg == "--dump-ir-expressions" {
                dump_ir_expressions = true;
                false
            } else if *arg == "--dump-ir-names" {
                dump_ir_names = true;
                false
            } else if *arg == "--show-comments" {
                show_comments = true;
                false
            } else if *arg == "--show-ids" {
                show_ids = true;
                false
            } else {
                true
            }
        })
        .cloned()
        .collect();
    let compiler_args = CompilerArgParser::parse(remaining).map_err(miette::Report::new)?;
    if u8::from(dump_hir)
        + u8::from(dump_ir)
        + u8::from(dump_ir_types)
        + u8::from(dump_ir_names)
        + u8::from(dump_ir_expressions)
        > 1
    {
        return Err(miette::miette!("IR dump modes are mutually exclusive"));
    }
    if dump_hir && command != Some("parse") {
        return Err(miette::miette!("--dump-hir requires parse"));
    }
    if parse_only
        && (command != Some("parse")
            || dump_hir
            || dump_ir
            || dump_ir_types
            || dump_ir_names
            || dump_ir_expressions)
    {
        return Err(miette::miette!(
            "--parse-only requires parse with AST output"
        ));
    }
    if sexpr
        && (command != Some("parse")
            || dump_hir
            || dump_ir
            || dump_ir_types
            || dump_ir_names
            || dump_ir_expressions)
    {
        return Err(miette::miette!("--sexpr requires parse with AST output"));
    }
    if show_spans && !(dump_hir || dump_ir || dump_ir_expressions) {
        return Err(miette::miette!(
            "--show-spans requires ir, --dump-hir, --dump-ir, or --dump-ir-expressions"
        ));
    }
    if show_metadata && !(dump_ir || dump_ir_types) {
        return Err(miette::miette!(
            "--show-metadata requires ir, --dump-ir, or --dump-ir-types"
        ));
    }
    if trace && command != Some("pp") {
        return Err(miette::miette!("--trace requires pp"));
    }
    if compact_ir && !(dump_ir || dump_ir_types) {
        return Err(miette::miette!(
            "--compact-ir requires ir, --dump-ir, or --dump-ir-types"
        ));
    }
    fs::metadata(Path::new(path)).map_err(|error| miette::miette!(error))?;
    if command == Some("ir") && path.ends_with(".ir") {
        let text = fs::read_to_string(path).map_err(|error| miette::miette!(error))?;
        let module = slate_ir::parse::parse_module(&text).map_err(|error| {
            miette::Report::new(error)
                .with_source_code(miette::NamedSource::new(path, text.clone()))
        })?;
        let display = module.display(false).with_sequencing(show_sequencing);
        write!(stdout, "{display}").map_err(|error| miette::miette!(error))?;
        return Ok(());
    }
    let search = compiler_args.search_paths().map_err(miette::Report::new)?;
    let dialect = Dialect::new(
        compiler_args.flavor,
        compiler_args.standard,
        compiler_args.target,
        compiler_args.options,
    );
    let code_page = dialect.flavor().is_msvc().then(|| dialect.source_charset());
    let mut parser = Parser::new(search, dialect)
        .with_preprocessor_inputs(compiler_args.preprocessor_inputs)
        .with_all_declarations(all_declarations);
    if trace {
        let traced = parser.preprocess_file_traced(Path::new(path));
        report_directives(parser.directive_diagnostics(), stderr)?;
        let (nodes, files, trace) = traced?;
        return write_trace(&nodes, &files, &trace, &mut io::BufWriter::new(stdout))
            .map_err(|error| miette::miette!(error));
    }
    if command == Some("pp") {
        let preprocessed = parser.preprocess_file(Path::new(path));
        report_directives(parser.directive_diagnostics(), stderr)?;
        let (nodes, files) = preprocessed?;
        return write_preprocessed(&nodes, &files, code_page, &mut io::BufWriter::new(stdout))
            .map_err(|error| miette::miette!(error));
    }
    let parsed = parser.parse_file(Path::new(path));
    report_directives(parser.directive_diagnostics(), stderr)?;
    let (ast, files) = parsed?;
    let mut sema = crate::sema::Sema::new(&ast).with_macro_structure(show_macros);
    if !parse_only {
        for warning in sema.analyze(&files)? {
            let _ = writeln!(stderr, "{:?}", miette::Report::new(warning));
        }
    }
    if dump_hir {
        let hir = sema
            .dump_hir(show_spans)
            .map_err(|error| miette::miette!("{error}"))?;
        write!(stdout, "{hir}").map_err(|error| miette::miette!(error))?;
        return Ok(());
    }
    if dump_ir || dump_ir_types {
        let module = if dump_ir_types {
            sema.type_module()
                .map_err(|error| miette::miette!("{error}"))?
        } else {
            let (module, diagnostics) = sema.lower(&files)?;
            for warning in diagnostics {
                let _ = writeln!(stderr, "{:?}", miette::Report::new(warning));
            }
            if check_ir_roundtrip {
                check_roundtrip(&module)?;
            }
            module
        };
        let display = module
            .display(show_metadata)
            .with_spans(show_spans)
            .with_macros(show_macros)
            .with_literals(show_literals)
            .with_sequencing(show_sequencing)
            .with_comments(show_comments);
        write!(
            stdout,
            "{}",
            if compact_ir {
                display.compact()
            } else {
                display
            }
        )
        .map_err(|error| miette::miette!(error))?;
        return Ok(());
    }
    if dump_ir_names {
        let resolution = sema.names().map_err(|error| miette::miette!("{error}"))?;
        write!(stdout, "{resolution}").map_err(|error| miette::miette!(error))?;
        return Ok(());
    }
    if dump_ir_expressions {
        let expressions = sema
            .expression_roots()
            .map_err(|error| miette::miette!("{error}"))?;
        for expression in expressions {
            writeln!(stdout, "{}", expression.display(show_spans))
                .map_err(|error| miette::miette!(error))?;
        }
        return Ok(());
    }
    if sexpr {
        return SExprRenderer::new(stdout)
            .render(&ast)
            .map_err(|error| miette::miette!(error));
    }
    let mut renderer = Renderer::new(stdout)
        .with_show_comments(show_comments)
        .with_show_ids(show_ids);
    renderer
        .render(&ast)
        .map_err(|error| miette::miette!(error))?;
    Ok(())
}

fn report_directives(
    diagnostics: &[DirectiveDiagnostic],
    stderr: &mut impl io::Write,
) -> miette::Result<()> {
    let mut errors = Vec::new();
    for diagnostic in diagnostics {
        if diagnostic.severity == Severity::Warning {
            let _ = writeln!(stderr, "{:?}", miette::Report::new(diagnostic.clone()));
        } else {
            errors.push(diagnostic.clone());
        }
    }
    match errors.len() {
        0 => Ok(()),
        1 => Err(miette::Report::new(errors.remove(0))),
        _ => Err(miette::Report::new(DirectiveErrors { errors })),
    }
}
