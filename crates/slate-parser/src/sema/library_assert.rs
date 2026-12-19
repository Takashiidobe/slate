use super::ctype::CTypeKind;
use super::expression::Lowerer;
use super::hir;
use super::numeric::ResolveError;
use super::operand::Operand;
use super::types::TypeResolver;
use crate::ast::{
    Expr, ExprKind, MacroCover, MacroExpansion, MacroInvocations, NodeId, TranslationUnit,
};
use crate::const_expr::{BinaryOp, StringLiteral, UnaryOp};
use crate::ir::{NameResolution, ValueKind};
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashMapExt, HashSet};
use std::convert::Infallible;
use std::rc::Rc;

pub(super) struct LibraryAssert {
    condition: Expr,
    spelling: String,
    enclosing_arguments: HashSet<NodeId>,
    debug_only: bool,
}

#[derive(Default)]
pub(super) struct LibraryAsserts {
    evaluated: HashMap<NodeId, Rc<LibraryAssert>>,
    discarded: HashMap<NodeId, Option<Rc<LibraryAssert>>>,
}

struct EvaluatedConditions<'u> {
    macros: &'u MacroInvocations,
    roots: HashMap<NodeId, (NodeId, &'u MacroExpansion)>,
    found: LibraryAsserts,
}

fn enclosing_arguments(macros: &MacroInvocations, expansion: &MacroExpansion) -> HashSet<NodeId> {
    std::iter::successors(expansion.parent, |parent| macros.expansion(*parent).parent)
        .flat_map(|parent| &macros.expansion(parent).argument_uses)
        .filter_map(|argument| match argument.cover {
            MacroCover::Expr(node) => Some(node),
            _ => None,
        })
        .collect()
}

impl Visitor for EvaluatedConditions<'_> {
    type Error = Infallible;

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Infallible> {
        if matches!(
            expr.value,
            ExprKind::SizeOfExpr(_) | ExprKind::AlignOfExpr(..) | ExprKind::CountOfExpr(_)
        ) {
            return Ok(());
        }
        if let Some((root, expansion)) = self.roots.get(&expr.id) {
            let assert = LibraryAssert {
                condition: expr.clone(),
                spelling: expansion.asserted.clone().unwrap_or_default(),
                enclosing_arguments: enclosing_arguments(self.macros, expansion),
                debug_only: false,
            };
            self.found.evaluated.insert(*root, Rc::new(assert));
        }
        visit::walk_expr(self, expr)
    }
}

impl LibraryAsserts {
    pub(super) fn of(unit: &TranslationUnit, names: &NameResolution) -> Self {
        let mut roots = HashMap::new();
        for expansion in &unit.macros.expansions {
            let (Some(_), Some(MacroCover::Expr(root))) = (&expansion.asserted, &expansion.cover)
            else {
                continue;
            };
            for argument in &expansion.argument_uses {
                if let MacroCover::Expr(condition) = argument.cover {
                    roots.insert(condition, (*root, expansion));
                }
            }
        }
        let mut conditions = EvaluatedConditions {
            macros: &unit.macros,
            roots,
            found: Self::default(),
        };
        if !conditions.roots.is_empty() {
            let Ok(()) = conditions.visit_translation_unit(unit);
        }
        let mut found = conditions.found;
        found.discarded = unit
            .discarded_asserts
            .iter()
            .map(|(root, discarded)| {
                let expansion = unit.macros.expansion(discarded.expansion);
                let named = names.discarded_asserts.contains_key(root);
                let condition = discarded.condition.clone().filter(|_| named);
                let assert = condition.map(|condition| {
                    Rc::new(LibraryAssert {
                        condition,
                        spelling: expansion.asserted.clone().unwrap_or_default(),
                        enclosing_arguments: enclosing_arguments(&unit.macros, expansion),
                        debug_only: true,
                    })
                });
                (*root, assert)
            })
            .collect();
        found
    }

    pub(super) fn at(&self, root: NodeId) -> Option<Rc<LibraryAssert>> {
        self.evaluated.get(&root).cloned()
    }

    pub(super) fn discarded_at(&self, root: NodeId) -> Option<Option<Rc<LibraryAssert>>> {
        self.discarded.get(&root).cloned()
    }
}

fn without_parens(mut e: &Expr) -> &Expr {
    while let ExprKind::Paren(inner) = &e.value {
        e = inner;
    }
    e
}

fn string(e: &Expr) -> Option<&StringLiteral> {
    match &without_parens(e).value {
        ExprKind::StringLiteral(literal) => Some(literal),
        _ => None,
    }
}

