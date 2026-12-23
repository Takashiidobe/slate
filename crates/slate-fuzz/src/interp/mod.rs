mod auto_init;
mod builtins;
mod choices;
mod cleanup;
mod closures;
mod components;
mod decimal;
mod error;
mod extents;
mod fast_int;
mod fixed;
mod float;
mod imaginary;
mod intrinsics;
mod jumps;
mod library;
pub(crate) mod memory;
mod openmp;
mod races;
mod seh;
mod sequencing;
mod storage_order;
mod symbols;
mod varargs;

use closures::{Closure, Environment};
pub use error::{Site, Stop, UbKind};
use fast_int::FastInt;
pub use float::{FloatVal, float_edges, float_type};
use memory::{
    AllocId, Byte, GlobalSlot, Layout, Memory, Pointer, Provenance, Val, check_alloc_size,
    encode_int, layout_of, padding_keep, pointer_width, read_bitfield, record_layout, resolve_type,
    wrap_unsigned_bits, write_bitfield, zeroes_padding,
};
use num_bigint::BigInt;
pub use rustc_apfloat::Round;
use sequencing::SequencingState;
use slate_ir::ast::{NodeId, Span};
use slate_ir::{
    AggregateTarget, ArithOp, ArithSema, Atomicity, AutoInit, BindingId, Callee, CaptureKind,
    CompareExchangeForm, CompareOp, Contraction, ConversionKind, ConversionSema, Evaluation,
    Fallthrough, FloatType, Function, LogicalOp, MemoryOrder, Module, NestedFunction, Number,
    NumericType, Overflow, Parameters, Place, PlaceKind, ReadVisitor, Rounding, Statement,
    StorageDuration, SyncScope, Type, TypeDefinitionKind, UnaryArithOp, Value, ValueKind, Variable,
    Weakness, walk_function_body_ref,
};
use std::collections::{HashMap, HashSet};
use std::fmt;
use std::ops::Range;

const FUEL: u64 = 1_000_000;
const MAX_DEPTH: u32 = 256;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct IntType {
    pub width: u32,
    pub signed: bool,
    pub boolean: bool,
    pub bit_precise: bool,
}

impl IntType {
    pub fn min(self) -> BigInt {
        if self.signed {
            -(BigInt::from(1) << (self.width - 1))
        } else {
            BigInt::from(0)
        }
    }

    pub fn max(self) -> BigInt {
        (BigInt::from(1) << (self.width - self.signed as u32)) - 1
    }

    pub fn fits(self, value: &BigInt) -> bool {
        *value >= self.min() && *value <= self.max()
    }

    pub fn wrap(self, value: &BigInt) -> BigInt {
        let modulus = BigInt::from(1) << self.width;
        let mut bits = value % &modulus;
        if bits < BigInt::from(0) {
            bits += &modulus;
        }
        if self.signed && bits > self.max() {
            bits - modulus
        } else {
            bits
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Int {
    pub value: BigInt,
    pub ty: IntType,
}

impl Int {
    pub fn new(value: BigInt, ty: IntType) -> Self {
        Self { value, ty }
    }
}

impl fmt::Display for Int {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        if self.ty.boolean {
            return write!(f, "bool {}", self.value);
        }
        let sign = if self.ty.signed { 'i' } else { 'u' };
        write!(f, "{sign}{} {}", self.ty.width, self.value)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ScalarType {
    Int(IntType),
    Float(FloatType),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Scalar {
    Int(Int),
    Float(FloatVal),
}

impl Scalar {
    pub fn same_for_refinement(&self, other: &Self) -> bool {
        match (self, other) {
            (Self::Int(a), Self::Int(b)) => a == b,
            (Self::Float(a), Self::Float(b)) => a.same_for_refinement(*b),
            _ => false,
        }
    }
}

impl fmt::Display for Scalar {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Int(int) => write!(f, "{int}"),
            Self::Float(float) => write!(f, "{float}"),
        }
    }
}

pub type Outcome = Result<ReturnVal, Stop>;

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum PtrTarget {
    Global(String),
    Static(u32),
    Function(String),
    Local(u32),
    Label(u32),
    Dangling,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum RefineByte {
    Bits {
        value: u8,
        init: u8,
    },
    Ptr {
        target: PtrTarget,
        offset: i128,
        index: u8,
    },
    Undefined,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ReturnVal {
    Void,
    Scalar(Scalar),
    Ptr {
        target: Option<PtrTarget>,
        offset: i128,
        width: u32,
    },
    Bytes(Vec<RefineByte>),
    Undefined,
}

impl fmt::Display for ReturnVal {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Void => f.write_str("void"),
            Self::Undefined => f.write_str("undefined"),
            Self::Scalar(scalar) => write!(f, "{scalar}"),
            Self::Ptr {
                target: None,
                offset: 0,
                ..
            } => f.write_str("null"),
            Self::Ptr { target, offset, .. } => write!(f, "ptr({target:?}+{offset})"),
            Self::Bytes(bytes) => {
                f.write_str("bytes[")?;
                for (index, byte) in bytes.iter().enumerate() {
                    if index > 0 {
                        f.write_str(" ")?;
                    }
                    match byte {
                        RefineByte::Undefined => f.write_str("**")?,
                        RefineByte::Bits { init: 0, .. } => f.write_str("??")?,
                        RefineByte::Bits { value, init: 0xff } => write!(f, "{value:02x}")?,
                        RefineByte::Bits { value, init } => {
                            write!(f, "{:02x}/{init:02x}", value & init)?
                        }
                        RefineByte::Ptr {
                            target,
                            offset,
                            index,
                        } => {
                            write!(f, "ptr({target:?}+{offset})[{index}]")?;
                        }
                    }
                }
                f.write_str("]")
            }
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum TraceEvent {
    VolatileRead {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
    },
    VolatileWrite {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
        bytes: Vec<RefineByte>,
    },
    AtomicRead {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
        order: String,
    },
    AtomicWrite {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
        bytes: Vec<RefineByte>,
        order: String,
    },
    AtomicUpdate {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
        order: String,
    },
    CompareExchange {
        target: Option<PtrTarget>,
        offset: u64,
        size: u64,
        order: String,
    },
    Fence {
        order: String,
    },
    External {
        what: String,
        bytes: Vec<RefineByte>,
    },
}

#[derive(Debug, Clone)]
pub struct RefineResult {
    pub outcome: Outcome,
    pub globals: Vec<(String, Vec<RefineByte>)>,
    pub trace: Vec<TraceEvent>,
    /// Further runs, one for each other choice of undefined values.
    pub alternatives: Vec<RefineResult>,
    /// The choices did not cover every value.
    pub sampled: bool,
}

/// Alive2-style bit-level undef/init refinement check:
/// every bit initialized in `source` must be initialized with the same value
/// in `target`; uninitialized/padding bits in `source` allow anything in `target`.
pub fn refine_bytes_match(source: &[RefineByte], target: &[RefineByte]) -> bool {
    if source.len() != target.len() {
        return false;
    }
    source.iter().zip(target).all(|(s, t)| match (s, t) {
        (RefineByte::Bits { init: 0, .. }, _) => true,
        (RefineByte::Undefined, RefineByte::Bits { init, .. }) => *init == 0xFF,
        (RefineByte::Undefined, RefineByte::Ptr { .. } | RefineByte::Undefined) => true,
        (
            RefineByte::Bits {
                value: sv,
                init: si,
            },
            RefineByte::Bits {
                value: tv,
                init: ti,
            },
        ) => (ti & si) == *si && (tv & si) == (sv & si),
        (
            RefineByte::Ptr {
                target: st,
                offset: so,
                index: sx,
            },
            RefineByte::Ptr {
                target: tt,
                offset: to,
                index: tx,
            },
        ) => st == tt && so == to && sx == tx,
        _ => false,
    })
}

fn trace_events_refine(source: &[TraceEvent], target: &[TraceEvent]) -> Option<usize> {
    if source.len() != target.len() {
        return Some(source.len().min(target.len()));
    }
    for (i, (s, t)) in source.iter().zip(target).enumerate() {
        let ok = match (s, t) {
            (
                TraceEvent::VolatileWrite {
                    target: st,
                    offset: so,
                    size: ss,
                    bytes: sb,
                },
                TraceEvent::VolatileWrite {
                    target: tt,
                    offset: to,
                    size: ts,
                    bytes: tb,
                },
            ) => st == tt && so == to && ss == ts && refine_bytes_match(sb, tb),
            (
                TraceEvent::AtomicWrite {
                    target: st,
                    offset: so,
                    size: ss,
                    bytes: sb,
                    order: sr,
                },
                TraceEvent::AtomicWrite {
                    target: tt,
                    offset: to,
                    size: ts,
                    bytes: tb,
                    order: tr,
                },
            ) => st == tt && so == to && ss == ts && sr == tr && refine_bytes_match(sb, tb),
            (
                TraceEvent::External {
                    what: source,
                    bytes: sb,
                },
                TraceEvent::External {
                    what: target,
                    bytes: tb,
                },
            ) => source == target && refine_bytes_match(sb, tb),
            _ => s == t,
        };
        if !ok {
            return Some(i);
        }
    }
    None
}

pub fn refine_state_mismatch(source: &RefineResult, target: &RefineResult) -> Option<String> {
    if let (Ok(sr), Ok(tr)) = (&source.outcome, &target.outcome) {
        let ret_ok = match (sr, tr) {
            (ReturnVal::Void, ReturnVal::Void) => true,
            (ReturnVal::Undefined, ReturnVal::Scalar(_) | ReturnVal::Undefined) => true,
            (ReturnVal::Scalar(a), ReturnVal::Scalar(b)) => a.same_for_refinement(b),
            (
                ReturnVal::Ptr {
                    target: st,
                    offset: so,
                    width: sw,
                },
                ReturnVal::Ptr {
                    target: tt,
                    offset: to,
                    width: tw,
                },
            ) => st == tt && so == to && sw == tw,
            (ReturnVal::Bytes(sb), ReturnVal::Bytes(tb)) => refine_bytes_match(sb, tb),
            _ => false,
        };
        if !ret_ok {
            return Some(format!("return mismatch: source {sr}, target {tr}"));
        }
    }
    if let Some(idx) = trace_events_refine(&source.trace, &target.trace) {
        return Some(format!(
            "observable trace mismatch at event {idx}: source {:?}, target {:?}",
            source.trace.get(idx),
            target.trace.get(idx)
        ));
    }
    for (index, (name, src_bytes)) in source.globals.iter().enumerate() {
        let occurrence = source.globals[..index]
            .iter()
            .filter(|(n, _)| n == name)
            .count();
        match target
            .globals
            .iter()
            .filter(|(n, _)| n == name)
            .nth(occurrence)
        {
            Some((_, tgt_bytes)) => {
                if !refine_bytes_match(src_bytes, tgt_bytes) {
                    return Some(format!("global @{name} memory mismatch"));
                }
            }
            None => return Some(format!("global @{name} missing in target")),
        }
    }
    None
}

/// Optional runtime observation hook for checking analysis facts against
/// dynamic interpreter executions. Passing no observer via [`Interpreter::run`]
/// incurs only a single branch check per hook site.
pub trait Observer {
    fn on_convert(
        &mut self,
        _node: NodeId,
        _kind: ConversionKind,
        _semantics: ConversionSema,
        _value: &Int,
        _to: IntType,
    ) {
    }
    fn on_value_int(&mut self, _node: NodeId, _value: &Int) {}
    fn on_loop_scope_enter(&mut self, _id: BindingId) {}
    fn on_loop_enter(&mut self, _id: BindingId) {}
    fn on_loop_cond_begin(&mut self, _id: BindingId) {}
    fn on_loop_cond_end(&mut self, _id: BindingId) {}
    fn on_loop_iter(&mut self, _id: BindingId) {}
    fn on_loop_exit(&mut self, _id: BindingId, _normal: bool) {}
    fn on_binding_init(&mut self, _id: BindingId, _value: Option<&Scalar>) {}
    fn on_binding_read(&mut self, _id: BindingId, _value: Option<&Scalar>) {}
    fn on_binding_write(&mut self, _id: BindingId, _site: NodeId, _value: Option<&Scalar>) {}
    fn on_binding_addr_taken(&mut self, _id: BindingId) {}
    fn on_call_enter(&mut self) {}
    fn on_call_exit(&mut self) {}
    fn on_fallthrough(&mut self, _function: BindingId) {}
}

fn val_to_scalar(val: &Val) -> Option<Scalar> {
    match val {
        Val::Int(int) => Some(Scalar::Int(int.to_int())),
        Val::Float(float) => Some(Scalar::Float(*float)),
        Val::Ptr(_) | Val::Bytes(_) | Val::Undefined => None,
    }
}

type ValOutcome = Result<Option<Val>, Stop>;

enum Flow {
    Next,
    Break(BindingId),
    Continue(BindingId),
    Goto(BindingId),
    Leave(BindingId),
    Return(Option<Val>),
}

#[derive(Clone, Copy)]
enum JumpStep {
    Index(usize),
    Then,
    Else,
}

enum ResolvedPlace {
    Memory {
        alloc: AllocId,
        offset: u64,
        size: u64,
    },
    Swizzle {
        alloc: AllocId,
        offsets: Vec<u64>,
        lane_size: usize,
        size: usize,
        vector: Range<u64>,
    },
    BitField {
        alloc: AllocId,
        unit_offset: u64,
        unit_size: u64,
        bit_offset: u64,
        width: u32,
        endian: slate_ir::target_info::Endian,
    },
    Reversed {
        alloc: AllocId,
        offset: u64,
        size: u64,
        unit: u64,
    },
    Function(BindingId),
}

#[derive(Debug, Clone)]
enum SlotState {
    Uninit,
    Init(Val),
}

enum SlotMap {
    Empty,
    Dense { base: u32, table: Vec<u32> },
    Sparse(HashMap<BindingId, u32>),
}

impl SlotMap {
    #[inline]
    fn get(&self, id: BindingId) -> Option<usize> {
        match self {
            Self::Empty => None,
            Self::Dense { base, table } => {
                let idx = id.0.checked_sub(*base)? as usize;
                let slot = *table.get(idx)?;
                (slot != u32::MAX).then_some(slot as usize)
            }
            Self::Sparse(map) => map.get(&id).map(|&slot| slot as usize),
        }
    }
}

struct FunctionPlan {
    slot_map: SlotMap,
    slot_count: usize,
}

impl FunctionPlan {
    fn build(module: &Module, function: &Function) -> Self {
        let Some(body) = &function.body else {
            return Self {
                slot_map: SlotMap::Empty,
                slot_count: 0,
            };
        };
        let is_scalar = |ty: &Type| int_type(module, ty).is_ok() || float_type(module, ty).is_ok();
        let mut scan = PlanScan {
            is_scalar: &is_scalar,
            candidates: Vec::new(),
            mem_only: HashSet::new(),
        };
        if let Parameters::Prototype { fixed, .. } = &function.parameters {
            for p in fixed {
                if is_scalar(&p.ty) && !p.access.atomic {
                    scan.candidates.push(p.value.id);
                }
            }
        }
        walk_function_body_ref(body, &mut scan);
        let mut eligible: Vec<BindingId> = scan
            .candidates
            .into_iter()
            .filter(|id| !scan.mem_only.contains(id))
            .collect();
        eligible.sort_by_key(|id| id.0);
        eligible.dedup();
        if eligible.is_empty() {
            return Self {
                slot_map: SlotMap::Empty,
                slot_count: 0,
            };
        }
        let min_id = eligible[0].0;
        let max_id = eligible[eligible.len() - 1].0;
        let span = max_id - min_id;
        let slot_map = if span <= 1024 {
            let mut table = vec![u32::MAX; (span + 1) as usize];
            for (slot, id) in eligible.iter().enumerate() {
                table[(id.0 - min_id) as usize] = slot as u32;
            }
            SlotMap::Dense {
                base: min_id,
                table,
            }
        } else {
            let mut map = HashMap::with_capacity(eligible.len());
            for (slot, id) in eligible.iter().enumerate() {
                map.insert(*id, slot as u32);
            }
            SlotMap::Sparse(map)
        };
        Self {
            slot_map,
            slot_count: eligible.len(),
        }
    }
}

fn root_binding_place(place: &Place) -> Option<BindingId> {
    match &place.kind {
        PlaceKind::Binding(id) => Some(*id),
        PlaceKind::Field { base, .. }
        | PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Lane { base, .. }
        | PlaceKind::Swizzle { base, .. } => root_binding_place(base),
        PlaceKind::Index { base, .. } => root_binding_value(base),
        _ => None,
    }
}

fn root_binding_value(value: &Value) -> Option<BindingId> {
    match &value.node.value {
        ValueKind::Read { place, .. }
        | ValueKind::ArrayDecay { place, .. }
        | ValueKind::FunctionDecay { place }
        | ValueKind::AddressOf(place) => root_binding_place(place),
        ValueKind::Copy { operand, .. } => root_binding_value(operand),
        _ => None,
    }
}

struct PlanScan<'a> {
    is_scalar: &'a dyn Fn(&Type) -> bool,
    candidates: Vec<BindingId>,
    mem_only: HashSet<BindingId>,
}

impl PlanScan<'_> {
    fn forbid_place(&mut self, place: &Place) {
        if let Some(id) = root_binding_place(place) {
            self.mem_only.insert(id);
        }
    }
}

impl ReadVisitor for PlanScan<'_> {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Let(var) => {
                if var.storage == StorageDuration::Automatic
                    && var.alignment.is_none()
                    && var.cleanup.is_none()
                    && !var.byref
                    && !var.access.atomic
                    && !var.access.volatile
                    && !matches!(var.auto_init, Some(AutoInit::Pattern(_)))
                    && (self.is_scalar)(&var.ty)
                {
                    self.candidates.push(var.id);
                } else {
                    self.mem_only.insert(var.id);
                }
            }
            Statement::Temporary { id, ty, .. } => {
                if (self.is_scalar)(ty) {
                    self.candidates.push(*id);
                } else {
                    self.mem_only.insert(*id);
                }
            }
            Statement::Write {
                place, ordering, ..
            } if ordering.is_some() || place.access.volatile => self.forbid_place(place),
            Statement::OmpParallel(parallel) => {
                self.mem_only
                    .extend(parallel.shared.iter().map(|shared| shared.binding));
                self.mem_only
                    .extend(parallel.private.iter().map(|private| private.original));
            }
            Statement::OmpFor(omp) => {
                self.mem_only
                    .extend(omp.private.iter().map(|private| private.original));
            }
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::AddressOf(place)
            | ValueKind::ArrayDecay { place, .. }
            | ValueKind::FunctionDecay { place }
            | ValueKind::CompareExchange { place, .. }
            | ValueKind::VaStart { list: place, .. }
            | ValueKind::VaArg { list: place, .. }
            | ValueKind::VaEnd { list: place, .. } => self.forbid_place(place),
            ValueKind::VaCopy {
                destination,
                source,
                ..
            } => {
                self.forbid_place(destination);
                self.forbid_place(source);
            }
            ValueKind::Read { place, ordering } if ordering.is_some() || place.access.volatile => {
                self.forbid_place(place)
            }
            ValueKind::Store {
                place, ordering, ..
            } if ordering.is_some() || place.access.volatile => self.forbid_place(place),
            ValueKind::Update {
                place, ordering, ..
            } if ordering.is_some() || place.access.volatile => self.forbid_place(place),
            ValueKind::Overflow { result, .. } => {
                if let Some(place) = result.place() {
                    self.forbid_place(place);
                }
            }
            _ => {}
        }
    }

