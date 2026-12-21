use num_bigint::{BigInt, Sign};

use super::builtins::{ConstantBuiltin, CustomBuiltin, mask_register_builtin};
use super::hir::{
    Builtin, BuiltinFold, ExprId, ExprKind as HirKind, FactCall, Measure, UnaryArith,
};
use super::hir_build::rederived;
use super::numeric::{Context, ResolveError};
use super::operand::Operand;
use super::typer::StepKind;
use super::types::TypeResolver;
use crate::const_expr::{BinaryOp, UnaryOp};
use crate::ir::{
    ArithSema, BindingId, ConversionReason, Number, Type, UnaryArithOp, Value, ValueKind,
};

impl TypeResolver {
    pub(super) fn fold(&mut self, context: &Context, id: ExprId) -> Result<Operand, ResolveError> {
        let site = self.hir[id].site.clone();
        let c = self.hir[id].ty;
        match &self.hir[id].kind {
            HirKind::Constant(constant) => {
                let (value, spelling, x87_extended) = (
                    constant.value.clone(),
                    constant.spelling.clone(),
                    constant.x87_extended,
                );
                if let Some(bits) = x87_extended
                    && let Some(wide) = context.x87_literal(&site, bits, &value.value.ty)
                {
                    return Ok(Operand {
                        value: wide,
                        c: value.c,
                    });
                }
                let operand = Operand {
                    value: rederived(&site, &value.value),
                    c: value.c,
                };
                if let Some(spelling) = spelling {
                    self.ir_nodes
                        .literal_spellings
                        .insert(operand.value.node.id, spelling);
                }
                Ok(operand)
            }
            &HirKind::Var(binding) | &HirKind::Function(binding) => self.binding_constant(binding),
            &HirKind::Load(place) | &HirKind::Decay(place) => self.fold(context, place),
            &HirKind::AddressOf(place) => {
                let address = self.fold_place(context, place)?;
                self.constant_pointer(&site, c, address)
            }
            &HirKind::Deref(pointer) => {
                if !matches!(
                    self.hir[pointer].kind,
                    HirKind::Offset {
                        subscript: true,
                        ..
                    }
                ) {
                    self.fold(context, pointer)?;
                    return Err(ResolveError::Rejected("nonconstant unary expression"));
                }
                Err(ResolveError::Rejected("nonliteral numeric expression"))
            }
            HirKind::Field { base, path, .. } => {
                if matches!(self.hir[*base].kind, HirKind::Deref(_)) {
                    return Err(ResolveError::Rejected("nonliteral numeric expression"));
                }
                let (base, path) = (*base, path.clone());
                let base = self.fold(context, base)?;
                let value = self.fold_member(base.value, &path, &site)?;
                let value = self.constant_zero(value, c, &site)?;
                Ok(Operand { c, value })
            }
            HirKind::CompoundLiteral(literal) => {
                let plan = literal.plan.clone()?;
                let value = self.fold_initializer(context, &site, c, &plan)?;
                Ok(Operand { c, value })
            }
            HirKind::PendingCompoundLiteral(pending) => {
                let plan = pending.plan.clone()?;
                let value = self.fold_initializer(context, &site, c, &plan)?;
                Ok(Operand { c, value })
            }
            HirKind::PredefinedName(_) => {
                Err(ResolveError::Rejected("nonconstant or unknown identifier"))
            }
            HirKind::StringLiteral(_) => {
                Err(ResolveError::Rejected("nonliteral numeric expression"))
            }
            &HirKind::Convert { step, operand } => {
                let operand = self.fold(context, operand)?;
                if let StepKind::Cast(cast) = step.kind
                    && step.reason == ConversionReason::Explicit
                    && (self.ctypes.is_pointer(step.to) || self.ctypes.is_pointer(operand.c))
                {
                    return self.constant_pointer_cast(operand, step.to, cast);
                }
                self.arithmetic_conversion(context, operand, step.to, step.reason)
            }
            HirKind::Layout(layout) => {
                let value = match &layout.value {
                    ValueKind::LayoutQuery { amount, .. } => {
                        ValueKind::Constant(Number::Integer((*amount).into()))
                    }
                    value => value.clone(),
                };
                Ok(self.operand(&site, c, value))
            }
            HirKind::VlaSize { measure, .. } => Err(ResolveError::Rejected(match measure {
                Measure::Size => "sizeof of a variably modified type is not a constant",
                Measure::Count => "_Countof of a variable length array",
            })),
            HirKind::OffsetOf { .. } => {
                Err(ResolveError::Rejected("offsetof with a nonconstant index"))
            }
            &HirKind::Unary { op, operand } => {
                if self.ctypes.is_pointer(self.unconverted_type(operand)) {
                    return Err(ResolveError::Rejected("nonconstant unary expression"));
                }
                let op = match op {
                    UnaryArith::Plus => return self.fold(context, operand),
                    UnaryArith::Minus => UnaryOp::Minus,
                    UnaryArith::BitNot => UnaryOp::BitNot,
                    UnaryArith::Real | UnaryArith::Imag => {
                        let operand = self.fold(context, operand)?;
                        return self.constant_component(&site, operand, op == UnaryArith::Imag);
                    }
                };
                let operand = self.fold(context, operand)?;
                let (ty, kind) = context.emit_unary_arith(op, operand.value)?;
                Ok(Operand {
                    value: Value {
                        ty,
                        node: site.derive(kind),
                    },
                    c: operand.c,
                })
            }
            &HirKind::Not(operand) => {
                let operand = self.fold(context, operand)?;
                if self.ctypes.is_pointer(operand.c) {
                    let null = self.pointer_address(&operand)?.sign() == Sign::NoSign;
                    let number = if self.ir_type(c) == Type::Bool {
                        Number::Bool(null)
                    } else {
                        Number::SignedInteger(u8::from(null).into())
                    };
                    return Ok(self.operand(&site, c, ValueKind::Constant(number)));
                }
                let kind = ValueKind::Unary {
                    op: UnaryArithOp::Not,
                    operand: Box::new(context.condition(operand.value)),
                    semantics: ArithSema::Exact,
                };
                let mut operand = self.operand(&site, c, kind);
                operand.value.ty = Type::Bool;
                Ok(operand)
            }
            &HirKind::Cast { operand, .. } => {
                self.object_type(c, "void constant cast")?;
                let mut result = self.fold(context, operand)?;
                result.value.node = site.derive(result.value.node.value);
                Ok(result)
            }
            &HirKind::Offset {
                pointer,
                index,
                index_first,
                negate,
                ..
            } => {
                let (left, right) = if index_first {
                    (index, pointer)
                } else {
                    (pointer, index)
                };
                let op = if negate { BinaryOp::Sub } else { BinaryOp::Add };
                let left = self.fold(context, self.unconverted(left))?;
                let right = self.fold(context, self.unconverted(right))?;
                self.constant_pointer_binary(&site, c, op, left, right)
            }
            &HirKind::Binary { op, left, right } => {
                if self.ctypes.is_pointer(self.unconverted_type(left))
                    || self.ctypes.is_pointer(self.unconverted_type(right))
                {
                    let left = self.fold(context, self.unconverted(left))?;
                    let right = self.fold(context, self.unconverted(right))?;
                    return self.constant_pointer_binary(&site, c, op, left, right);
                }
                let (left, right) = if matches!(op, BinaryOp::And | BinaryOp::Or) {
                    (self.unconverted(left), self.unconverted(right))
                } else {
                    (left, right)
                };
                let (left_id, right_id) = (left, right);
                let logical = matches!(op, BinaryOp::And | BinaryOp::Or);
                let short_circuit = matches!(op, BinaryOp::Or);
                let decides = |this: &Self, operand: &Operand| {
                    let truth = context.condition(operand.value.clone());
                    super::fold::integer_constant(&truth, this.fold_target())
                        .is_some_and(|truth| (truth.sign() != Sign::NoSign) == short_circuit)
                };
                let decided = |this: &mut Self| {
                    Ok(this.operand(
                        &site,
                        c,
                        ValueKind::Constant(Number::Integer(u8::from(short_circuit).into())),
                    ))
                };
                let left = match self.fold(context, left_id) {
                    Ok(left) => left,
                    Err(error) if logical && self.flavor().is_gcc() && !self.array_bound => {
                        return match self.fold(context, right_id) {
                            Ok(right) if decides(self, &right) && self.gcc_discardable(left_id) => {
                                decided(self)
                            }
                            _ => Err(error),
                        };
                    }
                    Err(error) => return Err(error),
                };
                let right = match self.fold(context, right_id) {
                    Ok(right) => right,
                    Err(_) if logical && decides(self, &left) => return decided(self),
                    Err(error) => return Err(error),
                };
                let (ty, kind) = context.emit_binary(op, left.value, right.value)?;
                Ok(Operand {
                    value: Value {
                        ty,
                        node: site.derive(kind),
                    },
                    c,
                })
            }
            HirKind::Conditional {
                condition,
                then_value,
                shared,
                else_value,
                ..
            } => {
                let (condition, then_value, shared, else_value) =
                    (*condition, *then_value, shared.clone(), *else_value);
                let condition = self.fold(context, condition)?;
                let left = match then_value {
                    Some(then_value) => self.fold(context, then_value),
                    None => shared
                        .into_iter()
                        .try_fold(condition.clone(), |operand, step| {
                            self.arithmetic_conversion(context, operand, step.to, step.reason)
                        }),
                };
                let right = self.fold(context, else_value);
                let (left, right) = match (left, right) {
                    (Ok(left), Ok(right)) => (left, right),
                    (left, right) => {
                        let truth = context.condition(condition.value);
                        return match super::fold::integer_constant(&truth, self.fold_target()) {
                            Some(truth) if truth.sign() == Sign::NoSign => right,
                            Some(_) => left,
                            None => left.and(right),
                        };
                    }
                };
                let kind = ValueKind::Conditional {
                    condition: Box::new(context.condition(condition.value)),
                    then_value: Box::new(left.value),
                    else_value: Box::new(right.value),
                };
                Ok(self.operand(&site, left.c, kind))
            }
            &HirKind::ConvertVector { operand, .. } => {
                let source = self.fold(context, operand)?;
                let kind = self.fold_vector_conversion(context, source, c, &site)?;
                Ok(self.operand(&site, c, kind))
            }
            HirKind::Builtin(_) => {
                let kind = self.fold_builtin(context, id)?;
                Ok(self.operand(&site, c, kind))
            }
            &HirKind::Comma { left, right } => {
                let left = self.fold(context, left)?;
                let right = self.fold(context, right)?;
                let kind = ValueKind::Sequence {
                    left: Box::new(left.value),
                    right: Box::new(right.value),
                };
                Ok(self.operand(&site, right.c, kind))
            }
            &HirKind::Swizzle { vector, .. } => {
                self.fold(context, vector)?;
                Err(ResolveError::Rejected("constant member of non-record"))
            }
            &HirKind::UnionCast { operand, .. } => {
                let value = self.fold(context, operand)?;
                if self.ctypes.is_pointer(value.c) {
                    return Err(ResolveError::Rejected(
                        "conversion between a struct or union and an unrelated type",
                    ));
                }
                Err(ResolveError::Unimplemented("arithmetic conversion"))
            }
            HirKind::Update(update) if !update.postfix && update.value.is_none() => {
                self.fold(context, update.target)?;
                Err(ResolveError::Rejected("nonconstant unary expression"))
            }
            HirKind::LibraryAssert(assert) => self.fold(context, assert.expansion),
            HirKind::DiscardedAssert(assert) => self.fold(context, assert.expansion),
            HirKind::LibraryCall(call) => self.fold(context, call.expansion),
            HirKind::Null
            | HirKind::Assign { .. }
            | HirKind::Update(_)
            | HirKind::Call { .. }
            | HirKind::VectorElement { .. }
            | HirKind::VaArg { .. }
            | HirKind::BitCast(_)
            | HirKind::LabelAddress(_)
            | HirKind::LvalueCast { .. }
            | HirKind::StatementExpression(_)
            | HirKind::BlockLiteral(_) => {
                Err(ResolveError::Rejected("nonliteral numeric expression"))
            }
        }
    }

