use super::Lift;
use super::c::{BinaryOp, CType, Expr, Stmt, UnaryOp};
use super::function::Lowerer;
use super::types::{
    float_bits, float_ctype, float_type_of, int_ctype, ir_int, ir_scalar, literal, scalar_ctype,
    uintptr,
};
use crate::interp::{Int, ScalarType};
use num_bigint::BigInt;
use slate_ir::{
    ArithOp, ArithSema, Callee, CompareOp, ConversionKind, FloatClassTest, LogicalOp, Number,
    Overflow, Place, PlaceKind, Type, UnaryArithOp, Value, ValueKind,
};

pub fn compare_op(op: CompareOp) -> BinaryOp {
    match op {
        CompareOp::Eq => BinaryOp::Eq,
        CompareOp::Ne => BinaryOp::Ne,
        CompareOp::Lt => BinaryOp::Lt,
        CompareOp::Le => BinaryOp::Le,
        CompareOp::Gt => BinaryOp::Gt,
        CompareOp::Ge => BinaryOp::Ge,
    }
}

impl<'m> Lowerer<'m> {
    pub fn int(&mut self, value: &'m Value) -> Lift<Expr> {
        self.value(value)?
            .ok_or_else(|| "void value used".to_owned())
    }

    pub fn number(&self, value: &Value, number: &Number) -> Lift<Expr> {
        let module = self.module();
        let exact = match number {
            Number::FloatBits(bits) => {
                return float_bits(float_type_of(module, &value.ty)?, *bits);
            }
            Number::DecimalFloat(_) => return Err("decimal float constant".to_owned()),
            Number::Bool(flag) => BigInt::from(*flag as u8),
            Number::Integer(magnitude) => BigInt::from(magnitude.clone()),
            Number::SignedInteger(signed) => signed.clone(),
        };
        literal(&Int::new(exact, ir_int(module, &value.ty)?))
    }

    fn branch(&mut self, result: &Expr, value: &'m Value) -> Lift<Vec<Stmt>> {
        let (body, ()) = self.nested(|s| {
            let value = s.int(value)?;
            s.emit(Stmt::assign(result.clone(), value));
            Ok(())
        })?;
        Ok(body)
    }