    fn place(&mut self, place: &Place) {
        match &place.kind {
            PlaceKind::Field { base, .. }
            | PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Lane { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.forbid_place(base),
            PlaceKind::Index { base, .. } => {
                if let Some(id) = root_binding_value(base) {
                    self.mem_only.insert(id);
                }
            }
            _ => {}
        }
    }

    fn capture(&mut self, binding: BindingId, _kind: CaptureKind) {
        self.mem_only.insert(binding);
    }
}

#[derive(Default)]
struct Frame {
    serial: u64,
    plan: Option<usize>,
    trampolines: HashMap<BindingId, BindingId>,
    slots: Vec<SlotState>,
    slot_log: Vec<usize>,
    slot_scopes: Vec<usize>,
    locals: HashMap<BindingId, AllocId>,
    allocs: Vec<AllocId>,
    scopes: Vec<usize>,
    old: Vec<Val>,
    sequencing: SequencingState,
    varargs: Option<AllocId>,
    va_cursors: Vec<AllocId>,
    allocas: Vec<AllocId>,
    extents: HashMap<BindingId, u64>,
    first_cleanup: usize,
}

impl Frame {
    fn reset(&mut self, plan: Option<usize>, slot_count: usize) {
        self.plan = plan;
        self.slots.clear();
        self.slots.resize(slot_count, SlotState::Uninit);
        self.slot_log.clear();
        self.slot_scopes.clear();
        self.locals.clear();
        self.allocs.clear();
        self.scopes.clear();
        self.old.clear();
        self.extents.clear();
        self.trampolines.clear();
        self.sequencing.reset();
    }

    fn record_alloc(&mut self, id: AllocId) {
        self.allocs.push(id);
    }

    fn push_scope(&mut self) {
        self.scopes.push(self.allocs.len());
        self.slot_scopes.push(self.slot_log.len());
    }

    fn pop_scope(&mut self, memory: &mut Memory) {
        if let Some(mark) = self.scopes.pop() {
            for id in self.allocs.drain(mark..) {
                memory.free(id);
            }
        }
        if let Some(mark) = self.slot_scopes.pop() {
            for slot in self.slot_log.drain(mark..) {
                self.slots[slot] = SlotState::Uninit;
            }
        }
    }

    fn free_all(&mut self, memory: &mut Memory) {
        for id in self.allocs.drain(..) {
            memory.free(id);
        }
        self.scopes.clear();
        self.slot_log.clear();
        self.slot_scopes.clear();
        self.locals.clear();
        self.old.clear();
    }
}

pub struct Interpreter<'m> {
    module: &'m Module,
    functions: HashMap<BindingId, &'m Function>,
    bound_symbols: HashMap<BindingId, BindingId>,
    constructors: Vec<&'m Function>,
    nested: HashMap<BindingId, &'m NestedFunction>,
    closures: HashMap<BindingId, Closure<'m>>,
    plans: Vec<FunctionPlan>,
    planned: Vec<&'m Function>,
    plan_index: HashMap<BindingId, usize>,
    frame_pool: Vec<Frame>,
    memory: Memory,
    varargs: HashMap<AllocId, Vec<(&'m Type, Val)>>,
    memory_dirty: bool,
    cleanups: Vec<&'m Statement>,
    frame: Frame,
    callers: Vec<Frame>,
    seh: seh::SehState<'m>,
    jumps: jumps::JumpState<'m>,
    thread: openmp::ThreadState<'m>,
    team: openmp::TeamState,
    reversed_members: bool,
    fuel: u64,
    depth: u32,
    initial_rounding: Round,
    rounding_mode: Round,
    fuse_contraction: bool,
    saw_contractible: bool,
    counter: u64,
    trace: Option<Vec<TraceEvent>>,
    trace_local_ids: HashMap<AllocId, u32>,
}

impl<'m> Interpreter<'m> {
    pub fn new(module: &'m Module) -> Self {
        let bound_symbols = symbols::bound_symbols(module);
        let mut functions: HashMap<BindingId, &Function> = module
            .functions
            .iter()
            .map(|function| (function.value.id, &function.value))
            .collect();
        for (id, target) in &bound_symbols {
            if let Some(&target) = functions.get(target) {
                functions.insert(*id, target);
            }
        }
        Self {
            functions,
            bound_symbols,
            constructors: symbols::constructors(module),
            ..Self::hollow(module)
        }
    }

    /// An interpreter that has yet to receive its state.
    fn hollow(module: &'m Module) -> Self {
        Self {
            module,
            functions: HashMap::new(),
            bound_symbols: HashMap::new(),
            constructors: Vec::new(),
            nested: HashMap::new(),
            closures: HashMap::new(),
            plans: Vec::new(),
            planned: Vec::new(),
            plan_index: HashMap::new(),
            frame_pool: Vec::new(),
            memory: Memory::new(),
            varargs: HashMap::new(),
            memory_dirty: false,
            cleanups: Vec::new(),
            frame: Frame::default(),
            callers: Vec::new(),
            seh: seh::SehState::default(),
            jumps: jumps::JumpState::default(),
            thread: openmp::ThreadState::default(),
            team: openmp::TeamState::default(),
            reversed_members: storage_order::has_reversed_members(module),
            fuel: FUEL,
            depth: 0,
            initial_rounding: Round::NearestTiesToEven,
            rounding_mode: Round::NearestTiesToEven,
            fuse_contraction: false,
            saw_contractible: false,
            counter: 0,
            trace: None,
            trace_local_ids: HashMap::new(),
        }
    }

    fn ensure_plan(&mut self, function: &'m Function) -> usize {
        if let Some(&idx) = self.plan_index.get(&function.id) {
            return idx;
        }
        let idx = self.plans.len();
        self.plans.push(FunctionPlan::build(self.module, function));
        self.planned.push(function);
        if let Some(body) = &function.body {
            self.register_nested(body);
        }
        self.plan_index.insert(function.id, idx);
        idx
    }

    #[inline]
    fn slot_of(&self, id: BindingId) -> Option<usize> {
        let plan_idx = self.frame.plan?;
        self.plans[plan_idx].slot_map.get(id)
    }

    #[cfg(test)]
    pub fn set_rounding_mode(&mut self, mode: Round) {
        self.initial_rounding = mode;
        self.rounding_mode = mode;
    }

    pub fn set_fuse_contraction(&mut self, fuse: bool) {
        self.fuse_contraction = fuse;
    }

    pub fn saw_contractible(&self) -> bool {
        self.saw_contractible
    }

    fn effective_round(&self, rounding: Rounding) -> Round {
        match rounding {
            Rounding::NearestEven => Round::NearestTiesToEven,
            Rounding::Environment => self.rounding_mode,
        }
    }

    pub fn parameter_types(&self, function: &Function) -> Result<Vec<ScalarType>, Stop> {
        match &function.parameters {
            Parameters::Prototype {
                fixed,
                variadic: false,
            } => fixed
                .iter()
                .map(|parameter| self.scalar_type(&parameter.ty))
                .collect(),
            Parameters::Unprototyped if function.body.is_some() => Ok(Vec::new()),
            _ => unsupported(format!("unprototyped or variadic @{}", function.name)),
        }
    }

    pub fn return_type(&self, function: &Function) -> Result<Option<ScalarType>, Stop> {
        match &function.return_type {
            None | Some(Type::Void) => Ok(None),
            Some(ty) => self.scalar_type(ty).map(Some),
        }
    }

    /// Returns true if `function`'s return type can be executed and compared by `run_refine`.
    pub fn supports_refine_return(&self, function: &Function) -> bool {
        match &function.return_type {
            None | Some(Type::Void) => true,
            Some(ty) => self.scalar_type(ty).is_ok() || layout_of(self.module, ty).is_ok(),
        }
    }

    pub fn run(&mut self, function: &'m Function, arguments: Vec<Scalar>) -> Outcome {
        choices::merge(self.explore(function, &arguments))
    }

    pub fn run_observed(
        &mut self,
        function: &'m Function,
        arguments: Vec<Scalar>,
        observer: &mut dyn Observer,
    ) -> Outcome {
        let mut obs = Some(observer);
        self.memory.choices = Default::default();
        self.run_inner(function, &arguments, &mut obs)
    }

    fn alloc_target(&mut self, id: AllocId) -> PtrTarget {
        if let Some(global) = self.module.globals.iter().find(|g| {
            matches!(
                self.memory.globals.get(&g.variable.id),
                Some(GlobalSlot::Alloc(a)) if *a == id
            )
        }) {
            return PtrTarget::Global(global.variable.name.clone());
        }
        if let Some((&binding, _)) = self.memory.statics.iter().find(|&(_, &a)| a == id) {
            return PtrTarget::Static(binding.0);
        }
        if let Some(alloc) = self.memory.get(id)
            && !alloc.live
        {
            return PtrTarget::Dangling;
        }
        let next = self.trace_local_ids.len() as u32;
        let seq = *self.trace_local_ids.entry(id).or_insert(next);
        PtrTarget::Local(seq)
    }

    fn refine_prov(&mut self, prov: Provenance) -> PtrTarget {
        match prov {
            Provenance::Alloc(id) => self.alloc_target(id),
            Provenance::Function(id) => self
                .functions
                .get(&id)
                .map(|f| PtrTarget::Function(f.name.clone()))
                .unwrap_or_else(|| PtrTarget::Function(format!("%{}", id.0))),
            Provenance::Label(id) => PtrTarget::Label(id.0),
        }
    }

    fn refine_bytes(&mut self, raw: &[Byte]) -> Vec<RefineByte> {
        raw.iter()
            .map(|byte| match *byte {
                Byte::Undef => RefineByte::Undefined,
                Byte::Bits { value, init } => RefineByte::Bits { value, init },
                Byte::Ptr {
                    prov,
                    offset,
                    index,
                } => RefineByte::Ptr {
                    target: self.refine_prov(prov),
                    offset,
                    index,
                },
            })
            .collect()
    }

    fn return_value(&mut self, val: Option<Val>) -> ReturnVal {
        match val {
            None => ReturnVal::Void,
            Some(Val::Undefined) => ReturnVal::Undefined,
            Some(Val::Int(int)) => ReturnVal::Scalar(Scalar::Int(int.to_int())),
            Some(Val::Float(float)) => ReturnVal::Scalar(Scalar::Float(float)),
            Some(Val::Ptr(ptr)) => ReturnVal::Ptr {
                target: ptr.prov.map(|p| self.refine_prov(p)),
                offset: ptr.offset,
                width: ptr.width,
            },
            Some(Val::Bytes(bytes)) => ReturnVal::Bytes(self.refine_bytes(&bytes)),
        }
    }

    fn resolved_target_info(&mut self, resolved: &ResolvedPlace) -> (Option<PtrTarget>, u64, u64) {
        match *resolved {
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            }
            | ResolvedPlace::Reversed {
                alloc,
                offset,
                size,
                ..
            } => (Some(self.alloc_target(alloc)), offset, size),
            ResolvedPlace::Swizzle {
                alloc, ref vector, ..
            } => (
                Some(self.alloc_target(alloc)),
                vector.start,
                vector.end - vector.start,
            ),
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                unit_size,
                ..
            } => (Some(self.alloc_target(alloc)), unit_offset, unit_size),
            ResolvedPlace::Function(id) => (
                Some(
                    self.functions
                        .get(&id)
                        .map(|f| PtrTarget::Function(f.name.clone()))
                        .unwrap_or_else(|| PtrTarget::Function(format!("%{}", id.0))),
                ),
                0,
                0,
            ),
        }
    }

    fn record_trace_write(
        &mut self,
        resolved: &ResolvedPlace,
        ty: &Type,
        val: &Val,
        volatile: bool,
        ordering: Option<&Atomicity>,
    ) {
        if self.trace.is_none() || (!volatile && ordering.is_none()) {
            return;
        }
        let raw = match resolved {
            ResolvedPlace::Swizzle { alloc, vector, .. } => {
                self.record_trace_read(resolved, volatile, ordering);
                self.memory.get(*alloc).and_then(|allocation| {
                    let range = vector.start as usize..vector.end as usize;
                    allocation.bytes.get(range).map(<[Byte]>::to_vec)
                })
            }
            _ => self.memory.encode_val(self.module, ty, val).ok(),
        };
        let Some(raw) = raw else {
            return;
        };
        let bytes = self.refine_bytes(&raw);
        let (target, offset, size) = self.resolved_target_info(resolved);
        if let Some(trace) = &mut self.trace {
            if let Some(atomicity) = ordering {
                trace.push(TraceEvent::AtomicWrite {
                    target,
                    offset,
                    size,
                    bytes,
                    order: format!("{:?}", atomicity.order),
                });
            } else {
                trace.push(TraceEvent::VolatileWrite {
                    target,
                    offset,
                    size,
                    bytes,
                });
            }
        }
    }

    fn record_trace_read(
        &mut self,
        resolved: &ResolvedPlace,
        volatile: bool,
        ordering: Option<&Atomicity>,
    ) {
        if self.trace.is_none() || (!volatile && ordering.is_none()) {
            return;
        }
        let (target, offset, size) = self.resolved_target_info(resolved);
        if let Some(trace) = &mut self.trace {
            if let Some(atomicity) = ordering {
                trace.push(TraceEvent::AtomicRead {
                    target,
                    offset,
                    size,
                    order: format!("{:?}", atomicity.order),
                });
            } else {
                trace.push(TraceEvent::VolatileRead {
                    target,
                    offset,
                    size,
                });
            }
        }
    }

    fn snapshot_globals(&mut self) -> Vec<(String, Vec<RefineByte>)> {
        if self.memory.globals.is_empty() {
            return Vec::new();
        }
        let mut items: Vec<(String, AllocId)> = self
            .module
            .globals
            .iter()
            .filter(|g| !self.bound_symbols.contains_key(&g.variable.id))
            .filter_map(|g| match self.memory.globals.get(&g.variable.id) {
                Some(GlobalSlot::Alloc(id)) => Some((g.variable.name.clone(), *id)),
                _ => None,
            })
            .collect();
        items.sort_by(|a, b| a.0.cmp(&b.0));
        items
            .into_iter()
            .filter_map(|(name, id)| {
                let raw = self.memory.get(id)?.bytes.clone();
                Some((name, self.refine_bytes(&raw)))
            })
            .collect()
    }

    pub fn run_refine(&mut self, function: &'m Function, arguments: Vec<Scalar>) -> RefineResult {
        self.trace = Some(Vec::new());
        self.explore(function, &arguments)
    }

    fn run_inner_val(
        &mut self,
        function: &'m Function,
        arguments: &[Scalar],
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        self.fuel = FUEL;
        self.depth = 0;
        self.counter = 0;
        self.seh = seh::SehState::default();
        self.jumps = jumps::JumpState::default();
        self.thread = openmp::ThreadState::default();
        self.team = openmp::TeamState::default();
        self.rounding_mode = self.initial_rounding;
        self.cleanups.clear();
        self.closures.clear();
        self.frame.reset(None, 0);
        if self.memory_dirty {
            let choices = std::mem::take(&mut self.memory.choices);
            self.memory = Memory::new();
            self.memory.choices = choices;
            self.memory_dirty = false;
        }
        self.saw_contractible = false;
        if !self.module.globals.is_empty() {
            self.memory_dirty = true;
            self.init_globals();
        }
        let arguments = arguments
            .iter()
            .map(|arg| match arg {
                Scalar::Int(int) => Val::Int(FastInt::from_int(int)),
                Scalar::Float(float) => Val::Float(*float),
            })
            .collect();
        self.run_constructors(obs)?;
        self.call(function, arguments, &[], obs)
    }

    fn run_inner(
        &mut self,
        function: &'m Function,
        arguments: &[Scalar],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Outcome {
        self.trace_local_ids.clear();
        let result = self.run_inner_val(function, arguments, obs)?;
        if result.is_none()
            && let Some(ty) = &function.return_type
            && !matches!(resolve_type(self.module, ty)?, Type::Void)
        {
            return Err(Stop::Ub {
                kind: UbKind::MissingReturn,
                at: Site {
                    op: format!("@{}", function.name),
                    loc: None,
                },
            });
        }
        Ok(self.return_value(result))
    }

    fn init_globals(&mut self) {
        let mut pending = Vec::new();
        for global in &self.module.globals {
            if (!global.definition && !global.common)
                || self.bound_symbols.contains_key(&global.variable.id)
            {
                continue;
            }
            let layout = match self.object_layout(&global.variable) {
                Ok(layout) => layout,
                Err(Stop::Unsupported(msg)) => {
                    self.memory
                        .globals
                        .insert(global.variable.id, GlobalSlot::Deferred(msg));
                    continue;
                }
                Err(other) => {
                    self.memory
                        .globals
                        .insert(global.variable.id, GlobalSlot::Deferred(other.to_string()));
                    continue;
                }
            };
            let align = global
                .variable
                .alignment
                .unwrap_or(layout.align)
                .max(layout.align);
            match self.memory.alloc(layout.size, align, Byte::zero(), false) {
                Ok(id) => {
                    self.memory
                        .globals
                        .insert(global.variable.id, GlobalSlot::Alloc(id));
                    pending.push((id, global));
                }
                Err(stop) => {
                    self.memory
                        .globals
                        .insert(global.variable.id, GlobalSlot::Deferred(stop.to_string()));
                }
            }
        }
        self.bind_global_symbols();
        for (id, global) in pending {
            if let Some(init) = &global.variable.initializer {
                let mut no_obs = None;
                match self.eval_val(init, &mut no_obs).and_then(|val| match val {
                    Some(val) => {
                        self.init_alloc(id, &global.variable.ty, &val, site(init, "global-init"))
                    }
                    None => unsupported(format!(
                        "void initializer for global {}",
                        global.variable.name
                    )),
                }) {
                    Ok(()) => {}
                    Err(stop) => {
                        self.memory
                            .globals
                            .insert(global.variable.id, GlobalSlot::Deferred(stop.to_string()));
                        continue;
                    }
                }
            }
            if global.variable.is_const
                && let Some(alloc) = self.memory.get_mut(id)
            {
                alloc.readonly = true;
            }
        }
    }
}

