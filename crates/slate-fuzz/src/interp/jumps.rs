use super::builtins::wrong_arguments;
use super::memory::Pointer;
use super::seh::Landing;
use super::{
    AllocId, BigInt, BindingId, Byte, Flow, Function, HashMap, HashSet, Interpreter, JumpStep,
    Observer, Parameters, Provenance, Site, SlotState, Span, Statement, Stop, UbKind, Val, Value,
    unsupported,
};
use slate_ir::{
    Evaluation, ReadVisitor, SehHandler, ValueKind, walk_function_body_ref, walk_value_ref,
};

type Body = [Span<Statement>];

struct JumpPoint<'m> {
    call: &'m Value,
    frame: u64,
    builtin: bool,
    landing: Landing,
    allocas: usize,
    slots: Vec<SlotState>,
    locals: Vec<(BindingId, AllocId, Vec<Byte>)>,
}

#[derive(Clone, Copy)]
struct Resume<'m> {
    call: &'m Value,
    result: i32,
}

#[derive(Default)]
pub(super) struct JumpState<'m> {
    points: Vec<JumpPoint<'m>>,
    buffers: HashMap<(AllocId, i128), usize>,
    resume: Option<Resume<'m>>,
    pub(super) frames: u64,
}

/// The statement-level state that an abandoned statement leaves behind.
#[derive(Clone, Copy)]
pub(super) struct StatementMark {
    old: usize,
    sequencing: usize,
}

/// Looks for a call, and for effects that are complete before it starts.
struct CallSearch<'v> {
    call: &'v Value,
    found: bool,
    repeats: bool,
}

impl<'v> CallSearch<'v> {
    fn new(call: &'v Value) -> Self {
        Self {
            call,
            found: false,
            repeats: false,
        }
    }

    fn in_value(value: &Value, call: &'v Value) -> bool {
        let mut search = Self::new(call);
        walk_value_ref(value, &mut search);
        search.found
    }
}

impl ReadVisitor for CallSearch<'_> {
    fn value(&mut self, value: &Value) {
        self.found |= std::ptr::eq(value, self.call);
        let conditional = match &value.node.value {
            ValueKind::Conditional {
                then_value,
                else_value,
                ..
            } => Self::in_value(then_value, self.call) || Self::in_value(else_value, self.call),
            ValueKind::Logical { right, .. } => Self::in_value(right, self.call),
            ValueKind::StatementExpression(evaluation) => {
                contains(&evaluation.statements, self.call)
                    || Self::in_value(&evaluation.value, self.call)
            }
            _ => false,
        };
        self.repeats |= conditional;
    }

    fn leave_value(&mut self, value: &Value) {
        if self.found {
            return;
        }
        self.repeats |= match &value.node.value {
            ValueKind::Read { place, ordering } => place.access.volatile || ordering.is_some(),
            ValueKind::Call { .. }
            | ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Overflow { .. }
            | ValueKind::VaArg { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. }
            | ValueKind::Intrinsic { .. }
            | ValueKind::Fence { .. } => true,
            _ => false,
        };
    }
}

fn contains(body: &Body, call: &Value) -> bool {
    let mut search = CallSearch::new(call);
    walk_function_body_ref(body, &mut search);
    search.found
}

pub(super) fn evaluation_contains(evaluation: Option<&Evaluation>, call: &Value) -> bool {
    evaluation.is_some_and(|evaluation| {
        contains(&evaluation.statements, call) || CallSearch::in_value(&evaluation.value, call)
    })
}

fn value_resumes(value: &Value, call: &Value) -> bool {
    let mut search = CallSearch::new(call);
    walk_value_ref(value, &mut search);
    search.found && !search.repeats
}

fn evaluation_resumes(evaluation: &Evaluation, call: &Value) -> bool {
    if contains(&evaluation.statements, call) {
        return resumes(&evaluation.statements, call);
    }
    value_resumes(&evaluation.value, call)
}

