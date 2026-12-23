use crate::fuzz_ir::{Generator, Mode};
use crate::interp::{Int, IntType, Interpreter, Observer, Scalar, Stop};
use crate::refine;
use crate::shrink;
use num_bigint::BigInt;
use slate_analysis::{
    BindingMutability, CountedLoop, Program, UnitId, analyze, single_read_initializers,
};
use slate_ir::ast::NodeId;
use slate_ir::{
    BindingId, ConversionKind, ConversionSema, Fits, Module, ReadVisitor, Statement,
    walk_module_ref,
};
use slate_parser::files::Files;
use std::collections::{HashMap, HashSet};
use std::fmt;
use std::time::Instant;

#[derive(Debug, Clone, Default)]
pub struct FactStats {
    pub cases: u64,
    pub runs: u64,
    pub inconclusive: u64,
    pub fits_always_checked: u64,
    pub counted_loops_checked: u64,
    pub range_indices_checked: u64,
    pub mutability_checked: u64,
    pub assigned_once_checked: u64,
    pub branch_init_checked: u64,
    pub single_read_checked: u64,
    pub unreachable_end_checked: u64,
}

impl FactStats {
    fn merge(&mut self, other: &Self) {
        self.cases += other.cases;
        self.runs += other.runs;
        self.inconclusive += other.inconclusive;
        self.fits_always_checked += other.fits_always_checked;
        self.counted_loops_checked += other.counted_loops_checked;
        self.range_indices_checked += other.range_indices_checked;
        self.mutability_checked += other.mutability_checked;
        self.assigned_once_checked += other.assigned_once_checked;
        self.branch_init_checked += other.branch_init_checked;
        self.single_read_checked += other.single_read_checked;
        self.unreachable_end_checked += other.unreachable_end_checked;
    }
}

#[derive(Debug, Clone)]
pub struct FactViolation {
    pub fact: &'static str,
    pub function: String,
    pub detail: String,
    pub input: Vec<Scalar>,
}

impl fmt::Display for FactViolation {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let args: Vec<String> = self.input.iter().map(ToString::to_string).collect();
        write!(
            f,
            "fact `{}` violated in @{} at ({}): {}",
            self.fact,
            self.function,
            args.join(", "),
            self.detail
        )
    }
}

struct LoopFact {
    index: BindingId,
    end_node: NodeId,
    inclusive: bool,
}

struct LoopFrame {
    start: Option<BigInt>,
    end: Option<BigInt>,
    iters: BigInt,
}

struct FactPlan {
    counted_loops: HashMap<BindingId, LoopFact>,
    end_to_loop: HashMap<NodeId, BindingId>,
    range_index_owners: HashMap<BindingId, Vec<BindingId>>,
    immutable: HashMap<BindingId, bool /* exposed */>,
    assigned_once: HashSet<BindingId>,
    params: HashSet<BindingId>,
    branch_init: HashMap<BindingId, BindingMutability>,
    single_read: HashSet<BindingId>,
    unreachable_end: HashSet<BindingId>,
}

#[derive(Default)]
struct CollectIds {
    loops: Vec<BindingId>,
    bindings: Vec<BindingId>,
    params: HashSet<BindingId>,
    functions: Vec<BindingId>,
}

impl ReadVisitor for CollectIds {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::For { id, .. } => self.loops.push(*id),
            Statement::Let(var) => self.bindings.push(var.id),
            Statement::Temporary { id, .. } => self.bindings.push(*id),
            _ => {}
        }
    }

    fn function(&mut self, function: &slate_ir::Function, _: &[slate_ir::BlockCapture]) {
        self.functions.push(function.id);
        if let slate_ir::Parameters::Prototype { fixed, .. } = &function.parameters {
            for p in fixed {
                self.bindings.push(p.value.id);
                self.params.insert(p.value.id);
            }
        }
    }
}

