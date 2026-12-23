use crate::fuzz_ir::{Generator, Mode};
use crate::interp::Outcome;
use crate::mutate;
use crate::program::Program;
use crate::refine::{self, Verdict};
use crate::shrink;
use slate_analysis::transform::{PASSES, Pass, Passes, Slot};
use slate_ir::Module;
use std::collections::BTreeMap;
use std::path::{Path, PathBuf};
use std::time::Instant;

const DEFAULT_SKIP: &[&str] = &[];

#[derive(Default)]
struct PassStats {
    changed: u64,
    checked: u64,
    inconclusive: u64,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SlotFilter {
    Before,
    After,
    Both,
}

impl SlotFilter {
    pub fn parse(text: &str) -> Result<Self, String> {
        match text {
            "before" | "before-macro-keep" => Ok(Self::Before),
            "after" | "after-macro-strip" => Ok(Self::After),
            "both" | "all" => Ok(Self::Both),
            _ => Err(format!(
                "unknown slot `{text}` (expected: before, after, both)"
            )),
        }
    }

    pub fn matches(self, slot: Slot) -> bool {
        matches!(
            (self, slot),
            (Self::Both, _)
                | (Self::Before, Slot::BeforeMacroKeep)
                | (Self::After, Slot::AfterMacroStrip)
        )
    }
}

pub fn slot_name(slot: Slot) -> &'static str {
    match slot {
        Slot::BeforeMacroKeep => "before",
        Slot::AfterMacroStrip => "after",
    }
}

pub fn select_passes(names: &str) -> Result<Vec<&'static Pass>, String> {
    if names == "all" {
        return Ok(PASSES.iter().collect());
    }
    names
        .split(',')
        .filter(|name| !name.is_empty())
        .map(|name| {
            PASSES.iter().find(|pass| pass.name == name).ok_or_else(|| {
                let known: Vec<_> = PASSES.iter().map(|pass| pass.name).collect();
                format!("unknown pass `{name}` (known: all, {})", known.join(", "))
            })
        })
        .collect()
}

pub fn apply_pass(source: &Module, name: &str, slot: Slot) -> Result<Module, String> {
    let passes = Passes::named(name)?;
    let mut target = source.clone();
    passes.run(&mut target, slot);
    Ok(target)
}

#[allow(dead_code)]
pub fn apply_passes(source: &Module, passes: &Passes, slot: Slot) -> Module {
    let mut target = source.clone();
    passes.run(&mut target, slot);
    target
}

#[allow(dead_code)]
pub fn apply_pipeline(source: &Module, passes: &Passes) -> Module {
    let mut target = source.clone();
    passes.run(&mut target, Slot::BeforeMacroKeep);
    target.strip_macro_structure(|_| false);
    passes.run(&mut target, Slot::AfterMacroStrip);
    target
}

pub struct StepResult {
    pub pass: &'static str,
    pub slot: Slot,
    pub changed: bool,
    pub target: Module,
    pub invalid: Option<String>,
    pub verdicts: Vec<(String, Verdict)>,
}

#[allow(clippy::too_many_arguments)]
fn check_step_cached(
    pass: &'static str,
    slot: Slot,
    source: &Module,
    source_text: &str,
    source_cache: Option<&mut refine::CachedModule>,
    target: Module,
    options: &refine::Options,
    refine_unchanged: bool,
) -> (StepResult, String, Option<refine::CachedModule>) {
    let target_text = target.display(false).to_string();
    let changed = source_text != target_text;
    if changed && let Err(error) = slate_fuzz::validate(&target) {
        return (
            StepResult {
                pass,
                slot,
                changed,
                target,
                invalid: Some(error.to_string()),
                verdicts: Vec::new(),
            },
            target_text,
            None,
        );
    }
    let (verdicts, next_cache) = if changed || refine_unchanged {
        let (verdicts, next) = refine::check_cached(source, source_cache, &target, options);
        (verdicts, Some(next))
    } else {
        (Vec::new(), None)
    };
    (
        StepResult {
            pass,
            slot,
            changed,
            target,
            invalid: None,
            verdicts,
        },
        target_text,
        next_cache,
    )
}

