use super::atomic::AtomicBuiltin;
use super::builtins::{BitBuiltin, ClangBuiltin, CustomBuiltin, FactBuiltin};
use super::ctype::QualType;
use super::expression::{SourceLocationBuiltin, VaBuiltin};
use super::hir::{
    Builtin, BuiltinFold, Callee, Category, CountedArgument, Expr as HirExpr, ExprId,
    ExprKind as HirKind, FactCall, Site, UnaryArith, Update,
};
use super::numeric::{Context, ResolveError};
use super::openmp::unparenthesized;
use super::operand::Operand;
use super::typer::{Slot, Step, Typed, TypedExpr};
use super::types::{Elaborator, TypeResolver};
use crate::ast::{Expr, ExprKind, MacroExpansionId, NodeId};
use crate::const_expr::{AssignOp, BinaryOp, PostfixOp, UnaryOp};
use crate::ir::{AggregateMember, MacroWrap, VaConvention, Value, ValueKind};

#[derive(Default)]
pub(super) struct Pending {
    owner: Option<NodeId>,
    slots: Vec<(Slot, Vec<Step>)>,
    computation: Option<QualType>,
    selected: Option<NodeId>,
    call: Option<PendingCall>,
    transparent: Vec<(usize, usize, QualType)>,
    constant: Option<Operand>,
}

#[derive(Clone, Copy)]
pub(super) enum BuiltinCallee {
    Clang(&'static ClangBuiltin),
    Custom {
        custom: CustomBuiltin,
        name: &'static str,
    },
    Fact {
        fact: FactBuiltin,
        name: &'static str,
    },
    Atomic(AtomicBuiltin),
    Va {
        builtin: VaBuiltin,
        microsoft: bool,
    },
    SourceLocation(SourceLocationBuiltin),
    ConstantP,
}

pub(super) enum PendingCall {
    Function(QualType),
    Builtin {
        builtin: BuiltinCallee,
        signature: Option<QualType>,
    },
}

impl Pending {
    pub(super) fn for_owner(owner: NodeId) -> Self {
        Self {
            owner: Some(owner),
            ..Self::default()
        }
    }

    fn take(&mut self, slot: Slot) -> Vec<Step> {
        match self
            .slots
            .iter()
            .position(|(recorded, _)| *recorded == slot)
        {
            Some(index) => self.slots.remove(index).1,
            None => Vec::new(),
        }
    }
}

const UNBUILT_OPERAND: ResolveError = ResolveError::Internal("operand typed without a HIR node");

impl Elaborator<'_> {
    pub(super) fn records_into_pending(&self, owner: NodeId) -> bool {
        self.pending.owner == Some(owner)
    }

    pub(super) fn pend_steps(&mut self, slot: Slot, steps: Vec<Step>) {
        self.pending.slots.push((slot, steps));
    }

    pub(super) fn pend_computation(&mut self, computation: QualType) {
        self.pending.computation = Some(computation);
    }

    pub(super) fn pend_selection(&mut self, selected: NodeId) {
        self.pending.selected = Some(selected);
    }

    pub(super) fn pend_call(&mut self, call: PendingCall) {
        self.pending.call = Some(call);
    }

    pub(super) fn pend_builtin(&mut self, builtin: BuiltinCallee, signature: Option<QualType>) {
        self.pend_call(PendingCall::Builtin { builtin, signature });
    }

    pub(super) fn pend_constant(&mut self, value: Operand) {
        self.pending.constant = Some(value);
    }

    pub(super) fn pend_transparent(&mut self, argument: usize, member: usize, union: QualType) {
        self.pending.transparent.push((argument, member, union));
    }

    pub(super) fn build_hir(
        &mut self,
        e: &Expr,
        typed: Typed,
        mut pending: Pending,
    ) -> Result<TypedExpr, ResolveError> {
        self.resolve_macro_type_arguments(e.id);
        let category = if typed.lvalue {
            Category::LValue
        } else {
            Category::RValue
        };
        let id = if let Some(selected) = pending.selected.take() {
            self.recorded_expr(selected).ok_or(UNBUILT_OPERAND)?
        } else {
            let kind = self.hir_kind(e, typed, &mut pending)?;
            self.add_node(e, typed.c, category, kind)?
        };
        if !pending.slots.is_empty() {
            return Err(ResolveError::Internal(
                "conversion recorded on a HIR node that has no slot for it",
            ));
        }
        self.finish_hir(e, typed, id)
    }

