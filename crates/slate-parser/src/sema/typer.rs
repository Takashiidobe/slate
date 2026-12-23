use super::atomic::{AtomicBuiltin, AtomicResult, FetchOp, atomic_builtin};
use super::builtins::{AlignBuiltin, ClangBuiltin, CustomBuiltin, DerivedSignature, FactBuiltin};
use super::ctype::convert::{CastKind, Conversion, ConversionContext};
use super::ctype::{CTypeKind, Extent, FloatKind, QualType, Qualifiers};
use super::expression::{
    SourceLocationBuiltin, VaBuiltin, cf_string_units, choose_expr_operands, constant_p_operand,
    source_location_builtin, va_builtin,
};
use super::hir::ExprId;
use super::hir_build::{BuiltinCallee, PendingCall};
use super::numeric::ResolveError;
use super::types::{Elaborator, TypeResolver};
use crate::ast::{
    DeclarationSpecifiers, Expr, ExprKind, InitDeclarator, Initializer, Span, Stmt, TypeName,
    TypeSpecifier,
};
use crate::compiler_args::CompilerFlavor;
use crate::const_expr::{AssignOp, BinaryOp, PostfixOp, UnaryOp};
use crate::diagnostics::Warning;
use crate::ir::{ConversionReason, NumericType, Type, TypeDefinitionKind, VaConvention, ValueKind};
use crate::target_info::TargetEnvironment;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) struct Typed {
    pub c: QualType,
    pub lvalue: bool,
    pub bits: Option<u32>,
    pub source_bits: Option<u32>,
}

#[derive(Clone, Copy)]
pub(super) struct TypedExpr {
    pub typed: Typed,
    pub id: ExprId,
}

impl Typed {
    pub(super) fn rvalue(c: QualType) -> Self {
        Self {
            c,
            lvalue: false,
            bits: None,
            source_bits: None,
        }
    }