/// Whether `body` can restart at `call` without repeating an earlier effect.
fn resumes(body: &Body, call: &Value) -> bool {
    let Some(span) = body
        .iter()
        .find(|span| contains(std::slice::from_ref(span), call))
    else {
        return false;
    };
    match &span.value {
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::MacroExpansion { body, .. }
        | Statement::Case { body, .. }
        | Statement::Default { body, .. }
        | Statement::Label { body, .. } => resumes(body, call),
        Statement::If {
            init,
            condition,
            then_body,
            else_body,
            ..
        } => {
            let nested = |body: &Body| contains(body, call) && resumes(body, call);
            nested(then_body)
                || else_body.as_deref().is_some_and(nested)
                || (init.is_empty() && value_resumes(condition, call))
        }
        Statement::Switch {
            init,
            discriminant,
            body,
            ..
        } => {
            if contains(body, call) {
                resumes(body, call)
            } else {
                init.is_empty() && value_resumes(discriminant, call)
            }
        }
        Statement::While {
            condition, body, ..
        }
        | Statement::DoWhile {
            condition, body, ..
        } => {
            if contains(body, call) {
                resumes(body, call)
            } else {
                evaluation_resumes(condition, call)
            }
        }
        Statement::For {
            init,
            condition,
            increment,
            body,
            ..
        } => [body, init]
            .into_iter()
            .find(|body| contains(body, call))
            .map_or_else(
                || {
                    [condition, increment]
                        .into_iter()
                        .flatten()
                        .find(|part| evaluation_contains(Some(part), call))
                        .is_some_and(|part| evaluation_resumes(part, call))
                },
                |body| resumes(body, call),
            ),
        Statement::SehTry { body, handler, .. } => {
            contains(body, call) && resumes(body, call)
                || match handler {
                    SehHandler::Except { body, .. } | SehHandler::Finally(body) => {
                        contains(body, call) && resumes(body, call)
                    }
                }
        }
        _ => {
            let mut search = CallSearch::new(call);
            walk_function_body_ref(std::slice::from_ref(span), &mut search);
            !search.repeats
        }
    }
}

/// The path from `body` to the innermost statement that runs `call`.
fn path_to(body: &Body, call: &Value, path: &mut Vec<JumpStep>) -> bool {
    let Some(index) = body
        .iter()
        .position(|span| contains(std::slice::from_ref(span), call))
    else {
        return false;
    };
    path.push(JumpStep::Index(index));
    match &body[index].value {
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::MacroExpansion { body, .. }
        | Statement::Case { body, .. }
        | Statement::Default { body, .. }
        | Statement::Label { body, .. }
        | Statement::While { body, .. }
        | Statement::DoWhile { body, .. }
        | Statement::For { body, .. }
        | Statement::Switch { body, .. } => {
            path_to(body, call, path);
        }
        Statement::If {
            then_body,
            else_body,
            ..
        } => {
            path.push(JumpStep::Then);
            if !path_to(then_body, call, path) {
                path.pop();
                path.push(JumpStep::Else);
                if !else_body
                    .as_deref()
                    .is_some_and(|body| path_to(body, call, path))
                {
                    path.pop();
                }
            }
        }
        _ => {}
    }
    true
}

fn same_slot(before: &SlotState, after: &SlotState) -> bool {
    match (before, after) {
        (SlotState::Uninit, SlotState::Uninit) => true,
        (SlotState::Init(before), SlotState::Init(after)) => match (before, after) {
            (Val::Int(before), Val::Int(after)) => before.to_bigint() == after.to_bigint(),
            (Val::Float(before), Val::Float(after)) => before.bits == after.bits,
            (Val::Ptr(before), Val::Ptr(after)) => before == after,
            (Val::Bytes(before), Val::Bytes(after)) => before == after,
            (Val::Undefined, Val::Undefined) => true,
            _ => false,
        },
        _ => false,
    }
}

