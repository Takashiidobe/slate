use miette::Severity;
use num_bigint::BigInt;
use slate_parser::compiler_args::CompilerArgParser;
use slate_parser::dialect::Dialect;
use slate_parser::parser::Parser;
use slate_parser::sema::Sema;
use std::collections::HashMap;
use std::path::Path;

pub type Values = HashMap<String, Result<BigInt, String>>;

pub enum Outcome {
    Values(Values),
    Errors(Values),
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
    for error in errors {
        if error.severity != Severity::Error {
            continue;
        }
        let Some(before) = source.get(..error.span.offset()) else {
            continue;
        };
        for name in names_on_line(source, before.matches('\n').count() + 1) {
            values.insert(name, Err(format!("sema: {}", error.message)));
        }
    }
    if failed {
        Outcome::Errors(values)
    } else {
        Outcome::Values(values)
    }
}

fn names_on_line(source: &str, line: usize) -> Vec<String> {
    let Some(text) = source.lines().nth(line.wrapping_sub(1)) else {
        return Vec::new();
    };
    text.split_whitespace()
        .filter(|word| word.starts_with("v_") || word.starts_with("k_"))
        .map(str::to_owned)
        .collect()
}
