use num_bigint::Sign;

use super::hir::{ExprId, ExprKind as HirKind, UnaryArith};
use super::hir_build::rederived;
use super::numeric::{Context, ResolveError};
use super::operand::Operand;
use super::types::TypeResolver;
use crate::ast::Span;
use crate::const_expr::{BinaryOp, UnaryOp};
use crate::ir::{ArithSema, BindingId, Number, Type, UnaryArithOp, Value, ValueKind};

pub(super) const UNPORTED: &str = "constant form the HIR folder does not fold yet";

impl TypeResolver {
    pub(super) fn fold(&mut self, context: &Context, id: ExprId) -> Result<Operand, ResolveError> {
        let site = self.hir[id].site.clone();
        let c = self.hir[id].ty;
        match &self.hir[id].kind {
            HirKind::Constant {
                value,
                spelling,
                x87_extended,
            } => {
                let (value, spelling, x87_extended) =
                    (value.clone(), spelling.clone(), *x87_extended);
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
                    self.literal_spellings
                        .insert(operand.value.node.id, spelling);
                }
                Ok(operand)
            }
            &HirKind::Enumerator(binding) => {
                let mut operand = self.binding_constant(binding)?;
                if let Some(spelling) = self.enumerator_spellings.get(&binding).cloned() {
                    operand.value.node = site.derive(operand.value.node.value);
                    self.literal_spellings
                        .insert(operand.value.node.id, spelling);
                }
                Ok(operand)
            }
            &HirKind::Var(binding) => self.binding_constant(binding),
            &HirKind::Load(place) => match self.hir[place].kind {
                HirKind::Var(binding) => self.binding_constant(binding),
                _ => Err(ResolveError::Unimplemented(UNPORTED)),
            },
            &HirKind::Convert { step, operand } => {
                let operand = self.fold(context, operand)?;
                self.arithmetic_conversion(context, operand, step.to, step.reason)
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
                        return Err(ResolveError::Unimplemented(UNPORTED));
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
                let int = self.ctypes.int();
                if self.ctypes.is_pointer(operand.c) {
                    let null = self.pointer_address(&operand)?.sign() == Sign::NoSign;
                    let truth = ValueKind::Constant(Number::SignedInteger(u8::from(null).into()));
                    return Ok(self.site_operand(&site, int, truth));
                }
                let kind = ValueKind::Unary {
                    op: UnaryArithOp::Not,
                    operand: Box::new(context.condition(operand.value)),
                    semantics: ArithSema::Exact,
                };
                let mut operand = self.site_operand(&site, int, kind);
                operand.value.ty = Type::Bool;
                Ok(operand)
            }
            &HirKind::Binary { op, left, right } => {
                if self.ctypes.is_pointer(self.unconverted_type(left))
                    || self.ctypes.is_pointer(self.unconverted_type(right))
                {
                    return Err(ResolveError::Unimplemented(UNPORTED));
                }
                let (left, right) = if matches!(op, BinaryOp::And | BinaryOp::Or) {
                    (self.unconverted(left), self.unconverted(right))
                } else {
                    (left, right)
                };
                let left = self.fold(context, left)?;
                let right = self.fold(context, right)?;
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
                    (unported @ Err(ResolveError::Unimplemented(UNPORTED)), _)
                    | (_, unported @ Err(ResolveError::Unimplemented(UNPORTED))) => {
                        return unported;
                    }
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
                Ok(self.site_operand(&site, left.c, kind))
            }
            &HirKind::Comma { left, right } => {
                let left = self.fold(context, left)?;
                let right = self.fold(context, right)?;
                let kind = ValueKind::Sequence {
                    left: Box::new(left.value),
                    right: Box::new(right.value),
                };
                Ok(self.site_operand(&site, right.c, kind))
            }
            _ => Err(ResolveError::Unimplemented(UNPORTED)),
        }
    }

    pub(super) fn enumerator(
        &mut self,
        site: &Span<()>,
        binding: BindingId,
    ) -> Result<Operand, ResolveError> {
        let value = self
            .constants
            .get(&binding)
            .ok_or(ResolveError::Internal("enumerator without a constant"))?;
        let operand = Operand {
            value: rederived(site, &value.value),
            c: value.c,
        };
        if let Some(spelling) = self.enumerator_spellings.get(&binding).cloned() {
            self.literal_spellings
                .insert(operand.value.node.id, spelling);
        }
        Ok(operand)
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

    fn site_operand(&self, site: &Span<()>, c: super::ctype::QualType, kind: ValueKind) -> Operand {
        Operand {
            value: Value {
                ty: self.ir_type(c),
                node: site.derive(kind),
            },
            c,
        }
    }
}
