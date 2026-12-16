use crate::counted_loops::{for_each_let, plain_access, plain_local};
use crate::def_use::{Access, DefUse};
use foldhash::{HashMap, HashSet};
use slate_parser::ast::Span;
use slate_parser::ir::{
    BindingId, Function, Place, PlaceKind, ReadVisitor, Statement, Value, ValueKind,
    walk_statements_ref, walk_value_ref,
};

pub(crate) fn analyze(function: &Function, uses: &DefUse, sunk: &mut HashSet<BindingId>) {
    let Some(body) = &function.body else {
        return;
    };
    let mut expansions = Expansions::default();
    walk_statements_ref(body, &mut expansions);
    let mut candidates = HashSet::default();
    for_each_let(body, &mut |variable| {
        if !expansions.outer_writes.contains(&variable.id)
            && variable.initializer.is_none()
            && variable.auto_init.is_none()
            && plain_local(variable)
            && !variable.byref
            && variable.alignment.is_none()
            && single_write(uses.uses(variable.id))
        {
            candidates.insert(variable.id);
        }
    });
    if candidates.is_empty() {
        return;
    }
    let mut totals = Mentions::default();
    walk_statements_ref(body, &mut totals);
    let mut lists = Lists {
        candidates: &candidates,
        totals: &totals.counts,
        sunk,
    };
    lists.scan(body);
    walk_statements_ref(body, &mut lists);
}

fn single_write(uses: &[(u32, Access)]) -> bool {
    uses.iter()
        .filter(|(_, access)| *access == Access::Write)
        .count()
        == 1
        && uses.iter().all(|(_, access)| {
            matches!(
                access,
                Access::Write | Access::Read | Access::ReadProjection
            )
        })
}

#[derive(Default)]
struct Expansions {
    outer_writes: HashSet<BindingId>,
}

impl ReadVisitor for Expansions {
    fn statement(&mut self, statement: &Statement) {
        let Statement::MacroExpansion { body, .. } = statement else {
            return;
        };
        let mut lets = HashSet::default();
        for_each_let(body, &mut |variable| {
            lets.insert(variable.id);
        });
        let mut writes = Writes::default();
        walk_statements_ref(body, &mut writes);
        self.outer_writes.extend(
            writes
                .bindings
                .into_iter()
                .filter(|binding| !lets.contains(binding)),
        );
    }
}

#[derive(Default)]
struct Writes {
    bindings: HashSet<BindingId>,
}

impl ReadVisitor for Writes {
    fn statement(&mut self, statement: &Statement) {
        if let Statement::Write {
            place:
                Place {
                    kind: PlaceKind::Binding(binding),
                    ..
                },
            ..
        } = statement
        {
            self.bindings.insert(*binding);
        }
    }
}

#[derive(Default)]
struct Mentions {
    counts: HashMap<BindingId, usize>,
    labels: bool,
}

impl ReadVisitor for Mentions {
    fn statement(&mut self, statement: &Statement) {
        self.labels |= matches!(
            statement,
            Statement::Label { .. } | Statement::Case { .. } | Statement::Default { .. }
        );
    }

    fn binding(&mut self, binding: BindingId) {
        *self.counts.entry(binding).or_default() += 1;
    }
}

struct BindingScan {
    target: BindingId,
    count: usize,
    labels: bool,
}

impl ReadVisitor for BindingScan {
    fn statement(&mut self, statement: &Statement) {
        self.labels |= matches!(
            statement,
            Statement::Label { .. } | Statement::Case { .. } | Statement::Default { .. }
        );
    }

    fn binding(&mut self, binding: BindingId) {
        if binding == self.target {
            self.count += 1;
        }
    }
}

fn scan_binding(statements: &[Span<Statement>], target: BindingId) -> BindingScan {
    let mut scan = BindingScan {
        target,
        count: 0,
        labels: false,
    };
    walk_statements_ref(statements, &mut scan);
    scan
}

fn value_mentions_binding(value: &Value, target: BindingId) -> bool {
    let mut scan = BindingScan {
        target,
        count: 0,
        labels: false,
    };
    walk_value_ref(value, &mut scan);
    scan.count > 0
}

struct Lists<'a> {
    candidates: &'a HashSet<BindingId>,
    totals: &'a HashMap<BindingId, usize>,
    sunk: &'a mut HashSet<BindingId>,
}

impl Lists<'_> {
    fn scan(&mut self, list: &[Span<Statement>]) {
        for (index, statement) in list.iter().enumerate() {
            let Statement::Write {
                place:
                    Place {
                        kind: PlaceKind::Binding(binding),
                        access,
                        ..
                    },
                value,
                ordering: None,
                ..
            } = &statement.value
            else {
                continue;
            };
            if !self.candidates.contains(binding)
                || !plain_access(access)
                || value_mentions_binding(value, *binding)
            {
                continue;
            }
            let rest = &list[index + 1..];
            let last_read = rest
                .iter()
                .rposition(|later| scan_binding(std::slice::from_ref(later), *binding).count > 0)
                .map_or(0, |position| position + 1);
            let readers = scan_binding(&rest[..last_read], *binding);
            let elsewhere = self.totals[binding]
                - readers.count
                - scan_binding(std::slice::from_ref(statement), *binding).count;
            if !readers.labels && elsewhere == 0 {
                self.sunk.insert(*binding);
            }
        }
    }
}

impl ReadVisitor for Lists<'_> {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::MacroExpansion { body, .. }
            | Statement::Block(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::While { body, .. }
            | Statement::DoWhile { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => self.scan(body),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                self.scan(then_body);
                if let Some(body) = else_body {
                    self.scan(body);
                }
            }
            Statement::For { init, body, .. } => {
                self.scan(init);
                self.scan(body);
            }
            Statement::OmpParallel(region) => self.scan(&region.body),
            #[expect(
                slate::sensitive_wildcard,
                reason = "the remaining statements hold no statement list of their own"
            )]
            _ => {}
        }
    }

    fn value(&mut self, value: &Value) {
        if let ValueKind::StatementExpression(evaluation) = &value.node.value {
            self.scan(&evaluation.statements);
        }
    }
}
