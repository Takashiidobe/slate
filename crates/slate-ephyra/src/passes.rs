use crate::fuzz_ir::Generator;
use crate::interp::Outcome;
use crate::refine::{self, Verdict};
use slate_analysis::transform::{PASSES, Pass, Passes, Slot};
use slate_ir::Module;
use std::collections::BTreeMap;
use std::time::Instant;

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

pub fn check_step(
    pass: &'static str,
    slot: Slot,
    source: &Module,
    target: Module,
    options: &refine::Options,
    refine_unchanged: bool,
) -> StepResult {
    let changed = source.display(false).to_string() != target.display(false).to_string();
    if let Err(error) = slate_ephyra::validate(&target) {
        return StepResult {
            pass,
            slot,
            changed,
            target,
            invalid: Some(error.to_string()),
            verdicts: Vec::new(),
        };
    }
    let verdicts = if changed || refine_unchanged {
        refine::check(source, &target, options)
    } else {
        Vec::new()
    };
    StepResult {
        pass,
        slot,
        changed,
        target,
        invalid: None,
        verdicts,
    }
}

pub fn check_each(
    source: &Module,
    selected: &[&'static Pass],
    filter: SlotFilter,
    options: &refine::Options,
    refine_unchanged: bool,
) -> Result<Vec<StepResult>, String> {
    let mut results = Vec::new();
    for pass in PASSES {
        if !selected.iter().any(|s| std::ptr::eq(*s, pass)) {
            continue;
        }
        for &slot in pass.slots {
            if !filter.matches(slot) {
                continue;
            }
            let target = apply_pass(source, pass.name, slot)?;
            results.push(check_step(
                pass.name,
                slot,
                source,
                target,
                options,
                refine_unchanged,
            ));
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
    for &slot in &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip] {
        if slot == Slot::AfterMacroStrip {
            current.strip_macro_structure(|_| false);
        }
        for pass in PASSES {
            if !pass.slots.contains(&slot) || !selected.iter().any(|s| std::ptr::eq(*s, pass)) {
                continue;
            }
            let next = apply_pass(&current, pass.name, slot)?;
            let step = check_step(pass.name, slot, &current, next, options, refine_unchanged);
            let failed = step.invalid.is_some();
            current = step.target.clone();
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

pub fn fuzz(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut seed = 0u64;
    let mut cases = 200u64;
    let mut depth = 5u64;
    let mut pass_names = "all".to_owned();
    let mut inputs = 64usize;
    let mut slot_filter = SlotFilter::Both;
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
            "--passes" => pass_names = value()?,
            "--slot" => slot_filter = SlotFilter::parse(&value()?)?,
            "--inputs" => inputs = number(value()?)? as usize,
            _ => return Err(format!("unknown fuzz-passes option {flag}")),
        }
    }
    if !(1..=5).contains(&depth) || cases == 0 {
        return Err("expected depth 1..5 and positive cases".into());
    }
    let selected = select_passes(&pass_names)?;
    let generator = Generator::new();
    let mut changed_counts: BTreeMap<(&'static str, &'static str), u64> = BTreeMap::new();
    let mut checked = 0u64;
    let started = Instant::now();
    for offset in 0..cases {
        let current = seed.wrapping_add(offset);
        let (module, _) = generator.generate(current, depth as u32);
        if let Err(error) = slate_ephyra::validate(&module) {
            return Err(format!(
                "invalid source IR at seed {current} depth {depth}: {error}"
            ));
        }
        let options = refine::Options {
            random: inputs,
            seed: current,
        };
        let mut steps = check_each(&module, &selected, slot_filter, &options, false)?;
        if slot_filter == SlotFilter::Both {
            steps.extend(check_pipeline(&module, &selected, &options, false)?);
        }
        for step in steps {
            checked += 1;
            if step.changed {
                *changed_counts
                    .entry((step.pass, slot_name(step.slot)))
                    .or_default() += 1;
            }
            if let Some(error) = &step.invalid {
                return Err(format!(
                    "pass {} [{}] produced invalid IR at seed {current} depth {depth}: {error}\n\
                     replay: slate-ephyra fuzz-ir --seed {current} --depth {depth} --dump\n\
                     --- target ---\n{}",
                    step.pass,
                    slot_name(step.slot),
                    step.target.display(false)
                ));
            }
            for (name, verdict) in &step.verdicts {
                if matches!(verdict, Verdict::Violation { .. } | Verdict::Mismatch(_)) {
                    let line = format_verdict(verdict, describe_outcome, describe_outcome);
                    return Err(format!(
                        "pass {} [{}] @{name} at seed {current} depth {depth}: {line}\n\
                         replay: slate-ephyra fuzz-ir --seed {current} --depth {depth} --dump\n\
                         --- target ---\n{}",
                        step.pass,
                        slot_name(step.slot),
                        step.target.display(false)
                    ));
                }
            }
        }
    }
    let rate = cases as f64 / started.elapsed().as_secs_f64();
    let changed: Vec<String> = changed_counts
        .into_iter()
        .map(|((pass, slot), count)| format!("{pass}[{slot}]={count}"))
        .collect();
    println!(
        "seed={seed} cases={cases} steps={checked} violations=0 modules/s={rate:.1} changed=[{}]",
        changed.join(" ")
    );
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn apply_pass_returns_mutated_module_without_modifying_source() {
        let generator = Generator::new();
        let (module, _) = generator.generate(7, 5);
        let before = module.display(false).to_string();
        let selected = select_passes("all").unwrap();
        let after = apply_pipeline(&module, &Passes::default());
        assert_eq!(module.display(false).to_string(), before);
        slate_ephyra::validate(&after).unwrap();
        assert!(!selected.is_empty());
    }

    #[test]
    fn fuzz_passes_finds_no_violations_on_initial_seeds() {
        fuzz(
            [
                "--seed", "0", "--cases", "32", "--depth", "4", "--inputs", "16",
            ]
            .into_iter()
            .map(str::to_owned),
        )
        .unwrap();
    }
}