    fn lvalue(c: QualType) -> Self {
        Self {
            c,
            lvalue: true,
            bits: None,
            source_bits: None,
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum StepKind {
    Arithmetic,
    Cast(CastKind),
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) struct Step {
    pub kind: StepKind,
    pub to: QualType,
    pub reason: ConversionReason,
}

impl Step {
    fn arithmetic(to: QualType, reason: ConversionReason) -> Self {
        Self {
            kind: StepKind::Arithmetic,
            to,
            reason,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(super) enum Slot {
    Left,
    Right,
    Operand,
    Then,
    Else,
    Result,
    CaseStart,
    CaseEnd,
    Argument(usize),
    Extent,
}

pub(super) type Lanes = Vec<Option<u32>>;

const UNTYPED: ResolveError = ResolveError::Unimplemented("expression without a typing rule");
const NON_SCALAR_CONDITION: ResolveError = ResolveError::Rejected("non-scalar condition");
const NOT_ASSIGNABLE: ResolveError = ResolveError::Rejected("expression is not assignable");
const NON_FUNCTION_CALLEE: ResolveError = ResolveError::Rejected("non-function callee");
const FLOAT_CLASS_ARITY: ResolveError = ResolveError::Rejected("float class builtin arity");
const COUNTED_BY_REF_ARGUMENT: ResolveError = ResolveError::Rejected(
    "'__builtin_counted_by_ref' argument must be a flexible array or pointer member",
);

#[derive(Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
enum OverloadRank {
    Exact,
    Promotion,
    Conversion,
    IncompatiblePointer,
    DroppedQualifiers,
    Ellipsis,
}

pub(super) struct CountedMember {
    pub(super) counter: Vec<usize>,
    pub(super) counter_type: QualType,
}
// the definition's own error is diagnosed where it is declared
const FAILED_DEFINITION: ResolveError = ResolveError::Unimplemented("type whose definition failed");

impl Elaborator<'_> {
    pub(super) fn typed(&mut self, e: &Expr) -> Result<Typed, ResolveError> {
        Ok(self.typed_expr(e)?.typed)
    }

    pub(super) fn recorded_expr(&self, node: crate::ast::NodeId) -> Option<ExprId> {
        self.typed_expressions.get(&node).map(|expr| expr.id)
    }

    pub(super) fn typed_expr(&mut self, e: &Expr) -> Result<TypedExpr, ResolveError> {
        if let Some(typed) = self.typed_expressions.get(&e.id) {
            return Ok(*typed);
        }
        let outer = std::mem::replace(
            &mut self.pending,
            super::hir_build::Pending::for_owner(e.id),
        );
        let typed = self.type_expression(e);
        let pending = std::mem::replace(&mut self.pending, outer);
        let typed = typed.inspect_err(|error| {
            if error.is_rejection() && self.rejected_at.is_none() {
                self.rejected_at = Some(Span {
                    id: e.id,
                    ..e.derive(())
                });
            }
        })?;
        self.build_hir(e, typed, pending)
    }

    pub(super) fn expression_type(&mut self, e: &Expr) -> Result<QualType, ResolveError> {
        Ok(self.typed(e)?.c)
    }
}

impl TypeResolver {
    pub(super) fn rvalue_type(&mut self, typed: Typed) -> QualType {
        let decays = self.ctypes.element(typed.c).is_some() || self.ctypes.is_function(typed.c);
        if !typed.lvalue && !decays && typed.source_bits.is_none() {
            return typed.c;
        }
        let c = self.ctypes.lvalue_conversion(typed.c);
        match typed.bits.or(typed.source_bits) {
            Some(bits) => {
                let c = self.ctypes.enum_underlying(c).unwrap_or(c);
                let target = self.target_info().clone();
                self.ctypes.integer_promotion(c, Some(bits), &target)
            }
            None => c,
        }
    }
}

impl Elaborator<'_> {
    pub(super) fn operand_type(&mut self, e: &Expr) -> Result<QualType, ResolveError> {
        let typed = self.typed(e)?;
        Ok(self.rvalue_type(typed))
    }

    pub(super) fn promoted(&mut self, c: QualType) -> QualType {
        let c = self.ctypes.enum_underlying(c).unwrap_or(c);
        let target = self.target_info().clone();
        self.ctypes.integer_promotion(c, None, &target)
    }

    pub(super) fn type_name(&mut self, ty: &TypeName) -> Result<QualType, ResolveError> {
        let provisional = std::mem::replace(&mut self.provisional_extents, true);
        let resolved = self.resolve_type_name(ty);
        self.provisional_extents = provisional;
        resolved
    }

    fn member_type(&self, record: QualType, name: &str) -> Option<(QualType, Option<u32>)> {
        self.member_path(record, name).map(|(_, c, bits)| (c, bits))
    }

    pub(super) fn member_path(
        &self,
        record: QualType,
        name: &str,
    ) -> Option<(Vec<usize>, QualType, Option<u32>)> {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
            return None;
        };
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.definitions[id.0 as usize].kind
        else {
            return None;
        };
        let types = self.record_fields.get(id)?;
        let quals = self.ctypes.quals(record);
        for (index, (field, member)) in fields.iter().zip(types).enumerate() {
            if field.name.as_deref() == Some(name) {
                return Some((vec![index], member.with(quals), field.bit_width));
            }
            if field.name.is_none()
                && let Some((mut path, found, bits)) = self.member_path(*member, name)
            {
                path.insert(0, index);
                return Some((path, found.with(quals), bits));
            }
        }
        None
    }

    fn member_counter(&self, record: QualType, name: &str) -> Option<Option<String>> {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
            return None;
        };
        let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &self.definitions[id.0 as usize].kind
        else {
            return None;
        };
        let types = self.record_fields.get(id)?;
        let counters = self.field_counters.get(id)?;
        for ((field, member), counter) in fields.iter().zip(types).zip(counters) {
            if field.name.as_deref() == Some(name) {
                return Some(counter.clone());
            }
            if field.name.is_none()
                && let Some(found) = self.member_counter(*member, name)
            {
                return Some(found);
            }
        }
        None
    }

    pub(super) fn counted_by_ref(
        &mut self,
        argument: &Expr,
    ) -> Result<Option<CountedMember>, ResolveError> {
        let mut member = argument;
        while let ExprKind::Paren(inner) = &member.value {
            member = inner;
        }
        let ExprKind::Member { base, field, arrow } = &member.value else {
            return Err(COUNTED_BY_REF_ARGUMENT);
        };
        let c = self.expression_type(member)?;
        if self.ctypes.pointee(c).is_none() && self.ctypes.element(c).is_none() {
            return Err(COUNTED_BY_REF_ARGUMENT);
        }
        let record = if *arrow {
            let pointer = self.operand_type(base)?;
            self.ctypes.pointee(pointer).ok_or(ResolveError::Internal(
                "member reference base is not a pointer",
            ))?
        } else {
            self.expression_type(base)?
        };
        let Some(counter) = self.member_counter(record, &field.value).flatten() else {
            return Ok(None);
        };
        let record = self.ctypes.unqualified(record);
        let (counter, counter_type, _) =
            self.member_path(record, &counter)
                .ok_or(ResolveError::Rejected(
                    "'counted_by' names an unknown member",
                ))?;
        Ok(Some(CountedMember {
            counter,
            counter_type,
        }))
    }

    pub(super) fn declarator_type(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &InitDeclarator,
    ) -> Result<QualType, ResolveError> {
        if matches!(specifiers.ty, TypeSpecifier::Inferred)
            && let Some(Initializer::Expr(expr)) = &declarator.initializer
            && let Ok(value) = self.expression_type(expr)
            && let Ok((base, _)) = self.inferred_base(&declarator.declarator, value)
        {
            self.inferred = Some(base);
        }
        let resolved =
            self.resolve_declarator(specifiers, &declarator.declarator, &declarator.attributes);
        self.inferred = None;
        resolved
    }

    pub(super) fn completed_array(
        &mut self,
        resolved: QualType,
        initializer: Option<&Initializer>,
    ) -> QualType {
        let Some((element, Extent::Incomplete)) = self.ctypes.element(resolved) else {
            return resolved;
        };
        let length = match initializer {
            Some(Initializer::Expr(expr)) => match self.expression_type(expr) {
                Ok(c) => match self.ctypes.element(c) {
                    Some((_, Extent::Fixed(length))) => Some(length),
                    _ => None,
                },
                _ => None,
            },
            Some(Initializer::List(items)) => self.inferred_array_length(element, items).ok(),
            None => None,
        };
        match length {
            Some(length) => self.ctypes.qual(CTypeKind::Array {
                element,
                extent: Extent::Fixed(length),
            }),
            None => resolved,
        }
    }

    pub(super) fn swizzle(
        &mut self,
        vector: QualType,
        field: &str,
    ) -> Result<(QualType, Lanes), ResolveError> {
        let CTypeKind::Vector {
            element,
            lanes,
            bytes,
            scalable: _,
            ..
        } = *self.ctypes.canonical_kind(vector)
        else {
            return Err(ResolveError::Internal("expected vector"));
        };
        let mask = super::expression::swizzle_lanes(field, lanes)
            .ok_or(ResolveError::Rejected("illegal vector component name"))?;
        let width = u32::try_from(mask.len())
            .map_err(|_| ResolveError::Rejected("illegal vector component name"))?;
        let c = if width == 1 {
            element
        } else {
            self.ctypes.qual(CTypeKind::Vector {
                element,
                lanes: width,
                bytes: bytes / u64::from(lanes) * u64::from(width),
                scalable: None,
            })
        };
        Ok((c.with(self.ctypes.quals(vector)), mask))
    }

    pub(super) fn shuffle(
        &mut self,
        left: QualType,
        right: QualType,
        indices: &[Expr],
    ) -> Result<(QualType, Option<Lanes>), ResolveError> {
        let CTypeKind::Vector {
            element,
            lanes,
            bytes,
            scalable: _,
            ..
        } = *self.ctypes.canonical_kind(left)
        else {
            return Err(ResolveError::Rejected("shuffle builtin operand type"));
        };
        if indices.is_empty() {
            let CTypeKind::Vector {
                element: mask_element,
                lanes: mask_lanes,
                scalable: _,
                ..
            } = *self.ctypes.canonical_kind(right)
            else {
                return Err(ResolveError::Rejected("shuffle builtin mask type"));
            };
            if !self.ctypes.is_integer(mask_element) || mask_lanes != lanes {
                return Err(ResolveError::Rejected("shuffle builtin mask type"));
            }
            return Ok((left, None));
        }
        if !self.ctypes.compatible_unqualified(left, right) {
            return Err(ResolveError::Rejected("shuffle builtin operand types"));
        }
        let mut mask = Vec::with_capacity(indices.len());
        for index in indices {
            let index = self.constant_integer(index)?;
            let lane = u32::try_from(&index).ok();
            if index != num_bigint::BigInt::from(-1) && !lane.is_some_and(|lane| lane < lanes * 2) {
                return Err(ResolveError::Rejected("shuffle builtin lane index"));
            }
            mask.push(lane);
        }
        let width = u32::try_from(mask.len())
            .map_err(|_| ResolveError::Rejected("shuffle builtin lane count"))?;
        let c = self.ctypes.qual(CTypeKind::Vector {
            element,
            lanes: width,
            bytes: bytes / u64::from(lanes) * u64::from(width),
            scalable: None,
        });
        Ok((c, Some(mask)))
    }
}

impl TypeResolver {
    pub(super) fn gcc_shuffle(
        &mut self,
        left: QualType,
        right: Option<QualType>,
        mask: QualType,
    ) -> Result<QualType, ResolveError> {
        let CTypeKind::Vector { lanes, .. } = *self.ctypes.canonical_kind(left) else {
            return Err(ResolveError::Rejected("shuffle builtin operand type"));
        };
        if right.is_some_and(|right| !self.ctypes.compatible_unqualified(left, right)) {
            return Err(ResolveError::Rejected("shuffle builtin operand types"));
        }
        let CTypeKind::Vector {
            element: mask_element,
            lanes: mask_lanes,
            scalable: None,
            ..
        } = *self.ctypes.canonical_kind(mask)
        else {
            return Err(ResolveError::Rejected("shuffle builtin mask type"));
        };
        if !self.ctypes.is_integer(mask_element) || mask_lanes != lanes {
            return Err(ResolveError::Rejected("shuffle builtin mask type"));
        }
        Ok(self.ctypes.unqualified(left))
    }

    pub(super) fn vector_element(&self, vector: QualType) -> Option<QualType> {
        match self.ctypes.canonical_kind(vector) {
            CTypeKind::Vector {
                element,
                scalable: _,
                ..
            } => Some(*element),
            _ => None,
        }
    }
}

impl Elaborator<'_> {
    fn vector_select_type(
        &mut self,
        tested: QualType,
        left: QualType,
        right: QualType,
    ) -> Result<QualType, ResolveError> {
        let c = if self.ctypes.is_vector(left) {
            self.ctypes.unqualified(left)
        } else if self.ctypes.is_vector(right) {
            self.ctypes.unqualified(right)
        } else {
            return Err(ResolveError::Rejected(
                "vector condition requires vector operands",
            ));
        };
        let shape = |kind: &CTypeKind| match kind {
            CTypeKind::Vector { lanes, bytes, .. } => Some((*lanes, *bytes)),
            _ => None,
        };
        if shape(self.ctypes.canonical_kind(tested)) != shape(self.ctypes.canonical_kind(c)) {
            return Err(ResolveError::Rejected(
                "vector condition and operands differ in shape",
            ));
        }
        Ok(c)
    }

    fn type_expression(&mut self, e: &Expr) -> Result<Typed, ResolveError> {
        Ok(match &e.value {
            ExprKind::Paren(inner) => {
                let typed = self.typed(inner)?;
                self.pend_selection(inner.id);
                typed
            }
            ExprKind::Identifier(name) if super::expression::predefined_function_name(name) => {
                let length = self.predefined_name(name).len() as u64 + 1;
                let element = self.ctypes.qual(CTypeKind::Char);
                Typed::lvalue(self.ctypes.qual(CTypeKind::Array {
                    element,
                    extent: Extent::Fixed(length),
                }))
            }
            ExprKind::Identifier(_) if self.overload_candidates.contains_key(&e.id) => {
                return Err(self.overload_errors.get(&e.id).cloned().unwrap_or(
                    ResolveError::Unimplemented("overloaded function used outside a call"),
                ));
            }
            ExprKind::Identifier(_) if let Some(signature) = self.library_function_value(e) => {
                Typed::lvalue(signature)
            }
            ExprKind::Identifier(_) if self.unbound_builtin_name(e) => {
                return Err(ResolveError::Rejected(
                    "builtin functions must be directly called",
                ));
            }
            ExprKind::Identifier(_) => match self.object(e) {
                Some(c) => Typed::lvalue(c),
                None => Typed::rvalue(self.constant(e).ok_or(UNTYPED)?.c),
            },
            ExprKind::IntegerLiteral(_) | ExprKind::FloatLiteral(_) | ExprKind::BoolLiteral(_) => {
                let target = self.target_info().clone();
                let features = self.features();
                Typed::rvalue(self.literal_type(&target, features, e)?)
            }
            ExprKind::CharLiteral(literal) => Typed::rvalue(self.character_constant(literal)?.0),
            ExprKind::StringLiteral(literal) => Typed::lvalue(self.string_type(literal)),
            ExprKind::NullPtrLiteral => Typed::rvalue(self.ctypes.qual(CTypeKind::NullPtr)),
            ExprKind::StaticAssert(_) => Typed::rvalue(self.ctypes.qual(CTypeKind::Void)),
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                let controlling = match controlling {
                    crate::ast::GenericControl::Type { ty } => self.type_name(ty)?,
                    crate::ast::GenericControl::Expr(expr) => {
                        let typed = self.typed(expr)?;
                        self.ctypes.lvalue_conversion(typed.c)
                    }
                };
                let selected = self.select_association(controlling, associations)?;
                let typed = self.typed(selected)?;
                self.pend_selection(selected.id);
                typed
            }
            ExprKind::Unary {
                op: UnaryOp::Deref,
                operand,
            } => {
                let pointer = self.operand_type(operand)?;
                let pointee = self
                    .ctypes
                    .pointee(pointer)
                    .ok_or(ResolveError::Rejected("indirection of a non-pointer"))?;
                if self.flavor().is_msvc() && self.ctypes.is_void(pointee) {
                    return Err(ResolveError::Rejected("indirection of a void pointer"));
                }
                Typed::lvalue(pointee)
            }
            ExprKind::Unary {
                op: UnaryOp::AddrOf,
                operand,
            } => {
                let typed = self.typed(operand)?;
                self.addressable(operand, typed)?;
                Typed::rvalue(self.ctypes.pointer(typed.c))
            }
            ExprKind::Unary {
                op: op @ (UnaryOp::Plus | UnaryOp::Minus | UnaryOp::BitNot),
                operand,
            } => {
                let c = self.operand_type(operand)?;
                let c = if self.vector_element(c).is_some() {
                    c
                } else if *op == UnaryOp::Plus && !self.ctypes.is_arithmetic(c) {
                    return Err(ResolveError::Rejected("non-numeric unary plus"));
                } else {
                    self.promoted(c)
                };
                if *op != UnaryOp::Plus {
                    super::numeric::unary_rule(*op, &self.ir_type(c))?;
                }
                let promotion = Step::arithmetic(c, ConversionReason::Promotion);
                self.record_steps(e, Slot::Operand, vec![promotion]);
                Typed::rvalue(c)
            }
            ExprKind::Unary {
                op: UnaryOp::Not,
                operand,
            } => {
                let c = self.operand_type(operand)?;
                if self.vector_element(c).is_some() {
                    Typed::rvalue(self.binary_types(BinaryOp::Equal, c, c)?.result)
                } else if !self.ctypes.is_scalar(c) {
                    return Err(NON_SCALAR_CONDITION);
                } else if self.flavor().is_msvc() {
                    Typed::rvalue(self.ctypes.qual(CTypeKind::Bool))
                } else {
                    Typed::rvalue(self.ctypes.int())
                }
            }
            ExprKind::Unary {
                op: UnaryOp::PreIncrement | UnaryOp::PreDecrement,
                operand,
            }
            | ExprKind::Postfix { operand, .. } => {
                let decrement = matches!(
                    e.value,
                    ExprKind::Unary {
                        op: UnaryOp::PreDecrement,
                        ..
                    } | ExprKind::Postfix {
                        op: PostfixOp::Decrement,
                        ..
                    }
                );
                let op = if decrement {
                    BinaryOp::Sub
                } else {
                    BinaryOp::Add
                };
                let one = self.ctypes.int();
                let updated = self.record_update(e, operand, op, one)?;
                if matches!(e.value, ExprKind::Postfix { .. }) && !self.flavor().is_gcc() {
                    updated
                } else {
                    self.stored_to(operand, updated)?
                }
            }
            ExprKind::Assign {
                op,
                target,
                value: value_expr,
            } => {
                let value = self.operand_type(value_expr)?;
                let assigned = if *op == AssignOp::Assign {
                    let typed = self.modifiable_target(target)?;
                    self.record_assignment(e, value_expr, value, typed.c)?;
                    Typed::rvalue(self.ctypes.unqualified(typed.c))
                } else {
                    let op = super::expression::assignment_operator(*op)?;
                    self.record_update(e, target, op, value)?
                };
                self.stored_to(target, assigned)?
            }
            ExprKind::Comma { left, right } => {
                self.typed(left)?;
                Typed::rvalue(self.operand_type(right)?)
            }
            ExprKind::Cast { ty, value } => {
                let source = self.typed(value)?;
                let to = self.bound_type_name(ty)?;
                let to = self.ctypes.unqualified(to);
                let from = self.operand_type(value)?;
                if self.union_cast_member(to, from)?.is_none() && !self.ctypes.is_void(to) {
                    self.record_explicit_cast(e, value, from, to)?;
                }
                if self.features().ms_extensions
                    && source.lvalue
                    && source.bits.is_none()
                    && self.ctypes.is_scalar(source.c)
                    && self.ctypes.is_scalar(to)
                    && let Ok(from_layout) = self.storage(self.ir_type(source.c))
                    && let Ok(to_layout) = self.storage(self.ir_type(to))
                    && to_layout.size_bytes <= from_layout.size_bytes
                {
                    Typed::lvalue(to)
                } else {
                    Typed::rvalue(to)
                }
            }
            ExprKind::CompoundLiteral { ty, initializer } => {
                let resolved = self.bound_type_name(ty)?;
                let c = match self.ctypes.element(resolved) {
                    Some((element, Extent::Incomplete)) => {
                        let length = self.inferred_array_length(element, initializer)?;
                        self.ctypes
                            .qual(CTypeKind::Array {
                                element,
                                extent: Extent::Fixed(length),
                            })
                            .with(self.ctypes.quals(resolved))
                    }
                    _ => resolved,
                };
                Typed::lvalue(c)
            }
            ExprKind::Index { base, index } => {
                let typed = self.typed(base)?;
                if let Some(element) = self.vector_element(typed.c) {
                    let index = self.operand_type(index)?;
                    if !self.ctypes.is_integer(index) {
                        return Err(ResolveError::Rejected("vector index is not an integer"));
                    }
                    return Ok(if typed.lvalue {
                        Typed::lvalue(element.with(self.ctypes.quals(typed.c)))
                    } else {
                        Typed::rvalue(element)
                    });
                }
                let base = self.rvalue_type(typed);
                let index = self.operand_type(index)?;
                let (pointer, index) = if self.ctypes.is_pointer(base) {
                    (base, index)
                } else {
                    (index, base)
                };
                let element = self.ctypes.pointee(pointer).ok_or(ResolveError::Rejected(
                    "subscripted value is not an array, pointer, or vector",
                ))?;
                self.pointer_offset(pointer, index)?;
                let amount = vec![self.promotion(index)];
                let facts = if pointer == base {
                    BinaryFacts::new(Vec::new(), amount, pointer)
                } else {
                    BinaryFacts::new(amount, Vec::new(), pointer)
                };
                self.record_binary(e, facts);
                Typed::lvalue(element)
            }
            ExprKind::Member { base, field, arrow } => {
                let (record, lvalue) = if *arrow {
                    let pointer = self.operand_type(base)?;
                    let record = self.ctypes.pointee(pointer).ok_or(ResolveError::Rejected(
                        "member reference base is not a pointer",
                    ))?;
                    (record, true)
                } else {
                    let typed = self.typed(base)?;
                    (typed.c, typed.lvalue)
                };
                if self.vector_element(record).is_some() {
                    let (c, mask) = self.swizzle(record, &field.value)?;
                    let mut seen = Vec::with_capacity(mask.len());
                    let assignable = mask.iter().all(|lane| match lane {
                        Some(lane) if !seen.contains(lane) => {
                            seen.push(*lane);
                            true
                        }
                        _ => false,
                    });
                    return Ok(Typed {
                        c,
                        lvalue: lvalue && assignable,
                        bits: None,
                        source_bits: None,
                    });
                }
                let Some((c, bits)) = self.member_type(record, &field.value) else {
                    return Err(ResolveError::Rejected(if self.is_complete_record(record) {
                        "unknown member"
                    } else {
                        "member of incomplete or non-record"
                    }));
                };
                Typed {
                    c,
                    lvalue,
                    bits,
                    source_bits: None,
                }
            }
            ExprKind::Binary {
                op,
                left: left_expr,
                right: right_expr,
            } => {
                let left = self.operand_type(left_expr)?;
                let right = self.operand_type(right_expr)?;
                let (result, facts) = self.binary_type(*op, left, right)?;
                match facts {
                    Some(facts) => self.record_binary(e, facts),
                    None if matches!(op, BinaryOp::And | BinaryOp::Or) => {}
                    None => self.record_pointer_comparison(
                        e,
                        *op,
                        (left_expr, left),
                        (right_expr, right),
                    )?,
                }
                Typed::rvalue(result)
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let tested = self.operand_type(condition)?;
                if self.vector_element(tested).is_some() {
                    let then_value = then_value.as_ref().ok_or(ResolveError::Rejected(
                        "vector condition without a middle operand",
                    ))?;
                    let left = self.operand_type(then_value)?;
                    let right = self.operand_type(else_value)?;
                    let c = self.vector_select_type(tested, left, right)?;
                    let reason = ConversionReason::UsualArith;
                    for (slot, arm, from) in [
                        (Slot::Then, then_value, left),
                        (Slot::Else, else_value, right),
                    ] {
                        if self.ctypes.is_vector(from) {
                            self.record_cast(e, slot, arm, from, c, reason)?;
                        } else {
                            self.record_steps(e, slot, Vec::new());
                        }
                    }
                    return Ok(Typed::rvalue(c));
                }
                if !self.ctypes.is_scalar(tested) {
                    return Err(NON_SCALAR_CONDITION);
                }
                let left = match then_value {
                    Some(then_value) => self.operand_type(then_value)?,
                    None => tested,
                };
                let right = self.operand_type(else_value)?;
                let then_value: &Expr = match then_value {
                    Some(then_value) => then_value,
                    None => condition,
                };
                let lp = self.ctypes.is_pointer(left);
                let rp = self.ctypes.is_pointer(right);
                let reason = ConversionReason::UsualArith;
                if self.ctypes.is_void(left) || self.ctypes.is_void(right) {
                    Typed::rvalue(self.ctypes.qual(CTypeKind::Void))
                } else if self.ctypes.is_arithmetic(left) && self.ctypes.is_arithmetic(right) {
                    let left = self.promoted(left);
                    let right = self.promoted(right);
                    let c = self.arithmetic_type(left, right)?;
                    let promotion = ConversionReason::Promotion;
                    let then_steps = vec![
                        Step::arithmetic(left, promotion),
                        Step::arithmetic(c, reason),
                    ];
                    let else_steps = vec![
                        Step::arithmetic(right, promotion),
                        Step::arithmetic(c, reason),
                    ];
                    self.record_steps(e, Slot::Then, then_steps);
                    self.record_steps(e, Slot::Else, else_steps);
                    Typed::rvalue(c)
                } else if lp && rp {
                    let (merged, _) =
                        self.conditional_pointers(then_value, left, else_value, right)?;
                    self.record_cast(e, Slot::Then, then_value, left, merged, reason)?;
                    self.record_cast(e, Slot::Else, else_value, right, merged, reason)?;
                    Typed::rvalue(merged)
                } else if lp {
                    self.record_steps(e, Slot::Then, Vec::new());
                    self.record_cast(e, Slot::Else, else_value, right, left, reason)?;
                    Typed::rvalue(left)
                } else if rp {
                    self.record_cast(e, Slot::Then, then_value, left, right, reason)?;
                    self.record_steps(e, Slot::Else, Vec::new());
                    Typed::rvalue(right)
                } else if self.ctypes.compatible_unqualified(left, right) {
                    self.record_steps(e, Slot::Then, Vec::new());
                    self.record_steps(e, Slot::Else, Vec::new());
                    Typed::rvalue(left)
                } else {
                    return Err(ResolveError::Rejected(
                        "conditional operands have incompatible types",
                    ));
                }
            }
            ExprKind::Block(_) => {
                return Err(ResolveError::Internal("block literal was not checked"));
            }
            ExprKind::Call { callee, arguments } => self.call_type(e, callee, arguments)?,
            ExprKind::SizeOfType { ty } | ExprKind::AlignOf { ty, .. } => {
                let resolved = self.bound_type_name(ty)?;
                let sizeof = matches!(e.value, ExprKind::SizeOfType { .. });
                self.layout_query(resolved, sizeof, self.ctypes.quals(resolved).is_atomic)?;
                let target = self.target_info().clone();
                Typed::rvalue(self.ctypes.size_type(&target))
            }
            ExprKind::SizeOfExpr(operand) | ExprKind::AlignOfExpr(operand, _) => {
                self.operand_layout(operand, matches!(e.value, ExprKind::SizeOfExpr(_)))?;
                let target = self.target_info().clone();
                Typed::rvalue(self.ctypes.size_type(&target))
            }
            ExprKind::MaxOf { ty } | ExprKind::MinOf { ty } => {
                let c = self.type_name(ty)?;
                if !self.ctypes.is_integer(c) {
                    return Err(ResolveError::Rejected(
                        "integer type limit requires an integer type",
                    ));
                }
                let c = self.ctypes.unqualified(c);
                let underlying = match self.ctypes.canonical_kind(c) {
                    CTypeKind::Enum(_) => {
                        self.ctypes
                            .enum_underlying(c)
                            .ok_or(ResolveError::Rejected(
                                "integer type limit of an incomplete enum",
                            ))?
                    }
                    _ => c,
                };
                let ty = self.ir_type(underlying);
                let maximum = matches!(e.value, ExprKind::MaxOf { .. });
                let value = match ty {
                    Type::Bool => crate::ir::Number::Bool(maximum),
                    Type::Numeric(NumericType::Integer { width, signed, .. }) => {
                        let magnitude =
                            num_bigint::BigInt::from(1u8) << (width - u32::from(signed));
                        let value = if maximum {
                            magnitude - 1u8
                        } else if signed {
                            -magnitude
                        } else {
                            num_bigint::BigInt::from(0u8)
                        };
                        super::fold::integer_number(&ty, value)
                    }
                    _ => return Err(ResolveError::Internal("integer type limit representation")),
                };
                let value = self.operand(&super::hir::Site::new(e), c, ValueKind::Constant(value));
                self.pend_constant(value);
                Typed::rvalue(c)
            }
            ExprKind::CountOfType { ty } => {
                let resolved = self.bound_type_name(ty)?;
                self.count_extent(resolved)?;
                let target = self.target_info().clone();
                Typed::rvalue(self.ctypes.size_type(&target))
            }
            ExprKind::CountOfExpr(operand) => {
                let c = self.count_operand(operand)?;
                self.count_extent(c)?;
                let target = self.target_info().clone();
                Typed::rvalue(self.ctypes.size_type(&target))
            }
            ExprKind::OffsetOf { ty, member } => {
                let resolved = self.resolve_type_name(ty)?;
                let ty = self.object_type(resolved, "void offsetof")?;
                let path = self.offsetof_member(ty, member)?;
                for (index, _) in path.runtime_indices {
                    let index = self.operand_type(index)?;
                    if !self.ctypes.is_integer(index) {
                        return Err(ResolveError::Rejected("offsetof index is not an integer"));
                    }
                }
                let target = self.target_info().clone();
                Typed::rvalue(self.ctypes.size_type(&target))
            }
            ExprKind::TypesCompatible { .. } => Typed::rvalue(self.ctypes.int()),
            ExprKind::LabelAddress(_) => {
                let void = self.ctypes.qual(CTypeKind::Void);
                Typed::rvalue(self.ctypes.pointer(void))
            }
            ExprKind::BitCast { ty, value } => {
                let from = self.operand_type(value)?;
                let to = self.type_name(ty)?;
                let target = self
                    .layout(to)
                    .ok_or(ResolveError::Rejected("bit cast to void"))?;
                if matches!(target, Type::VariableArray { .. }) {
                    return Err(ResolveError::Rejected(
                        "bit cast to a variable length array",
                    ));
                }
                if self.storage(target)?.size_bytes != self.storage(self.ir_type(from))?.size_bytes
                {
                    return Err(ResolveError::Rejected(
                        "bit cast between types of different sizes",
                    ));
                }
                Typed::rvalue(to)
            }
            ExprKind::ConvertVector { ty, value } => {
                let from = self.operand_type(value)?;
                let to = self.type_name(ty)?;
                let lanes = |c| match self.ctypes.canonical_kind(c) {
                    CTypeKind::Vector {
                        lanes, scalable: _, ..
                    } => Ok(*lanes),
                    _ => Err(ResolveError::Rejected("expected a vector operand")),
                };
                if lanes(from)? != lanes(to)? {
                    return Err(ResolveError::Rejected(
                        "convertvector operands differ in lane count",
                    ));
                }
                Typed::rvalue(to)
            }
            ExprKind::VaArg { list, ty } => {
                let typed = self.typed(list)?;
                let list_type = self.ir_type(typed.c);
                let valid = self.is_va_list(&list_type)
                    || self.ms_va_convention() == VaConvention::Win64
                        && self.is_ms_va_list(typed.c);
                if !typed.lvalue || !valid {
                    return Err(ResolveError::Rejected("va_arg of non-va_list"));
                }
                let to = self.bound_type_name(ty)?;
                let object = self.object_type(to, "va_arg of void")?;
                self.storage(object)?;
                Typed::rvalue(to)
            }
            ExprKind::Unary {
                op: op @ (UnaryOp::Real | UnaryOp::Imag),
                operand,
            } => {
                let typed = self.typed(operand)?;
                let complex = matches!(self.ctypes.canonical_kind(typed.c), CTypeKind::Complex(_));
                if typed.lvalue && complex {
                    let quals = self.ctypes.quals(typed.c);
                    Typed::lvalue(self.ctypes.arithmetic_component(typed.c).with(quals))
                } else if typed.lvalue && *op == UnaryOp::Real && self.ctypes.is_arithmetic(typed.c)
                {
                    typed
                } else {
                    let c = self.rvalue_type(typed);
                    if complex {
                        Typed::rvalue(self.ctypes.arithmetic_component(c))
                    } else if self.ctypes.is_arithmetic(c) {
                        self.record_steps(e, Slot::Operand, Vec::new());
                        Typed::rvalue(c)
                    } else {
                        return Err(ResolveError::Rejected("non-numeric operand"));
                    }
                }
            }
            ExprKind::StatementExpression(body) => {
                if self.function_names.is_none() {
                    return Err(ResolveError::Rejected(
                        "statement expression outside a function",
                    ));
                }
                match super::expression::statement_expression_parts(body) {
                    (_, _, Some(result), _) => Typed::rvalue(self.operand_type(result)?),
                    _ => Typed::rvalue(self.ctypes.qual(CTypeKind::Void)),
                }
            }
        })
    }

