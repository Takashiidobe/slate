mod config;
mod edges;
mod expr;
mod facts;
mod fuzz_ir;
mod interp;
mod lift;
mod lowering;
mod mutate;
mod native;
mod pack;
mod passes;
mod program;
mod random;
mod refine;
mod run;
mod rustc;
mod shrink;
mod slate;

use crate::random::RandomExt;
use config::{CaseConfig, Flavor, TARGETS};
use fastrand::Rng;
use program::Program;
use std::io::{self, IsTerminal};
use std::path::{Path, PathBuf};
use std::process::{Command, ExitCode};
use std::time::Instant;

pub(crate) const STACK_SIZE: usize = 256 << 20;

const USAGE: &str = "usage:
  slate-fuzz fuzz [--flavor clang,gcc,msvc] [--target T,..] [--std S,..] [--configs N]
                    [--cases N] [--checks N] [--depth N] [--max-flags N] [--pairs]
                    [--seed N] [--jobs N] [--out DIR] [--shrink-rounds N]
  slate-fuzz fuzz-ir [--seed N] [--cases N] [--depth 1..5] [--mode expr|expressions|locals|control-flow|cast-FROM-TO] [--dump|--coverage-json]
  slate-fuzz fuzz-passes [--seed N] [--cases N] [--depth 1..5] [--mode expr|expressions|locals|control-flow|cast-FROM-TO]
                           [--fixtures PATH..] [--mutate N] [--passes P,..|all] [--slot before|after|both] [--inputs N]
                           [--edge-limit N] [--exhaustive-bits N] [--jobs N] [--no-shrink] [--shrink-budget N]
  slate-fuzz mutate FILE.c|FILE.ir [--seed N] [--steps N] [--dump] [COMPILER ARGS..]
  slate-fuzz fuzz-lowering [--seed N] [--cases N] [--depth 1..5] [--mode expr|expressions|locals|control-flow|cast-FROM-TO]
                             [--inputs N] [--pack N] [--jobs N] [--debug-assertions] [--out DIR]
  slate-fuzz fuzz-facts [--seed N] [--cases N] [--depth 1..5] [--mode expr|expressions|locals|control-flow|cast-FROM-TO]
                          [--fixtures PATH..] [--inputs N] [--edge-limit N] [--exhaustive-bits N] [--jobs N]
                          [--no-shrink] [--shrink-budget N]
  slate-fuzz check-facts FILE.c|FILE.ir [--inputs N] [--edge-limit N] [--exhaustive-bits N] [--seed N]
                           [COMPILER ARGS..]
  slate-fuzz passes FILE.c|FILE.ir [--passes P,..|all] [--slot before|after|both]
                      [--pipeline] [--inputs N] [--seed N] [--dump] [--emit-c DIR]
                      [COMPILER ARGS..]
  slate-fuzz rustc-bench FILE.c|DIR.. [--target T] [--check] [--run] [--jobs N] [--pack N]
                           [--debug-assertions] [--out DIR]
  slate-fuzz repro FIXTURE.c
  slate-fuzz validate FILE.c|FILE.ir [COMPILER ARGS..]
  slate-fuzz interp FILE.c|FILE.ir [COMPILER ARGS..]
  slate-fuzz lift FILE.c|FILE.ir [--verify] [COMPILER ARGS..]
  slate-fuzz refine SOURCE.c|.ir TARGET.c|.ir [--inputs N] [--seed N] [--emit-c DIR]
                      [COMPILER ARGS..]";

pub fn workspace() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../..")
}

struct Args {
    flavors: Vec<Flavor>,
    targets: Vec<String>,
    standards: Vec<String>,
    configs: usize,
    max_flags: usize,
    pairs: bool,
    seed: u64,
    jobs: usize,
    shard: Option<(usize, usize)>,
    options: run::Options,
}

fn list(value: &str) -> Vec<String> {
    value
        .split(',')
        .filter(|s| !s.is_empty())
        .map(str::to_owned)
        .collect()
}

