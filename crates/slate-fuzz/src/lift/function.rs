use super::Lift;
use super::c::{BinaryOp, CType, Declaration, Designator, Expr, Signature, Stmt, UnaryOp};
use super::constant::global_name;
use super::types::{Types, int_ctype, ir_int, literal, uint64};
use crate::interp::{Int, IntType, ScalarType};
use num_bigint::BigInt;
use slate_ir::{
    AggregateTarget, BindingId, Callee, Evaluation, Function, Global, Number, Parameters, Place,
    PlaceKind, Statement, StorageDuration, Type, TypeDefinitionKind, Value, ValueKind, ast::Span,
};
use std::collections::{HashMap, HashSet};

pub struct Lowerer<'m> {
    pub types: Types<'m>,
    pub functions: &'m HashMap<BindingId, &'m Function>,
    pub globals: &'m HashMap<BindingId, &'m Global>,
    pub used: HashSet<BindingId>,
    pub callees: HashSet<BindingId>,
    pub label_values: bool,
    names: HashMap<BindingId, String>,
    out: Vec<Stmt>,
    temps: u32,
    pub(super) old: Vec<Expr>,
    loops: Vec<BindingId>,
    targets: Vec<BindingId>,
    switches: Vec<BindingId>,
    evaluation_depth: usize,
}

impl<'m> Lowerer<'m> {
    pub fn new(
        module: &'m slate_ir::Module,
        functions: &'m HashMap<BindingId, &'m Function>,
        globals: &'m HashMap<BindingId, &'m Global>,
    ) -> Self {
        Lowerer {
            types: Types::new(module),
            functions,
            globals,
            used: HashSet::new(),
            callees: HashSet::new(),
            label_values: false,
            names: HashMap::new(),
            out: Vec::new(),
            temps: 0,
            old: Vec::new(),
            loops: Vec::new(),
            targets: Vec::new(),
            switches: Vec::new(),
            evaluation_depth: 0,
        }
    }

