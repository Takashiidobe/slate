use crate::config::CaseConfig;
use crate::expr::{self, Context, Expr, Prelude};
use crate::native;
use crate::slate::{self, Outcome};
use ephyra::source::Source;
use num_bigint::BigInt;
use serde::Serialize;
use std::collections::HashSet;
use std::fmt::Write as _;
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};
use std::time::Instant;

pub struct Options {
    pub cases: u64,
    pub checks: usize,
    pub depth: u32,
    pub out: PathBuf,
    pub shrink_rounds: usize,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize)]
pub enum Category {
    Value,
    Kind,
    SlateRejects,
    UndefinedValue,
}

impl Category {
    fn name(self) -> &'static str {
        match self {
            Self::Value => "value",
            Self::Kind => "kind",
            Self::SlateRejects => "slate-rejects",
            Self::UndefinedValue => "ub-value",
        }
    }
}

#[derive(Default)]
pub struct Stats {
    pub cases: u64,
    pub checks: usize,
    pub dropped: usize,
    pub compared: usize,
    pub mismatches: [usize; 4],
    pub undefined: usize,
    pub new_findings: usize,
    pub panics: usize,
    pub aborted: Option<String>,
}

struct Slate {
    v: Result<BigInt, String>,
    k: Result<BigInt, String>,
    undefined: bool,
}

#[derive(Clone, Serialize)]
struct Native {
    v: u64,
    k: u64,
    undefined: bool,
}

fn lookup(values: &mut slate::Values, index: usize) -> Slate {
    let name = format!("v_{index}");
    let undefined = values.undefined.contains(&name);
    match values.facts.remove(&name) {
        Some(Ok(fact)) => {
            let promoted_signed = fact.signed || fact.width < 32;
            Slate {
                v: Ok(fact.value & BigInt::from(u64::MAX)),
                k: Ok(BigInt::from(
                    fact.size_bytes * 2 + u64::from(promoted_signed),
                )),
                undefined,
            }
        }
        Some(Err(reason)) => Slate {
            v: Err(reason.clone()),
            k: Err(reason),
            undefined,
        },
        None => Slate {
            v: Err("no value".to_owned()),
            k: Err("no value".to_owned()),
            undefined,
        },
    }
}

fn per_check(args: &[String], prelude: &Prelude, checks: &[Expr]) -> Vec<Slate> {
    if checks.is_empty() {
        return Vec::new();
    }
    let source = expr::render_slate(prelude, checks);
    match slate::evaluate(args, &source) {
        Outcome::Errors {
            mut values,
            failing: Some(failing),
            complete: true,
        } if checks.len() > 1 && !failing.is_empty() => (0..checks.len())
            .flat_map(|index| {
                if failing.contains(&index) {
                    per_check(args, prelude, &checks[index..=index])
                } else {
                    vec![lookup(&mut values, index)]
                }
            })
            .collect(),
        Outcome::Errors {
            failing: Some(failing),
            ..
        } if checks.len() > 1 && !failing.is_empty() => {
            let clean: Vec<Expr> = (0..checks.len())
                .filter(|index| !failing.contains(index))
                .map(|index| checks[index].clone())
                .collect();
            let mut clean = per_check(args, prelude, &clean).into_iter();
            (0..checks.len())
                .flat_map(|index| {
                    if failing.contains(&index) {
                        per_check(args, prelude, &checks[index..=index])
                    } else {
                        clean.next().into_iter().collect()
                    }
                })
                .collect()
        }
        Outcome::Errors { .. } if checks.len() > 1 => {
            let (left, right) = checks.split_at(checks.len() / 2);
            let mut out = per_check(args, prelude, left);
            out.extend(per_check(args, prelude, right));
            out
        }
        Outcome::Values(mut values) | Outcome::Errors { mut values, .. } => (0..checks.len())
            .map(|index| lookup(&mut values, index))
            .collect(),
        Outcome::Rejected(reason) if checks.len() <= 1 => checks
            .iter()
            .inspect(|check| {
                if std::env::var_os("SLATE_EPHYRA_DEBUG").is_some() {
                    println!(
                        "  rejected {} | {}",
                        check.text(),
                        reason.lines().next().unwrap_or("")
                    );
                }
            })
            .map(|_| Slate {
                v: Err(reason.clone()),
                k: Err(reason.clone()),
                undefined: false,
            })
            .collect(),
        Outcome::Rejected(_) => {
            let (left, right) = checks.split_at(checks.len() / 2);
            let mut out = per_check(args, prelude, left);
            out.extend(per_check(args, prelude, right));
            out
        }
    }
}