impl FactPlan {
    fn build(module: &Module, files: &Files) -> Self {
        let mut collect = CollectIds::default();
        walk_module_ref(module, &mut collect);
        let program = Program::new([(module, files)], |_, _| true, true);
        let facts = analyze(&program);
        let unit = facts.unit(UnitId(0));

        let mut counted_loops = HashMap::new();
        let mut end_to_loop = HashMap::new();
        let mut range_index_owners: HashMap<BindingId, Vec<BindingId>> = HashMap::new();
        for loop_id in collect.loops {
            if let Some(CountedLoop {
                index,
                end,
                inclusive,
                ..
            }) = unit.counted_loop(loop_id)
            {
                let fact = LoopFact {
                    index: *index,
                    end_node: end.node.id,
                    inclusive: *inclusive,
                };
                end_to_loop.insert(fact.end_node, loop_id);
                if unit.range_index(*index) {
                    range_index_owners.entry(*index).or_default().push(loop_id);
                }
                counted_loops.insert(loop_id, fact);
            }
        }

        let mut immutable = HashMap::new();
        let mut assigned_once = HashSet::new();
        let mut branch_init = HashMap::new();
        let mut unreachable_end = HashSet::new();
        for binding in collect.bindings {
            if let Some(bf) = unit.binding(binding) {
                if let Some(m) = &bf.mutability
                    && !m.required
                {
                    immutable.insert(binding, m.exposed);
                }
                if bf.assigned_once {
                    assigned_once.insert(binding);
                }
                if let Some(m) = &bf.branch_init {
                    branch_init.insert(binding, m.clone());
                }
            }
        }
        for func_id in collect.functions {
            if unit.binding(func_id).is_some_and(|bf| bf.unreachable_end) {
                unreachable_end.insert(func_id);
            }
        }
        let mut single_read = HashSet::new();
        for func in &module.functions {
            if let Some(body) = &func.value.body {
                single_read.extend(single_read_initializers(body));
            }
        }

        Self {
            counted_loops,
            end_to_loop,
            range_index_owners,
            immutable,
            assigned_once,
            params: collect.params,
            branch_init,
            single_read,
            unreachable_end,
        }
    }
}

struct SavedFrame {
    binding_ints: HashMap<BindingId, BigInt>,
    assigned_write_site: HashMap<BindingId, Option<NodeId>>,
    branch_writes: HashMap<BindingId, u32>,
}

struct FactObserver<'a> {
    plan: &'a FactPlan,
    stats: &'a mut FactStats,
    function: &'a str,
    input: &'a [Scalar],
    violation: Option<FactViolation>,
    active_loops: Vec<BindingId>,
    cond_loop: Vec<BindingId>,
    loop_frames: HashMap<BindingId, Vec<LoopFrame>>,
    binding_ints: HashMap<BindingId, BigInt>,
    assigned_write_site: HashMap<BindingId, Option<NodeId>>,
    branch_writes: HashMap<BindingId, u32>,
    call_stack: Vec<SavedFrame>,
}

impl<'a> FactObserver<'a> {
    fn new(
        plan: &'a FactPlan,
        stats: &'a mut FactStats,
        function: &'a str,
        input: &'a [Scalar],
    ) -> Self {
        Self {
            plan,
            stats,
            function,
            input,
            violation: None,
            active_loops: Vec::new(),
            cond_loop: Vec::new(),
            loop_frames: HashMap::new(),
            binding_ints: HashMap::new(),
            assigned_write_site: HashMap::new(),
            branch_writes: HashMap::new(),
            call_stack: Vec::new(),
        }
    }

    fn fail(&mut self, fact: &'static str, detail: String) {
        if self.violation.is_none() {
            self.violation = Some(FactViolation {
                fact,
                function: self.function.to_owned(),
                detail,
                input: self.input.to_vec(),
            });
        }
    }