fn parse(mut raw: impl Iterator<Item = String>) -> Result<Args, String> {
    let mut args = Args {
        flavors: vec![Flavor::Clang, Flavor::Gcc],
        targets: Vec::new(),
        standards: Vec::new(),
        configs: 20,
        max_flags: 2,
        pairs: false,
        seed: 0,
        jobs: 1,
        shard: None,
        options: run::Options {
            cases: 20,
            checks: 100,
            depth: 3,
            out: workspace().join("target/slate-fuzz"),
            shrink_rounds: 40,
        },
    };
    while let Some(flag) = raw.next() {
        let mut value = || raw.next().ok_or(format!("{flag} needs a value"));
        let number = |text: String| text.parse::<u64>().map_err(|e| format!("{flag}: {e}"));
        match flag.as_str() {
            "--flavor" => {
                args.flavors = list(&value()?)
                    .iter()
                    .map(|name| Flavor::parse(name).ok_or(format!("unknown flavor {name}")))
                    .collect::<Result<_, _>>()?;
            }
            "--target" => args.targets = list(&value()?),
            "--std" => args.standards = list(&value()?),
            "--configs" => args.configs = number(value()?)? as usize,
            "--cases" => args.options.cases = number(value()?)?,
            "--checks" => args.options.checks = number(value()?)? as usize,
            "--depth" => args.options.depth = number(value()?)? as u32,
            "--max-flags" => args.max_flags = number(value()?)? as usize,
            "--shrink-rounds" => args.options.shrink_rounds = number(value()?)? as usize,
            "--pairs" => args.pairs = true,
            "--seed" => args.seed = number(value()?)?,
            "--jobs" => args.jobs = number(value()?)?.max(1) as usize,
            "--out" => args.options.out = PathBuf::from(value()?),
            "--shard" => {
                let text = value()?;
                let (index, count) = text.split_once('/').ok_or("--shard wants I/N")?;
                args.shard = Some((
                    index.parse().map_err(|_| "--shard index")?,
                    count.parse().map_err(|_| "--shard count")?,
                ));
            }
            _ => return Err(format!("unknown argument {flag}\n{USAGE}")),
        }
    }
    Ok(args)
}

fn targets_for(args: &Args, flavor: Flavor) -> Vec<&'static config::Target> {
    TARGETS
        .iter()
        .filter(|target| target.flavors.contains(&flavor))
        .filter(|target| args.targets.is_empty() || args.targets.iter().any(|t| t == target.triple))
        .collect()
}

fn standards_for(args: &Args, flavor: Flavor) -> Vec<String> {
    let all = config::standards(flavor);
    let wanted: Vec<String> = all
        .iter()
        .filter(|std| args.standards.is_empty() || args.standards.iter().any(|s| s == *std))
        .map(|std| (*std).to_owned())
        .collect();
    if wanted.is_empty() {
        all.iter().map(|s| (*s).to_owned()).collect()
    } else {
        wanted
    }
}

fn configs(args: &Args) -> Vec<CaseConfig> {
    let mut g = Rng::with_seed(args.seed);
    let mut out = Vec::new();
    if args.pairs {
        for &flavor in &args.flavors {
            let standards = standards_for(args, flavor);
            for target in targets_for(args, flavor) {
                let flags = config::flags_for(flavor, target);
                let mut sets: Vec<Vec<String>> = vec![Vec::new()];
                for (i, a) in flags.iter().enumerate() {
                    sets.push(vec![(*a).to_owned()]);
                    for b in &flags[i + 1..] {
                        sets.push(vec![(*a).to_owned(), (*b).to_owned()]);
                    }
                }
                for flags in sets {
                    out.push(CaseConfig {
                        flavor,
                        target: target.triple.into(),
                        std: g.pick(&standards).clone(),
                        flags,
                    });
                }
            }
        }
        return out;
    }
    while out.len() < args.configs {
        let flavor = *g.pick(&args.flavors);
        let targets = targets_for(args, flavor);
        if targets.is_empty() {
            continue;
        }
        let target = *g.pick(&targets);
        let mut flags: Vec<&str> = config::flags_for(flavor, target);
        let count = g.usize(0..=args.max_flags.min(flags.len()));
        let mut chosen = Vec::new();
        for _ in 0..count {
            let index = g.usize(0..flags.len());
            chosen.push(flags.swap_remove(index).to_owned());
        }
        out.push(CaseConfig {
            flavor,
            target: target.triple.into(),
            std: g.pick(&standards_for(args, flavor)).clone(),
            flags: chosen,
        });
    }
    out
}