    fn fold_integer(&mut self, context: &Context, id: ExprId) -> Result<BigInt, ResolveError> {
        let operand = self.fold(context, self.unconverted(id))?;
        super::fold::integer_constant(&operand.value, self.fold_target()).ok_or(
            ResolveError::Rejected("nonconstant or undefined integer expression"),
        )
    }

    fn fold_builtin(&mut self, context: &Context, id: ExprId) -> Result<ValueKind, ResolveError> {
        let HirKind::Builtin(builtin) = &self.hir[id].kind else {
            return Err(ResolveError::Internal("expected builtin call"));
        };
        let (builtin, arguments) = (builtin.builtin.clone(), builtin.arguments.clone());
        let ty = self.ir_type(self.hir[id].ty);
        let integer = |n| ValueKind::Constant(super::fold::integer_number(&ty, n));
        match (&builtin, arguments.as_slice()) {
            (Builtin::ConstantP { constant, .. }, _) => Ok(ValueKind::Constant(
                Number::SignedInteger(u8::from(*constant).into()),
            )),
            (
                Builtin::Custom {
                    custom: CustomBuiltin::ClassifyType,
                    ..
                },
                &[arg],
            ) => {
                let c = self.ctypes.lvalue_conversion(self.unconverted_type(arg));
                let class = super::expression::type_class(&self.ctypes, c)
                    .ok_or(ResolveError::Unimplemented("classify builtin operand"))?;
                Ok(ValueKind::Constant(Number::SignedInteger(class.into())))
            }
            (
                &Builtin::Custom {
                    custom: CustomBuiltin::OverflowDiscard(op),
                    ..
                },
                &[left, right, result],
            ) => {
                let left = self.fold(context, self.unconverted(left))?;
                let right = self.fold(context, self.unconverted(right))?;
                self.fold_overflow(
                    &self.hir[id].site,
                    op,
                    left,
                    right,
                    self.ir_type(self.unconverted_type(result)),
                    &ty,
                )
            }
            (
                Builtin::Fact {
                    fact: FactCall::Shuffle { lanes, .. },
                    ..
                },
                &[left, right, _, ..],
            ) => {
                let left = self.fold(context, self.unconverted(left))?;
                let right = self.fold(context, self.unconverted(right))?;
                let lanes = lanes.as_ref().ok_or(ResolveError::Rejected(
                    "shuffle builtin mask is not constant",
                ))?;
                self.fold_shuffle(left, right, lanes, &self.hir[id].site)
            }
            (
                Builtin::Clang {
                    fold: Some(fold), ..
                },
                _,
            ) => self.fold_clang_builtin(context, *fold, &arguments, &ty),
            (Builtin::Clang { builtin, .. }, _)
                if let Some((op, record)) = mask_register_builtin(builtin.name) =>
            {
                let operands = arguments
                    .iter()
                    .map(|&arg| self.fold_integer(context, arg))
                    .collect::<Result<Vec<_>, _>>()?;
                Self::constant_mask_builtin(op, record, &operands, &ty).map(integer)
            }
            _ => Err(ResolveError::Rejected("nonliteral numeric expression")),
        }
    }