    fn check_range_index(&mut self, id: BindingId, op: &str) {
        if let Some(owners) = self.plan.range_index_owners.get(&id) {
            self.stats.range_indices_checked += 1;
            if !owners.iter().any(|owner| self.active_loops.contains(owner)) {
                self.fail(
                    "range_index",
                    format!("binding %{id:?} {op} outside owning counted loops {owners:?}"),
                );
            }
        }
    }
}

impl Observer for FactObserver<'_> {
    fn on_convert(
        &mut self,
        node: NodeId,
        kind: ConversionKind,
        semantics: ConversionSema,
        value: &Int,
        to: IntType,
    ) {
        if matches!(semantics, ConversionSema::Fits(Fits::Always)) {
            self.stats.fits_always_checked += 1;
            if !to.fits(&value.value) {
                self.fail(
                    "Fits::Always",
                    format!(
                        "node {} ({kind}) promised Fits::Always into {to:?}, got {value}",
                        node.0
                    ),
                );
            }
        }
    }

    fn on_value_int(&mut self, node: NodeId, value: &Int) {
        if let Some(&loop_id) = self.cond_loop.last()
            && self.plan.end_to_loop.get(&node) == Some(&loop_id)
            && let Some(frames) = self.loop_frames.get_mut(&loop_id)
            && let Some(frame) = frames.last_mut()
        {
            match &frame.end {
                None => frame.end = Some(value.value.clone()),
                Some(prev) if *prev != value.value => {
                    let prev = prev.clone();
                    self.fail(
                        "counted_loop.end_invariant",
                        format!(
                            "loop %{loop_id:?} end changed from {prev} to {}",
                            value.value
                        ),
                    );
                }
                Some(_) => {}
            }
        }
    }

    fn on_loop_scope_enter(&mut self, id: BindingId) {
        self.active_loops.push(id);
    }

    fn on_loop_enter(&mut self, id: BindingId) {
        if let Some(fact) = self.plan.counted_loops.get(&id) {
            let start = self.binding_ints.get(&fact.index).cloned();
            self.loop_frames.entry(id).or_default().push(LoopFrame {
                start,
                end: None,
                iters: BigInt::from(0),
            });
        }
    }

    fn on_loop_cond_begin(&mut self, id: BindingId) {
        self.cond_loop.push(id);
    }

    fn on_loop_cond_end(&mut self, id: BindingId) {
        if self.cond_loop.last() == Some(&id) {
            self.cond_loop.pop();
        }
    }

    fn on_loop_iter(&mut self, id: BindingId) {
        let Some(fact) = self.plan.counted_loops.get(&id) else {
            return;
        };
        let Some(frame) = self.loop_frames.get_mut(&id).and_then(|v| v.last_mut()) else {
            return;
        };
        self.stats.counted_loops_checked += 1;
        let current = self.binding_ints.get(&fact.index).cloned();
        let expected = frame.start.as_ref().map(|s| s + &frame.iters);
        let end = frame.end.clone();
        let inclusive = fact.inclusive;
        let index_id = fact.index;
        let iters = frame.iters.clone();
        frame.iters += 1;
        if let (Some(cur), Some(exp)) = (&current, &expected)
            && cur != exp
        {
            self.fail(
                "counted_loop.index",
                format!(
                    "loop %{id:?} index %{index_id:?} was {cur} on iter {iters}, expected {exp}"
                ),
            );
            return;
        }
        if let (Some(cur), Some(end)) = (&current, &end) {
            let in_range = if inclusive { cur <= end } else { cur < end };
            if !in_range {
                self.fail(
                    "counted_loop.bound",
                    format!(
                        "loop %{id:?} entered iter {iters} with index %{index_id:?}={cur} outside end={end} (inclusive={inclusive})"
                    ),
                );
            }
        }
    }

    fn on_loop_exit(&mut self, id: BindingId, normal: bool) {
        if let Some(pos) = self.active_loops.iter().rposition(|&x| x == id) {
            self.active_loops.remove(pos);
        }
        if let Some(frames) = self.loop_frames.get_mut(&id)
            && let Some(frame) = frames.pop()
            && normal
            && let Some(fact) = self.plan.counted_loops.get(&id)
            && let (Some(start), Some(end)) = (&frame.start, &frame.end)
        {
            self.stats.counted_loops_checked += 1;
            let raw = if fact.inclusive {
                end - start + 1
            } else {
                end - start
            };
            let expected = if raw < BigInt::from(0) {
                BigInt::from(0)
            } else {
                raw
            };
            if frame.iters != expected {
                self.fail(
                    "counted_loop.trip_count",
                    format!(
                        "loop %{id:?} exited normally after {} iters, expected {expected} (start={start}, end={end}, inclusive={})",
                        frame.iters, fact.inclusive
                    ),
                );
                return;
            }
            let expected_index = start + &expected;
            if let Some(cur) = self.binding_ints.get(&fact.index)
                && *cur != expected_index
            {
                let cur = cur.clone();
                let index_id = fact.index;
                self.fail(
                    "counted_loop.exit_index",
                    format!(
                        "loop %{id:?} exited normally with index %{index_id:?}={cur}, expected {expected_index}"
                    ),
                );
            }
        }
    }

    fn on_binding_init(&mut self, id: BindingId, value: Option<&Scalar>) {
        match value {
            Some(Scalar::Int(int)) => {
                self.binding_ints.insert(id, int.value.clone());
            }
            _ => {
                self.binding_ints.remove(&id);
            }
        }
        if self.plan.assigned_once.contains(&id) {
            self.stats.assigned_once_checked += 1;
            if value.is_some() && !self.plan.params.contains(&id) {
                self.assigned_write_site.insert(id, None);
            } else {
                self.assigned_write_site.remove(&id);
            }
        }
        if self.plan.branch_init.contains_key(&id) {
            self.stats.branch_init_checked += 1;
            self.branch_writes.insert(id, 0);
        }
        if self.plan.immutable.contains_key(&id) {
            self.stats.mutability_checked += 1;
        }
        if self.plan.single_read.contains(&id) {
            self.stats.single_read_checked += 1;
        }
    }

    fn on_binding_read(&mut self, id: BindingId, value: Option<&Scalar>) {
        if let Some(Scalar::Int(int)) = value {
            self.binding_ints.insert(id, int.value.clone());
        }
        self.check_range_index(id, "read");
    }

    fn on_binding_write(&mut self, id: BindingId, site: NodeId, value: Option<&Scalar>) {
        match value {
            Some(Scalar::Int(int)) => {
                self.binding_ints.insert(id, int.value.clone());
            }
            _ => {
                self.binding_ints.remove(&id);
            }
        }
        self.check_range_index(id, "written");
        if self.plan.immutable.contains_key(&id) {
            self.stats.mutability_checked += 1;
            self.fail(
                "mutability",
                format!("immutable binding %{id:?} was written after initialization"),
            );
        }
        if self.plan.assigned_once.contains(&id) {
            self.stats.assigned_once_checked += 1;
            match self.assigned_write_site.get(&id).copied() {
                None => {
                    self.assigned_write_site.insert(id, Some(site));
                }
                Some(Some(prev)) if prev == site => {}
                Some(None) => {
                    self.fail(
                        "assigned_once",
                        format!(
                            "assigned_once binding %{id:?} was initialized and then written at node {}",
                            site.0
                        ),
                    );
                }
                Some(Some(prev)) => {
                    self.fail(
                        "assigned_once",
                        format!(
                            "assigned_once binding %{id:?} was written at two sites (nodes {} and {})",
                            prev.0, site.0
                        ),
                    );
                }
            }
        }
        if let Some(m) = self.plan.branch_init.get(&id) {
            self.stats.branch_init_checked += 1;
            let count = self.branch_writes.entry(id).or_insert(0);
            *count += 1;
            if !m.required && *count > 1 {
                let c = *count;
                self.fail(
                    "branch_init",
                    format!("immutable branch_init binding %{id:?} was written {c} times in one lifetime"),
                );
            }
        }
        if self.plan.single_read.contains(&id) {
            self.stats.single_read_checked += 1;
            self.fail(
                "single_read_initializers",
                format!(
                    "single_read_initializers binding %{id:?} was written after initialization"
                ),
            );
        }
    }

    fn on_binding_addr_taken(&mut self, id: BindingId) {
        if let Some(&exposed) = self.plan.immutable.get(&id) {
            self.stats.mutability_checked += 1;
            if !exposed {
                self.fail(
                    "mutability.exposed",
                    format!("non-exposed binding %{id:?} had its address taken"),
                );
            }
        }
        if self.plan.assigned_once.contains(&id) {
            self.stats.assigned_once_checked += 1;
            self.fail(
                "assigned_once",
                format!("assigned_once binding %{id:?} had its address taken"),
            );
        }
        if self.plan.single_read.contains(&id) {
            self.stats.single_read_checked += 1;
            self.fail(
                "single_read_initializers",
                format!("single_read_initializers binding %{id:?} had its address taken"),
            );
        }
    }

    fn on_call_enter(&mut self) {
        self.call_stack.push(SavedFrame {
            binding_ints: std::mem::take(&mut self.binding_ints),
            assigned_write_site: std::mem::take(&mut self.assigned_write_site),
            branch_writes: std::mem::take(&mut self.branch_writes),
        });
    }

    fn on_call_exit(&mut self) {
        if let Some(frame) = self.call_stack.pop() {
            self.binding_ints = frame.binding_ints;
            self.assigned_write_site = frame.assigned_write_site;
            self.branch_writes = frame.branch_writes;
        }
    }

    fn on_fallthrough(&mut self, function: BindingId) {
        if self.plan.unreachable_end.contains(&function) {
            self.stats.unreachable_end_checked += 1;
            self.fail(
                "unreachable_end",
                format!("function %{function:?} marked unreachable_end fell through"),
            );
        }
    }
}