enum Oracle {
    Values(Vec<Option<Native>>),
    Aborted(String),
}

fn oracle(config: &CaseConfig, prelude: &Prelude, checks: &[Expr]) -> Oracle {
    let mut live: Vec<bool> = vec![true; checks.len()];
    for _ in 0..64 {
        let mut source = String::new();
        let prelude_lines = expr::render_prelude(prelude, None, &mut source);
        let mut line_of = Vec::new();
        for (index, check) in checks.iter().enumerate() {
            if live[index] {
                expr::check_line(index, check, &mut source);
                line_of.push((prelude_lines + line_of.len() + 1, index));
            }
        }
        let index_at = |line: usize| {
            line_of
                .binary_search_by_key(&line, |(l, _)| *l)
                .ok()
                .map(|position| line_of[position].1)
        };
        match native::compile(config, &source) {
            Ok(compiled) => {
                let undefined: HashSet<usize> = compiled
                    .undefined_lines
                    .iter()
                    .filter_map(|line| index_at(*line))
                    .collect();
                return Oracle::Values(
                    (0..checks.len())
                        .map(|index| {
                            if !live[index] {
                                return None;
                            }
                            Some(Native {
                                v: *compiled.values.get(&format!("v_{index}"))?,
                                k: *compiled.values.get(&format!("k_{index}"))?,
                                undefined: undefined.contains(&index),
                            })
                        })
                        .collect(),
                );
            }
            Err(failed) => {
                let mut dropped = false;
                for line in &failed.error_lines {
                    if *line <= prelude_lines {
                        return Oracle::Aborted(format!("prelude rejected:\n{}", failed.stderr));
                    }
                    if let Some(index) = index_at(*line) {
                        live[index] = false;
                        dropped = true;
                    }
                }
                if !dropped {
                    return Oracle::Aborted(failed.stderr);
                }
            }
        }
    }
    Oracle::Aborted("native compiler kept failing after dropping checks".to_owned())
}

fn classify(slate: &Slate, native: &Native) -> Option<Category> {
    match &slate.k {
        Ok(k) if *k != BigInt::from(native.k as u32 as i32) => return Some(Category::Kind),
        Ok(_) => {}
        Err(_) if native.undefined => {}
        Err(_) => return Some(Category::SlateRejects),
    }
    match &slate.v {
        Ok(v) if *v == BigInt::from(native.v) => None,
        Ok(_) if native.undefined && slate.undefined => None,
        Ok(_) if native.undefined => Some(Category::UndefinedValue),
        Ok(_) => Some(Category::Value),
        Err(_) if native.undefined => None,
        Err(_) => Some(Category::SlateRejects),
    }
}

fn failing(
    config: &CaseConfig,
    prelude: &Prelude,
    candidates: &[Expr],
    category: Category,
) -> Option<usize> {
    if candidates.is_empty() {
        return None;
    }
    let Oracle::Values(natives) = oracle(config, prelude, candidates) else {
        return None;
    };
    let slates = per_check(&config.slate_args(), prelude, candidates);
    natives.iter().zip(&slates).position(|(native, slate)| {
        native
            .as_ref()
            .is_some_and(|native| classify(slate, native) == Some(category))
    })
}

