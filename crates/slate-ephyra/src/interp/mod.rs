mod memory;

use memory::{
    AllocId, Byte, GlobalSlot, Memory, Pointer, Provenance, Val, auto_init_bytes, encode_int,
    layout_of, pointer_width, read_bitfield, record_layout, resolve_type, wrap_unsigned_bits,
    write_bitfield,
};
use num_bigint::BigInt;
use slate_ir::ast::Loc;
use slate_ir::{
    AggregateTarget, ArithOp, ArithSema, BindingId, Callee, CompareOp, ConversionKind, Evaluation,
    Fallthrough, Function, LogicalOp, Module, Number, NumericType, Overflow, Parameters, Place,
    PlaceKind, ShiftFill, Statement, StorageDuration, Type, TypeDefinitionKind, UnaryArithOp,
    Value, ValueKind,
};
use std::collections::HashMap;
use std::fmt;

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

    fn truth(value: bool, ty: IntType) -> Self {
        Self::new(BigInt::from(value as u8), ty)
    }

    fn is_true(&self) -> bool {
        self.value != BigInt::from(0)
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
pub enum UbKind {
    SignedOverflow,
    DivisionByZero,
    DivisionOverflow,
    ShiftAmount,
    NegativeShift,
    ShiftOverflow,
    UninitializedRead,
    MissingReturn,
    Unreachable,
    NullDeref,
    OutOfBounds,
    UseAfterScope,
    InvalidPointer,
    PointerOverflow,
    PointerDifference,
    ReadOnlyWrite,
}

impl fmt::Display for UbKind {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::SignedOverflow => "signed-overflow",
            Self::DivisionByZero => "division-by-zero",
            Self::DivisionOverflow => "division-overflow",
            Self::ShiftAmount => "shift-amount",
            Self::NegativeShift => "negative-shift",
            Self::ShiftOverflow => "shift-overflow",
            Self::UninitializedRead => "uninitialized-read",
            Self::MissingReturn => "missing-return",
            Self::Unreachable => "unreachable",
            Self::NullDeref => "null-deref",
            Self::OutOfBounds => "out-of-bounds",
            Self::UseAfterScope => "use-after-scope",
            Self::InvalidPointer => "invalid-pointer",
            Self::PointerOverflow => "pointer-overflow",
            Self::PointerDifference => "pointer-difference",
            Self::ReadOnlyWrite => "readonly-write",
        })
    }
}

#[derive(Debug, Clone)]
pub enum Stop {
    Ub { kind: UbKind, at: Site },
    Trap { at: Site },
    Unsupported(String),
    OutOfFuel,
}

#[derive(Debug, Clone)]
pub struct Site {
    pub op: String,
    pub loc: Option<Loc>,
}

pub type Outcome = Result<Option<Int>, Stop>;

type ValOutcome = Result<Option<Val>, Stop>;

enum Flow {
    Next,
    Break(BindingId),
    Continue(BindingId),
    Return(Option<Val>),
}

enum ResolvedPlace {
    Memory {
        alloc: AllocId,
        offset: u64,
        size: u64,
    },
    BitField {
        alloc: AllocId,
        unit_offset: u64,
        unit_size: u64,
        bit_offset: u64,
        width: u32,
    },
    Function(BindingId),
}

#[derive(Default)]
struct Frame {
    locals: HashMap<BindingId, AllocId>,
    allocs: Vec<AllocId>,
    scopes: Vec<usize>,
    old: Vec<Val>,
}

impl Frame {
    fn record_alloc(&mut self, id: AllocId) {
        self.allocs.push(id);
    }

    fn push_scope(&mut self) {
        self.scopes.push(self.allocs.len());
    }

    fn pop_scope(&mut self, memory: &mut Memory) {
        if let Some(mark) = self.scopes.pop() {
            for id in self.allocs.drain(mark..) {
                memory.free(id);
            }
        }
    }

    fn free_all(&mut self, memory: &mut Memory) {
        for id in self.allocs.drain(..) {
            memory.free(id);
        }
        self.scopes.clear();
    }
}

pub struct Interpreter<'m> {
    module: &'m Module,
    functions: HashMap<BindingId, &'m Function>,
    memory: Memory,
    frame: Frame,
    fuel: u64,
    depth: u32,
}

impl<'m> Interpreter<'m> {
    pub fn new(module: &'m Module) -> Self {
        Self {
            module,
            functions: module
                .functions
                .iter()
                .map(|function| (function.value.id, &function.value))
                .collect(),
            memory: Memory::new(),
            frame: Frame::default(),
            fuel: FUEL,
            depth: 0,
        }
    }

    pub fn parameter_types(&self, function: &Function) -> Result<Vec<IntType>, Stop> {
        match &function.parameters {
            Parameters::Prototype {
                fixed,
                variadic: false,
            } => fixed
                .iter()
                .map(|parameter| self.int_type(&parameter.ty))
                .collect(),
            Parameters::Prototype { variadic: true, .. } | Parameters::Unprototyped => {
                unsupported(format!("unprototyped or variadic @{}", function.name))
            }
        }
    }