pub fn check_module(
    module: &Module,
    files: &Files,
    options: &refine::Options,
) -> Result<FactStats, FactViolation> {
    let plan = FactPlan::build(module, files);
    let mut stats = FactStats {
        cases: 1,
        ..FactStats::default()
    };
    let mut interpreter = Interpreter::new(module);
    for function in &module.functions {
        let function = &function.value;
        if function.body.is_none() {
            continue;
        }
        if plan.unreachable_end.contains(&function.id) {
            stats.unreachable_end_checked += 1;
        }
        let parameters = match interpreter.parameter_types(function) {
            Ok(params) => params,
            Err(_) => {
                stats.inconclusive += 1;
                continue;
            }
        };
        let inputs = refine::inputs(&parameters, options);
        for input in inputs {
            stats.runs += 1;
            let mut observer = FactObserver::new(&plan, &mut stats, &function.name, &input);
            let outcome = interpreter.run_observed(function, input.clone(), &mut observer);
            if let Some(violation) = observer.violation {
                return Err(violation);
            }
            if matches!(outcome, Err(Stop::Unsupported(_) | Stop::OutOfFuel)) {
                stats.inconclusive += 1;
            }
        }
    }
    Ok(stats)
}

fn pinned_fact(
    module: &Module,
    files: &Files,
    fact: &'static str,
    function_name: &str,
    input: &[Scalar],
) -> Option<FactViolation> {
    let function = module
        .functions
        .iter()
        .map(|f| &f.value)
        .find(|f| f.name == function_name && f.body.is_some())?;
    let plan = FactPlan::build(module, files);
    let mut stats = FactStats::default();
    let mut interpreter = Interpreter::new(module);
    let mut observer = FactObserver::new(&plan, &mut stats, &function.name, input);
    let _ = interpreter.run_observed(function, input.to_vec(), &mut observer);
    observer.violation.filter(|v| v.fact == fact)
}