pub fn check_each(
    source: &Module,
    selected: &[&'static Pass],
    filter: SlotFilter,
    options: &refine::Options,
    refine_unchanged: bool,
) -> Result<Vec<StepResult>, String> {
    let mut results = Vec::new();
    let source_text = source.display(false).to_string();
    let mut source_cache = refine::CachedModule::default();
    for pass in PASSES {
        if !selected.iter().any(|s| std::ptr::eq(*s, pass)) {
            continue;
        }
        for &slot in pass.slots {
            if !filter.matches(slot) {
                continue;
            }
            let target = apply_pass(source, pass.name, slot)?;
            let (step, _, _) = check_step_cached(
                pass.name,
                slot,
                source,
                &source_text,
                Some(&mut source_cache),
                target,
                options,
                refine_unchanged,
            );
            results.push(step);
        }
    }
    Ok(results)
}

pub fn check_pipeline(
    source: &Module,
    selected: &[&'static Pass],
    options: &refine::Options,
    refine_unchanged: bool,
) -> Result<Vec<StepResult>, String> {
    let mut results = Vec::new();
    let mut current = source.clone();
    let mut current_text = current.display(false).to_string();
    let mut current_cache = refine::CachedModule::default();
    for &slot in &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip] {
        if slot == Slot::AfterMacroStrip {
            current.strip_macro_structure(|_| false);
            current_text = current.display(false).to_string();
            current_cache = refine::CachedModule::default();
        }
        for pass in PASSES {
            if !pass.slots.contains(&slot) || !selected.iter().any(|s| std::ptr::eq(*s, pass)) {
                continue;
            }
            let next = apply_pass(&current, pass.name, slot)?;
            let (step, next_text, next_cache) = check_step_cached(
                pass.name,
                slot,
                &current,
                &current_text,
                Some(&mut current_cache),
                next,
                options,
                refine_unchanged,
            );
            let failed = step.invalid.is_some();
            if step.changed {
                current = step.target.clone();
                current_text = next_text;
                if let Some(cache) = next_cache {
                    current_cache = cache;
                } else {
                    current_cache = refine::CachedModule::default();
                }
            }
            results.push(step);
            if failed {
                return Ok(results);
            }
        }
    }
    Ok(results)
}

pub fn describe_outcome(outcome: &Outcome) -> String {
    match outcome {
        Ok(value) => format!("return {value}"),
        Err(stop) => stop.to_string(),
    }
}

pub fn format_verdict(
    verdict: &Verdict,
    describe_source: impl FnOnce(&Outcome) -> String,
    describe_target: impl FnOnce(&Outcome) -> String,
) -> String {
    match verdict {
        Verdict::Refines {
            inputs,
            inconclusive: 0,
        } => format!("refines ({inputs} inputs)"),
        Verdict::Refines {
            inputs,
            inconclusive,
        } => format!("refines ({inputs} inputs, {inconclusive} inconclusive)"),
        Verdict::Inconclusive(reason) => format!("inconclusive: {reason}"),
        Verdict::Mismatch(reason) => format!("mismatch: {reason}"),
        Verdict::Violation {
            input,
            source,
            target,
            detail,
        } => {
            let shown: Vec<String> = input.iter().map(ToString::to_string).collect();
            if let Some(detail) = detail {
                format!("violation at ({}): {detail}", shown.join(", "))
            } else {
                format!(
                    "violation at ({}): source {}, target {}",
                    shown.join(", "),
                    describe_source(source),
                    describe_target(target)
                )
            }
        }
    }
}

pub fn default_fuzz_passes() -> Vec<&'static Pass> {
    PASSES
        .iter()
        .filter(|pass| !DEFAULT_SKIP.contains(&pass.name))
        .collect()
}

pub(crate) fn collect_fixtures(path: &Path) -> Result<Vec<PathBuf>, String> {
    let mut out = Vec::new();
    collect_fixtures_inner(path, &mut out)?;
    out.sort();
    Ok(out)
}