fn fuzz(args: Args, raw: Vec<String>) -> ExitCode {
    if args.jobs > 1 && args.shard.is_none() {
        let Ok(exe) = std::env::current_exe() else {
            return ExitCode::FAILURE;
        };
        let children: Vec<_> = (0..args.jobs)
            .filter_map(|index| {
                Command::new(&exe)
                    .arg("fuzz")
                    .args(&raw)
                    .args(["--shard", &format!("{index}/{}", args.jobs)])
                    .spawn()
                    .ok()
            })
            .collect();
        let mut ok = true;
        for mut child in children {
            ok &= child.wait().is_ok_and(|status| status.success());
        }
        return if ok {
            ExitCode::SUCCESS
        } else {
            ExitCode::FAILURE
        };
    }
    let (shard, shards) = args.shard.unwrap_or((0, 1));
    let started = Instant::now();
    let mut totals = run::Stats::default();
    for (index, config) in configs(&args).into_iter().enumerate() {
        if index % shards != shard {
            continue;
        }
        let begun = Instant::now();
        let seed = args.seed.wrapping_mul(0x9e37_79b9_7f4a_7c15) ^ index as u64;
        let stats = run::fuzz_config(&config, seed, &args.options);
        run::print_stats(&config, &stats, begun);
        totals.checks += stats.checks;
        totals.compared += stats.compared;
        totals.new_findings += stats.new_findings;
        totals.panics += stats.panics;
        for (total, count) in totals.mismatches.iter_mut().zip(stats.mismatches) {
            *total += count;
        }
    }
    let seconds = started.elapsed().as_secs_f64();
    println!(
        "shard {shard}/{shards}: {} checks, {} compared ({:.0}/s), mismatches {:?}, {} new findings, {} panics, {:.1}s",
        totals.checks,
        totals.compared,
        totals.compared as f64 / seconds,
        totals.mismatches,
        totals.new_findings,
        totals.panics,
        seconds
    );
    ExitCode::SUCCESS
}

