use crate::fuzz_ir::{Generator, Mode};
use crate::interp::Outcome;
use crate::refine::{self, Verdict};
use slate_analysis::transform::{PASSES, Pass, Passes, Slot};
use slate_ir::Module;
use std::collections::BTreeMap;
use std::time::Instant;

const DEFAULT_SKIP: &[&str] = &["structure-goto"];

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
    if changed && let Err(error) = slate_ephyra::validate(&target) {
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
        Ok(Some(value)) => format!("return {value}"),
        Ok(None) => "return void".to_owned(),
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
        } => {
            let shown: Vec<String> = input.iter().map(ToString::to_string).collect();
            format!(
                "violation at ({}): source {}, target {}",
                shown.join(", "),
                describe_source(source),
                describe_target(target)
            )
        }
    }
}

pub fn default_fuzz_passes() -> Vec<&'static Pass> {
    PASSES
        .iter()
        .filter(|pass| !DEFAULT_SKIP.contains(&pass.name))
        .collect()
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
            _ => return Err(format!("unknown fuzz-passes option {flag}")),
        }
    }
    if !(1..=5).contains(&depth) || cases == 0 {
        return Err("expected depth 1..5 and positive cases".into());
    }
    let selected = match pass_names {
        Some(names) => select_passes(&names)?,
        None => default_fuzz_passes(),
    };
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
        if let Err(error) = slate_ephyra::validate(&module) {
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
        let mut results = check_each(&module, selected, slot_filter, &options, false)?;
        if slot_filter == SlotFilter::Both {
            results.extend(check_pipeline(&module, selected, &options, false)?);
        }
        for step in results {
            steps += 1;
            let entry = per_pass
                .entry((step.pass, slot_name(step.slot)))
                .or_default();
            if step.changed {
                entry.changed += 1;
            }
            if let Some(error) = &step.invalid {
                return Err(format!(
                    "pass {} [{}] produced invalid IR at seed {current} depth {depth}: {error}\n\
                     replay: slate-ephyra fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump\n\
                     --- target ---\n{}",
                    step.pass,
                    slot_name(step.slot),
                    step.target.display(false)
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
                        return Err(format!(
                            "pass {} [{}] @{name} at seed {current} depth {depth}: {line}\n\
                             replay: slate-ephyra fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump\n\
                             --- target ---\n{}",
                            step.pass,
                            slot_name(step.slot),
                            step.target.display(false)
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

    #[test]
    fn apply_pass_returns_mutated_module_without_modifying_source() {
        let generator = Generator::new();
        let (module, _) = generator.generate(7, 5);
        let before = module.display(false).to_string();
        let selected = default_fuzz_passes();
        assert_eq!(selected.len(), PASSES.len() - DEFAULT_SKIP.len());
        let after = apply_pipeline(&module, &Passes::default());
        assert_eq!(module.display(false).to_string(), before);
        slate_ephyra::validate(&after).unwrap();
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
            !cf_stats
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