fn is_relaxed(order: &MemoryOrder) -> bool {
    matches!(order, MemoryOrder::Relaxed)
}

fn peel_contractible_mul(
    value: &Value,
    outer_rounding: Rounding,
) -> Option<(&Value, &Value, bool)> {
    match &value.node.value {
        ValueKind::Copy { operand, .. } => peel_contractible_mul(operand, outer_rounding),
        ValueKind::Unary {
            op: UnaryArithOp::Neg,
            operand,
            semantics: ArithSema::Exact,
        } => peel_contractible_mul(operand, outer_rounding).map(|(a, b, neg)| (a, b, !neg)),
        ValueKind::Unary {
            op: UnaryArithOp::Neg,
            operand,
            semantics: ArithSema::Floating { floating, .. },
        } if floating.rounding == outer_rounding => {
            peel_contractible_mul(operand, outer_rounding).map(|(a, b, neg)| (a, b, !neg))
        }
        ValueKind::Arith {
            op: ArithOp::Mul,
            left,
            right,
            semantics: ArithSema::Floating { floating, contract },
        } if *contract != Contraction::Off && floating.rounding == outer_rounding => {
            Some((left, right, false))
        }
        _ => None,
    }
}

fn unsupported<T>(what: impl Into<String>) -> Result<T, Stop> {
    Err(Stop::Unsupported(what.into()))
}

fn unsigned_bits(int: &Int) -> BigInt {
    if int.value.sign() == num_bigint::Sign::Minus {
        &int.value + (BigInt::from(1) << int.ty.width)
    } else {
        int.value.clone()
    }
}

fn site(value: &Value, op: impl fmt::Display) -> Site {
    Site {
        op: format!("{op}<{}>", value.ty),
        loc: Some(value.node.expansion),
    }
}

fn overflowed(exact: BigInt, ty: IntType, overflow: Overflow, at: Site) -> Result<BigInt, Stop> {
    if ty.fits(&exact) {
        return Ok(exact);
    }
    match overflow {
        Overflow::Wrap => Ok(ty.wrap(&exact)),
        Overflow::Undefined => Err(Stop::Ub {
            kind: UbKind::SignedOverflow,
            at,
        }),
        Overflow::Trap => Err(Stop::Trap { at }),
    }
}

pub fn int_type(module: &Module, ty: &Type) -> Result<IntType, Stop> {
    match ty {
        Type::Bool => Ok(IntType {
            width: 1,
            signed: false,
            boolean: true,
            bit_precise: false,
        }),
        Type::Numeric(NumericType::Integer {
            width,
            signed,
            bit_precise,
        }) if *width > 0 => Ok(IntType {
            width: *width,
            signed: *signed,
            boolean: false,
            bit_precise: *bit_precise,
        }),
        Type::FixedPoint(fixed) => Ok(IntType {
            width: fixed.width,
            signed: fixed.signed,
            boolean: false,
            bit_precise: false,
        }),
        Type::Defined(id) => {
            let Some(definition) = module.types.iter().find(|t| t.value.id == *id) else {
                return unsupported(format!("undefined type @type{}", id.0));
            };
            match &definition.kind {
                TypeDefinitionKind::Alias(ty) => int_type(module, ty),
                TypeDefinitionKind::Enum {
                    underlying: Some(ty),
                    ..
                } => int_type(module, ty),
                TypeDefinitionKind::Enum {
                    underlying: None, ..
                }
                | TypeDefinitionKind::Record { .. } => unsupported(format!("type @type{}", id.0)),
            }
        }
        Type::Void
        | Type::Numeric(_)
        | Type::Complex(_)
        | Type::Imaginary(_)
        | Type::Vector { .. }
        | Type::VaList
        | Type::Sizeless(_)
        | Type::Pointer { .. }
        | Type::BlockPointer { .. }
        | Type::Array { .. }
        | Type::VariableArray { .. }
        | Type::Function { .. } => unsupported(format!("type {ty}")),
    }
}

impl<'m> Interpreter<'m> {
    fn int_type(&self, ty: &Type) -> Result<IntType, Stop> {
        int_type(self.module, ty)
    }

    fn float_type(&self, ty: &Type) -> Result<FloatType, Stop> {
        float_type(self.module, ty)
    }

    fn scalar_type(&self, ty: &Type) -> Result<ScalarType, Stop> {
        if let Ok(int_ty) = int_type(self.module, ty) {
            return Ok(ScalarType::Int(int_ty));
        }
        if let Ok(format) = float_type(self.module, ty) {
            return Ok(ScalarType::Float(format));
        }
        unsupported(format!("type {ty}"))
    }

    fn burn(&mut self) -> Result<(), Stop> {
        self.fuel = self.fuel.checked_sub(1).ok_or(Stop::OutOfFuel)?;
        Ok(())
    }

    fn alloc_local(
        &mut self,
        id: BindingId,
        ty: &Type,
        align_override: Option<u64>,
        fill: Byte,
    ) -> Result<AllocId, Stop> {
        self.memory_dirty = true;
        let layout = self.layout(ty)?;
        self.alloc_object(id, ty, layout, align_override, fill)
    }

    fn alloc_object(
        &mut self,
        id: BindingId,
        ty: &Type,
        layout: Layout,
        align_override: Option<u64>,
        fill: Byte,
    ) -> Result<AllocId, Stop> {
        self.memory_dirty = true;
        if let Some(&existing) = self.frame.locals.get(&id) {
            if self.has_runtime_size(ty) {
                self.memory.free(existing);
            } else if let Some(alloc) = self.memory.get_mut(existing)
                && alloc.live
                && !alloc.on_heap
                && alloc.bytes.len() as u64 == layout.size
            {
                alloc.bytes.fill(fill);
                return Ok(existing);
            }
        }
        let align = align_override.unwrap_or(layout.align).max(layout.align);
        let alloc = self.memory.alloc(layout.size, align, fill, false)?;
        self.frame.record_alloc(alloc);
        self.frame.locals.insert(id, alloc);
        Ok(alloc)
    }

    fn init_alloc(&mut self, alloc: AllocId, ty: &Type, val: &Val, at: Site) -> Result<(), Stop> {
        let bytes = match val {
            Val::Bytes(bytes) => bytes.clone(),
            val => self.memory.encode_val(self.module, ty, val)?,
        };
        let len = bytes.len() as u64;
        let dst = self.memory.check_write(alloc, 0, len, at)?;
        dst.copy_from_slice(&bytes);
        Ok(())
    }

    fn call(
        &mut self,
        function: &'m Function,
        arguments: Vec<Val>,
        argument_exprs: &'m [Value],
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        self.call_within(
            Environment::default(),
            function,
            arguments,
            argument_exprs,
            obs,
        )
    }