    pub(super) fn chosen_expr<'e>(
        &mut self,
        callee: &Expr,
        arguments: &'e [Expr],
    ) -> Result<&'e Expr, ResolveError> {
        let (condition, when_true, when_false) = choose_expr_operands(callee, arguments)
            .ok_or(ResolveError::Internal("__builtin_choose_expr"))?;
        let taken = self.constant_integer(condition)?;
        Ok(if taken.sign() == num_bigint::Sign::NoSign {
            when_false
        } else {
            when_true
        })
    }

    fn call_type(
        &mut self,
        e: &Expr,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Result<Typed, ResolveError> {
        if let Some(builtin) = atomic_builtin(callee) {
            self.pend_builtin(BuiltinCallee::Atomic(builtin), None);
            return self.atomic_type(e, builtin, arguments);
        }
        if let Some(operand) = constant_p_operand(callee, arguments) {
            let typed = self.typed(operand)?;
            if self.ctypes.is_void(typed.c) && !self.dialect().flavor().is_clang() {
                return Err(ResolveError::Rejected(
                    "void argument to __builtin_constant_p",
                ));
            }
            self.pend_builtin(BuiltinCallee::ConstantP, None);
            return Ok(Typed::rvalue(self.ctypes.int()));
        }
        if arguments.is_empty()
            && let Some(builtin) = source_location_builtin(callee)
        {
            self.pend_builtin(BuiltinCallee::SourceLocation(builtin), None);
            return Ok(Typed::rvalue(match builtin {
                SourceLocationBuiltin::Line | SourceLocationBuiltin::Column => self.ctypes.int(),
                _ => {
                    let char_type = self.ctypes.qual(CTypeKind::Char);
                    self.ctypes.pointer(char_type)
                }
            }));
        }
        if choose_expr_operands(callee, arguments).is_some() {
            let chosen = self.chosen_expr(callee, arguments)?;
            let typed = self.typed(chosen)?;
            self.pend_selection(chosen.id);
            return Ok(typed);
        }
        if let Some((builtin, microsoft)) = va_builtin(callee) {
            if microsoft && !self.has_ms_va_list() {
                return Err(ResolveError::Rejected(
                    "this builtin is only available on x86-64 and aarch64 targets",
                ));
            }
            let lists = match (builtin, arguments) {
                (VaBuiltin::Start, [list] | [list, _]) | (VaBuiltin::End, [list]) => {
                    std::slice::from_ref(list)
                }
                (VaBuiltin::Copy, lists @ [_, _]) => lists,
                _ => return Err(ResolveError::Rejected("va builtin argument count")),
            };
            if matches!(builtin, VaBuiltin::Start) {
                self.va_start_context(microsoft)?;
            }
            for list in lists {
                let typed = self.typed(list)?;
                let valid = if microsoft {
                    self.is_ms_va_list(typed.c)
                } else {
                    let ty = self.ir_type(typed.c);
                    self.is_va_list(&ty)
                };
                if !typed.lvalue || !valid {
                    return Err(ResolveError::Rejected("va builtin on non-va_list"));
                }
            }
            self.pend_builtin(BuiltinCallee::Va { builtin, microsoft }, None);
            return Ok(Typed::rvalue(self.ctypes.qual(CTypeKind::Void)));
        }
        let builtin = self.resolve_builtin_callee(callee, arguments, true);
        if let Some((builtin, _)) = builtin
            && let Some(fact) = super::builtins::fact_builtin(builtin)
        {
            self.pend_builtin(
                BuiltinCallee::Fact {
                    fact,
                    name: builtin.name,
                },
                None,
            );
            return self.fact_builtin_type(builtin, fact, arguments);
        }
        if let Some((builtin, _)) = builtin
            && let Some(custom) = super::builtins::custom_builtin(builtin)
        {
            self.pend_builtin(
                BuiltinCallee::Custom {
                    custom,
                    name: builtin.name,
                },
                None,
            );
            return self.custom_builtin_type(e, builtin, custom, arguments);
        }
        let signature = match self.builtin_call_signature(callee, arguments)? {
            Some((builtin, signature)) => {
                self.pend_builtin(BuiltinCallee::Clang(builtin), Some(signature));
                signature
            }
            None => {
                let signature = self.callee_signature(callee, arguments)?;
                match builtin {
                    Some((builtin, _)) => self.pend_builtin(BuiltinCallee::Clang(builtin), None),
                    None => self.pend_call(PendingCall::Function(signature)),
                }
                signature
            }
        };
        let (returned, parameters, variadic, prototyped) = self
            .ctypes
            .function_parts(signature)
            .ok_or(NON_FUNCTION_CALLEE)?;
        if prototyped
            && (arguments.len() < parameters.len()
                || (!variadic && arguments.len() != parameters.len()))
        {
            return Err(ResolveError::Rejected("call argument count"));
        }
        if self.is_incomplete_record(returned) {
            return Err(ResolveError::Rejected(
                "calling function with incomplete return type",
            ));
        }
        let parameters = parameters.to_vec();
        for (index, argument) in arguments.iter().enumerate() {
            let incomplete = parameters
                .get(index)
                .is_some_and(|parameter| self.is_incomplete_record(*parameter))
                || self
                    .operand_type(argument)
                    .is_ok_and(|argument| self.is_incomplete_record(argument));
            if incomplete {
                return Err(ResolveError::Rejected("argument type is incomplete"));
            }
            if let Some(&parameter) = parameters.get(index) {
                self.record_argument(e, index, argument, parameter)?;
            } else {
                let from = self.operand_type(argument)?;
                let promoted = self.ctypes.enum_underlying(from).unwrap_or(from);
                let target = self.target_info().clone();
                let to = self.ctypes.default_promotion(promoted, &target);
                let reason = ConversionReason::Vararg;
                self.record_casts(e, Slot::Argument(index), argument, from, &[to], reason)?;
            }
        }
        Ok(Typed::rvalue(returned))
    }

    fn builtin_call_signature(
        &mut self,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Result<Option<(&'static ClangBuiltin, QualType)>, ResolveError> {
        if let Some((builtin, _)) = self.builtin_callee(callee, arguments) {
            let signature = match super::builtins::derived_signature(builtin) {
                Some(derived) => {
                    let first = match (derived, arguments.first()) {
                        (DerivedSignature::Declared, _) | (_, None) => None,
                        (_, Some(argument)) => {
                            let typed = self.typed(argument)?;
                            Some(self.ctypes.lvalue_conversion(typed.c))
                        }
                    };
                    let second = if derived == DerivedSignature::Rotate {
                        match arguments.get(1) {
                            Some(argument) => Some(self.operand_type(argument)?),
                            None => None,
                        }
                    } else {
                        None
                    };
                    Some(self.derived_signature(
                        builtin,
                        derived,
                        arguments.len(),
                        first,
                        second,
                    )?)
                }
                None => self.builtin_signature(builtin),
            };
            if let Some(signature) = signature {
                return Ok(Some((builtin, signature)));
            }
        }
        Ok(None)
    }

    fn callee_signature(
        &mut self,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Result<QualType, ResolveError> {
        self.resolve_overload(callee, arguments)?;
        let pointer = self.operand_type(callee)?;
        self.ctypes
            .pointee(pointer)
            .or_else(|| self.ctypes.block_pointee(pointer))
            .filter(|&signature| self.ctypes.is_function(signature))
            .ok_or(NON_FUNCTION_CALLEE)
    }

    fn resolve_overload(&mut self, callee: &Expr, arguments: &[Expr]) -> Result<(), ResolveError> {
        let mut named = callee;
        while let ExprKind::Paren(inner) = &named.value {
            named = inner;
        }
        let Some(candidates) = self.overload_candidates.get(&named.id).cloned() else {
            return Ok(());
        };
        let mut viable = Vec::new();
        for candidate in candidates {
            let Some(signature) = self.entities.ty(&candidate) else {
                continue;
            };
            if let Some(ranks) = self.overload_ranks(signature, arguments)? {
                viable.push((candidate, ranks));
            }
        }
        let better =
            |(a, a_ranks): &(crate::ir::BindingId, Vec<OverloadRank>),
             (b, b_ranks): &(crate::ir::BindingId, Vec<OverloadRank>)| {
                let no_worse = a_ranks.iter().zip(b_ranks).all(|(a, b)| a <= b);
                no_worse
                    && (a_ranks.iter().zip(b_ranks).any(|(a, b)| a < b)
                        || (self.passes_object_size.contains(a)
                            && !self.passes_object_size.contains(b)))
            };
        let best = viable.iter().find(|candidate| {
            viable
                .iter()
                .all(|other| other.0 == candidate.0 || better(candidate, other))
        });
        let error = match best {
            None if viable.is_empty() => Some(ResolveError::Rejected(
                "no matching function for call to overloaded function",
            )),
            None => Some(ResolveError::Rejected(
                "call to overloaded function is ambiguous",
            )),
            Some((chosen, _))
                if self.external_overloads.contains(chosen)
                    && self.dialect().target().environment == TargetEnvironment::Msvc =>
            {
                Some(ResolveError::Unimplemented(
                    "call to an extern overloadable function",
                ))
            }
            Some(_) => None,
        };
        if let Some(error) = error {
            self.overload_errors.insert(named.id, error.clone());
            return Err(error);
        }
        let Some(&(chosen, _)) = best else {
            return Err(ResolveError::Internal(
                "overload resolution without a choice",
            ));
        };
        self.overload_candidates.remove(&named.id);
        self.references.insert(named.id, chosen);
        Ok(())
    }

    fn overload_ranks(
        &mut self,
        signature: QualType,
        arguments: &[Expr],
    ) -> Result<Option<Vec<OverloadRank>>, ResolveError> {
        let Some((_, parameters, variadic, _)) = self.ctypes.function_parts(signature) else {
            return Ok(None);
        };
        let parameters = parameters.to_vec();
        if arguments.len() < parameters.len() || (!variadic && arguments.len() > parameters.len()) {
            return Ok(None);
        }
        let mut ranks = Vec::new();
        for (index, argument) in arguments.iter().enumerate() {
            let rank = match parameters.get(index) {
                Some(&parameter) => self.overload_rank(argument, parameter)?,
                None => Some(OverloadRank::Ellipsis),
            };
            let Some(rank) = rank else {
                return Ok(None);
            };
            ranks.push(rank);
        }
        Ok(Some(ranks))
    }

    fn overload_rank(
        &mut self,
        argument: &Expr,
        parameter: QualType,
    ) -> Result<Option<OverloadRank>, ResolveError> {
        let from = self.operand_type(argument)?;
        let from = self.ctypes.unqualified(from);
        let to = self.ctypes.unqualified(parameter);
        if self.ctypes.compatible_unqualified(from, to) {
            return Ok(Some(OverloadRank::Exact));
        }
        if let (Some(from_pointee), Some(to_pointee)) =
            (self.ctypes.pointee(from), self.ctypes.pointee(to))
        {
            let widens = self
                .ctypes
                .canonical(to_pointee)
                .quals
                .includes(self.ctypes.canonical(from_pointee).quals);
            let from_pointee = self.ctypes.unqualified(from_pointee);
            let to_pointee = self.ctypes.unqualified(to_pointee);
            return Ok(Some(if !widens {
                OverloadRank::DroppedQualifiers
            } else if self.ctypes.compatible_unqualified(from_pointee, to_pointee) {
                OverloadRank::Exact
            } else if self.ctypes.is_void(from_pointee) || self.ctypes.is_void(to_pointee) {
                OverloadRank::Conversion
            } else {
                OverloadRank::IncompatiblePointer
            }));
        }
        if self.ctypes.is_arithmetic(from) && self.ctypes.is_arithmetic(to) {
            let float_promotion = matches!(
                (
                    self.ctypes.canonical_kind(from),
                    self.ctypes.canonical_kind(to)
                ),
                (
                    CTypeKind::Float(FloatKind::Float),
                    CTypeKind::Float(FloatKind::Double)
                )
            );
            let promoted = self.ctypes.is_integer(from) && {
                let promoted = self.promoted(from);
                self.ctypes.compatible_unqualified(promoted, to)
            };
            return Ok(Some(if float_promotion || promoted {
                OverloadRank::Promotion
            } else {
                OverloadRank::Conversion
            }));
        }
        let to_bool = matches!(self.ctypes.canonical_kind(to), CTypeKind::Bool);
        if (self.ctypes.is_pointer(to) && self.null_pointer_constant(argument))
            || (to_bool && self.ctypes.is_pointer(from))
        {
            return Ok(Some(OverloadRank::Conversion));
        }
        Ok(None)
    }

    fn atomic_type(
        &mut self,
        e: &Expr,
        builtin: AtomicBuiltin,
        arguments: &[Expr],
    ) -> Result<Typed, ResolveError> {
        let boolean = self.ctypes.qual(CTypeKind::Bool);
        let result = builtin
            .result(arguments)
            .ok_or(ResolveError::Rejected("atomic builtin argument count"))?;
        let operands = builtin.operands(arguments);
        for pointer in operands.pointers {
            self.atomic_pointee(pointer)?;
        }
        for object in operands.objects {
            let pointee = self.atomic_pointee(object)?;
            if self.ir_type(pointee).is_void_or_function() {
                return Err(ResolveError::Rejected(
                    "atomic builtin on non-object pointer",
                ));
            }
        }
        for (object, value) in operands.values {
            let pointee = self.atomic_pointee(object)?;
            let from = self.operand_type(value)?;
            let index = arguments
                .iter()
                .position(|argument| std::ptr::eq(argument, value))
                .ok_or(ResolveError::Internal("atomic value outside the arguments"))?;
            let slot = Slot::Argument(index);
            self.record_implicit(e, slot, value, from, pointee, ConversionReason::Arg)?;
        }
        if let Some((op, object, operand)) = operands.fetch {
            let pointee = self.atomic_pointee(object)?;
            let from = self.operand_type(operand)?;
            let object = self.ir_type(pointee);
            let value = self.ir_type(from);
            super::atomic::fetch_rule(&object, op, &value, self.flavor())?;
            let target = self.target_info().clone();
            // the builtin's value parameter has the object's declared type, so a
            // `_Bool` object converts the operand to `_Bool` before widening it
            let targets = match object {
                Type::Pointer { .. } if !matches!(op, FetchOp::Add | FetchOp::Sub) => {
                    vec![self.ctypes.size_type(&target)]
                }
                Type::Pointer { .. } if matches!(value, Type::Numeric(NumericType::Float(_))) => {
                    vec![self.ctypes.ptrdiff_type(&target)]
                }
                Type::Pointer { .. } => Vec::new(),
                Type::Bool => vec![pointee, self.ctypes.qual(CTypeKind::UChar)],
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "pointers and _Bool are the objects whose fetch operand is not converted straight to the object type; fetch_rule rejects the rest"
                )]
                _ => vec![pointee],
            };
            let reason = ConversionReason::Arg;
            self.record_casts(e, Slot::Argument(1), operand, from, &targets, reason)?;
        }
        if let Some((size, pointer)) = operands.lock_free {
            let reason = ConversionReason::Arg;
            let from = self.operand_type(size)?;
            let target = self.target_info().clone();
            let to = self.ctypes.size_type(&target);
            self.record_casts(e, Slot::Argument(0), size, from, &[to], reason)?;
            if let Some(pointer) = pointer {
                let from = self.operand_type(pointer)?;
                let to = self.lock_free_pointer();
                self.record_casts(e, Slot::Argument(1), pointer, from, &[to], reason)?;
            }
        }
        Ok(Typed::rvalue(match result {
            AtomicResult::Void => self.ctypes.qual(CTypeKind::Void),
            AtomicResult::Bool => boolean,
            AtomicResult::Object(object) | AtomicResult::Fetched(object) => {
                let pointer = self.operand_type(object)?;
                let pointee = self.ctypes.pointee(pointer).ok_or(UNTYPED)?;
                let object = self.ir_type(pointee);
                if object.is_void_or_function() {
                    return Err(UNTYPED);
                }
                if object == Type::Bool && matches!(result, AtomicResult::Fetched(_)) {
                    self.ctypes.unqualified(pointee)
                } else {
                    pointee
                }
            }
            AtomicResult::Flag(object) => {
                let pointer = self.operand_type(object)?;
                let pointee = self.ctypes.pointee(pointer).ok_or(UNTYPED)?;
                if self.ir_type(pointee) == Type::Bool {
                    pointee
                } else {
                    boolean
                }
            }
        }))
    }
}

