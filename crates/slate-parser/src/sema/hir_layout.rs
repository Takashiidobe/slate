use super::ctype::{Extent as CExtent, QualType};
use super::hir::{ExprKind as HirKind, Extent, Measure, TypeEvaluation};
use super::numeric::ResolveError;
use super::openmp::unparenthesized;
use super::typer::{Slot, Typed};
use super::types::Elaborator;
use crate::ast::{
    ArraySize, Declarator, Expr, ExprKind, NodeId, TagSpecifier, TypeName, TypeOfOperand,
    TypeSpecifier,
};
use crate::ir::{BindingId, LayoutQuery, Number, Type, ValueKind};
use crate::target_info::StorageLayout;
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashSet};

impl Elaborator<'_> {
    pub(super) fn bound_type_name(&mut self, ty: &TypeName) -> Result<QualType, ResolveError> {
        if self.function_names.is_some() || self.definition_parameters {
            self.bind_type_extents(&ty.specifiers.ty, &ty.declarator)?;
        }
        self.type_name(ty)
    }

    pub(super) fn bind_declaration_extents(
        &mut self,
        specifier: &TypeSpecifier,
        declarator: &Declarator,
    ) {
        let _ = self.bind_type_extents(specifier, declarator);
    }

    fn bind_type_extents(
        &mut self,
        specifier: &TypeSpecifier,
        declarator: &Declarator,
    ) -> Result<(), ResolveError> {
        if let TypeSpecifier::TypeOf(TypeOfOperand::Type(ty))
        | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(ty)) = specifier
        {
            self.bind_type_extents(&ty.specifiers.ty, &ty.declarator)?;
        }
        self.bind_extents(declarator)
    }

    pub(super) fn bind_extents(&mut self, declarator: &Declarator) -> Result<(), ResolveError> {
        match declarator {
            Declarator::Abstract | Declarator::Name(_) => Ok(()),
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. }
            | Declarator::Function { inner, .. } => self.bind_extents(inner),
            Declarator::Array { inner, size, .. } => {
                self.bind_extents(inner)?;
                let ArraySize::Expression(size) = size else {
                    return Ok(());
                };
                if self.extents.contains_key(&size.id) {
                    return Ok(());
                }
                let array_bound = std::mem::replace(&mut self.array_bound, true);
                let constant = self.constant_integer(size).is_ok();
                self.array_bound = array_bound;
                if constant {
                    return Ok(());
                }
                self.record_extent(size)?;
                let id = self.fresh_binding();
                self.extents.insert(size.id, id);
                self.bound_extents.insert(size.id, id);
                Ok(())
            }
        }
    }

    pub(super) fn type_evaluations(
        &mut self,
        ty: &TypeName,
    ) -> Result<Vec<TypeEvaluation>, ResolveError> {
        self.declaration_evaluations(Some(&ty.specifiers.ty), &ty.declarator)
    }

    pub(super) fn declaration_evaluations(
        &mut self,
        specifier: Option<&TypeSpecifier>,
        declarator: &Declarator,
    ) -> Result<Vec<TypeEvaluation>, ResolveError> {
        let mut evaluations = Vec::new();
        if let Some(specifier) = specifier {
            self.specifier_evaluations(specifier, &mut evaluations)?;
        }
        self.collect_bound_extents(declarator, &mut evaluations)?;
        Ok(evaluations)
    }

    fn specifier_evaluations(
        &mut self,
        specifier: &TypeSpecifier,
        out: &mut Vec<TypeEvaluation>,
    ) -> Result<(), ResolveError> {
        match specifier {
            TypeSpecifier::TypeOf(TypeOfOperand::Expression(operand))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Expression(operand)) => {
                let c = self.typed(operand)?.c;
                if self.ctypes.is_variably_modified(c) {
                    out.push(TypeEvaluation::Operand(
                        self.operand_id(operand, Vec::new())?,
                    ));
                }
                Ok(())
            }
            TypeSpecifier::TypeOf(TypeOfOperand::Type(ty))
            | TypeSpecifier::TypeOfUnqual(TypeOfOperand::Type(ty)) => {
                self.specifier_evaluations(&ty.specifiers.ty, out)?;
                self.collect_bound_extents(&ty.declarator, out)
            }
            TypeSpecifier::Tag(TagSpecifier::Definition(tag)) => {
                match self.variable_member_declarator(*tag) {
                    Some(member) => self.collect_bound_extents(&member, out),
                    None => Ok(()),
                }
            }
            _ => Ok(()),
        }
    }

    fn collect_bound_extents(
        &mut self,
        declarator: &Declarator,
        out: &mut Vec<TypeEvaluation>,
    ) -> Result<(), ResolveError> {
        match declarator {
            Declarator::Abstract | Declarator::Name(_) => Ok(()),
            Declarator::Grouped(inner)
            | Declarator::Attributed { inner, .. }
            | Declarator::Pointer { inner, .. }
            | Declarator::BlockPointer { inner, .. }
            | Declarator::Function { inner, .. } => self.collect_bound_extents(inner, out),
            Declarator::Array { inner, size, .. } => {
                self.collect_bound_extents(inner, out)?;
                let ArraySize::Expression(size) = size else {
                    return Ok(());
                };
                let Some(&binding) = self.bound_extents.get(&size.id) else {
                    return Ok(());
                };
                let steps = self.slot_steps(size.id, Slot::Extent).unwrap_or_default();
                let size = self.operand_id(size, steps)?;
                out.push(TypeEvaluation::Extent(Extent { binding, size }));
                Ok(())
            }
        }
    }

    pub(super) fn layout_hir(&mut self, e: &Expr) -> Result<HirKind, ResolveError> {
        Ok(match &e.value {
            ExprKind::SizeOfType { ty } | ExprKind::AlignOf { ty, .. } => {
                let sizeof = matches!(e.value, ExprKind::SizeOfType { .. });
                let resolved = self.bound_type_name(ty)?;
                let atomic = self.ctypes.quals(resolved).is_atomic;
                let ir = self.ir_type(resolved);
                if sizeof && self.has_runtime_size(&ir) {
                    return Ok(HirKind::VlaSize {
                        of: resolved,
                        measure: Measure::Size,
                        operand: None,
                        evaluations: self.type_evaluations(ty)?,
                    });
                }
                let measured = self
                    .measured_storage(&ir, atomic, sizeof)
                    .map_err(ResolveError::checked)?;
                let layout = self.declared_storage(resolved, measured)?;
                let amount = if sizeof {
                    layout.size_bytes
                } else {
                    self.preferred_alignment(e, &ir, u64::from(layout.alignment_bytes))
                };
                self.measured_layout(sizeof, resolved, ir, amount, atomic, layout, measured, true)
            }
            ExprKind::SizeOfExpr(operand) | ExprKind::AlignOfExpr(operand, _) => {
                let sizeof = matches!(e.value, ExprKind::SizeOfExpr(_));
                let inner = unparenthesized(operand);
                let measured = self.typed(inner)?;
                if measured.bits.is_some() {
                    return Err(ResolveError::Internal(
                        "application of sizeof or alignof to a bit-field",
                    ));
                }
                let c = measured.c;
                let ir = self.ir_type(c);
                if self.ctypes.is_function(c) {
                    let amount = if sizeof {
                        1
                    } else {
                        self.function_alignment(operand)
                    };
                    return Ok(annotated_size(amount, sizeof, &ir));
                }
                let atomic = self.access_of(c).atomic;
                if sizeof && self.has_runtime_size(&ir) {
                    return Ok(HirKind::VlaSize {
                        of: c,
                        measure: Measure::Size,
                        operand: self.unevaluated_operand(inner, measured)?,
                        evaluations: Vec::new(),
                    });
                }
                let mut ir = ir;
                let unevaluated = self.bound_within(inner);
                ir.unbind_extents(&|id| unevaluated.contains(&id));
                let measurable = self.measured_storage(&ir, atomic, sizeof);
                let queryable = measurable.is_ok();
                let measured = match measurable {
                    Err(_) if !sizeof => self.alignof_object_storage(&ir, atomic),
                    measured => measured,
                }
                .map_err(ResolveError::checked)?;
                let layout = self.declared_storage(c, measured)?;
                let amount = if sizeof {
                    layout.size_bytes
                } else {
                    let natural =
                        self.preferred_alignment(e, &ir, u64::from(layout.alignment_bytes));
                    self.object_alignment(operand, natural)
                };
                self.measured_layout(sizeof, c, ir, amount, atomic, layout, measured, queryable)
            }
            ExprKind::CountOfType { ty } => {
                let resolved = self.bound_type_name(ty)?;
                match self.count_extent(resolved)? {
                    CExtent::Fixed(count) => annotated_count(count, &self.ir_type(resolved)),
                    _ => HirKind::VlaSize {
                        of: resolved,
                        measure: Measure::Count,
                        operand: None,
                        evaluations: self.type_evaluations(ty)?,
                    },
                }
            }
            ExprKind::CountOfExpr(operand) => {
                let inner = unparenthesized(operand);
                let counted = self.typed(inner)?;
                match self.count_extent(counted.c)? {
                    CExtent::Fixed(count) => annotated_count(count, &self.ir_type(counted.c)),
                    _ => HirKind::VlaSize {
                        of: counted.c,
                        measure: Measure::Count,
                        operand: self.unevaluated_operand(inner, counted)?,
                        evaluations: Vec::new(),
                    },
                }
            }
            ExprKind::OffsetOf { ty, member } => {
                let resolved = self.resolve_type_name(ty)?;
                let object = self.object_type(resolved, "void offsetof")?;
                let path = self.offsetof_member(object.clone(), member)?;
                if !self.ctypes.quals(resolved).is_atomic
                    && let Some(members) = super::expression::offsetof_member_names(member)
                {
                    HirKind::Layout {
                        value: ValueKind::LayoutQuery {
                            query: LayoutQuery::OffsetOf {
                                ty: object,
                                c: resolved,
                                members,
                            },
                            amount: path.offset,
                        },
                        annotation: None,
                    }
                } else if path.runtime_indices.is_empty() {
                    HirKind::Layout {
                        value: size_constant(path.offset),
                        annotation: Some(("offset_of", format!("{object}.{member}"))),
                    }
                } else {
                    let mut runtime_indices = Vec::with_capacity(path.runtime_indices.len());
                    for (index, size) in path.runtime_indices {
                        runtime_indices.push((self.operand_id(index, Vec::new())?, size));
                    }
                    HirKind::OffsetOf {
                        offset: path.offset,
                        detail: format!("{object}.{member}"),
                        runtime_indices,
                    }
                }
            }
            ExprKind::TypesCompatible { left_ty, right_ty } => {
                let (compatible, compared) = self.types_compatible(left_ty, right_ty)?;
                HirKind::Layout {
                    value: ValueKind::Constant(Number::SignedInteger(u8::from(compatible).into())),
                    annotation: Some(("types_compatible", compared)),
                }
            }
            _ => {
                return Err(ResolveError::Internal(
                    "layout node for a non-layout expression",
                ));
            }
        })
    }

    fn bound_within(&self, operand: &Expr) -> HashSet<BindingId> {
        let mut sizes = BoundSizes {
            bound: &self.bound_extents,
            ids: HashSet::default(),
        };
        let Ok(()) = sizes.visit_expr(operand);
        sizes.ids
    }

    fn unevaluated_operand(
        &mut self,
        operand: &Expr,
        typed: Typed,
    ) -> Result<Option<super::hir::ExprId>, ResolveError> {
        if !matches!(self.ir_type(typed.c), Type::VariableArray { .. }) {
            return Ok(None);
        }
        let id = if typed.lvalue {
            self.recorded_expr(operand.id)
        } else {
            Some(self.operand_id(operand, Vec::new())?)
        };
        Ok(id)
    }

    #[expect(
        clippy::too_many_arguments,
        reason = "one call per layout operator family, each with its own measured facts"
    )]
    fn measured_layout(
        &mut self,
        sizeof: bool,
        c: QualType,
        ty: Type,
        amount: u64,
        atomic: bool,
        layout: StorageLayout,
        measured: StorageLayout,
        queryable: bool,
    ) -> HirKind {
        if !atomic && layout == measured && queryable {
            if sizeof {
                return query(LayoutQuery::SizeOf { ty, c }, amount);
            }
            if amount == u64::from(layout.alignment_bytes) {
                return query(LayoutQuery::AlignOf { ty, c }, amount);
            }
        }
        annotated_size(amount, sizeof, &ty)
    }
}

