use super::ctype::QualType;
use super::hir::{Category, Expr as HirExpr, ExprId, ExprKind as HirKind, UnaryArith, Update};
use super::numeric::{Context, ResolveError};
use super::operand::Operand;
use super::typer::{Slot, Step, Typed};
use super::types::TypeResolver;
use crate::ast::{Expr, ExprKind, NodeId};
use crate::const_expr::{AssignOp, BinaryOp, PostfixOp, UnaryOp};
use crate::ir::{LiteralSpelling, ValueKind};

#[derive(Default)]
pub(super) struct Pending {
    owner: Option<NodeId>,
    slots: Vec<(Slot, Vec<Step>)>,
    computation: Option<QualType>,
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

impl TypeResolver {
    pub(super) fn records_into_pending(&self, owner: NodeId) -> bool {
        self.pending.owner == Some(owner)
    }

    pub(super) fn pend_steps(&mut self, slot: Slot, steps: Vec<Step>) {
        self.pending.slots.push((slot, steps));
    }

    pub(super) fn pend_computation(&mut self, computation: QualType) {
        self.pending.computation = Some(computation);
    }

    pub(super) fn build_hir(
        &mut self,
        e: &Expr,
        typed: Typed,
        mut pending: Pending,
    ) -> Result<(), ResolveError> {
        let kind = self.hir_kind(e, typed, &mut pending)?;
        self.flush_pending(e.id, pending);
        let category = if typed.lvalue {
            Category::LValue
        } else {
            Category::RValue
        };
        let id = self.hir.add_expr(HirExpr {
            ty: typed.c,
            category,
            kind,
        })?;
        self.hir_ids.insert(e.id, id);
        Ok(())
    }

    fn hir_kind(
        &mut self,
        e: &Expr,
        typed: Typed,
        pending: &mut Pending,
    ) -> Result<HirKind, ResolveError> {
        Ok(match &e.value {
            ExprKind::IntegerLiteral(literal) if !literal.imaginary => self.literal_hir(e)?,
            ExprKind::BoolLiteral(_) => self.literal_hir(e)?,
            ExprKind::CharLiteral(literal) => {
                let (c, number) = self.character_constant(literal)?;
                HirKind::Constant {
                    value: self.operand(e, c, ValueKind::Constant(number)),
                    spelling: Some(LiteralSpelling::character(literal)),
                }
            }
            ExprKind::NullPtrLiteral => HirKind::Null,
            ExprKind::Cast { value, .. } if !typed.lvalue => {
                let from = self.operand_type(value)?;
                match self.union_cast_member(typed.c, from)? {
                    Some(member) => HirKind::UnionCast {
                        member,
                        operand: self.operand_id(value, Vec::new())?,
                    },
                    None => HirKind::Cast(self.operand_id(value, pending.take(Slot::Operand))?),
                }
            }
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
            },
            ExprKind::Assign { op, target, value } => {
                let op = super::expression::assignment_operator(*op)?;
                let value = self.operand_id(value, Vec::new())?;
                self.update(op, target, Some(value), pending)?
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
                self.update(op, operand, None, pending)?
            }
            ExprKind::Postfix { op, operand } => {
                let op = if *op == PostfixOp::Decrement {
                    BinaryOp::Sub
                } else {
                    BinaryOp::Add
                };
                self.update(op, operand, None, pending)?
            }
            ExprKind::Comma { left, right } => HirKind::Comma {
                left: self.place_id(left)?,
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
            _ => HirKind::Ast,
        })
    }

    fn literal_hir(&mut self, e: &Expr) -> Result<HirKind, ResolveError> {
        let context = Context::for_dialect(self.dialect());
        let (value, spelling) = self.literal_constant(&context, e)?;
        Ok(HirKind::Constant { value, spelling })
    }

    pub(super) fn hir_node(&self, owner: NodeId) -> Option<&HirExpr> {
        self.hir_ids.get(&owner).map(|&id| &self.hir[id])
    }

    pub(super) fn constant_operand(&mut self, e: &Expr) -> Result<Operand, ResolveError> {
        self.typed(e)?;
        let Some(HirExpr {
            kind: HirKind::Constant { value, spelling },
            ..
        }) = self.hir_node(e.id)
        else {
            return Err(ResolveError::Internal("literal without a HIR constant"));
        };
        let (value, spelling) = (value.clone(), spelling.clone());
        let operand = self.operand(e, value.c, value.value.node.value);
        if let Some(spelling) = spelling {
            self.literal_spellings
                .insert(operand.value.node.id, spelling);
        }
        Ok(operand)
    }

    fn update(
        &mut self,
        op: BinaryOp,
        target: &Expr,
        value: Option<ExprId>,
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
        Ok(HirKind::Update(Update {
            op,
            target: self.place_id(target)?,
            value,
            old: pending.take(Slot::Left),
            right: pending.take(Slot::Right),
            computation,
            back,
        }))
    }

    fn flush_pending(&mut self, owner: NodeId, pending: Pending) {
        for (slot, steps) in pending.slots {
            self.operand_conversions.insert((owner, slot), steps);
        }
        if let Some(computation) = pending.computation {
            self.computation_types.insert(owner, computation);
        }
    }

    fn place_id(&mut self, e: &Expr) -> Result<ExprId, ResolveError> {
        self.typed(e)?;
        self.hir_ids.get(&e.id).copied().ok_or(UNBUILT_OPERAND)
    }

    fn operand_id(&mut self, e: &Expr, steps: Vec<Step>) -> Result<ExprId, ResolveError> {
        let typed = self.typed(e)?;
        let mut id = self.hir_ids.get(&e.id).copied().ok_or(UNBUILT_OPERAND)?;
        let decays = self.ctypes.element(typed.c).is_some() || self.ctypes.is_function(typed.c);
        if decays || typed.lvalue {
            let kind = if decays {
                HirKind::Decay(id)
            } else {
                HirKind::Load(id)
            };
            let ty = self.rvalue_type(typed);
            id = self.hir.add_expr(HirExpr {
                ty,
                category: Category::RValue,
                kind,
            })?;
        }
        for step in steps {
            id = self.hir.add_expr(HirExpr {
                ty: step.to,
                category: Category::RValue,
                kind: HirKind::Convert { step, operand: id },
            })?;
        }
        Ok(id)
    }

    pub(super) fn slot_steps(&self, owner: NodeId, slot: Slot) -> Option<Vec<Step>> {
        self.hir_ids
            .get(&owner)
            .and_then(|&id| self.hir.slot_steps(id, slot))
            .or_else(|| self.operand_conversions.get(&(owner, slot)).cloned())
    }

    pub(super) fn computation_of(&self, owner: NodeId) -> Option<QualType> {
        self.hir_ids
            .get(&owner)
            .and_then(|&id| self.hir.computation(id))
            .or_else(|| self.computation_types.get(&owner).copied())
    }
}