impl<'m> Interpreter<'m> {
    /// Runs `setjmp` and `longjmp` under any of their names.
    pub(super) fn jump_call(
        &mut self,
        value: &'m Value,
        function: &Function,
        operands: &[Val],
        at: &Site,
    ) -> Result<Option<Val>, Stop> {
        let name = function.name.as_str();
        match name {
            "setjmp"
            | "_setjmp"
            | "__setjmp"
            | "sigsetjmp"
            | "__sigsetjmp"
            | "_setjmpex"
            | "_setjmp3"
            | "__intrinsic_setjmp"
            | "__intrinsic_setjmpex"
            | "__builtin_setjmp" => {
                let Some(Val::Ptr(buffer)) = operands.first() else {
                    return wrong_arguments(name);
                };
                self.set_jump(value, *buffer, name == "__builtin_setjmp", at)?;
                self.integer(value, &BigInt::from(0))
            }
            "longjmp" | "_longjmp" | "siglongjmp" | "__longjmp_chk" | "__builtin_longjmp" => {
                let [Val::Ptr(buffer), Val::Int(result)] = operands else {
                    return wrong_arguments(name);
                };
                let result = i32::try_from(result.to_bigint()).unwrap_or(1);
                Err(self.long_jump(*buffer, result, name == "__builtin_longjmp", at))
            }
            _ => Ok(None),
        }
    }

    fn set_jump(
        &mut self,
        call: &'m Value,
        buffer: Pointer,
        builtin: bool,
        at: &Site,
    ) -> Result<(), Stop> {
        let word = self.module.target.pointer.size_bytes as usize;
        self.write_bytes(buffer, &vec![Byte::UNINIT; word], at)?;
        let Some(Provenance::Alloc(alloc)) = buffer.prov else {
            return unsupported("jump buffer address");
        };
        let locals = self
            .frame
            .locals
            .iter()
            .filter_map(|(id, alloc)| {
                let object = self.memory.get(*alloc)?;
                object.live.then(|| (*id, *alloc, object.bytes.clone()))
            })
            .collect();
        let point = JumpPoint {
            call,
            frame: self.frame.serial,
            builtin,
            landing: self.landing(),
            allocas: self.frame.allocas.len(),
            slots: self.frame.slots.clone(),
            locals,
        };
        let key = (alloc, buffer.offset);
        if let Some(&index) = self.jumps.buffers.get(&key) {
            self.jumps.points[index] = point;
        } else {
            self.jumps.buffers.insert(key, self.jumps.points.len());
            self.jumps.points.push(point);
        }
        Ok(())
    }

    fn long_jump(&mut self, buffer: Pointer, result: i32, builtin: bool, at: &Site) -> Stop {
        let index = match buffer.prov {
            Some(Provenance::Alloc(alloc)) => {
                self.jumps.buffers.get(&(alloc, buffer.offset)).copied()
            }
            _ => None,
        };
        let valid = index.filter(|&index| {
            let point = &self.jumps.points[index];
            let running = |serial| serial == point.frame;
            let active = running(self.frame.serial)
                || self.callers.iter().any(|frame| running(frame.serial));
            // gcc and clang require a different function for the builtin pair
            active
                && point.builtin == builtin
                && !(builtin && (running(self.frame.serial) || result != 1))
        });
        match valid {
            Some(point) => Stop::Longjmp {
                point,
                result: if result == 0 { 1 } else { result },
            },
            None => Stop::Ub {
                kind: UbKind::InvalidJump,
                at: at.clone(),
            },
        }
    }

    #[inline]
    pub(super) fn mark(&self) -> StatementMark {
        StatementMark {
            old: self.frame.old.len(),
            sequencing: self.frame.sequencing.depth(),
        }
    }

    pub(super) fn resumed_result(&mut self, call: &Value) -> Option<i32> {
        let resume = self.jumps.resume?;
        if !std::ptr::eq(resume.call, call) {
            return None;
        }
        self.jumps.resume = None;
        Some(resume.result)
    }