struct BoundSizes<'a> {
    bound: &'a HashMap<NodeId, BindingId>,
    ids: HashSet<BindingId>,
}

impl Visitor for BoundSizes<'_> {
    type Error = std::convert::Infallible;

    fn visit_declarator(&mut self, declarator: &Declarator) -> Result<(), Self::Error> {
        if let Declarator::Array {
            size: ArraySize::Expression(size),
            ..
        } = declarator
            && let Some(&id) = self.bound.get(&size.id)
        {
            self.ids.insert(id);
        }
        visit::walk_declarator(self, declarator)
    }
}

fn query(query: LayoutQuery, amount: u64) -> HirKind {
    HirKind::Layout {
        value: ValueKind::LayoutQuery { query, amount },
        annotation: None,
    }
}

fn size_constant(amount: u64) -> ValueKind {
    ValueKind::Constant(Number::Integer(amount.into()))
}

fn annotated_size(amount: u64, sizeof: bool, ty: &Type) -> HirKind {
    HirKind::Layout {
        value: size_constant(amount),
        annotation: Some((if sizeof { "size_of" } else { "align_of" }, ty.to_string())),
    }
}

fn annotated_count(count: u64, ty: &Type) -> HirKind {
    HirKind::Layout {
        value: size_constant(count),
        annotation: Some(("count_of", ty.to_string())),
    }
}
