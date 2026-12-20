use rayon::prelude::*;
use slate_analysis::transform::{Passes, Slot};
use slate_ephyra::validate;
use slate_parser::{
    compiler_args::{CompilerArgParser, CompilerFlavor},
    dialect::Dialect,
    files::decode_source_bytes,
    parser::Parser,
    sema::Sema,
    target_info::{TargetInfo, TargetOs},
};
use std::path::{Path, PathBuf};

include!("../../slate-parser/tests/filecheck/fixtures.rs");

fn fixtures_dir() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../slate-parser/tests/fixtures")
}

#[derive(Default)]
struct Stats {
    checked: usize,
    duplicate: usize,
    known: usize,
}

fn known_issue(path: &Path, error: &slate_ephyra::Violation) -> bool {
    let file = path.file_name().and_then(|s| s.to_str()).unwrap();
    match (file, error.function.as_str()) {
        // slate-xw0x.22.23.17 and .18
        ("vla-stexp-4.c" | "vla-stexp-6.c", "@foo3b")
        | ("variably_modified_operands.c", "@statement_expression")
        | ("c99-const-expr-11.c", "module") => error.rule.ends_with("is out of scope"),
        // slate-xw0x.22.23.19
        ("atomic__stdatomic-flag.c", "@main") => {
            error.rule == "invalid comparison of @type2 and @type2 yielding bool"
        }
        _ => false,
    }
}

fn check(path: &Path, source: String, args: Vec<String>, stats: &mut Stats) -> Result<(), String> {
    let macros = args.iter().any(|a| a == "--show-macros");
    let all_declarations = args.iter().any(|a| a == "--all-declarations");
    let args = CompilerArgParser::parse(
        args.into_iter()
            .filter(|a| !matches!(a.as_str(), "--show-macros" | "--all-declarations")),
    )
    .map_err(|e| e.to_string())?;
    let search = args.search_paths().map_err(|e| e.to_string())?;
    let dialect = Dialect::new(args.flavor, args.standard, args.target, args.options);
    let mut parser = Parser::new(search, dialect)
        .with_all_declarations(all_declarations)
        .with_preprocessor_inputs(args.preprocessor_inputs);
    let (ast, files) = parser
        .parse_file_with_source(path, source)
        .map_err(|e| e.to_string())?;
    let mut sema = Sema::new(&ast).with_macro_structure(macros);
    sema.analyze(&files).map_err(|e| e.to_string())?;
    let (mut m, _) = sema.lower(&files).map_err(|e| e.to_string())?;
    stats.checked += 1;
    let mut duplicate = false;
    let mut known = false;
    let mut verify = |m: &slate_ir::Module, stage: &str| {
        match validate(m) {
            Err(e) if e.rule == "duplicate node id" && (stage == "input" || duplicate || known) => {
                duplicate = true;
                Ok(())
            }
            // slate-xw0x.22.23.20
            Err(e)
                if stage == "after transforms"
                    && path.ends_with("gcc/linux/x86_64/names_control_labels.c")
                    && e.function == "@nested_functions"
                    && e.rule == "callee %18 is out of scope" =>
            {
                known = true;
                Ok(())
            }
            Err(e) if known_issue(path, &e) && (stage == "input" || known) => {
                known = true;
                Ok(())
            }
            Err(e) => Err(format!("{stage} {e}")),
            Ok(()) => Ok(()),
        }
    };
    verify(&m, "input")?;
    let passes = Passes::default();
    passes.run(&mut m, Slot::BeforeMacroKeep);
    verify(&m, "before macro keep")?;
    m.strip_macro_structure(|_| false);
    verify(&m, "after strip")?;
    passes.run(&mut m, Slot::AfterMacroStrip);
    verify(&m, "after transforms")?;
    stats.duplicate += usize::from(duplicate);
    stats.known += usize::from(known);
    Ok(())
}

fn parser_args(job: &FixtureJob, original: &str) -> Vec<String> {
    let mut args = fixture_args(&job.fixture, original, &job.prefix, false);
    args.retain(|a| {
        !a.starts_with("--dump-")
            && (!a.starts_with("--show-") || a == "--show-macros")
            && !matches!(
                a.as_str(),
                "--compact-ir" | "--check-ir-roundtrip" | "--trace"
            )
    });
    args.extend(
        job.defines
            .iter()
            .map(|d| format!("-D{}", d.trim_start_matches("-D"))),
    );
    args.extend(job.isystem.iter().map(|s| format!("-isystem{s}")));
    if let Some(s) = &job.standard {
        args.push(format!("-std={s}"))
    }
    args.into_iter()
        .map(|arg| arg.replace("tests/fixtures/", "../slate-parser/tests/fixtures/"))
        .collect()
}