    pub fn value(&mut self, value: &'m Value) -> Lift<Option<Expr>> {
        let module = self.module();
        let t = || ir_int(module, &value.ty);
        let st = || ir_scalar(module, &value.ty);
        Ok(Some(match &value.node.value {
            ValueKind::Constant(number) => self.number(value, number)?,
            ValueKind::Copy { operand, .. } => return self.value(operand),
            ValueKind::Void => return Ok(None),
            ValueKind::Read {
                place,
                ordering: None,
            } => {
                let place = self.place(place)?;
                self.value_temp(&value.ty, place)?
            }
            ValueKind::Store {
                place,
                value: stored,
                ordering: None,
            } => {
                let stored = self.int(stored)?;
                let place = self.place(place)?;
                self.emit(Stmt::assign(place, stored.clone()));
                stored
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: None,
            } => {
                let place = self.place(place)?;
                let old = self.value_temp(&value.ty, place.clone())?;
                self.old.push(old.clone());
                let new = self.int(computation);
                self.old.pop();
                let new = new?;
                self.emit(Stmt::assign(place, new.clone()));
                if *postfix { old } else { new }
            }
            ValueKind::OldValue => self
                .old
                .last()
                .cloned()
                .ok_or_else(|| "old value outside an update".to_owned())?,
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let ty = self.types.value_type(&value.ty)?;
                let result = self.declare(ty);
                let condition = self.int(condition)?;
                let then = self.branch(&result, then_value)?;
                let otherwise = self.branch(&result, else_value)?;
                self.emit(Stmt::If(condition, then, Some(otherwise)));
                result
            }
            ValueKind::Logical { op, left, right } => {
                let result = self.declare(int_ctype(t()?)?);
                let left = self.int(left)?;
                let (taken, short) = match op {
                    LogicalOp::And => (left, "0"),
                    LogicalOp::Or => (left.unary(UnaryOp::Not), "1"),
                };
                let (then, ()) = self.nested(|s| {
                    let right = s.int(right)?;
                    let truth = right.binary(BinaryOp::Ne, Expr::literal("0"));
                    s.emit(Stmt::assign(result.clone(), truth));
                    Ok(())
                })?;
                let otherwise = vec![Stmt::assign(result.clone(), Expr::literal(short))];
                self.emit(Stmt::If(taken, then, Some(otherwise)));
                result
            }
            ValueKind::Sequence { left, right } => {
                self.value(left)?;
                return self.value(right);
            }
            ValueKind::StatementExpression(evaluation) => {
                let result = match &evaluation.value.ty {
                    Type::Void => None,
                    _ => Some(self.declare(scalar_ctype(st()?)?)),
                };
                let (body, ()) = self.nested(|s| {
                    s.block(&evaluation.statements)?;
                    let value = s.value(&evaluation.value)?;
                    if let (Some(result), Some(value)) = (&result, value) {
                        s.emit(Stmt::assign(result.clone(), value));
                    }
                    Ok(())
                })?;
                self.emit(Stmt::Block(body));
                return Ok(result);
            }
            ValueKind::Call {
                callee: Callee::Direct(id),
                arguments,
                ..
            } => {
                let call = self.call(*id, arguments)?;
                if matches!(value.ty, Type::Void) {
                    self.emit(Stmt::Expr(call));
                    return Ok(None);
                }
                self.value_temp(&value.ty, call)?
            }
            ValueKind::Convert {
                kind:
                    kind @ (ConversionKind::PointerCast
                    | ConversionKind::PtrToInt
                    | ConversionKind::IntToPtr),
                operand,
                ..
            } => {
                let cast = self.types.c_type(&value.ty)?;
                let operand = self.int(operand)?;
                let expression = match kind {
                    ConversionKind::PointerCast => operand.cast(cast),
                    _ => operand.cast(uintptr()).cast(cast),
                };
                self.value_temp(&value.ty, expression)?
            }
            ValueKind::Convert { kind, operand, .. } => {
                let target = st()?;
                let source = ir_scalar(module, &operand.ty)?;
                let legal = match (kind, source, target) {
                    (
                        ConversionKind::FloatWiden | ConversionKind::FloatNarrow,
                        ScalarType::Float(_),
                        ScalarType::Float(_),
                    ) => true,
                    (ConversionKind::IntToFloat, ScalarType::Int(_), ScalarType::Float(_)) => true,
                    (ConversionKind::FloatToInt, ScalarType::Float(_), ScalarType::Int(_)) => true,
                    (kind, ScalarType::Int(from), ScalarType::Int(to)) if !to.boolean => match kind
                    {
                        ConversionKind::Widen => to.width >= from.width,
                        ConversionKind::Truncate => to.width <= from.width,
                        ConversionKind::Reinterpret => to.width == from.width,
                        ConversionKind::EnumToInt | ConversionKind::IntToEnum => true,
                        ConversionKind::FromBool => from.boolean,
                        _ => false,
                    },
                    _ => false,
                };
                if !legal {
                    return Err(format!("conversion {kind} from {source:?} to {}", value.ty));
                }
                let operand = self.int(operand)?;
                self.scalar_temp(target, operand.cast(scalar_ctype(target)?))?
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => {
                let target = st()?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                match (target, semantics) {
                    (ScalarType::Float(format), ArithSema::Floating { .. }) => {
                        let op = match op {
                            ArithOp::Add => BinaryOp::Add,
                            ArithOp::Sub => BinaryOp::Sub,
                            ArithOp::Mul => BinaryOp::Mul,
                            ArithOp::Div => BinaryOp::Div,
                            _ => return Err(format!("float op {op}")),
                        };
                        let expression = left.binary(op, right).cast(float_ctype(format)?);
                        self.scalar_temp(target, expression)?
                    }
                    (ScalarType::Int(t), _) => self.arith(t, *op, left, right, *semantics)?,
                    _ => return Err(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => {
                let target = st()?;
                let operand = self.int(operand)?;
                match (target, op, semantics) {
                    (
                        ScalarType::Float(format),
                        UnaryArithOp::Neg,
                        ArithSema::Exact | ArithSema::Floating { .. },
                    ) => {
                        let expression = operand.unary(UnaryOp::Neg).cast(float_ctype(format)?);
                        self.scalar_temp(target, expression)?
                    }
                    (ScalarType::Int(t), UnaryArithOp::Not, ArithSema::Exact) => {
                        self.int_temp(t, operand.unary(UnaryOp::BitNot).cast(int_ctype(t)?))?
                    }
                    (
                        ScalarType::Int(t),
                        UnaryArithOp::Neg,
                        ArithSema::Integer {
                            overflow: Overflow::Undefined,
                        },
                    ) if t.signed && !super::types::promotes(t) => {
                        self.int_temp(t, operand.unary(UnaryOp::Neg).cast(int_ctype(t)?))?
                    }
                    (ScalarType::Int(t), UnaryArithOp::Neg, ArithSema::Integer { overflow }) => {
                        let zero = Expr::literal("0").cast(int_ctype(t)?);
                        self.overflowing(t, ArithOp::Sub, zero, operand, *overflow)?
                    }
                    _ => return Err(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::FloatClass { test, operand } => {
                let t = t()?;
                let operand = self.int(operand)?;
                let classify = |class: &str| {
                    let mut arguments: Vec<Expr> = (0..5).map(Expr::int).collect();
                    arguments.push(operand.clone());
                    Expr::call("__builtin_fpclassify", arguments)
                        .binary(BinaryOp::Eq, Expr::literal(class))
                };
                let builtin = |name: &str| Expr::call(name, vec![operand.clone()]);
                let nonzero = |e: Expr| e.binary(BinaryOp::Ne, Expr::literal("0"));
                let expression = match test {
                    FloatClassTest::Nan => builtin("__builtin_isnan"),
                    FloatClassTest::Infinite => nonzero(builtin("__builtin_isinf")),
                    FloatClassTest::Finite => builtin("__builtin_isfinite"),
                    FloatClassTest::Normal => builtin("__builtin_isnormal"),
                    FloatClassTest::Subnormal => classify("3"),
                    FloatClassTest::Zero => classify("4"),
                    FloatClassTest::Signaling => return Err("signaling nan class".to_owned()),
                    FloatClassTest::SignBit => nonzero(builtin("__builtin_signbit")),
                };
                self.int_temp(t, expression.cast(int_ctype(t)?))?
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let t = t()?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                let expression = left.binary(compare_op(*op), right).cast(int_ctype(t)?);
                self.int_temp(t, expression)?
            }
            ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::Read { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. } => return Err("atomic access".to_owned()),
            ValueKind::LayoutQuery { .. } => return Err("layout query".to_owned()),
            ValueKind::LabelAddress(id) => {
                self.types.c_type(&value.ty)?;
                self.label_values = true;
                Expr::LabelAddress(format!("slate_lift_label_{}", id.0))
            }
            ValueKind::Null => {
                self.types.c_type(&value.ty)?;
                Expr::literal("0").cast(CType::Void.pointer())
            }
            ValueKind::AddressOf(place) => {
                let place = self.place(place)?;
                self.value_temp(&value.ty, place.unary(UnaryOp::AddressOf))?
            }
            ValueKind::ArrayDecay { place, .. } => {
                let place = self.place(place)?;
                self.value_temp(&value.ty, place)?
            }
            ValueKind::FunctionDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
            } => {
                let function = self.function_name(*id)?;
                self.value_temp(&value.ty, function)?
            }
            ValueKind::FunctionDecay { .. } => return Err("function place".to_owned()),
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => {
                let pointer = self.int(pointer)?;
                let amount = self.int(amount)?;
                let op = if *subtract {
                    BinaryOp::Sub
                } else {
                    BinaryOp::Add
                };
                let expression = match overflow {
                    Overflow::Undefined => pointer.binary(op, amount),
                    Overflow::Wrap => {
                        let cast = self.types.c_type(&value.ty)?;
                        let size = Expr::SizeofType(self.types.c_type(element)?);
                        let bytes = amount.cast(uintptr()).binary(BinaryOp::Mul, size);
                        pointer.cast(uintptr()).binary(op, bytes).cast(cast)
                    }
                    Overflow::Trap => return Err("trapping pointer offset".to_owned()),
                };
                self.value_temp(&value.ty, expression)?
            }
            ValueKind::PointerDifference { left, right, .. } => {
                let cast = self.types.c_type(&value.ty)?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                self.value_temp(&value.ty, left.binary(BinaryOp::Sub, right).cast(cast))?
            }
            ValueKind::Aggregate { .. } => {
                let ty = self.types.value_type(&value.ty)?;
                let result = self.declare(ty);
                self.initialize(result.clone(), value, false)?;
                result
            }
            ValueKind::Call { .. } => return Err("indirect call".to_owned()),
            ValueKind::Seh(_) => return Err("seh".to_owned()),
            ValueKind::CodeUnits(_) => return Err("code units".to_owned()),
            ValueKind::Assert { .. } => return Err("assert".to_owned()),
            ValueKind::Overflow { .. } => return Err("overflow builtin".to_owned()),
            ValueKind::VaArg { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. } => return Err("varargs".to_owned()),
            ValueKind::Block(_) | ValueKind::Capture { .. } => return Err("block".to_owned()),
            ValueKind::Lane { .. } | ValueKind::Shuffle { .. } => {
                return Err("vector".to_owned());
            }
            ValueKind::Intrinsic { name, .. } => return Err(format!("intrinsic {name}")),
        }))
    }

    pub fn function_name(&mut self, id: slate_ir::BindingId) -> Lift<Expr> {
        let Some(function) = self.functions.get(&id) else {
            return Err(format!("decay of non-function %{}", id.0));
        };
        self.callees.insert(id);
        Ok(Expr::name(&function.name))
    }
}