    fn fold_clang_builtin(
        &mut self,
        context: &Context,
        fold: BuiltinFold,
        args: &[ExprId],
        ty: &Type,
    ) -> Result<ValueKind, ResolveError> {
        let rejected = ResolveError::Rejected("builtin call is not a constant");
        let values = |this: &mut Self| {
            args.iter()
                .map(|&arg| this.fold(context, arg).map(|v| v.value))
                .collect::<Result<Vec<_>, _>>()
        };
        match fold {
            BuiltinFold::NonLiteralString => Err(rejected),
            BuiltinFold::Constant(ConstantBuiltin::ElementwiseBitreverse) => {
                let &[arg] = args else { return Err(rejected) };
                let operand = self.fold(context, self.unconverted(arg))?;
                super::fold::elementwise_bitreverse(&operand.value, self.fold_target())
                    .ok_or(rejected)
            }
            BuiltinFold::Constant(op) if op.strings() => {
                let count = args
                    .get(2)
                    .map(|&arg| self.fold_integer(context, arg))
                    .transpose()?;
                let mut strings = Vec::new();
                for &arg in args.iter().take(2) {
                    let mut arg = self.unconverted(arg);
                    if let HirKind::Decay(place) = self.hir[arg].kind {
                        arg = place;
                    }
                    let HirKind::StringLiteral(units) = &self.hir[arg].kind else {
                        return Err(rejected);
                    };
                    strings.push(units.as_slice());
                }
                Self::fold_strings(op, &strings, count, ty)
            }
            BuiltinFold::Bit(bit) => {
                let values = values(self)?;
                let first = values
                    .first()
                    .ok_or(ResolveError::Internal("bit builtin argument"))?;
                super::fold::bit_builtin(bit, first, values.get(1), self.fold_target())
                    .map(|n| ValueKind::Constant(super::fold::integer_number(ty, n)))
                    .ok_or(rejected)
            }
            BuiltinFold::Constant(op) => {
                let values = values(self)?;
                self.fold_numeric_builtin(op, &values, ty)
            }
        }
    }