fn slate_args(relative: &Path, source: &str) -> Vec<String> {
    let has = |s: &str| relative.iter().any(|p| p == s);
    let flavor = if has("msvc") {
        "msvc"
    } else if has("gcc") {
        "gcc"
    } else {
        "clang"
    };
    let arch = if has("i686") {
        "i686"
    } else if has("aarch64") {
        "aarch64"
    } else if has("arm") {
        "armv7"
    } else {
        "x86_64"
    };
    let os = if flavor == "msvc" {
        "pc-windows-msvc"
    } else if arch == "armv7" {
        "unknown-linux-gnueabihf"
    } else {
        "unknown-linux-gnu"
    };
    let mut args = vec![
        "--show-macros".into(),
        "-std=c23".into(),
        format!("--flavor={flavor}"),
        format!("--target={arch}-{os}"),
    ];
    for line in source.lines() {
        if let Some(rest) = line
            .strip_prefix("// { dg-")
            .or_else(|| line.strip_prefix("/* { dg-"))
            && let Some(flags) = rest
                .strip_prefix("options \"")
                .or_else(|| rest.strip_prefix("additional-options \""))
            && let Some((flags, _)) = flags.split_once('"')
        {
            args.extend(flags.split_whitespace().map(str::to_owned));
        }
    }
    args
}

fn run_fixture(root: &Path, path: &Path, parser: bool) -> Result<Stats, String> {
    let mut stats = Stats::default();
    let original = decode_source_bytes(&std::fs::read(path).unwrap());
    if !parser {
        let args = slate_args(path.strip_prefix(root).unwrap(), &original);
        check(path, original, args, &mut stats)?;
        return Ok(stats);
    }
    if original
        .lines()
        .any(|line| line == "// SLATE-FILECHECK-AST")
    {
        return Ok(stats);
    }
    let mut jobs = Vec::new();
    fixture_jobs(path, &mut jobs);
    for job in jobs {
        if !(job.error || job.ir_error || job.preprocess) {
            check(
                path,
                fixture_source(path),
                parser_args(&job, &original),
                &mut stats,
            )
            .map_err(|e| {
                format!(
                    "{} (warnings={}, show_ids={}) {e}",
                    job.prefix, job.warnings, job.show_ids
                )
            })?;
        }
    }
    Ok(stats)
}

fn gate(root: PathBuf, parser: bool, duplicate_limit: usize) {
    let mut paths = Vec::new();
    collect_c_fixtures(&root, &mut paths);
    paths.sort();
    let results = paths
        .par_iter()
        .map(|path| {
            run_fixture(&root, path, parser)
                .map_err(|e| format!("{} {e}", path.strip_prefix(&root).unwrap().display()))
        })
        .collect::<Vec<_>>();
    let mut totals = Stats::default();
    let mut failures = Vec::new();
    for result in results {
        match result {
            Ok(s) => {
                totals.checked += s.checked;
                totals.known += s.known;
                totals.duplicate += s.duplicate;
            }
            Err(e) => failures.push(e),
        }
    }
    println!(
        "{} configurations, {} duplicate IDs, {} known violations",
        totals.checked, totals.duplicate, totals.known
    );
    assert!(
        totals.checked > 0 && failures.is_empty(),
        "{} failures\n{}",
        failures.len(),
        failures.join("\n")
    );
    // slate-xw0x.22.23.16
    assert!(totals.duplicate <= duplicate_limit);
    assert!(totals.known <= if parser { 9 } else { 0 });
}

#[test]
fn fixture_ir() {
    rayon::ThreadPoolBuilder::new()
        .stack_size(128 << 20)
        .build()
        .unwrap()
        .install(|| {
            gate(
                Path::new(env!("CARGO_MANIFEST_DIR")).join("../slate/tests/fixtures"),
                false,
                215,
            );
            gate(fixtures_dir(), true, 838);
        });
}