fn check_pinned_fact(
    module: &Module,
    files: &Files,
    fact: &'static str,
    function_name: &str,
    input: &[Scalar],
) -> bool {
    pinned_fact(module, files, fact, function_name, input).is_some()
}

fn format_verified_lift(module: &Module, files: &Files, violation: &FactViolation) -> String {
    let checked = (|| {
        let original = pinned_fact(
            module,
            files,
            violation.fact,
            &violation.function,
            &violation.input,
        )
        .ok_or_else(|| "the original fact violation no longer reproduces".to_owned())?;
        let (text, program) = shrink::load_lifted(module, &violation.function, &violation.input)?;
        let replay = pinned_fact(
            &program.module,
            &program.files,
            violation.fact,
            &violation.function,
            &violation.input,
        )
        .ok_or_else(|| "the fact violation did not reproduce".to_owned())?;
        if original.detail != replay.detail {
            return Err(format!(
                "fact details changed: {} vs {}",
                original.detail, replay.detail
            ));
        }
        Ok::<_, String>(text)
    })();
    match checked {
        Ok(text) => format!("\n--- verified lifted C ---\n{text}"),
        Err(reason) => format!("\n--- lifted C rejected ---\n{reason}\n"),
    }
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
    shrink_budget: usize,
) -> Result<FactStats, String> {
    let generator = Generator::new();
    let files = Files::new();
    let mut total = FactStats::default();
    let mode_flag = if mode == Mode::Expr {
        String::new()
    } else {
        format!(" --mode {}", mode.name())
    };
    for offset in 0..cases {
        let current = seed.wrapping_add(offset);
        let (module, _) = generator.generate_mode(mode, current, depth);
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
        match check_module(&module, &files, &options) {
            Ok(stats) => total.merge(&stats),
            Err(violation) => {
                let (shrunk, evals) = if shrink_budget > 0 {
                    shrink::shrink(&module, shrink_budget, |cand| {
                        check_pinned_fact(
                            cand,
                            &files,
                            violation.fact,
                            &violation.function,
                            &violation.input,
                        )
                    })
                } else {
                    (module, 0)
                };
                let lifted = format_verified_lift(&shrunk, &files, &violation);
                return Err(format!(
                    "{violation} at seed {current} depth {depth}\n\
                     replay: slate-fuzz fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump\n\
                     shrunk: {evals} evals\n\
                     --- IR ---\n{}{lifted}",
                    shrunk.display(false).with_sequencing(true)
                ));
            }
        }
    }
    Ok(total)
}