    fn call_within(
        &mut self,
        environment: Environment,
        function: &'m Function,
        arguments: Vec<Val>,
        argument_exprs: &'m [Value],
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let Some(body) = &function.body else {
            return unsupported(format!("call to undefined @{}", function.name));
        };
        let (fixed, variadic) = match &function.parameters {
            Parameters::Prototype { fixed, variadic } => (fixed.as_slice(), *variadic),
            Parameters::Unprototyped => (&[][..], false),
        };
        if arguments.len() < fixed.len()
            || (arguments.len() > fixed.len() && (!variadic || argument_exprs.is_empty()))
        {
            return unsupported(format!("argument count for @{}", function.name));
        }
        if self.depth == MAX_DEPTH {
            return Err(Stop::OutOfFuel);
        }
        self.burn()?;
        let plan_idx = self.ensure_plan(function);
        let slot_count = self.plans[plan_idx].slot_count;
        let mut frame = self.frame_pool.pop().unwrap_or_default();
        frame.reset(Some(plan_idx), slot_count);
        self.jumps.frames += 1;
        frame.serial = self.jumps.frames;
        frame.first_cleanup = self.cleanups.len();
        frame.locals.extend(environment.locals);
        frame.extents.extend(environment.extents);
        let caller = std::mem::replace(&mut self.frame, frame);
        self.callers.push(caller);
        let result = (|| {
            if let Some(o) = obs.as_deref_mut() {
                o.on_call_enter();
            }
            let mut arguments = arguments.into_iter();
            for (parameter, argument) in fixed.iter().zip(&mut arguments) {
                if let Some(o) = obs.as_deref_mut() {
                    let s = val_to_scalar(&argument);
                    o.on_binding_init(parameter.value.id, s.as_ref());
                }
                if let Some(slot) = self.slot_of(parameter.value.id) {
                    self.frame.slots[slot] = SlotState::Init(argument);
                    self.frame.slot_log.push(slot);
                    continue;
                }
                let alloc =
                    self.alloc_local(parameter.value.id, &parameter.ty, None, Byte::UNINIT)?;
                let at = Site {
                    op: format!("param {}", parameter.value.id.0),
                    loc: None,
                };
                self.init_alloc(alloc, &parameter.ty, &argument, at)?;
            }
            if variadic {
                self.save_varargs(
                    argument_exprs
                        .iter()
                        .skip(fixed.len())
                        .zip(arguments)
                        .map(|(expr, arg)| (&expr.ty, arg))
                        .collect(),
                )?;
            }
            self.depth += 1;
            let flow = self.block(body, obs).and_then(|flow| {
                let flow = match (flow, &function.fallthrough) {
                    (Flow::Next, Some(Fallthrough::Return(value))) => {
                        Flow::Return(Some(self.require_val(value, obs)?))
                    }
                    (flow, _) => flow,
                };
                self.run_cleanups(self.frame.first_cleanup, obs)?;
                Ok(flow)
            });
            self.depth -= 1;
            if let Some(o) = obs.as_deref_mut() {
                o.on_call_exit();
            }
            flow
        })();
        self.free_varargs();
        self.free_allocas();
        self.frame.free_all(&mut self.memory);
        let caller = self.callers.pop().unwrap_or_default();
        frame = std::mem::replace(&mut self.frame, caller);
        self.frame_pool.push(frame);
        match result? {
            Flow::Return(value) => Ok(value),
            Flow::Next => {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_fallthrough(function.id);
                }
                match &function.fallthrough {
                    Some(Fallthrough::ReturnZero) => match &function.return_type {
                        Some(ty) => match self.scalar_type(ty)? {
                            ScalarType::Int(int_ty) => Ok(Some(Val::Int(FastInt::zero(int_ty)))),
                            ScalarType::Float(format) => {
                                Ok(Some(Val::Float(FloatVal::zero(format))))
                            }
                        },
                        None => Ok(None),
                    },
                    Some(
                        Fallthrough::ReturnVoid
                        | Fallthrough::UndefinedIfUsed
                        | Fallthrough::Return(_),
                    )
                    | None => Ok(None),
                    Some(Fallthrough::Undefined) => Err(Stop::Ub {
                        kind: UbKind::MissingReturn,
                        at: Site {
                            op: format!("@{}", function.name),
                            loc: None,
                        },
                    }),
                }
            }
            Flow::Break(_) | Flow::Continue(_) => {
                unsupported(format!("break or continue out of @{}", function.name))
            }
            Flow::Leave(_) => unsupported("__leave out of a function"),
            Flow::Goto(label) => Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at: Site {
                    op: format!("goto %{} in @{}", label.0, function.name),
                    loc: None,
                },
            }),
        }
    }

    fn scoped_block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let scope = self.enter_scope();
        let result = self.block(statements, obs);
        self.leave_scope(scope, result, obs)
    }

    fn run_slice_raw(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        start: usize,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        for span in &statements[start..] {
            match self.statement(span, obs)? {
                Flow::Next => {}
                flow => return Ok(flow),
            }
        }
        Ok(Flow::Next)
    }

    fn finish_goto_in_block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        mut result: Result<Flow, Stop>,
        mark: jumps::StatementMark,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        loop {
            result = match result {
                Ok(Flow::Goto(label)) => {
                    let Some(target) = self.find_label_target(label, statements) else {
                        return Ok(Flow::Goto(label));
                    };
                    self.leave_declarations(statements, &target, obs)?;
                    self.enter_jump_block(statements, &target, obs)
                }
                Err(stop @ Stop::Longjmp { .. }) => {
                    self.catch_jump(stop, mark, |call| Self::block_contains(statements, call))?;
                    self.resume_block(statements, obs)
                }
                result => return result,
            };
        }
    }

    fn finish_goto_in_if(
        &mut self,
        then_body: &'m [slate_ir::ast::Span<Statement>],
        else_body: Option<&'m [slate_ir::ast::Span<Statement>]>,
        mut flow: Flow,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        while let Flow::Goto(label) = flow {
            if let Some(target) = self.find_label_target(label, then_body) {
                flow = self.enter_jump_scoped_block(then_body, &target, obs)?;
            } else if let Some(else_body) = else_body
                && let Some(target) = self.find_label_target(label, else_body)
            {
                flow = self.enter_jump_scoped_block(else_body, &target, obs)?;
            } else {
                return Ok(Flow::Goto(label));
            }
        }
        Ok(flow)
    }

    fn block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mark = self.mark();
        let result = if self.is_resuming() {
            self.resume_block(statements, obs)
        } else {
            self.run_slice_raw(statements, 0, obs)
        };
        self.finish_goto_in_block(statements, result, mark, obs)
    }

    fn condition(
        &mut self,
        evaluation: &'m Evaluation,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<bool, Stop> {
        match self.evaluation(evaluation, obs)? {
            Some(value) => self.truth(&value),
            None => unsupported("void loop condition"),
        }
    }

    fn evaluation(
        &mut self,
        evaluation: &'m Evaluation,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        match self.block(&evaluation.statements, obs)? {
            Flow::Next => self.eval_val(&evaluation.value, obs),
            Flow::Break(_)
            | Flow::Continue(_)
            | Flow::Goto(_)
            | Flow::Leave(_)
            | Flow::Return(_) => unsupported("control flow out of an evaluation"),
        }
    }

    fn init_static(
        &mut self,
        variable: &'m Variable,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        self.memory_dirty = true;
        if !self.memory.statics.contains_key(&variable.id) {
            let layout = self.object_layout(variable)?;
            let align = variable.alignment.unwrap_or(layout.align).max(layout.align);
            let alloc = self.memory.alloc(layout.size, align, Byte::zero(), false)?;
            self.memory.statics.insert(variable.id, alloc);
            if let Some(value) = &variable.initializer {
                let val = self.require_val(value, obs)?;
                self.init_alloc(alloc, &variable.ty, &val, site(value, "static-init"))?;
            }
            if variable.is_const
                && let Some(slot) = self.memory.get_mut(alloc)
            {
                slot.readonly = true;
            }
        }
        Ok(())
    }

    fn case_int(&self, value: &'m Value) -> Result<BigInt, Stop> {
        match &value.node.value {
            ValueKind::Constant(number) => match number {
                Number::Bool(_) | Number::Integer(_) | Number::SignedInteger(_) => {
                    let ty = self.int_type(&value.ty)?;
                    let Some(fast) = FastInt::from_number(number, ty)? else {
                        return unsupported(format!("case constant does not fit {}", value.ty));
                    };
                    Ok(fast.to_int().value)
                }
                Number::FloatBits(_) | Number::DecimalFloat(_) => {
                    unsupported("non-integer case constant")
                }
            },
            _ => unsupported("non-constant case value"),
        }
    }

    fn find_switch_target(
        &self,
        switch: BindingId,
        disc: &BigInt,
        statements: &'m [slate_ir::ast::Span<Statement>],
        path: &mut Vec<JumpStep>,
        default: &mut Option<Vec<JumpStep>>,
    ) -> Result<Option<Vec<JumpStep>>, Stop> {
        for (idx, span) in statements.iter().enumerate() {
            path.push(JumpStep::Index(idx));
            match &span.value {
                Statement::Case {
                    switch: owner,
                    start,
                    end,
                    body,
                } if *owner == switch => {
                    let lo = self.case_int(start)?;
                    let hi = match end {
                        Some(end) => self.case_int(end)?,
                        None => lo.clone(),
                    };
                    if *disc >= lo && *disc <= hi {
                        return Ok(Some(path.clone()));
                    }
                    if let Some(found) =
                        self.find_switch_target(switch, disc, body, path, default)?
                    {
                        return Ok(Some(found));
                    }
                }
                Statement::Default {
                    switch: owner,
                    body,
                } if *owner == switch => {
                    *default = Some(path.clone());
                    if let Some(found) =
                        self.find_switch_target(switch, disc, body, path, default)?
                    {
                        return Ok(Some(found));
                    }
                }
                Statement::Block(body)
                | Statement::LabeledBlock { body, .. }
                | Statement::MacroExpansion { body, .. }
                | Statement::While { body, .. }
                | Statement::DoWhile { body, .. }
                | Statement::For { body, .. }
                | Statement::Label { body, .. } => {
                    if let Some(found) =
                        self.find_switch_target(switch, disc, body, path, default)?
                    {
                        return Ok(Some(found));
                    }
                }
                Statement::If {
                    then_body,
                    else_body,
                    ..
                } => {
                    path.push(JumpStep::Then);
                    let found = self.find_switch_target(switch, disc, then_body, path, default)?;
                    path.pop();
                    if found.is_some() {
                        return Ok(found);
                    }
                    if let Some(else_body) = else_body {
                        path.push(JumpStep::Else);
                        let found =
                            self.find_switch_target(switch, disc, else_body, path, default)?;
                        path.pop();
                        if found.is_some() {
                            return Ok(found);
                        }
                    }
                }
                Statement::Switch { .. } => {}
                _ => {}
            }
            path.pop();
        }
        Ok(None)
    }

    fn find_label_target(
        &self,
        label: BindingId,
        statements: &'m [slate_ir::ast::Span<Statement>],
    ) -> Option<Vec<JumpStep>> {
        let mut path = Vec::new();
        self.find_label_path(label, statements, &mut path)
    }

    fn find_label_path(
        &self,
        label: BindingId,
        statements: &'m [slate_ir::ast::Span<Statement>],
        path: &mut Vec<JumpStep>,
    ) -> Option<Vec<JumpStep>> {
        for (idx, span) in statements.iter().enumerate() {
            path.push(JumpStep::Index(idx));
            match &span.value {
                Statement::Label { id, body, .. } => {
                    if *id == label {
                        return Some(path.clone());
                    }
                    if let Some(found) = self.find_label_path(label, body, path) {
                        return Some(found);
                    }
                }
                Statement::Block(body)
                | Statement::LabeledBlock { body, .. }
                | Statement::MacroExpansion { body, .. }
                | Statement::While { body, .. }
                | Statement::DoWhile { body, .. }
                | Statement::For { body, .. }
                | Statement::Switch { body, .. }
                | Statement::Case { body, .. }
                | Statement::Default { body, .. } => {
                    if let Some(found) = self.find_label_path(label, body, path) {
                        return Some(found);
                    }
                }
                Statement::If {
                    then_body,
                    else_body,
                    ..
                } => {
                    path.push(JumpStep::Then);
                    let found = self.find_label_path(label, then_body, path);
                    path.pop();
                    if found.is_some() {
                        return found;
                    }
                    if let Some(else_body) = else_body {
                        path.push(JumpStep::Else);
                        let found = self.find_label_path(label, else_body, path);
                        path.pop();
                        if found.is_some() {
                            return found;
                        }
                    }
                }
                _ => {}
            }
            path.pop();
        }
        None
    }

    fn declare_skipped(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        for span in statements {
            match &span.value {
                Statement::Let(variable) => match variable.storage {
                    StorageDuration::Automatic => {
                        if self.slot_of(variable.id).is_none() && !self.is_declared(variable.id) {
                            self.alloc_local(
                                variable.id,
                                &variable.ty,
                                variable.alignment,
                                Byte::UNINIT,
                            )?;
                        }
                        self.register_cleanup(&span.value);
                    }
                    StorageDuration::Static | StorageDuration::Thread => {
                        self.init_static(variable, obs)?;
                    }
                },
                Statement::Temporary { id, ty, .. } => {
                    if self.slot_of(*id).is_none() && !self.is_declared(*id) {
                        self.alloc_local(*id, ty, None, Byte::UNINIT)?;
                    }
                }
                Statement::MacroExpansion { body, .. }
                | Statement::Case { body, .. }
                | Statement::Default { body, .. }
                | Statement::Label { body, .. } => self.declare_skipped(body, obs)?,
                _ => {}
            }
        }
        Ok(())
    }

    fn enter_jump_scoped_block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        target: &[JumpStep],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let scope = self.enter_scope();
        let mark = self.mark();
        let result = self.enter_jump_block(statements, target, obs);
        let result = self.finish_goto_in_block(statements, result, mark, obs);
        self.leave_scope(scope, result, obs)
    }

    fn enter_jump_block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
        target: &[JumpStep],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let Some((&JumpStep::Index(idx), rest)) = target.split_first() else {
            return unsupported("invalid jump target path");
        };
        let Some(span) = statements.get(idx) else {
            return unsupported("jump target out of range");
        };
        self.declare_skipped(&statements[..idx], obs)?;
        let flow = if rest.is_empty() {
            self.statement(span, obs)?
        } else {
            self.enter_jump_stmt(&span.value, rest, obs)?
        };
        match flow {
            Flow::Next => self.run_slice_raw(statements, idx + 1, obs),
            flow => Ok(flow),
        }
    }

    fn enter_jump_stmt(
        &mut self,
        statement: &'m Statement,
        target: &[JumpStep],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        match statement {
            Statement::Block(body) => self.enter_jump_scoped_block(body, target, obs),
            Statement::LabeledBlock { id, body } => {
                match self.enter_jump_scoped_block(body, target, obs)? {
                    Flow::Break(target) if target == *id => Ok(Flow::Next),
                    flow => Ok(flow),
                }
            }
            Statement::MacroExpansion { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => self.enter_jump_block(body, target, obs),
            Statement::Switch { id, init, body, .. } => {
                let scope = self.enter_scope();
                let result = (|| {
                    self.declare_skipped(init, obs)?;
                    let mark = self.mark();
                    let result = self.enter_jump_block(body, target, obs);
                    let flow = self.finish_goto_in_block(body, result, mark, obs)?;
                    match flow {
                        Flow::Break(target) if target == *id => Ok(Flow::Next),
                        flow => Ok(flow),
                    }
                })();
                self.leave_scope(scope, result, obs)
            }
            Statement::If {
                init,
                then_body,
                else_body,
                ..
            } => {
                let Some((&branch, rest)) = target.split_first() else {
                    return unsupported("invalid jump target in if");
                };
                let scope = self.enter_scope();
                let result = (|| {
                    self.declare_skipped(init, obs)?;
                    let flow = match branch {
                        JumpStep::Then => self.enter_jump_scoped_block(then_body, rest, obs)?,
                        JumpStep::Else => match else_body {
                            Some(else_body) => {
                                self.enter_jump_scoped_block(else_body, rest, obs)?
                            }
                            None => return unsupported("invalid jump target in else"),
                        },
                        JumpStep::Index(_) => return unsupported("invalid jump target in if"),
                    };
                    self.finish_goto_in_if(then_body, else_body.as_deref(), flow, obs)
                })();
                self.leave_scope(scope, result, obs)
            }
            Statement::While {
                id,
                condition,
                body,
            } => {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                    o.on_loop_enter(*id);
                    o.on_loop_iter(*id);
                }
                self.burn()?;
                let first = self.enter_jump_scoped_block(body, target, obs)?;
                self.run_while_loop(*id, condition, body, Some(first), obs)
            }
            Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                    o.on_loop_enter(*id);
                    o.on_loop_iter(*id);
                }
                self.burn()?;
                let first = self.enter_jump_scoped_block(body, target, obs)?;
                self.run_do_while_loop(*id, body, condition, Some(first), obs)
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                let scope = self.enter_scope();
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                }
                let result = (|| {
                    self.declare_skipped(init, obs)?;
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_enter(*id);
                        o.on_loop_iter(*id);
                    }
                    self.burn()?;
                    let first = self.enter_jump_scoped_block(body, target, obs)?;
                    self.run_for_tail(
                        *id,
                        condition.as_ref(),
                        increment.as_ref(),
                        body,
                        Some(first),
                        obs,
                    )
                })();
                self.leave_scope(scope, result, obs)
            }
            _ => unsupported("invalid jump target statement"),
        }
    }

    fn run_while_loop(
        &mut self,
        id: BindingId,
        condition: &'m Evaluation,
        body: &'m [slate_ir::ast::Span<Statement>],
        first: Option<Flow>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mut normal = true;
        if let Some(flow) = first {
            match flow {
                Flow::Break(target) if target == id => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(Flow::Next);
                }
                Flow::Next => {}
                Flow::Continue(target) if target == id => {}
                flow => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(flow);
                }
            }
        }
        while {
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_cond_begin(id);
            }
            let c = self.condition(condition, obs)?;
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_cond_end(id);
            }
            c
        } {
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_iter(id);
            }
            match self.looped(id, body, obs)? {
                None => {
                    normal = false;
                    break;
                }
                Some(Flow::Next) => {}
                Some(flow) => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(flow);
                }
            }
        }
        if let Some(o) = obs.as_deref_mut() {
            o.on_loop_exit(id, normal);
        }
        Ok(Flow::Next)
    }

    fn run_do_while_loop(
        &mut self,
        id: BindingId,
        body: &'m [slate_ir::ast::Span<Statement>],
        condition: &'m Evaluation,
        first: Option<Flow>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mut normal = true;
        let mut pending = first;
        loop {
            let outcome = match pending.take() {
                Some(Flow::Break(target)) if target == id => None,
                Some(Flow::Next) => Some(Flow::Next),
                Some(Flow::Continue(target)) if target == id => Some(Flow::Next),
                Some(flow) => Some(flow),
                None => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_iter(id);
                    }
                    self.looped(id, body, obs)?
                }
            };
            match outcome {
                None => {
                    normal = false;
                    break;
                }
                Some(Flow::Next) => {}
                Some(flow) => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(flow);
                }
            }
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_cond_begin(id);
            }
            let c = self.condition(condition, obs)?;
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_cond_end(id);
            }
            if !c {
                break;
            }
        }
        if let Some(o) = obs.as_deref_mut() {
            o.on_loop_exit(id, normal);
        }
        Ok(Flow::Next)
    }

    fn run_for_tail(
        &mut self,
        id: BindingId,
        condition: Option<&'m Evaluation>,
        increment: Option<&'m Evaluation>,
        body: &'m [slate_ir::ast::Span<Statement>],
        mut first: Option<Flow>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mark = self.mark();
        loop {
            if self.resumes_in(increment) {
                first = Some(Flow::Next);
            }
            let result = self.for_tail(id, condition, increment, body, first.take(), obs);
            let Err(stop @ Stop::Longjmp { .. }) = result else {
                return result;
            };
            self.catch_jump(stop, mark, |call| {
                jumps::evaluation_contains(condition, call)
                    || jumps::evaluation_contains(increment, call)
            })?;
        }
    }

    fn for_tail(
        &mut self,
        id: BindingId,
        condition: Option<&'m Evaluation>,
        increment: Option<&'m Evaluation>,
        body: &'m [slate_ir::ast::Span<Statement>],
        first: Option<Flow>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let mut normal = true;
        if let Some(flow) = first {
            match flow {
                Flow::Break(target) if target == id => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(Flow::Next);
                }
                Flow::Next => {}
                Flow::Continue(target) if target == id => {}
                flow => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(flow);
                }
            }
            if let Some(increment) = increment {
                self.evaluation(increment, obs)?;
            }
        }
        loop {
            if let Some(condition) = condition {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_cond_begin(id);
                }
                let c = self.condition(condition, obs)?;
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_cond_end(id);
                }
                if !c {
                    break;
                }
            }
            if let Some(o) = obs.as_deref_mut() {
                o.on_loop_iter(id);
            }
            match self.looped(id, body, obs)? {
                None => {
                    normal = false;
                    break;
                }
                Some(Flow::Next) => {}
                Some(flow) => {
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_exit(id, false);
                    }
                    return Ok(flow);
                }
            }
            if let Some(increment) = increment {
                self.evaluation(increment, obs)?;
            }
        }
        if let Some(o) = obs.as_deref_mut() {
            o.on_loop_exit(id, normal);
        }
        Ok(Flow::Next)
    }

    fn looped(
        &mut self,
        id: BindingId,
        body: &'m [slate_ir::ast::Span<Statement>],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Option<Flow>, Stop> {
        self.burn()?;
        match self.scoped_block(body, obs)? {
            Flow::Break(target) if target == id => Ok(None),
            Flow::Next => Ok(Some(Flow::Next)),
            Flow::Continue(target) if target == id => Ok(Some(Flow::Next)),
            flow => Ok(Some(flow)),
        }
    }

    fn statement(
        &mut self,
        statement: &'m Span<Statement>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        if statement.sequencing.is_none() {
            return self.statement_inner(statement, obs);
        }
        let saved = self.frame.sequencing.enter(statement);
        let result = self.statement_inner(statement, obs);
        self.frame.sequencing.leave(saved);
        result
    }

    fn statement_inner(
        &mut self,
        statement: &'m Span<Statement>,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        match &statement.value {
            Statement::Temporary {
                unsequenced: true, ..
            }
            | Statement::Write {
                unsequenced: true, ..
            } => Err(Stop::Ub {
                kind: UbKind::UnsequencedAccess,
                at: Site {
                    op: "expression".to_owned(),
                    loc: Some(statement.expansion),
                },
            }),
            Statement::Comment(_) | Statement::Null => Ok(Flow::Next),
            Statement::Temporary {
                id,
                ty,
                initializer,
                ..
            } => {
                let init = match initializer {
                    Some(value) => Some((self.require_val(value, obs)?, site(value, "temp-init"))),
                    None => None,
                };
                if let Some(o) = obs.as_deref_mut() {
                    let s = init.as_ref().and_then(|(val, _)| val_to_scalar(val));
                    o.on_binding_init(*id, s.as_ref());
                }
                if let Some(slot) = self.slot_of(*id) {
                    self.frame.slots[slot] = match init {
                        Some((val, _)) => SlotState::Init(val),
                        None => SlotState::Uninit,
                    };
                    self.frame.slot_log.push(slot);
                    return Ok(Flow::Next);
                }
                let alloc = self.alloc_local(*id, ty, None, Byte::UNINIT)?;
                if let Some((val, at)) = init {
                    self.init_alloc(alloc, ty, &val, at)?;
                }
                Ok(Flow::Next)
            }
            Statement::Let(variable) => match variable.storage {
                StorageDuration::Automatic => {
                    let init = match &variable.initializer {
                        Some(value) => Some((self.require_val(value, obs)?, site(value, "init"))),
                        None => None,
                    };
                    if let Some(slot) = self.slot_of(variable.id) {
                        if let Some(o) = obs.as_deref_mut() {
                            let s = init.as_ref().and_then(|(val, _)| val_to_scalar(val));
                            o.on_binding_init(variable.id, s.as_ref());
                        }
                        let val = match init {
                            Some((val, _)) => Some(val),
                            None if variable.auto_init == Some(AutoInit::Zero) => {
                                if let Ok(int_ty) = self.int_type(&variable.ty) {
                                    Some(Val::Int(FastInt::zero(int_ty)))
                                } else {
                                    let fmt = self.float_type(&variable.ty)?;
                                    Some(Val::Float(FloatVal::zero(fmt)))
                                }
                            }
                            None => None,
                        };
                        self.frame.slots[slot] = match val {
                            Some(val) => SlotState::Init(val),
                            None => SlotState::Uninit,
                        };
                        self.frame.slot_log.push(slot);
                        return Ok(Flow::Next);
                    }
                    if let Some(o) = obs.as_deref_mut() {
                        let s = init.as_ref().and_then(|(val, _)| val_to_scalar(val));
                        o.on_binding_init(variable.id, s.as_ref());
                    }
                    self.check_extents(variable)?;
                    let layout = self.object_layout(variable)?;
                    let alloc = self.alloc_object(
                        variable.id,
                        &variable.ty,
                        layout,
                        variable.alignment,
                        Byte::UNINIT,
                    )?;
                    if let Some((val, at)) = init {
                        self.init_alloc(alloc, &variable.ty, &val, at.clone())?;
                        if zeroes_padding(self.module, &variable.ty)? {
                            self.clear_padding_alloc(alloc, 0, &variable.ty, at)?;
                        }
                    } else if let Some(auto_init) = variable.auto_init {
                        let bytes = self.auto_init_bytes(&variable.ty, layout, auto_init)?;
                        let at = Site {
                            op: format!("auto-init {}", variable.name),
                            loc: None,
                        };
                        let dst = self.memory.check_write(alloc, 0, bytes.len() as u64, at)?;
                        dst.copy_from_slice(&bytes);
                    }
                    self.register_cleanup(&statement.value);
                    Ok(Flow::Next)
                }
                StorageDuration::Static | StorageDuration::Thread => {
                    self.init_static(variable, obs)?;
                    Ok(Flow::Next)
                }
            },
            Statement::Write {
                place,
                value,
                ordering,
                ..
            } => {
                if ordering.is_none()
                    && !place.access.volatile
                    && let PlaceKind::Binding(id) = &place.kind
                    && let Some(slot) = self.slot_of(*id)
                {
                    let val = self.require_val(value, obs)?;
                    self.frame
                        .sequencing
                        .slot(slot, true, statement.expansion)?;
                    if let Some(o) = obs.as_deref_mut() {
                        let s = val_to_scalar(&val);
                        o.on_binding_write(*id, place.id, s.as_ref());
                    }
                    self.frame.slots[slot] = SlotState::Init(val);
                    return Ok(Flow::Next);
                }
                let target = self.resolve_place(place, obs)?;
                let val = self.require_val(value, obs)?;
                if let Some(atomicity) = ordering {
                    self.eval_atomicity(atomicity, obs)?;
                    self.start_atomic(Some(&target), is_relaxed(&atomicity.order))?;
                }
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&val);
                    o.on_binding_write(*id, place.id, s.as_ref());
                }
                self.store_resolved(&target, &place.ty, &val, site(value, "store"))?;
                self.record_trace_write(
                    &target,
                    &place.ty,
                    &val,
                    place.access.volatile,
                    ordering.as_ref(),
                );
                Ok(Flow::Next)
            }
            Statement::Assert {
                condition, message, ..
            } => {
                let ok = match condition {
                    Some(cond) => self.condition_value(cond, obs)?,
                    None => false,
                };
                if ok {
                    Ok(Flow::Next)
                } else {
                    Err(Stop::Trap {
                        at: Site {
                            op: message.clone().unwrap_or_else(|| "assert".to_owned()),
                            loc: condition.as_ref().map(|cond| cond.node.expansion),
                        },
                    })
                }
            }
            Statement::Expression(value) => {
                self.eval_val(value, obs)?;
                Ok(Flow::Next)
            }
            Statement::Return(value) => Ok(Flow::Return(match value {
                Some(value) => Some(self.require_val(value, obs)?),
                None => None,
            })),
            Statement::Block(body) => self.scoped_block(body, obs),
            Statement::MacroExpansion { body, .. } => self.block(body, obs),
            Statement::LabeledBlock { id, body } => match self.scoped_block(body, obs)? {
                Flow::Break(target) if target == *id => Ok(Flow::Next),
                flow => Ok(flow),
            },
            Statement::If {
                init,
                condition,
                then_body,
                else_body,
                ..
            } => {
                let scope = self.enter_scope();
                let result = (|| {
                    if let flow @ (Flow::Break(_)
                    | Flow::Continue(_)
                    | Flow::Goto(_)
                    | Flow::Leave(_)
                    | Flow::Return(_)) = self.block(init, obs)?
                    {
                        return Ok(flow);
                    }
                    let flow = if self.condition_value(condition, obs)? {
                        self.scoped_block(then_body, obs)?
                    } else if let Some(else_body) = else_body {
                        self.scoped_block(else_body, obs)?
                    } else {
                        Flow::Next
                    };
                    self.finish_goto_in_if(then_body, else_body.as_deref(), flow, obs)
                })();
                self.leave_scope(scope, result, obs)
            }
            Statement::While {
                id,
                condition,
                body,
            } => {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                    o.on_loop_enter(*id);
                }
                self.run_while_loop(*id, condition, body, None, obs)
            }
            Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                    o.on_loop_enter(*id);
                }
                let first = self.is_resuming().then_some(Flow::Next);
                self.run_do_while_loop(*id, body, condition, first, obs)
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                let scope = self.enter_scope();
                if let Some(o) = obs.as_deref_mut() {
                    o.on_loop_scope_enter(*id);
                }
                let result = (|| {
                    if let flow @ (Flow::Break(_)
                    | Flow::Continue(_)
                    | Flow::Goto(_)
                    | Flow::Leave(_)
                    | Flow::Return(_)) = self.block(init, obs)?
                    {
                        if let Some(o) = obs.as_deref_mut() {
                            o.on_loop_exit(*id, false);
                        }
                        return Ok(flow);
                    }
                    if let Some(o) = obs.as_deref_mut() {
                        o.on_loop_enter(*id);
                    }
                    self.run_for_tail(*id, condition.as_ref(), increment.as_ref(), body, None, obs)
                })();
                self.leave_scope(scope, result, obs)
            }
            Statement::Break(id) => Ok(Flow::Break(*id)),
            Statement::Continue(id) => Ok(Flow::Continue(*id)),
            Statement::Fence { ordering, .. } => {
                self.eval_atomicity(ordering, obs)?;
                self.start_atomic(None, is_relaxed(&ordering.order))?;
                if let Some(trace) = &mut self.trace {
                    trace.push(TraceEvent::Fence {
                        order: format!("{:?}", ordering.order),
                    });
                }
                Ok(Flow::Next)
            }
            Statement::Switch {
                id,
                init,
                discriminant,
                body,
                ..
            } => {
                let scope = self.enter_scope();
                let result = (|| {
                    if let flow @ (Flow::Break(_)
                    | Flow::Continue(_)
                    | Flow::Goto(_)
                    | Flow::Leave(_)
                    | Flow::Return(_)) = self.block(init, obs)?
                    {
                        return Ok(flow);
                    }
                    let disc = self.int(discriminant, obs)?.to_int().value;
                    let mut path = Vec::new();
                    let mut default = None;
                    let target = self
                        .find_switch_target(*id, &disc, body, &mut path, &mut default)?
                        .or(default);
                    let Some(target) = target else {
                        return Ok(Flow::Next);
                    };
                    let mark = self.mark();
                    let result = self.enter_jump_block(body, &target, obs);
                    let flow = self.finish_goto_in_block(body, result, mark, obs)?;
                    match flow {
                        Flow::Break(target) if target == *id => Ok(Flow::Next),
                        flow => Ok(flow),
                    }
                })();
                self.leave_scope(scope, result, obs)
            }
            Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => self.block(body, obs),
            Statement::Goto(target) => {
                self.burn()?;
                Ok(Flow::Goto(*target))
            }
            Statement::ComputedGoto(target) => {
                let ptr = self.ptr(target, obs)?;
                let label = self
                    .memory
                    .resolve_label(ptr, site(target, "computed-goto"))?;
                self.burn()?;
                Ok(Flow::Goto(label))
            }
            Statement::Asm(_) => unsupported("asm"),
            Statement::SehTry { id, body, handler } => self.seh_try(*id, body, handler, obs),
            Statement::SehLeave(id) => Ok(Flow::Leave(*id)),
            Statement::Defer(_) => {
                self.register_cleanup(&statement.value);
                Ok(Flow::Next)
            }
            Statement::OmpParallel(parallel) => self.omp_parallel(parallel, obs),
            Statement::OmpFor(omp) => self.omp_for(omp, obs),
            Statement::NestedFunction(_) => Ok(Flow::Next),
        }
    }

    fn lookup_binding(&self, id: BindingId) -> Result<AllocId, Stop> {
        if let Some(&alloc) = self.frame.locals.get(&id) {
            return Ok(alloc);
        }
        if let Some(&alloc) = self.memory.statics.get(&id) {
            return Ok(alloc);
        }
        if let Some(slot) = self.memory.globals.get(&id) {
            return match slot {
                GlobalSlot::Alloc(alloc) => Ok(*alloc),
                GlobalSlot::Deferred(reason) => unsupported(reason.clone()),
                GlobalSlot::Null => Err(Stop::Ub {
                    kind: UbKind::NullDeref,
                    at: Site {
                        op: "weak symbol".to_owned(),
                        loc: None,
                    },
                }),
            };
        }
        unsupported(format!("read of non-local %{}", id.0))
    }

    fn resolve_place(
        &mut self,
        place: &'m Place,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        let resolved = self.resolve_place_inner(place, false, obs)?;
        self.in_storage_order(place, resolved)
    }

    fn resolve_read_place(
        &mut self,
        place: &'m Place,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        let resolved = self.resolve_read_place_inner(place, false, obs)?;
        self.in_storage_order(place, resolved)
    }

    fn resolve_read_place_inner(
        &mut self,
        place: &'m Place,
        for_addr: bool,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        match &place.kind {
            PlaceKind::Field { base, index, bits } => {
                let base_resolved = self.resolve_read_place_inner(base, false, obs)?;
                self.resolve_field(base_resolved, &base.ty, &place.ty, *index, bits)
            }
            PlaceKind::Deref(pointer) => {
                if let ValueKind::PointerOffset {
                    pointer: base,
                    amount,
                    subtract: false,
                    element,
                    overflow,
                } = &pointer.node.value
                    && let ValueKind::ArrayDecay {
                        place: array,
                        length: Some(_),
                    } = &base.node.value
                    && let Type::Array {
                        length: Some(1..),
                        element: array_element,
                    } = &array.ty
                    && **array_element == *element
                {
                    let width = pointer_width(self.module, &base.ty)?;
                    let ResolvedPlace::Memory { alloc, offset, .. } =
                        self.resolve_read_place_inner(array, true, obs)?
                    else {
                        return unsupported("array decay of non-memory place");
                    };
                    let ptr = Pointer {
                        prov: Some(Provenance::Alloc(alloc)),
                        offset: offset as i128,
                        width,
                    };
                    let count = self.int(amount, obs)?.to_bigint();
                    let elem_size = self.layout(element)?.size;
                    let delta = count * BigInt::from(elem_size);
                    let target_ptr =
                        self.offset_ptr(ptr, delta, *overflow, site(pointer, "ptr_offset"))?;
                    let size = self.layout(&place.ty)?.size;
                    let (alloc, offset) = self.resolve_ptr_memory(
                        target_ptr,
                        if for_addr { 0 } else { size },
                        site(pointer, "deref"),
                    )?;
                    return Ok(ResolvedPlace::Memory {
                        alloc,
                        offset,
                        size,
                    });
                }
                self.resolve_place_inner(place, for_addr, obs)
            }
            _ => self.resolve_place_inner(place, for_addr, obs),
        }
    }

    fn resolve_field(
        &self,
        base_resolved: ResolvedPlace,
        base_ty: &Type,
        field_ty: &Type,
        index: usize,
        bits: &Option<slate_ir::BitFieldAccess>,
    ) -> Result<ResolvedPlace, Stop> {
        let ResolvedPlace::Memory {
            alloc,
            offset: base_offset,
            ..
        } = base_resolved
        else {
            return unsupported("field of non-memory place");
        };
        let layout = record_layout(self.module, base_ty)?;
        if let Some(bits) = bits {
            return Ok(ResolvedPlace::BitField {
                alloc,
                unit_offset: base_offset + bits.unit_offset,
                unit_size: bits.unit_size,
                bit_offset: bits.bit_offset,
                width: bits.width,
                endian: storage_order::bit_endian(self.module, layout),
            });
        }
        let Some(&field_offset) = layout.offsets.get(index) else {
            return unsupported(format!("field index {index} out of range"));
        };
        let size = self.layout(field_ty)?.size;
        Ok(ResolvedPlace::Memory {
            alloc,
            offset: base_offset + field_offset,
            size,
        })
    }

    fn resolve_place_inner(
        &mut self,
        place: &'m Place,
        for_addr: bool,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        let at = Site {
            op: format!("place<{}>", place.ty),
            loc: None,
        };
        match &place.kind {
            PlaceKind::Binding(id) => {
                if let Some(function) = self.functions.get(id)
                    && matches!(resolve_type(self.module, &place.ty)?, Type::Function { .. })
                {
                    let id = self.function_identity(function.id)?;
                    return Ok(ResolvedPlace::Function(id));
                }
                let alloc = self.lookup_binding(*id)?;
                let size = self.layout(&place.ty)?.size;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size,
                })
            }
            PlaceKind::Deref(pointer) => {
                let ptr = self.ptr(pointer, obs)?;
                if matches!(resolve_type(self.module, &place.ty)?, Type::Function { .. }) {
                    return match ptr.prov {
                        Some(Provenance::Function(id)) => Ok(ResolvedPlace::Function(id)),
                        _ => Err(Stop::Ub {
                            kind: UbKind::InvalidPointer,
                            at: site(pointer, "deref"),
                        }),
                    };
                }
                let size = self.layout(&place.ty)?.size;
                let (alloc, offset) = self.resolve_ptr_memory(
                    ptr,
                    if for_addr { 0 } else { size },
                    site(pointer, "deref"),
                )?;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset,
                    size,
                })
            }
            PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer,
            } => {
                let layout = self.layout(&initializer.ty)?;
                let align = alignment.unwrap_or(layout.align).max(layout.align);
                let alloc = if *storage == StorageDuration::Static {
                    self.memory_dirty = true;
                    if let Some(&existing) = self.memory.statics.get(object) {
                        existing
                    } else {
                        let alloc = self.memory.alloc(layout.size, align, Byte::zero(), false)?;
                        self.memory.statics.insert(*object, alloc);
                        let val = self.require_val(initializer, obs)?;
                        self.init_alloc(
                            alloc,
                            &initializer.ty,
                            &val,
                            site(initializer, "compound"),
                        )?;
                        alloc
                    }
                } else {
                    let val = self.require_val(initializer, obs)?;
                    let alloc =
                        self.alloc_local(*object, &initializer.ty, *alignment, Byte::UNINIT)?;
                    self.init_alloc(alloc, &initializer.ty, &val, site(initializer, "compound"))?;
                    alloc
                };
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size: layout.size,
                })
            }
            PlaceKind::Temporary {
                object,
                initializer,
            } => {
                let val = self.require_val(initializer, obs)?;
                let alloc = self.alloc_local(*object, &initializer.ty, None, Byte::UNINIT)?;
                self.init_alloc(alloc, &initializer.ty, &val, site(initializer, "temporary"))?;
                let size = self.layout(&initializer.ty)?.size;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size,
                })
            }
            PlaceKind::Field { base, index, bits } => {
                let base_resolved = self.resolve_place(base, obs)?;
                self.resolve_field(base_resolved, &base.ty, &place.ty, *index, bits)
            }
            PlaceKind::Index { base, index } => {
                let elem_size = self.layout(&place.ty)?.size;
                let base_ty = resolve_type(self.module, &base.ty)?;
                let (ptr, elem_at) = match base_ty {
                    Type::Pointer { .. } | Type::BlockPointer { .. } => {
                        (self.ptr(base, obs)?, site(base, "index"))
                    }
                    Type::Array { .. } | Type::VariableArray { .. } => {
                        let resolved = self.resolve_array_value(base, obs)?;
                        let ResolvedPlace::Memory { alloc, offset, .. } = resolved else {
                            return unsupported("index of non-memory array");
                        };
                        let width = self.module.target.pointer.size_bytes as u32 * 8;
                        (
                            Pointer {
                                prov: Some(Provenance::Alloc(alloc)),
                                offset: offset as i128,
                                width,
                            },
                            site(base, "index"),
                        )
                    }
                    _ => return Err(Stop::Unsupported(format!("index into {}", base.ty))),
                };
                let idx = self.int(index, obs)?.to_bigint();
                let delta = idx * BigInt::from(elem_size);
                let target_ptr =
                    self.offset_ptr(ptr, delta, Overflow::Undefined, elem_at.clone())?;
                let (alloc, offset) = self.resolve_ptr_memory(
                    target_ptr,
                    if for_addr { 0 } else { elem_size },
                    elem_at,
                )?;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset,
                    size: elem_size,
                })
            }
            PlaceKind::ComplexPart { base, imaginary } => {
                let resolved = self.resolve_place_inner(base, for_addr, obs)?;
                self.component_place(resolved, &base.ty, usize::from(*imaginary), &at)
            }
            PlaceKind::Lane { base, index } if !for_addr => self.lane_place(base, index, obs),
            PlaceKind::Swizzle { base, lanes } if !for_addr => {
                self.swizzle_place(place, base, lanes, &at, obs)
            }
            PlaceKind::Lane { .. } | PlaceKind::Swizzle { .. } => {
                unsupported("address of vector lane or swizzle")
            }
        }
    }

    fn resolve_array_value(
        &mut self,
        base: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<ResolvedPlace, Stop> {
        match &base.node.value {
            ValueKind::ArrayDecay { place, .. }
            | ValueKind::Read {
                place,
                ordering: None,
            } => self.resolve_place(place, obs),
            ValueKind::Copy { operand, .. } => self.resolve_array_value(operand, obs),
            _ => {
                let val = self.require_val(base, obs)?;
                let layout = self.layout(&base.ty)?;
                self.memory_dirty = true;
                let alloc = self
                    .memory
                    .alloc(layout.size, layout.align, Byte::UNINIT, false)?;
                self.frame.record_alloc(alloc);
                self.init_alloc(alloc, &base.ty, &val, site(base, "array-temp"))?;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size: layout.size,
                })
            }
        }
    }

    fn resolve_ptr_memory(
        &mut self,
        ptr: Pointer,
        size: u64,
        at: Site,
    ) -> Result<(AllocId, u64), Stop> {
        match ptr.prov {
            Some(Provenance::Alloc(alloc)) => {
                if ptr.offset < 0 {
                    return Err(Stop::Ub {
                        kind: UbKind::OutOfBounds,
                        at,
                    });
                }
                let offset = u64::try_from(ptr.offset).map_err(|_| Stop::Ub {
                    kind: UbKind::OutOfBounds,
                    at: at.clone(),
                })?;
                let _ = self.memory.check_read(alloc, offset, size, at)?;
                Ok((alloc, offset))
            }
            Some(Provenance::Function(_) | Provenance::Label(_)) => Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at,
            }),
            None => {
                let addr = self.memory.addr_of(ptr);
                self.memory.resolve_raw_addr(addr, size, at)
            }
        }
    }

    fn offset_ptr(
        &mut self,
        ptr: Pointer,
        delta: BigInt,
        overflow: Overflow,
        at: Site,
    ) -> Result<Pointer, Stop> {
        if delta == BigInt::from(0) {
            return Ok(ptr);
        }
        if matches!(ptr.prov, Some(Provenance::Label(_))) {
            let base = self.memory.addr_of(ptr);
            let exact = BigInt::from(base) + delta;
            let modulus = BigInt::from(1) << ptr.width;
            let mut wrapped = exact % &modulus;
            if wrapped < BigInt::from(0) {
                wrapped += &modulus;
            }
            let offset = u128::try_from(&wrapped).unwrap_or(0) as i128;
            return Ok(Pointer {
                prov: None,
                offset,
                width: ptr.width,
            });
        }
        let exact = BigInt::from(ptr.offset) + delta;
        let in_bounds = match ptr.prov {
            Some(Provenance::Alloc(id)) => {
                let Some(alloc) = self.memory.get(id) else {
                    return Err(Stop::Ub {
                        kind: UbKind::InvalidPointer,
                        at,
                    });
                };
                if !alloc.live {
                    return Err(Stop::Ub {
                        kind: UbKind::UseAfterScope,
                        at,
                    });
                }
                let len = BigInt::from(alloc.bytes.len());
                exact >= BigInt::from(0) && exact <= len
            }
            Some(Provenance::Function(_) | Provenance::Label(_)) => false,
            None => false,
        };
        if in_bounds {
            let offset = i128::try_from(&exact).map_err(|_| Stop::Ub {
                kind: UbKind::PointerOverflow,
                at: at.clone(),
            })?;
            return Ok(Pointer { offset, ..ptr });
        }
        match overflow {
            Overflow::Undefined => Err(Stop::Ub {
                kind: UbKind::PointerOverflow,
                at,
            }),
            Overflow::Trap => Err(Stop::Trap { at }),
            Overflow::Wrap => {
                let modulus = BigInt::from(1) << ptr.width;
                let mut wrapped = exact % &modulus;
                if wrapped < BigInt::from(0) {
                    wrapped += &modulus;
                }
                let offset = u128::try_from(&wrapped).unwrap_or(0) as i128;
                Ok(Pointer { offset, ..ptr })
            }
        }
    }

    fn load_resolved(
        &mut self,
        resolved: &ResolvedPlace,
        ty: &Type,
        at: Site,
    ) -> Result<Val, Stop> {
        self.frame.sequencing.memory(resolved, false, &at)?;
        match *resolved {
            ResolvedPlace::Function(id) => {
                let width = self.module.target.pointer.size_bytes as u32 * 8;
                Ok(Val::Ptr(Pointer {
                    prov: Some(Provenance::Function(id)),
                    offset: 0,
                    width,
                }))
            }
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            } => {
                let bytes = self
                    .memory
                    .check_read(alloc, offset, size, at.clone())?
                    .to_vec();
                self.memory.decode_val(self.module, ty, &bytes, at)
            }
            ResolvedPlace::Reversed {
                alloc,
                offset,
                size,
                unit,
            } => {
                let mut bytes = self
                    .memory
                    .check_read(alloc, offset, size, at.clone())?
                    .to_vec();
                storage_order::reverse_units(&mut bytes, unit);
                self.memory.decode_val(self.module, ty, &bytes, at)
            }
            ResolvedPlace::Swizzle {
                alloc,
                ref offsets,
                lane_size,
                size,
                ..
            } => {
                let mut bytes = vec![Byte::UNINIT; size];
                for (dst, &offset) in bytes.chunks_exact_mut(lane_size).zip(offsets) {
                    let lane =
                        self.memory
                            .check_read(alloc, offset, lane_size as u64, at.clone())?;
                    dst.copy_from_slice(lane);
                }
                Ok(Val::Bytes(bytes))
            }
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                unit_size,
                bit_offset,
                width,
                endian,
            } => {
                let int_ty = self.int_type(ty)?;
                let mut bytes = self
                    .memory
                    .check_read(alloc, unit_offset, unit_size, at.clone())?
                    .to_vec();
                self.memory.choices.fill(&mut bytes);
                read_bitfield(&bytes, bit_offset, width, int_ty, endian, at)
                    .map(|int| Val::Int(FastInt::from_int(&int)))
            }
        }
    }

    fn store_resolved(
        &mut self,
        resolved: &ResolvedPlace,
        ty: &Type,
        val: &Val,
        at: Site,
    ) -> Result<(), Stop> {
        self.frame.sequencing.memory(resolved, true, &at)?;
        match *resolved {
            ResolvedPlace::Function(_) => Err(Stop::Ub {
                kind: UbKind::ReadOnlyWrite,
                at,
            }),
            ResolvedPlace::Memory {
                alloc,
                offset,
                size,
            } => {
                let bytes = self.memory.encode_val(self.module, ty, val)?;
                if bytes.len() as u64 != size {
                    return unsupported("store size mismatch");
                }
                let dst = self.memory.check_write(alloc, offset, size, at)?;
                dst.copy_from_slice(&bytes);
                Ok(())
            }
            ResolvedPlace::Reversed {
                alloc,
                offset,
                size,
                unit,
            } => {
                let mut bytes = self.memory.encode_val(self.module, ty, val)?;
                storage_order::reverse_units(&mut bytes, unit);
                self.memory
                    .check_write(alloc, offset, size, at)?
                    .copy_from_slice(&bytes);
                Ok(())
            }
            ResolvedPlace::Swizzle {
                alloc,
                ref offsets,
                lane_size,
                size,
                ..
            } => {
                let bytes = self.memory.encode_val(self.module, ty, val)?;
                if bytes.len() != size {
                    return unsupported("swizzle store size mismatch");
                }
                for (src, &offset) in bytes.chunks_exact(lane_size).zip(offsets) {
                    self.memory
                        .check_write(alloc, offset, lane_size as u64, at.clone())?
                        .copy_from_slice(src);
                }
                Ok(())
            }
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                unit_size,
                bit_offset,
                width,
                endian,
            } => {
                let Val::Int(int) = self.force(val.clone(), ty)? else {
                    return unsupported("non-integer bit-field store");
                };
                let mut unit = self
                    .memory
                    .check_read(alloc, unit_offset, unit_size, at.clone())?
                    .to_vec();
                self.memory.choices.fill(&mut unit);
                let dst = self.memory.check_write(alloc, unit_offset, unit_size, at)?;
                dst.copy_from_slice(&unit);
                write_bitfield(dst, bit_offset, width, &int.to_int(), endian)
            }
        }
    }

    fn require_val(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Val, Stop> {
        match self.eval_val(value, obs)? {
            Some(val) => Ok(val),
            None if matches!(value.node.value, ValueKind::Call { .. }) => Err(Stop::Ub {
                kind: UbKind::MissingReturn,
                at: site(value, "call"),
            }),
            None => unsupported("void value used"),
        }
    }

    fn int(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<FastInt, Stop> {
        let val = self.require_val(value, obs)?;
        self.as_int(val, &value.ty)
    }

    fn condition_value(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<bool, Stop> {
        let val = self.require_val(value, obs)?;
        self.truth(&val)
    }

    fn as_int(&mut self, val: Val, ty: &Type) -> Result<FastInt, Stop> {
        match self.force(val, ty)? {
            Val::Int(int) => Ok(int),
            Val::Undefined => unsupported("undefined value used as integer"),
            Val::Float(_) => unsupported("float used as integer"),
            Val::Ptr(_) => unsupported("pointer used as integer"),
            Val::Bytes(_) => unsupported("aggregate used as integer"),
        }
    }

    fn float(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<FloatVal, Stop> {
        let val = self.require_val(value, obs)?;
        match self.force(val, &value.ty)? {
            Val::Float(float) => Ok(float),
            Val::Undefined => unsupported("undefined value used as float"),
            Val::Int(_) => unsupported("integer used as float"),
            Val::Ptr(_) => unsupported("pointer used as float"),
            Val::Bytes(_) => unsupported("aggregate used as float"),
        }
    }

    fn ptr(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Pointer, Stop> {
        match self.require_val(value, obs)? {
            Val::Ptr(ptr) => Ok(ptr),
            Val::Int(_) => unsupported("integer used as pointer"),
            Val::Float(_) => unsupported("float used as pointer"),
            Val::Bytes(_) => unsupported("aggregate used as pointer"),
            Val::Undefined => unsupported("undefined value used as pointer"),
        }
    }

    fn typed(
        &mut self,
        value: &'m Value,
        ty: IntType,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<FastInt, Stop> {
        let int = self.int(value, obs)?;
        if int.ty != ty {
            return unsupported(format!(
                "ill-typed {} where u/i{} expected",
                int.to_int(),
                ty.width
            ));
        }
        Ok(int)
    }

    fn eval_aggregate(
        &mut self,
        value: &'m Value,
        members: &'m [slate_ir::AggregateMember],
        zero_fill: bool,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let layout = self.layout(&value.ty)?;
        let size = check_alloc_size(layout.size, "aggregate")?;
        let fill = if zero_fill {
            Byte::zero()
        } else {
            Byte::UNINIT
        };
        let mut bytes = vec![fill; size];
        let resolved_ty = resolve_type(self.module, &value.ty)?;
        match resolved_ty {
            Type::Defined(id) => {
                let Some(def) = self.module.types.iter().find(|t| t.value.id == *id) else {
                    return unsupported(format!("undefined type @type{}", id.0));
                };
                let TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(rec_layout),
                    ..
                } = &def.kind
                else {
                    return unsupported(format!("aggregate type @type{}", id.0));
                };
                for member in members {
                    let AggregateTarget::Field(index) = member.target else {
                        return unsupported("non-field target in record aggregate");
                    };
                    let Some(field) = fields.get(index) else {
                        return unsupported(format!("field index {index} out of range"));
                    };
                    let val = self.require_val(&member.value, obs)?;
                    if let Some(width) = field.bit_width {
                        if width == 0 {
                            continue;
                        }
                        let Some(unit_idx) = rec_layout.field_units.get(index).copied().flatten()
                        else {
                            return unsupported("bit-field without storage unit");
                        };
                        let Some(unit) = rec_layout.bit_units.get(unit_idx) else {
                            return unsupported("bit-field storage unit missing");
                        };
                        let Some(bit_pos) = rec_layout.bit_offsets.get(index).copied().flatten()
                        else {
                            return unsupported("bit-field without bit offset");
                        };
                        let Val::Int(int) = self.force(val, &field.ty)? else {
                            return unsupported("non-integer bit-field initializer");
                        };
                        let start = unit.offset as usize;
                        let end = start + unit.size as usize;
                        let Some(slice) = bytes.get_mut(start..end) else {
                            return unsupported("bit-field unit out of bounds");
                        };
                        write_bitfield(
                            slice,
                            bit_pos - unit.offset * 8,
                            width,
                            &int.to_int(),
                            storage_order::bit_endian(self.module, rec_layout),
                        )?;
                    } else {
                        let Some(&field_offset) = rec_layout.offsets.get(index) else {
                            return unsupported(format!("field offset {index} missing"));
                        };
                        let flexible = matches!(
                            resolve_type(self.module, &field.ty)?,
                            Type::Array { length: None, .. }
                        );
                        let encoded_ty = if flexible {
                            &member.value.ty
                        } else {
                            &field.ty
                        };
                        let mut encoded = self.memory.encode_val(self.module, encoded_ty, &val)?;
                        if storage_order::reverses_members(rec_layout) {
                            self.reverse_member(encoded_ty, &mut encoded)?;
                        }
                        let start = field_offset as usize;
                        let end = start + encoded.len();
                        if flexible {
                            bytes.resize(size + encoded.len(), fill);
                        }
                        let Some(slice) = bytes.get_mut(start..end) else {
                            return unsupported("field initializer out of bounds");
                        };
                        slice.copy_from_slice(&encoded);
                    }
                }
            }
            Type::Array {
                element,
                length: Some(count),
            } => {
                self.init_indexed_members(&mut bytes, element, *count, members, obs)?;
            }
            Type::Complex(_) | Type::Vector { .. } => {
                let shape = self.components(&value.ty)?;
                self.init_indexed_members(
                    &mut bytes,
                    &shape.element,
                    shape.count as u64,
                    members,
                    obs,
                )?;
            }
            Type::VariableArray { .. } if members.is_empty() => {}
            _ => return unsupported(format!("aggregate of type {}", value.ty)),
        }
        Ok(Some(Val::Bytes(bytes)))
    }

    fn init_indexed_members(
        &mut self,
        bytes: &mut [Byte],
        element: &Type,
        count: u64,
        members: &'m [slate_ir::AggregateMember],
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        let elem_size = self.layout(element)?.size as usize;
        for member in members {
            let (start, end) = match member.target {
                AggregateTarget::Index(index) => (index, index),
                AggregateTarget::Range { start, end } => (start, end),
                AggregateTarget::Field(_) => {
                    return unsupported("field target in indexed aggregate");
                }
            };
            if start > end || end >= count {
                return unsupported("aggregate initializer index out of bounds");
            }
            let val = self.require_val(&member.value, obs)?;
            let encoded = self.memory.encode_val(self.module, element, &val)?;
            for index in start..=end {
                let offset = index as usize * elem_size;
                let dst = bytes.get_mut(offset..offset + elem_size).ok_or_else(|| {
                    Stop::Unsupported("aggregate initializer out of bounds".into())
                })?;
                dst.copy_from_slice(&encoded);
            }
        }
        Ok(())
    }

    fn eval_val(&mut self, value: &'m Value, obs: &mut Option<&mut dyn Observer>) -> ValOutcome {
        let out = if value.node.sequencing.is_some() {
            let saved = self.frame.sequencing.enter(&value.node);
            let result = self.eval_val_inner(value, obs);
            self.frame.sequencing.leave(saved);
            result
        } else {
            self.eval_val_inner(value, obs)
        }?;
        if let (Some(Val::Int(int)), Some(o)) = (&out, obs.as_deref_mut()) {
            o.on_value_int(value.node.id, &int.to_int());
        }
        Ok(out)
    }

    fn eval_val_inner(
        &mut self,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        match &value.node.value {
            ValueKind::Constant(number) => match number {
                Number::FloatBits(bits) => {
                    let format = self.float_type(&value.ty)?;
                    Ok(Some(Val::Float(FloatVal::new(format, *bits))))
                }
                Number::DecimalFloat(text) => {
                    let format = self.float_type(&value.ty)?;
                    decimal::parse(text, format).map(|val| Some(Val::Float(val)))
                }
                Number::Bool(_) | Number::Integer(_) | Number::SignedInteger(_) => {
                    let ty = self.int_type(&value.ty)?;
                    let Some(fast) = FastInt::from_number(number, ty)? else {
                        return unsupported(format!("constant does not fit {}", value.ty));
                    };
                    Ok(Some(Val::Int(fast)))
                }
            },
            ValueKind::LayoutQuery { amount, .. } => {
                let ty = self.int_type(&value.ty)?;
                let Some(fast) = FastInt::from_u64_checked(*amount, ty) else {
                    return unsupported(format!("layout query {amount} does not fit {}", value.ty));
                };
                Ok(Some(Val::Int(fast)))
            }
            ValueKind::Null => {
                let width = pointer_width(self.module, &value.ty)?;
                Ok(Some(Val::Ptr(Pointer::null(width))))
            }
            ValueKind::AddressOf(place) => {
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    o.on_binding_addr_taken(*id);
                }
                let width = pointer_width(self.module, &value.ty)?;
                if let Some(null) = self.null_symbol(place, width) {
                    return Ok(Some(null));
                }
                match self.resolve_place_inner(place, true, obs)? {
                    ResolvedPlace::Memory { alloc, offset, .. } => Ok(Some(Val::Ptr(Pointer {
                        prov: Some(Provenance::Alloc(alloc)),
                        offset: offset as i128,
                        width,
                    }))),
                    ResolvedPlace::Function(id) => Ok(Some(Val::Ptr(Pointer {
                        prov: Some(Provenance::Function(id)),
                        offset: 0,
                        width,
                    }))),
                    ResolvedPlace::BitField { .. } => unsupported("address of bit-field"),
                    ResolvedPlace::Reversed { .. } => {
                        unsupported("address of a member in reverse storage order")
                    }
                    ResolvedPlace::Swizzle { .. } => unsupported("address of swizzle"),
                }
            }
            ValueKind::ArrayDecay { place, .. } => {
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    o.on_binding_addr_taken(*id);
                }
                let width = pointer_width(self.module, &value.ty)?;
                if let Some(null) = self.null_symbol(place, width) {
                    return Ok(Some(null));
                }
                match self.resolve_place_inner(place, true, obs)? {
                    ResolvedPlace::Memory { alloc, offset, .. } => Ok(Some(Val::Ptr(Pointer {
                        prov: Some(Provenance::Alloc(alloc)),
                        offset: offset as i128,
                        width,
                    }))),
                    _ => unsupported("array decay of non-memory place"),
                }
            }
            ValueKind::FunctionDecay { place } => {
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    o.on_binding_addr_taken(*id);
                }
                let width = pointer_width(self.module, &value.ty)?;
                if let Some(null) = self.null_symbol(place, width) {
                    return Ok(Some(null));
                }
                match self.resolve_place(place, obs)? {
                    ResolvedPlace::Function(id) => Ok(Some(Val::Ptr(Pointer {
                        prov: Some(Provenance::Function(id)),
                        offset: 0,
                        width,
                    }))),
                    _ => unsupported("function decay of non-function place"),
                }
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => {
                let ptr = self.ptr(pointer, obs)?;
                let count = self.int(amount, obs)?.to_bigint();
                let elem_size = match resolve_type(self.module, element)? {
                    Type::Function { .. } => 1,
                    _ => self.layout(element)?.size,
                };
                let scaled = count * BigInt::from(elem_size);
                let delta = if *subtract { -scaled } else { scaled };
                self.offset_ptr(ptr, delta, *overflow, site(value, "ptr_offset"))
                    .map(|ptr| Some(Val::Ptr(ptr)))
            }
            ValueKind::PointerDifference {
                left,
                right,
                element,
            } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.ptr(left, obs)?;
                let right = self.ptr(right, obs)?;
                let elem_size = match resolve_type(self.module, element)? {
                    Type::Function { .. } => 1,
                    _ => self.layout(element)?.size,
                };
                let at = site(value, "ptr_diff");
                if elem_size == 0 {
                    return Err(Stop::Ub {
                        kind: UbKind::PointerDifference,
                        at,
                    });
                }
                match (left.prov, right.prov) {
                    (Some(Provenance::Label(a)), Some(Provenance::Label(b))) => {
                        let a_addr = self.memory.label_addr(a);
                        let b_addr = self.memory.label_addr(b);
                        let diff =
                            (BigInt::from(a_addr) - BigInt::from(b_addr)) / BigInt::from(elem_size);
                        if !ty.fits(&diff) {
                            return Err(Stop::Ub {
                                kind: UbKind::SignedOverflow,
                                at,
                            });
                        }
                        Ok(Some(Val::Int(FastInt::from_int(&Int::new(diff, ty)))))
                    }
                    (Some(Provenance::Alloc(a)), Some(Provenance::Alloc(b))) if a == b => {
                        let Some(alloc) = self.memory.get(a) else {
                            return Err(Stop::Ub {
                                kind: UbKind::InvalidPointer,
                                at,
                            });
                        };
                        if !alloc.live {
                            return Err(Stop::Ub {
                                kind: UbKind::UseAfterScope,
                                at,
                            });
                        }
                        let len = alloc.bytes.len() as i128;
                        if left.offset < 0
                            || left.offset > len
                            || right.offset < 0
                            || right.offset > len
                        {
                            return Err(Stop::Ub {
                                kind: UbKind::PointerDifference,
                                at,
                            });
                        }
                        let diff = (BigInt::from(left.offset) - BigInt::from(right.offset))
                            / BigInt::from(elem_size);
                        if !ty.fits(&diff) {
                            return Err(Stop::Ub {
                                kind: UbKind::SignedOverflow,
                                at,
                            });
                        }
                        Ok(Some(Val::Int(FastInt::from_int(&Int::new(diff, ty)))))
                    }
                    _ => Err(Stop::Ub {
                        kind: UbKind::PointerDifference,
                        at,
                    }),
                }
            }
            ValueKind::Aggregate { members, zero_fill } => {
                self.eval_aggregate(value, members, *zero_fill, obs)
            }
            ValueKind::CodeUnits(units) => {
                let layout = self.layout(&value.ty)?;
                let size = check_alloc_size(layout.size, "string")?;
                let Type::Array { element, .. } = resolve_type(self.module, &value.ty)? else {
                    return unsupported(format!("code units for non-array {}", value.ty));
                };
                let elem_ty = self.int_type(element)?;
                let elem_size = self.layout(element)?.size as usize;
                let mut bytes = vec![Byte::zero(); size];
                for (i, &unit) in units.iter().enumerate() {
                    let encoded = encode_int(
                        &Int::new(elem_ty.wrap(&BigInt::from(unit)), elem_ty),
                        elem_size,
                        self.module.target.endian,
                    );
                    let start = i * elem_size;
                    let end = start + encoded.len();
                    if let Some(slice) = bytes.get_mut(start..end) {
                        slice.copy_from_slice(&encoded);
                    }
                }
                Ok(Some(Val::Bytes(bytes)))
            }
            ValueKind::Assert {
                condition, message, ..
            } => {
                let ok = match condition {
                    Some(cond) => self.condition_value(cond, obs)?,
                    None => false,
                };
                if ok {
                    Ok(None)
                } else {
                    Err(Stop::Trap {
                        at: Site {
                            op: message.clone().unwrap_or_else(|| "assert".to_owned()),
                            loc: Some(value.node.expansion),
                        },
                    })
                }
            }
            ValueKind::Copy { operand, .. } => self.eval_val(operand, obs),
            ValueKind::Void => Ok(None),
            ValueKind::Store {
                place,
                value: stored,
                ordering,
            } => {
                if ordering.is_none()
                    && !place.access.volatile
                    && let PlaceKind::Binding(id) = &place.kind
                    && let Some(slot) = self.slot_of(*id)
                {
                    let val = self.require_val(stored, obs)?;
                    self.frame
                        .sequencing
                        .slot(slot, true, value.node.expansion)?;
                    if let Some(o) = obs.as_deref_mut() {
                        let s = val_to_scalar(&val);
                        o.on_binding_write(*id, place.id, s.as_ref());
                    }
                    self.frame.slots[slot] = SlotState::Init(val.clone());
                    return Ok(Some(val));
                }
                let target = self.resolve_place(place, obs)?;
                let val = self.require_val(stored, obs)?;
                if let Some(atomicity) = ordering {
                    self.eval_atomicity(atomicity, obs)?;
                    self.start_atomic(Some(&target), is_relaxed(&atomicity.order))?;
                }
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&val);
                    o.on_binding_write(*id, place.id, s.as_ref());
                }
                self.store_resolved(&target, &place.ty, &val, site(value, "store"))?;
                self.record_trace_write(
                    &target,
                    &place.ty,
                    &val,
                    place.access.volatile,
                    ordering.as_ref(),
                );
                Ok(Some(val))
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering,
            } => {
                if ordering.is_none()
                    && !place.access.volatile
                    && let PlaceKind::Binding(id) = &place.kind
                    && let Some(slot) = self.slot_of(*id)
                {
                    self.frame
                        .sequencing
                        .slot(slot, false, value.node.expansion)?;
                    let old = match &self.frame.slots[slot] {
                        SlotState::Init(val) => val.clone(),
                        SlotState::Uninit => {
                            return Err(Stop::Ub {
                                kind: UbKind::UninitializedRead,
                                at: site(value, "update"),
                            });
                        }
                    };
                    if let Some(o) = obs.as_deref_mut() {
                        let s = val_to_scalar(&old);
                        o.on_binding_read(*id, s.as_ref());
                    }
                    self.frame.old.push(old.clone());
                    let new = self.require_val(computation, obs);
                    self.frame.old.pop();
                    let new = new?;
                    self.frame
                        .sequencing
                        .slot(slot, true, value.node.expansion)?;
                    if let Some(o) = obs.as_deref_mut() {
                        let s = val_to_scalar(&new);
                        o.on_binding_write(*id, place.id, s.as_ref());
                    }
                    self.frame.slots[slot] = SlotState::Init(new.clone());
                    return Ok(Some(if *postfix { old } else { new }));
                }
                let target = self.resolve_place(place, obs)?;
                if let Some(atomicity) = ordering {
                    self.eval_atomicity(atomicity, obs)?;
                    self.start_atomic(Some(&target), is_relaxed(&atomicity.order))?;
                }
                let old = self.load_resolved(&target, &place.ty, site(value, "update"))?;
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&old);
                    o.on_binding_read(*id, s.as_ref());
                }
                self.frame.old.push(old.clone());
                let new = self.require_val(computation, obs);
                self.frame.old.pop();
                let new = new?;
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&new);
                    o.on_binding_write(*id, place.id, s.as_ref());
                }
                self.store_resolved(&target, &place.ty, &new, site(value, "update"))?;
                if self.trace.is_some()
                    && let Some(atomicity) = ordering
                {
                    let (t, offset, size) = self.resolved_target_info(&target);
                    if let Some(trace) = &mut self.trace {
                        trace.push(TraceEvent::AtomicUpdate {
                            target: t,
                            offset,
                            size,
                            order: format!("{:?}", atomicity.order),
                        });
                    }
                }
                Ok(Some(if *postfix { old } else { new }))
            }
            ValueKind::OldValue => match self.frame.old.last() {
                Some(old) => Ok(Some(old.clone())),
                None => unsupported("old value outside an update"),
            },
            ValueKind::Read { place, ordering } => {
                if ordering.is_none()
                    && !place.access.volatile
                    && let PlaceKind::Binding(id) = &place.kind
                    && let Some(slot) = self.slot_of(*id)
                {
                    self.frame
                        .sequencing
                        .slot(slot, false, value.node.expansion)?;
                    return match &self.frame.slots[slot] {
                        SlotState::Init(val) => {
                            if let Some(o) = obs.as_deref_mut() {
                                let s = val_to_scalar(val);
                                o.on_binding_read(*id, s.as_ref());
                            }
                            Ok(Some(val.clone()))
                        }
                        SlotState::Uninit => Err(Stop::Ub {
                            kind: UbKind::UninitializedRead,
                            at: site(value, "read"),
                        }),
                    };
                }
                let target = self.resolve_read_place(place, obs)?;
                if let Some(atomicity) = ordering {
                    self.eval_atomicity(atomicity, obs)?;
                    self.start_atomic(Some(&target), is_relaxed(&atomicity.order))?;
                }
                let val = self.load_resolved(&target, &value.ty, site(value, "read"))?;
                self.record_trace_read(&target, place.access.volatile, ordering.as_ref());
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&val);
                    o.on_binding_read(*id, s.as_ref());
                }
                Ok(Some(val))
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                if self.condition_value(condition, obs)? {
                    self.eval_val(then_value, obs)
                } else {
                    self.eval_val(else_value, obs)
                }
            }
            ValueKind::Sequence { left, right } => {
                self.eval_val(left, obs)?;
                self.eval_val(right, obs)
            }
            ValueKind::StatementExpression(evaluation) => self.evaluation(evaluation, obs),
            ValueKind::Call {
                callee, arguments, ..
            } => {
                let id = match callee {
                    Callee::Direct(id) => *id,
                    Callee::Indirect(expr) => {
                        let ptr = self.ptr(expr, obs)?;
                        self.memory.resolve_function(ptr, site(expr, "call"))?
                    }
                };
                let Some(function) = self.functions.get(&id).copied() else {
                    return unsupported(format!("call to non-function %{}", id.0));
                };
                if let Some(result) = self.resumed_result(value) {
                    return self.integer(value, &BigInt::from(result));
                }
                let args = arguments
                    .iter()
                    .map(|argument| self.require_val(argument, obs))
                    .collect::<Result<Vec<_>, _>>()?;
                if function.body.is_none() && function.name == "RaiseException" {
                    self.raise_exception(&args, &site(value, "RaiseException"), obs)?;
                    return Ok(None);
                }
                if function.body.is_none()
                    && let Some(result) =
                        self.jump_call(value, function, &args, &site(value, &function.name))?
                {
                    return Ok(Some(result));
                }
                if function.body.is_none()
                    && let Some(result) = self.builtin(value, function, arguments, &args)
                {
                    return result;
                }
                let function = self.call_target(function, value, obs)?;
                let environment = self.environment(id)?;
                self.call_within(environment, function, args, arguments, obs)
            }
            ValueKind::Overflow {
                op,
                left,
                right,
                result,
            } => {
                let ty = self.int_type(&value.ty)?;
                let result_type = self.int_type(result.ty())?;
                let left = self.int(left, obs)?.to_bigint();
                let right = self.int(right, obs)?.to_bigint();
                let exact = match op {
                    ArithOp::Add => left + right,
                    ArithOp::Sub => left - right,
                    ArithOp::Mul => left * right,
                    _ => return unsupported(format!("overflow_{op}")),
                };
                if let Some(place) = result.place() {
                    let target = self.resolve_place(place, obs)?;
                    let wrapped = Val::Int(FastInt::from_int(&Int::new(
                        result_type.wrap(&exact),
                        result_type,
                    )));
                    if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                        let s = val_to_scalar(&wrapped);
                        o.on_binding_write(*id, place.id, s.as_ref());
                    }
                    self.store_resolved(&target, &place.ty, &wrapped, site(value, "overflow"))?;
                }
                Ok(Some(Val::Int(FastInt::truth(
                    !result_type.fits(&exact),
                    ty,
                ))))
            }
            ValueKind::Convert {
                kind,
                operand,
                semantics,
                ..
            } => self.convert(value, *kind, operand, *semantics, obs),
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => self.arith(value, *op, left, right, *semantics, obs),
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } if matches!(
                resolve_type(self.module, &value.ty)?,
                Type::Vector { .. } | Type::Complex(_)
            ) =>
            {
                self.component_unary(value, *op, operand, *semantics, obs)
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => match (op, semantics) {
                (UnaryArithOp::Neg, ArithSema::Exact | ArithSema::Floating { .. })
                    if self.float_type(&value.ty).is_ok() =>
                {
                    let operand = self.float(operand, obs)?;
                    float::neg(operand).map(|val| Some(Val::Float(val)))
                }
                (UnaryArithOp::Neg, ArithSema::FixedPoint { overflow, .. }) => {
                    self.fixed_neg(value, operand, *overflow, obs)
                }
                (UnaryArithOp::Neg, ArithSema::Integer { overflow }) => {
                    let ty = self.int_type(&value.ty)?;
                    let operand = self.typed(operand, ty, obs)?;
                    Ok(Some(Val::Int(operand.neg(*overflow, site(value, op))?)))
                }
                (UnaryArithOp::Not, ArithSema::Exact) => {
                    let ty = self.int_type(&value.ty)?;
                    let operand = self.typed(operand, ty, obs)?;
                    Ok(Some(Val::Int(operand.not())))
                }
                (UnaryArithOp::ByteSwap, _) => {
                    let val = self.require_val(operand, obs)?;
                    let mut bytes = self.memory.encode_val(self.module, &operand.ty, &val)?;
                    bytes.reverse();
                    self.memory
                        .decode_val(self.module, &value.ty, &bytes, site(value, op))
                        .map(Some)
                }
                _ => unsupported(format!("{op} with {semantics:?}")),
            },
            ValueKind::Compare {
                op, left, right, ..
            } if self.is_imaginary(&left.ty)? || self.is_imaginary(&right.ty)? => {
                self.imaginary_compare(value, *op, left, right, obs)
            }
            ValueKind::Compare {
                op, left, right, ..
            } if self.has_components(&left.ty)? || self.has_components(&right.ty)? => {
                self.component_compare(value, *op, left, right, obs)
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let ty = self.int_type(&value.ty)?;
                let operand_ty = &left.ty;
                let left = self.require_val(left, obs)?;
                let right = self.require_val(right, obs)?;
                let (left, right) = self.force_compared(left, right, operand_ty)?;
                let truth = match (left, right) {
                    (Val::Int(left), Val::Int(right)) => {
                        if left.ty != right.ty {
                            return unsupported(format!(
                                "compare of {} and {}",
                                left.to_int(),
                                right.to_int()
                            ));
                        }
                        left.compare(&right, *op)
                    }
                    (Val::Float(left), Val::Float(right)) => float::compare(*op, left, right)?,
                    (Val::Ptr(left), Val::Ptr(right)) => {
                        let (l, r) = if left.prov == right.prov && left.prov.is_some() {
                            (left.offset, right.offset)
                        } else {
                            (
                                i128::from(self.memory.addr_of(left)),
                                i128::from(self.memory.addr_of(right)),
                            )
                        };
                        match op {
                            CompareOp::Eq => l == r,
                            CompareOp::Ne => l != r,
                            CompareOp::Lt => l < r,
                            CompareOp::Le => l <= r,
                            CompareOp::Gt => l > r,
                            CompareOp::Ge => l >= r,
                        }
                    }
                    _ => return unsupported("compare of mismatched value kinds"),
                };
                Ok(Some(Val::Int(FastInt::truth(truth, ty))))
            }
            ValueKind::FloatClass { test, operand } => {
                let ty = self.int_type(&value.ty)?;
                let operand = self.float(operand, obs)?;
                let truth = float::classify(*test, operand)?;
                Ok(Some(Val::Int(FastInt::truth(truth, ty))))
            }
            ValueKind::Logical { op, left, right } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.condition_value(left, obs)?;
                let result = match op {
                    LogicalOp::And => left && self.condition_value(right, obs)?,
                    LogicalOp::Or => left || self.condition_value(right, obs)?,
                };
                Ok(Some(Val::Int(FastInt::truth(result, ty))))
            }
            ValueKind::CompareExchange {
                place,
                expected,
                desired,
                success,
                failure,
                sync_scope,
                weak,
                form,
            } => {
                let target = self.resolve_place(place, obs)?;
                let exp_ptr = if *form == CompareExchangeForm::WriteBack {
                    Some(self.ptr(expected, obs)?)
                } else {
                    None
                };
                let direct_expected = if exp_ptr.is_none() {
                    Some(self.require_val(expected, obs)?)
                } else {
                    None
                };
                let desired_val = self.require_val(desired, obs)?;
                self.eval_order(success, obs)?;
                self.eval_order(failure, obs)?;
                self.eval_scope(sync_scope, obs)?;
                self.eval_weakness(weak, obs)?;
                self.start_atomic(Some(&target), is_relaxed(success))?;
                let (exp_loc, exp_val) = match exp_ptr {
                    Some(ptr) => {
                        let size = self.layout(&place.ty)?.size;
                        let exp_at = site(expected, "cmpxchg-expected");
                        let (alloc, offset) = self.resolve_ptr_memory(ptr, size, exp_at.clone())?;
                        let exp_place = ResolvedPlace::Memory {
                            alloc,
                            offset,
                            size,
                        };
                        let val = self.load_resolved(&exp_place, &place.ty, exp_at.clone())?;
                        (Some((exp_place, exp_at)), val)
                    }
                    None => (None, direct_expected.expect("non-writeback expected value")),
                };
                let at = site(value, "compare_exchange");
                let current = self.load_resolved(&target, &place.ty, at.clone())?;
                if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                    let s = val_to_scalar(&current);
                    o.on_binding_read(*id, s.as_ref());
                }
                let matched = self.vals_cmpxchg_equal(&current, &exp_val);
                if matched {
                    if let (PlaceKind::Binding(id), Some(o)) = (&place.kind, obs.as_deref_mut()) {
                        let s = val_to_scalar(&desired_val);
                        o.on_binding_write(*id, place.id, s.as_ref());
                    }
                    self.store_resolved(&target, &place.ty, &desired_val, at)?;
                } else if let Some((exp_place, exp_at)) = exp_loc {
                    self.store_resolved(&exp_place, &place.ty, &current, exp_at)?;
                }
                if self.trace.is_some() {
                    let (t, offset, size) = self.resolved_target_info(&target);
                    if let Some(trace) = &mut self.trace {
                        trace.push(TraceEvent::CompareExchange {
                            target: t,
                            offset,
                            size,
                            order: format!("{success:?}/{failure:?}"),
                        });
                    }
                }
                match form {
                    CompareExchangeForm::WriteBack | CompareExchangeForm::Success => {
                        let bool_ty = self.int_type(&value.ty)?;
                        Ok(Some(Val::Int(FastInt::truth(matched, bool_ty))))
                    }
                    CompareExchangeForm::Old => Ok(Some(current)),
                }
            }
            ValueKind::Fence { ordering, .. } => {
                self.eval_atomicity(ordering, obs)?;
                self.start_atomic(None, is_relaxed(&ordering.order))?;
                if let Some(trace) = &mut self.trace {
                    trace.push(TraceEvent::Fence {
                        order: format!("{:?}", ordering.order),
                    });
                }
                Ok(None)
            }
            ValueKind::LabelAddress(id) => {
                self.memory_dirty = true;
                let width = pointer_width(self.module, &value.ty)?;
                Ok(Some(Val::Ptr(Pointer {
                    prov: Some(Provenance::Label(*id)),
                    offset: 0,
                    width,
                })))
            }
            ValueKind::Seh(intrinsic) => self.seh_value(value, *intrinsic),
            ValueKind::VaArg {
                list, convention, ..
            } => self.va_arg(value, list, *convention, obs),
            ValueKind::VaStart { list, convention } => self.va_start(value, list, *convention, obs),
            ValueKind::VaEnd { list, convention } => self.va_end(value, list, *convention, obs),
            ValueKind::VaCopy {
                destination,
                source,
                convention,
            } => self.va_copy(value, destination, source, *convention, obs),
            ValueKind::Capture { id, extent, value } => {
                let extent = self.int(extent, obs)?;
                self.bind_extent(*id, extent)?;
                self.eval_val(value, obs)
            }
            ValueKind::Block(block) => self.block_literal(value, block),
            ValueKind::Lane { vector, index } => self.eval_lane(value, vector, index, obs),
            ValueKind::Shuffle { left, right, mask } => {
                self.eval_shuffle(value, left, right.as_deref(), mask, obs)
            }
            ValueKind::Intrinsic { name, arguments } => {
                self.eval_intrinsic(value, name, arguments, obs)
            }
        }
    }

    fn eval_order(
        &mut self,
        order: &'m MemoryOrder,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        if let MemoryOrder::Dynamic(value) = order {
            self.int(value, obs)?;
        }
        Ok(())
    }

    fn eval_scope(
        &mut self,
        scope: &'m SyncScope,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        if let SyncScope::Dynamic(value) = scope {
            self.int(value, obs)?;
        }
        Ok(())
    }

    fn eval_atomicity(
        &mut self,
        atomicity: &'m Atomicity,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        self.eval_order(&atomicity.order, obs)?;
        self.eval_scope(&atomicity.scope, obs)
    }

    fn eval_weakness(
        &mut self,
        weak: &'m Weakness,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        if let Weakness::Dynamic(value) = weak {
            self.int(value, obs)?;
        }
        Ok(())
    }

    fn vals_cmpxchg_equal(&mut self, left: &Val, right: &Val) -> bool {
        match (left, right) {
            (Val::Undefined, _) | (_, Val::Undefined) => self.memory.choices.pick(2) == 1,
            (Val::Int(a), Val::Int(b)) => a == b,
            (Val::Float(a), Val::Float(b)) => a == b,
            (Val::Ptr(a), Val::Ptr(b)) => {
                a == b || self.memory.addr_of(*a) == self.memory.addr_of(*b)
            }
            (Val::Bytes(a), Val::Bytes(b)) => {
                if a.len() != b.len() {
                    return false;
                }
                let ptr_width = self.module.target.pointer.size_bytes as u32 * 8;
                a.iter().zip(b).all(|(x, y)| match (*x, *y) {
                    (x, y) if x == y => true,
                    (
                        Byte::Bits { init: 0xFF, value },
                        Byte::Ptr {
                            prov,
                            offset,
                            index,
                        },
                    )
                    | (
                        Byte::Ptr {
                            prov,
                            offset,
                            index,
                        },
                        Byte::Bits { init: 0xFF, value },
                    ) => {
                        let addr = self.memory.addr_of(Pointer {
                            prov: Some(prov),
                            offset,
                            width: ptr_width,
                        });
                        let shift = u32::from(index) * 8;
                        let byte = if shift < 64 { (addr >> shift) as u8 } else { 0 };
                        value == byte
                    }
                    (
                        Byte::Ptr {
                            prov: pa,
                            offset: oa,
                            index: ia,
                        },
                        Byte::Ptr {
                            prov: pb,
                            offset: ob,
                            index: ib,
                        },
                    ) => {
                        let aa = self.memory.addr_of(Pointer {
                            prov: Some(pa),
                            offset: oa,
                            width: ptr_width,
                        });
                        let ab = self.memory.addr_of(Pointer {
                            prov: Some(pb),
                            offset: ob,
                            width: ptr_width,
                        });
                        let sa = u32::from(ia) * 8;
                        let sb = u32::from(ib) * 8;
                        let ba = if sa < 64 { (aa >> sa) as u8 } else { 0 };
                        let bb = if sb < 64 { (ab >> sb) as u8 } else { 0 };
                        ba == bb
                    }
                    _ => false,
                })
            }
            _ => false,
        }
    }

    fn clear_padding_alloc(
        &mut self,
        alloc: AllocId,
        offset: u64,
        ty: &Type,
        at: Site,
    ) -> Result<(), Stop> {
        let keep = padding_keep(self.module, ty)?;
        let len = keep.len() as u64;
        let current = self.memory.check_read(alloc, offset, len, at.clone())?;
        let partial = |(byte, mask): (&Byte, &u8)| {
            !matches!(mask, 0 | 0xFF) && matches!(byte, Byte::Ptr { .. })
        };
        if current.iter().zip(&keep).any(partial) {
            let mut concrete = current.to_vec();
            self.memory.expose(&mut concrete);
            self.memory
                .check_write(alloc, offset, len, at.clone())?
                .copy_from_slice(&concrete);
        }
        let dst = self.memory.check_write(alloc, offset, len, at)?;
        for (byte, &mask) in dst.iter_mut().zip(&keep) {
            if mask == 0xFF {
                continue;
            }
            if mask == 0x00 {
                *byte = Byte::zero();
                continue;
            }
            match byte {
                Byte::Bits { value, init } => {
                    *value &= mask;
                    *init |= !mask;
                }
                Byte::Undef | Byte::Ptr { .. } => {}
            }
        }
        Ok(())
    }

    fn convert(
        &mut self,
        value: &'m Value,
        kind: ConversionKind,
        operand: &'m Value,
        semantics: ConversionSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        let sema_round = match semantics {
            ConversionSema::Floating(floating) | ConversionSema::IntToFloat { floating, .. } => {
                self.effective_round(floating.rounding)
            }
            _ => Round::NearestTiesToEven,
        };
        if matches!(
            kind,
            ConversionKind::RealToImaginary
                | ConversionKind::ImaginaryToReal
                | ConversionKind::ImaginaryToComplex
                | ConversionKind::ComplexToImaginary
                | ConversionKind::ImaginaryConvert
        ) {
            return self.imaginary_conversion(value, kind, operand, sema_round, obs);
        }
        if matches!(
            kind,
            ConversionKind::RealToComplex
                | ConversionKind::ComplexToReal
                | ConversionKind::ComplexToImag
                | ConversionKind::ComplexConvert
                | ConversionKind::VectorSplat
        ) || (matches!(resolve_type(self.module, &value.ty)?, Type::Vector { .. })
            && !matches!(
                kind,
                ConversionKind::BitCast | ConversionKind::VectorBitCast
            ))
        {
            return self.convert_components(value, kind, operand, sema_round, obs);
        }
        match kind {
            ConversionKind::IntToFixed
            | ConversionKind::FixedToInt
            | ConversionKind::FloatToFixed
            | ConversionKind::FixedToFloat
            | ConversionKind::FixedConvert => {
                self.fixed_conversion(value, kind, operand, semantics, obs)
            }
            ConversionKind::FloatWiden
            | ConversionKind::FloatNarrow
            | ConversionKind::FloatConvert => {
                let to = self.float_type(&value.ty)?;
                let operand = self.float(operand, obs)?;
                float::convert_float(operand, to, sema_round).map(|val| Some(Val::Float(val)))
            }
            ConversionKind::IntToFloat => {
                let to = self.float_type(&value.ty)?;
                let operand = self.int(operand, obs)?.to_int();
                float::int_to_float(&operand, to, sema_round).map(|val| Some(Val::Float(val)))
            }
            ConversionKind::FloatToInt => {
                let ty = self.int_type(&value.ty)?;
                let operand = self.float(operand, obs)?;
                float::float_to_int(operand, ty, site(value, kind))
                    .map(|val| Some(Val::Int(FastInt::from_int(&val))))
            }
            ConversionKind::PointerCast | ConversionKind::AddressSpaceCast => {
                let width = pointer_width(self.module, &value.ty)?;
                let ptr = self.ptr(operand, obs)?;
                if width == ptr.width {
                    return Ok(Some(Val::Ptr(ptr)));
                }
                let addr = self.memory.addr_of(ptr);
                let wrapped = wrap_unsigned_bits(i128::from(addr), width) as i128;
                Ok(Some(Val::Ptr(Pointer {
                    prov: None,
                    offset: wrapped,
                    width,
                })))
            }
            ConversionKind::PtrToInt => {
                let ty = self.int_type(&value.ty)?;
                let ptr = self.ptr(operand, obs)?;
                let addr = self.memory.addr_of(ptr);
                Ok(Some(Val::Int(FastInt::from_u64_wrapped(addr, ty))))
            }
            ConversionKind::IntToPtr => {
                let width = pointer_width(self.module, &value.ty)?;
                let int = self.int(operand, obs)?;
                let addr = i128::try_from(&int.to_bigint()).unwrap_or(0);
                let wrapped = wrap_unsigned_bits(addr, width) as i128;
                Ok(Some(Val::Ptr(Pointer {
                    prov: None,
                    offset: wrapped,
                    width,
                })))
            }
            ConversionKind::BitCast | ConversionKind::VectorBitCast => {
                let val = self.require_val(operand, obs)?;
                let bytes = self.memory.encode_val(self.module, &operand.ty, &val)?;
                let target_size = self.layout(&value.ty)?.size as usize;
                if bytes.len() != target_size {
                    return unsupported(format!(
                        "bitcast size mismatch {} -> {}",
                        operand.ty, value.ty
                    ));
                }
                self.memory
                    .decode_val(self.module, &value.ty, &bytes, site(value, "bitcast"))
                    .map(Some)
            }
            _ => {
                let ty = self.int_type(&value.ty)?;
                let val = self.require_val(operand, obs)?;
                if matches!(val, Val::Undefined)
                    && matches!(kind, ConversionKind::Truncate | ConversionKind::Reinterpret)
                {
                    return Ok(Some(val));
                }
                let operand = self.as_int(val, &operand.ty)?;
                let from = operand.ty;
                let legal = match kind {
                    ConversionKind::Widen => ty.width >= from.width,
                    ConversionKind::Truncate => ty.width <= from.width,
                    ConversionKind::Reinterpret => ty.width == from.width,
                    ConversionKind::EnumToInt | ConversionKind::IntToEnum => true,
                    ConversionKind::FromBool => from.boolean,
                    _ => return unsupported(format!("conversion {kind}")),
                };
                if !legal || ty.boolean {
                    return unsupported(format!("{kind} from {from:?} to {}", value.ty));
                }
                if let Some(o) = obs.as_deref_mut() {
                    o.on_convert(value.node.id, kind, semantics, &operand.to_int(), ty);
                }
                Ok(Some(Val::Int(operand.convert_to(ty))))
            }
        }
    }

    fn arith(
        &mut self,
        value: &'m Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
        obs: &mut Option<&mut dyn Observer>,
    ) -> ValOutcome {
        if matches!(
            semantics,
            ArithSema::Floating { .. } | ArithSema::ComplexFloating { .. }
        ) && (self.is_imaginary(&left.ty)? || self.is_imaginary(&right.ty)?)
        {
            return self.imaginary_arith(value, op, left, right, semantics, obs);
        }
        if matches!(resolve_type(self.module, &value.ty)?, Type::Complex(_)) {
            return self.complex_arith(value, op, left, right, semantics, obs);
        }
        if matches!(resolve_type(self.module, &value.ty)?, Type::Vector { .. }) {
            return self.vector_arith(value, op, left, right, semantics, obs);
        }
        if let ArithSema::FixedPoint { .. } = semantics {
            return self.fixed_arith(value, op, left, right, semantics, obs);
        }
        if let ArithSema::Floating { floating, contract } = semantics {
            let round = self.effective_round(floating.rounding);
            if matches!(op, ArithOp::Add | ArithOp::Sub)
                && contract != Contraction::Off
                && !self.float_type(&value.ty)?.is_decimal()
            {
                if let Some((a, b, neg_mul)) = peel_contractible_mul(left, floating.rounding)
                    && !self.is_imaginary(&a.ty)?
                {
                    self.saw_contractible = true;
                    let a = self.float(a, obs)?;
                    let b = self.float(b, obs)?;
                    let c = self.float(right, obs)?;
                    let out = if self.fuse_contraction {
                        let a = if neg_mul { float::neg(a)? } else { a };
                        let c = if op == ArithOp::Sub {
                            float::neg(c)?
                        } else {
                            c
                        };
                        float::fma(a, b, c, round)?
                    } else {
                        let prod = float::arith(ArithOp::Mul, a, b, round)?;
                        let prod = if neg_mul { float::neg(prod)? } else { prod };
                        float::arith(op, prod, c, round)?
                    };
                    return Ok(Some(Val::Float(out)));
                }
                if let Some((a, b, neg_mul)) = peel_contractible_mul(right, floating.rounding)
                    && !self.is_imaginary(&a.ty)?
                {
                    self.saw_contractible = true;
                    let c = self.float(left, obs)?;
                    let a = self.float(a, obs)?;
                    let b = self.float(b, obs)?;
                    let out = if self.fuse_contraction {
                        let flip = (op == ArithOp::Sub) ^ neg_mul;
                        let a = if flip { float::neg(a)? } else { a };
                        float::fma(a, b, c, round)?
                    } else {
                        let prod = float::arith(ArithOp::Mul, a, b, round)?;
                        let prod = if neg_mul { float::neg(prod)? } else { prod };
                        float::arith(op, c, prod, round)?
                    };
                    return Ok(Some(Val::Float(out)));
                }
            }
            let left = self.float(left, obs)?;
            let right = self.float(right, obs)?;
            return float::arith(op, left, right, round).map(|val| Some(Val::Float(val)));
        }
        let ty = self.int_type(&value.ty)?;
        let shift = matches!(op, ArithOp::Shl | ArithOp::Shr);
        let left = self.typed(left, ty, obs)?;
        let right = if shift {
            self.int(right, obs)?
        } else {
            self.typed(right, ty, obs)?
        };
        int_arith(op, left, right, semantics, site(value, op)).map(|val| Some(Val::Int(val)))
    }
}