impl TypeResolver {
    pub(super) fn lock_free_pointer(&mut self) -> QualType {
        let void = self.ctypes.qual(CTypeKind::Void).with(Qualifiers {
            is_const: true,
            is_volatile: true,
            ..Qualifiers::NONE
        });
        self.ctypes.pointer(void)
    }

    pub(super) fn void_pointer(&mut self) -> QualType {
        let void = self.ctypes.qual(CTypeKind::Void);
        self.ctypes.pointer(void)
    }
}

impl Elaborator<'_> {
    fn atomic_pointee(&mut self, pointer: &Expr) -> Result<QualType, ResolveError> {
        let pointer = self.operand_type(pointer)?;
        self.ctypes.pointee(pointer).ok_or(ResolveError::Rejected(
            "address argument to atomic builtin must be a pointer",
        ))
    }

    fn fact_builtin_type(
        &mut self,
        builtin: &super::builtins::ClangBuiltin,
        fact: FactBuiltin,
        arguments: &[Expr],
    ) -> Result<Typed, ResolveError> {
        Ok(Typed::rvalue(match fact {
            FactBuiltin::CfString => {
                let [argument] = arguments else {
                    return Err(ResolveError::Rejected(
                        "too many or too few arguments to function call",
                    ));
                };
                if cf_string_units(argument).is_none() {
                    return Err(ResolveError::Rejected(
                        "CFString literal is not a string constant",
                    ));
                }
                self.operand_type(argument)?;
                self.builtin_return_type(builtin)
                    .ok_or(ResolveError::Internal("CFString builtin return type"))?
            }
            FactBuiltin::ObjectSize { .. } => {
                let [pointer, kind] = arguments else {
                    return Err(ResolveError::Rejected("object size builtin arity"));
                };
                let pointer = self.operand_type(pointer)?;
                let pointer = self.ctypes.lvalue_conversion(pointer);
                if !self.ctypes.is_pointer(pointer) {
                    return Err(ResolveError::Rejected("object size builtin operand type"));
                }
                if u8::try_from(self.constant_integer(kind)?)
                    .ok()
                    .is_none_or(|kind| kind > 3)
                {
                    return Err(ResolveError::Rejected(
                        "object size type is outside the valid range [0, 3]",
                    ));
                }
                let target = self.target_info().clone();
                self.ctypes.size_type(&target)
            }
            FactBuiltin::CountedByRef => {
                let [argument] = arguments else {
                    return Err(ResolveError::Rejected("counted_by_ref builtin arity"));
                };
                let pointee = match self.counted_by_ref(argument)? {
                    Some(counted) => counted.counter_type,
                    None => self.ctypes.qual(CTypeKind::Void),
                };
                self.ctypes.pointer(pointee)
            }
            FactBuiltin::Shuffle => {
                let [left, right, indices @ ..] = arguments else {
                    return Err(ResolveError::Rejected("shuffle builtin arity"));
                };
                let left = self.operand_type(left)?;
                let right = self.operand_type(right)?;
                self.shuffle(left, right, indices)?.0
            }
        }))
    }

    fn custom_builtin_type(
        &mut self,
        e: &Expr,
        builtin: &super::builtins::ClangBuiltin,
        custom: CustomBuiltin,
        arguments: &[Expr],
    ) -> Result<Typed, ResolveError> {
        Ok(Typed::rvalue(match custom {
            CustomBuiltin::Seh(_) => {
                if !arguments.is_empty() {
                    return Err(ResolveError::Rejected(
                        "too many arguments to function call",
                    ));
                }
                self.builtin_return_type(builtin)
                    .ok_or(ResolveError::Internal("SEH builtin return type"))?
            }
            CustomBuiltin::MsVaStart => {
                let [list, rest @ ..] = arguments else {
                    return Err(ResolveError::Rejected("too few arguments to function call"));
                };
                let pointer = self.operand_type(list)?;
                let pointee = self
                    .ctypes
                    .pointee(pointer)
                    .ok_or(ResolveError::Rejected("__va_start of a non-pointer"))?;
                let pointee = self.ir_type(pointee);
                if !self.is_va_list(&pointee) {
                    return Err(ResolveError::Rejected("__va_start of a non-va_list"));
                }
                for argument in rest {
                    self.operand_type(argument)?;
                }
                self.va_start_context(false)?;
                self.ctypes.qual(CTypeKind::Void)
            }
            CustomBuiltin::Noop => {
                for argument in arguments {
                    let ty = self.operand_type(argument)?;
                    if self.ctypes.is_void(ty) {
                        self.rejected_at.get_or_insert(Span {
                            id: argument.id,
                            ..argument.derive(())
                        });
                        return Err(ResolveError::Rejected("argument type 'void' is incomplete"));
                    }
                }
                self.ctypes.int()
            }
            CustomBuiltin::Align(kind) => {
                let [value, alignment] = arguments else {
                    return Err(ResolveError::Rejected("alignment builtin arity"));
                };
                let value = self.operand_type(value)?;
                let alignment = self.operand_type(alignment)?;
                if !(self.ctypes.is_integer(value) || self.ctypes.is_pointer(value))
                    || !self.ctypes.is_integer(alignment)
                {
                    return Err(ResolveError::Rejected("alignment builtin operand type"));
                }
                match kind {
                    AlignBuiltin::IsAligned => self.ctypes.qual(CTypeKind::Bool),
                    AlignBuiltin::Up | AlignBuiltin::Down => self.ctypes.unqualified(value),
                }
            }
            CustomBuiltin::NontemporalLoad => {
                let [pointer] = arguments else {
                    return Err(ResolveError::Rejected("nontemporal builtin arity"));
                };
                let pointee = self.nontemporal_pointee(pointer)?;
                self.ctypes.unqualified(pointee)
            }
            CustomBuiltin::NontemporalStore => {
                let [value, pointer] = arguments else {
                    return Err(ResolveError::Rejected("nontemporal builtin arity"));
                };
                let pointee = self.nontemporal_pointee(pointer)?;
                let target = self.ctypes.unqualified(pointee);
                let from = self.operand_type(value)?;
                let reason = ConversionReason::Assign;
                self.record_casts(e, Slot::Argument(0), value, from, &[target], reason)?;
                self.ctypes.qual(CTypeKind::Void)
            }
            CustomBuiltin::Overflow(_) => {
                let [left, right, result] = arguments else {
                    return Err(ResolveError::Rejected("overflow builtin argument count"));
                };
                let left = self.operand_type(left)?;
                let right = self.operand_type(right)?;
                let result = self.operand_type(result)?;
                let result = self.ctypes.pointee(result);
                if !self.ctypes.is_integer(left)
                    || !self.ctypes.is_integer(right)
                    || !result.is_some_and(|result| self.ctypes.is_integer(result))
                {
                    return Err(ResolveError::Rejected("overflow builtin operand type"));
                }
                self.ctypes.qual(CTypeKind::Bool)
            }
            CustomBuiltin::OverflowDiscard(_) => {
                let [left, right, result] = arguments else {
                    return Err(ResolveError::Rejected("overflow builtin argument count"));
                };
                let operands = [left, right, result].map(|operand| self.operand_type(operand));
                for operand in operands {
                    if !self.ctypes.is_integer(operand?) {
                        return Err(ResolveError::Rejected("overflow builtin operand type"));
                    }
                }
                self.ctypes.qual(CTypeKind::Bool)
            }
            CustomBuiltin::FloatClass(_) | CustomBuiltin::InfSign => {
                let [operand] = arguments else {
                    return Err(FLOAT_CLASS_ARITY);
                };
                self.real_floating_operand(e, 0, operand, &[])?;
                self.ctypes.int()
            }
            CustomBuiltin::QuietCompare(_)
            | CustomBuiltin::Unordered
            | CustomBuiltin::LessGreater => {
                self.real_floating_pair(e, arguments)?;
                self.ctypes.int()
            }
            CustomBuiltin::FloatClassify => {
                let [arms @ .., value] = arguments else {
                    return Err(ResolveError::Rejected("classification builtin arity"));
                };
                if arguments.len() != 6 {
                    return Err(ResolveError::Rejected("classification builtin arity"));
                }
                self.real_floating_operand(e, arms.len(), value, &[])?;
                let int = self.ctypes.int();
                for (index, arm) in arms.iter().enumerate() {
                    let from = self.operand_type(arm)?;
                    let reason = ConversionReason::UsualArith;
                    self.record_casts(e, Slot::Argument(index), arm, from, &[int], reason)?;
                }
                int
            }
            CustomBuiltin::ClassifyType => {
                if arguments.len() != 1 {
                    return Err(ResolveError::Rejected("classify builtin arity"));
                }
                self.ctypes.int()
            }
            CustomBuiltin::ClearPadding => {
                let [operand] = arguments else {
                    return Err(ResolveError::Rejected("clear_padding builtin arity"));
                };
                let pointer = self.operand_type(operand)?;
                let pointee = self
                    .ctypes
                    .pointee(pointer)
                    .ok_or(ResolveError::Rejected("clear_padding of a non-pointer"))?;
                if self.ctypes.is_void(pointee) || self.ctypes.is_function(pointee) {
                    return Err(ResolveError::Rejected("clear_padding of a non-object"));
                }
                self.ctypes.qual(CTypeKind::Void)
            }
            CustomBuiltin::AddressOf => {
                let [operand] = arguments else {
                    return Err(ResolveError::Rejected("addressof builtin arity"));
                };
                let typed = self.typed(operand)?;
                self.addressable(operand, typed)?;
                self.ctypes.pointer(typed.c)
            }
            CustomBuiltin::Complex => {
                let common = self.real_floating_pair(e, arguments)?;
                self.complex_of(common)
            }
            CustomBuiltin::GccShuffle => {
                let (left, right, mask) = match arguments {
                    [left, mask] => (left, None, mask),
                    [left, right, mask] => (left, Some(right), mask),
                    _ => return Err(ResolveError::Rejected("shuffle builtin arity")),
                };
                let left = self.operand_type(left)?;
                let right = right.map(|right| self.operand_type(right)).transpose()?;
                let mask = self.operand_type(mask)?;
                self.gcc_shuffle(left, right, mask)?
            }
        }))
    }

    fn null_pointer(&mut self, e: &Expr) -> Result<Option<bool>, ResolveError> {
        Ok(match &e.value {
            ExprKind::Paren(inner) => self.null_pointer(inner)?,
            ExprKind::Generic {
                controlling,
                associations,
            } => {
                let controlling = match controlling {
                    crate::ast::GenericControl::Type { ty } => self.type_name(ty)?,
                    crate::ast::GenericControl::Expr(expr) => {
                        let typed = self.typed(expr)?;
                        self.ctypes.lvalue_conversion(typed.c)
                    }
                };
                let selected = self.select_association(controlling, associations)?;
                self.null_pointer(selected)?
            }
            ExprKind::Call { callee, arguments }
                if choose_expr_operands(callee, arguments).is_some() =>
            {
                let chosen = self.chosen_expr(callee, arguments)?;
                self.null_pointer(chosen)?
            }
            ExprKind::NullPtrLiteral => Some(true),
            ExprKind::Cast { ty, value } => {
                let to = self.type_name(ty)?;
                let void_pointer = self.ctypes.pointee(to).is_some_and(|pointee| {
                    self.ctypes.is_void(pointee) && self.ctypes.quals(pointee).is_empty()
                });
                let from = self.operand_type(value)?;
                if self.ctypes.is_integer(from) {
                    Some(void_pointer && self.integer_constant_zero(value))
                } else if self.ctypes.is_nullptr(from) {
                    self.null_pointer(value)?
                } else if self.ctypes.is_pointer(from) {
                    Some(false)
                } else {
                    None
                }
            }
            _ => Some(false),
        })
    }

    pub(super) fn null_pointer_constant(&mut self, e: &Expr) -> bool {
        let Ok(c) = self.operand_type(e) else {
            return false;
        };
        if self.ctypes.is_integer(c) {
            return self.integer_constant_zero(e);
        }
        (self.ctypes.is_pointer(c) || self.ctypes.is_nullptr(c))
            && matches!(self.null_pointer(e), Ok(Some(true)))
    }

    pub(super) fn record_conversion(
        &mut self,
        e: &Expr,
        from: QualType,
        to: QualType,
        context: ConversionContext,
    ) -> Result<Conversion, ResolveError> {
        let conversion = self.classified_conversion(e, from, to, context)?;
        if self.conversions.insert(e.id, conversion).is_none()
            && let Some((warning, message)) = conversion.warning
        {
            self.warn(warning, message, e);
        }
        Ok(conversion)
    }

    fn classified_conversion(
        &mut self,
        e: &Expr,
        from: QualType,
        to: QualType,
        context: ConversionContext,
    ) -> Result<Conversion, ResolveError> {
        let to = self.ctypes.unqualified(to);
        let null = (self.ctypes.is_pointer_like(to) || self.ctypes.is_nullptr(to))
            && self.null_pointer_constant(e);
        let conversion = self.ctypes.classify_conversion(from, to, context, null)?;
        if conversion.kind == CastKind::Vector
            && !self.ctypes.is_sizeless(from)
            && !self.ctypes.is_sizeless(to)
            && self.storage(self.ir_type(from))?.size_bytes
                != self.storage(self.ir_type(to))?.size_bytes
        {
            return Err(ResolveError::Rejected(
                "conversion between vector types of different size",
            ));
        }
        Ok(conversion)
    }

    fn record_assignment(
        &mut self,
        owner: &Expr,
        value: &Expr,
        from: QualType,
        target: QualType,
    ) -> Result<(), ResolveError> {
        let to = self.ctypes.unqualified(target);
        self.record_implicit(
            owner,
            Slot::Right,
            value,
            from,
            to,
            ConversionReason::Assign,
        )
    }

    fn record_implicit(
        &mut self,
        owner: &Expr,
        slot: Slot,
        operand: &Expr,
        from: QualType,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<(), ResolveError> {
        let context = match reason {
            ConversionReason::Assign => ConversionContext::Assign,
            _ => ConversionContext::Arg,
        };
        let conversion = self
            .classified_conversion(operand, from, to, context)
            .inspect_err(|error| {
                if error.is_rejection() && self.rejected_at.is_none() {
                    self.rejected_at = Some(Span {
                        id: operand.id,
                        ..operand.derive(())
                    });
                }
            })?;
        if self.recorded_slots.insert((owner.id, slot))
            && let Some((warning, message)) = conversion.warning
        {
            self.warn(warning, message, operand);
        }
        let step = Step {
            kind: StepKind::Cast(conversion.kind),
            to,
            reason,
        };
        self.record_steps(owner, slot, vec![step]);
        Ok(())
    }

    fn record_argument(
        &mut self,
        call: &Expr,
        index: usize,
        argument: &Expr,
        parameter: QualType,
    ) -> Result<(), ResolveError> {
        let from = self.operand_type(argument)?;
        let mut to = self.ctypes.adjust_parameter(parameter);
        if let Some((member, member_type)) = self.transparent_member(to, argument, from) {
            if self.records_into_pending(call.id) {
                self.pend_transparent(index, member, to);
            }
            to = member_type;
        }
        let slot = Slot::Argument(index);
        self.record_implicit(call, slot, argument, from, to, ConversionReason::Arg)
    }

    fn record_explicit_cast(
        &mut self,
        cast: &Expr,
        value: &Expr,
        from: QualType,
        to: QualType,
    ) -> Result<(), ResolveError> {
        let conversion = self.classified_conversion(value, from, to, ConversionContext::Cast)?;
        if self.recorded_slots.insert((cast.id, Slot::Operand))
            && let Some((warning, message)) = conversion.warning
        {
            self.warn(warning, message, value);
        }
        let step = Step {
            kind: StepKind::Cast(conversion.kind),
            to,
            reason: ConversionReason::Explicit,
        };
        self.record_steps(cast, Slot::Operand, vec![step]);
        Ok(())
    }

    pub(super) fn switch_promotion(&mut self, discriminant: &Expr) -> Result<Step, ResolveError> {
        let c = self.operand_type(discriminant)?;
        Ok(self.promotion(c))
    }

    pub(super) fn constant_array_bound(&mut self, size: &Expr) -> bool {
        let array_bound = std::mem::replace(&mut self.array_bound, true);
        let constant = self.constant_integer(size).is_ok();
        self.array_bound = array_bound;
        constant
    }

    pub(super) fn record_extent(&mut self, size: &Expr) -> Result<(), ResolveError> {
        if self.constant_array_bound(size) {
            return Ok(());
        }
        let Ok(from) = self.operand_type(size) else {
            return Ok(());
        };
        let target = self.target_info().clone();
        let to = self.ctypes.size_type(&target);
        let reason = ConversionReason::Assign;
        self.record_casts(size, Slot::Extent, size, from, &[to], reason)
    }

    pub(super) fn promoted_parameter_steps(
        &mut self,
        resolved: QualType,
        adjusted: QualType,
    ) -> Result<Option<super::hir::PromotedParameter>, ResolveError> {
        let promoted = self.promoted_parameter(resolved);
        let adjusted = self.ctypes.unqualified(adjusted);
        if self.ctypes.canonical(promoted).local_unqualified()
            == self.ctypes.canonical(adjusted).local_unqualified()
        {
            return Ok(None);
        }
        let conversion =
            self.ctypes
                .classify_conversion(promoted, adjusted, ConversionContext::Arg, false)?;
        let step = Step {
            kind: StepKind::Cast(conversion.kind),
            to: adjusted,
            reason: ConversionReason::Arg,
        };
        Ok(Some(super::hir::PromotedParameter {
            ty: promoted,
            steps: vec![step],
        }))
    }

    pub(super) fn case_steps(
        &mut self,
        label: &Stmt,
        slot: Slot,
        value: &Expr,
        switch: QualType,
    ) -> Result<Vec<Step>, ResolveError> {
        let from = self.operand_type(value)?;
        self.cast_steps(
            label,
            slot,
            value,
            from,
            &[switch],
            ConversionReason::Promotion,
        )
    }

    fn record_steps(&mut self, owner: &Span<impl Sized>, slot: Slot, steps: Vec<Step>) {
        if self.records_into_pending(owner.id) {
            self.pend_steps(slot, steps);
        } else {
            self.operand_conversions.insert((owner.id, slot), steps);
        }
    }

    fn record_cast(
        &mut self,
        owner: &Span<impl Sized>,
        slot: Slot,
        operand: &Expr,
        from: QualType,
        to: QualType,
        reason: ConversionReason,
    ) -> Result<(), ResolveError> {
        self.record_casts(owner, slot, operand, from, &[to], reason)
    }

    pub(super) fn record_casts(
        &mut self,
        owner: &Span<impl Sized>,
        slot: Slot,
        operand: &Expr,
        from: QualType,
        targets: &[QualType],
        reason: ConversionReason,
    ) -> Result<(), ResolveError> {
        let steps = self.cast_steps(owner, slot, operand, from, targets, reason)?;
        self.record_steps(owner, slot, steps);
        Ok(())
    }

    fn cast_steps(
        &mut self,
        owner: &Span<impl Sized>,
        slot: Slot,
        operand: &Expr,
        from: QualType,
        targets: &[QualType],
        reason: ConversionReason,
    ) -> Result<Vec<Step>, ResolveError> {
        let context = match reason {
            ConversionReason::Assign => ConversionContext::Assign,
            ConversionReason::Arg | ConversionReason::Vararg => ConversionContext::Arg,
            ConversionReason::Return => ConversionContext::Return,
            ConversionReason::Explicit
            | ConversionReason::Promotion
            | ConversionReason::UsualArith
            | ConversionReason::ExcessPrecision => ConversionContext::Cast,
        };
        let mut null = self.null_pointer_constant(operand);
        let mut current = from;
        let mut steps = Vec::with_capacity(targets.len());
        let mut warnings = Vec::new();
        for &to in targets {
            let to = self.ctypes.unqualified(to);
            let conversion = self
                .ctypes
                .classify_conversion(current, to, context, null)?;
            warnings.extend(conversion.warning);
            steps.push(Step {
                kind: StepKind::Cast(conversion.kind),
                to,
                reason,
            });
            current = to;
            null = false;
        }
        if self.recorded_slots.insert((owner.id, slot)) {
            for (warning, message) in warnings {
                self.warn(warning, message, operand);
            }
        }
        Ok(steps)
    }

    fn promotion(&mut self, c: QualType) -> Step {
        Step::arithmetic(self.promoted(c), ConversionReason::Promotion)
    }

    fn record_binary(&mut self, owner: &Expr, facts: BinaryFacts) {
        self.record_steps(owner, Slot::Left, facts.left);
        self.record_steps(owner, Slot::Right, facts.right);
        if self.records_into_pending(owner.id) {
            self.pend_computation(facts.computation);
        }
    }

    fn record_pointer_comparison(
        &mut self,
        owner: &Expr,
        op: BinaryOp,
        (left_expr, left): (&Expr, QualType),
        (right_expr, right): (&Expr, QualType),
    ) -> Result<(), ResolveError> {
        let lp = self.ctypes.is_pointer_like(left) || self.ctypes.is_nullptr(left);
        let to = if matches!(op, BinaryOp::Equal | BinaryOp::NotEqual) {
            if self.ctypes.is_pointer_like(left) {
                left
            } else if self.ctypes.is_pointer_like(right) || !lp {
                right
            } else {
                left
            }
        } else if lp {
            left
        } else {
            right
        };
        let reason = ConversionReason::UsualArith;
        self.record_cast(owner, Slot::Left, left_expr, left, to, reason)?;
        self.record_cast(owner, Slot::Right, right_expr, right, to, reason)
    }

    // clang's getSourceBitField: the result of storing to a bit-field promotes like the bit-field
    fn stored_to(&mut self, target: &Expr, assigned: Typed) -> Result<Typed, ResolveError> {
        Ok(Typed {
            source_bits: self.typed(target)?.bits,
            ..assigned
        })
    }

    fn record_update(
        &mut self,
        owner: &Expr,
        target: &Expr,
        op: BinaryOp,
        value: QualType,
    ) -> Result<Typed, ResolveError> {
        let updated = self.updated(target)?;
        let typed = self.typed(target)?;
        let current = self.rvalue_type(typed);
        let (_, facts) = self.binary_type(op, current, value)?;
        let mut facts = facts.ok_or(ResolveError::Internal(
            "compound assignment without operand steps",
        ))?;
        if typed.bits.is_some() {
            facts
                .left
                .insert(0, Step::arithmetic(current, ConversionReason::Promotion));
        }
        let conversion = self.ctypes.classify_conversion(
            facts.computation,
            updated.c,
            ConversionContext::Assign,
            false,
        )?;
        let back = Step {
            kind: StepKind::Cast(conversion.kind),
            to: updated.c,
            reason: ConversionReason::Assign,
        };
        self.record_binary(owner, facts);
        self.record_steps(owner, Slot::Result, vec![back]);
        Ok(updated)
    }

    // clang and gcc pass the argument as the first member it converts to without a diagnostic
    pub(super) fn transparent_member(
        &mut self,
        to: QualType,
        argument: &Expr,
        from: QualType,
    ) -> Option<(usize, QualType)> {
        let CTypeKind::Record { id, union: true } = *self.ctypes.canonical_kind(to) else {
            return None;
        };
        if !self.transparent_unions.contains(&id) || self.ctypes.compatible_unqualified(from, to) {
            return None;
        }
        let null = self.null_pointer_constant(argument);
        let members = self.record_fields.get(&id)?.clone();
        members.into_iter().enumerate().find_map(|(index, member)| {
            let member = self.ctypes.unqualified(member);
            self.ctypes
                .classify_conversion(from, member, ConversionContext::Arg, null)
                .is_ok_and(|conversion| conversion.warning.is_none())
                .then_some((index, member))
        })
    }

    pub(super) fn integer_constant_zero(&mut self, e: &Expr) -> bool {
        self.integer_constant_expression(e)
            && self
                .expression_type(e)
                .is_ok_and(|c| self.ctypes.is_integer(c))
            && self
                .constant_integer(e)
                .is_ok_and(|value| value.sign() == num_bigint::Sign::NoSign)
    }

    pub(super) fn integer_constant_value(&mut self, e: &Expr) -> Option<num_bigint::BigInt> {
        if !self.integer_constant_expression(e)
            || !self
                .expression_type(e)
                .is_ok_and(|c| self.ctypes.is_integer(c))
        {
            return None;
        }
        self.constant_integer(e).ok()
    }

    // c 6.6p6: the operand kinds an integer constant expression may contain
    fn integer_constant_expression(&mut self, e: &Expr) -> bool {
        match &e.value {
            ExprKind::Paren(inner) => self.integer_constant_expression(inner),
            ExprKind::IntegerLiteral(literal) => !literal.imaginary,
            ExprKind::CharLiteral(_)
            | ExprKind::BoolLiteral(_)
            | ExprKind::MaxOf { .. }
            | ExprKind::MinOf { .. }
            | ExprKind::OffsetOf { .. }
            | ExprKind::TypesCompatible { .. } => true,
            ExprKind::CompoundLiteral { ty, .. } if ty.specifiers.is_constexpr => self
                .expression_type(e)
                .is_ok_and(|c| self.ctypes.is_integer(c)),
            ExprKind::Member { .. } | ExprKind::Index { .. } => self
                .constant_value(e)
                .is_ok_and(|operand| self.ctypes.is_integer(operand.c)),
            ExprKind::Identifier(_) => self
                .constant(e)
                .is_some_and(|constant| self.ctypes.is_integer(constant.c)),
            ExprKind::SizeOfType { ty } | ExprKind::AlignOf { ty, .. } => self
                .type_name(ty)
                .is_ok_and(|c| !self.has_runtime_size(&self.ir_type(c))),
            ExprKind::SizeOfExpr(operand) | ExprKind::AlignOfExpr(operand, _) => self
                .expression_type(operand)
                .is_ok_and(|c| !self.has_runtime_size(&self.ir_type(c))),
            ExprKind::CountOfType { ty } => self
                .type_name(ty)
                .is_ok_and(|c| matches!(self.count_extent(c), Ok(Extent::Fixed(_)))),
            ExprKind::CountOfExpr(operand) => self
                .count_operand(operand)
                .is_ok_and(|c| matches!(self.count_extent(c), Ok(Extent::Fixed(_)))),
            ExprKind::Cast { ty, value } => {
                let mut operand: &Expr = value;
                while let ExprKind::Paren(inner) = &operand.value {
                    operand = inner;
                }
                self.type_name(ty).is_ok_and(|c| self.ctypes.is_integer(c))
                    && (matches!(operand.value, ExprKind::FloatLiteral(_))
                        || self.integer_constant_expression(operand))
            }
            ExprKind::Unary {
                op: UnaryOp::Plus | UnaryOp::Minus | UnaryOp::BitNot | UnaryOp::Not,
                operand,
            } => self.integer_constant_expression(operand),
            ExprKind::Binary { left, right, .. } => {
                self.integer_constant_expression(left) && self.integer_constant_expression(right)
            }
            ExprKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                if !self.integer_constant_expression(condition) {
                    return false;
                }
                // c99 6.6p3: an operand that is not evaluated may hold a comma or call
                let taken = self
                    .standard()
                    .stdc_version()
                    .is_some_and(|version| version >= 199901)
                    .then(|| self.constant_integer(condition).ok())
                    .flatten()
                    .map(|value| value.sign() != num_bigint::Sign::NoSign);
                then_value.as_ref().is_none_or(|value| {
                    taken == Some(false) || self.integer_constant_expression(value)
                }) && (taken == Some(true) || self.integer_constant_expression(else_value))
            }
            ExprKind::Generic {
                controlling,
                associations,
            } => match self.generic_selection(controlling, associations) {
                Ok(selected) => self.integer_constant_expression(selected),
                Err(_) => false,
            },
            ExprKind::Call { callee, arguments } => {
                if constant_p_operand(callee, arguments).is_some() {
                    return true;
                }
                if choose_expr_operands(callee, arguments).is_some() {
                    return self
                        .chosen_expr(callee, arguments)
                        .is_ok_and(|chosen| self.integer_constant_expression(chosen));
                }
                let mut callee = callee.as_ref();
                while let ExprKind::Paren(inner) = &callee.value {
                    callee = inner;
                }
                matches!(&callee.value, ExprKind::Identifier(name) if super::builtins::is_foldable_builtin(name))
            }
            _ => false,
        }
    }

    pub(super) fn conditional_pointers(
        &mut self,
        then_value: &Expr,
        left: QualType,
        else_value: &Expr,
        right: QualType,
    ) -> Result<(QualType, Option<Warning>), ResolveError> {
        if self.null_pointer(else_value)?.ok_or(UNTYPED)? {
            return Ok((left, None));
        }
        if self.null_pointer(then_value)?.ok_or(UNTYPED)? {
            return Ok((right, None));
        }
        let rules = self.features().conditional_pointers;
        if let Some(merged) = self.ctypes.merge_pointer(left, right, rules) {
            return Ok((merged, None));
        }
        let void = self.ctypes.qual(CTypeKind::Void);
        Ok(match self.flavor() {
            CompilerFlavor::Msvc => (left, Some(Warning::IncompatiblePointerTypes)),
            CompilerFlavor::Gcc => (
                self.ctypes.pointer(void),
                Some(Warning::IncompatiblePointerTypes),
            ),
            CompilerFlavor::Clang => (
                self.ctypes.pointer(void),
                Some(Warning::PointerTypeMismatch),
            ),
        })
    }

    pub(super) fn compound_conversion(
        &mut self,
        op: AssignOp,
        target: &Expr,
        value: QualType,
        updated: QualType,
    ) -> Result<Conversion, ResolveError> {
        let current = self.operand_type(target)?;
        let current = self.promoted(current);
        let op = super::expression::assignment_operator(op)?;
        let (computed, _) = self.binary_type(op, current, value)?;
        Ok(self
            .ctypes
            .classify_conversion(computed, updated, ConversionContext::Assign, false)?)
    }

    fn modifiable_target(&mut self, target: &Expr) -> Result<Typed, ResolveError> {
        let typed = self.typed(target)?;
        if !typed.lvalue {
            return Err(NOT_ASSIGNABLE);
        }
        match &target.value {
            ExprKind::Paren(inner) | ExprKind::Cast { value: inner, .. } => {
                self.modifiable_target(inner)?;
            }
            _ => self.require_modifiable_lvalue(typed.c)?,
        }
        Ok(typed)
    }

    fn updated(&mut self, target: &Expr) -> Result<Typed, ResolveError> {
        let typed = self.modifiable_target(target)?;
        if !(self.ctypes.is_scalar(typed.c) || self.ctypes.is_vector(typed.c)) {
            return Err(ResolveError::Rejected("non-arithmetic operand"));
        }
        if let Some(element) = self.ctypes.pointee(typed.c) {
            let element = self.ir_type(element);
            self.require_pointer_element(&element)?;
        }
        Ok(Typed::rvalue(self.ctypes.unqualified(typed.c)))
    }

    fn pointer_offset(&mut self, pointer: QualType, amount: QualType) -> Result<(), ResolveError> {
        if let Some(element) = self.ctypes.pointee(pointer) {
            let element = self.ir_type(element);
            self.require_pointer_element(&element)?;
        }
        let amount = self.promoted(amount);
        if !matches!(
            self.ir_type(amount),
            Type::Numeric(NumericType::Integer { .. })
        ) {
            return Err(ResolveError::Rejected("noninteger pointer offset"));
        }
        Ok(())
    }

    fn addressable(&mut self, operand: &Expr, typed: Typed) -> Result<(), ResolveError> {
        if let ExprKind::Paren(inner) = &operand.value {
            return self.addressable(inner, typed);
        }
        if self.register_rooted(operand) {
            return Err(ResolveError::Rejected(
                "address of register variable requested",
            ));
        }
        if typed.bits.is_some() {
            return Err(ResolveError::Rejected("address of a bit-field"));
        }
        if self.vector_component(operand) {
            return Err(ResolveError::Rejected("address of a vector element"));
        }
        if !typed.lvalue {
            return Err(ResolveError::Rejected("address of an rvalue"));
        }
        if !self.ctypes.is_vector(typed.c)
            && !self.ctypes.is_record(typed.c)
            && self.ctypes.element(typed.c).is_none()
            && self.in_reverse_order(operand)?
        {
            return Err(ResolveError::Rejected(
                "cannot take address of scalar with reverse storage order",
            ));
        }
        Ok(())
    }

    fn in_reverse_order(&mut self, operand: &Expr) -> Result<bool, ResolveError> {
        match &operand.value {
            ExprKind::Paren(inner) => self.in_reverse_order(inner),
            ExprKind::Member { base, field, arrow } => {
                let base = if *arrow {
                    let pointer = self.operand_type(base)?;
                    self.ctypes.pointee(pointer)
                } else {
                    Some(self.expression_type(base)?)
                };
                Ok(base.is_some_and(|record| self.member_in_reverse_order(record, &field.value)))
            }
            ExprKind::Index { base, .. } => {
                let array = self.typed(base)?;
                Ok(self.ctypes.element(array.c).is_some() && self.in_reverse_order(base)?)
            }
            _ => Ok(false),
        }
    }

    fn member_in_reverse_order(&self, record: QualType, name: &str) -> bool {
        let Some((mut path, ..)) = self.member_path(record, name) else {
            return false;
        };
        path.pop();
        let mut record = record;
        for index in path {
            let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
                return false;
            };
            let Some(&member) = self
                .record_fields
                .get(id)
                .and_then(|fields| fields.get(index))
            else {
                return false;
            };
            record = member;
        }
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
            return false;
        };
        matches!(
            &self.definitions[id.0 as usize].kind,
            TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            } if layout.reverse_order.is_some()
        )
    }

    fn register_rooted(&mut self, operand: &Expr) -> bool {
        match &operand.value {
            ExprKind::Paren(inner) => self.register_rooted(inner),
            ExprKind::Cast { value, .. } if self.features().ms_extensions => {
                self.register_rooted(value)
            }
            ExprKind::Member {
                base, arrow: false, ..
            } => self.register_rooted(base),
            ExprKind::Index { base, .. } => {
                self.typed(base)
                    .is_ok_and(|typed| self.ctypes.element(typed.c).is_some())
                    && self.register_rooted(base)
            }
            ExprKind::CompoundLiteral { ty, .. } => {
                ty.specifiers.storage == crate::ast::StorageClass::Register
            }
            ExprKind::Identifier(_) => self
                .references
                .get(&operand.id)
                .is_some_and(|id| self.entities.is_register(id)),
            _ => false,
        }
    }

    fn vector_component(&mut self, e: &Expr) -> bool {
        let base = match &e.value {
            ExprKind::Paren(inner) => return self.vector_component(inner),
            ExprKind::Index { base, .. }
            | ExprKind::Member {
                base, arrow: false, ..
            } => self.typed(base).map(|typed| typed.c),
            ExprKind::Member {
                base, arrow: true, ..
            } => self
                .operand_type(base)
                .map(|pointer| self.ctypes.pointee(pointer).unwrap_or(pointer)),
            _ => return false,
        };
        base.is_ok_and(|base| self.vector_element(base).is_some())
    }

    pub(super) fn is_incomplete_record(&self, c: QualType) -> bool {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(c) else {
            return false;
        };
        matches!(
            self.definitions[id.0 as usize].kind,
            TypeDefinitionKind::Record { fields: None, .. }
        )
    }

    fn is_complete_record(&self, record: QualType) -> bool {
        let CTypeKind::Record { id, .. } = self.ctypes.canonical_kind(record) else {
            return false;
        };
        matches!(
            self.definitions[id.0 as usize].kind,
            TypeDefinitionKind::Record {
                fields: Some(_),
                ..
            }
        )
    }

    fn layout_query(
        &mut self,
        c: QualType,
        sizeof: bool,
        atomic: bool,
    ) -> Result<(), ResolveError> {
        let ty = self.ir_type(c);
        if sizeof && self.has_runtime_size(&ty) {
            return Ok(());
        }
        if self.failed_definition(c) {
            return Err(FAILED_DEFINITION);
        }
        let layout = self
            .measured_storage(&ty, atomic, sizeof)
            .map_err(|error| if sizeof { sizeof_error(error) } else { error })?;
        self.declared_storage(c, layout)?;
        Ok(())
    }

    fn operand_layout(&mut self, operand: &Expr, sizeof: bool) -> Result<(), ResolveError> {
        let c = match &operand.value {
            ExprKind::Paren(inner) => return self.operand_layout(inner, sizeof),
            ExprKind::StringLiteral(literal) => self.string_type(literal),
            _ => {
                let typed = self.typed(operand)?;
                if typed.bits.is_some() {
                    return Err(ResolveError::Rejected(
                        "application of sizeof or alignof to a bit-field",
                    ));
                }
                typed.c
            }
        };
        let ty = self.ir_type(c);
        if self.ctypes.is_function(c) || (sizeof && self.has_runtime_size(&ty)) {
            return Ok(());
        }
        if self.failed_definition(c) {
            return Err(FAILED_DEFINITION);
        }
        let atomic = self.access_of(c).atomic;
        let layout = if sizeof {
            self.measured_storage(&ty, atomic, true)
                .map_err(sizeof_error)?
        } else {
            self.alignof_object_storage(&ty, atomic)?
        };
        self.declared_storage(c, layout)?;
        Ok(())
    }

    pub(super) fn count_operand(&mut self, operand: &Expr) -> Result<QualType, ResolveError> {
        match &operand.value {
            ExprKind::Paren(inner) => self.count_operand(inner),
            ExprKind::StringLiteral(literal) => Ok(self.string_type(literal)),
            _ => self.expression_type(operand),
        }
    }
}