pub fn fuzz_config(config: &CaseConfig, seed: u64, options: &Options) -> Stats {
    let mut stats = Stats::default();
    let mut source = Source::new(seed, 8);
    let mut prelude = expr::prelude(&mut source, config);
    if let Oracle::Aborted(_) = oracle(config, &prelude, &[]) {
        prelude = Prelude::default();
    }

    let records: Arc<Mutex<Vec<(Expr, Slate)>>> = Arc::default();
    let generator = {
        let config = config.clone();
        let prelude = prelude.clone();
        let (checks, depth) = (options.checks, options.depth);
        move |g: &mut Source| -> Vec<Expr> {
            let context = Context {
                config: &config,
                prelude: &prelude,
            };
            (0..checks).map(|_| context.expr(g, depth)).collect()
        }
    };
    let property = {
        let records = Arc::clone(&records);
        let args = config.slate_args();
        let prelude = prelude.clone();
        move |checks: Vec<Expr>| {
            let slates = per_check(&args, &prelude, &checks);
            if let Ok(mut records) = records.lock() {
                records.extend(checks.into_iter().zip(slates));
            }
        }
    };
    let ephyra_config = ephyra::Config::default()
        .seed(seed)
        .tests(options.cases)
        .name(format!("fold-{seed}"))
        .no_regressions();
    let mut run = ephyra::Run::new(&ephyra_config, generator, property);
    while run.wants_more() {
        let Some(input) = run.draw() else { continue };
        let tested = run.test(&input);
        stats.cases += 1;
        if tested.passed() {
            run.keep(input.value, &tested);
        }
    }
    let report = run.finish();
    if !report.passed() {
        stats.panics += 1;
        write_panic(config, &prelude, &format!("{report}"), options);
    }

    let records = std::mem::take(&mut *records.lock().unwrap_or_else(|e| e.into_inner()));
    let mut seen = HashSet::new();
    let (exprs, slates): (Vec<Expr>, Vec<Slate>) = records
        .into_iter()
        .filter(|(expr, _)| seen.insert(expr.text()))
        .unzip();
    stats.checks = exprs.len();
    let natives = match oracle(config, &prelude, &exprs) {
        Oracle::Values(natives) => natives,
        Oracle::Aborted(reason) => {
            stats.aborted = Some(reason);
            return stats;
        }
    };
    let mut reported = HashSet::new();
    for ((expr, slate), native) in exprs.iter().zip(&slates).zip(&natives) {
        let Some(native) = native else {
            stats.dropped += 1;
            continue;
        };
        stats.compared += 1;
        stats.undefined += usize::from(native.undefined);
        let Some(category) = classify(slate, native) else {
            continue;
        };
        stats.mismatches[category as usize] += 1;
        if std::env::var_os("SLATE_EPHYRA_DEBUG").is_some() {
            println!(
                "  {category:?} {} | slate v={:?} k={:?}",
                expr.text(),
                slate.v,
                slate.k
            );
        }
        if reported.len() < 8 && reported.insert((category, expr.shape())) {
            let finding = shrink(
                config,
                &prelude,
                expr.clone(),
                category,
                options.shrink_rounds,
            );
            if write_finding(&finding, &prelude, expr, options) {
                stats.new_findings += 1;
            }
        }
    }
    stats
}

struct Finding {
    config: CaseConfig,
    expr: Expr,
    category: Category,
    std_sensitive: bool,
    target_sensitive: bool,
}

fn shrink(
    config: &CaseConfig,
    prelude: &Prelude,
    expr: Expr,
    category: Category,
    rounds: usize,
) -> Finding {
    let mut current = expr;
    for _ in 0..rounds {
        let mut candidates = current.shrink();
        candidates.retain(|candidate| candidate.size() <= current.size() && *candidate != current);
        match failing(config, prelude, &candidates, category) {
            Some(index) => current = candidates.swap_remove(index),
            None => break,
        }
    }
    let one = std::slice::from_ref(&current);
    let mut config = config.clone();
    for flag in config.flags.clone() {
        let mut fewer = config.clone();
        fewer.flags.retain(|f| *f != flag);
        if failing(&fewer, prelude, one, category).is_some() {
            config = fewer;
        }
    }
    let mut other_std = config.clone();
    other_std.std = if config.is_msvc() {
        String::new()
    } else {
        "gnu17".into()
    };
    let std_sensitive =
        other_std.std == config.std || failing(&other_std, prelude, one, category).is_none();
    let target_sensitive = crate::config::TARGETS
        .iter()
        .filter(|target| target.flavors.contains(&config.flavor) && target.triple != config.target)
        .any(|target| {
            let mut moved = config.clone();
            moved.target = target.triple.into();
            failing(&moved, prelude, one, category).is_none()
        });
    Finding {
        config,
        expr: current,
        category,
        std_sensitive,
        target_sensitive,
    }
}