fn interp(path: &Path, args: &[String]) -> ExitCode {
    let program = match Program::load(path, args) {
        Ok(program) => program,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    let mut interpreter = interp::Interpreter::new(&program.module);
    let diagnostics = io::stdout().is_terminal();
    for function in &program.module.functions {
        let no_parameters = interpreter
            .parameter_types(function)
            .is_ok_and(|parameters| parameters.is_empty());
        if function.body.is_none() || !no_parameters {
            continue;
        }
        match interpreter.run(function, Vec::new()) {
            Err(stop) if diagnostics => {
                println!("@{}: {:?}", function.name, program.diagnostic(stop));
            }
            outcome => println!("@{}: {}", function.name, program.describe(&outcome)),
        }
    }
    ExitCode::SUCCESS
}

fn lift_file(path: &Path, args: &[String]) -> ExitCode {
    let verify = args.iter().any(|arg| arg == "--verify");
    let args: Vec<String> = args
        .iter()
        .filter(|arg| *arg != "--verify")
        .cloned()
        .collect();
    match Program::load(path, &args) {
        Ok(program) if verify => {
            let interpreter = interp::Interpreter::new(&program.module);
            for function in &program.module.functions {
                let no_parameters = interpreter
                    .parameter_types(function)
                    .is_ok_and(|parameters| parameters.is_empty());
                if function.body.is_none() || !no_parameters {
                    continue;
                }
                let verdict = match shrink::load_lifted(&program.module, &function.name, &[]) {
                    Ok(_) => "verified".to_owned(),
                    Err(reason) => reason,
                };
                println!("@{}: {verdict}", function.name);
            }
            ExitCode::SUCCESS
        }
        Ok(program) => {
            print!("{}", lift::lift(&program.module, None));
            ExitCode::SUCCESS
        }
        Err(error) => {
            eprintln!("{error}");
            ExitCode::FAILURE
        }
    }
}

fn refine(source: &Path, target: &Path, raw: Vec<String>) -> ExitCode {
    let mut options = refine::Options::new(2000, 0);
    let mut args = Vec::new();
    let mut emit_c: Option<PathBuf> = None;
    let mut raw = raw.into_iter();
    while let Some(arg) = raw.next() {
        if arg == "--emit-c" {
            let Some(dir) = raw.next() else {
                eprintln!("--emit-c needs a directory");
                return ExitCode::FAILURE;
            };
            emit_c = Some(PathBuf::from(dir));
            continue;
        }
        if arg != "--inputs" && arg != "--seed" {
            args.push(arg);
            continue;
        }
        let Some(value) = raw.next().and_then(|value| value.parse::<u64>().ok()) else {
            eprintln!("{arg} needs a number");
            return ExitCode::FAILURE;
        };
        if arg == "--inputs" {
            options.random = value as usize;
        } else {
            options.seed = value;
        }
    }
    let command = format!(
        "slate-fuzz refine {} {} {}",
        source.display(),
        target.display(),
        args.join(" ")
    );
    let stem = source
        .file_stem()
        .map(|stem| stem.to_string_lossy().into_owned())
        .unwrap_or_default();
    let (source, target) = match (Program::load(source, &args), Program::load(target, &args)) {
        (Ok(source), Ok(target)) => (source, target),
        (Err(error), _) | (_, Err(error)) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    if let Err(error) = slate_fuzz::validate(&source.module) {
        eprintln!("invalid source IR: {error}");
        return ExitCode::FAILURE;
    }
    if let Err(error) = slate_fuzz::validate(&target.module) {
        println!("violation: invalid target IR: {error}");
        return ExitCode::FAILURE;
    }
    let mut refines = true;
    for (name, verdict) in refine::check(&source.module, &target.module, &options) {
        let line = passes::format_verdict(
            &verdict,
            |outcome| source.describe(outcome),
            |outcome| target.describe(outcome),
        );
        if let refine::Verdict::Violation {
            input,
            source: expected,
            ..
        } = verdict
        {
            refines = false;
            if let Some(dir) = &emit_c {
                let result = (|| {
                    if expected.is_err() {
                        return Err("reference outcome is not a value".to_owned());
                    }
                    let (text, lifted) = shrink::load_lifted(&source.module, &name, &input)?;
                    let transformed = passes::apply_pipeline(
                        &lifted.module,
                        &slate_analysis::transform::Passes::default(),
                    );
                    slate_fuzz::validate(&transformed)
                        .map_err(|error| format!("Slate produced invalid IR: {error}"))?;
                    shrink::compare_behavior(&target.module, &transformed, &name, &input)?;
                    if refine::check_pinned(&lifted.module, &transformed, &name, &input)
                        != Some(refine::Judgement::Violation)
                    {
                        return Err("Slate did not reproduce the violation".to_owned());
                    }
                    Ok::<_, String>(format!("// {command}\n// @{name}: {line}\n{text}"))
                })();
                if let Err(error) = std::fs::create_dir_all(dir) {
                    eprintln!("{}: {error}", dir.display());
                } else {
                    match result {
                        Ok(text) => {
                            let path = dir.join(format!("{stem}.{name}.c"));
                            match std::fs::write(&path, text) {
                                Ok(()) => println!("@{name}: wrote verified {}", path.display()),
                                Err(error) => eprintln!("{}: {error}", path.display()),
                            }
                        }
                        Err(reason) => {
                            println!("@{name}: lifted C rejected: {reason}");
                            for (suffix, module) in
                                [("source", &source.module), ("target", &target.module)]
                            {
                                let path = dir.join(format!("{stem}.{name}.{suffix}.ir"));
                                if let Err(error) = std::fs::write(
                                    &path,
                                    module.display(false).with_sequencing(true).to_string(),
                                ) {
                                    eprintln!("{}: {error}", path.display());
                                }
                            }
                        }
                    }
                }
            }
        } else if matches!(verdict, refine::Verdict::Mismatch(_)) {
            refines = false;
        }
        println!("@{name}: {line}");
    }
    if refines {
        ExitCode::SUCCESS
    } else {
        ExitCode::FAILURE
    }
}

fn check_facts(path: &Path, raw: Vec<String>) -> ExitCode {
    let mut options = refine::Options::new(64, 0);
    let mut args = Vec::new();
    let mut raw = raw.into_iter();
    while let Some(arg) = raw.next() {
        match arg.as_str() {
            "--inputs" | "--seed" | "--edge-limit" | "--exhaustive-bits" => {
                let Some(value) = raw.next().and_then(|value| value.parse::<u64>().ok()) else {
                    eprintln!("{arg} needs a number");
                    return ExitCode::FAILURE;
                };
                match arg.as_str() {
                    "--inputs" => options.random = value as usize,
                    "--seed" => options.seed = value,
                    "--edge-limit" => options.edge_limit = value as usize,
                    _ => options.exhaustive_bits = value as u32,
                }
            }
            _ => args.push(arg),
        }
    }
    let program = match Program::load(path, &args) {
        Ok(program) => program,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    if let Err(error) = slate_fuzz::validate(&program.module) {
        eprintln!("invalid source IR: {error}");
        return ExitCode::FAILURE;
    }
    match facts::check_module(&program.module, &program.files, &options) {
        Ok(stats) => {
            println!(
                "ok runs={} inconclusive={} checks[fits={} counted_loops={} range_indices={} mutability={} assigned_once={} branch_init={} single_read={} unreachable_end={}]",
                stats.runs,
                stats.inconclusive,
                stats.fits_always_checked,
                stats.counted_loops_checked,
                stats.range_indices_checked,
                stats.mutability_checked,
                stats.assigned_once_checked,
                stats.branch_init_checked,
                stats.single_read_checked,
                stats.unreachable_end_checked,
            );
            ExitCode::SUCCESS
        }
        Err(violation) => {
            println!("{violation}");
            ExitCode::FAILURE
        }
    }
}

fn check_passes(path: &Path, raw: Vec<String>) -> ExitCode {
    let mut pass_names = "all".to_owned();
    let mut slot_filter = passes::SlotFilter::Both;
    let mut pipeline = false;
    let mut dump = false;
    let mut emit_c: Option<PathBuf> = None;
    let mut options = refine::Options::new(2000, 0);
    let mut args = Vec::new();
    let mut raw = raw.into_iter();
    while let Some(arg) = raw.next() {
        match arg.as_str() {
            "--passes" => {
                let Some(value) = raw.next() else {
                    eprintln!("--passes needs a value");
                    return ExitCode::FAILURE;
                };
                pass_names = value;
            }
            "--slot" => {
                let Some(value) = raw.next() else {
                    eprintln!("--slot needs a value");
                    return ExitCode::FAILURE;
                };
                match passes::SlotFilter::parse(&value) {
                    Ok(filter) => slot_filter = filter,
                    Err(error) => {
                        eprintln!("{error}");
                        return ExitCode::FAILURE;
                    }
                }
            }
            "--pipeline" => pipeline = true,
            "--dump" => dump = true,
            "--emit-c" => {
                let Some(dir) = raw.next() else {
                    eprintln!("--emit-c needs a directory");
                    return ExitCode::FAILURE;
                };
                emit_c = Some(PathBuf::from(dir));
            }
            "--inputs" | "--seed" => {
                let Some(value) = raw.next().and_then(|value| value.parse::<u64>().ok()) else {
                    eprintln!("{arg} needs a number");
                    return ExitCode::FAILURE;
                };
                if arg == "--inputs" {
                    options.random = value as usize;
                } else {
                    options.seed = value;
                }
            }
            _ => args.push(arg),
        }
    }
    let selected = match passes::select_passes(&pass_names) {
        Ok(selected) => selected,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    let program = match Program::load(path, &args) {
        Ok(program) => program,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    if let Err(error) = slate_fuzz::validate(&program.module) {
        eprintln!("invalid source IR: {error}");
        return ExitCode::FAILURE;
    }
    let results = if pipeline {
        passes::check_pipeline(&program.module, &selected, &options, true)
    } else {
        passes::check_each(&program.module, &selected, slot_filter, &options, true)
    };
    let results = match results {
        Ok(results) => results,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    let stem = path
        .file_stem()
        .map(|stem| stem.to_string_lossy().into_owned())
        .unwrap_or_default();
    let mut ok = true;
    let mut prev: Option<slate_ir::Module> = None;
    for step in results {
        let slot = passes::slot_name(step.slot);
        let state = if step.changed { "changed" } else { "unchanged" };
        if let Some(error) = &step.invalid {
            ok = false;
            println!(
                "{} [{slot}] ({state}): invalid target IR: {error}",
                step.pass
            );
            break;
        }
        println!("{} [{slot}] ({state}):", step.pass);
        let lift_source = if pipeline {
            prev.as_ref().unwrap_or(&program.module)
        } else {
            &program.module
        };
        for (name, verdict) in &step.verdicts {
            let line = passes::format_verdict(
                verdict,
                |outcome| program.describe(outcome),
                passes::describe_outcome,
            );
            if let refine::Verdict::Violation {
                input,
                source: expected,
                ..
            } = verdict
            {
                ok = false;
                if let Some(dir) = &emit_c
                    && expected.is_ok()
                {
                    let entry = lift::Entry {
                        function: name.clone(),
                        arguments: input.clone(),
                    };
                    let text = format!(
                        "// pass {} [{slot}] @{name}: {line}\n{}",
                        step.pass,
                        lift::lift(lift_source, Some(&[entry]))
                    );
                    let out = dir.join(format!("{stem}.{}.{slot}.{name}.c", step.pass));
                    match std::fs::create_dir_all(dir).and_then(|()| std::fs::write(&out, text)) {
                        Ok(()) => println!("  @{name}: wrote {}", out.display()),
                        Err(error) => eprintln!("{}: {error}", out.display()),
                    }
                }
            } else if matches!(verdict, refine::Verdict::Mismatch(_)) {
                ok = false;
            }
            println!("  @{name}: {line}");
        }
        if dump {
            println!("{}", step.target.display(false).with_sequencing(true));
        }
        if pipeline {
            prev = Some(step.target);
        }
    }
    if ok {
        ExitCode::SUCCESS
    } else {
        ExitCode::FAILURE
    }
}

fn main() -> ExitCode {
    let handle = std::thread::Builder::new()
        .stack_size(STACK_SIZE)
        .spawn(|| {
            let mut raw = std::env::args().skip(1);
            match raw.next().as_deref() {
                Some("fuzz-ir") => match fuzz_ir::run(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("fuzz-lowering") => match lowering::fuzz(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("fuzz-passes") => match passes::fuzz(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("mutate") => match mutate::run(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("fuzz-facts") => match facts::fuzz(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("check-facts") => match raw.next() {
                    Some(path) => check_facts(Path::new(&path), raw.collect()),
                    None => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                Some("passes") => match raw.next() {
                    Some(path) => check_passes(Path::new(&path), raw.collect()),
                    None => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                Some("fuzz") => {
                    let rest: Vec<String> = raw.collect();
                    let forwarded: Vec<String> = rest.clone();
                    match parse(rest.into_iter()) {
                        Ok(args) => fuzz(args, forwarded),
                        Err(error) => {
                            eprintln!("{error}");
                            ExitCode::FAILURE
                        }
                    }
                }
                Some("validate") => {
                    let Some(path) = raw.next() else {
                        eprintln!("{USAGE}");
                        return ExitCode::FAILURE;
                    };
                    match Program::load(Path::new(&path), &raw.collect::<Vec<_>>()) {
                        Ok(program) => match slate_fuzz::validate(&program.module) {
                            Ok(()) => {
                                println!("valid");
                                ExitCode::SUCCESS
                            }
                            Err(error) => {
                                println!("invalid: {error}");
                                ExitCode::FAILURE
                            }
                        },
                        Err(error) => {
                            eprintln!("{error}");
                            ExitCode::FAILURE
                        }
                    }
                }
                Some("interp") => match raw.next() {
                    Some(path) => interp(Path::new(&path), &raw.collect::<Vec<_>>()),
                    None => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                Some("lift") => match raw.next() {
                    Some(path) => lift_file(Path::new(&path), &raw.collect::<Vec<_>>()),
                    None => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                Some("refine") => match (raw.next(), raw.next()) {
                    (Some(source), Some(target)) => {
                        refine(Path::new(&source), Path::new(&target), raw.collect())
                    }
                    _ => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                Some("rustc-bench") => match rustc::bench(raw) {
                    Ok(()) => ExitCode::SUCCESS,
                    Err(error) => {
                        eprintln!("{error}");
                        ExitCode::FAILURE
                    }
                },
                Some("repro") => match raw.next() {
                    Some(path) => match run::repro(Path::new(&path)) {
                        Ok(()) => ExitCode::SUCCESS,
                        Err(error) => {
                            eprintln!("{error}");
                            ExitCode::FAILURE
                        }
                    },
                    None => {
                        eprintln!("{USAGE}");
                        ExitCode::FAILURE
                    }
                },
                _ => {
                    eprintln!("{USAGE}");
                    ExitCode::FAILURE
                }
            }
        });
    match handle.map(|handle| handle.join()) {
        Ok(Ok(code)) => code,
        _ => ExitCode::FAILURE,
    }
}