fn split_message(condition: &Expr) -> Option<(Option<&Expr>, &Expr)> {
    match &without_parens(condition).value {
        ExprKind::Binary {
            op: BinaryOp::And,
            left,
            right,
        } => {
            if string(right).is_some() {
                Some((Some(left), right))
            } else {
                string(left).map(|_| (Some(right), left))
            }
        }
        ExprKind::Unary {
            op: UnaryOp::Not,
            operand,
        } => string(operand).map(|_| (None, operand)),
        _ => None,
    }
}

impl LibraryAssert {
    fn is_enclosing_argument(&self, mut e: &Expr) -> bool {
        loop {
            if self.enclosing_arguments.contains(&e.id) {
                return true;
            }
            let ExprKind::Paren(inner) = &e.value else {
                return false;
            };
            e = inner;
        }
    }
}

impl TypeResolver {
    fn assert_message(&self, literal: &Expr) -> Option<String> {
        let target = self.target_info();
        let literal = string(literal)?;
        if literal.unit_width(target.wchar_width) != 8 {
            return None;
        }
        let bytes: Vec<u8> = literal
            .execution_units(target)
            .into_iter()
            .map(u8::try_from)
            .collect::<Result<_, _>>()
            .ok()?;
        Some(String::from_utf8_lossy(&bytes).into_owned())
    }

    pub(super) fn elaborated_assert(
        &mut self,
        assert: &LibraryAssert,
    ) -> Result<hir::Assert, ResolveError> {
        let whole = &assert.condition;
        let from_macro = assert.is_enclosing_argument(whole);
        let split = split_message(whole)
            .filter(|(_, literal)| !from_macro && !assert.is_enclosing_argument(literal))
            .and_then(|(rest, literal)| Some((rest, self.assert_message(literal)?)));
        let (condition, message) = match split {
            Some((condition, message)) => (condition, Some(message)),
            None => (Some(whole), None),
        };
        let condition = condition.filter(|condition| {
            from_macro
                || assert.is_enclosing_argument(condition)
                || self.constant_condition(condition) != Some(false)
        });
        let condition = match condition {
            Some(condition) => Some(self.operand_id(condition, Vec::new())?),
            None => None,
        };
        Ok(hir::Assert {
            condition,
            message,
            spelling: assert.spelling.clone(),
            debug_only: assert.debug_only,
        })
    }

    pub(super) fn constant_condition(&mut self, condition: &Expr) -> Option<bool> {
        if matches!(without_parens(condition).value, ExprKind::StringLiteral(_)) {
            return Some(true);
        }
        let value = self.constant_value(condition).ok()?;
        let target = self.fold_target();
        let number = if self.ctypes.is_pointer(value.c) {
            super::fold::pointer_address(&value.value, target)?
        } else {
            super::fold::integer_constant(&value.value, target)?
        };
        Some(number.sign() != num_bigint::Sign::NoSign)
    }
}

impl Lowerer {
    pub(super) fn library_assert(
        &mut self,
        e: &Expr,
        assert: &LibraryAssert,
        elaborated: hir::Assert,
    ) -> Result<Operand, ResolveError> {
        let void = self.types.ctypes.qual(CTypeKind::Void);
        let kind = match elaborated.condition {
            Some(_) => {
                let condition = if elaborated.message.is_some() {
                    split_message(&assert.condition).and_then(|(rest, _)| rest)
                } else {
                    Some(&assert.condition)
                }
                .ok_or(ResolveError::Internal("assert condition outside its macro"))?;
                let value = self.expr(condition)?;
                ValueKind::Assert {
                    condition: Some(Box::new(self.condition(value.value, None)?)),
                    message: elaborated.message,
                    debug_only: elaborated.debug_only,
                }
            }
            None => ValueKind::Assert {
                condition: None,
                message: Some(
                    elaborated
                        .message
                        .unwrap_or_else(|| format!("assertion failed: {}", elaborated.spelling)),
                ),
                debug_only: elaborated.debug_only,
            },
        };
        Ok(self.operand(e, void, kind))
    }

    pub(super) fn discarded_assert(
        &mut self,
        e: &Expr,
        assert: Option<&LibraryAssert>,
        elaborated: Option<hir::Assert>,
    ) -> Operand {
        let diagnostics = self.types.diagnostics.len();
        let lowered = assert
            .zip(elaborated)
            .and_then(|(assert, elaborated)| self.library_assert(e, assert, elaborated).ok());
        self.types.diagnostics.truncate(diagnostics);
        lowered.unwrap_or_else(|| {
            let void = self.types.ctypes.qual(CTypeKind::Void);
            self.operand(e, void, ValueKind::Void)
        })
    }
}
