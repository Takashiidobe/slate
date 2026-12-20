use crate::edges::edges;
use crate::interp::{Int, IntType, Interpreter, Scalar, Stop};
use ephyra::source::Source;
use num_bigint::BigInt;
use slate_ir::ast::{Loc, Span};
use slate_ir::target_info::TargetInfo;
use slate_ir::*;
use std::collections::{HashMap, HashSet};
use std::time::Instant;

const WIDTHS: [u32; 4] = [8, 16, 32, 64];

fn span<T>(value: T) -> Span<T> {
    let loc = Loc::new(Default::default(), 0, 0);
    Span::new(value, loc, loc)
}

fn value(ty: Type, kind: ValueKind) -> Value {
    Value {
        ty,
        node: span(kind),
    }
}

fn constant(ty: Type, n: BigInt) -> Value {
    let number = if n.sign() == num_bigint::Sign::Minus {
        Number::SignedInteger(n)
    } else {
        Number::Integer(n.into_parts().1)
    };
    value(ty, ValueKind::Constant(number))
}

fn bool_const(b: bool) -> Value {
    value(Type::Bool, ValueKind::Constant(Number::Bool(b)))
}

fn from_bool(operand: Value, ty: Type, reason: ConversionReason) -> Value {
    value(
        ty,
        ValueKind::Convert {
            kind: ConversionKind::FromBool,
            operand: Box::new(operand),
            reason,
            semantics: ConversionSema::Exact,
        },
    )
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum Mode {
    Expr,
    Expressions,
    Locals,
}

impl Mode {
    pub(crate) fn parse(text: &str) -> Result<Self, String> {
        match text {
            "expr" => Ok(Self::Expr),
            "expressions" => Ok(Self::Expressions),
            "locals" => Ok(Self::Locals),
            _ => Err(format!(
                "unknown generator mode `{text}` (expected: expr, expressions, locals)"
            )),
        }
    }

    pub(crate) fn name(self) -> &'static str {
        match self {
            Self::Expr => "expr",
            Self::Expressions => "expressions",
            Self::Locals => "locals",
        }
    }
}

pub(crate) struct Generator {
    target: TargetInfo,
    values: HashMap<(u32, bool), Vec<BigInt>>,
}

struct Tree<'a> {
    source: Source,
    generator: &'a Generator,
    params: &'a [Span<Parameter>],
}

impl Generator {
    pub(crate) fn new() -> Self {
        let mut values = HashMap::new();
        for width in WIDTHS {
            for signed in [false, true] {
                let ty = IntType {
                    width,
                    signed,
                    boolean: false,
                    bit_precise: false,
                };
                values.insert((width, signed), edges(ty));
            }
        }
        Self {
            target: TargetInfo::for_triple("x86_64-unknown-linux-gnu").unwrap(),
            values,
        }
    }

    pub(crate) fn generate_mode(&self, mode: Mode, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        match mode {
            Mode::Expr => self.generate(seed, depth),
            Mode::Expressions => self.generate_expressions(seed, depth),
            Mode::Locals => self.generate_locals(seed, depth),
        }
    }