fn int_arith(
    op: ArithOp,
    left: FastInt,
    right: FastInt,
    semantics: ArithSema,
    at: Site,
) -> Result<FastInt, Stop> {
    let result = match (op, semantics) {
        (ArithOp::Add | ArithOp::Sub | ArithOp::Mul, ArithSema::Integer { overflow }) => {
            left.add_sub_mul(&right, op, overflow, at)?
        }
        (ArithOp::Div | ArithOp::Rem, ArithSema::Division { min_by_neg_one, .. }) => {
            left.div_rem(&right, op, min_by_neg_one, at)?
        }
        (ArithOp::And | ArithOp::Or | ArithOp::Xor, ArithSema::Exact) => left.bitwise(&right, op),
        (
            ArithOp::Shl,
            ArithSema::ShiftLeft {
                overflow,
                negative_left,
                ..
            },
        ) => left.shl(&right, overflow, negative_left, at)?,
        (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => left.shr(&right, fill, at)?,
        _ => return unsupported(format!("{op} with {semantics:?}")),
    };
    Ok(result)
}

#[cfg(test)]
mod tests {
    use super::*;
    use slate_ir::ast::Loc;
    use slate_ir::target_info::TargetInfo;
    use slate_ir::{FunctionSemantics, Linkage};

    fn span<T>(value: T) -> Span<T> {
        let loc = Loc::new(Default::default(), 0, 0);
        Span::new(value, loc, loc)
    }

    fn bool_const(flag: bool) -> Value {
        Value {
            ty: Type::Bool,
            node: span(ValueKind::Constant(Number::Bool(flag))),
        }
    }

    fn int_const(n: u64) -> Value {
        Value {
            ty: Type::integer(32, true),
            node: span(ValueKind::Constant(Number::Integer(n.into()))),
        }
    }

    fn single_fn(body: Vec<Span<Statement>>) -> Module {
        let mut module = Module::new(TargetInfo::default());
        let id = module.fresh_binding();
        module.functions.push(span(Function {
            id,
            name: "f".into(),
            parameters: Parameters::Prototype {
                fixed: Vec::new(),
                variadic: false,
            },
            return_type: Some(Type::integer(32, true)),
            abi: None,
            linkage: Linkage::External,
            symbol: Default::default(),
            semantics: FunctionSemantics::default(),
            body: Some(body),
            fallthrough: None,
        }));
        module
    }

    #[test]
    fn assert_statement_and_value() {
        let pass_stmt = single_fn(vec![
            span(Statement::Assert {
                condition: Some(bool_const(true)),
                message: Some("ok".into()),
                debug_only: false,
            }),
            span(Statement::Return(Some(int_const(7)))),
        ]);
        let mut interp = Interpreter::new(&pass_stmt);
        assert_eq!(
            interp
                .run(&pass_stmt.functions[0].value, Vec::new())
                .unwrap(),
            ReturnVal::Scalar(Scalar::Int(Int::new(
                BigInt::from(7),
                int_type(&pass_stmt, &Type::integer(32, true)).unwrap()
            )))
        );

        let fail_stmt = single_fn(vec![
            span(Statement::Assert {
                condition: Some(bool_const(false)),
                message: Some("boom".into()),
                debug_only: false,
            }),
            span(Statement::Return(Some(int_const(7)))),
        ]);
        let mut interp = Interpreter::new(&fail_stmt);
        assert!(matches!(
            interp.run(&fail_stmt.functions[0].value, Vec::new()),
            Err(Stop::Trap { at }) if at.op == "boom"
        ));

        let fail_val = single_fn(vec![
            span(Statement::Expression(Value {
                ty: Type::Void,
                node: span(ValueKind::Assert {
                    condition: None,
                    message: Some("uncond".into()),
                    debug_only: true,
                }),
            })),
            span(Statement::Return(Some(int_const(7)))),
        ]);
        let mut interp = Interpreter::new(&fail_val);
        assert!(matches!(
            interp.run(&fail_val.functions[0].value, Vec::new()),
            Err(Stop::Trap { at }) if at.op == "uncond"
        ));
    }

    fn f32_const(val: f32) -> Value {
        Value {
            ty: Type::Numeric(NumericType::Float(FloatType::F32)),
            node: span(ValueKind::Constant(Number::FloatBits(u128::from(
                val.to_bits(),
            )))),
        }
    }

    fn f32_fn(expr: Value) -> Module {
        let mut module = Module::new(TargetInfo::default());
        let id = module.fresh_binding();
        module.functions.push(span(Function {
            id,
            name: "f".into(),
            parameters: Parameters::Prototype {
                fixed: Vec::new(),
                variadic: false,
            },
            return_type: Some(Type::Numeric(NumericType::Float(FloatType::F32))),
            abi: None,
            linkage: Linkage::External,
            symbol: Default::default(),
            semantics: FunctionSemantics::default(),
            body: Some(vec![span(Statement::Return(Some(expr)))]),
            fallthrough: None,
        }));
        module
    }

    fn f32_arith(
        op: ArithOp,
        left: Value,
        right: Value,
        rounding: Rounding,
        contract: Contraction,
    ) -> Value {
        Value {
            ty: Type::Numeric(NumericType::Float(FloatType::F32)),
            node: span(ValueKind::Arith {
                op,
                left: Box::new(left),
                right: Box::new(right),
                semantics: ArithSema::Floating {
                    floating: slate_ir::FloatingSemantics {
                        rounding,
                        exceptions: slate_ir::Exceptions::Ignore,
                    },
                    contract,
                },
            }),
        }
    }

    #[test]
    fn rounding_environment_vs_nearest_even() {
        let one = f32_const(1.0);
        let three = f32_const(3.0);
        let m_nearest = f32_fn(f32_arith(
            ArithOp::Div,
            one.clone(),
            three.clone(),
            Rounding::NearestEven,
            Contraction::Off,
        ));
        let m_env = f32_fn(f32_arith(
            ArithOp::Div,
            one,
            three,
            Rounding::Environment,
            Contraction::Off,
        ));
        let run_mode = |m: &Module, mode: Round| -> u32 {
            let mut interp = Interpreter::new(m);
            interp.set_rounding_mode(mode);
            match interp.run(&m.functions[0].value, Vec::new()).unwrap() {
                ReturnVal::Scalar(Scalar::Float(f)) => f.bits as u32,
                other => panic!("unexpected {other:?}"),
            }
        };
        let near = (1.0f32 / 3.0f32).to_bits();
        // NearestEven ignores runtime rounding_mode.
        assert_eq!(run_mode(&m_nearest, Round::NearestTiesToEven), near);
        assert_eq!(run_mode(&m_nearest, Round::TowardPositive), near);
        assert_eq!(run_mode(&m_nearest, Round::TowardNegative), near);
        // Environment follows runtime rounding_mode (1/3 rounds up in nearest-even).
        assert_eq!(run_mode(&m_env, Round::NearestTiesToEven), near);
        assert_eq!(run_mode(&m_env, Round::TowardPositive), near);
        assert_eq!(run_mode(&m_env, Round::TowardNegative), near - 1);
        assert_eq!(run_mode(&m_env, Round::TowardZero), near - 1);
    }

    #[test]
    fn contraction_on_off_and_fast() {
        // Choose a, b, c where unfused (a*b)+c != fma(a, b, c).
        let a = f32::from_bits(0x3f80_0001); // 1 + 2^-23
        let b = f32::from_bits(0x3f80_0001); // 1 + 2^-23
        let c = -(f32::from_bits(0x3f80_0002)); // -(1 + 2^-22)
        let unfused = (a * b) + c;
        let fused = a.mul_add(b, c);
        assert_ne!(unfused.to_bits(), fused.to_bits());

        for contract in [Contraction::Off, Contraction::On, Contraction::Fast] {
            let expr = f32_arith(
                ArithOp::Add,
                f32_arith(
                    ArithOp::Mul,
                    f32_const(a),
                    f32_const(b),
                    Rounding::NearestEven,
                    contract,
                ),
                f32_const(c),
                Rounding::NearestEven,
                contract,
            );
            let module = f32_fn(expr);
            let mut interp = Interpreter::new(&module);
            interp.set_fuse_contraction(false);
            let out_unfused = interp.run(&module.functions[0].value, Vec::new()).unwrap();
            assert_eq!(
                out_unfused,
                ReturnVal::Scalar(Scalar::Float(FloatVal::new(
                    FloatType::F32,
                    u128::from(unfused.to_bits())
                )))
            );
            assert_eq!(interp.saw_contractible(), contract != Contraction::Off);

            interp.set_fuse_contraction(true);
            let out_fused = interp.run(&module.functions[0].value, Vec::new()).unwrap();
            let expected = if contract == Contraction::Off {
                unfused
            } else {
                fused
            };
            assert_eq!(
                out_fused,
                ReturnVal::Scalar(Scalar::Float(FloatVal::new(
                    FloatType::F32,
                    u128::from(expected.to_bits())
                )))
            );
        }

        // Verify Sub and negated Mul contraction: c - (a * b) with c = 1 + 2^-22, a = b = 1 + 2^-23.
        let sub_expr = f32_arith(
            ArithOp::Sub,
            f32_const(-c),
            f32_arith(
                ArithOp::Mul,
                f32_const(a),
                f32_const(b),
                Rounding::NearestEven,
                Contraction::On,
            ),
            Rounding::NearestEven,
            Contraction::On,
        );
        let sub_module = f32_fn(sub_expr);
        let mut interp = Interpreter::new(&sub_module);
        interp.set_fuse_contraction(true);
        let out = interp
            .run(&sub_module.functions[0].value, Vec::new())
            .unwrap();
        assert_eq!(
            out,
            ReturnVal::Scalar(Scalar::Float(FloatVal::new(
                FloatType::F32,
                u128::from((-a).mul_add(b, -c).to_bits())
            )))
        );
    }
}
