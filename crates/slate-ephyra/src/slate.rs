use miette::Severity;
use slate_parser::compiler_args::CompilerArgParser;
use slate_parser::dialect::Dialect;
use slate_parser::parser::Parser;
use slate_parser::sema::{IntegerConstantFact, Sema};
use std::collections::{BTreeSet, HashMap};
use std::path::Path;

pub type Values = HashMap<String, Result<IntegerConstantFact, String>>;

pub enum Outcome {
    Values(Values),
    Errors {
        values: Values,
        failing: Option<BTreeSet<usize>>,
        complete: bool,
    },
    Rejected(String),
}

pub fn evaluate(args: &[String], source: &str) -> Outcome {
    let compiler_args = match CompilerArgParser::parse(args.to_vec()) {
        Ok(parsed) => parsed,
        Err(error) => return Outcome::Rejected(format!("arguments: {error}")),
    };
    let search = match compiler_args.search_paths() {
        Ok(search) => search,
        Err(error) => return Outcome::Rejected(format!("search paths: {error}")),
    };
    let dialect = Dialect::new(
        compiler_args.flavor,
        compiler_args.standard,
        compiler_args.target,
        compiler_args.options,
    );
    let mut parser =
        Parser::new(search, dialect).with_preprocessor_inputs(compiler_args.preprocessor_inputs);
    let (ast, files) = match parser.parse_file_with_source(Path::new("fuzz.c"), source.to_owned()) {
        Ok(parsed) => parsed,
        Err(error) => return Outcome::Rejected(error.to_string()),
    };
    let mut sema = Sema::new(&ast);
    let errors = match sema.analyze(&files) {
        Ok(_) => Vec::new(),
        Err(errors) => errors.errors,
    };
    let mut values: Values = sema.file_scope_integer_constants().into_iter().collect();
    let failed = errors.iter().any(|error| error.severity == Severity::Error);
    let mut failing = Some(BTreeSet::new());
    // sema stops at its error limit with an unlocated error; lines past it look clean.
    let complete = errors
        .iter()
        .all(|error| error.severity != Severity::Error || error.loc.is_some());
    for error in errors {
        if error.severity != Severity::Error {
            continue;
        }
        let names = source
            .get(..error.span.offset())
            .map(|before| names_on_line(source, before.matches('\n').count() + 1))
            .unwrap_or_default();
        if names.is_empty() {
            failing = None;
        }
        for name in names {
            if let (Some(failing), Some(index)) = (&mut failing, check_index(&name)) {
                failing.insert(index);
            }
            values.insert(name, Err(format!("sema: {}", error.message)));
        }
    }
    if failed {
        Outcome::Errors {
            values,
            failing,
            complete,
        }
    } else {
        Outcome::Values(values)
    }
}

pub fn lower(
    args: &[String],
    path: &Path,
) -> Result<(slate_ir::Module, slate_parser::files::Files, Option<u32>), String> {
    let compiler_args = CompilerArgParser::parse(args.to_vec()).map_err(|e| e.to_string())?;
    let search = compiler_args.search_paths().map_err(|e| e.to_string())?;
    let dialect = Dialect::new(
        compiler_args.flavor,
        compiler_args.standard,
        compiler_args.target,
        compiler_args.options,
    );
    let mut parser =
        Parser::new(search, dialect).with_preprocessor_inputs(compiler_args.preprocessor_inputs);
    let (ast, files) = parser.parse_file(path).map_err(|e| e.to_string())?;
    let mut sema = Sema::new(&ast);
    sema.analyze(&files)
        .map_err(|errors| format!("{:?}", miette::Report::new(errors)))?;
    let canonical = path.canonicalize().ok();
    let main_file = files
        .paths()
        .position(|file| file.canonicalize().ok() == canonical)
        .map(|id| id as u32);
    let (module, _) = sema
        .lower(&files)
        .map_err(|errors| format!("{:?}", miette::Report::new(errors)))?;
    Ok((module, files, main_file))
}

fn check_index(name: &str) -> Option<usize> {
    name.get(2..)?.parse().ok()
}

fn names_on_line(source: &str, line: usize) -> Vec<String> {
    let Some(text) = source.lines().nth(line.wrapping_sub(1)) else {
        return Vec::new();
    };
    text.split_whitespace()
        .filter(|word| word.starts_with("v_"))
        .map(str::to_owned)
        .collect()
}