    pub(crate) fn generate_locals(&self, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        let mut source = Source::new(seed, 8);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.int(1usize..=2)] {
            fixed.push(span(Parameter {
                id: module.fresh_binding(),
                name: Some((*name).into()),
                ty: ty.clone(),
                restrict: false,
                is_const: false,
                access: Access::default(),
                array: None,
            }));
            let n = source.pick(&self.values[&(width, signed)]).clone();
            inputs.push(Int::new(
                n,
                IntType {
                    width,
                    signed,
                    boolean: false,
                    bit_precise: false,
                },
            ));
        }
        let body = {
            let mut locals = LocalsBuilder {
                source,
                generator: self,
                module: &mut module,
                params: &fixed,
                ints: fixed.iter().map(|p| (p.value.id, p.ty.clone())).collect(),
                acc: None,
            };
            locals.build(depth)
        };
        let return_ty = ty;
        module.functions.push(span(Function {
            id,
            name: "test".into(),
            parameters: Parameters::Prototype {
                fixed,
                variadic: false,
            },
            return_type: Some(return_ty),
            abi: Some(AbiSignature {
                convention: AbiConvention::SysV64,
                calling: CallConv::C,
                regparm: 0,
                sse_regparm: false,
                arguments: vec![AbiPass::Scalar; inputs.len()],
                result: AbiPass::Scalar,
            }),
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(body),
            fallthrough: Some(Fallthrough::UndefinedIfUsed),
        }));
        (module, inputs)
    }

    pub(crate) fn generate_expressions(&self, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        let mut source = Source::new(seed, 8);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.int(1usize..=2)] {
            fixed.push(span(Parameter {
                id: module.fresh_binding(),
                name: Some((*name).into()),
                ty: ty.clone(),
                restrict: false,
                is_const: false,
                access: Access::default(),
                array: None,
            }));
            let n = source.pick(&self.values[&(width, signed)]).clone();
            inputs.push(Int::new(
                n,
                IntType {
                    width,
                    signed,
                    boolean: false,
                    bit_precise: false,
                },
            ));
        }
        let mut tree = Tree {
            source,
            generator: self,
            params: &fixed,
        };
        let result = tree.expr_int(depth);
        module.functions.push(span(Function {
            id,
            name: "test".into(),
            parameters: Parameters::Prototype {
                fixed,
                variadic: false,
            },
            return_type: Some(result.ty.clone()),
            abi: Some(AbiSignature {
                convention: AbiConvention::SysV64,
                calling: CallConv::C,
                regparm: 0,
                sse_regparm: false,
                arguments: vec![AbiPass::Scalar; inputs.len()],
                result: AbiPass::Scalar,
            }),
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(vec![span(Statement::Return(Some(result)))]),
            fallthrough: Some(Fallthrough::UndefinedIfUsed),
        }));
        (module, inputs)
    }

    pub(crate) fn generate(&self, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        let mut source = Source::new(seed, 8);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.int(1usize..=2)] {
            fixed.push(span(Parameter {
                id: module.fresh_binding(),
                name: Some((*name).into()),
                ty: ty.clone(),
                restrict: false,
                is_const: false,
                access: Access::default(),
                array: None,
            }));
            let n = source.pick(&self.values[&(width, signed)]).clone();
            inputs.push(Int::new(
                n,
                IntType {
                    width,
                    signed,
                    boolean: false,
                    bit_precise: false,
                },
            ));
        }
        let mut tree = Tree {
            source,
            generator: self,
            params: &fixed,
        };
        let result = tree.expr(depth);
        module.functions.push(span(Function {
            id,
            name: "test".into(),
            parameters: Parameters::Prototype {
                fixed,
                variadic: false,
            },
            return_type: Some(result.ty.clone()),
            abi: Some(AbiSignature {
                convention: AbiConvention::SysV64,
                calling: CallConv::C,
                regparm: 0,
                sse_regparm: false,
                arguments: vec![AbiPass::Scalar; inputs.len()],
                result: AbiPass::Scalar,
            }),
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(vec![span(Statement::Return(Some(result)))]),
            fallthrough: Some(Fallthrough::UndefinedIfUsed),
        }));
        (module, inputs)
    }
}

fn read_binding(id: BindingId, ty: Type, access: Access) -> Value {
    value(
        ty.clone(),
        ValueKind::Read {
            place: Place::new(ty, PlaceKind::Binding(id), access),
            ordering: None,
        },
    )
}

fn write_binding(id: BindingId, ty: Type, access: Access, val: Value) -> Span<Statement> {
    span(Statement::Write {
        place: Place::new(ty, PlaceKind::Binding(id), access),
        value: val,
        ordering: None,
        unsequenced: false,
    })
}

fn let_local(
    id: BindingId,
    name: String,
    ty: Type,
    initializer: Option<Value>,
    auto_init: Option<AutoInit>,
    access: Access,
) -> Span<Statement> {
    span(Statement::Let(Variable {
        id,
        name,
        ty,
        storage: StorageDuration::Automatic,
        initializer,
        auto_init,
        is_const: false,
        constexpr: false,
        restrict: false,
        register: None,
        alignment: None,
        access,
        cleanup: None,
        byref: false,
    }))
}

struct LocalsBuilder<'a> {
    source: Source,
    generator: &'a Generator,
    module: &'a mut Module,
    params: &'a [Span<Parameter>],
    ints: Vec<(BindingId, Type)>,
    acc: Option<BindingId>,
}

