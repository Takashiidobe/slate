use super::memory::{GlobalSlot, Pointer};
use super::races::Races;
use super::{
    AllocId, BigInt, BindingId, Byte, FastInt, Flow, Frame, HashMap, Int, Interpreter, Observer,
    ResolvedPlace, Site, Stop, Type, UbKind, Val, ValOutcome, Value, resolve_type, site,
    unsupported,
};
use slate_ir::{
    CompareOp, OmpFor, OmpLoop, OmpParallel, OmpPrivate, OmpScheduleKind, ReadVisitor, Statement,
    StorageDuration, walk_module_ref,
};
use std::cell::RefCell;
use std::sync::mpsc::{Receiver, Sender, channel};

const DEFAULT_THREADS: usize = 2;
const MAXIMUM_THREADS: usize = 64;
const STACK_BYTES: usize = 256 << 20;
const EXHAUSTIVE_ASSIGNMENTS: usize = 64;
const MAXIMUM_ITERATIONS: u64 = 1 << 24;
/// Bounds how often one thread runs again at an atomic access, so that a spin
/// loop lets the thread it waits for run.
const MAXIMUM_STREAK: usize = 8;

enum Status {
    AtomicAccess,
    Barrier(BindingId),
    Done(Result<(), Stop>),
}

struct Report<'m> {
    status: Status,
    state: Box<Interpreter<'m>>,
}

/// A thread's side of the handover. Only the thread that holds the interpreter
/// state runs.
struct Worker<'m> {
    reports: Sender<Report<'m>>,
    turns: Receiver<Box<Interpreter<'m>>>,
}

#[derive(Clone, Copy)]
struct Membership {
    thread: usize,
    size: usize,
}

struct Assignment {
    construct: BindingId,
    owners: Vec<usize>,
}

/// What belongs to one thread and stays with it across a handover.
#[derive(Default)]
pub(super) struct ThreadState<'m> {
    worker: Option<Worker<'m>>,
    regions: Vec<Membership>,
    constructs: usize,
    globals: HashMap<BindingId, GlobalSlot>,
    statics: HashMap<BindingId, Option<AllocId>>,
}

pub(super) struct TeamState {
    threads: usize,
    assignments: HashMap<usize, Assignment>,
}

impl Default for TeamState {
    fn default() -> Self {
        Self {
            threads: DEFAULT_THREADS,
            assignments: HashMap::new(),
        }
    }
}

struct IterationSpace {
    start: Val,
    /// Added to `start` for each iteration, in bytes for a pointer.
    step: BigInt,
    count: u64,
}

pub(super) fn is_openmp_function(name: &str) -> bool {
    matches!(
        name,
        "omp_get_thread_num"
            | "omp_get_num_threads"
            | "omp_get_max_threads"
            | "omp_get_num_procs"
            | "omp_set_num_threads"
            | "omp_in_parallel"
            | "omp_get_level"
            | "omp_get_active_level"
    )
}

fn invalid_loop<T>(at: &Site) -> Result<T, Stop> {
    Err(Stop::Ub {
        kind: UbKind::ParallelLoop,
        at: at.clone(),
    })
}

fn iteration_count(
    lower: &BigInt,
    compare: CompareOp,
    upper: &BigInt,
    step: &BigInt,
    at: &Site,
) -> Result<BigInt, Stop> {
    let zero = BigInt::from(0);
    let distance = match compare {
        CompareOp::Lt | CompareOp::Gt | CompareOp::Ne => upper - lower,
        CompareOp::Le => upper - lower + 1,
        CompareOp::Ge => upper - lower - 1,
        CompareOp::Eq => return invalid_loop(at),
    };
    let runs = match compare {
        CompareOp::Lt | CompareOp::Le => distance > zero,
        CompareOp::Gt | CompareOp::Ge => distance < zero,
        _ => distance != zero,
    };
    if !runs {
        return Ok(zero);
    }
    let toward = (*step > zero) == (distance > zero);
    if *step == zero || !toward || (compare == CompareOp::Ne && &distance % step != zero) {
        return invalid_loop(at);
    }
    let (distance, step) = (distance.magnitude(), step.magnitude());
    Ok(BigInt::from((distance + step - 1u8) / step))
}