    pub(super) fn build_block(
        &mut self,
        e: &Expr,
        signature: QualType,
        outer: Vec<crate::ir::BindingId>,
        body: Result<std::sync::Arc<super::hir::BlockBody>, ResolveError>,
    ) -> Result<(), ResolveError> {
        self.resolve_macro_type_arguments(e.id);
        let typed = Typed::rvalue(self.ctypes.block_pointer(signature));
        let kind = HirKind::BlockLiteral(Box::new(super::hir::BlockLiteral {
            signature,
            outer,
            body,
        }));
        let id = self.add_node(e, typed.c, Category::RValue, kind)?;
        self.finish_hir(e, typed, id).map(|_| ())
    }

    fn finish_hir(
        &mut self,
        e: &Expr,
        typed: Typed,
        mut id: ExprId,
    ) -> Result<TypedExpr, ResolveError> {
        if let Some(kind) = self.library_root(e, typed, id)? {
            id = self.add_node(e, typed.c, self.hir[id].category, kind)?;
        }
        let resolver: &mut TypeResolver = self;
        let values = resolver.macro_structure.value_expansions(e.id);
        let holes = resolver.macro_structure.holes(e.id);
        let wraps_len = values.len() + holes.len();
        if wraps_len > 0 {
            let wraps = &mut resolver.hir[id]
                .macros
                .get_or_insert_with(Default::default)
                .wraps;
            wraps.reserve(wraps_len);
            wraps.extend(values.iter().rev().copied().map(MacroWrap::Value));
            wraps.extend(holes.iter().map(|hole| MacroWrap::Argument {
                expansion: hole.expansion,
                argument: hole.argument,
            }));
        }
        let expr = TypedExpr { typed, id };
        self.typed_expressions.insert(e.id, expr);
        Ok(expr)
    }

    fn add_node(
        &mut self,
        owner: &Expr,
        ty: QualType,
        category: Category,
        kind: HirKind,
    ) -> Result<ExprId, ResolveError> {
        self.hir.add_expr(HirExpr {
            ty,
            category,
            site: Site::new(owner),
            macros: None,
            kind,
        })
    }

    fn library_root(
        &mut self,
        e: &Expr,
        typed: Typed,
        expansion: ExprId,
    ) -> Result<Option<HirKind>, ResolveError> {
        if let Some(assert) = self.library_asserts.at(e.id) {
            let assert = self.elaborated_assert(&assert)?;
            return Ok(Some(HirKind::LibraryAssert(Box::new(
                super::hir::LibraryAssert { assert, expansion },
            ))));
        }
        if let Some(discarded) = self.library_asserts.discarded_at(e.id) {
            let kept = discarded.filter(|_| self.checked_discarded_asserts.contains(&e.id));
            let diagnostics = self.diagnostics.len();
            let assert = kept
                .map(|assert| self.elaborated_assert(&assert))
                .transpose();
            self.diagnostics.truncate(diagnostics);
            let assert = match assert {
                Err(error) if error.is_rejection() => None,
                assert => assert?,
            };
            return Ok(Some(HirKind::DiscardedAssert(Box::new(
                super::hir::DiscardedAssert { assert, expansion },
            ))));
        }
        if let Some(call) = self.library_calls.at(e.id)
            && let Some((signature, returned, arguments)) =
                self.library_call_arguments(&call, typed)?
        {
            return Ok(Some(HirKind::LibraryCall(Box::new(
                super::hir::LibraryCall {
                    function: call.function(),
                    signature,
                    returned,
                    arguments,
                    expansion,
                },
            ))));
        }
        Ok(None)
    }

    fn resolve_macro_type_arguments(&mut self, owner: NodeId) {
        for expansion in self.macro_structure.value_expansions(owner).to_vec() {
            self.resolve_expansion_type_arguments(expansion);
        }
    }

    pub(super) fn resolve_region_type_arguments(&mut self, first: NodeId) {
        for region in self.macro_structure.regions_at(first).to_vec() {
            self.resolve_expansion_type_arguments(region.expansion);
        }
    }