impl LocalsBuilder<'_> {
    fn ty(&self) -> Type {
        self.params[0].ty.clone()
    }

    fn fresh(&mut self) -> BindingId {
        self.module.fresh_binding()
    }

    fn with_tree<T>(&mut self, f: impl FnOnce(&mut Tree<'_>) -> T) -> T {
        let seed = self.source.int(0u64..u64::MAX);
        let mut tree = Tree {
            source: Source::new(seed, 8),
            generator: self.generator,
            params: self.params,
        };
        f(&mut tree)
    }

    fn mix_into_acc(&mut self, body: &mut Vec<Span<Statement>>, val: Value) {
        let ty = self.ty();
        let Some(acc) = self.acc else {
            let acc = self.fresh();
            body.push(let_local(
                acc,
                "acc".into(),
                ty,
                Some(val),
                None,
                Access::default(),
            ));
            self.acc = Some(acc);
            return;
        };
        let prev = read_binding(acc, ty.clone(), Access::default());
        let combined = value(
            ty.clone(),
            ValueKind::Arith {
                op: ArithOp::Xor,
                left: Box::new(prev),
                right: Box::new(val),
                semantics: ArithSema::Exact,
            },
        );
        body.push(write_binding(acc, ty, Access::default(), combined));
    }

    fn emit_inline_temp(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let t = self.fresh();
        let init = self.with_tree(|tree| tree.expr_int(depth.min(2)));
        let init = if init.ty == ty {
            init
        } else {
            self.with_tree(|tree| tree.expr_cast_to(init, &ty))
        };
        body.push(span(Statement::Temporary {
            id: t,
            ty: ty.clone(),
            initializer: Some(init),
            unsequenced: false,
        }));
        let use_val = read_binding(t, ty.clone(), Access::default());
        if self.source.bool_with(0.35) {
            // multi-use case
            let other = read_binding(t, ty.clone(), Access::default());
            let sum = value(
                ty.clone(),
                ValueKind::Arith {
                    op: ArithOp::Add,
                    left: Box::new(use_val),
                    right: Box::new(other),
                    semantics: ArithSema::Integer {
                        overflow: Overflow::Wrap,
                    },
                },
            );
            self.mix_into_acc(body, sum);
        } else {
            self.mix_into_acc(body, use_val);
        }
    }

    fn emit_temp_copy(&mut self, body: &mut Vec<Span<Statement>>) {
        let (src_id, src_ty) = self.source.pick(&self.ints).clone();
        let copy = self.fresh();
        body.push(span(Statement::Temporary {
            id: copy,
            ty: src_ty.clone(),
            initializer: Some(read_binding(src_id, src_ty.clone(), Access::default())),
            unsequenced: false,
        }));
        // Sometimes mutate source between copy and use to stress Select::stable
        if self.source.bool_with(0.35) {
            let one = constant(src_ty.clone(), 1.into());
            let updated = value(
                src_ty.clone(),
                ValueKind::Arith {
                    op: ArithOp::Add,
                    left: Box::new(read_binding(src_id, src_ty.clone(), Access::default())),
                    right: Box::new(one),
                    semantics: ArithSema::Integer {
                        overflow: Overflow::Wrap,
                    },
                },
            );
            body.push(write_binding(
                src_id,
                src_ty.clone(),
                Access::default(),
                updated,
            ));
        }
        let val = read_binding(copy, src_ty.clone(), Access::default());
        let target = self.ty();
        let val = if src_ty == target {
            val
        } else {
            self.with_tree(|tree| tree.expr_cast_to(val, &target))
        };
        self.mix_into_acc(body, val);
    }

    fn emit_dead_temp(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let t = self.fresh();
        let init = self.with_tree(|tree| tree.expr_int(depth.min(2)));
        let init = if init.ty == ty {
            init
        } else {
            self.with_tree(|tree| tree.expr_cast_to(init, &ty))
        };
        let has_init = self.source.bool_with(0.65);
        body.push(span(Statement::Temporary {
            id: t,
            ty: ty.clone(),
            initializer: has_init.then_some(init),
            unsequenced: false,
        }));
        if !has_init || self.source.bool_with(0.5) {
            let dead_val = self.with_tree(|tree| tree.expr_int(depth.min(1)));
            let dead_val = if dead_val.ty == ty {
                dead_val
            } else {
                self.with_tree(|tree| tree.expr_cast_to(dead_val, &ty))
            };
            if self.source.bool_with(0.5) {
                let cond = self.with_tree(|tree| tree.expr_bool(1));
                body.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![write_binding(t, ty, Access::default(), dead_val)],
                    else_body: self
                        .source
                        .bool_with(0.5)
                        .then(|| vec![span(Statement::Null)]),
                    folded: None,
                }));
            } else {
                body.push(write_binding(t, ty, Access::default(), dead_val));
            }
        }
    }

    fn emit_decl_init(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let v = self.fresh();
        let name = format!("v{}", v.0);
        let auto_init = if self.source.bool_with(0.2) {
            Some(AutoInit::Zero)
        } else {
            None
        };
        body.push(let_local(
            v,
            name,
            ty.clone(),
            None,
            auto_init,
            Access::default(),
        ));
        // Occasionally add a benign null or unrelated temp between decl and write
        if self.source.bool_with(0.4) {
            body.push(span(Statement::Null));
        }
        let val = self.with_tree(|tree| tree.expr_int(depth.min(2)));
        let val = if val.ty == ty {
            val
        } else {
            self.with_tree(|tree| tree.expr_cast_to(val, &ty))
        };
        if self.source.bool_with(0.4) && auto_init.is_none() {
            let cond = self.with_tree(|tree| tree.expr_bool(1));
            let other = self.with_tree(|tree| tree.expr_int(1));
            let other = if other.ty == ty {
                other
            } else {
                self.with_tree(|tree| tree.expr_cast_to(other, &ty))
            };
            body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![write_binding(v, ty.clone(), Access::default(), val)],
                else_body: Some(vec![write_binding(v, ty.clone(), Access::default(), other)]),
                folded: None,
            }));
        } else {
            body.push(write_binding(v, ty.clone(), Access::default(), val));
        }
        self.ints.push((v, ty.clone()));
        self.mix_into_acc(body, read_binding(v, ty, Access::default()));
    }

    fn emit_truth_local(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let flag = self.fresh();
        let name = format!("f{}", flag.0);
        let init = match self.source.int(0u8..=2) {
            0 => constant(ty.clone(), 0.into()),
            1 => constant(ty.clone(), 1.into()),
            _ => {
                let b = self.with_tree(|tree| tree.expr_bool(depth.min(1)));
                from_bool(b, ty.clone(), ConversionReason::Promotion)
            }
        };
        let volatile = self.source.bool_with(0.1);
        let access = Access {
            volatile,
            atomic: false,
            align: None,
        };
        body.push(let_local(flag, name, ty.clone(), Some(init), None, access));
        let cond = self.with_tree(|tree| tree.expr_bool(1));
        let update_val = match self.source.int(0u8..=3) {
            0 => constant(ty.clone(), 1.into()),
            1 => constant(ty.clone(), 0.into()),
            2 => {
                let b = self.with_tree(|tree| tree.expr_bool(0));
                from_bool(b, ty.clone(), ConversionReason::Promotion)
            }
            // Occasionally store 2 to stress truth-locals rejection
            _ => constant(ty.clone(), 2.into()),
        };
        body.push(span(Statement::If {
            init: Vec::new(),
            condition: cond,
            then_body: vec![write_binding(flag, ty.clone(), access, update_val)],
            else_body: None,
            folded: None,
        }));
        // Two truth uses to strictly outnumber any integer read
        let c1 = value(
            Type::Bool,
            ValueKind::Compare {
                op: CompareOp::Ne,
                left: Box::new(read_binding(flag, ty.clone(), access)),
                right: Box::new(constant(ty.clone(), 0.into())),
                exceptions: None,
                reason: None,
            },
        );
        let c2 = value(
            Type::Bool,
            ValueKind::Compare {
                op: CompareOp::Eq,
                left: Box::new(read_binding(flag, ty.clone(), access)),
                right: Box::new(constant(ty.clone(), 0.into())),
                exceptions: None,
                reason: None,
            },
        );
        let combined = value(
            Type::Bool,
            ValueKind::Logical {
                op: LogicalOp::Or,
                left: Box::new(c1),
                right: Box::new(c2),
            },
        );
        let as_int = from_bool(combined, ty, ConversionReason::Promotion);
        self.mix_into_acc(body, as_int);
    }

    fn emit_bool_temp_branch(&mut self, body: &mut Vec<Span<Statement>>) {
        let t = self.fresh();
        body.push(span(Statement::Temporary {
            id: t,
            ty: Type::Bool,
            initializer: None,
            unsequenced: false,
        }));
        let cond = self.with_tree(|tree| tree.expr_bool(1));
        let rhs = self.with_tree(|tree| tree.expr_bool(1));
        let (then_val, else_val) = if self.source.bool_with(0.5) {
            (bool_const(true), rhs)
        } else {
            (rhs, bool_const(false))
        };
        body.push(span(Statement::If {
            init: Vec::new(),
            condition: cond,
            then_body: vec![write_binding(t, Type::Bool, Access::default(), then_val)],
            else_body: Some(vec![write_binding(
                t,
                Type::Bool,
                Access::default(),
                else_val,
            )]),
            folded: None,
        }));
        let as_int = from_bool(
            read_binding(t, Type::Bool, Access::default()),
            self.ty(),
            ConversionReason::Promotion,
        );
        self.mix_into_acc(body, as_int);
    }

    fn build(&mut self, depth: u32) -> Vec<Span<Statement>> {
        let mut body = Vec::new();
        let count = 2 + self.source.int(0usize..=depth as usize);
        for _ in 0..count {
            match self.source.int(0u8..=5) {
                0 => self.emit_inline_temp(&mut body, depth),
                1 => self.emit_temp_copy(&mut body),
                2 => self.emit_dead_temp(&mut body, depth),
                3 => self.emit_decl_init(&mut body, depth),
                4 => self.emit_truth_local(&mut body, depth),
                _ => self.emit_bool_temp_branch(&mut body),
            }
        }
        let result = match self.acc {
            Some(acc) => read_binding(acc, self.ty(), Access::default()),
            None => read_binding(self.params[0].value.id, self.ty(), Access::default()),
        };
        body.push(span(Statement::Return(Some(result))));
        body
    }
}