    pub fn return_type(&self, function: &Function) -> Result<Option<IntType>, Stop> {
        match &function.return_type {
            None | Some(Type::Void) => Ok(None),
            Some(ty) => self.int_type(ty).map(Some),
        }
    }

    pub fn run(&mut self, function: &'m Function, arguments: Vec<Int>) -> Outcome {
        self.fuel = FUEL;
        self.depth = 0;
        self.frame = Frame::default();
        self.memory = Memory::new();
        self.init_globals();
        let arguments = arguments.into_iter().map(Val::Int).collect();
        let result = self.call(function, arguments)?;
        match result {
            None => {
                if self.return_type(function)?.is_some() {
                    return Err(Stop::Ub {
                        kind: UbKind::MissingReturn,
                        at: Site {
                            op: format!("@{}", function.name),
                            loc: None,
                        },
                    });
                }
                Ok(None)
            }
            Some(Val::Int(int)) => Ok(Some(int)),
            Some(Val::Ptr(_)) => unsupported(format!("pointer return from @{}", function.name)),
            Some(Val::Bytes(_)) => unsupported(format!("aggregate return from @{}", function.name)),
        }
    }

    fn init_globals(&mut self) {
        let mut pending = Vec::new();
        for global in &self.module.globals {
            if !global.definition && !global.common {
                continue;
            }
            let layout = match layout_of(self.module, &global.variable.ty) {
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
        for (id, global) in pending {
            if let Some(init) = &global.variable.initializer {
                match self.eval_val(init).and_then(|val| match val {
                    Some(val) => {
                        let bytes =
                            self.memory
                                .encode_val(self.module, &global.variable.ty, &val)?;
                        let len = bytes.len() as u64;
                        let at = site(init, "global-init");
                        let dst = self.memory.check_write(id, 0, len, at)?;
                        dst.copy_from_slice(&bytes);
                        Ok(())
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

fn unsupported<T>(what: impl Into<String>) -> Result<T, Stop> {
    Err(Stop::Unsupported(what.into()))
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
        | Type::FixedPoint(_)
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
        let layout = layout_of(self.module, ty)?;
        let align = align_override.unwrap_or(layout.align).max(layout.align);
        let alloc = self.memory.alloc(layout.size, align, fill, false)?;
        self.frame.record_alloc(alloc);
        self.frame.locals.insert(id, alloc);
        Ok(alloc)
    }

    fn init_alloc(&mut self, alloc: AllocId, ty: &Type, val: &Val, at: Site) -> Result<(), Stop> {
        let bytes = self.memory.encode_val(self.module, ty, val)?;
        let len = bytes.len() as u64;
        let dst = self.memory.check_write(alloc, 0, len, at)?;
        dst.copy_from_slice(&bytes);
        Ok(())
    }

    fn call(&mut self, function: &'m Function, arguments: Vec<Val>) -> ValOutcome {
        let Some(body) = &function.body else {
            return unsupported(format!("call to undefined @{}", function.name));
        };
        let Parameters::Prototype {
            fixed,
            variadic: false,
        } = &function.parameters
        else {
            return unsupported(format!(
                "call to unprototyped or variadic @{}",
                function.name
            ));
        };
        if fixed.len() != arguments.len() {
            return unsupported(format!("argument count for @{}", function.name));
        }
        if self.depth == MAX_DEPTH {
            return Err(Stop::OutOfFuel);
        }
        self.burn()?;
        let mut frame = Frame::default();
        let caller = std::mem::replace(&mut self.frame, frame);
        let result = (|| {
            for (parameter, argument) in fixed.iter().zip(arguments) {
                let alloc =
                    self.alloc_local(parameter.value.id, &parameter.ty, None, Byte::UNINIT)?;
                let at = Site {
                    op: format!("param {}", parameter.value.id.0),
                    loc: None,
                };
                self.init_alloc(alloc, &parameter.ty, &argument, at)?;
            }
            self.depth += 1;
            let flow = self.block(body);
            self.depth -= 1;
            flow
        })();
        self.frame.free_all(&mut self.memory);
        frame = std::mem::replace(&mut self.frame, caller);
        drop(frame);
        match result? {
            Flow::Return(value) => Ok(value),
            Flow::Next => match &function.fallthrough {
                Some(Fallthrough::ReturnZero) => match &function.return_type {
                    Some(ty) => Ok(Some(Val::Int(Int::new(
                        BigInt::from(0),
                        self.int_type(ty)?,
                    )))),
                    None => Ok(None),
                },
                Some(Fallthrough::ReturnVoid | Fallthrough::UndefinedIfUsed) | None => Ok(None),
                Some(Fallthrough::Undefined) => Err(Stop::Ub {
                    kind: UbKind::MissingReturn,
                    at: Site {
                        op: format!("@{}", function.name),
                        loc: None,
                    },
                }),
                Some(Fallthrough::Return(_)) => {
                    unsupported(format!("fallthrough value of @{}", function.name))
                }
            },
            Flow::Break(_) | Flow::Continue(_) => {
                unsupported(format!("break or continue out of @{}", function.name))
            }
        }
    }

    fn scoped_block(
        &mut self,
        statements: &'m [slate_ir::ast::Span<Statement>],
    ) -> Result<Flow, Stop> {
        self.frame.push_scope();
        let result = self.block(statements);
        self.frame.pop_scope(&mut self.memory);
        result
    }

    fn block(&mut self, statements: &'m [slate_ir::ast::Span<Statement>]) -> Result<Flow, Stop> {
        for statement in statements {
            match self.statement(statement)? {
                Flow::Next => {}
                flow => return Ok(flow),
            }
        }
        Ok(Flow::Next)
    }

    fn condition(&mut self, evaluation: &'m Evaluation) -> Result<bool, Stop> {
        match self.evaluation(evaluation)? {
            Some(value) => value.is_true(),
            None => unsupported("void loop condition"),
        }
    }

    fn evaluation(&mut self, evaluation: &'m Evaluation) -> ValOutcome {
        match self.block(&evaluation.statements)? {
            Flow::Next => self.eval_val(&evaluation.value),
            Flow::Break(_) | Flow::Continue(_) | Flow::Return(_) => {
                unsupported("control flow out of an evaluation")
            }
        }
    }

    fn looped(
        &mut self,
        id: BindingId,
        body: &'m [slate_ir::ast::Span<Statement>],
    ) -> Result<Option<Flow>, Stop> {
        self.burn()?;
        match self.scoped_block(body)? {
            Flow::Break(target) if target == id => Ok(None),
            Flow::Next => Ok(Some(Flow::Next)),
            Flow::Continue(target) if target == id => Ok(Some(Flow::Next)),
            flow => Ok(Some(flow)),
        }
    }

    fn statement(&mut self, statement: &'m Statement) -> Result<Flow, Stop> {
        match statement {
            Statement::Comment(_) | Statement::Null => Ok(Flow::Next),
            Statement::Temporary {
                id,
                ty,
                initializer,
                ..
            } => {
                let init = match initializer {
                    Some(value) => Some((self.require_val(value)?, site(value, "temp-init"))),
                    None => None,
                };
                let alloc = self.alloc_local(*id, ty, None, Byte::UNINIT)?;
                if let Some((val, at)) = init {
                    self.init_alloc(alloc, ty, &val, at)?;
                }
                Ok(Flow::Next)
            }
            Statement::Let(variable) => match variable.storage {
                StorageDuration::Automatic => {
                    let init = match &variable.initializer {
                        Some(value) => Some((self.require_val(value)?, site(value, "init"))),
                        None => None,
                    };
                    let alloc = self.alloc_local(
                        variable.id,
                        &variable.ty,
                        variable.alignment,
                        Byte::UNINIT,
                    )?;
                    if let Some((val, at)) = init {
                        self.init_alloc(alloc, &variable.ty, &val, at)?;
                    } else if let Some(auto_init) = variable.auto_init {
                        let bytes = auto_init_bytes(self.module, &variable.ty, auto_init)?;
                        let at = Site {
                            op: format!("auto-init {}", variable.name),
                            loc: None,
                        };
                        let dst = self.memory.check_write(alloc, 0, bytes.len() as u64, at)?;
                        dst.copy_from_slice(&bytes);
                    }
                    Ok(Flow::Next)
                }
                StorageDuration::Static => {
                    if !self.memory.statics.contains_key(&variable.id) {
                        let layout = layout_of(self.module, &variable.ty)?;
                        let align = variable.alignment.unwrap_or(layout.align).max(layout.align);
                        let alloc = self.memory.alloc(layout.size, align, Byte::zero(), false)?;
                        self.memory.statics.insert(variable.id, alloc);
                        if let Some(value) = &variable.initializer {
                            let val = self.require_val(value)?;
                            self.init_alloc(alloc, &variable.ty, &val, site(value, "static-init"))?;
                        }
                        if variable.is_const
                            && let Some(slot) = self.memory.get_mut(alloc)
                        {
                            slot.readonly = true;
                        }
                    }
                    Ok(Flow::Next)
                }
                StorageDuration::Thread => unsupported(format!("thread-local {}", variable.name)),
            },
            Statement::Write {
                place,
                value,
                ordering: None,
                ..
            } => {
                let target = self.resolve_place(place)?;
                let val = self.require_val(value)?;
                self.store_resolved(&target, &place.ty, &val, site(value, "store"))?;
                Ok(Flow::Next)
            }
            Statement::Assert {
                condition, message, ..
            } => {
                let ok = match condition {
                    Some(cond) => self.require_val(cond)?.is_true()?,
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
                self.eval_val(value)?;
                Ok(Flow::Next)
            }
            Statement::Return(value) => Ok(Flow::Return(match value {
                Some(value) => Some(self.require_val(value)?),
                None => None,
            })),
            Statement::Block(body) => self.scoped_block(body),
            Statement::MacroExpansion { body, .. } => self.block(body),
            Statement::LabeledBlock { id, body } => match self.scoped_block(body)? {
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
                self.frame.push_scope();
                let result = (|| {
                    if let flow @ (Flow::Break(_) | Flow::Continue(_) | Flow::Return(_)) =
                        self.block(init)?
                    {
                        return Ok(flow);
                    }
                    if self.require_val(condition)?.is_true()? {
                        self.scoped_block(then_body)
                    } else if let Some(else_body) = else_body {
                        self.scoped_block(else_body)
                    } else {
                        Ok(Flow::Next)
                    }
                })();
                self.frame.pop_scope(&mut self.memory);
                result
            }
            Statement::While {
                id,
                condition,
                body,
            } => {
                while self.condition(condition)? {
                    match self.looped(*id, body)? {
                        None => break,
                        Some(Flow::Next) => {}
                        Some(flow) => return Ok(flow),
                    }
                }
                Ok(Flow::Next)
            }
            Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                loop {
                    match self.looped(*id, body)? {
                        None => break,
                        Some(Flow::Next) => {}
                        Some(flow) => return Ok(flow),
                    }
                    if !self.condition(condition)? {
                        break;
                    }
                }
                Ok(Flow::Next)
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                self.frame.push_scope();
                let result = (|| {
                    if let flow @ (Flow::Break(_) | Flow::Continue(_) | Flow::Return(_)) =
                        self.block(init)?
                    {
                        return Ok(flow);
                    }
                    loop {
                        if let Some(condition) = condition
                            && !self.condition(condition)?
                        {
                            break;
                        }
                        match self.looped(*id, body)? {
                            None => break,
                            Some(Flow::Next) => {}
                            Some(flow) => return Ok(flow),
                        }
                        if let Some(increment) = increment {
                            self.evaluation(increment)?;
                        }
                    }
                    Ok(Flow::Next)
                })();
                self.frame.pop_scope(&mut self.memory);
                result
            }
            Statement::Break(id) => Ok(Flow::Break(*id)),
            Statement::Continue(id) => Ok(Flow::Continue(*id)),
            Statement::Write { .. } => unsupported("atomic write"),
            Statement::Fence { .. } => unsupported("fence"),
            Statement::Switch { .. } | Statement::Case { .. } | Statement::Default { .. } => {
                unsupported("switch")
            }
            Statement::Goto(_) | Statement::ComputedGoto(_) | Statement::Label { .. } => {
                unsupported("goto")
            }
            Statement::Asm(_) => unsupported("asm"),
            Statement::SehTry { .. } | Statement::SehLeave(_) => unsupported("seh"),
            Statement::Defer(_) => unsupported("defer"),
            Statement::OmpParallel(_) | Statement::OmpFor(_) => unsupported("openmp"),
            Statement::NestedFunction(_) => unsupported("nested function"),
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
            };
        }
        unsupported(format!("read of non-local %{}", id.0))
    }

    fn resolve_place(&mut self, place: &'m Place) -> Result<ResolvedPlace, Stop> {
        self.resolve_place_inner(place, false)
    }

    fn resolve_place_inner(
        &mut self,
        place: &'m Place,
        for_addr: bool,
    ) -> Result<ResolvedPlace, Stop> {
        let at = Site {
            op: format!("place<{}>", place.ty),
            loc: None,
        };
        match &place.kind {
            PlaceKind::Binding(id) => {
                if self.functions.contains_key(id)
                    && matches!(resolve_type(self.module, &place.ty)?, Type::Function { .. })
                {
                    return Ok(ResolvedPlace::Function(*id));
                }
                let alloc = self.lookup_binding(*id)?;
                let size = layout_of(self.module, &place.ty)?.size;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size,
                })
            }
            PlaceKind::Deref(pointer) => {
                let ptr = self.ptr(pointer)?;
                if matches!(resolve_type(self.module, &place.ty)?, Type::Function { .. }) {
                    return match ptr.prov {
                        Some(Provenance::Function(id)) => Ok(ResolvedPlace::Function(id)),
                        _ => Err(Stop::Ub {
                            kind: UbKind::InvalidPointer,
                            at: site(pointer, "deref"),
                        }),
                    };
                }
                let size = layout_of(self.module, &place.ty)?.size;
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
                let layout = layout_of(self.module, &initializer.ty)?;
                let align = alignment.unwrap_or(layout.align).max(layout.align);
                let alloc = if *storage == StorageDuration::Static {
                    if let Some(&existing) = self.memory.statics.get(object) {
                        existing
                    } else {
                        let alloc = self.memory.alloc(layout.size, align, Byte::zero(), false)?;
                        self.memory.statics.insert(*object, alloc);
                        let val = self.require_val(initializer)?;
                        self.init_alloc(
                            alloc,
                            &initializer.ty,
                            &val,
                            site(initializer, "compound"),
                        )?;
                        alloc
                    }
                } else {
                    let val = self.require_val(initializer)?;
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
                let val = self.require_val(initializer)?;
                let alloc = self.alloc_local(*object, &initializer.ty, None, Byte::UNINIT)?;
                self.init_alloc(alloc, &initializer.ty, &val, site(initializer, "temporary"))?;
                let size = layout_of(self.module, &initializer.ty)?.size;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: 0,
                    size,
                })
            }
            PlaceKind::Field { base, index, bits } => {
                let base_resolved = self.resolve_place(base)?;
                let ResolvedPlace::Memory {
                    alloc,
                    offset: base_offset,
                    ..
                } = base_resolved
                else {
                    return unsupported("field of non-memory place");
                };
                let layout = record_layout(self.module, &base.ty)?;
                if let Some(bits) = bits {
                    return Ok(ResolvedPlace::BitField {
                        alloc,
                        unit_offset: base_offset + bits.unit_offset,
                        unit_size: bits.unit_size,
                        bit_offset: bits.bit_offset,
                        width: bits.width,
                    });
                }
                let Some(&field_offset) = layout.offsets.get(*index) else {
                    return unsupported(format!("field index {index} out of range"));
                };
                let size = layout_of(self.module, &place.ty)?.size;
                Ok(ResolvedPlace::Memory {
                    alloc,
                    offset: base_offset + field_offset,
                    size,
                })
            }
            PlaceKind::Index { base, index } => {
                let elem_size = layout_of(self.module, &place.ty)?.size;
                let base_ty = resolve_type(self.module, &base.ty)?;
                let (ptr, elem_at) = match base_ty {
                    Type::Pointer { .. } | Type::BlockPointer { .. } => {
                        (self.ptr(base)?, site(base, "index"))
                    }
                    Type::Array { .. } | Type::VariableArray { .. } => {
                        let resolved = self.resolve_array_value(base)?;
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
                let idx = self.int(index)?.value;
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
            PlaceKind::ComplexPart { .. } | PlaceKind::Lane { .. } | PlaceKind::Swizzle { .. } => {
                let _ = at;
                unsupported("memory place")
            }
        }
    }

    fn resolve_array_value(&mut self, base: &'m Value) -> Result<ResolvedPlace, Stop> {
        match &base.node.value {
            ValueKind::ArrayDecay { place, .. }
            | ValueKind::Read {
                place,
                ordering: None,
            } => self.resolve_place(place),
            ValueKind::Copy { operand, .. } => self.resolve_array_value(operand),
            _ => {
                let val = self.require_val(base)?;
                let layout = layout_of(self.module, &base.ty)?;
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
            Some(Provenance::Function(_)) => Err(Stop::Ub {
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
        &self,
        ptr: Pointer,
        delta: BigInt,
        overflow: Overflow,
        at: Site,
    ) -> Result<Pointer, Stop> {
        if delta == BigInt::from(0) {
            return Ok(ptr);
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
            Some(Provenance::Function(_)) => false,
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
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                unit_size,
                bit_offset,
                width,
            } => {
                let int_ty = self.int_type(ty)?;
                let bytes = self
                    .memory
                    .check_read(alloc, unit_offset, unit_size, at.clone())?;
                read_bitfield(
                    bytes,
                    bit_offset,
                    width,
                    int_ty,
                    self.module.target.endian,
                    at,
                )
                .map(Val::Int)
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
            ResolvedPlace::BitField {
                alloc,
                unit_offset,
                unit_size,
                bit_offset,
                width,
            } => {
                let Val::Int(int) = val else {
                    return unsupported("non-integer bit-field store");
                };
                let endian = self.module.target.endian;
                let dst = self.memory.check_write(alloc, unit_offset, unit_size, at)?;
                write_bitfield(dst, bit_offset, width, int, endian)
            }
        }
    }

    fn require_val(&mut self, value: &'m Value) -> Result<Val, Stop> {
        match self.eval_val(value)? {
            Some(val) => Ok(val),
            None if matches!(value.node.value, ValueKind::Call { .. }) => Err(Stop::Ub {
                kind: UbKind::MissingReturn,
                at: site(value, "call"),
            }),
            None => unsupported("void value used"),
        }
    }

    fn int(&mut self, value: &'m Value) -> Result<Int, Stop> {
        match self.require_val(value)? {
            Val::Int(int) => Ok(int),
            Val::Ptr(_) => unsupported("pointer used as integer"),
            Val::Bytes(_) => unsupported("aggregate used as integer"),
        }
    }

    fn ptr(&mut self, value: &'m Value) -> Result<Pointer, Stop> {
        match self.require_val(value)? {
            Val::Ptr(ptr) => Ok(ptr),
            Val::Int(_) => unsupported("integer used as pointer"),
            Val::Bytes(_) => unsupported("aggregate used as pointer"),
        }
    }

    fn typed(&mut self, value: &'m Value, ty: IntType) -> Result<Int, Stop> {
        let int = self.int(value)?;
        if int.ty != ty {
            return unsupported(format!("ill-typed {} where u/i{} expected", int, ty.width));
        }
        Ok(int)
    }

    fn eval_aggregate(
        &mut self,
        value: &'m Value,
        members: &'m [slate_ir::AggregateMember],
        zero_fill: bool,
    ) -> ValOutcome {
        let layout = layout_of(self.module, &value.ty)?;
        let size = usize::try_from(layout.size)
            .map_err(|_| Stop::Unsupported(format!("aggregate too large: {}", value.ty)))?;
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
                    let val = self.require_val(&member.value)?;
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
                        let Val::Int(int) = val else {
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
                            &int,
                            self.module.target.endian,
                        )?;
                    } else {
                        let Some(&field_offset) = rec_layout.offsets.get(index) else {
                            return unsupported(format!("field offset {index} missing"));
                        };
                        let encoded = self.memory.encode_val(self.module, &field.ty, &val)?;
                        let start = field_offset as usize;
                        let end = start + encoded.len();
                        let Some(slice) = bytes.get_mut(start..end) else {
                            return unsupported("field initializer out of bounds");
                        };
                        slice.copy_from_slice(&encoded);
                    }
                }
            }
            Type::Array { element, .. } => {
                let elem_layout = layout_of(self.module, element)?;
                let elem_size = elem_layout.size as usize;
                for member in members {
                    let val = self.require_val(&member.value)?;
                    let encoded = self.memory.encode_val(self.module, element, &val)?;
                    match member.target {
                        AggregateTarget::Index(index) => {
                            let start = index as usize * elem_size;
                            let end = start + encoded.len();
                            let Some(slice) = bytes.get_mut(start..end) else {
                                return unsupported("array initializer index out of bounds");
                            };
                            slice.copy_from_slice(&encoded);
                        }
                        AggregateTarget::Range { start, end } => {
                            for index in start..=end {
                                let off = index as usize * elem_size;
                                let stop = off + encoded.len();
                                let Some(slice) = bytes.get_mut(off..stop) else {
                                    return unsupported("array initializer range out of bounds");
                                };
                                slice.copy_from_slice(&encoded);
                            }
                        }
                        AggregateTarget::Field(_) => {
                            return unsupported("field target in array aggregate");
                        }
                    }
                }
            }
            _ => return unsupported(format!("aggregate of type {}", value.ty)),
        }
        Ok(Some(Val::Bytes(bytes)))
    }

    fn eval_val(&mut self, value: &'m Value) -> ValOutcome {
        match &value.node.value {
            ValueKind::Constant(number) => {
                let ty = self.int_type(&value.ty)?;
                let exact = match number {
                    Number::Bool(flag) => BigInt::from(*flag as u8),
                    Number::Integer(magnitude) => BigInt::from(magnitude.clone()),
                    Number::SignedInteger(signed) => signed.clone(),
                    Number::FloatBits(_) | Number::DecimalFloat(_) => {
                        return unsupported("floating constant");
                    }
                };
                if !ty.fits(&exact) {
                    return unsupported(format!("constant {exact} does not fit {}", value.ty));
                }
                Ok(Some(Val::Int(Int::new(exact, ty))))
            }
            ValueKind::LayoutQuery { amount, .. } => {
                let ty = self.int_type(&value.ty)?;
                let exact = BigInt::from(*amount);
                if !ty.fits(&exact) {
                    return unsupported(format!("layout query {exact} does not fit {}", value.ty));
                }
                Ok(Some(Val::Int(Int::new(exact, ty))))
            }
            ValueKind::Null => {
                let width = pointer_width(self.module, &value.ty)?;
                Ok(Some(Val::Ptr(Pointer::null(width))))
            }
            ValueKind::AddressOf(place) => {
                let width = pointer_width(self.module, &value.ty)?;
                match self.resolve_place_inner(place, true)? {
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
                }
            }
            ValueKind::ArrayDecay { place, .. } => {
                let width = pointer_width(self.module, &value.ty)?;
                match self.resolve_place_inner(place, true)? {
                    ResolvedPlace::Memory { alloc, offset, .. } => Ok(Some(Val::Ptr(Pointer {
                        prov: Some(Provenance::Alloc(alloc)),
                        offset: offset as i128,
                        width,
                    }))),
                    _ => unsupported("array decay of non-memory place"),
                }
            }
            ValueKind::FunctionDecay { place } => {
                let width = pointer_width(self.module, &value.ty)?;
                match self.resolve_place(place)? {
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
                let ptr = self.ptr(pointer)?;
                let count = self.int(amount)?.value;
                let elem_size = layout_of(self.module, element)?.size;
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
                let left = self.ptr(left)?;
                let right = self.ptr(right)?;
                let elem_size = layout_of(self.module, element)?.size;
                if elem_size == 0 {
                    return unsupported("pointer difference of zero-sized element");
                }
                let at = site(value, "ptr_diff");
                match (left.prov, right.prov) {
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
                        Ok(Some(Val::Int(Int::new(diff, ty))))
                    }
                    _ => Err(Stop::Ub {
                        kind: UbKind::PointerDifference,
                        at,
                    }),
                }
            }
            ValueKind::Aggregate { members, zero_fill } => {
                self.eval_aggregate(value, members, *zero_fill)
            }
            ValueKind::CodeUnits(units) => {
                let layout = layout_of(self.module, &value.ty)?;
                let size = usize::try_from(layout.size)
                    .map_err(|_| Stop::Unsupported(format!("string too large: {}", value.ty)))?;
                let Type::Array { element, .. } = resolve_type(self.module, &value.ty)? else {
                    return unsupported(format!("code units for non-array {}", value.ty));
                };
                let elem_ty = self.int_type(element)?;
                let elem_size = layout_of(self.module, element)?.size as usize;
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
                    Some(cond) => self.require_val(cond)?.is_true()?,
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
            ValueKind::Copy { operand, .. } => self.eval_val(operand),
            ValueKind::Void => Ok(None),
            ValueKind::Store {
                place,
                value: stored,
                ordering: None,
            } => {
                let target = self.resolve_place(place)?;
                let val = self.require_val(stored)?;
                self.store_resolved(&target, &place.ty, &val, site(value, "store"))?;
                Ok(Some(val))
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: None,
            } => {
                let target = self.resolve_place(place)?;
                let old = self.load_resolved(&target, &place.ty, site(value, "update"))?;
                self.frame.old.push(old.clone());
                let new = self.require_val(computation);
                self.frame.old.pop();
                let new = new?;
                self.store_resolved(&target, &place.ty, &new, site(value, "update"))?;
                Ok(Some(if *postfix { old } else { new }))
            }
            ValueKind::OldValue => match self.frame.old.last() {
                Some(old) => Ok(Some(old.clone())),
                None => unsupported("old value outside an update"),
            },
            ValueKind::Read {
                place,
                ordering: None,
            } => {
                let target = self.resolve_place(place)?;
                self.load_resolved(&target, &value.ty, site(value, "read"))
                    .map(Some)
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                if self.require_val(condition)?.is_true()? {
                    self.eval_val(then_value)
                } else {
                    self.eval_val(else_value)
                }
            }
            ValueKind::Sequence { left, right } => {
                self.eval_val(left)?;
                self.eval_val(right)
            }
            ValueKind::StatementExpression(evaluation) => self.evaluation(evaluation),
            ValueKind::Call {
                callee: Callee::Direct(id),
                arguments,
                ..
            } => {
                let Some(function) = self.functions.get(id).copied() else {
                    return unsupported(format!("call to non-function %{}", id.0));
                };
                let arguments = arguments
                    .iter()
                    .map(|argument| self.require_val(argument))
                    .collect::<Result<Vec<_>, _>>()?;
                match (function.body.is_none(), function.name.as_str()) {
                    (true, "__builtin_trap") => Err(Stop::Trap {
                        at: site(value, "__builtin_trap"),
                    }),
                    (true, "__builtin_unreachable") => Err(Stop::Ub {
                        kind: UbKind::Unreachable,
                        at: site(value, "__builtin_unreachable"),
                    }),
                    _ => self.call(function, arguments),
                }
            }
            ValueKind::Overflow {
                op,
                left,
                right,
                result,
            } => {
                let ty = self.int_type(&value.ty)?;
                let result_type = self.int_type(result.ty())?;
                let left = self.int(left)?.value;
                let right = self.int(right)?.value;
                let exact = match op {
                    ArithOp::Add => left + right,
                    ArithOp::Sub => left - right,
                    ArithOp::Mul => left * right,
                    _ => return unsupported(format!("overflow_{op}")),
                };
                if let Some(place) = result.place() {
                    let target = self.resolve_place(place)?;
                    let wrapped = Val::Int(Int::new(result_type.wrap(&exact), result_type));
                    self.store_resolved(&target, &place.ty, &wrapped, site(value, "overflow"))?;
                }
                Ok(Some(Val::Int(Int::truth(!result_type.fits(&exact), ty))))
            }
            ValueKind::Convert { kind, operand, .. } => self.convert(value, *kind, operand),
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => self.arith(value, *op, left, right, *semantics),
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => {
                let ty = self.int_type(&value.ty)?;
                let operand = self.typed(operand, ty)?;
                match (op, semantics) {
                    (UnaryArithOp::Neg, ArithSema::Integer { overflow }) => {
                        Ok(Some(Val::Int(Int::new(
                            overflowed(-operand.value, ty, *overflow, site(value, op))?,
                            ty,
                        ))))
                    }
                    (UnaryArithOp::Not, ArithSema::Exact) => {
                        Ok(Some(Val::Int(Int::new(ty.wrap(&!operand.value), ty))))
                    }
                    _ => unsupported(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.require_val(left)?;
                let right = self.require_val(right)?;
                let truth = match (left, right) {
                    (Val::Int(left), Val::Int(right)) => {
                        if left.ty != right.ty {
                            return unsupported(format!("compare of {left} and {right}"));
                        }
                        let (l, r) = (&left.value, &right.value);
                        match op {
                            CompareOp::Eq => l == r,
                            CompareOp::Ne => l != r,
                            CompareOp::Lt => l < r,
                            CompareOp::Le => l <= r,
                            CompareOp::Gt => l > r,
                            CompareOp::Ge => l >= r,
                        }
                    }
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
                Ok(Some(Val::Int(Int::truth(truth, ty))))
            }
            ValueKind::Logical { op, left, right } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.require_val(left)?.is_true()?;
                let result = match op {
                    LogicalOp::And => left && self.require_val(right)?.is_true()?,
                    LogicalOp::Or => left || self.require_val(right)?.is_true()?,
                };
                Ok(Some(Val::Int(Int::truth(result, ty))))
            }
            ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::Read { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. } => unsupported("atomic access"),
            ValueKind::LabelAddress(_) => unsupported("label address"),
            ValueKind::Call { .. } => unsupported("indirect call"),
            ValueKind::Seh(_) => unsupported("seh"),
            ValueKind::VaArg { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. } => unsupported("varargs"),
            ValueKind::Block(_) | ValueKind::Capture { .. } => unsupported("block"),
            ValueKind::FloatClass { .. } => unsupported("float class"),
            ValueKind::Lane { .. } | ValueKind::Shuffle { .. } => unsupported("vector"),
            ValueKind::Intrinsic { name, .. } => unsupported(format!("intrinsic {name}")),
        }
    }

    fn convert(
        &mut self,
        value: &'m Value,
        kind: ConversionKind,
        operand: &'m Value,
    ) -> ValOutcome {
        match kind {
            ConversionKind::PointerCast | ConversionKind::AddressSpaceCast => {
                let width = pointer_width(self.module, &value.ty)?;
                let ptr = self.ptr(operand)?;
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
                let ptr = self.ptr(operand)?;
                let addr = self.memory.addr_of(ptr);
                Ok(Some(Val::Int(Int::new(ty.wrap(&BigInt::from(addr)), ty))))
            }
            ConversionKind::IntToPtr => {
                let width = pointer_width(self.module, &value.ty)?;
                let int = self.int(operand)?;
                let addr = i128::try_from(&int.value).unwrap_or(0);
                let wrapped = wrap_unsigned_bits(addr, width) as i128;
                Ok(Some(Val::Ptr(Pointer {
                    prov: None,
                    offset: wrapped,
                    width,
                })))
            }
            ConversionKind::BitCast => {
                let val = self.require_val(operand)?;
                let bytes = self.memory.encode_val(self.module, &operand.ty, &val)?;
                let target_size = layout_of(self.module, &value.ty)?.size as usize;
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
                let operand = self.int(operand)?;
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
                Ok(Some(Val::Int(Int::new(ty.wrap(&operand.value), ty))))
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
    ) -> ValOutcome {
        let ty = self.int_type(&value.ty)?;
        let shift = matches!(op, ArithOp::Shl | ArithOp::Shr);
        let left = self.typed(left, ty)?;
        let right = if shift {
            self.int(right)?
        } else {
            self.typed(right, ty)?
        };
        let (l, r) = (left.value, right.value);
        let at = site(value, op);
        let zero = BigInt::from(0);
        let amount = |r: &BigInt| -> Result<usize, Stop> {
            if *r < zero || *r >= BigInt::from(ty.width) {
                return Err(Stop::Ub {
                    kind: UbKind::ShiftAmount,
                    at: at.clone(),
                });
            }
            usize::try_from(r).or_else(|_| unsupported("shift amount"))
        };
        let result = match (op, semantics) {
            (ArithOp::Add | ArithOp::Sub | ArithOp::Mul, ArithSema::Integer { overflow }) => {
                let exact = match op {
                    ArithOp::Add => l + r,
                    ArithOp::Sub => l - r,
                    _ => l * r,
                };
                overflowed(exact, ty, overflow, at)?
            }
            (ArithOp::Div | ArithOp::Rem, ArithSema::Division { min_by_neg_one, .. }) => {
                if r == zero {
                    return Err(Stop::Ub {
                        kind: UbKind::DivisionByZero,
                        at,
                    });
                }
                let quotient = &l / &r;
                if !ty.fits(&quotient) && min_by_neg_one.is_some() {
                    return Err(Stop::Ub {
                        kind: UbKind::DivisionOverflow,
                        at,
                    });
                }
                if op == ArithOp::Div {
                    ty.wrap(&quotient)
                } else {
                    l % r
                }
            }
            (ArithOp::And, ArithSema::Exact) => l & r,
            (ArithOp::Or, ArithSema::Exact) => l | r,
            (ArithOp::Xor, ArithSema::Exact) => l ^ r,
            (
                ArithOp::Shl,
                ArithSema::ShiftLeft {
                    overflow,
                    negative_left,
                    ..
                },
            ) => {
                let amount = amount(&r)?;
                if negative_left.is_some() && l < zero {
                    return Err(Stop::Ub {
                        kind: UbKind::NegativeShift,
                        at,
                    });
                }
                let exact = l << amount;
                if !ty.fits(&exact) && overflow == Overflow::Undefined {
                    return Err(Stop::Ub {
                        kind: UbKind::ShiftOverflow,
                        at,
                    });
                }
                overflowed(exact, ty, overflow, at)?
            }
            (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => {
                let amount = amount(&r)?;
                let fill_type = IntType {
                    width: ty.width,
                    signed: fill == ShiftFill::SignExtend,
                    boolean: false,
                    bit_precise: ty.bit_precise,
                };
                ty.wrap(&(fill_type.wrap(&l) >> amount))
            }
            _ => return unsupported(format!("{op} with {semantics:?}")),
        };
        Ok(Some(Val::Int(Int::new(result, ty))))
    }
}

impl fmt::Display for Stop {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Ub { kind, at } => write!(f, "ub {kind} in {}", at.op),
            Self::Trap { at } => write!(f, "trap in {}", at.op),
            Self::Unsupported(what) => write!(f, "unsupported: {what}"),
            Self::OutOfFuel => f.write_str("out of fuel"),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use slate_ir::ast::Span;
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
            Some(Int::new(
                BigInt::from(7),
                int_type(&pass_stmt, &Type::integer(32, true)).unwrap()
            ))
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
}