    pub fn module(&self) -> &'m slate_ir::Module {
        self.types.module
    }

    pub fn emit(&mut self, stmt: Stmt) {
        self.out.push(stmt);
    }

    pub fn nested<T>(&mut self, f: impl FnOnce(&mut Self) -> Lift<T>) -> Lift<(Vec<Stmt>, T)> {
        let outer = std::mem::take(&mut self.out);
        let result = f(self);
        let inner = std::mem::replace(&mut self.out, outer);
        Ok((inner, result?))
    }

    pub fn fresh(&mut self) -> String {
        self.temps += 1;
        format!("t{}", self.temps)
    }

    pub fn declare(&mut self, ty: CType) -> Expr {
        let name = self.fresh();
        self.emit(Stmt::Declare(Declaration::local(ty, name.clone(), None)));
        Expr::Name(name)
    }

    pub fn temp(&mut self, ty: CType, init: Expr) -> Expr {
        let name = self.fresh();
        self.emit(Stmt::Declare(Declaration::local(
            ty,
            name.clone(),
            Some(init),
        )));
        Expr::Name(name)
    }

    pub fn int_temp(&mut self, t: IntType, init: Expr) -> Lift<Expr> {
        Ok(self.temp(int_ctype(t)?, init))
    }

    pub fn scalar_temp(&mut self, t: ScalarType, init: Expr) -> Lift<Expr> {
        Ok(self.temp(super::types::scalar_ctype(t)?, init))
    }

    pub fn value_temp(&mut self, ty: &Type, init: Expr) -> Lift<Expr> {
        let ty = self.types.value_type(ty)?;
        Ok(self.temp(ty, init))
    }

    pub fn guard(&mut self, condition: Expr, action: &str) {
        self.emit(Stmt::If(
            condition,
            vec![Stmt::call(action, Vec::new())],
            None,
        ));
    }

    fn bind(&mut self, id: BindingId, name: Option<&str>) -> String {
        let name = match name {
            Some(name) if !name.is_empty() => format!("{name}_{}", id.0),
            _ => format!("v_{}", id.0),
        };
        self.names.insert(id, name.clone());
        name
    }

    pub fn global(&mut self, id: BindingId) -> Option<Expr> {
        let global = self.globals.get(&id)?;
        self.used.insert(id);
        Some(Expr::name(global_name(global)))
    }

    pub fn place(&mut self, place: &'m Place) -> Lift<Expr> {
        if place.access.atomic {
            return Err("atomic place".to_owned());
        }
        match &place.kind {
            PlaceKind::Binding(id) => match self.names.get(id) {
                Some(name) => Ok(Expr::name(name)),
                None => self
                    .global(*id)
                    .ok_or_else(|| format!("non-local %{}", id.0)),
            },
            PlaceKind::Deref(pointer) => Ok(self.int(pointer)?.unary(UnaryOp::Deref)),
            PlaceKind::Field { base, index, .. } => {
                let name = self.types.field_name(&base.ty, *index)?;
                Ok(self.place(base)?.member(name))
            }
            PlaceKind::Index { base, index } => {
                let base = self.int(base)?;
                Ok(base.index(self.int(index)?))
            }
            PlaceKind::CompoundLiteral {
                object,
                storage: StorageDuration::Automatic,
                alignment,
                initializer,
            } => {
                self.local(*object, None, &place.ty, *alignment, Some(initializer))?;
                Ok(Expr::name(&self.names[object]))
            }
            PlaceKind::Temporary {
                object,
                initializer,
            } => {
                self.local(*object, None, &place.ty, None, Some(initializer))?;
                Ok(Expr::name(&self.names[object]))
            }
            PlaceKind::CompoundLiteral { .. } => Err("static compound literal".to_owned()),
            PlaceKind::ComplexPart { .. } => Err("complex part".to_owned()),
            PlaceKind::Lane { .. } | PlaceKind::Swizzle { .. } => Err("vector lane".to_owned()),
        }
    }

    pub fn function(&mut self, function: &'m Function) -> Lift<(Signature, Vec<Stmt>)> {
        if function.name == "main" {
            return Err("named main".to_owned());
        }
        let Some(body) = &function.body else {
            return Err("no body".to_owned());
        };
        let Parameters::Prototype {
            fixed,
            variadic: false,
        } = &function.parameters
        else {
            return Err("unprototyped or variadic".to_owned());
        };
        let mut parameters = Vec::new();
        for parameter in fixed {
            let name = self.bind(parameter.value.id, parameter.name.as_deref());
            parameters.push((self.types.value_type(&parameter.ty)?, name));
        }
        let returns = function.return_type.as_ref().unwrap_or(&Type::Void);
        if matches!(returns, Type::Array { .. } | Type::Function { .. }) {
            return Err(format!("{returns} return"));
        }
        let signature = Signature {
            is_static: false,
            returns: self.types.c_type(returns)?,
            name: function.name.clone(),
            parameters,
        };
        let (body, ()) = self.nested(|s| s.block(body))?;
        Ok((signature, body))
    }

    pub fn block(&mut self, statements: &'m [Span<Statement>]) -> Lift<()> {
        statements
            .iter()
            .try_for_each(|statement| self.statement(statement))
    }

    fn braced(&mut self, statements: &'m [Span<Statement>]) -> Lift<()> {
        let (body, ()) = self.nested(|s| s.block(statements))?;
        self.emit(Stmt::Block(body));
        Ok(())
    }

    fn evaluation(&mut self, evaluation: &'m Evaluation) -> Lift<Expr> {
        self.evaluation_depth += 1;
        let result = self.nested(|s| {
            s.block(&evaluation.statements)?;
            s.value(&evaluation.value)
        });
        self.evaluation_depth -= 1;
        let (body, value) = result?;
        let value = value.unwrap_or_else(|| Expr::literal("0").cast(CType::Void));
        Ok(Expr::StatementExpression(body, Box::new(value)))
    }

    fn jump(&mut self, id: BindingId, keyword: &str) -> Lift<()> {
        if keyword == "continue" && !self.loops.contains(&id) {
            return Err("continue target is not an enclosing loop".to_owned());
        }
        if !self.targets.contains(&id) {
            return Err(format!("{keyword} target is not enclosing"));
        }
        let innermost = self.loops.last() == Some(&id)
            && (keyword == "continue" || self.targets.last() == Some(&id));
        self.emit(match (innermost, keyword) {
            (true, "continue") => Stmt::Continue,
            (true, _) => Stmt::Break,
            (false, _) => Stmt::Goto(format!("slate_lift_{keyword}_{}", id.0)),
        });
        Ok(())
    }

    fn looped(&mut self, id: BindingId, body: &'m [Span<Statement>]) -> Lift<Vec<Stmt>> {
        self.loops.push(id);
        self.targets.push(id);
        let result = self.nested(|s| {
            let result = s.block(body);
            s.emit(Stmt::Label(format!("slate_lift_continue_{}", id.0)));
            result
        });
        self.targets.pop();
        self.loops.pop();
        Ok(result?.0)
    }

    fn break_label(&mut self, id: BindingId) {
        self.emit(Stmt::Label(format!("slate_lift_break_{}", id.0)));
    }

    fn statement(&mut self, statement: &'m Statement) -> Lift<()> {
        match statement {
            Statement::Comment(_) | Statement::Null => Ok(()),
            Statement::Temporary {
                id,
                ty: t,
                initializer,
                ..
            } => self.local(*id, None, t, None, initializer.as_ref()),
            Statement::Let(variable) => {
                if variable.storage != StorageDuration::Automatic || variable.auto_init.is_some() {
                    return Err(format!("non-automatic local {}", variable.name));
                }
                if variable.cleanup.is_some() {
                    return Err(format!("cleanup of {}", variable.name));
                }
                self.local(
                    variable.id,
                    Some(&variable.name),
                    &variable.ty,
                    variable.alignment,
                    variable.initializer.as_ref(),
                )
            }
            Statement::Write {
                place,
                value,
                ordering: None,
                ..
            } => {
                let value = self.int(value)?;
                let place = self.place(place)?;
                self.emit(Stmt::assign(place, value));
                Ok(())
            }
            Statement::Expression(Value {
                node:
                    Span {
                        value:
                            ValueKind::Call {
                                callee: Callee::Direct(id),
                                arguments,
                                ..
                            },
                        ..
                    },
                ..
            }) => {
                let call = self.call(*id, arguments)?;
                self.emit(Stmt::Expr(call));
                Ok(())
            }
            Statement::Expression(value) => self.value(value).map(|_| ()),
            Statement::Return(value) => {
                let value = value.as_ref().map(|value| self.int(value)).transpose()?;
                self.emit(Stmt::Return(value));
                Ok(())
            }
            Statement::Block(body) | Statement::MacroExpansion { body, .. } => self.braced(body),
            Statement::If {
                init,
                condition,
                then_body,
                else_body,
                ..
            } => {
                let (body, ()) = self.nested(|s| {
                    s.block(init)?;
                    let condition = s.int(condition)?;
                    let (then, ()) = s.nested(|s| s.block(then_body))?;
                    let otherwise = else_body
                        .as_ref()
                        .map(|body| s.nested(|s| s.block(body)).map(|(body, ())| body))
                        .transpose()?;
                    s.emit(Stmt::If(condition, then, otherwise));
                    Ok(())
                })?;
                self.emit(Stmt::Block(body));
                Ok(())
            }
            Statement::While {
                id,
                condition,
                body,
            } => {
                let condition = self.evaluation(condition)?;
                let body = self.looped(*id, body)?;
                self.emit(Stmt::While(condition, body));
                self.break_label(*id);
                Ok(())
            }
            Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                let body = self.looped(*id, body)?;
                let condition = self.evaluation(condition)?;
                self.emit(Stmt::DoWhile(body, condition));
                self.break_label(*id);
                Ok(())
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                let (block, ()) = self.nested(|s| {
                    s.block(init)?;
                    let condition = condition
                        .as_ref()
                        .map(|condition| s.evaluation(condition))
                        .transpose()?;
                    let increment = increment
                        .as_ref()
                        .map(|increment| s.evaluation(increment))
                        .transpose()?;
                    let body = s.looped(*id, body)?;
                    s.emit(Stmt::For(None, condition, increment, body));
                    s.break_label(*id);
                    Ok(())
                })?;
                self.emit(Stmt::Block(block));
                Ok(())
            }
            Statement::Break(id) => self.jump(*id, "break"),
            Statement::Continue(id) => self.jump(*id, "continue"),
            Statement::LabeledBlock { id, body } => {
                self.targets.push(*id);
                let result = self.braced(body);
                self.targets.pop();
                result?;
                self.break_label(*id);
                Ok(())
            }
            Statement::Write { .. } => Err("atomic write".to_owned()),
            Statement::Fence { .. } => Err("fence".to_owned()),
            Statement::Assert { .. } => Err("assert".to_owned()),
            Statement::Switch {
                id,
                init,
                discriminant,
                body,
                ..
            } => {
                let (block, ()) = self.nested(|s| {
                    s.block(init)?;
                    let discriminant = s.int(discriminant)?;
                    s.targets.push(*id);
                    s.switches.push(*id);
                    let body = s.nested(|s| s.block(body));
                    s.switches.pop();
                    s.targets.pop();
                    s.emit(Stmt::Switch(discriminant, body?.0));
                    s.break_label(*id);
                    Ok(())
                })?;
                self.emit(Stmt::Block(block));
                Ok(())
            }
            Statement::Case {
                switch,
                start,
                end,
                body,
            } => {
                if self.switches.last() != Some(switch) {
                    return Err("case target is not the innermost switch".to_owned());
                }
                let start = self.case_constant(start)?;
                let end = end
                    .as_ref()
                    .map(|end| self.case_constant(end))
                    .transpose()?;
                self.emit(Stmt::Case(start, end));
                self.block(body)
            }
            Statement::Default { switch, body } => {
                if self.switches.last() != Some(switch) {
                    return Err("default target is not the innermost switch".to_owned());
                }
                self.emit(Stmt::Default);
                self.block(body)
            }
            Statement::Goto(id) => {
                self.emit(Stmt::Goto(format!("slate_lift_label_{}", id.0)));
                Ok(())
            }
            Statement::ComputedGoto(value) => {
                let address = self.int(value)?;
                self.label_values = true;
                self.emit(Stmt::ComputedGoto(address));
                Ok(())
            }
            Statement::Label { id, body, .. } => {
                if self.evaluation_depth > 0 {
                    return Err("label inside loop evaluation".to_owned());
                }
                self.emit(Stmt::Label(format!("slate_lift_label_{}", id.0)));
                self.block(body)
            }
            Statement::Asm(_) => Err("asm".to_owned()),
            Statement::SehTry { .. } | Statement::SehLeave(_) => Err("seh".to_owned()),
            Statement::Defer(_) => Err("defer".to_owned()),
            Statement::OmpParallel(_) | Statement::OmpFor(_) => Err("openmp".to_owned()),
            Statement::NestedFunction(_) => Err("nested function".to_owned()),
        }
    }

    fn local(
        &mut self,
        id: BindingId,
        name: Option<&str>,
        t: &Type,
        alignment: Option<u64>,
        initializer: Option<&'m Value>,
    ) -> Lift<()> {
        let declare = |s: &mut Self, name: String, init: Option<Expr>| -> Lift<()> {
            let ty = s.types.c_type(t)?;
            s.emit(Stmt::Declare(Declaration {
                align: alignment,
                ..Declaration::local(ty, name, init)
            }));
            Ok(())
        };
        if let Some(
            aggregate @ Value {
                node:
                    Span {
                        value: kind @ (ValueKind::Aggregate { .. } | ValueKind::CodeUnits(_)),
                        ..
                    },
                ..
            },
        ) = initializer
        {
            let zero_fill = matches!(
                kind,
                ValueKind::Aggregate {
                    zero_fill: true,
                    ..
                }
            );
            let name = self.bind(id, name);
            declare(
                self,
                name.clone(),
                zero_fill.then(|| Expr::InitList(Vec::new())),
            )?;
            return self.initialize(Expr::Name(name), aggregate, zero_fill);
        }
        let value = initializer.map(|value| self.int(value)).transpose()?;
        let name = self.bind(id, name);
        declare(self, name, value)
    }

    fn counted(
        &mut self,
        start: u64,
        condition: impl FnOnce(Expr) -> Expr,
        body: impl FnOnce(&mut Self, Expr) -> Lift<()>,
    ) -> Lift<()> {
        let name = self.fresh();
        let index = Expr::name(&name);
        let (body, ()) = self.nested(|s| body(s, index.clone()))?;
        self.emit(Stmt::For(
            Some(Box::new(Stmt::Declare(Declaration::local(
                uint64(),
                name,
                Some(Expr::literal(start.to_string())),
            )))),
            Some(condition(index.clone())),
            Some(
                index
                    .clone()
                    .assign(index.clone().binary(BinaryOp::Add, Expr::literal("1"))),
            ),
            body,
        ));
        Ok(())
    }

    pub fn initialize(&mut self, target: Expr, value: &'m Value, zeroed: bool) -> Lift<()> {
        if let ValueKind::CodeUnits(units) = &value.node.value {
            for (index, unit) in units.iter().enumerate() {
                let element = target.clone().index(Expr::literal(index.to_string()));
                self.emit(Stmt::assign(element, Expr::literal(unit.to_string())));
            }
            return Ok(());
        }
        let ValueKind::Aggregate { members, zero_fill } = &value.node.value else {
            let value = self.int(value)?;
            self.emit(Stmt::assign(target, value));
            return Ok(());
        };
        if *zero_fill && !zeroed {
            self.zero(target.clone(), &value.ty)?;
        }
        let zeroed = zeroed || *zero_fill;
        for member in members {
            match member.target {
                AggregateTarget::Field(index) => {
                    let name = self.types.field_name(&value.ty, index)?;
                    self.initialize(target.clone().member(name), &member.value, zeroed)?;
                }
                AggregateTarget::Index(index) => {
                    let element = target.clone().index(Expr::literal(index.to_string()));
                    self.initialize(element, &member.value, zeroed)?;
                }
                AggregateTarget::Range { start, end } => {
                    let once = match &member.value.node.value {
                        ValueKind::Aggregate { .. } => None,
                        _ => Some(self.int(&member.value)?),
                    };
                    let bound =
                        |index: Expr| index.binary(BinaryOp::Le, Expr::literal(end.to_string()));
                    self.counted(start, bound, |s, index| {
                        let element = target.clone().index(index);
                        match once {
                            Some(value) => {
                                s.emit(Stmt::assign(element, value));
                                Ok(())
                            }
                            None => s.initialize(element, &member.value, zeroed),
                        }
                    })?;
                }
            }
        }
        Ok(())
    }

    fn zero(&mut self, target: Expr, t: &Type) -> Lift<()> {
        match t {
            Type::Defined(id) => {
                let kind = &super::types::definition(self.module(), *id)?.kind;
                if let TypeDefinitionKind::Alias(aliased) = kind {
                    return self.zero(target, aliased);
                }
                if let TypeDefinitionKind::Record { .. } = kind {
                    let ty = self.types.c_type(t)?;
                    let zero = self.temp(ty, Expr::InitList(Vec::new()));
                    self.emit(Stmt::assign(target, zero));
                    return Ok(());
                }
                self.emit(Stmt::assign(target, Expr::literal("0")));
            }
            Type::Array {
                element,
                length: Some(length),
            } => {
                let bound =
                    |index: Expr| index.binary(BinaryOp::Lt, Expr::literal(length.to_string()));
                self.counted(0, bound, |s, index| s.zero(target.index(index), element))?;
            }
            Type::Array { .. } | Type::VariableArray { .. } => {
                return Err("zero fill of an unsized array".to_owned());
            }
            _ => self.emit(Stmt::assign(target, Expr::literal("0"))),
        }
        Ok(())
    }

    fn case_constant(&self, value: &Value) -> Lift<Expr> {
        let ValueKind::Constant(number) = &value.node.value else {
            return Err("nonconstant case bound".to_owned());
        };
        let integer = match number {
            Number::Bool(value) => BigInt::from(*value as u8),
            Number::Integer(value) => BigInt::from(value.clone()),
            Number::SignedInteger(value) => value.clone(),
            _ => return Err("noninteger case bound".to_owned()),
        };
        literal(&Int::new(integer, ir_int(self.module(), &value.ty)?))
    }

    pub fn call(&mut self, id: BindingId, arguments: &'m [Value]) -> Lift<Expr> {
        let Some(function) = self.functions.get(&id) else {
            return Err(format!("call to non-function %{}", id.0));
        };
        self.callees.insert(id);
        let arguments = arguments
            .iter()
            .map(|argument| self.int(argument))
            .collect::<Lift<Vec<_>>>()?;
        Ok(Expr::call(&function.name, arguments))
    }

    pub fn designator(&self, ty: &Type, target: AggregateTarget) -> Lift<Designator> {
        Ok(match target {
            AggregateTarget::Field(index) => Designator::Field(self.types.field_name(ty, index)?),
            AggregateTarget::Index(index) => Designator::Index(index),
            AggregateTarget::Range { start, end } => Designator::Range(start, end),
        })
    }
}