impl Tree<'_> {
    fn expr_cast_to(&mut self, operand: Value, target: &Type) -> Value {
        let (width, signed) = operand.ty.integer_bits().unwrap();
        let (to, to_signed) = target.integer_bits().unwrap();
        let reason = self.int_reason();
        let operand = if signed != to_signed {
            value(
                Type::integer(width, to_signed),
                ValueKind::Convert {
                    kind: ConversionKind::Reinterpret,
                    operand: Box::new(operand),
                    reason,
                    semantics: ConversionSema::Fits(Fits::Unknown),
                },
            )
        } else {
            operand
        };
        let (kind, semantics) = match to.cmp(&width) {
            std::cmp::Ordering::Less => (
                ConversionKind::Truncate,
                ConversionSema::Fits(self.value_fits(&operand, to, to_signed)),
            ),
            std::cmp::Ordering::Equal => return operand,
            std::cmp::Ordering::Greater => (ConversionKind::Widen, ConversionSema::Exact),
        };
        value(
            target.clone(),
            ValueKind::Convert {
                kind,
                operand: Box::new(operand),
                reason,
                semantics,
            },
        )
    }

    fn read(&mut self) -> Value {
        let p = self.source.pick(self.params);
        value(
            p.ty.clone(),
            ValueKind::Read {
                place: Place::new(
                    p.ty.clone(),
                    PlaceKind::Binding(p.value.id),
                    Access::default(),
                ),
                ordering: None,
            },
        )
    }

    fn leaf(&mut self, ty: &Type) -> Value {
        if *ty == self.params[0].ty && self.source.bool_with(0.4) {
            return self.read();
        }
        let set = &self.generator.values[&ty.integer_bits().unwrap()];
        constant(ty.clone(), self.source.pick(set).clone())
    }

    fn compare(&mut self, left: Value) -> Value {
        use CompareOp::*;
        let op = *self.source.pick(&[Eq, Ne, Lt, Le, Gt, Ge]);
        let right = self.leaf(&left.ty);
        value(
            Type::Bool,
            ValueKind::Compare {
                op,
                left: Box::new(left),
                right: Box::new(right),
                exceptions: None,
                reason: None,
            },
        )
    }

    fn cast(&mut self, operand: Value) -> Value {
        let (width, signed) = operand.ty.integer_bits().unwrap();
        let to = *self.source.pick(&WIDTHS);
        let (kind, semantics) = match to.cmp(&width) {
            std::cmp::Ordering::Less => (
                ConversionKind::Truncate,
                ConversionSema::Fits(Fits::Unknown),
            ),
            std::cmp::Ordering::Equal => (
                ConversionKind::Reinterpret,
                ConversionSema::Fits(Fits::Unknown),
            ),
            std::cmp::Ordering::Greater => (ConversionKind::Widen, ConversionSema::Exact),
        };
        value(
            Type::integer(to, if to == width { !signed } else { signed }),
            ValueKind::Convert {
                kind,
                operand: Box::new(operand),
                reason: ConversionReason::Explicit,
                semantics,
            },
        )
    }

    fn arith(&mut self, left: Value) -> Value {
        use ArithOp::*;
        let op = *self
            .source
            .pick(&[Add, Sub, Mul, Div, Rem, And, Or, Xor, Shl, Shr]);
        let (width, signed) = left.ty.integer_bits().unwrap();
        let ub = UbPolicy::Undefined;
        let semantics = match op {
            Add | Sub | Mul => ArithSema::Integer {
                overflow: if signed {
                    *self
                        .source
                        .pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap])
                } else {
                    Overflow::Wrap
                },
            },
            Div | Rem => ArithSema::Division {
                by_zero: ub,
                min_by_neg_one: signed.then_some(ub),
            },
            Shl => ArithSema::ShiftLeft {
                overflow: if signed {
                    Overflow::Undefined
                } else {
                    Overflow::Wrap
                },
                amount_out_of_range: ub,
                negative_left: signed.then_some(ub),
            },
            Shr => ArithSema::ShiftRight {
                fill: if signed {
                    ShiftFill::SignExtend
                } else {
                    ShiftFill::ZeroExtend
                },
                amount_out_of_range: ub,
            },
            _ => ArithSema::Exact,
        };
        let right = if matches!(op, Shl | Shr) {
            let count = *self.source.pick(&[0, 1, width - 1, width, width + 1]);
            constant(Type::integer(32, false), count.into())
        } else if matches!(op, Div | Rem) && self.source.bool_with(0.5) {
            let divisors: &[i32] = if signed { &[-1, 0, 1, 2] } else { &[0, 1, 2] };
            constant(left.ty.clone(), (*self.source.pick(divisors)).into())
        } else {
            self.leaf(&left.ty)
        };
        value(
            left.ty.clone(),
            ValueKind::Arith {
                op,
                left: Box::new(left),
                right: Box::new(right),
                semantics,
            },
        )
    }

    fn expr(&mut self, depth: u32) -> Value {
        if depth == 0 {
            return self.read();
        }
        let left = self.expr(depth - 1);
        if left.ty == Type::Bool {
            return value(
                self.params[0].ty.clone(),
                ValueKind::Convert {
                    kind: ConversionKind::FromBool,
                    operand: Box::new(left),
                    reason: ConversionReason::Promotion,
                    semantics: ConversionSema::Exact,
                },
            );
        }
        match self.source.int(0u8..=9) {
            0..=2 => self.cast(left),
            3 => self.compare(left),
            4 if depth >= 2 => {
                let input = self.read();
                let condition = self.compare(input);
                let other = self.leaf(&left.ty);
                value(
                    left.ty.clone(),
                    ValueKind::Conditional {
                        condition: Box::new(condition),
                        then_value: Box::new(left),
                        else_value: Box::new(other),
                    },
                )
            }
            _ => self.arith(left),
        }
    }

    fn not_bool(&mut self, operand: Value) -> Value {
        value(
            Type::Bool,
            ValueKind::Unary {
                op: UnaryArithOp::Not,
                operand: Box::new(operand),
                semantics: ArithSema::Exact,
            },
        )
    }

    fn const_int(&mut self, ty: &Type) -> Value {
        let set = &self.generator.values[&ty.integer_bits().unwrap()];
        constant(ty.clone(), self.source.pick(set).clone())
    }

    fn int_reason(&mut self) -> ConversionReason {
        *self.source.pick(&[
            ConversionReason::Explicit,
            ConversionReason::Promotion,
            ConversionReason::Assign,
            ConversionReason::Arg,
            ConversionReason::Return,
        ])
    }

    fn value_fits(&self, operand: &Value, to_width: u32, to_signed: bool) -> Fits {
        let (from_width, from_signed) = operand.ty.integer_bits().unwrap();
        let target = IntType {
            width: to_width,
            signed: to_signed,
            boolean: false,
            bit_precise: false,
        };
        if let ValueKind::Constant(n) = &operand.node.value {
            let n = match n {
                Number::SignedInteger(n) => n.clone(),
                Number::Integer(n) => BigInt::from(n.clone()),
                _ => return Fits::Unknown,
            };
            return if target.fits(&n) {
                Fits::Always
            } else {
                Fits::Unknown
            };
        }
        let always = match (from_signed, to_signed) {
            (false, false) => to_width >= from_width,
            (true, true) => to_width >= from_width,
            (false, true) => to_width > from_width,
            (true, false) => false,
        };
        if always { Fits::Always } else { Fits::Unknown }
    }

    fn expr_cast(&mut self, operand: Value) -> Value {
        let (width, signed) = operand.ty.integer_bits().unwrap();
        let to = *self.source.pick(&WIDTHS);
        let to_signed = if to == width { !signed } else { signed };
        let reason = self.int_reason();
        let (kind, semantics) = match to.cmp(&width) {
            std::cmp::Ordering::Less => (
                ConversionKind::Truncate,
                ConversionSema::Fits(self.value_fits(&operand, to, to_signed)),
            ),
            std::cmp::Ordering::Equal => (
                ConversionKind::Reinterpret,
                ConversionSema::Fits(self.value_fits(&operand, to, to_signed)),
            ),
            std::cmp::Ordering::Greater => (ConversionKind::Widen, ConversionSema::Exact),
        };
        value(
            Type::integer(to, to_signed),
            ValueKind::Convert {
                kind,
                operand: Box::new(operand),
                reason,
                semantics,
            },
        )
    }

    fn expr_bool(&mut self, depth: u32) -> Value {
        use CompareOp::*;
        if depth == 0 {
            let op = *self.source.pick(&[Eq, Ne, Lt, Le, Gt, Ge]);
            if self.source.bool_with(0.35) {
                let width = *self.source.pick(&WIDTHS);
                let signed = self.source.bool_with(0.5);
                let ty = Type::integer(width, signed);
                let left = self.const_int(&ty);
                let right = self.const_int(&ty);
                let reason = self
                    .source
                    .bool_with(0.2)
                    .then_some(ConversionReason::Explicit);
                return value(
                    Type::Bool,
                    ValueKind::Compare {
                        op,
                        left: Box::new(left),
                        right: Box::new(right),
                        exceptions: None,
                        reason,
                    },
                );
            }
            if self.source.bool_with(0.2) {
                return bool_const(self.source.bool_with(0.5));
            }
            let left = self.read();
            let right = self.leaf(&left.ty);
            return value(
                Type::Bool,
                ValueKind::Compare {
                    op,
                    left: Box::new(left),
                    right: Box::new(right),
                    exceptions: None,
                    reason: None,
                },
            );
        }
        match self.source.int(0u8..=7) {
            0..=1 => {
                let inner = self.expr_bool(depth - 1);
                self.not_bool(inner)
            }
            2 => {
                let inner = self.expr_bool(depth - 1);
                let ty = self.params[0].ty.clone();
                let promoted = from_bool(inner, ty.clone(), ConversionReason::Promotion);
                let op = if self.source.bool_with(0.5) { Eq } else { Ne };
                let reason = self
                    .source
                    .bool_with(0.15)
                    .then_some(ConversionReason::Explicit);
                value(
                    Type::Bool,
                    ValueKind::Compare {
                        op,
                        left: Box::new(promoted),
                        right: Box::new(constant(ty, BigInt::from(0))),
                        exceptions: None,
                        reason,
                    },
                )
            }
            3 => {
                let left = self.expr_bool(depth - 1);
                let right = self.expr_bool(0);
                let op = if self.source.bool_with(0.5) {
                    LogicalOp::And
                } else {
                    LogicalOp::Or
                };
                value(
                    Type::Bool,
                    ValueKind::Logical {
                        op,
                        left: Box::new(left),
                        right: Box::new(right),
                    },
                )
            }
            4 => {
                let cond = self.expr_bool(depth - 1);
                let (then_value, else_value) = match self.source.int(0u8..=3) {
                    0 => (bool_const(true), bool_const(false)),
                    1 => (bool_const(false), bool_const(true)),
                    2 => (bool_const(true), self.expr_bool(0)),
                    _ => (self.expr_bool(0), bool_const(false)),
                };
                value(
                    Type::Bool,
                    ValueKind::Conditional {
                        condition: Box::new(cond),
                        then_value: Box::new(then_value),
                        else_value: Box::new(else_value),
                    },
                )
            }
            _ => {
                let left = self.expr_int(depth - 1);
                let right = self.leaf(&left.ty);
                let op = *self.source.pick(&[Eq, Ne, Lt, Le, Gt, Ge]);
                value(
                    Type::Bool,
                    ValueKind::Compare {
                        op,
                        left: Box::new(left),
                        right: Box::new(right),
                        exceptions: None,
                        reason: None,
                    },
                )
            }
        }
    }

    fn expr_int(&mut self, depth: u32) -> Value {
        if depth == 0 {
            if self.source.bool_with(0.3) {
                let width = *self.source.pick(&WIDTHS);
                let signed = self.source.bool_with(0.5);
                let ty = Type::integer(width, signed);
                let c = self.const_int(&ty);
                if signed && self.source.bool_with(0.5) {
                    let overflow =
                        *self
                            .source
                            .pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap]);
                    return value(
                        ty,
                        ValueKind::Unary {
                            op: UnaryArithOp::Neg,
                            operand: Box::new(c),
                            semantics: ArithSema::Integer { overflow },
                        },
                    );
                }
                return self.expr_cast(c);
            }
            return self.read();
        }
        match self.source.int(0u8..=9) {
            0..=2 => {
                let inner = self.expr_int(depth - 1);
                self.expr_cast(inner)
            }
            3..=5 => {
                let cond = self.expr_bool(depth - 1);
                let ty = self.params[0].ty.clone();
                if self.source.bool_with(0.65) {
                    let (then_value, else_value) = match self.source.int(0u8..=3) {
                        0 => (
                            constant(ty.clone(), 1.into()),
                            constant(ty.clone(), 0.into()),
                        ),
                        1 => (
                            constant(ty.clone(), 0.into()),
                            constant(ty.clone(), 1.into()),
                        ),
                        2 => {
                            let other = self.expr_bool(0);
                            (
                                constant(ty.clone(), 1.into()),
                                from_bool(other, ty.clone(), ConversionReason::Promotion),
                            )
                        }
                        _ => {
                            let other = self.expr_bool(0);
                            (
                                from_bool(other, ty.clone(), ConversionReason::Promotion),
                                constant(ty.clone(), 0.into()),
                            )
                        }
                    };
                    value(
                        ty,
                        ValueKind::Conditional {
                            condition: Box::new(cond),
                            then_value: Box::new(then_value),
                            else_value: Box::new(else_value),
                        },
                    )
                } else {
                    let reason = self.int_reason();
                    from_bool(cond, ty, reason)
                }
            }
            6 => {
                let left = self.expr_int(depth - 1);
                let (width, signed) = left.ty.integer_bits().unwrap();
                if signed {
                    let overflow =
                        *self
                            .source
                            .pick(&[Overflow::Undefined, Overflow::Wrap, Overflow::Trap]);
                    value(
                        left.ty.clone(),
                        ValueKind::Unary {
                            op: UnaryArithOp::Neg,
                            operand: Box::new(left),
                            semantics: ArithSema::Integer { overflow },
                        },
                    )
                } else {
                    let ty = Type::integer(width, true);
                    let c = self.const_int(&ty);
                    let neg = value(
                        ty,
                        ValueKind::Unary {
                            op: UnaryArithOp::Neg,
                            operand: Box::new(c),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    );
                    self.expr_cast(neg)
                }
            }
            _ => {
                let left = self.expr_int(depth - 1);
                self.arith(left)
            }
        }
    }
}