fn collect_fixtures_inner(path: &Path, out: &mut Vec<PathBuf>) -> Result<(), String> {
    if path.is_file() {
        let name = path.to_string_lossy();
        let is_src = path
            .extension()
            .is_some_and(|ext| ext == "c" || ext == "ir");
        if is_src && !name.ends_with(".tgt.c") && !name.ends_with(".tgt.ir") {
            out.push(path.to_path_buf());
        }
        return Ok(());
    }
    if !path.is_dir() {
        return Err(format!("fixture path not found: {}", path.display()));
    }
    let entries = std::fs::read_dir(path).map_err(|e| format!("{}: {e}", path.display()))?;
    for entry in entries {
        let entry = entry.map_err(|e| format!("{}: {e}", path.display()))?;
        collect_fixtures_inner(&entry.path(), out)?;
    }
    Ok(())
}

pub(crate) fn load_fixture(path: &Path) -> Result<Program, String> {
    let mut args = Vec::new();
    if path.extension().is_some_and(|ext| ext == "c") {
        let source =
            std::fs::read_to_string(path).map_err(|e| format!("{}: {e}", path.display()))?;
        args = source
            .lines()
            .filter_map(|line| line.trim().strip_prefix("// INTERP-ARGS:"))
            .flat_map(str::split_whitespace)
            .map(str::to_owned)
            .collect();
    }
    let program = Program::load(path, &args)?;
    slate_fuzz::validate(&program.module).map_err(|e| format!("invalid source IR: {e}"))?;
    Ok(program)
}

pub fn fuzz(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut seed = 0u64;
    let mut cases = 200u64;
    let mut depth = 5u64;
    let mut pass_names: Option<String> = None;
    let mut inputs = 16usize;
    let mut edge_limit = 32usize;
    let mut exhaustive_bits = 6u32;
    let mut jobs = 8usize;
    let mut slot_filter = SlotFilter::Both;
    let mut mode = Mode::ControlFlow;
    let mut fixture_paths: Vec<PathBuf> = Vec::new();
    let mut shrink_budget = shrink::DEFAULT_BUDGET;
    let mut mutate_steps = 0usize;
    while let Some(flag) = args.next() {
        let mut value = || {
            args.next()
                .ok_or_else(|| format!("{flag} requires a value"))
        };
        let number = |text: String| {
            text.parse::<u64>()
                .map_err(|_| format!("{flag} requires an unsigned integer"))
        };
        match flag.as_str() {
            "--seed" => seed = number(value()?)?,
            "--cases" => cases = number(value()?)?,
            "--depth" => depth = number(value()?)?,
            "--passes" => pass_names = Some(value()?),
            "--slot" => slot_filter = SlotFilter::parse(&value()?)?,
            "--inputs" => inputs = number(value()?)? as usize,
            "--edge-limit" => edge_limit = number(value()?)? as usize,
            "--exhaustive-bits" => exhaustive_bits = number(value()?)? as u32,
            "--jobs" => jobs = number(value()?)?.max(1) as usize,
            "--mode" => mode = Mode::parse(&value()?)?,
            "--fixtures" => fixture_paths.push(PathBuf::from(value()?)),
            "--no-shrink" => shrink_budget = 0,
            "--shrink-budget" => shrink_budget = number(value()?)? as usize,
            "--mutate" => mutate_steps = number(value()?)? as usize,
            _ => return Err(format!("unknown fuzz-passes option {flag}")),
        }
    }
    let selected = match pass_names {
        Some(names) => select_passes(&names)?,
        None => default_fuzz_passes(),
    };
    if !fixture_paths.is_empty() {
        return fuzz_fixtures(
            &fixture_paths,
            seed,
            inputs,
            edge_limit,
            exhaustive_bits,
            slot_filter,
            &selected,
            shrink_budget,
            mutate_steps,
        );
    }
    if !(1..=5).contains(&depth) || cases == 0 {
        return Err("expected depth 1..5 and positive cases".into());
    }
    let workers = jobs.min(cases as usize);
    let stats = if workers <= 1 {
        fuzz_inner(
            mode,
            seed,
            cases,
            depth as u32,
            inputs,
            edge_limit,
            exhaustive_bits,
            slot_filter,
            &selected,
            shrink_budget,
            mutate_steps,
        )?
    } else {
        let started = Instant::now();
        let selected_ref = &selected;
        let base = cases / workers as u64;
        let rem = cases % workers as u64;
        let results: Vec<Result<FuzzStats, String>> = std::thread::scope(|scope| {
            let mut handles = Vec::with_capacity(workers);
            let mut offset = 0u64;
            for i in 0..workers {
                let count = base + u64::from((i as u64) < rem);
                let chunk_seed = seed.wrapping_add(offset);
                offset += count;
                handles.push(
                    std::thread::Builder::new()
                        .stack_size(crate::STACK_SIZE)
                        .spawn_scoped(scope, move || {
                            fuzz_inner(
                                mode,
                                chunk_seed,
                                count,
                                depth as u32,
                                inputs,
                                edge_limit,
                                exhaustive_bits,
                                slot_filter,
                                selected_ref,
                                shrink_budget,
                                mutate_steps,
                            )
                        })
                        .map_err(|e| format!("failed to spawn worker thread: {e}")),
                );
            }
            handles
                .into_iter()
                .map(|handle| {
                    handle?
                        .join()
                        .map_err(|_| "fuzz-passes worker panicked".to_owned())?
                })
                .collect()
        });
        let mut merged = FuzzStats {
            steps: 0,
            rate: 0.0,
            per_pass: BTreeMap::new(),
        };
        for result in results {
            let part = result?;
            merged.steps += part.steps;
            for (key, s) in part.per_pass {
                let entry = merged.per_pass.entry(key).or_default();
                entry.changed += s.changed;
                entry.checked += s.checked;
                entry.inconclusive += s.inconclusive;
            }
        }
        merged.rate = cases as f64 / started.elapsed().as_secs_f64();
        merged
    };
    let summary: Vec<String> = stats
        .per_pass
        .into_iter()
        .filter(|(_, s)| s.changed > 0 || s.inconclusive > 0)
        .map(|((pass, slot), s)| {
            format!(
                "{pass}[{slot}]={}/{}/{}",
                s.changed, s.checked, s.inconclusive
            )
        })
        .collect();
    println!(
        "mode={} seed={seed} cases={cases} jobs={workers} passes={} steps={} violations=0 modules/s={:.1} stats(changed/checked/inconclusive)=[{}]",
        mode.name(),
        selected.len(),
        stats.steps,
        stats.rate,
        summary.join(" ")
    );
    Ok(())
}