fn signature(finding: &Finding) -> String {
    let config = &finding.config;
    format!(
        "{}|{}|{}|{}|{}|{}",
        finding.category.name(),
        config.flavor.name(),
        if finding.target_sensitive {
            config.target.as_str()
        } else {
            "*"
        },
        if finding.std_sensitive {
            config.std.as_str()
        } else {
            "*"
        },
        config.flags.join(" "),
        finding.expr.shape()
    )
}

fn hash(text: &str) -> String {
    let mut h: u64 = 0xcbf2_9ce4_8422_2325;
    for byte in text.bytes() {
        h ^= u64::from(byte);
        h = h.wrapping_mul(0x0100_0000_01b3);
    }
    format!("{h:016x}")
}

fn fixture(
    config: &CaseConfig,
    prelude: &Prelude,
    expr: &Expr,
    native: Option<(u64, u64)>,
    category: Category,
) -> String {
    let mut out = String::new();
    let _ = writeln!(
        out,
        "/* {{ dg-do compile {{ target {} }} }} */",
        config.target
    );
    let mut options = Vec::new();
    if !config.std.is_empty() {
        options.push(if config.is_msvc() {
            config.std.clone()
        } else {
            format!("-std={}", config.std)
        });
    }
    options.extend(config.flags.iter().cloned());
    let _ = writeln!(out, "/* {{ dg-options \"{}\" }} */", options.join(" "));
    let _ = writeln!(out, "/* {{ dg-slate-flavor {} }} */", config.flavor.name());
    let mut enums = Vec::new();
    expr.enums(&mut enums);
    expr::render_prelude(prelude, Some(&enums), &mut out);
    let text = expr.text();
    let Some((v, k)) = native else {
        return out;
    };
    let value = format!("(unsigned long long)({text}) == {v}ull");
    let kind = format!("(int)sizeof({text}) * 2 + (({text}) * 0 - 1 < 0) == {k}");
    if category == Category::UndefinedValue {
        let _ = writeln!(
            out,
            "const unsigned long long folded = (unsigned long long)({text}); /* native: {v} */"
        );
        return out;
    }
    let _ = writeln!(out, "typedef char check_value[{value} ? 1 : -1];");
    let _ = writeln!(out, "typedef char check_kind[{kind} ? 1 : -1];");
    if !config.is_msvc() || !config.std.is_empty() {
        let _ = writeln!(out, "_Static_assert({value}, \"value\");");
        let _ = writeln!(out, "_Static_assert({kind}, \"kind\");");
    }
    out
}

fn native_of(config: &CaseConfig, prelude: &Prelude, expr: &Expr) -> Option<(u64, u64)> {
    match oracle(config, prelude, std::slice::from_ref(expr)) {
        Oracle::Values(values) => values.into_iter().next().flatten().map(|n| (n.v, n.k)),
        Oracle::Aborted(_) => None,
    }
}

fn write_finding(finding: &Finding, prelude: &Prelude, original: &Expr, options: &Options) -> bool {
    let signature = signature(finding);
    let dir = options.out.join("findings").join(hash(&signature));
    let count = dir.join("count");
    if std::fs::create_dir_all(dir.parent().unwrap_or(Path::new("."))).is_err() {
        return false;
    }
    if std::fs::create_dir(&dir).is_err() {
        let seen: u64 = std::fs::read_to_string(&count)
            .ok()
            .and_then(|text| text.trim().parse().ok())
            .unwrap_or(1);
        let _ = std::fs::write(&count, format!("{}\n", seen + 1));
        return false;
    }
    let native = native_of(&finding.config, prelude, &finding.expr);
    let slate = per_check(
        &finding.config.slate_args(),
        prelude,
        std::slice::from_ref(&finding.expr),
    );
    let fixture_text = fixture(
        &finding.config,
        prelude,
        &finding.expr,
        native,
        finding.category,
    );
    let _ = std::fs::write(dir.join("fixture.c"), &fixture_text);
    let _ = std::fs::write(&count, "1\n");
    let show = |value: &Result<BigInt, String>| match value {
        Ok(value) => value.to_string(),
        Err(error) => format!("error: {error}"),
    };
    let summary = serde_json::json!({
        "signature": signature,
        "category": finding.category.name(),
        "config": finding.config,
        "expr": finding.expr.text(),
        "original": original.text(),
        "native": native.map(|(v, k)| serde_json::json!({"v": v.to_string(), "k": k})),
        "slate": slate.first().map(|s| serde_json::json!({"v": show(&s.v), "k": show(&s.k)})),
        "std_sensitive": finding.std_sensitive,
        "target_sensitive": finding.target_sensitive,
    });
    let _ = std::fs::write(
        dir.join("finding.json"),
        serde_json::to_string_pretty(&summary).unwrap_or_default(),
    );
    println!("  new finding {}: {signature}", dir.display());
    true
}