#[derive(Default)]
struct Coverage(HashSet<(u8, u8, u32, bool, u32, bool)>);

impl ReadVisitor for Coverage {
    fn value(&mut self, v: &Value) {
        let (family, op, input) = match &v.node.value {
            ValueKind::Arith { op, left, .. } => (0, *op as u8, &left.ty),
            ValueKind::Compare { op, left, .. } => (1, *op as u8, &left.ty),
            ValueKind::Convert { kind, operand, .. } => (2, *kind as u8, &operand.ty),
            ValueKind::Conditional { condition, .. } => (3, 0, &condition.ty),
            ValueKind::Unary { op, operand, .. } => (4, *op as u8, &operand.ty),
            ValueKind::Logical { op, left, .. } => (5, *op as u8, &left.ty),
            _ => return,
        };
        let (a, b) = input.integer_bits().unwrap();
        let (c, d) = v.ty.integer_bits().unwrap();
        self.0.insert((family, op, a, b, c, d));
    }
}

pub fn run(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut seed = 0u64;
    let mut cases = None;
    let mut depth = 5;
    let mut dump = false;
    let mut mode = Mode::Expr;
    while let Some(flag) = args.next() {
        let mut value = || {
            args.next()
                .ok_or_else(|| format!("{flag} requires a value"))
        };
        let mut number = || {
            value()?
                .parse::<u64>()
                .map_err(|_| format!("{flag} requires an unsigned integer"))
        };
        match flag.as_str() {
            "--seed" => seed = number()?,
            "--cases" => cases = Some(number()?),
            "--depth" => depth = number()?,
            "--mode" => mode = Mode::parse(&value()?)?,
            "--dump" => dump = true,
            _ => return Err(format!("unknown fuzz-ir option {flag}")),
        }
    }
    let cases = cases.unwrap_or(if dump { 1 } else { 1000 });
    if !(1..=5).contains(&depth) || cases == 0 || (dump && cases != 1) {
        return Err("expected depth 1..5 and positive cases (--dump takes one case)".into());
    }
    let generator = Generator::new();
    let mut coverage = Coverage::default();
    let (mut returns, mut ub, mut traps) = (0u64, 0u64, 0u64);
    let start = Instant::now();
    for offset in 0..cases {
        let current = seed.wrapping_add(offset);
        let (module, inputs) = generator.generate_mode(mode, current, depth as u32);
        let mode_flag = if mode == Mode::Expr {
            String::new()
        } else {
            format!(" --mode {}", mode.name())
        };
        let failure = |reason: String| {
            format!(
                "{reason}\nreplay with slate-ephyra fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump"
            )
        };
        if dump {
            println!("{}", module.display(false));
        }
        slate_ephyra::validate(&module)
            .map_err(|e| failure(format!("valid={offset} rejected=1 invalid IR: {e}")))?;
        walk_module_ref(&module, &mut coverage);
        if dump {
            eprintln!(
                "inputs: {}",
                inputs
                    .iter()
                    .map(ToString::to_string)
                    .collect::<Vec<_>>()
                    .join(", ")
            );
        }
        let outcome = Interpreter::new(&module).run(
            &module.functions[0],
            inputs.into_iter().map(Scalar::Int).collect(),
        );
        if dump {
            eprintln!(
                "outcome: {}",
                match &outcome {
                    Ok(Some(v)) => v.to_string(),
                    Ok(None) => "void".into(),
                    Err(stop) => stop.to_string(),
                }
            );
        }
        match outcome {
            Ok(Some(_)) => returns += 1,
            Err(Stop::Ub { .. }) => ub += 1,
            Err(Stop::Trap { .. }) => traps += 1,
            other => return Err(failure(format!("unexpected outcome: {other:?}"))),
        }
    }
    if !dump {
        let rate = cases as f64 / start.elapsed().as_secs_f64();
        println!(
            "seed={seed} valid={cases} rejected=0 returns={returns} ub={ub} traps={traps} combinations={} modules/s={rate:.0}",
            coverage.0.len()
        );
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    struct CheckEdges<'a>(&'a Generator);

    impl ReadVisitor for CheckEdges<'_> {
        fn value(&mut self, v: &Value) {
            if let ValueKind::Constant(n) = &v.node.value {
                let n = match n {
                    Number::SignedInteger(n) => n.clone(),
                    Number::Integer(n) => BigInt::from(n.clone()),
                    _ => panic!("unexpected constant {n:?}"),
                };
                assert!(self.0.values[&v.ty.integer_bits().unwrap()].contains(&n));
            }
        }
    }

    #[test]
    fn generated_cases_replay() {
        let generator = Generator::new();
        for seed in 0..512 {
            let depth = 1 + (seed % 5) as u32;
            let (module, args) = generator.generate(seed, depth);
            slate_ephyra::validate(&module).unwrap();
            walk_module_ref(&module, &mut CheckEdges(&generator));
            for arg in &args {
                assert!(generator.values[&(arg.ty.width, arg.ty.signed)].contains(&arg.value));
            }
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate(seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_ephyra::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(Some(v)) => v.to_string(),
                Err(stop @ (Stop::Trap { .. } | Stop::Ub { .. })) => stop.to_string(),
                other => panic!("seed {seed}: {other:?}"),
            };
            assert_eq!(evaluate(&module), evaluate(&parsed), "seed {seed}");
        }
    }

    #[test]
    fn expressions_cases_replay() {
        let generator = Generator::new();
        for seed in 0..256 {
            let depth = 1 + (seed % 5) as u32;
            let (module, args) = generator.generate_expressions(seed, depth);
            slate_ephyra::validate(&module).unwrap();
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate_expressions(seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_ephyra::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(Some(v)) => v.to_string(),
                Err(stop @ (Stop::Trap { .. } | Stop::Ub { .. })) => stop.to_string(),
                other => panic!("seed {seed}: {other:?}"),
            };
            assert_eq!(evaluate(&module), evaluate(&parsed), "seed {seed}");
        }
    }

    #[test]
    fn locals_cases_replay() {
        let generator = Generator::new();
        for seed in 0..256 {
            let depth = 1 + (seed % 5) as u32;
            let (module, args) = generator.generate_locals(seed, depth);
            slate_ephyra::validate(&module).unwrap();
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate_locals(seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_ephyra::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(Some(v)) => v.to_string(),
                Err(stop @ (Stop::Trap { .. } | Stop::Ub { .. })) => stop.to_string(),
                other => panic!("seed {seed}: {other:?}"),
            };
            assert_eq!(evaluate(&module), evaluate(&parsed), "seed {seed}");
        }
    }
}