    fn resolve_expansion_type_arguments(&mut self, expansion: MacroExpansionId) {
        for (argument, type_name) in self.macro_structure.type_arguments(expansion).to_vec() {
            if self
                .macro_type_arguments
                .contains_key(&(expansion, argument))
            {
                continue;
            }
            let Ok(c) = self.resolve_type_name(&type_name) else {
                continue;
            };
            let Ok(ty) = self.object_type(c, "macro type argument") else {
                continue;
            };
            self.macro_type_arguments
                .insert((expansion, argument), (ty, c));
        }
    }

    fn hir_kind(
        &mut self,
        e: &Expr,
        typed: Typed,
        pending: &mut Pending,
    ) -> Result<HirKind, ResolveError> {
        Ok(match &e.value {
            ExprKind::IntegerLiteral(_) | ExprKind::FloatLiteral(_) | ExprKind::BoolLiteral(_) => {
                self.literal_hir(e)?
            }
            ExprKind::CharLiteral(literal) => {
                let (c, number) = self.character_constant(literal)?;
                HirKind::Constant(Box::new(super::hir::Constant {
                    value: self.operand(&Site::new(e), c, ValueKind::Constant(number)),
                    spelling: Some(super::ir_attributes::character(literal)),
                    x87_extended: None,
                }))
            }
            ExprKind::NullPtrLiteral => HirKind::Null,
            ExprKind::StaticAssert(_) => {
                let value = self.operand(&Site::new(e), typed.c, ValueKind::Void);
                self.constant_hir(e, value)
            }
            ExprKind::Identifier(name) if super::expression::predefined_function_name(name) => {
                let mut units: Vec<u32> =
                    self.predefined_name(name).bytes().map(u32::from).collect();
                units.push(0);
                HirKind::PredefinedName(units)
            }
            ExprKind::Identifier(_) => self.identifier_hir(e, typed)?,
            ExprKind::MaxOf { .. } | ExprKind::MinOf { .. } => {
                let value = pending.constant.take().ok_or(ResolveError::Internal(
                    "integer type limit typed without a value",
                ))?;
                HirKind::Constant(Box::new(super::hir::Constant {
                    value,
                    spelling: None,
                    x87_extended: None,
                }))
            }
            ExprKind::LabelAddress(label) => HirKind::LabelAddress(
                self.references
                    .get(&label.id)
                    .copied()
                    .ok_or(ResolveError::Internal("label address without a binding"))?,
            ),
            ExprKind::BitCast { value, .. } => {
                HirKind::BitCast(self.operand_id(value, Vec::new())?)
            }
            ExprKind::ConvertVector { value, .. } => HirKind::ConvertVector {
                operand: self.operand_id(value, Vec::new())?,
            },
            ExprKind::VaArg { list, ty } => {
                let list = self.place_id(list)?;
                let list_ty = self.ir_type(self.hir[list].ty);
                let convention = if self.is_va_list(&list_ty) {
                    VaConvention::Target
                } else {
                    VaConvention::Win64
                };
                HirKind::VaArg {
                    list,
                    convention,
                    evaluations: self.type_evaluations(ty)?,
                }
            }
            ExprKind::SizeOfType { .. }
            | ExprKind::AlignOf { .. }
            | ExprKind::SizeOfExpr(_)
            | ExprKind::AlignOfExpr(..)
            | ExprKind::CountOfType { .. }
            | ExprKind::CountOfExpr(_)
            | ExprKind::OffsetOf { .. }
            | ExprKind::TypesCompatible { .. } => self.layout_hir(e)?,
            ExprKind::Unary {
                op: op @ (UnaryOp::Real | UnaryOp::Imag),
                operand,
            } => HirKind::Unary {
                op: if *op == UnaryOp::Real {
                    UnaryArith::Real
                } else {
                    UnaryArith::Imag
                },
                operand: if typed.lvalue {
                    self.place_id(operand)?
                } else {
                    self.operand_id(operand, pending.take(Slot::Operand))?
                },
            },
            ExprKind::CompoundLiteral { ty, initializer } => {
                let source = super::initializer::InitializerSource::CompoundLiteral(initializer);
                HirKind::PendingCompoundLiteral(Box::new(super::hir::PendingCompoundLiteral {
                    evaluations: self.type_evaluations(ty)?,
                    plan: self
                        .initializer_plan(typed.c, source)
                        .map_err(|error| error.error),
                }))
            }
            ExprKind::StringLiteral(literal) => {
                let mut units = literal.execution_units(self.target_info());
                units.push(0);
                HirKind::StringLiteral(units)
            }
            ExprKind::Cast { value, ty } if !typed.lvalue => {
                let from = self.operand_type(value)?;
                match self.union_cast_member(typed.c, from)? {
                    Some(member) => HirKind::UnionCast {
                        member,
                        operand: self.operand_id(value, Vec::new())?,
                        evaluations: self.type_evaluations(ty)?,
                    },
                    None => HirKind::Cast {
                        operand: self.operand_id(value, pending.take(Slot::Operand))?,
                        evaluations: self.type_evaluations(ty)?,
                    },
                }
            }
            ExprKind::Cast { value, .. } => HirKind::LvalueCast {
                source: self.place_id(value)?,
                read: pending.take(Slot::Operand),
            },
            ExprKind::Unary {
                op: op @ (UnaryOp::Plus | UnaryOp::Minus | UnaryOp::BitNot),
                operand,
            } => HirKind::Unary {
                op: match op {
                    UnaryOp::Plus => UnaryArith::Plus,
                    UnaryOp::Minus => UnaryArith::Minus,
                    _ => UnaryArith::BitNot,
                },
                operand: self.operand_id(operand, pending.take(Slot::Operand))?,
            },
            ExprKind::Unary {
                op: UnaryOp::Not,
                operand,
            } => HirKind::Not(self.operand_id(operand, Vec::new())?),
            ExprKind::Binary {
                op: op @ (BinaryOp::Add | BinaryOp::Sub),
                left,
                right,
            } if self.ctypes.is_pointer(typed.c) => {
                self.offset_kind(*op, left, right, false, pending)?
            }
            ExprKind::Binary { op, left, right } => HirKind::Binary {
                op: *op,
                left: self.operand_id(left, pending.take(Slot::Left))?,
                right: self.operand_id(right, pending.take(Slot::Right))?,
            },
            ExprKind::Assign {
                op: AssignOp::Assign,
                target,
                value,
            } => HirKind::Assign {
                target: self.place_id(target)?,
                value: self.operand_id(value, pending.take(Slot::Right))?,
                stored_bits: typed.source_bits,
            },
            ExprKind::Assign { op, target, value } => {
                let op = super::expression::assignment_operator(*op)?;
                let value = self.operand_id(value, Vec::new())?;
                self.update(op, target, Some(value), false, typed, pending)?
            }
            ExprKind::Unary {
                op: op @ (UnaryOp::PreIncrement | UnaryOp::PreDecrement),
                operand,
            } => {
                let op = if *op == UnaryOp::PreDecrement {
                    BinaryOp::Sub
                } else {
                    BinaryOp::Add
                };
                self.update(op, operand, None, false, typed, pending)?
            }
            ExprKind::Postfix { op, operand } => {
                let op = if *op == PostfixOp::Decrement {
                    BinaryOp::Sub
                } else {
                    BinaryOp::Add
                };
                self.update(op, operand, None, true, typed, pending)?
            }
            ExprKind::Comma { left, right } => HirKind::Comma {
                left: self.operand_id(left, Vec::new())?,
                right: self.operand_id(right, Vec::new())?,
            },
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let then_steps = pending.take(Slot::Then);
                let (then_value, shared) = match then_value {
                    Some(then_value) => {
                        (Some(self.operand_id(then_value, then_steps)?), Vec::new())
                    }
                    None => (None, then_steps),
                };
                HirKind::Conditional {
                    condition: self.operand_id(condition, Vec::new())?,
                    then_value,
                    shared,
                    else_value: self.operand_id(else_value, pending.take(Slot::Else))?,
                }
            }
            ExprKind::Unary {
                op: UnaryOp::Deref,
                operand,
            } => HirKind::Deref(self.operand_id(operand, Vec::new())?),
            ExprKind::Unary {
                op: UnaryOp::AddrOf,
                operand,
            } => HirKind::AddressOf(self.place_id(operand)?),
            ExprKind::Member { base, field, arrow } => {
                let (record, base) = if *arrow {
                    let pointer = self.operand_id(base, Vec::new())?;
                    let record = self
                        .ctypes
                        .pointee(self.hir[pointer].ty)
                        .ok_or(ResolveError::Internal("member arrow base is not a pointer"))?;
                    let deref =
                        self.add_node(e, record, Category::LValue, HirKind::Deref(pointer))?;
                    (record, deref)
                } else {
                    (self.typed(base)?.c, self.place_id(base)?)
                };
                if self.vector_element(record).is_some() {
                    let (_, lanes) = self.swizzle(record, &field.value)?;
                    HirKind::Swizzle {
                        vector: base,
                        lanes,
                    }
                } else {
                    let (path, _, bit_width) = self
                        .member_path(record, &field.value)
                        .ok_or(ResolveError::Internal("member typed without a field path"))?;
                    HirKind::Field {
                        base,
                        path,
                        bit_width,
                    }
                }
            }
            ExprKind::Index { base, index } => {
                let vector = self.typed(base)?.c;
                if self.vector_element(vector).is_some() {
                    HirKind::VectorElement {
                        vector: self.place_id(base)?,
                        lane: self.operand_id(index, Vec::new())?,
                    }
                } else {
                    let offset = self.offset(e, base, index, pending)?;
                    HirKind::Deref(offset)
                }
            }
            ExprKind::Call { callee, arguments } => match pending.call.take() {
                Some(PendingCall::Function(signature)) => HirKind::Call {
                    callee: self.callee_hir(callee)?,
                    arguments: self.call_arguments(arguments, pending)?,
                    signature,
                },
                Some(PendingCall::Builtin { builtin, signature }) => {
                    let built = match signature {
                        Some(_) => self.call_arguments(arguments, pending)?,
                        None => self.builtin_arguments(arguments, pending)?,
                    };
                    HirKind::Builtin(Box::new(super::hir::BuiltinExpr {
                        builtin: self.checked_builtin(builtin, signature, callee, arguments)?,
                        arguments: built,
                    }))
                }
                None => return Err(ResolveError::Internal("call typed without a callee kind")),
            },
            ExprKind::StatementExpression(body) => {
                let (_, _, result, _) = super::expression::statement_expression_parts(body);
                HirKind::StatementExpression(Box::new(super::hir::StatementExpression {
                    body: Err(ResolveError::Internal("unevaluated statement expression")),
                    result: result
                        .map(|value| self.operand_id(value, Vec::new()))
                        .transpose()?,
                }))
            }
            ExprKind::Block(_) | ExprKind::Paren(_) | ExprKind::Generic { .. } => {
                return Err(ResolveError::Internal("expected a prebuilt HIR expression"));
            }
        })
    }

    fn callee_hir(&mut self, callee: &Expr) -> Result<Callee, ResolveError> {
        let id = self.operand_id(callee, Vec::new())?;
        if let HirKind::Decay(function) = self.hir[id].kind
            && let HirKind::Function(binding) = self.hir[function].kind
        {
            return Ok(Callee::Direct(binding));
        }
        Ok(Callee::Indirect(id))
    }

    fn call_arguments(
        &mut self,
        arguments: &[Expr],
        pending: &mut Pending,
    ) -> Result<Vec<ExprId>, ResolveError> {
        let mut built = Vec::with_capacity(arguments.len());
        for (index, argument) in arguments.iter().enumerate() {
            let mut id = self.operand_id(argument, pending.take(Slot::Argument(index)))?;
            if let Some(&(_, member, ty)) = pending
                .transparent
                .iter()
                .find(|(transparent, ..)| *transparent == index)
            {
                id = self.add_node(
                    argument,
                    ty,
                    Category::RValue,
                    HirKind::UnionCast {
                        member,
                        operand: id,
                        evaluations: Vec::new(),
                    },
                )?;
            }
            built.push(id);
        }
        Ok(built)
    }

    fn builtin_fold(&mut self, callee: &Expr, arguments: &[Expr]) -> Option<BuiltinFold> {
        if let Some((bit, _)) = BitBuiltin::of_call(callee, arguments) {
            return Some(BuiltinFold::Bit(bit));
        }
        let (op, _) = self.constant_builtin_call(callee, arguments)?;
        if op.strings()
            && arguments
                .iter()
                .take(2)
                .any(|arg| super::builtins::narrow_literal(arg).is_none())
        {
            return Some(BuiltinFold::NonLiteralString);
        }
        Some(BuiltinFold::Constant(op))
    }

    fn checked_builtin(
        &mut self,
        builtin: BuiltinCallee,
        signature: Option<QualType>,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Result<Builtin, ResolveError> {
        Ok(match builtin {
            BuiltinCallee::Clang(builtin) => Builtin::Clang {
                builtin,
                signature,
                fold: self.builtin_fold(callee, arguments),
                declaration: self
                    .builtin_callee(callee, arguments)
                    .and_then(|(_, declaration)| declaration),
                literal: arguments.first().and_then(|argument| {
                    match &unparenthesized(argument).value {
                        ExprKind::StringLiteral(literal) => Some(literal.clone()),
                        _ => None,
                    }
                }),
            },
            BuiltinCallee::Custom { custom, name } => Builtin::Custom { custom, name },
            BuiltinCallee::Fact { fact, name } => Builtin::Fact {
                fact: self.fact_call(fact, arguments)?,
                name,
            },
            BuiltinCallee::ConstantP => {
                let operand = super::expression::constant_p_operand(callee, arguments)
                    .ok_or(ResolveError::Internal("__builtin_constant_p"))?;
                Builtin::ConstantP {
                    comma: self.gcc_comma_operand(operand),
                    constant: self.builtin_constant_p(operand),
                }
            }
            BuiltinCallee::Atomic(builtin) => {
                let mut metadata = Vec::new();
                if let ExprKind::Identifier(name) = &callee.value {
                    metadata.push(("c_builtin".into(), name.clone()));
                    if let Some(origin) = &callee.macro_origin {
                        let name = origin
                            .inner
                            .as_ref()
                            .map_or(&origin.name, |inner| &inner.name);
                        metadata.push(("c_macro".into(), name.to_string()));
                    }
                }
                Builtin::Atomic { builtin, metadata }
            }
            BuiltinCallee::Va { builtin, microsoft } => Builtin::Va { builtin, microsoft },
            BuiltinCallee::SourceLocation(builtin) => Builtin::SourceLocation {
                builtin,
                callee: Site::new(callee),
            },
        })
    }

    fn fact_call(
        &mut self,
        fact: FactBuiltin,
        arguments: &[Expr],
    ) -> Result<FactCall, ResolveError> {
        Ok(match (fact, arguments) {
            (FactBuiltin::CfString, [argument]) => FactCall::CfString(match &argument.value {
                ExprKind::StringLiteral(literal) => Some(literal.clone()),
                _ => None,
            }),
            (FactBuiltin::ObjectSize { dynamic }, [pointer, kind]) => FactCall::ObjectSize {
                dynamic,
                kind: u8::try_from(self.constant_integer(kind)?)
                    .map_err(|_| ResolveError::Internal("object size type"))?,
                counted: self.object_size_counted(pointer)?,
            },
            (FactBuiltin::CountedByRef, [argument]) => {
                FactCall::CountedByRef(match self.counted_by_ref(argument)? {
                    Some(counted) => {
                        let member = self.recorded_expr(argument.id).ok_or(UNBUILT_OPERAND)?;
                        Some(CountedArgument {
                            member,
                            base: self.counted_member_base(member)?,
                            index: None,
                            counter: counted.counter,
                        })
                    }
                    None => None,
                })
            }
            (FactBuiltin::Shuffle, [left, right, indices @ ..]) => {
                let (left, right) = (self.operand_type(left)?, self.operand_type(right)?);
                let (ty, lanes) = self.shuffle(left, right, indices)?;
                FactCall::Shuffle { ty, lanes }
            }
            _ => return Err(ResolveError::Internal("builtin arity changed after typing")),
        })
    }

    fn object_size_counted(
        &mut self,
        argument: &Expr,
    ) -> Result<Option<CountedArgument>, ResolveError> {
        let argument = unparenthesized(argument);
        let (member, index) = match &argument.value {
            ExprKind::Unary {
                op: UnaryOp::AddrOf,
                operand,
            } => match &unparenthesized(operand).value {
                ExprKind::Index { base, index } => (base, Some(index)),
                _ => return Ok(None),
            },
            _ => (argument, None),
        };
        let Ok(Some(counted)) = self.counted_by_ref(member) else {
            return Ok(None);
        };
        let index = match index {
            Some(index) => Some(self.recorded_expr(index.id).ok_or(UNBUILT_OPERAND)?),
            None => None,
        };
        let member = self.recorded_expr(member.id).ok_or(UNBUILT_OPERAND)?;
        Ok(Some(CountedArgument {
            member,
            base: self.counted_member_base(member)?,
            index,
            counter: counted.counter,
        }))
    }

    fn counted_member_base(&self, member: ExprId) -> Result<ExprId, ResolveError> {
        match self.hir[member].kind {
            HirKind::Field { base, .. } => Ok(base),
            _ => Err(ResolveError::Internal(
                "counted_by member without a HIR field",
            )),
        }
    }

    fn builtin_arguments(
        &mut self,
        arguments: &[Expr],
        pending: &mut Pending,
    ) -> Result<Vec<ExprId>, ResolveError> {
        let mut built = Vec::with_capacity(arguments.len());
        for (index, argument) in arguments.iter().enumerate() {
            let slot = Slot::Argument(index);
            let id = if pending.slots.iter().any(|(recorded, _)| *recorded == slot) {
                self.operand_id(argument, pending.take(slot))?
            } else if let Some(id) = self.recorded_expr(argument.id) {
                id
            } else {
                self.operand_id(argument, Vec::new())?
            };
            built.push(id);
        }
        Ok(built)
    }

    fn offset(
        &mut self,
        subscript: &Expr,
        left: &Expr,
        right: &Expr,
        pending: &mut Pending,
    ) -> Result<ExprId, ResolveError> {
        let ty = pending.computation.take().ok_or(ResolveError::Internal(
            "pointer offset typed without a computation type",
        ))?;
        let kind = self.offset_kind(BinaryOp::Add, left, right, true, pending)?;
        self.add_node(subscript, ty, Category::RValue, kind)
    }

    fn offset_kind(
        &mut self,
        op: BinaryOp,
        left: &Expr,
        right: &Expr,
        subscript: bool,
        pending: &mut Pending,
    ) -> Result<HirKind, ResolveError> {
        let left = self.operand_id(left, pending.take(Slot::Left))?;
        let right = self.operand_id(right, pending.take(Slot::Right))?;
        let index_first = !self.ctypes.is_pointer(self.hir[left].ty);
        let (pointer, index) = if index_first {
            (right, left)
        } else {
            (left, right)
        };
        Ok(HirKind::Offset {
            pointer,
            index,
            index_first,
            negate: op == BinaryOp::Sub,
            subscript,
        })
    }

    fn literal_hir(&mut self, e: &Expr) -> Result<HirKind, ResolveError> {
        let context = Context::for_dialect(self.dialect());
        let x87 = context.x87.is_some();
        let context = Context {
            x87: None,
            ..context
        };
        let (value, spelling) = self.literal_constant(&context, e)?;
        let adjusted = self.adjusted_literal(e);
        let x87_extended = match &adjusted.as_ref().unwrap_or(e).value {
            ExprKind::FloatLiteral(literal)
                if x87 && !literal.imaginary && literal.fixed_suffix.is_none() =>
            {
                super::numeric::x87_extended(literal)
            }
            _ => None,
        };
        Ok(HirKind::Constant(Box::new(super::hir::Constant {
            value,
            spelling,
            x87_extended,
        })))
    }

    fn constant_hir(&mut self, e: &Expr, value: Operand) -> HirKind {
        let value = self.operand(&Site::new(e), value.c, value.value.node.value);
        HirKind::Constant(Box::new(super::hir::Constant {
            value,
            spelling: None,
            x87_extended: None,
        }))
    }

    fn identifier_hir(&mut self, e: &Expr, typed: Typed) -> Result<HirKind, ResolveError> {
        let Some(&binding) = self.references.get(&e.id) else {
            let ExprKind::Identifier(name) = &e.value else {
                return Err(ResolveError::Internal("identifier node without a name"));
            };
            let builtin = super::builtins::library_function_builtin(name, self.dialect())
                .ok_or(ResolveError::Internal("unresolved identifier typed"))?;
            return Ok(HirKind::Function(self.library_binding(builtin, typed.c)));
        };
        if !typed.lvalue {
            let value = self
                .constants
                .get(&binding)
                .cloned()
                .ok_or(ResolveError::Internal("enumerator without a constant"))?;
            return Ok(HirKind::Constant(Box::new(super::hir::Constant {
                value,
                spelling: self.enumerator_spellings.get(&binding).cloned(),
                x87_extended: None,
            })));
        }
        Ok(if self.ctypes.is_function(typed.c) {
            HirKind::Function(binding)
        } else {
            HirKind::Var(binding)
        })
    }

    fn update(
        &mut self,
        op: BinaryOp,
        target: &Expr,
        value: Option<ExprId>,
        postfix: bool,
        typed: Typed,
        pending: &mut Pending,
    ) -> Result<HirKind, ResolveError> {
        let computation = pending.computation.take().ok_or(ResolveError::Internal(
            "update typed without a computation type",
        ))?;
        let back = pending
            .take(Slot::Result)
            .first()
            .copied()
            .ok_or(ResolveError::Internal(
                "update typed without a result conversion",
            ))?;
        Ok(HirKind::Update(Box::new(Update {
            op,
            target: self.place_id(target)?,
            value,
            old: pending.take(Slot::Left),
            right: pending.take(Slot::Right),
            computation,
            back,
            postfix,
            stored_bits: typed.source_bits,
        })))
    }

    pub(super) fn place_id(&mut self, e: &Expr) -> Result<ExprId, ResolveError> {
        Ok(self.typed_expr(e)?.id)
    }

    pub(super) fn operand_id(
        &mut self,
        e: &Expr,
        steps: Vec<Step>,
    ) -> Result<ExprId, ResolveError> {
        let TypedExpr { typed, mut id } = self.typed_expr(e)?;
        let decays = self.ctypes.element(typed.c).is_some() || self.ctypes.is_function(typed.c);
        if let Some(value) = self.constexpr_values.get(&e.id).cloned() {
            let macros = self.hir[id].macros.clone();
            let c = value.c;
            let kind = self.constant_hir(e, value);
            id = self.add_node(e, c, Category::RValue, kind)?;
            self.hir[id].macros = macros;
        } else if let HirKind::LvalueCast { read, .. } = &self.hir[id].kind
            && let ExprKind::Cast { value, .. } = &unparenthesized(e).value
        {
            let read = read.clone();
            let operand = self.operand_id(value, read)?;
            let ty = self.rvalue_type(typed);
            let macros = self.hir[id].macros.clone();
            id = self.add_node(
                e,
                ty,
                Category::RValue,
                HirKind::Cast {
                    operand,
                    evaluations: Vec::new(),
                },
            )?;
            self.hir[id].macros = macros;
        } else if decays || typed.lvalue {
            let kind = if decays {
                HirKind::Decay(id)
            } else {
                HirKind::Load(id)
            };
            let ty = self.rvalue_type(typed);
            id = self.add_node(e, ty, Category::RValue, kind)?;
        }
        for step in steps {
            id = self.add_node(
                e,
                step.to,
                Category::RValue,
                HirKind::Convert { step, operand: id },
            )?;
        }
        Ok(id)
    }

    pub(super) fn slot_steps(&self, owner: NodeId, slot: Slot) -> Option<Vec<Step>> {
        self.recorded_expr(owner)
            .and_then(|id| self.hir.slot_steps(id, slot))
            .or_else(|| self.operand_conversions.get(&(owner, slot)).cloned())
    }
}

pub(super) fn rederived(e: &Site, value: &Value) -> Value {
    let kind = match &value.node.value {
        ValueKind::Aggregate { members, zero_fill } => ValueKind::Aggregate {
            members: members
                .iter()
                .map(|member| AggregateMember {
                    target: member.target,
                    value: rederived(e, &member.value),
                })
                .collect(),
            zero_fill: *zero_fill,
        },
        kind => kind.clone(),
    };
    Value {
        ty: value.ty.clone(),
        node: e.derive(kind),
    }
}