struct FuzzStats {
    steps: u64,
    rate: f64,
    per_pass: BTreeMap<(&'static str, &'static str), PassStats>,
}

fn shrink_invalid_pass(
    source: &Module,
    pass: &'static str,
    slot: Slot,
    rule: &str,
    budget: usize,
) -> (Module, Module, usize) {
    let (shrunk, evals) = shrink::shrink(source, budget, |cand| {
        let Ok(target) = apply_pass(cand, pass, slot) else {
            return false;
        };
        slate_fuzz::validate(&target).is_err_and(|err| err.rule == rule)
    });
    let target = apply_pass(&shrunk, pass, slot).unwrap_or_else(|_| shrunk.clone());
    (shrunk, target, evals)
}

fn shrink_verdict_pass(
    source: &Module,
    pass: &'static str,
    slot: Slot,
    fn_name: &str,
    verdict: &Verdict,
    budget: usize,
) -> (Module, Module, usize) {
    let (shrunk, evals) = match verdict {
        Verdict::Violation { input, .. } => shrink::shrink(source, budget, |cand| {
            let Ok(target) = apply_pass(cand, pass, slot) else {
                return false;
            };
            slate_fuzz::validate(&target).is_ok()
                && refine::check_pinned(cand, &target, fn_name, input)
                    == Some(refine::Judgement::Violation)
        }),
        _ => (source.clone(), 0),
    };
    let target = apply_pass(&shrunk, pass, slot).unwrap_or_else(|_| shrunk.clone());
    (shrunk, target, evals)
}

fn verify_lifted_pass(
    source: &Module,
    target: &Module,
    fn_name: &str,
    input: &[crate::interp::Scalar],
    transform: impl FnOnce(&Module) -> Result<Module, String>,
) -> Result<String, String> {
    let (text, program) = shrink::load_lifted(source, fn_name, input)?;
    let transformed = transform(&program.module)?;
    slate_fuzz::validate(&transformed)
        .map_err(|error| format!("replayed pass produced invalid IR: {error}"))?;
    shrink::compare_behavior(target, &transformed, fn_name, input)?;
    if refine::check_pinned(&program.module, &transformed, fn_name, input)
        != Some(refine::Judgement::Violation)
    {
        return Err("the pass violation did not reproduce".to_owned());
    }
    Ok(text)
}