fn write_panic(config: &CaseConfig, prelude: &Prelude, report: &str, options: &Options) {
    let dir = options
        .out
        .join("panics")
        .join(hash(&format!("{config}{report}")));
    if std::fs::create_dir_all(&dir).is_ok() {
        let mut text = format!("config: {config}\n\n");
        expr::render_prelude(prelude, None, &mut text);
        text.push('\n');
        text.push_str(report);
        let _ = std::fs::write(dir.join("report.txt"), text);
        println!("  slate panicked: {}", dir.display());
    }
}

pub fn repro(path: &Path) -> Result<(), String> {
    let text = std::fs::read_to_string(path).map_err(|e| format!("{}: {e}", path.display()))?;
    let config =
        parse_directives(&text).ok_or("missing dg-do target / dg-slate-flavor directives")?;
    println!("config: {config}");
    let (command, _) = config.native_command(&path.display().to_string(), "/dev/null");
    println!(
        "native: {}",
        shlex::try_join(command.iter().map(String::as_str)).unwrap_or_default()
    );
    match native::compile(&config, &text) {
        Ok(_) => println!("native: accepted"),
        Err(failed) => println!("native: rejected\n{}", failed.stderr),
    }
    let mut args = vec!["parse".to_owned(), path.display().to_string()];
    args.extend(config.slate_args());
    let parser = crate::workspace().join("target/test-cache/release/slate-parser");
    println!(
        "slate:  {} {}",
        parser.display(),
        shlex::try_join(args.iter().map(String::as_str)).unwrap_or_default()
    );
    let output = std::process::Command::new(&parser)
        .args(&args)
        .output()
        .map_err(|e| format!("{}: {e}", parser.display()))?;
    if output.status.success() {
        println!("slate:  accepted");
    } else {
        println!(
            "slate:  rejected\n{}",
            String::from_utf8_lossy(&output.stderr)
        );
    }
    Ok(())
}

pub fn parse_directives(text: &str) -> Option<CaseConfig> {
    let mut target = None;
    let mut options = Vec::new();
    let mut flavor = None;
    for line in text.lines() {
        if let Some(rest) = line.split("dg-do compile { target ").nth(1) {
            target = rest.split_whitespace().next().map(str::to_owned);
        } else if let Some(rest) = line.split("dg-options \"").nth(1) {
            options = shlex::split(rest.split('"').next()?)?;
        } else if let Some(rest) = line.split("dg-slate-flavor ").nth(1) {
            flavor = rest
                .split_whitespace()
                .next()
                .and_then(crate::config::Flavor::parse);
        }
    }
    let (mut std, mut flags) = (String::new(), Vec::new());
    for option in options {
        if let Some(value) = option.strip_prefix("-std=") {
            std = value.to_owned();
        } else if option.starts_with("/std:") {
            std = option;
        } else {
            flags.push(option);
        }
    }
    Some(CaseConfig {
        flavor: flavor?,
        target: target?,
        std,
        flags,
    })
}

pub fn print_stats(config: &CaseConfig, stats: &Stats, started: Instant) {
    let [value, kind, rejects, undefined] = stats.mismatches;
    match &stats.aborted {
        Some(reason) => println!(
            "{config}: aborted after {} checks: {}",
            stats.checks,
            reason.lines().take(3).collect::<Vec<_>>().join(" / ")
        ),
        None => println!(
            "{config}: {} cases, {} checks, {} dropped, {} compared ({} UB), mismatches value={value} kind={kind} slate-rejects={rejects} ub-value={undefined}, {} new, {:.1}s",
            stats.cases,
            stats.checks,
            stats.dropped,
            stats.compared,
            stats.undefined,
            stats.new_findings,
            started.elapsed().as_secs_f64()
        ),
    }
}