pub fn fuzz(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut seed = 0u64;
    let mut cases = 1000u64;
    let mut depth = 5u64;
    let mut inputs = 16usize;
    let mut edge_limit = 32usize;
    let mut exhaustive_bits = 6u32;
    let mut jobs = 8usize;
    let mut mode = Mode::ControlFlow;
    let mut fixture_paths: Vec<std::path::PathBuf> = Vec::new();
    let mut shrink_budget = shrink::DEFAULT_BUDGET;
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
            "--inputs" => inputs = number(value()?)? as usize,
            "--edge-limit" => edge_limit = number(value()?)? as usize,
            "--exhaustive-bits" => exhaustive_bits = number(value()?)? as u32,
            "--jobs" => jobs = number(value()?)?.max(1) as usize,
            "--mode" => mode = Mode::parse(&value()?)?,
            "--fixtures" => fixture_paths.push(std::path::PathBuf::from(value()?)),
            "--no-shrink" => shrink_budget = 0,
            "--shrink-budget" => shrink_budget = number(value()?)? as usize,
            _ => return Err(format!("unknown fuzz-facts option {flag}")),
        }
    }
    if !fixture_paths.is_empty() {
        let mut fixtures = Vec::new();
        for path in &fixture_paths {
            fixtures.extend(crate::passes::collect_fixtures(path)?);
        }
        fixtures.sort();
        fixtures.dedup();
        let started = Instant::now();
        let mut total = FactStats::default();
        let mut skipped = 0u64;
        let mut failures = Vec::new();
        for (idx, fixture) in fixtures.iter().enumerate() {
            let program = match crate::passes::load_fixture(fixture) {
                Ok(program) => program,
                Err(_) => {
                    skipped += 1;
                    continue;
                }
            };
            let options = refine::Options {
                random: inputs,
                seed: seed.wrapping_add(idx as u64),
                exhaustive_bits,
                edge_limit,
            };
            match check_module(&program.module, &program.files, &options) {
                Ok(stats) => total.merge(&stats),
                Err(violation) => {
                    let (shrunk, evals) = if shrink_budget > 0 {
                        shrink::shrink(&program.module, shrink_budget, |cand| {
                            check_pinned_fact(
                                cand,
                                &program.files,
                                violation.fact,
                                &violation.function,
                                &violation.input,
                            )
                        })
                    } else {
                        (program.module.clone(), 0)
                    };
                    let lifted = format_verified_lift(&shrunk, &program.files, &violation);
                    failures.push(format!(
                        "{}: {violation} (shrunk in {evals} evals)\n--- IR ---\n{}{lifted}",
                        fixture.display(),
                        shrunk.display(false).with_sequencing(true)
                    ));
                }
            }
        }
        println!(
            "fixtures={} loaded={} skipped={skipped} runs={} inconclusive={} violations={} elapsed={:.2}s \
             checked(loops={} range={} imm={} once={} branch_init={} single_read={} unreach={})",
            fixtures.len(),
            total.cases,
            total.runs,
            total.inconclusive,
            failures.len(),
            started.elapsed().as_secs_f64(),
            total.counted_loops_checked,
            total.range_indices_checked,
            total.mutability_checked,
            total.assigned_once_checked,
            total.branch_init_checked,
            total.single_read_checked,
            total.unreachable_end_checked,
        );
        if !failures.is_empty() {
            return Err(failures.join("\n"));
        }
        return Ok(());
    }
    if !(1..=5).contains(&depth) || cases == 0 {
        return Err("expected depth 1..5 and positive cases".into());
    }
    let workers = jobs.min(cases as usize);
    let started = Instant::now();
    let stats = if workers <= 1 {
        fuzz_inner(
            mode,
            seed,
            cases,
            depth as u32,
            inputs,
            edge_limit,
            exhaustive_bits,
            shrink_budget,
        )?
    } else {
        let base = cases / workers as u64;
        let rem = cases % workers as u64;
        let results: Vec<Result<FactStats, String>> = std::thread::scope(|scope| {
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
                                shrink_budget,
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
                        .map_err(|_| "fuzz-facts worker panicked".to_owned())?
                })
                .collect()
        });
        let mut merged = FactStats::default();
        for result in results {
            merged.merge(&result?);
        }
        merged
    };
    let rate = cases as f64 / started.elapsed().as_secs_f64();
    println!(
        "mode={} seed={seed} cases={cases} jobs={workers} runs={} inconclusive={} violations=0 modules/s={rate:.1} \
         checks[fits={} counted_loops={} range_indices={} mutability={} assigned_once={} branch_init={} single_read={} unreachable_end={}]",
        mode.name(),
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
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn fuzz_facts_checks_all_kinds_without_violations() {
        let cf = fuzz_inner(Mode::ControlFlow, 0, 120, 5, 16, 32, 6, 0).unwrap();
        assert!(cf.fits_always_checked > 0, "expected Fits::Always checks");
        assert!(cf.counted_loops_checked > 0, "expected counted_loop checks");
        assert!(cf.range_indices_checked > 0, "expected range_index checks");
        assert!(cf.mutability_checked > 0, "expected mutability checks");
        assert!(
            cf.assigned_once_checked > 0,
            "expected assigned_once checks"
        );
        assert!(cf.branch_init_checked > 0, "expected branch_init checks");
        assert!(
            cf.single_read_checked > 0,
            "expected single_read_initializers checks"
        );
    }

    #[test]
    fn observer_catches_bad_fits_always() {
        use slate_ir::target_info::TargetInfo;
        use slate_ir::*;
        fn s<T>(v: T) -> slate_ir::ast::Span<T> {
            let loc = slate_ir::ast::Loc::new(Default::default(), 0, 0);
            slate_ir::ast::Span::new(v, loc, loc)
        }
        let mut module = Module::new(TargetInfo::for_triple("x86_64-unknown-linux-gnu").unwrap());
        let f_id = module.fresh_binding();
        let p_id = module.fresh_binding();
        let param = Value {
            ty: Type::integer(32, true),
            node: s(ValueKind::Read {
                place: Place::new(
                    Type::integer(32, true),
                    PlaceKind::Binding(p_id),
                    Access::default(),
                ),
                ordering: None,
            }),
        };
        let bad_trunc = Value {
            ty: Type::integer(8, true),
            node: s(ValueKind::Convert {
                kind: ConversionKind::Truncate,
                operand: Box::new(param),
                reason: ConversionReason::Explicit,
                semantics: ConversionSema::Fits(Fits::Always),
            }),
        };
        module.functions.push(s(Function {
            id: f_id,
            name: "bad_fits".into(),
            parameters: Parameters::Prototype {
                fixed: vec![s(Parameter {
                    id: p_id,
                    name: Some("x".into()),
                    ty: Type::integer(32, true),
                    restrict: false,
                    is_const: false,
                    access: Access::default(),
                    array: None,
                })],
                variadic: false,
            },
            return_type: Some(Type::integer(8, true)),
            abi: None,
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(vec![s(Statement::Return(Some(bad_trunc)))]),
            fallthrough: None,
        }));
        let files = Files::new();
        let err = check_module(&module, &files, &refine::Options::new(16, 0)).unwrap_err();
        assert_eq!(err.fact, "Fits::Always");
    }

    #[test]
    fn assigned_once_distinguishes_same_site_from_multiple_sites() {
        use slate_ir::*;
        fn s<T>(v: T) -> slate_ir::ast::Span<T> {
            let loc = slate_ir::ast::Loc::new(Default::default(), 0, 0);
            slate_ir::ast::Span::new(v, loc, loc)
        }
        let id = BindingId(1);
        let site_a = s(()).id;
        let site_b = s(()).id;

        let plan = FactPlan {
            counted_loops: HashMap::new(),
            end_to_loop: HashMap::new(),
            range_index_owners: HashMap::new(),
            immutable: HashMap::new(),
            assigned_once: [id].into_iter().collect(),
            params: HashSet::new(),
            branch_init: HashMap::new(),
            single_read: HashSet::new(),
            unreachable_end: HashSet::new(),
        };
        let mut stats = FactStats::default();
        let mut obs = FactObserver::new(&plan, &mut stats, "f", &[]);
        obs.on_binding_init(id, None);
        obs.on_binding_write(id, site_a, None);
        obs.on_binding_write(id, site_a, None);
        assert!(obs.violation.is_none());

        obs.on_binding_write(id, site_b, None);
        assert_eq!(obs.violation.unwrap().fact, "assigned_once");

        let mut stats2 = FactStats::default();
        let mut obs2 = FactObserver::new(&plan, &mut stats2, "f", &[]);
        let one = Scalar::Int(Int::new(
            BigInt::from(1),
            IntType {
                width: 32,
                signed: true,
                boolean: false,
                bit_precise: false,
            },
        ));
        obs2.on_binding_init(id, Some(&one));
        obs2.on_binding_write(id, site_a, Some(&one));
        assert_eq!(obs2.violation.unwrap().fact, "assigned_once");
    }
}
