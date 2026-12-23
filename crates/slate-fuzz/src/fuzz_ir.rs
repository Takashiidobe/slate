use crate::edges::edges;
use crate::interp::{Int, IntType, Interpreter, ReturnVal, Scalar, Stop};
use crate::random::RandomExt;
use fastrand::Rng;
use num_bigint::BigInt;
use slate_ir::ast::{Loc, Span};
use slate_ir::target_info::TargetInfo;
use slate_ir::*;
use std::collections::{BTreeMap, HashMap};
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
    ControlFlow,
    Cast(Integer, Integer),
}

type Integer = (u32, bool);
type Cast = (Integer, Integer);

fn int_name((width, signed): Integer) -> String {
    if width == 1 {
        return "bool".into();
    }
    format!("{}{width}", if signed { 'i' } else { 'u' })
}

fn parse_int(text: &str) -> Result<(u32, bool), String> {
    WIDTHS
        .into_iter()
        .flat_map(|width| [(width, true), (width, false)])
        .find(|&ty| int_name(ty) == text)
        .ok_or_else(|| {
            format!("invalid integer type {text} (expected i8..i64 or u8..u64 in powers of two)")
        })
}

impl Mode {
    pub(crate) fn parse(text: &str) -> Result<Self, String> {
        match text {
            "expr" => Ok(Self::Expr),
            "expressions" => Ok(Self::Expressions),
            "locals" => Ok(Self::Locals),
            "control-flow" => Ok(Self::ControlFlow),
            _ if text.starts_with("cast-") => {
                let (from, to) = text[5..].split_once('-').ok_or("expected cast-FROM-TO")?;
                let (from, to) = (parse_int(from)?, parse_int(to)?);
                if from == to {
                    return Err("cast requires distinct types".into());
                }
                Ok(Self::Cast(from, to))
            }
            _ => Err(format!(
                "unknown generator mode `{text}` (expected: expr, expressions, locals, control-flow, cast-FROM-TO)"
            )),
        }
    }

    pub(crate) fn name(self) -> String {
        match self {
            Self::Expr => "expr".into(),
            Self::Expressions => "expressions".into(),
            Self::Locals => "locals".into(),
            Self::ControlFlow => "control-flow".into(),
            Self::Cast(from, to) => format!("cast-{}-{}", int_name(from), int_name(to)),
        }
    }
}

pub(crate) struct Generator {
    target: TargetInfo,
    values: HashMap<(u32, bool), Vec<BigInt>>,
}

struct Tree<'a> {
    source: Rng,
    generator: &'a Generator,
    params: &'a [Span<Parameter>],
}

impl Generator {
    pub(crate) fn new() -> Self {
        Self::for_target(TargetInfo::for_triple("x86_64-unknown-linux-gnu").unwrap())
    }

    pub(crate) fn for_target(target: TargetInfo) -> Self {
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
        Self { target, values }
    }

    pub(crate) fn generate_mode(&self, mode: Mode, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        match mode {
            Mode::Expr => self.generate(seed, depth),
            Mode::Expressions => self.generate_expressions(seed, depth, None),
            Mode::Cast(from, to) => self.generate_expressions(seed, depth, Some((from, to))),
            Mode::Locals => self.generate_locals(seed, depth),
            Mode::ControlFlow => self.generate_control_flow(seed, depth),
        }
    }