impl TypeResolver {
    pub(super) fn count_extent(&mut self, c: QualType) -> Result<Extent, ResolveError> {
        match self.ctypes.element(c) {
            Some((_, Extent::Incomplete)) => Err(ResolveError::Rejected(
                "_Countof of an incomplete array type",
            )),
            Some((_, extent)) => Ok(extent),
            None => Err(ResolveError::Rejected(
                "invalid application of _Countof to a non-array type",
            )),
        }
    }
}

impl Elaborator<'_> {
    fn real_floating_pair(
        &mut self,
        e: &Expr,
        arguments: &[Expr],
    ) -> Result<QualType, ResolveError> {
        let [left_expr, right_expr] = arguments else {
            return Err(FLOAT_CLASS_ARITY);
        };
        let left = self.operand_type(left_expr)?;
        let left = self.real_floating_component(left)?;
        let right = self.operand_type(right_expr)?;
        let right = self.real_floating_component(right)?;
        let target = self.target_info().clone();
        let common = self.ctypes.usual_real_type(left, right, &target)?;
        self.real_floating_operand(e, 0, left_expr, &[common])?;
        self.real_floating_operand(e, 1, right_expr, &[common])?;
        Ok(common)
    }

    fn nontemporal_pointee(&mut self, pointer: &Expr) -> Result<QualType, ResolveError> {
        let pointer = self.operand_type(pointer)?;
        let pointer = self.ctypes.lvalue_conversion(pointer);
        let pointee = self
            .ctypes
            .pointee(pointer)
            .filter(|_| self.ctypes.is_pointer(pointer))
            .ok_or(ResolveError::Rejected(
                "address argument to nontemporal builtin must be a pointer",
            ))?;
        if !(self.ctypes.is_integer(pointee)
            || self.ctypes.is_floating(pointee)
            || self.ctypes.is_pointer(pointee)
            || self.ctypes.is_vector(pointee))
        {
            return Err(ResolveError::Rejected(
                "address argument to nontemporal builtin must be a pointer to integer, float, pointer, or a vector of such types",
            ));
        }
        Ok(pointee)
    }

    fn real_floating_operand(
        &mut self,
        e: &Expr,
        index: usize,
        operand: &Expr,
        then: &[QualType],
    ) -> Result<(), ResolveError> {
        let from = self.operand_type(operand)?;
        let component = self.real_floating_component(from)?;
        let targets: Vec<QualType> = std::iter::once(component)
            .chain(then.iter().copied())
            .collect();
        let reason = ConversionReason::UsualArith;
        self.record_casts(e, Slot::Argument(index), operand, from, &targets, reason)
    }

    // the result type, and for an operation lowering emits itself, the operand steps
    fn binary_type(
        &mut self,
        op: BinaryOp,
        left: QualType,
        right: QualType,
    ) -> Result<(QualType, Option<BinaryFacts>), ResolveError> {
        let lp = self.ctypes.is_pointer(left) || self.ctypes.is_nullptr(left);
        let rp = self.ctypes.is_pointer(right) || self.ctypes.is_nullptr(right);
        let (lb, rb) = (
            self.ctypes.is_block_pointer(left),
            self.ctypes.is_block_pointer(right),
        );
        match op {
            BinaryOp::And | BinaryOp::Or
                if self.ctypes.is_vector(left) || self.ctypes.is_vector(right) => {}
            BinaryOp::And | BinaryOp::Or => {
                if !self.ctypes.is_scalar(left) || !self.ctypes.is_scalar(right) {
                    return Err(NON_SCALAR_CONDITION);
                }
                return Ok((self.ctypes.int(), None));
            }
            BinaryOp::Equal | BinaryOp::NotEqual if lp || rp || lb || rb => {
                return Ok((self.ctypes.int(), None));
            }
            BinaryOp::Less | BinaryOp::LessEqual | BinaryOp::Greater | BinaryOp::GreaterEqual
                if (lp || self.ctypes.is_integer(left))
                    && (rp || self.ctypes.is_integer(right))
                    && (lp || rp) =>
            {
                return Ok((self.ctypes.int(), None));
            }
            BinaryOp::Sub if lp && rp => {
                let (Some(a), Some(b)) = (self.ctypes.pointee(left), self.ctypes.pointee(right))
                else {
                    return Err(UNTYPED);
                };
                let element = self.ctypes.canonical(a).local_unqualified();
                let other = self.ctypes.canonical(b).local_unqualified();
                if !self.ctypes.compatible(element, other) {
                    return Err(ResolveError::Rejected("incompatible pointer subtraction"));
                }
                let element = self.ir_type(a);
                self.require_pointer_element(&element)?;
                let target = self.target_info().clone();
                let c = self.ctypes.ptrdiff_type(&target);
                return Ok((c, Some(BinaryFacts::new(Vec::new(), Vec::new(), c))));
            }
            BinaryOp::Add | BinaryOp::Sub if self.ctypes.is_pointer(left) && !rp => {
                self.pointer_offset(left, right)?;
                let amount = vec![self.promotion(right)];
                return Ok((left, Some(BinaryFacts::new(Vec::new(), amount, left))));
            }
            BinaryOp::Add if self.ctypes.is_pointer(right) && !lp => {
                self.pointer_offset(right, left)?;
                let amount = vec![self.promotion(left)];
                return Ok((right, Some(BinaryFacts::new(amount, Vec::new(), right))));
            }
            _ if lp || rp || lb || rb => {
                return Err(ResolveError::Rejected("non-arithmetic operand"));
            }
            _ => {}
        }
        let operator = <&'static str>::from(op);
        super::numeric::reject_mixed_decimal(operator, &self.ir_type(left), &self.ir_type(right))?;
        let left = self.promoted(left);
        let right = self.promoted(right);
        let types = self.binary_types(op, left, right)?;
        let (lc, rc) = types.operands.unwrap_or((left, right));
        let target = self.target_info().clone();
        super::numeric::binary_rule(op, &self.ir_type(lc), &self.ir_type(rc), &target)?;
        let promotion = ConversionReason::Promotion;
        let mut left_steps = vec![Step::arithmetic(left, promotion)];
        let mut right_steps = vec![Step::arithmetic(right, promotion)];
        if let Some((lc, rc)) = types.operands {
            left_steps.push(Step::arithmetic(lc, ConversionReason::UsualArith));
            right_steps.push(Step::arithmetic(rc, ConversionReason::UsualArith));
        }
        Ok((
            types.result,
            Some(BinaryFacts::new(left_steps, right_steps, types.result)),
        ))
    }
}

pub(super) struct BinaryFacts {
    left: Vec<Step>,
    right: Vec<Step>,
    computation: QualType,
}

impl BinaryFacts {
    fn new(left: Vec<Step>, right: Vec<Step>, computation: QualType) -> Self {
        Self {
            left,
            right,
            computation,
        }
    }
}

pub(super) fn sizeof_error(error: ResolveError) -> ResolveError {
    match error {
        ResolveError::Rejected("incomplete field type") => {
            ResolveError::Rejected("sizeof of incomplete type")
        }
        error => error,
    }
}