fn format_lifted_section(
    source: &Module,
    target: &Module,
    pass: &str,
    slot: Slot,
    fn_name: &str,
    verdict: &Verdict,
) -> String {
    let Verdict::Violation { input, .. } = verdict else {
        return String::new();
    };
    match verify_lifted_pass(source, target, fn_name, input, |module| {
        apply_pass(module, pass, slot)
    }) {
        Ok(text) => format!("\n--- verified lifted C ---\n{text}"),
        Err(reason) => format!("\n--- lifted C rejected ---\n{reason}\n"),
    }
}

#[allow(clippy::too_many_arguments)]
fn fuzz_fixtures(
    paths: &[PathBuf],
    seed: u64,
    inputs: usize,
    edge_limit: usize,
    exhaustive_bits: u32,
    slot_filter: SlotFilter,
    selected: &[&'static Pass],
    shrink_budget: usize,
    mutate_steps: usize,
) -> Result<(), String> {
    let mut fixtures = Vec::new();
    for path in paths {
        fixtures.extend(collect_fixtures(path)?);
    }
    fixtures.sort();
    fixtures.dedup();
    let started = Instant::now();
    let mut loaded = 0u64;
    let mut skipped = 0u64;
    let mut steps = 0u64;
    let mut per_pass: BTreeMap<(&'static str, &'static str), PassStats> = BTreeMap::new();
    let mut failures = Vec::new();
    for (idx, fixture) in fixtures.iter().enumerate() {
        let program = match load_fixture(fixture) {
            Ok(program) => program,
            Err(_) => {
                skipped += 1;
                continue;
            }
        };
        loaded += 1;
        let case_seed = seed.wrapping_add(idx as u64);
        let module = if mutate_steps > 0 {
            mutate::mutate_module(&program.module, case_seed, mutate_steps).0
        } else {
            program.module.clone()
        };
        let options = refine::Options {
            random: inputs,
            seed: case_seed,
            exhaustive_bits,
            edge_limit,
        };
        let mut results: Vec<(Module, StepResult)> =
            check_each(&module, selected, slot_filter, &options, false)?
                .into_iter()
                .map(|step| (module.clone(), step))
                .collect();
        if slot_filter == SlotFilter::Both {
            let mut prev = module.clone();
            for step in check_pipeline(&module, selected, &options, false)? {
                let src = if step.slot == Slot::AfterMacroStrip {
                    let mut stripped = prev.clone();
                    stripped.strip_macro_structure(|_| false);
                    stripped
                } else {
                    prev.clone()
                };
                if step.changed {
                    prev = step.target.clone();
                }
                results.push((src, step));
            }
        }
        for (step_source, step) in results {
            steps += 1;
            let entry = per_pass
                .entry((step.pass, slot_name(step.slot)))
                .or_default();
            if step.changed {
                entry.changed += 1;
            }
            if let Some(error) = &step.invalid {
                let rule = slate_fuzz::validate(&step.target)
                    .map_err(|v| v.rule)
                    .err()
                    .unwrap_or_default();
                let (shrunk_src, shrunk_tgt, evals) = if shrink_budget > 0 && !rule.is_empty() {
                    shrink_invalid_pass(&step_source, step.pass, step.slot, &rule, shrink_budget)
                } else {
                    (step_source, step.target, 0)
                };
                failures.push(format!(
                    "{}: pass {} [{}] produced invalid target IR: {error} (shrunk in {evals} evals)\n\
                     --- source ---\n{}\n--- target ---\n{}",
                    fixture.display(),
                    step.pass,
                    slot_name(step.slot),
                    shrunk_src.display(false).with_sequencing(true),
                    shrunk_tgt.display(false).with_sequencing(true),
                ));
                continue;
            }
            for (name, verdict) in &step.verdicts {
                match verdict {
                    Verdict::Refines {
                        inputs,
                        inconclusive,
                    } => {
                        if *inconclusive < *inputs {
                            entry.checked += 1;
                        }
                        if *inconclusive > 0 {
                            entry.inconclusive += 1;
                        }
                    }
                    Verdict::Inconclusive(_) => entry.inconclusive += 1,
                    Verdict::Violation { .. } | Verdict::Mismatch(_) => {
                        let line = format_verdict(
                            verdict,
                            |outcome| program.describe(outcome),
                            describe_outcome,
                        );
                        let (shrunk_src, shrunk_tgt, evals) = if shrink_budget > 0 {
                            shrink_verdict_pass(
                                &step_source,
                                step.pass,
                                step.slot,
                                name,
                                verdict,
                                shrink_budget,
                            )
                        } else {
                            (step_source.clone(), step.target.clone(), 0)
                        };
                        let lifted = format_lifted_section(
                            &shrunk_src,
                            &shrunk_tgt,
                            step.pass,
                            step.slot,
                            name,
                            verdict,
                        );
                        failures.push(format!(
                            "{}: pass {} [{}] @{name}: {line} (shrunk in {evals} evals)\n\
                             --- source ---\n{}\n--- target ---\n{}{lifted}",
                            fixture.display(),
                            step.pass,
                            slot_name(step.slot),
                            shrunk_src.display(false).with_sequencing(true),
                            shrunk_tgt.display(false).with_sequencing(true),
                        ));
                    }
                }
            }
        }
    }
    let summary: Vec<String> = per_pass
        .into_iter()
        .filter(|(_, s)| s.changed > 0 || s.inconclusive > 0)
        .map(|((pass, slot), s)| {
            format!(
                "{pass}[{slot}]={}/{}/{}",
                s.changed, s.checked, s.inconclusive
            )
        })
        .collect();
    println!(
        "fixtures={} loaded={loaded} skipped={skipped} passes={} steps={steps} violations={} elapsed={:.2}s stats(changed/checked/inconclusive)=[{}]",
        fixtures.len(),
        selected.len(),
        failures.len(),
        started.elapsed().as_secs_f64(),
        summary.join(" ")
    );
    if !failures.is_empty() {
        return Err(failures.join("\n"));
    }
    Ok(())
}

#[allow(clippy::too_many_arguments)]
fn fuzz_inner(
    mode: Mode,
    seed: u64,
    cases: u64,
    depth: u32,
    inputs: usize,
    edge_limit: usize,
    exhaustive_bits: u32,
    slot_filter: SlotFilter,
    selected: &[&'static Pass],
    shrink_budget: usize,
    mutate_steps: usize,
) -> Result<FuzzStats, String> {
    let generator = Generator::new();
    let mut per_pass: BTreeMap<(&'static str, &'static str), PassStats> = BTreeMap::new();
    let mut steps = 0u64;
    let mode_flag = if mode == Mode::Expr {
        String::new()
    } else {
        format!(" --mode {}", mode.name())
    };
    let started = Instant::now();
    for offset in 0..cases {
        let current = seed.wrapping_add(offset);
        let (module, _) = generator.generate_mode(mode, current, depth);
        let module = if mutate_steps > 0 {
            mutate::mutate_module(
                &module,
                current.wrapping_mul(0x9e37_79b9_7f4a_7c15),
                mutate_steps,
            )
            .0
        } else {
            module
        };
        if let Err(error) = slate_fuzz::validate(&module) {
            return Err(format!(
                "invalid source IR at seed {current} depth {depth}: {error}"
            ));
        }
        let options = refine::Options {
            random: inputs,
            seed: current,
            exhaustive_bits,
            edge_limit,
        };
        let mut results: Vec<(Module, StepResult)> =
            check_each(&module, selected, slot_filter, &options, false)?
                .into_iter()
                .map(|step| (module.clone(), step))
                .collect();
        if slot_filter == SlotFilter::Both {
            let mut prev = module.clone();
            for step in check_pipeline(&module, selected, &options, false)? {
                let src = if step.slot == Slot::AfterMacroStrip {
                    let mut stripped = prev.clone();
                    stripped.strip_macro_structure(|_| false);
                    stripped
                } else {
                    prev.clone()
                };
                if step.changed {
                    prev = step.target.clone();
                }
                results.push((src, step));
            }
        }
        for (step_source, step) in results {
            steps += 1;
            let entry = per_pass
                .entry((step.pass, slot_name(step.slot)))
                .or_default();
            if step.changed {
                entry.changed += 1;
            }
            if let Some(error) = &step.invalid {
                let rule = slate_fuzz::validate(&step.target)
                    .map_err(|v| v.rule)
                    .err()
                    .unwrap_or_default();
                let (shrunk_src, shrunk_tgt, evals) = if shrink_budget > 0 && !rule.is_empty() {
                    shrink_invalid_pass(&step_source, step.pass, step.slot, &rule, shrink_budget)
                } else {
                    (step_source, step.target, 0)
                };
                return Err(format!(
                    "pass {} [{}] produced invalid IR at seed {current} depth {depth}: {error}\n\
                     replay: slate-fuzz fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump\n\
                     shrunk: {evals} evals\n\
                     --- source ---\n{}\n\
                     --- target ---\n{}",
                    step.pass,
                    slot_name(step.slot),
                    shrunk_src.display(false).with_sequencing(true),
                    shrunk_tgt.display(false).with_sequencing(true)
                ));
            }
            for (name, verdict) in &step.verdicts {
                match verdict {
                    Verdict::Refines {
                        inputs,
                        inconclusive,
                    } => {
                        if *inconclusive < *inputs {
                            entry.checked += 1;
                        }
                        if *inconclusive > 0 {
                            entry.inconclusive += 1;
                        }
                    }
                    Verdict::Inconclusive(_) => entry.inconclusive += 1,
                    Verdict::Violation { .. } | Verdict::Mismatch(_) => {
                        let line = format_verdict(verdict, describe_outcome, describe_outcome);
                        let (shrunk_src, shrunk_tgt, evals) = if shrink_budget > 0 {
                            shrink_verdict_pass(
                                &step_source,
                                step.pass,
                                step.slot,
                                name,
                                verdict,
                                shrink_budget,
                            )
                        } else {
                            (step_source, step.target, 0)
                        };
                        let lifted = format_lifted_section(
                            &shrunk_src,
                            &shrunk_tgt,
                            step.pass,
                            step.slot,
                            name,
                            verdict,
                        );
                        return Err(format!(
                            "pass {} [{}] @{name} at seed {current} depth {depth}: {line}\n\
                             replay: slate-fuzz fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump\n\
                             shrunk: {evals} evals\n\
                             --- source ---\n{}\n\
                             --- target ---\n{}{lifted}",
                            step.pass,
                            slot_name(step.slot),
                            shrunk_src.display(false).with_sequencing(true),
                            shrunk_tgt.display(false).with_sequencing(true)
                        ));
                    }
                }
            }
        }
    }
    let rate = cases as f64 / started.elapsed().as_secs_f64();
    Ok(FuzzStats {
        steps,
        rate,
        per_pass,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn seed_change(module: &Module, value: u64) -> Module {
        use slate_ir::{Number, Value, ValueKind, Visitor, walk_body};
        struct Change(u64);
        impl Visitor for Change {
            fn rewrite_value(&mut self, value: &mut Value) {
                if let ValueKind::Constant(Number::Integer(number)) = &mut value.node.value {
                    *number = self.0.into();
                }
            }
        }
        let mut module = module.clone();
        let f = module.functions.iter_mut().find(|f| f.name == "f").unwrap();
        walk_body(f.value.body.as_mut().unwrap(), &mut Change(value));
        module
    }

    #[test]
    fn lifted_pass_verification_requires_same_failure() {
        let path =
            Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures/lift_verify/changed.c");
        let source = Program::load(&path, &[]).unwrap().module;
        let target = seed_change(&source, 2);
        let text = verify_lifted_pass(&source, &target, "f", &[], |module| {
            Ok(seed_change(module, 2))
        })
        .unwrap();
        assert!(text.contains("int32_t f(void)"));
        assert!(
            verify_lifted_pass(&source, &target, "f", &[], |module| Ok(module.clone())).is_err()
        );
        assert!(
            verify_lifted_pass(&source, &target, "f", &[], |module| Ok(seed_change(
                module, 3
            )))
            .is_err()
        );
        assert!(
            verify_lifted_pass(
                &source,
                &target,
                "missing",
                &[],
                |module| Ok(module.clone())
            )
            .is_err()
        );
    }

    #[test]
    fn apply_pass_returns_mutated_module_without_modifying_source() {
        let generator = Generator::new();
        let (module, _) = generator.generate(7, 5);
        let before = module.display(false).to_string();
        let selected = default_fuzz_passes();
        assert_eq!(selected.len(), PASSES.len() - DEFAULT_SKIP.len());
        let after = apply_pipeline(&module, &Passes::default());
        assert_eq!(module.display(false).to_string(), before);
        slate_fuzz::validate(&after).unwrap();
    }

    #[test]
    fn fuzz_passes_finds_no_violations_on_initial_seeds() {
        let selected = default_fuzz_passes();
        let expr_stats = fuzz_inner(
            Mode::Expressions,
            0,
            64,
            5,
            16,
            32,
            6,
            SlotFilter::Both,
            &selected,
            0,
            0,
        )
        .unwrap();
        for pass in ["const-fold", "truth-canonicalize"] {
            assert!(
                expr_stats
                    .per_pass
                    .get(&(pass, "after"))
                    .is_some_and(|s| s.changed > 0 && s.checked > 0),
                "expected {pass} to fire and be checked in expressions mode"
            );
        }
        let local_stats = fuzz_inner(
            Mode::Locals,
            0,
            40,
            5,
            16,
            32,
            6,
            SlotFilter::Both,
            &selected,
            0,
            0,
        )
        .unwrap();
        for pass in [
            "const-fold",
            "truth-canonicalize",
            "inline-temps",
            "temp-copies",
            "dead-temporaries",
            "decl-init",
            "truth-locals",
        ] {
            assert!(
                local_stats
                    .per_pass
                    .get(&(pass, "after"))
                    .is_some_and(|s| s.changed > 0 && s.checked > 0),
                "expected {pass} to fire and be checked in locals mode"
            );
        }
        let cf_stats = fuzz_inner(
            Mode::ControlFlow,
            0,
            40,
            5,
            16,
            32,
            6,
            SlotFilter::Both,
            &selected,
            0,
            0,
        )
        .unwrap();
        for pass in ["do-while-zero", "block-flatten", "labeled-blocks"] {
            for slot in ["before", "after"] {
                assert!(
                    cf_stats
                        .per_pass
                        .get(&(pass, slot))
                        .is_some_and(|s| s.changed > 0 && s.checked > 0),
                    "expected {pass}[{slot}] to fire and be checked in control-flow mode"
                );
            }
        }
        assert!(
            cf_stats
                .per_pass
                .keys()
                .any(|(pass, _)| *pass == "structure-goto")
        );
    }

    #[test]
    fn control_flow_hits_counted_loops_and_range_indices() {
        use slate_analysis::{Program, UnitId, analyze};
        use slate_ir::{BindingId, ReadVisitor, Statement, walk_module_ref};
        use slate_parser::files::Files;

        #[derive(Default)]
        struct Collect {
            loops: Vec<BindingId>,
            lets: Vec<BindingId>,
        }

        impl ReadVisitor for Collect {
            fn statement(&mut self, statement: &Statement) {
                match statement {
                    Statement::For { id, .. } => self.loops.push(*id),
                    Statement::Let(var) => self.lets.push(var.id),
                    _ => {}
                }
            }
        }

        let generator = Generator::new();
        let files = Files::new();
        let mut counted_loops = 0usize;
        let mut range_indices = 0usize;
        for seed in 0..80 {
            let (module, _) = generator.generate_control_flow(seed, 5);
            let mut collect = Collect::default();
            walk_module_ref(&module, &mut collect);
            let program = Program::new([(&module, &files)], |_, _| true, true);
            let facts = analyze(&program);
            let unit = facts.unit(UnitId(0));
            counted_loops += collect
                .loops
                .iter()
                .filter(|id| unit.counted_loop(**id).is_some())
                .count();
            range_indices += collect
                .lets
                .iter()
                .filter(|id| unit.range_index(**id))
                .count();
        }
        assert!(
            counted_loops > 0,
            "expected control-flow generator to produce recognized counted loops"
        );
        assert!(
            range_indices > 0,
            "expected control-flow generator to produce recognized range indices"
        );
    }
}