    pub(crate) fn generate_control_flow(&self, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        let mut source = Rng::with_seed(seed);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.usize(1..=2)] {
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
            let mut builder = LocalsBuilder {
                source,
                generator: self,
                module: &mut module,
                params: &fixed,
                ints: fixed.iter().map(|p| (p.value.id, p.ty.clone())).collect(),
                acc: None,
            };
            builder.build_control_flow(depth)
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
                result_register: false,
                skipped_registers: Vec::new(),
                stack_padding: Vec::new(),
                register_order: Vec::new(),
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

    pub(crate) fn generate_locals(&self, seed: u64, depth: u32) -> (Module, Vec<Int>) {
        let mut source = Rng::with_seed(seed);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.usize(1..=2)] {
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
                result_register: false,
                skipped_registers: Vec::new(),
                stack_padding: Vec::new(),
                register_order: Vec::new(),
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

    fn generate_expressions(
        &self,
        seed: u64,
        depth: u32,
        cast: Option<Cast>,
    ) -> (Module, Vec<Int>) {
        let mut source = Rng::with_seed(seed);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.usize(1..=2)] {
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
        let result = if let Some(((width, signed), (to, to_signed))) = cast {
            let operand = tree.expr_cast_to(result, &Type::integer(width, signed));
            tree.expr_cast_to(operand, &Type::integer(to, to_signed))
        } else {
            result
        };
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
                result_register: false,
                skipped_registers: Vec::new(),
                stack_padding: Vec::new(),
                register_order: Vec::new(),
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
        let mut source = Rng::with_seed(seed);
        let mut module = Module::new(self.target.clone());
        let id = module.fresh_binding();
        let width = *source.pick(&WIDTHS);
        let signed = source.bool_with(0.5);
        let ty = Type::integer(width, signed);
        let mut fixed = Vec::new();
        let mut inputs = Vec::new();
        for name in &["x", "y"][..source.usize(1..=2)] {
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
                result_register: false,
                skipped_registers: Vec::new(),
                stack_padding: Vec::new(),
                register_order: Vec::new(),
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
    source: Rng,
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
        let seed = self.source.u64(0..u64::MAX);
        let mut tree = Tree {
            source: Rng::with_seed(seed),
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
        let init = match self.source.u8(0..=2) {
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
        let update_val = match self.source.u8(0..=3) {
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
        let count = 2 + self.source.usize(0..=depth as usize);
        for _ in 0..count {
            match self.source.u8(0..=5) {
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

    fn masked_param(&mut self, mask: u64) -> Value {
        let p = self.source.pick(self.params);
        let ty = p.ty.clone();
        value(
            ty.clone(),
            ValueKind::Arith {
                op: ArithOp::And,
                left: Box::new(read_binding(p.value.id, ty.clone(), Access::default())),
                right: Box::new(constant(ty, BigInt::from(mask))),
                semantics: ArithSema::Exact,
            },
        )
    }

    fn false_condition(&mut self) -> Evaluation {
        let expr = if self.source.bool_with(0.65) {
            bool_const(false)
        } else {
            let ty = self.ty();
            let (op, a, b) = match self.source.u8(0..=2) {
                0 => (CompareOp::Eq, 1, 0),
                1 => (CompareOp::Lt, 2, 1),
                _ => (CompareOp::Gt, 0, 3),
            };
            value(
                Type::Bool,
                ValueKind::Compare {
                    op,
                    left: Box::new(constant(ty.clone(), a.into())),
                    right: Box::new(constant(ty, b.into())),
                    exceptions: None,
                    reason: None,
                },
            )
        };
        Evaluation {
            statements: Vec::new(),
            value: expr,
        }
    }

    fn mix_expr(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let val = self.with_tree(|tree| tree.expr_int(depth.min(1)));
        let val = if val.ty == ty {
            val
        } else {
            self.with_tree(|tree| tree.expr_cast_to(val, &ty))
        };
        self.mix_into_acc(body, val);
    }

    fn emit_do_while_zero(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let id = self.fresh();
        let saved = self.ints.len();
        let mut inner = Vec::new();
        self.mix_expr(&mut inner, depth);
        if self.source.bool_with(0.65) {
            let cond = self.with_tree(|tree| tree.expr_bool(1));
            let jump = if self.source.bool_with(0.5) {
                Statement::Break(id)
            } else {
                Statement::Continue(id)
            };
            inner.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![span(jump)],
                else_body: None,
                folded: None,
            }));
        }
        if depth > 1 && self.source.bool_with(0.3) {
            self.emit_do_while_zero(&mut inner, depth - 1);
        } else if self.source.bool_with(0.5) {
            self.emit_inline_temp(&mut inner, depth);
        }
        self.mix_expr(&mut inner, depth);
        self.ints.truncate(saved);
        let condition = self.false_condition();
        body.push(span(Statement::DoWhile {
            id,
            body: inner,
            condition,
        }));
    }

    fn emit_block_flatten(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let saved = self.ints.len();
        match self.source.u8(0..=2) {
            0 => {
                // Plain block without top-level declarations (flattens)
                let mut inner = Vec::new();
                let count = self.source.usize(1..=2);
                for _ in 0..count {
                    self.mix_expr(&mut inner, depth);
                }
                if self.source.bool_with(0.4) {
                    inner.push(span(Statement::Null));
                }
                body.push(span(Statement::Block(inner)));
            }
            1 => {
                // Nested blocks without declarations (multi-level flatten)
                let mut leaf = Vec::new();
                self.mix_expr(&mut leaf, depth);
                let mut middle = vec![span(Statement::Block(leaf))];
                if self.source.bool_with(0.5) {
                    self.mix_expr(&mut middle, depth);
                }
                body.push(span(Statement::Block(middle)));
            }
            _ => {
                // Block with a Let/Temporary at top level (must NOT flatten)
                let mut inner = Vec::new();
                if self.source.bool_with(0.5) {
                    self.emit_decl_init(&mut inner, depth);
                } else {
                    self.emit_inline_temp(&mut inner, depth);
                }
                body.push(span(Statement::Block(inner)));
            }
        }
        self.ints.truncate(saved);
    }

    fn emit_labeled_block(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let saved = self.ints.len();
        match self.source.u8(0..=5) {
            0 => {
                // dissolve: zero breaks to id
                let id = self.fresh();
                let mut inner = Vec::new();
                if self.source.bool_with(0.5) {
                    self.emit_inline_temp(&mut inner, depth);
                } else {
                    self.mix_expr(&mut inner, depth);
                }
                body.push(span(Statement::LabeledBlock { id, body: inner }));
            }
            1 => {
                // multiple exits: must remain a LabeledBlock
                let id = self.fresh();
                let mut inner = Vec::new();
                for _ in 0..2 {
                    let cond = self.with_tree(|tree| tree.expr_bool(1));
                    let mut then_body = Vec::new();
                    self.mix_expr(&mut then_body, depth);
                    then_body.push(span(Statement::Break(id)));
                    inner.push(span(Statement::If {
                        init: Vec::new(),
                        condition: cond,
                        then_body,
                        else_body: None,
                        folded: None,
                    }));
                }
                self.mix_expr(&mut inner, depth);
                body.push(span(Statement::LabeledBlock { id, body: inner }));
            }
            2 => {
                // redundant trailing break
                let id = self.fresh();
                let mut inner = Vec::new();
                self.mix_expr(&mut inner, depth);
                let cond = self.with_tree(|tree| tree.expr_bool(1));
                inner.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![span(Statement::Break(id))],
                    else_body: None,
                    folded: None,
                }));
                self.mix_expr(&mut inner, depth);
                inner.push(span(Statement::Break(id)));
                body.push(span(Statement::LabeledBlock { id, body: inner }));
            }
            3 => {
                // else_arm: if arm breaks to outer exit with movable tail
                let outer = self.fresh();
                let mut outer_body = Vec::new();
                let cond = self.with_tree(|tree| tree.expr_bool(1));
                let break_then = self.source.bool_with(0.6);
                let empty_arm = self.source.bool_with(0.5);
                let (then_body, else_body) = if break_then {
                    let mut t = Vec::new();
                    if !empty_arm {
                        self.mix_expr(&mut t, depth);
                    }
                    t.push(span(Statement::Break(outer)));
                    let e = if self.source.bool_with(0.5) {
                        let mut e = Vec::new();
                        self.mix_expr(&mut e, depth);
                        Some(e)
                    } else {
                        None
                    };
                    (t, e)
                } else {
                    let mut t = Vec::new();
                    self.mix_expr(&mut t, depth);
                    let mut e = Vec::new();
                    self.mix_expr(&mut e, depth);
                    e.push(span(Statement::Break(outer)));
                    (t, Some(e))
                };
                outer_body.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body,
                    else_body,
                    folded: None,
                }));
                let tail_len = self.source.usize(1..=2);
                for _ in 0..tail_len {
                    self.mix_expr(&mut outer_body, depth);
                }
                body.push(span(Statement::LabeledBlock {
                    id: outer,
                    body: outer_body,
                }));
            }
            4 => {
                // sink: inner labeled block ending in diverging if/else with 1 break to inner
                let outer = self.fresh();
                let inner = self.fresh();
                let ty = self.ty();
                let shadow_test = self.source.bool_with(0.35);
                let mut inner_body = Vec::new();
                if shadow_test {
                    let v = self.fresh();
                    let val = constant(ty.clone(), 5.into());
                    inner_body.push(let_local(
                        v,
                        "x".into(),
                        ty.clone(),
                        Some(val),
                        None,
                        Access::default(),
                    ));
                    self.mix_into_acc(
                        &mut inner_body,
                        read_binding(v, ty.clone(), Access::default()),
                    );
                }
                let cond = self.with_tree(|tree| tree.expr_bool(1));
                let mut then_body = Vec::new();
                self.mix_expr(&mut then_body, depth);
                then_body.push(span(Statement::Break(inner)));
                let mut else_body = Vec::new();
                self.mix_expr(&mut else_body, depth);
                else_body.push(span(Statement::Break(outer)));
                inner_body.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body,
                    else_body: Some(else_body),
                    folded: None,
                }));
                let mut outer_body = vec![span(Statement::LabeledBlock {
                    id: inner,
                    body: inner_body,
                })];
                self.mix_expr(&mut outer_body, depth);
                if shadow_test {
                    // Read parameter x so shadowing check is exercised
                    self.mix_into_acc(
                        &mut outer_body,
                        read_binding(self.params[0].value.id, ty, Access::default()),
                    );
                }
                body.push(span(Statement::LabeledBlock {
                    id: outer,
                    body: outer_body,
                }));
            }
            _ => {
                // loop_block: labeled block wrapping a single bounded loop with break(outer)
                let outer = self.fresh();
                let mut inner = Vec::new();
                self.emit_counted_for(&mut inner, depth, Some(outer));
                body.push(span(Statement::LabeledBlock {
                    id: outer,
                    body: inner,
                }));
            }
        }
        self.ints.truncate(saved);
    }

    fn emit_counted_for(
        &mut self,
        body: &mut Vec<Span<Statement>>,
        depth: u32,
        outer_break: Option<BindingId>,
    ) {
        let loop_id = self.fresh();
        let saved = self.ints.len();
        let ty = self.ty();
        let perturbation = self.source.u8(0..=9);
        let write_init = perturbation == 9 || self.source.bool_with(0.45);
        let volatile = perturbation == 8;
        let access = Access {
            volatile,
            atomic: false,
            align: None,
        };
        let i = self.fresh();
        let start = match self.source.u8(0..=3) {
            0 | 1 => constant(ty.clone(), 0.into()),
            2 => constant(ty.clone(), 1.into()),
            _ => self.masked_param(1),
        };
        let init = if write_init {
            let pre_init = self
                .source
                .bool_with(0.5)
                .then(|| constant(ty.clone(), 0.into()));
            body.push(let_local(
                i,
                format!("i{}", i.0),
                ty.clone(),
                pre_init,
                None,
                access,
            ));
            vec![write_binding(i, ty.clone(), access, start)]
        } else {
            vec![let_local(
                i,
                format!("i{}", i.0),
                ty.clone(),
                Some(start),
                None,
                access,
            )]
        };

        let mut end_local = None;
        let end = match self.source.u8(0..=3) {
            0 | 1 => {
                let bound = self.source.u64(0..=6);
                constant(ty.clone(), BigInt::from(bound))
            }
            2 => {
                let n = self.fresh();
                let masked = self.masked_param(7);
                body.push(let_local(
                    n,
                    format!("n{}", n.0),
                    ty.clone(),
                    Some(masked),
                    None,
                    Access::default(),
                ));
                end_local = Some(n);
                read_binding(n, ty.clone(), Access::default())
            }
            _ => {
                let masked = self.masked_param(3);
                value(
                    ty.clone(),
                    ValueKind::Arith {
                        op: ArithOp::Add,
                        left: Box::new(masked),
                        right: Box::new(constant(ty.clone(), 1.into())),
                        semantics: ArithSema::Integer {
                            overflow: Overflow::Wrap,
                        },
                    },
                )
            }
        };

        let (op, left, right) = match self.source.u8(0..=3) {
            0 => (CompareOp::Lt, read_binding(i, ty.clone(), access), end),
            1 => (CompareOp::Le, read_binding(i, ty.clone(), access), end),
            2 => (CompareOp::Gt, end, read_binding(i, ty.clone(), access)),
            _ => (CompareOp::Ge, end, read_binding(i, ty.clone(), access)),
        };
        let condition = Some(Evaluation {
            statements: Vec::new(),
            value: value(
                Type::Bool,
                ValueKind::Compare {
                    op,
                    left: Box::new(left),
                    right: Box::new(right),
                    exceptions: None,
                    reason: None,
                },
            ),
        });

        let step = if perturbation == 7 { 2 } else { 1 };
        let inc_overflow = if self.source.bool_with(0.5) {
            Overflow::Wrap
        } else {
            Overflow::Undefined
        };
        let inc_stmts = match self.source.u8(0..=2) {
            0 => vec![write_binding(
                i,
                ty.clone(),
                access,
                value(
                    ty.clone(),
                    ValueKind::Arith {
                        op: ArithOp::Add,
                        left: Box::new(read_binding(i, ty.clone(), access)),
                        right: Box::new(constant(ty.clone(), step.into())),
                        semantics: ArithSema::Integer {
                            overflow: inc_overflow,
                        },
                    },
                ),
            )],
            1 => {
                let t = self.fresh();
                vec![
                    span(Statement::Temporary {
                        id: t,
                        ty: ty.clone(),
                        initializer: Some(read_binding(i, ty.clone(), access)),
                        unsequenced: false,
                    }),
                    write_binding(
                        i,
                        ty.clone(),
                        access,
                        value(
                            ty.clone(),
                            ValueKind::Arith {
                                op: ArithOp::Add,
                                left: Box::new(read_binding(t, ty.clone(), Access::default())),
                                right: Box::new(constant(ty.clone(), step.into())),
                                semantics: ArithSema::Integer {
                                    overflow: inc_overflow,
                                },
                            },
                        ),
                    ),
                ]
            }
            _ => vec![span(Statement::Expression(value(
                ty.clone(),
                ValueKind::Update {
                    place: Place::new(ty.clone(), PlaceKind::Binding(i), access),
                    computation: Box::new(value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(value(ty.clone(), ValueKind::OldValue)),
                            right: Box::new(constant(ty.clone(), step.into())),
                            semantics: ArithSema::Integer {
                                overflow: inc_overflow,
                            },
                        },
                    )),
                    postfix: self.source.bool_with(0.5),
                    ordering: None,
                },
            )))],
        };
        let increment = Some(Evaluation {
            statements: inc_stmts,
            value: value(Type::Void, ValueKind::Void),
        });

        let mut loop_body = Vec::new();
        self.mix_into_acc(&mut loop_body, read_binding(i, ty.clone(), access));
        if let Some(outer) = outer_break {
            let cond = self.with_tree(|tree| tree.expr_bool(0));
            loop_body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![span(Statement::Break(outer))],
                else_body: None,
                folded: None,
            }));
        } else if self.source.bool_with(0.3) {
            let cond = self.with_tree(|tree| tree.expr_bool(0));
            let jump = if self.source.bool_with(0.5) {
                Statement::Continue(loop_id)
            } else {
                Statement::Break(loop_id)
            };
            loop_body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![span(jump)],
                else_body: None,
                folded: None,
            }));
        }
        if perturbation == 5 {
            // Mutate index inside body (bounded so loop still terminates)
            let cond = value(
                Type::Bool,
                ValueKind::Compare {
                    op: CompareOp::Lt,
                    left: Box::new(read_binding(i, ty.clone(), access)),
                    right: Box::new(constant(ty.clone(), 2.into())),
                    exceptions: None,
                    reason: None,
                },
            );
            loop_body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![write_binding(
                    i,
                    ty.clone(),
                    access,
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(read_binding(i, ty.clone(), access)),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )],
                else_body: None,
                folded: None,
            }));
        }
        if perturbation == 6
            && let Some(n) = end_local
        {
            // Mutate bound local inside body (breaks invariance)
            let cond = value(
                Type::Bool,
                ValueKind::Compare {
                    op: CompareOp::Gt,
                    left: Box::new(read_binding(n, ty.clone(), Access::default())),
                    right: Box::new(constant(ty.clone(), 0.into())),
                    exceptions: None,
                    reason: None,
                },
            );
            loop_body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![write_binding(
                    n,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Sub,
                            left: Box::new(read_binding(n, ty.clone(), Access::default())),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )],
                else_body: None,
                folded: None,
            }));
        }
        if depth > 1 && self.source.bool_with(0.35) {
            match self.source.u8(0..=2) {
                0 => self.emit_do_while_zero(&mut loop_body, depth - 1),
                1 => self.emit_block_flatten(&mut loop_body, depth - 1),
                _ => self.emit_inline_temp(&mut loop_body, depth - 1),
            }
        }
        body.push(span(Statement::For {
            id: loop_id,
            init,
            condition,
            increment,
            body: loop_body,
        }));
        if perturbation == 9 && write_init {
            // Read index after loop so range_index rejects it
            self.mix_into_acc(body, read_binding(i, ty, access));
        }
        self.ints.truncate(saved);
    }

    fn emit_while_loop(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let loop_id = self.fresh();
        let saved = self.ints.len();
        let ty = self.ty();
        match self.source.u8(0..=2) {
            0 => {
                // while (false)
                let mut loop_body = Vec::new();
                self.mix_expr(&mut loop_body, depth);
                body.push(span(Statement::While {
                    id: loop_id,
                    condition: self.false_condition(),
                    body: loop_body,
                }));
            }
            1 => {
                // Bounded countdown: k = x & 7; while (k > 0) { k -= 1; ... }
                let k = self.fresh();
                let start = self.masked_param(7);
                body.push(let_local(
                    k,
                    format!("k{}", k.0),
                    ty.clone(),
                    Some(start),
                    None,
                    Access::default(),
                ));
                let mut loop_body = vec![write_binding(
                    k,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Sub,
                            left: Box::new(read_binding(k, ty.clone(), Access::default())),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )];
                self.mix_into_acc(
                    &mut loop_body,
                    read_binding(k, ty.clone(), Access::default()),
                );
                if self.source.bool_with(0.3) {
                    let cond = self.with_tree(|tree| tree.expr_bool(0));
                    let jump = if self.source.bool_with(0.5) {
                        Statement::Continue(loop_id)
                    } else {
                        Statement::Break(loop_id)
                    };
                    loop_body.push(span(Statement::If {
                        init: Vec::new(),
                        condition: cond,
                        then_body: vec![span(jump)],
                        else_body: None,
                        folded: None,
                    }));
                }
                let condition = Evaluation {
                    statements: Vec::new(),
                    value: value(
                        Type::Bool,
                        ValueKind::Compare {
                            op: CompareOp::Gt,
                            left: Box::new(read_binding(k, ty.clone(), Access::default())),
                            right: Box::new(constant(ty, 0.into())),
                            exceptions: None,
                            reason: None,
                        },
                    ),
                };
                body.push(span(Statement::While {
                    id: loop_id,
                    condition,
                    body: loop_body,
                }));
            }
            _ => {
                // Bounded count-up: k = 0; bound = x & 7; while (k < bound) { k += 1; ... }
                let k = self.fresh();
                let bound = self.fresh();
                body.push(let_local(
                    k,
                    format!("k{}", k.0),
                    ty.clone(),
                    Some(constant(ty.clone(), 0.into())),
                    None,
                    Access::default(),
                ));
                let mask = self.masked_param(7);
                body.push(let_local(
                    bound,
                    format!("b{}", bound.0),
                    ty.clone(),
                    Some(mask),
                    None,
                    Access::default(),
                ));
                let mut loop_body = vec![write_binding(
                    k,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(read_binding(k, ty.clone(), Access::default())),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )];
                self.mix_into_acc(
                    &mut loop_body,
                    read_binding(k, ty.clone(), Access::default()),
                );
                let condition = Evaluation {
                    statements: Vec::new(),
                    value: value(
                        Type::Bool,
                        ValueKind::Compare {
                            op: CompareOp::Lt,
                            left: Box::new(read_binding(k, ty.clone(), Access::default())),
                            right: Box::new(read_binding(bound, ty, Access::default())),
                            exceptions: None,
                            reason: None,
                        },
                    ),
                };
                body.push(span(Statement::While {
                    id: loop_id,
                    condition,
                    body: loop_body,
                }));
            }
        }
        self.ints.truncate(saved);
    }

    fn emit_do_while_bounded(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let loop_id = self.fresh();
        let saved = self.ints.len();
        let ty = self.ty();
        let k = self.fresh();
        let bound = self.fresh();
        body.push(let_local(
            k,
            format!("k{}", k.0),
            ty.clone(),
            Some(constant(ty.clone(), 0.into())),
            None,
            Access::default(),
        ));
        let mask = self.masked_param(7);
        body.push(let_local(
            bound,
            format!("b{}", bound.0),
            ty.clone(),
            Some(mask),
            None,
            Access::default(),
        ));
        let mut loop_body = vec![write_binding(
            k,
            ty.clone(),
            Access::default(),
            value(
                ty.clone(),
                ValueKind::Arith {
                    op: ArithOp::Add,
                    left: Box::new(read_binding(k, ty.clone(), Access::default())),
                    right: Box::new(constant(ty.clone(), 1.into())),
                    semantics: ArithSema::Integer {
                        overflow: Overflow::Wrap,
                    },
                },
            ),
        )];
        self.mix_into_acc(
            &mut loop_body,
            read_binding(k, ty.clone(), Access::default()),
        );
        if self.source.bool_with(0.35) {
            let cond = self.with_tree(|tree| tree.expr_bool(0));
            let jump = if self.source.bool_with(0.5) {
                Statement::Continue(loop_id)
            } else {
                Statement::Break(loop_id)
            };
            loop_body.push(span(Statement::If {
                init: Vec::new(),
                condition: cond,
                then_body: vec![span(jump)],
                else_body: None,
                folded: None,
            }));
        }
        if depth > 1 && self.source.bool_with(0.3) {
            self.emit_block_flatten(&mut loop_body, depth - 1);
        }
        let condition = Evaluation {
            statements: Vec::new(),
            value: value(
                Type::Bool,
                ValueKind::Compare {
                    op: CompareOp::Lt,
                    left: Box::new(read_binding(k, ty.clone(), Access::default())),
                    right: Box::new(read_binding(bound, ty, Access::default())),
                    exceptions: None,
                    reason: None,
                },
            ),
        };
        body.push(span(Statement::DoWhile {
            id: loop_id,
            body: loop_body,
            condition,
        }));
        self.ints.truncate(saved);
    }

    fn emit_nested_loops(&mut self, body: &mut Vec<Span<Statement>>) {
        let ty = self.ty();
        let outer = self.fresh();
        let inner = self.fresh();
        let i = self.fresh();
        let j = self.fresh();
        let outer_end = self.masked_param(3);
        let inner_end = self.masked_param(3);
        let pair = value(
            ty.clone(),
            ValueKind::Arith {
                op: ArithOp::Xor,
                left: Box::new(read_binding(i, ty.clone(), Access::default())),
                right: Box::new(read_binding(j, ty.clone(), Access::default())),
                semantics: ArithSema::Exact,
            },
        );
        let mut inner_body = Vec::new();
        self.mix_into_acc(&mut inner_body, pair);
        let inner_loop = span(Statement::For {
            id: inner,
            init: vec![let_local(
                j,
                format!("j{}", j.0),
                ty.clone(),
                Some(constant(ty.clone(), 0.into())),
                None,
                Access::default(),
            )],
            condition: Some(Evaluation {
                statements: Vec::new(),
                value: value(
                    Type::Bool,
                    ValueKind::Compare {
                        op: CompareOp::Lt,
                        left: Box::new(read_binding(j, ty.clone(), Access::default())),
                        right: Box::new(inner_end),
                        exceptions: None,
                        reason: None,
                    },
                ),
            }),
            increment: Some(Evaluation {
                statements: vec![write_binding(
                    j,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(read_binding(j, ty.clone(), Access::default())),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )],
                value: value(Type::Void, ValueKind::Void),
            }),
            body: inner_body,
        });
        body.push(span(Statement::For {
            id: outer,
            init: vec![let_local(
                i,
                format!("i{}", i.0),
                ty.clone(),
                Some(constant(ty.clone(), 0.into())),
                None,
                Access::default(),
            )],
            condition: Some(Evaluation {
                statements: Vec::new(),
                value: value(
                    Type::Bool,
                    ValueKind::Compare {
                        op: CompareOp::Lt,
                        left: Box::new(read_binding(i, ty.clone(), Access::default())),
                        right: Box::new(outer_end),
                        exceptions: None,
                        reason: None,
                    },
                ),
            }),
            increment: Some(Evaluation {
                statements: vec![write_binding(
                    i,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(read_binding(i, ty.clone(), Access::default())),
                            right: Box::new(constant(ty, 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                )],
                value: value(Type::Void, ValueKind::Void),
            }),
            body: vec![inner_loop],
        }));
    }

    fn int_expr(&mut self, depth: u32, ty: &Type) -> Value {
        let d = depth.saturating_sub(2).max(1);
        self.with_tree(|t| {
            let v = t.expr(d);
            if v.ty == Type::Bool {
                from_bool(v, ty.clone(), t.int_reason())
            } else {
                t.expr_cast_to(v, ty)
            }
        })
    }

    fn emit_switch(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let switch_id = self.fresh();
        let disc = self.with_tree(|t| t.read());
        let (width, signed) = ty.integer_bits().unwrap();
        let pool = &self.generator.values[&(width, signed)];
        let mut used = Vec::new();
        let mut cases = Vec::new();
        let arms = self.source.usize(2..=3);
        for _ in 0..arms {
            let start = pool[self.source.usize(0..pool.len())].clone();
            if used.contains(&start) {
                continue;
            }
            used.push(start.clone());
            let mut arm_body = Vec::new();
            let val = self.int_expr(depth, &ty);
            self.mix_into_acc(&mut arm_body, val);
            if self.source.bool_with(0.75) {
                arm_body.push(span(Statement::Break(switch_id)));
            }
            cases.push(span(Statement::Case {
                switch: switch_id,
                start: constant(ty.clone(), start),
                end: None,
                body: arm_body,
            }));
        }
        if self.source.bool_with(0.6) {
            let mut def_body = Vec::new();
            let val = self.int_expr(depth, &ty);
            self.mix_into_acc(&mut def_body, val);
            if self.source.bool_with(0.5) {
                def_body.push(span(Statement::Break(switch_id)));
            }
            cases.push(span(Statement::Default {
                switch: switch_id,
                body: def_body,
            }));
        }
        body.push(span(Statement::Switch {
            id: switch_id,
            init: Vec::new(),
            discriminant: disc,
            body: cases,
            folded: None,
        }));
    }

    fn emit_goto(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        match self.source.u8(0..=2) {
            // Forward skip over a statement into a labeled continuation.
            0 => {
                let label = self.fresh();
                let cond = self.with_tree(|t| {
                    let lhs = t.read();
                    t.compare(lhs)
                });
                let skipped = self.int_expr(depth, &ty);
                let after = self.int_expr(depth, &ty);
                body.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![span(Statement::Goto(label))],
                    else_body: None,
                    folded: None,
                }));
                self.mix_into_acc(body, skipped);
                let mut labeled = Vec::new();
                self.mix_into_acc(&mut labeled, after);
                body.push(span(Statement::Label {
                    id: label,
                    name: format!("L{}", label.0),
                    body: labeled,
                }));
            }
            // Bounded backward goto loop.
            1 => {
                let cnt = self.fresh();
                let label = self.fresh();
                let limit = self.source.u64(1..=3);
                body.push(let_local(
                    cnt,
                    format!("g{}_cnt", cnt.0),
                    ty.clone(),
                    Some(constant(ty.clone(), 0.into())),
                    None,
                    Access::default(),
                ));
                let mut loop_body = Vec::new();
                let val = self.int_expr(depth, &ty);
                self.mix_into_acc(&mut loop_body, val);
                loop_body.push(write_binding(
                    cnt,
                    ty.clone(),
                    Access::default(),
                    value(
                        ty.clone(),
                        ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(read_binding(cnt, ty.clone(), Access::default())),
                            right: Box::new(constant(ty.clone(), 1.into())),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        },
                    ),
                ));
                let cond = value(
                    Type::Bool,
                    ValueKind::Compare {
                        op: CompareOp::Lt,
                        left: Box::new(read_binding(cnt, ty.clone(), Access::default())),
                        right: Box::new(constant(ty, BigInt::from(limit))),
                        exceptions: None,
                        reason: None,
                    },
                );
                loop_body.push(span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![span(Statement::Goto(label))],
                    else_body: None,
                    folded: None,
                }));
                body.push(span(Statement::Label {
                    id: label,
                    name: format!("L{}", label.0),
                    body: loop_body,
                }));
            }
            // Jump out of a nested block/if to a label after it.
            _ => {
                let label = self.fresh();
                let cond = self.with_tree(|t| {
                    let lhs = t.read();
                    t.compare(lhs)
                });
                let v1 = self.int_expr(depth, &ty);
                let v2 = self.int_expr(depth, &ty);
                let mut inner = vec![span(Statement::If {
                    init: Vec::new(),
                    condition: cond,
                    then_body: vec![span(Statement::Goto(label))],
                    else_body: None,
                    folded: None,
                })];
                self.mix_into_acc(&mut inner, v1);
                body.push(span(Statement::Block(inner)));
                let mut labeled = Vec::new();
                self.mix_into_acc(&mut labeled, v2);
                body.push(span(Statement::Label {
                    id: label,
                    name: format!("L{}", label.0),
                    body: labeled,
                }));
            }
        }
    }

    fn emit_atomic(&mut self, body: &mut Vec<Span<Statement>>, depth: u32) {
        let ty = self.ty();
        let a = self.fresh();
        let atomic_access = Access {
            atomic: true,
            ..Access::default()
        };
        let init = self.int_expr(depth, &ty);
        body.push(let_local(
            a,
            format!("at{}", a.0),
            ty.clone(),
            Some(init),
            None,
            atomic_access,
        ));
        let orders = [
            MemoryOrder::Relaxed,
            MemoryOrder::Acquire,
            MemoryOrder::Release,
            MemoryOrder::AcqRel,
            MemoryOrder::SeqCst,
        ];
        let order = orders[self.source.usize(0..orders.len())].clone();
        let load_order = match order {
            MemoryOrder::Release => MemoryOrder::Relaxed,
            MemoryOrder::AcqRel => MemoryOrder::Acquire,
            _ => order.clone(),
        };
        let mk_place = || Place::new(ty.clone(), PlaceKind::Binding(a), atomic_access);
        match self.source.u8(0..=3) {
            0 => {
                let rhs = self.int_expr(depth, &ty);
                let store_order = match order {
                    MemoryOrder::Acquire | MemoryOrder::Consume => MemoryOrder::Relaxed,
                    MemoryOrder::AcqRel => MemoryOrder::Release,
                    _ => order,
                };
                body.push(span(Statement::Write {
                    place: mk_place(),
                    value: rhs,
                    ordering: Some(store_order.into()),
                    unsequenced: false,
                }));
            }
            1 => {
                let delta = self.int_expr(depth, &ty);
                let op = match self.source.u8(0..=2) {
                    0 => ArithOp::Add,
                    1 => ArithOp::Xor,
                    _ => ArithOp::Or,
                };
                let semantics = if matches!(op, ArithOp::Add) {
                    ArithSema::Integer {
                        overflow: Overflow::Wrap,
                    }
                } else {
                    ArithSema::Exact
                };
                let update = value(
                    ty.clone(),
                    ValueKind::Update {
                        place: mk_place(),
                        computation: Box::new(value(
                            ty.clone(),
                            ValueKind::Arith {
                                op,
                                left: Box::new(value(ty.clone(), ValueKind::OldValue)),
                                right: Box::new(delta),
                                semantics,
                            },
                        )),
                        postfix: self.source.bool_with(0.5),
                        ordering: Some(order.into()),
                    },
                );
                self.mix_into_acc(body, update);
            }
            2 => {
                let exp = self.int_expr(depth, &ty);
                let des = self.int_expr(depth, &ty);
                let old = value(
                    ty.clone(),
                    ValueKind::CompareExchange {
                        place: mk_place(),
                        expected: Box::new(exp),
                        desired: Box::new(des),
                        success: order,
                        failure: MemoryOrder::Relaxed,
                        sync_scope: SyncScope::System,
                        weak: if self.source.bool_with(0.5) {
                            Weakness::Weak
                        } else {
                            Weakness::Strong
                        },
                        form: CompareExchangeForm::Old,
                    },
                );
                self.mix_into_acc(body, old);
            }
            _ => {
                body.push(span(Statement::Fence {
                    ordering: order.into(),
                    scope: if self.source.bool_with(0.5) {
                        FenceScope::Thread
                    } else {
                        FenceScope::Signal
                    },
                }));
            }
        }
        let read = value(
            ty.clone(),
            ValueKind::Read {
                place: mk_place(),
                ordering: Some(load_order.into()),
            },
        );
        self.mix_into_acc(body, read);
    }

    fn build_control_flow(&mut self, depth: u32) -> Vec<Span<Statement>> {
        let mut body = Vec::new();
        let ty = self.ty();
        let acc = self.fresh();
        body.push(let_local(
            acc,
            "acc".into(),
            ty.clone(),
            Some(read_binding(
                self.params[0].value.id,
                ty.clone(),
                Access::default(),
            )),
            None,
            Access::default(),
        ));
        self.acc = Some(acc);
        let count = 2 + self.source.usize(0..=depth as usize);
        for _ in 0..count {
            match self.source.u8(0..=11) {
                0 => self.emit_do_while_zero(&mut body, depth),
                1 => self.emit_block_flatten(&mut body, depth),
                2 => self.emit_labeled_block(&mut body, depth),
                3 => self.emit_counted_for(&mut body, depth, None),
                4 => self.emit_while_loop(&mut body, depth),
                5 => self.emit_do_while_bounded(&mut body, depth),
                6 => self.emit_nested_loops(&mut body),
                7 => self.emit_switch(&mut body, depth),
                8 => self.emit_goto(&mut body, depth),
                9 => self.emit_atomic(&mut body, depth),
                10 => match self.source.u8(0..=2) {
                    0 => self.emit_inline_temp(&mut body, depth),
                    1 => self.emit_temp_copy(&mut body),
                    _ => self.emit_dead_temp(&mut body, depth),
                },
                _ => match self.source.u8(0..=2) {
                    0 => self.emit_decl_init(&mut body, depth),
                    1 => self.emit_truth_local(&mut body, depth),
                    _ => self.emit_bool_temp_branch(&mut body),
                },
            }
        }
        body.push(span(Statement::Return(Some(read_binding(
            acc,
            ty,
            Access::default(),
        )))));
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
        match self.source.u8(0..=9) {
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
        match self.source.u8(0..=7) {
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
                let (then_value, else_value) = match self.source.u8(0..=3) {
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
        match self.source.u8(0..=9) {
            0..=2 => {
                let inner = self.expr_int(depth - 1);
                self.expr_cast(inner)
            }
            3..=5 => {
                let cond = self.expr_bool(depth - 1);
                let ty = self.params[0].ty.clone();
                if self.source.bool_with(0.65) {
                    let (then_value, else_value) = match self.source.u8(0..=3) {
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

#[derive(serde::Serialize)]
struct Hit {
    family: &'static str,
    operation: String,
    input: String,
    output: String,
    first_seed: u64,
    nodes: u64,
}

#[derive(Default)]
struct Coverage {
    seed: u64,
    hits: BTreeMap<(&'static str, u8, Integer, Integer), Hit>,
}

impl ReadVisitor for Coverage {
    fn value(&mut self, v: &Value) {
        let mut record = |family, op, input: &Type, name: std::fmt::Arguments<'_>| {
            let input = input.integer_bits().unwrap();
            let output = v.ty.integer_bits().unwrap();
            self.hits
                .entry((family, op, input, output))
                .or_insert_with(|| Hit {
                    family,
                    operation: name.to_string(),
                    input: int_name(input),
                    output: int_name(output),
                    first_seed: self.seed,
                    nodes: 0,
                })
                .nodes += 1;
        };
        match &v.node.value {
            ValueKind::Arith { op, left, .. } => {
                record("arith", *op as u8, &left.ty, format_args!("{op:?}"))
            }
            ValueKind::Compare { op, left, .. } => {
                record("compare", *op as u8, &left.ty, format_args!("{op:?}"))
            }
            ValueKind::Convert { kind, operand, .. } => record(
                "convert",
                *kind as u8,
                &operand.ty,
                format_args!("{kind:?}"),
            ),
            ValueKind::Conditional { condition, .. } => {
                record("conditional", 0, &condition.ty, format_args!("Conditional"))
            }
            ValueKind::Unary { op, operand, .. } => {
                record("unary", *op as u8, &operand.ty, format_args!("{op:?}"))
            }
            ValueKind::Logical { op, left, .. } => {
                record("logical", *op as u8, &left.ty, format_args!("{op:?}"))
            }
            _ => (),
        }
    }
}

pub fn run(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut seed = 0u64;
    let mut cases = None;
    let mut depth = 5;
    let mut dump = false;
    let mut json = false;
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
            "--coverage-json" => json = true,
            _ => return Err(format!("unknown fuzz-ir option {flag}")),
        }
    }
    if dump && json {
        return Err("--dump and --coverage-json both require stdout".into());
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
                "{reason}\nreplay with slate-fuzz fuzz-ir --seed {current} --depth {depth}{mode_flag} --dump"
            )
        };
        if dump {
            println!("{}", module.display(false));
        }
        slate_fuzz::validate(&module)
            .map_err(|e| failure(format!("valid={offset} rejected=1 invalid IR: {e}")))?;
        coverage.seed = current;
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
                    Ok(v) => v.to_string(),
                    Err(stop) => stop.to_string(),
                }
            );
        }
        match outcome {
            Ok(ReturnVal::Scalar(_)) => returns += 1,
            Err(Stop::Ub { .. }) => ub += 1,
            Err(Stop::Trap { .. }) => traps += 1,
            other => return Err(failure(format!("unexpected outcome: {other:?}"))),
        }
    }
    if json {
        println!(
            "{}",
            serde_json::json!({
                "seed": seed, "mode": mode.name(), "depth": depth, "valid": cases,
                "returns": returns, "ub": ub, "traps": traps,
                "coverage": coverage.hits.into_values().collect::<Vec<_>>(),
            })
        );
    } else if !dump {
        let rate = cases as f64 / start.elapsed().as_secs_f64();
        println!(
            "seed={seed} valid={cases} rejected=0 returns={returns} ub={ub} traps={traps} combinations={} modules/s={rate:.0}",
            coverage.hits.len()
        );
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn windows_integer_layouts() {
        for (arch, pointer) in [("i686", 32), ("x86_64", 64), ("aarch64", 64)] {
            let target = TargetInfo::for_triple(&format!("{arch}-pc-windows-msvc")).unwrap();
            let generator = Generator::for_target(target);
            for mode in [
                Mode::Expr,
                Mode::Expressions,
                Mode::Locals,
                Mode::ControlFlow,
            ] {
                let (module, _) = generator.generate_mode(mode, 200, 4);
                let t = module.target;
                assert_eq!(
                    (
                        t.int_width,
                        t.long_width,
                        t.long_long_width,
                        t.pointer_width
                    ),
                    (32, 32, 64, pointer),
                    "{arch} {}",
                    mode.name()
                );
            }
        }
    }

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
    fn cast_mode_covers_requested_types_and_records_first_seed() {
        let generator = Generator::new();
        for (name, op, input, output) in [
            ("cast-i64-i8", "Truncate", "i64", "i8"),
            ("cast-u8-u32", "Widen", "u8", "u32"),
            ("cast-i16-u16", "Reinterpret", "i16", "u16"),
        ] {
            let mode = Mode::parse(name).unwrap();
            assert_eq!(mode.name(), name);
            let mut coverage = Coverage::default();
            for seed in 27..43 {
                let (module, _) = generator.generate_mode(mode, seed, 4);
                slate_fuzz::validate(&module).unwrap();
                coverage.seed = seed;
                walk_module_ref(&module, &mut coverage);
            }
            let hit = coverage
                .hits
                .values()
                .find(|h| h.operation == op && h.input == input && h.output == output)
                .unwrap();
            assert_eq!(hit.first_seed, 27);
            assert!(hit.nodes >= 16);
        }
        for bad in ["cast-i8-i8", "cast-i7-u32", "cast-i64"] {
            assert!(Mode::parse(bad).is_err());
        }
    }

    #[test]
    fn generated_cases_replay() {
        let generator = Generator::new();
        for seed in 0..512 {
            let depth = 1 + (seed % 5) as u32;
            let (module, args) = generator.generate(seed, depth);
            slate_fuzz::validate(&module).unwrap();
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
            slate_fuzz::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(ReturnVal::Scalar(v)) => v.to_string(),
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
            let (module, args) = generator.generate_mode(Mode::Expressions, seed, depth);
            slate_fuzz::validate(&module).unwrap();
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate_mode(Mode::Expressions, seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_fuzz::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(ReturnVal::Scalar(v)) => v.to_string(),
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
            slate_fuzz::validate(&module).unwrap();
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate_locals(seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_fuzz::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(ReturnVal::Scalar(v)) => v.to_string(),
                Err(stop @ (Stop::Trap { .. } | Stop::Ub { .. })) => stop.to_string(),
                other => panic!("seed {seed}: {other:?}"),
            };
            assert_eq!(evaluate(&module), evaluate(&parsed), "seed {seed}");
        }
    }

    struct CheckAtomicOrders(u64);

    impl ReadVisitor for CheckAtomicOrders {
        fn value(&mut self, value: &Value) {
            if let ValueKind::Read {
                ordering: Some(atomic),
                ..
            } = &value.node.value
            {
                assert!(
                    matches!(
                        atomic.order,
                        MemoryOrder::Relaxed
                            | MemoryOrder::Consume
                            | MemoryOrder::Acquire
                            | MemoryOrder::SeqCst
                    ),
                    "seed {}: invalid load order {:?}",
                    self.0,
                    atomic.order
                );
            }
        }

        fn statement(&mut self, statement: &Statement) {
            if let Statement::Write {
                ordering: Some(atomic),
                ..
            } = statement
            {
                assert!(
                    matches!(
                        atomic.order,
                        MemoryOrder::Relaxed | MemoryOrder::Release | MemoryOrder::SeqCst
                    ),
                    "seed {}: invalid store order {:?}",
                    self.0,
                    atomic.order
                );
            }
        }
    }

    #[test]
    fn control_flow_cases_replay() {
        let generator = Generator::new();
        for seed in 0..256 {
            let depth = 1 + (seed % 5) as u32;
            let (module, args) = generator.generate_control_flow(seed, depth);
            slate_fuzz::validate(&module).unwrap();
            walk_module_ref(&module, &mut CheckAtomicOrders(seed));
            let text = module.display(false).to_string();
            let (again, inputs) = generator.generate_control_flow(seed, depth);
            assert_eq!(text, again.display(false).to_string());
            assert_eq!(args, inputs);
            let parsed = slate_ir::parse::parse_module(&text)
                .unwrap_or_else(|e| panic!("seed {seed}: {e}\n{text}"));
            slate_fuzz::validate(&parsed).unwrap();
            let evaluate = |m: &Module| match Interpreter::new(m).run(
                &m.functions[0],
                args.iter().cloned().map(Scalar::Int).collect(),
            ) {
                Ok(ReturnVal::Scalar(v)) => v.to_string(),
                Err(stop @ (Stop::Trap { .. } | Stop::Ub { .. })) => stop.to_string(),
                other => panic!("seed {seed}: {other:?}"),
            };
            assert_eq!(evaluate(&module), evaluate(&parsed), "seed {seed}");
        }
    }
}
