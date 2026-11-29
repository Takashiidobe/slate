use super::Parser;
use super::input::{ParserInput, TokenRange};
use crate::ast::{DiscardedAssert, Expr, ExprKind, MacroExpansionId, Span};
use crate::const_expr::{self, UnaryOp};
use crate::lexer::Token;
use crate::pp::DiscardedCondition;
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashMapExt};

pub(super) struct DiscardedRegion {
    end: usize,
    expansion: MacroExpansionId,
    condition: TokenRange,
}

#[derive(Default)]
pub(super) struct DiscardedRegions(HashMap<usize, DiscardedRegion>);

impl DiscardedRegions {
    pub(super) fn append(
        tokens: &mut Vec<Span<Token>>,
        conditions: Vec<DiscardedCondition>,
    ) -> Self {
        let Some(separator) = tokens.last().map(|last| {
            let mut separator = last.clone().with_value(Token::Semi);
            separator.macro_nesting = None;
            separator
        }) else {
            return Self::default();
        };
        let mut expanded: HashMap<MacroExpansionId, Option<TokenRange>> = conditions
            .iter()
            .map(|condition| (condition.expansion, None))
            .collect();
        if expanded.is_empty() {
            return Self::default();
        }
        let mut repeated = Vec::new();
        for (position, token) in tokens.iter().enumerate() {
            for link in token
                .macro_nesting
                .iter()
                .flat_map(|nesting| nesting.iter())
            {
                match expanded.get_mut(&link.expansion) {
                    Some(Some((_, end))) if *end == position => *end += 1,
                    Some(Some((_, end))) if *end > position => {}
                    Some(Some(_)) => repeated.push(link.expansion),
                    Some(range @ None) => *range = Some((position, position + 1)),
                    None => {}
                }
            }
        }
        for expansion in repeated {
            expanded.remove(&expansion);
        }
        let mut regions = HashMap::new();
        for condition in conditions {
            let Some(Some((start, end))) = expanded.get(&condition.expansion).copied() else {
                continue;
            };
            tokens.push(separator.clone());
            let first = tokens.len();
            tokens.extend(condition.tokens);
            regions.insert(
                start,
                DiscardedRegion {
                    end,
                    expansion: condition.expansion,
                    condition: (first, tokens.len()),
                },
            );
        }
        if !regions.is_empty() {
            tokens.push(separator);
        }
        Self(regions)
    }

    fn covering(&self, start: usize, end: usize) -> Option<&DiscardedRegion> {
        self.0.get(&start).filter(|region| region.end == end)
    }
}

struct WritesOrDeclares;

impl Visitor for WritesOrDeclares {
    type Error = ();

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), ()> {
        match &expr.value {
            ExprKind::Assign { .. }
            | ExprKind::Postfix { .. }
            | ExprKind::Unary {
                op: UnaryOp::PreIncrement | UnaryOp::PreDecrement,
                ..
            }
            | ExprKind::StatementExpression(_)
            | ExprKind::Block(_)
            | ExprKind::CompoundLiteral { .. }
            | ExprKind::VaArg { .. }
            | ExprKind::LabelAddress(_)
            | ExprKind::StaticAssert(_) => Err(()),
            _ => visit::walk_expr(self, expr),
        }
    }
}

fn without_parens(mut expr: &Expr) -> &Expr {
    while let ExprKind::Paren(inner) = &expr.value {
        expr = inner;
    }
    expr
}

fn does_nothing(expr: &Expr) -> bool {
    matches!(&without_parens(expr).value, ExprKind::Cast { value, .. }
        if matches!(without_parens(value).value, ExprKind::IntegerLiteral(_)))
}

impl ParserInput {
    pub(super) fn append_discarded(&mut self, conditions: Vec<DiscardedCondition>) {
        self.code_end = self.tokens.len();
        self.discarded = DiscardedRegions::append(&mut self.tokens, conditions);
        self.reindex();
    }
}

impl Parser {
    pub(crate) fn parse_discarded_condition(
        &self,
        assert: &Expr,
        tokens: &[Span<Token>],
        start: usize,
        end: usize,
    ) {
        let input = &self.input;
        if input.discarded.0.is_empty() || !does_nothing(assert) {
            return;
        }
        let Some(base) = input.position(tokens, 0) else {
            return;
        };
        let Some(region) = input.discarded.covering(base + start, base + end) else {
            return;
        };
        let (first, last) = region.condition;
        let checkpoint = self.checkpoint();
        let condition =
            const_expr::Parser::parse_expression(&input.tokens[first..last], self.context());
        let declares_tag = self.tags.borrow().len() != checkpoint.tags;
        drop(checkpoint);
        let condition = condition
            .ok()
            .filter(|condition| !declares_tag && WritesOrDeclares.visit_expr(condition).is_ok());
        self.discarded_asserts.borrow_mut().insert(
            assert.id,
            DiscardedAssert {
                expansion: region.expansion,
                condition,
            },
        );
    }
}