    pub(super) fn is_resuming(&self) -> bool {
        self.jumps.resume.is_some()
    }

    pub(super) fn resumes_in(&self, evaluation: Option<&Evaluation>) -> bool {
        self.jumps
            .resume
            .is_some_and(|resume| evaluation_contains(evaluation, resume.call))
    }

    /// Runs `statements` from the pending `setjmp`, or skips them when the call
    /// comes later.
    pub(super) fn resume_block(
        &mut self,
        statements: &'m Body,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mut path = Vec::new();
        if let Some(resume) = self.jumps.resume
            && path_to(statements, resume.call, &mut path)
        {
            return self.enter_jump_block(statements, &path, obs);
        }
        self.declare_skipped(statements, obs)?;
        Ok(Flow::Next)
    }

    /// Accepts a `longjmp` whose `setjmp` satisfies `here` in this frame.
    pub(super) fn catch_jump(
        &mut self,
        stop: Stop,
        mark: StatementMark,
        here: impl FnOnce(&Value) -> bool,
    ) -> Result<(), Stop> {
        let Stop::Longjmp { point, result } = stop else {
            return Err(stop);
        };
        let JumpPoint { call, frame, .. } = self.jumps.points[point];
        if frame != self.frame.serial || !here(call) {
            return Err(stop);
        }
        let body = self.current_function().and_then(|f| f.body.as_deref());
        if !body.is_some_and(|body| resumes(body, call)) {
            return unsupported("longjmp into the middle of an expression with effects");
        }
        let allocas = self.jumps.points[point].allocas;
        self.free_allocas_after(allocas);
        self.forget_changed_locals(point);
        let points = std::mem::take(&mut self.jumps.points);
        self.land(&points[point].landing);
        self.jumps.points = points;
        self.frame.old.truncate(mark.old);
        self.frame.sequencing.leave(mark.sequencing);
        self.jumps.resume = Some(Resume { call, result });
        self.burn()
    }

    pub(super) fn block_contains(statements: &Body, call: &Value) -> bool {
        contains(statements, call)
    }

    fn current_function(&self) -> Option<&'m Function> {
        self.frame.plan.map(|plan| self.planned[plan])
    }

    /// A non-volatile local that changed after `setjmp` is indeterminate.
    fn forget_changed_locals(&mut self, point: usize) {
        let volatile = self.volatile_locals();
        let JumpPoint { slots, locals, .. } = &self.jumps.points[point];
        let volatile_slots: HashSet<usize> =
            volatile.iter().filter_map(|id| self.slot_of(*id)).collect();
        for (index, before) in slots.iter().enumerate() {
            let now = &mut self.frame.slots[index];
            if !same_slot(before, now) && !volatile_slots.contains(&index) {
                *now = SlotState::Uninit;
            }
        }
        for (id, alloc, before) in locals {
            if volatile.contains(id) {
                continue;
            }
            if let Some(object) = self.memory.get_mut(*alloc)
                && object.live
            {
                for (now, before) in object.bytes.iter_mut().zip(before) {
                    if now != before {
                        *now = Byte::UNINIT;
                    }
                }
            }
        }
    }

    fn volatile_locals(&self) -> HashSet<BindingId> {
        struct Volatile(HashSet<BindingId>);

        impl ReadVisitor for Volatile {
            fn statement(&mut self, statement: &Statement) {
                if let Statement::Let(variable) = statement
                    && variable.access.volatile
                {
                    self.0.insert(variable.id);
                }
            }
        }

        let mut volatile = Volatile(HashSet::new());
        if let Some(function) = self.current_function() {
            if let Parameters::Prototype { fixed, .. } = &function.parameters {
                volatile.0.extend(
                    fixed
                        .iter()
                        .filter(|parameter| parameter.access.volatile)
                        .map(|parameter| parameter.value.id),
                );
            }
            walk_function_body_ref(function.body.as_deref().unwrap_or_default(), &mut volatile);
        }
        volatile.0
    }
}