    fn fold_place(&mut self, context: &Context, id: ExprId) -> Result<BigInt, ResolveError> {
        match self.hir[id].kind {
            HirKind::Deref(pointer) => {
                if let HirKind::Offset {
                    pointer,
                    index,
                    subscript: true,
                    ..
                } = self.hir[pointer].kind
                {
                    let address = if let HirKind::Decay(place) = self.hir[pointer].kind {
                        self.fold_place(context, place)?
                    } else {
                        self.fold_pointee(context, pointer)?
                    };
                    let index = self.fold(context, self.unconverted(index))?;
                    let index = super::fold::integer_constant(&index.value, self.fold_target())
                        .ok_or(ResolveError::Rejected("nonconstant index"))?;
                    let size = self.storage(self.ir_type(self.hir[id].ty))?.size_bytes;
                    return Ok(address + index * size);
                }
                self.fold_pointee(context, pointer)
            }
            HirKind::LvalueCast { source, .. } => self.fold_place(context, source),
            HirKind::Field {
                base,
                ref path,
                bit_width,
            } => {
                let path = path.clone();
                let mut address = self.fold_place(context, base)?;
                if bit_width.is_some() {
                    return Err(ResolveError::Rejected("offsetof bit-field"));
                }
                let mut record = self.ir_type(self.hir[base].ty);
                for index in path {
                    let (field, offset) = self.fold_field(&record, index)?;
                    record = field;
                    address += offset;
                }
                Ok(address)
            }
            _ => Err(ResolveError::Rejected("address of a nonconstant object")),
        }
    }