fn static_block(total: u64, thread: usize, size: usize) -> std::ops::Range<u64> {
    let (thread, size) = (thread as u64, size as u64);
    let (share, extra) = (total / size, total % size);
    let start = share * thread + extra.min(thread);
    start..start + share + u64::from(thread < extra)
}

impl<'m> Interpreter<'m> {
    fn membership(&self) -> Membership {
        self.thread
            .regions
            .last()
            .copied()
            .unwrap_or(Membership { thread: 0, size: 1 })
    }

    fn swap_context(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.frame, &mut other.frame);
        std::mem::swap(&mut self.callers, &mut other.callers);
        std::mem::swap(&mut self.cleanups, &mut other.cleanups);
        std::mem::swap(&mut self.seh, &mut other.seh);
        std::mem::swap(&mut self.jumps, &mut other.jumps);
        std::mem::swap(&mut self.depth, &mut other.depth);
        std::mem::swap(&mut self.rounding_mode, &mut other.rounding_mode);
        std::mem::swap(&mut self.thread, &mut other.thread);
    }

    fn swap_thread_storage(&mut self) {
        for (id, slot) in &mut self.thread.globals {
            if let Some(current) = self.memory.globals.get_mut(id) {
                std::mem::swap(slot, current);
            }
        }
        for (id, mine) in &mut self.thread.statics {
            let current = match mine.take() {
                Some(alloc) => self.memory.statics.insert(*id, alloc),
                None => self.memory.statics.remove(id),
            };
            *mine = current;
        }
    }

    /// Leaves this thread's context in place and returns everything else.
    fn detach(&mut self) -> Box<Self> {
        self.swap_thread_storage();
        let mut shared = Box::new(Interpreter::hollow(self.module));
        std::mem::swap(self, &mut shared);
        self.swap_context(&mut shared);
        shared
    }

    fn attach(&mut self, mut shared: Box<Self>) {
        self.swap_context(&mut shared);
        std::mem::swap(self, &mut shared);
        self.swap_thread_storage();
        let thread = self.membership().thread;
        if let Some(races) = &self.memory.races {
            races.borrow_mut().switch_to(thread);
        }
    }

    fn hand_over(&mut self, status: Status) -> Result<(), Stop> {
        let cancelled = || Stop::Unsupported("the team has stopped".into());
        let state = self.detach();
        let Some(worker) = &self.thread.worker else {
            self.attach(state);
            return unsupported("suspension outside a team");
        };
        let sent = worker.reports.send(Report { status, state });
        sent.map_err(|_| cancelled())?;
        let state = worker.turns.recv().map_err(|_| cancelled())?;
        self.attach(state);
        Ok(())
    }

    /// Lets another thread run before an atomic access to `place`.
    pub(super) fn start_atomic(
        &mut self,
        place: Option<&ResolvedPlace>,
        relaxed: bool,
    ) -> Result<(), Stop> {
        if self.memory.races.is_none() {
            return Ok(());
        }
        if self.membership().size > 1 {
            self.memory.choices.mark_sampled();
            self.hand_over(Status::AtomicAccess)?;
        }
        let location = match place {
            Some(
                ResolvedPlace::Memory { alloc, offset, .. }
                | ResolvedPlace::Reversed { alloc, offset, .. },
            ) => Some((*alloc, *offset)),
            _ => None,
        };
        if let Some(races) = &self.memory.races {
            races.borrow_mut().start_atomic(location, !relaxed);
        }
        Ok(())
    }

    pub(super) fn openmp_call(
        &mut self,
        value: &Value,
        name: &str,
        operands: &[Val],
    ) -> ValOutcome {
        let Membership { thread, size } = self.membership();
        let regions = &self.thread.regions;
        let active = regions.iter().filter(|region| region.size > 1).count();
        let result = match (name, operands) {
            ("omp_get_thread_num", []) => thread,
            ("omp_get_num_threads", []) => size,
            ("omp_get_max_threads" | "omp_get_num_procs", []) => self.team.threads,
            ("omp_in_parallel", []) => usize::from(active > 0),
            ("omp_get_level", []) => regions.len(),
            ("omp_get_active_level", []) => active,
            ("omp_set_num_threads", [Val::Int(threads)]) => {
                self.team.threads = self.team_size(threads, &site(value, name))?;
                return Ok(None);
            }
            _ => return super::builtins::wrong_arguments(name),
        };
        self.integer(value, &BigInt::from(result))
    }

    fn team_size(&self, threads: &FastInt, at: &Site) -> Result<usize, Stop> {
        match usize::try_from(threads.to_bigint()) {
            Ok(1..=MAXIMUM_THREADS) => Ok(threads.to_bigint().try_into().unwrap_or(1)),
            Ok(1..) => unsupported("team of more than 64 threads"),
            _ => invalid_loop(at),
        }
    }

    pub(super) fn omp_parallel(
        &mut self,
        parallel: &'m OmpParallel,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let threads = match &parallel.num_threads {
            Some(threads) => {
                let count = self.int(threads, obs)?;
                self.team_size(&count, &site(threads, "num_threads"))?
            }
            None => self.team.threads,
        };
        let enabled = match &parallel.condition {
            Some(condition) => self.condition_value(condition, obs)?,
            None => true,
        };
        let nested = self.thread.regions.iter().any(|region| region.size > 1);
        let initial = self.private_values(&parallel.private)?;
        if threads == 1 || !enabled || nested {
            let regions = self.thread.regions.len();
            self.thread.regions.push(Membership { thread: 0, size: 1 });
            let result = self.omp_region(parallel, initial, obs);
            self.thread.regions.truncate(regions);
            return result.map(|()| Flow::Next);
        }
        if obs.is_some() {
            return unsupported("observed parallel region");
        }
        self.run_team(parallel, &initial, threads)?;
        Ok(Flow::Next)
    }

    fn run_team(
        &mut self,
        parallel: &'m OmpParallel,
        initial: &[Option<Vec<Byte>>],
        size: usize,
    ) -> Result<(), Stop> {
        self.memory_dirty = true;
        self.team.assignments.clear();
        self.memory.races = Some(RefCell::new(Races::default()));
        let module = self.module;
        let (depth, rounding_mode) = (self.depth, self.rounding_mode);
        let mut shared = self.detach();
        let result = std::thread::scope(|scope| {
            let mut turns = Vec::with_capacity(size);
            let mut reports = Vec::with_capacity(size);
            for thread in 0..size {
                let (turn_sender, turn_receiver) = channel();
                let (report_sender, report_receiver) = channel();
                turns.push(turn_sender);
                reports.push(report_receiver);
                let frame = self.frame.for_thread();
                let initial = initial.to_vec();
                let run = move || {
                    let mut this = Interpreter::hollow(module);
                    this.frame = frame;
                    this.depth = depth;
                    this.rounding_mode = rounding_mode;
                    this.thread.regions.push(Membership { thread, size });
                    let Ok(state) = turn_receiver.recv() else {
                        return;
                    };
                    this.thread.worker = Some(Worker {
                        reports: report_sender.clone(),
                        turns: turn_receiver,
                    });
                    this.attach(state);
                    let result = this
                        .create_thread_storage(thread)
                        .and_then(|()| this.omp_region(parallel, initial, &mut None));
                    this.free_allocas();
                    this.frame.free_all(&mut this.memory);
                    let state = this.detach();
                    // the receiver is gone when another thread has failed
                    let _ = report_sender.send(Report {
                        status: Status::Done(result),
                        state,
                    });
                };
                std::thread::Builder::new()
                    .stack_size(STACK_BYTES)
                    .spawn_scoped(scope, run)
                    .map_err(|error| Stop::Unsupported(format!("thread: {error}")))?;
            }
            schedule(&mut shared, &turns, &reports)
        });
        self.attach(shared);
        self.memory.races = None;
        result
    }

    fn create_thread_storage(&mut self, thread: usize) -> Result<(), Stop> {
        struct ThreadStatics(Vec<BindingId>);

        impl ReadVisitor for ThreadStatics {
            fn statement(&mut self, statement: &Statement) {
                if let Statement::Let(variable) = statement
                    && variable.storage == StorageDuration::Thread
                {
                    self.0.push(variable.id);
                }
            }
        }

        if thread == 0 {
            return Ok(());
        }
        let mut statics = ThreadStatics(Vec::new());
        walk_module_ref(self.module, &mut statics);
        for id in statics.0 {
            let original = self.memory.statics.remove(&id);
            self.thread.statics.insert(id, original);
        }
        let globals = self.module.globals.iter();
        for global in globals.filter(|global| global.variable.storage == StorageDuration::Thread) {
            let variable = &global.variable;
            let Some(GlobalSlot::Alloc(_)) = self.memory.globals.get(&variable.id) else {
                continue;
            };
            let layout = self.object_layout(variable)?;
            let align = variable.alignment.unwrap_or(layout.align).max(layout.align);
            let alloc = self.memory.alloc(layout.size, align, Byte::zero(), false)?;
            if let Some(initializer) = &variable.initializer
                && let Some(value) = self.eval_val(initializer, &mut None)?
            {
                let at = site(initializer, "global-init");
                self.init_alloc(alloc, &variable.ty, &value, at)?;
            }
            let slot = GlobalSlot::Alloc(alloc);
            if let Some(original) = self.memory.globals.insert(variable.id, slot) {
                self.thread.globals.insert(variable.id, original);
            }
        }
        Ok(())
    }

    /// The bytes that each `firstprivate` copy starts with.
    fn private_values(&mut self, privates: &[OmpPrivate]) -> Result<Vec<Option<Vec<Byte>>>, Stop> {
        privates
            .iter()
            .map(|private| {
                if !private.firstprivate {
                    return Ok(None);
                }
                let original = self.lookup_binding(private.original)?;
                let size = self
                    .memory
                    .get(original)
                    .map_or(0, |object| object.bytes.len());
                let at = Site {
                    op: format!("firstprivate {}", private.copy.name),
                    loc: None,
                };
                let bytes = self.memory.check_read(original, 0, size as u64, at)?;
                Ok(Some(bytes.to_vec()))
            })
            .collect()
    }

    fn declare_privates(
        &mut self,
        privates: &'m [OmpPrivate],
        initial: Vec<Option<Vec<Byte>>>,
    ) -> Result<(), Stop> {
        for (private, bytes) in privates.iter().zip(initial) {
            let copy = &private.copy;
            let alloc = self.alloc_local(copy.id, &copy.ty, copy.alignment, Byte::UNINIT)?;
            if let Some(bytes) = bytes
                && let Some(object) = self.memory.get_mut(alloc)
            {
                object.bytes = bytes;
            }
        }
        Ok(())
    }

    fn omp_region(
        &mut self,
        parallel: &'m OmpParallel,
        initial: Vec<Option<Vec<Byte>>>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        let scope = self.enter_scope();
        let result = self
            .declare_privates(&parallel.private, initial)
            .and_then(|()| self.block(&parallel.body, obs));
        match self.leave_scope(scope, result, obs)? {
            Flow::Next => Ok(()),
            _ => unsupported("control flow out of a parallel region"),
        }
    }

    pub(super) fn omp_for(
        &mut self,
        omp: &'m OmpFor,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let member = self.membership();
        let chunk = match omp.schedule.as_ref().and_then(|s| s.chunk.as_ref()) {
            Some(chunk) => match u64::try_from(self.int(chunk, obs)?.to_bigint()) {
                Ok(size @ 1..) => Some(size),
                _ => return invalid_loop(&site(chunk, "schedule chunk")),
            },
            None => None,
        };
        let initial = self.private_values(&omp.private)?;
        let scope = self.enter_scope();
        let result = self
            .declare_privates(&omp.private, initial)
            .and_then(|()| self.omp_iterations(omp, chunk, member, obs))
            .map(|()| Flow::Next);
        let flow = self.leave_scope(scope, result, obs)?;
        if member.size > 1 && !omp.nowait {
            self.hand_over(Status::Barrier(omp.id))?;
        }
        Ok(flow)
    }

    fn omp_iterations(
        &mut self,
        omp: &'m OmpFor,
        chunk: Option<u64>,
        member: Membership,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        let mut spaces = Vec::with_capacity(omp.loops.len());
        let mut total = 1u64;
        for omp_loop in &omp.loops {
            let space = self.iteration_space(omp_loop, obs)?;
            total = match total.checked_mul(space.count) {
                Some(total) if total <= MAXIMUM_ITERATIONS => total,
                _ => return Err(Stop::OutOfFuel),
            };
            spaces.push(space);
        }
        let kind = omp.schedule.as_ref().map(|schedule| schedule.kind);
        let (thread, size) = (member.thread, member.size);
        self.thread.constructs += usize::from(size > 1);
        let mine: Vec<std::ops::Range<u64>> = match (kind, chunk) {
            _ if size == 1 => std::iter::once(0..total).collect(),
            (None | Some(OmpScheduleKind::Static), None) => {
                std::iter::once(static_block(total, thread, size)).collect()
            }
            _ => {
                let chunk = chunk.unwrap_or(1);
                let pieces = total.div_ceil(chunk);
                let round_robin = matches!(kind, None | Some(OmpScheduleKind::Static));
                let owners = if round_robin {
                    (0..pieces as usize).map(|piece| piece % size).collect()
                } else {
                    self.assignment(omp.id, pieces as usize, size)?
                };
                (0..pieces)
                    .zip(owners)
                    .filter(|(_, owner)| *owner == thread)
                    .map(|(piece, _)| piece * chunk..((piece + 1) * chunk).min(total))
                    .collect()
            }
        };
        for iteration in mine.into_iter().flatten() {
            self.burn()?;
            let mut rest = iteration;
            for (omp_loop, space) in omp.loops.iter().zip(&spaces).rev() {
                let index = BigInt::from(rest % space.count);
                rest /= space.count;
                let variable = &omp_loop.variable;
                let value = self.iteration_value(space, &index)?;
                let alloc =
                    self.alloc_local(variable.id, &variable.ty, variable.alignment, Byte::UNINIT)?;
                self.init_alloc(alloc, &variable.ty, &value, site(&omp_loop.lower, "loop"))?;
            }
            match self.scoped_block(&omp.body, obs)? {
                Flow::Next => {}
                Flow::Continue(id) if id == omp.id => {}
                _ => return unsupported("control flow out of a worksharing loop"),
            }
        }
        Ok(())
    }

    /// Chooses which thread runs each chunk of a schedule that leaves it open.
    fn assignment(
        &mut self,
        construct: BindingId,
        pieces: usize,
        size: usize,
    ) -> Result<Vec<usize>, Stop> {
        let encounter = self.thread.constructs;
        if let Some(assignment) = self.team.assignments.get(&encounter) {
            if assignment.construct != construct || assignment.owners.len() != pieces {
                return Err(mismatch());
            }
            return Ok(assignment.owners.clone());
        }
        let choices = &mut self.memory.choices;
        let combinations = u32::try_from(pieces)
            .ok()
            .and_then(|pieces| size.checked_pow(pieces));
        let owners: Vec<usize> = match combinations {
            Some(..=EXHAUSTIVE_ASSIGNMENTS) => (0..pieces).map(|_| choices.pick(size)).collect(),
            _ => {
                choices.mark_sampled();
                match choices.pick(size + 1) {
                    0 => (0..pieces).map(|piece| piece % size).collect(),
                    thread => vec![thread - 1; pieces],
                }
            }
        };
        let assignment = Assignment {
            construct,
            owners: owners.clone(),
        };
        self.team.assignments.insert(encounter, assignment);
        Ok(owners)
    }

    fn iteration_space(
        &mut self,
        omp_loop: &'m OmpLoop,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<IterationSpace, Stop> {
        let at = site(&omp_loop.lower, "omp for");
        let start = self.require_val(&omp_loop.lower, obs)?;
        let start = self.force(start, &omp_loop.lower.ty)?;
        let end = self.require_val(&omp_loop.upper, obs)?;
        let end = self.force(end, &omp_loop.upper.ty)?;
        let step = self.int(&omp_loop.step, obs)?.to_bigint();
        let step = if omp_loop.decrement { -step } else { step };
        let (lower, upper, step) = match (&start, &end) {
            (Val::Int(lower), Val::Int(upper)) => (lower.to_bigint(), upper.to_bigint(), step),
            (Val::Ptr(lower), Val::Ptr(upper)) => {
                if lower.prov != upper.prov {
                    return Err(Stop::Ub {
                        kind: UbKind::PointerDifference,
                        at,
                    });
                }
                let element = match resolve_type(self.module, &omp_loop.variable.ty)? {
                    Type::Pointer { pointee, .. } => self.layout(pointee)?.size.max(1),
                    _ => return unsupported("pointer loop variable"),
                };
                let (lower, upper) = (BigInt::from(lower.offset), BigInt::from(upper.offset));
                (lower, upper, step * element)
            }
            _ => return unsupported("parallel loop bounds"),
        };
        let count = iteration_count(&lower, omp_loop.compare, &upper, &step, &at)?;
        let count = u64::try_from(count).map_err(|_| Stop::OutOfFuel)?;
        Ok(IterationSpace { start, step, count })
    }

    fn iteration_value(&self, space: &IterationSpace, index: &BigInt) -> Result<Val, Stop> {
        let distance = &space.step * index;
        Ok(match &space.start {
            Val::Int(start) => {
                let value = start.ty.wrap(&(start.to_bigint() + distance));
                Val::Int(FastInt::from_int(&Int::new(value, start.ty)))
            }
            Val::Ptr(start) => Val::Ptr(Pointer {
                offset: start.offset + i128::try_from(distance).unwrap_or(0),
                ..*start
            }),
            _ => return unsupported("parallel loop variable"),
        })
    }
}

