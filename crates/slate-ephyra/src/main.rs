mod config;
mod expr;
mod interp;
mod native;
mod run;
mod slate;

use config::{CaseConfig, Flavor, TARGETS};
use ephyra::source::Source;
use std::path::{Path, PathBuf};
use std::process::{Command, ExitCode};
use std::time::Instant;

const STACK_SIZE: usize = 256 << 20;

const USAGE: &str = "usage:
  slate-ephyra fuzz [--flavor clang,gcc,msvc] [--target T,..] [--std S,..] [--configs N]
                    [--cases N] [--checks N] [--depth N] [--max-flags N] [--pairs]
                    [--seed N] [--jobs N] [--out DIR] [--shrink-rounds N]
  slate-ephyra repro FIXTURE.c
  slate-ephyra interp FILE.c|FILE.ir [COMPILER ARGS..]";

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
            out: workspace().join("target/ephyra"),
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
    let mut g = Source::new(args.seed, 8);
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
        let count = g.int(0..=args.max_flags.min(flags.len()));
        let mut chosen = Vec::new();
        for _ in 0..count {
            let index = g.index(flags.len());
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
    let text = match std::fs::read_to_string(path) {
        Ok(text) => text,
        Err(error) => {
            eprintln!("{}: {error}", path.display());
            return ExitCode::FAILURE;
        }
    };
    let module = if path.extension().is_some_and(|extension| extension == "ir") {
        slate_ir::parse::parse_module(&text)
            .map(|module| (module, None))
            .map_err(|error| error.to_string())
    } else {
        slate::lower(args, path)
    };
    let (module, main_file) = match module {
        Ok(module) => module,
        Err(error) => {
            eprintln!("{error}");
            return ExitCode::FAILURE;
        }
    };
    for function in &module.functions {
        if function.body.is_none() || !interp::takes_no_arguments(function) {
            continue;
        }
        let outcome = match interp::run(&module, function) {
            Ok(Some(value)) => format!("return {value}"),
            Ok(None) => "return void".to_owned(),
            Err(stop) => {
                let line = match &stop {
                    interp::Stop::Ub { at, .. } | interp::Stop::Trap { at } => at
                        .loc
                        .filter(|loc| Some(loc.file.0) == main_file)
                        .and_then(|loc| text.get(..loc.offset))
                        .map(|before| format!(" at line {}", before.matches('\n').count() + 1)),
                    interp::Stop::Unsupported(_) | interp::Stop::OutOfFuel => None,
                };
                format!("{stop}{}", line.unwrap_or_default())
            }
        };
        println!("@{}: {outcome}", function.name);
    }
    ExitCode::SUCCESS
}

fn main() -> ExitCode {
    let handle = std::thread::Builder::new()
        .stack_size(STACK_SIZE)
        .spawn(|| {
            let mut raw = std::env::args().skip(1);
            match raw.next().as_deref() {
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
                Some("interp") => match raw.next() {
                    Some(path) => interp(Path::new(&path), &raw.collect::<Vec<_>>()),
                    None => {
                        eprintln!("{USAGE}");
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