    fn fold_pointee(&mut self, context: &Context, id: ExprId) -> Result<BigInt, ResolveError> {
        let pointer = self.fold(context, id)?;
        self.pointer_address(&pointer)
    }

    fn binding_constant(&self, binding: BindingId) -> Result<Operand, ResolveError> {
        self.constants
            .get(&binding)
            .or_else(|| {
                self.fold_const_objects
                    .then(|| self.folded_objects.get(&binding))
                    .flatten()
            })
            .cloned()
            .ok_or(ResolveError::Rejected("nonconstant or unknown identifier"))
    }

    fn unconverted(&self, mut id: ExprId) -> ExprId {
        while let HirKind::Convert { operand, .. } = self.hir[id].kind {
            id = operand;
        }
        id
    }

    fn unconverted_type(&self, id: ExprId) -> super::ctype::QualType {
        self.hir[self.unconverted(id)].ty
    }

    fn gcc_discardable(&self, id: ExprId) -> bool {
        self.integer_operands(id) == Some(false)
    }

    /// `None` when the expression has side effects, otherwise whether every leaf is a constant.
    fn integer_operands(&self, id: ExprId) -> Option<bool> {
        let all = |ids: &mut dyn Iterator<Item = ExprId>| {
            let mut constant = true;
            for id in ids {
                constant &= self.integer_operands(id)?;
            }
            Some(constant)
        };
        match &self.hir[id].kind {
            HirKind::Constant(_) | HirKind::Layout(_) => Some(true),
            HirKind::OffsetOf(offsetof) => {
                all(&mut offsetof.runtime_indices.iter().map(|&(index, _)| index))
            }
            HirKind::Var(_)
            | HirKind::Function(_)
            | HirKind::Null
            | HirKind::StringLiteral(_)
            | HirKind::PredefinedName(_)
            | HirKind::LabelAddress(_) => Some(false),
            &HirKind::Load(operand) => {
                (!self.ctypes.quals(self.hir[operand].ty).is_volatile).then_some(false)?;
                self.integer_operands(operand).map(|_| false)
            }
            &HirKind::Decay(operand)
            | &HirKind::Deref(operand)
            | &HirKind::AddressOf(operand)
            | &HirKind::Field { base: operand, .. } => {
                self.integer_operands(operand).map(|_| false)
            }
            &HirKind::Convert { operand, .. }
            | &HirKind::Unary { operand, .. }
            | &HirKind::Not(operand)
            | &HirKind::BitCast(operand)
            | &HirKind::ConvertVector { operand }
            | &HirKind::LvalueCast {
                source: operand, ..
            }
            | &HirKind::Swizzle {
                vector: operand, ..
            } => self.integer_operands(operand),
            HirKind::Cast {
                operand,
                evaluations,
            } if evaluations.is_empty() => self.integer_operands(*operand),
            &HirKind::Binary { left, right, .. }
            | &HirKind::Comma { left, right }
            | &HirKind::Offset {
                pointer: left,
                index: right,
                ..
            }
            | &HirKind::VectorElement {
                vector: left,
                lane: right,
            } => all(&mut [left, right].into_iter()),
            HirKind::Conditional {
                condition,
                then_value,
                else_value,
                ..
            } => all(&mut [Some(*condition), *then_value, Some(*else_value)]
                .into_iter()
                .flatten()),
            HirKind::Builtin(builtin)
                if matches!(
                    builtin.builtin,
                    Builtin::Clang {
                        fold: Some(BuiltinFold::Bit(_) | BuiltinFold::Constant(_)),
                        ..
                    }
                ) =>
            {
                all(&mut builtin.arguments.iter().copied()).map(|_| false)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every remaining kind calls, stores, reads va_list state, or evaluates a type or statement"
            )]
            _ => None,
        }
    }
}