fn mismatch() -> Stop {
    Stop::Ub {
        kind: UbKind::TeamMismatch,
        at: Site {
            op: "omp for".into(),
            loc: None,
        },
    }
}

/// Runs the team one thread at a time until all threads are done, choosing the
/// next thread at every barrier, atomic access and thread end.
fn schedule<'m>(
    shared: &mut Box<Interpreter<'m>>,
    turns: &[Sender<Box<Interpreter<'m>>>],
    reports: &[Receiver<Report<'m>>],
) -> Result<(), Stop> {
    let stopped = || Stop::Unsupported("a thread of the team has stopped".into());
    let mut runnable: Vec<usize> = (0..turns.len()).collect();
    let mut waiting: Vec<(usize, BindingId)> = Vec::new();
    let (mut last, mut streak) = (usize::MAX, 0);
    while !runnable.is_empty() {
        let mut candidates = runnable.clone();
        if streak >= MAXIMUM_STREAK && candidates.len() > 1 {
            candidates.retain(|thread| *thread != last);
        }
        let thread = match candidates[..] {
            [only] => only,
            _ => candidates[shared.memory.choices.pick(candidates.len())],
        };
        streak = if thread == last { streak + 1 } else { 0 };
        last = thread;
        let module = shared.module;
        let state = std::mem::replace(shared, Box::new(Interpreter::hollow(module)));
        turns[thread].send(state).map_err(|_| stopped())?;
        let report = reports[thread].recv().map_err(|_| stopped())?;
        *shared = report.state;
        match report.status {
            Status::AtomicAccess => {}
            Status::Barrier(construct) => {
                runnable.retain(|other| *other != thread);
                waiting.push((thread, construct));
            }
            Status::Done(result) => {
                result?;
                runnable.retain(|other| *other != thread);
            }
        }
        if runnable.is_empty() && !waiting.is_empty() {
            let construct = waiting[0].1;
            if waiting.len() != turns.len() || waiting.iter().any(|(_, id)| *id != construct) {
                return Err(mismatch());
            }
            if let Some(races) = &shared.memory.races {
                races.borrow_mut().barrier();
            }
            runnable = waiting.drain(..).map(|(thread, _)| thread).collect();
            runnable.sort_unstable();
            streak = 0;
        }
    }
    Ok(())
}

impl Frame {
    fn for_thread(&self) -> Self {
        let mut frame = Self::default();
        frame.reset(self.plan, 0);
        // a region reads the extents of a shared array without listing them
        frame.slots.clone_from(&self.slots);
        frame.locals.clone_from(&self.locals);
        frame.extents.clone_from(&self.extents);
        frame.trampolines.clone_from(&self.trampolines);
        frame
    }
}
