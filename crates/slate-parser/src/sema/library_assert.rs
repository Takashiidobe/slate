use super::ctype::CTypeKind;
use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::operand::Operand;
use crate::ast::{
    Expr, ExprKind, MacroCover, MacroExpansion, MacroInvocations, NodeId, TranslationUnit,
};
use crate::const_expr::{BinaryOp, StringLiteral, UnaryOp};
use crate::ir::ValueKind;
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashMapExt, HashSet};
use std::convert::Infallible;
use std::rc::Rc;

pub(super) struct LibraryAssert {
    condition: Expr,
    spelling: String,
    enclosing_arguments: HashSet<NodeId>,
}

#[derive(Default)]
pub(super) struct LibraryAsserts(HashMap<NodeId, Rc<LibraryAssert>>);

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
            };
            self.found.0.insert(*root, Rc::new(assert));
        }
        visit::walk_expr(self, expr)
    }
}

impl LibraryAsserts {
    pub(super) fn of(unit: &TranslationUnit) -> Self {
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
        conditions.found
    }

    pub(super) fn at(&self, root: NodeId) -> Option<Rc<LibraryAssert>> {
        self.0.get(&root).cloned()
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

impl Lowerer {
    fn assert_message(&self, literal: &Expr) -> Option<String> {
        let target = &self.context.target;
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

    pub(super) fn library_assert(
        &mut self,
        e: &Expr,
        assert: &LibraryAssert,
    ) -> Result<Operand, ResolveError> {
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
        let void = self.types.ctypes.qual(CTypeKind::Void);
        let kind = match condition {
            Some(condition) => {
                let value = self.expr(condition)?;
                ValueKind::Assert {
                    condition: Some(Box::new(self.condition(value.value, None)?)),
                    message,
                }
            }
            None => ValueKind::Assert {
                condition: None,
                message: Some(
                    message.unwrap_or_else(|| format!("assertion failed: {}", assert.spelling)),
                ),
            },
        };
        Ok(self.operand(e, void, kind))
    }
}
