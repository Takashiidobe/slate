use num_bigint::BigInt;
use slate_ir::ast::Loc;
use slate_ir::{
    ArithOp, ArithSema, BindingId, Callee, CompareOp, ConversionKind, Evaluation, Fallthrough,
    Function, LogicalOp, Module, Number, NumericType, Overflow, Parameters, Place, PlaceKind,
    ShiftFill, Statement, StorageDuration, Type, TypeDefinitionKind, UnaryArithOp, Value,
    ValueKind,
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

enum Flow {
    Next,
    Break(BindingId),
    Continue(BindingId),
    Return(Option<Int>),
}

#[derive(Default)]
struct Frame {
    locals: HashMap<BindingId, Option<Int>>,
    old: Vec<Int>,
}

pub struct Interpreter<'m> {
    module: &'m Module,
    functions: HashMap<BindingId, &'m Function>,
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
        let result = self.call(function, arguments)?;
        if result.is_none() && self.return_type(function)?.is_some() {
            return Err(Stop::Ub {
                kind: UbKind::MissingReturn,
                at: Site {
                    op: format!("@{}", function.name),
                    loc: None,
                },
            });
        }
        Ok(result)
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

    fn call(&mut self, function: &'m Function, arguments: Vec<Int>) -> Outcome {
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
        for (parameter, argument) in fixed.iter().zip(arguments) {
            if self.int_type(&parameter.ty)? != argument.ty {
                return unsupported(format!("ill-typed argument to @{}", function.name));
            }
            frame.locals.insert(parameter.value.id, Some(argument));
        }
        let caller = std::mem::replace(&mut self.frame, frame);
        self.depth += 1;
        let flow = self.block(body);
        self.depth -= 1;
        self.frame = caller;
        match flow? {
            Flow::Return(value) => Ok(value),
            Flow::Next => match &function.fallthrough {
                Some(Fallthrough::ReturnZero) => match &function.return_type {
                    Some(ty) => Ok(Some(Int::new(BigInt::from(0), self.int_type(ty)?))),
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
            Some(value) => Ok(value.is_true()),
            None => unsupported("void loop condition"),
        }
    }

    fn evaluation(&mut self, evaluation: &'m Evaluation) -> Outcome {
        match self.block(&evaluation.statements)? {
            Flow::Next => self.value(&evaluation.value),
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
        match self.block(body)? {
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
                let ty = self.int_type(ty)?;
                let value = match initializer {
                    Some(value) => Some(self.typed(value, ty)?),
                    None => None,
                };
                self.frame.locals.insert(*id, value);
                Ok(Flow::Next)
            }
            Statement::Let(variable) => {
                if variable.storage != StorageDuration::Automatic {
                    return unsupported(format!("non-automatic local {}", variable.name));
                }
                if variable.auto_init.is_some() {
                    return unsupported(format!("auto-initialized local {}", variable.name));
                }
                let ty = self.int_type(&variable.ty)?;
                let value = match &variable.initializer {
                    Some(value) => Some(self.typed(value, ty)?),
                    None => None,
                };
                self.frame.locals.insert(variable.id, value);
                Ok(Flow::Next)
            }
            Statement::Write {
                place,
                value,
                ordering: None,
                ..
            } => {
                let value = self.int(value)?;
                self.store(place, value)?;
                Ok(Flow::Next)
            }
            Statement::Expression(value) => {
                self.value(value)?;
                Ok(Flow::Next)
            }
            Statement::Return(value) => Ok(Flow::Return(match value {
                Some(value) => Some(self.int(value)?),
                None => None,
            })),
            Statement::Block(body) | Statement::MacroExpansion { body, .. } => self.block(body),
            Statement::LabeledBlock { id, body } => match self.block(body)? {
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
                if let flow @ (Flow::Break(_) | Flow::Continue(_) | Flow::Return(_)) =
                    self.block(init)?
                {
                    return Ok(flow);
                }
                if self.int(condition)?.is_true() {
                    self.block(then_body)
                } else if let Some(else_body) = else_body {
                    self.block(else_body)
                } else {
                    Ok(Flow::Next)
                }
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
            }
            Statement::Break(id) => Ok(Flow::Break(*id)),
            Statement::Continue(id) => Ok(Flow::Continue(*id)),
            Statement::Write { .. } => unsupported("atomic write"),
            Statement::Fence { .. } => unsupported("fence"),
            Statement::Assert { .. } => unsupported("assert"),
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

    fn binding(place: &Place) -> Result<BindingId, Stop> {
        match &place.kind {
            PlaceKind::Binding(id) => Ok(*id),
            PlaceKind::Deref(pointer) => match &pointer.node.value {
                ValueKind::AddressOf(place) => Self::binding(place),
                _ => unsupported("memory place"),
            },
            PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. }
            | PlaceKind::ComplexPart { .. }
            | PlaceKind::Field { .. }
            | PlaceKind::Index { .. }
            | PlaceKind::Lane { .. }
            | PlaceKind::Swizzle { .. } => unsupported("memory place"),
        }
    }

    fn load(&self, place: &Place, value: &Value) -> Result<Int, Stop> {
        let id = Self::binding(place)?;
        match self.frame.locals.get(&id) {
            Some(Some(value)) => Ok(value.clone()),
            Some(None) => Err(Stop::Ub {
                kind: UbKind::UninitializedRead,
                at: site(value, "read"),
            }),
            None => unsupported(format!("read of non-local %{}", id.0)),
        }
    }

    fn store(&mut self, place: &Place, value: Int) -> Result<(), Stop> {
        let id = Self::binding(place)?;
        if self.int_type(&place.ty)? != value.ty {
            return unsupported(format!("ill-typed store to %{}", id.0));
        }
        match self.frame.locals.get_mut(&id) {
            Some(slot) => {
                *slot = Some(value);
                Ok(())
            }
            None => unsupported(format!("write of non-local %{}", id.0)),
        }
    }

    fn int(&mut self, value: &'m Value) -> Result<Int, Stop> {
        match self.value(value)? {
            Some(int) => Ok(int),
            None if matches!(value.node.value, ValueKind::Call { .. }) => Err(Stop::Ub {
                kind: UbKind::MissingReturn,
                at: site(value, "call"),
            }),
            None => unsupported("void value used"),
        }
    }

    fn typed(&mut self, value: &'m Value, ty: IntType) -> Result<Int, Stop> {
        let int = self.int(value)?;
        if int.ty != ty {
            return unsupported(format!("ill-typed {} where u/i{} expected", int, ty.width));
        }
        Ok(int)
    }

    fn value(&mut self, value: &'m Value) -> Outcome {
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
                Ok(Some(Int::new(exact, ty)))
            }
            ValueKind::Copy { operand, .. } => self.value(operand),
            ValueKind::Void => Ok(None),
            ValueKind::Store {
                place,
                value: stored,
                ordering: None,
            } => {
                let stored = self.int(stored)?;
                self.store(place, stored.clone())?;
                Ok(Some(stored))
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: None,
            } => {
                let old = self.load(place, value)?;
                self.frame.old.push(old.clone());
                let new = self.int(computation);
                self.frame.old.pop();
                let new = new?;
                self.store(place, new.clone())?;
                Ok(Some(if *postfix { old } else { new }))
            }
            ValueKind::OldValue => match self.frame.old.last() {
                Some(old) => Ok(Some(old.clone())),
                None => unsupported("old value outside an update"),
            },
            ValueKind::Read {
                place,
                ordering: None,
            } => Ok(Some(self.load(place, value)?)),
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                if self.int(condition)?.is_true() {
                    self.value(then_value)
                } else {
                    self.value(else_value)
                }
            }
            ValueKind::Sequence { left, right } => {
                self.value(left)?;
                self.value(right)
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
                    .map(|argument| self.int(argument))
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
                    self.store(place, Int::new(result_type.wrap(&exact), result_type))?;
                }
                Ok(Some(Int::truth(!result_type.fits(&exact), ty)))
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
                    (UnaryArithOp::Neg, ArithSema::Integer { overflow }) => Ok(Some(Int::new(
                        overflowed(-operand.value, ty, *overflow, site(value, op))?,
                        ty,
                    ))),
                    (UnaryArithOp::Not, ArithSema::Exact) => {
                        Ok(Some(Int::new(ty.wrap(&!operand.value), ty)))
                    }
                    _ => unsupported(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                if left.ty != right.ty {
                    return unsupported(format!("compare of {left} and {right}"));
                }
                let (left, right) = (&left.value, &right.value);
                Ok(Some(Int::truth(
                    match op {
                        CompareOp::Eq => left == right,
                        CompareOp::Ne => left != right,
                        CompareOp::Lt => left < right,
                        CompareOp::Le => left <= right,
                        CompareOp::Gt => left > right,
                        CompareOp::Ge => left >= right,
                    },
                    ty,
                )))
            }
            ValueKind::Logical { op, left, right } => {
                let ty = self.int_type(&value.ty)?;
                let left = self.int(left)?.is_true();
                let result = match op {
                    LogicalOp::And => left && self.int(right)?.is_true(),
                    LogicalOp::Or => left || self.int(right)?.is_true(),
                };
                Ok(Some(Int::truth(result, ty)))
            }
            ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::Read { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. } => unsupported("atomic access"),
            ValueKind::LayoutQuery { .. } => unsupported("layout query"),
            ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::ArrayDecay { .. }
            | ValueKind::FunctionDecay { .. }
            | ValueKind::AddressOf(_)
            | ValueKind::PointerOffset { .. }
            | ValueKind::PointerDifference { .. } => unsupported("pointer"),
            ValueKind::Call { .. } => unsupported("indirect call"),
            ValueKind::Seh(_) => unsupported("seh"),
            ValueKind::CodeUnits(_) | ValueKind::Aggregate { .. } => unsupported("aggregate"),
            ValueKind::Assert { .. } => unsupported("assert"),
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

    fn convert(&mut self, value: &'m Value, kind: ConversionKind, operand: &'m Value) -> Outcome {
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
        Ok(Some(Int::new(ty.wrap(&operand.value), ty)))
    }

    fn arith(
        &mut self,
        value: &'m Value,
        op: ArithOp,
        left: &'m Value,
        right: &'m Value,
        semantics: ArithSema,
    ) -> Outcome {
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
        Ok(Some(Int::new(result, ty)))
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
