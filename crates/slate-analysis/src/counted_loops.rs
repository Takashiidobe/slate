use crate::def_use::{self, DefUse, deep};
use crate::loop_elements::{self, Elements};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use num_bigint::BigInt;
use slate_parser::ast::Span;
use slate_parser::ir::*;

#[derive(Debug, Clone)]
pub struct CountedLoop {
    pub index: BindingId,
    pub start: Value,
    pub end: Value,
    pub inclusive: bool,
    pub elements: Option<Elements>,
}

struct Scope<'a> {
    plain: HashSet<BindingId>,
    locals: HashMap<BindingId, &'a Variable>,
    def_use: DefUse,
    function_body: &'a [Span<Statement>],
    macro_values: &'a MacroValues,
}

pub(crate) fn analyze(
    function: &Function,
    macro_values: &MacroValues,
    loops: &mut HashMap<BindingId, CountedLoop>,
    range_indices: &mut HashSet<BindingId>,
) {
    let Some(body) = &function.body else {
        return;
    };
    let def_use = DefUse::of(body);
    let mut plain = HashSet::new();
    if let Parameters::Prototype { fixed, .. } = &function.parameters {
        plain.extend(
            fixed
                .iter()
                .filter(|parameter| plain_access(&parameter.value.access))
                .map(|parameter| parameter.value.id),
        );
    }
    collect_locals(body, &mut plain);
    plain.retain(|id| !def_use.escapes(*id));
    let mut locals = HashMap::new();
    for_each_let(body, &mut |variable| {
        locals.insert(variable.id, variable);
    });
    let scope = Scope {
        plain,
        locals,
        def_use,
        function_body: body,
        macro_values,
    };
    let mut assigned = HashMap::new();
    let mut expansion_outer = HashSet::new();
    mark(
        body,
        &scope,
        None,
        loops,
        &mut assigned,
        &mut expansion_outer,
    );
    for (index, statements) in assigned {
        if !expansion_outer.contains(&index) && range_only(&scope, index, &statements) {
            range_indices.insert(index);
        } else {
            for statement in statements {
                loops.remove(&statement);
            }
        }
    }
}

fn range_only(scope: &Scope, index: BindingId, statements: &[BindingId]) -> bool {
    let Some(variable) = scope.locals.get(&index) else {
        return false;
    };
    if variable
        .initializer
        .as_ref()
        .is_some_and(|value| integer_constant(value).is_none())
    {
        return false;
    }
    let Some(extents) = statements
        .iter()
        .map(|statement| scope.def_use.extent(*statement))
        .collect::<Option<Vec<_>>>()
    else {
        return false;
    };
    let uses = scope.def_use.uses(index);
    let enters_by_write = extents.iter().all(|extent| {
        uses.iter()
            .filter(|(position, _)| *position > extent.start && extent.contains(position))
            .min_by_key(|(position, _)| *position)
            .is_some_and(|(_, access)| *access == def_use::Access::Write)
    });
    enters_by_write
        && uses.iter().all(|(position, access)| {
            *access == def_use::Access::Initialize
                || extents.iter().any(|extent| extent.contains(position))
        })
}

pub(crate) fn plain_access(access: &Access) -> bool {
    !access.volatile && !access.atomic
}

fn collect_locals(body: &[Span<Statement>], plain: &mut HashSet<BindingId>) {
    for_each_let(body, &mut |variable| {
        if plain_local(variable) {
            plain.insert(variable.id);
        }
    });
}

pub(crate) fn plain_local(variable: &Variable) -> bool {
    variable.storage == StorageDuration::Automatic
        && plain_access(&variable.access)
        && variable.register.is_none()
        && variable.cleanup.is_none()
}

pub(crate) fn for_each_let<'a>(body: &'a [Span<Statement>], visit: &mut impl FnMut(&'a Variable)) {
    for statement in body {
        deep(|| match &statement.value {
            Statement::Let(variable) => visit(variable),
            Statement::MacroExpansion { body, .. }
            | Statement::Block(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::While { body, .. }
            | Statement::DoWhile { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => for_each_let(body, visit),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                for_each_let(then_body, visit);
                if let Some(body) = else_body {
                    for_each_let(body, visit);
                }
            }
            Statement::For { init, body, .. } => {
                for_each_let(init, visit);
                for_each_let(body, visit);
            }
            _ => {}
        });
    }
}

fn mark(
    body: &[Span<Statement>],
    scope: &Scope,
    expansion_lets: Option<&HashSet<BindingId>>,
    loops: &mut HashMap<BindingId, CountedLoop>,
    assigned: &mut HashMap<BindingId, Vec<BindingId>>,
    expansion_outer: &mut HashSet<BindingId>,
) {
    for statement in body {
        deep(|| match &statement.value {
            Statement::MacroExpansion { body, .. } => {
                let mut lets = HashSet::new();
                for_each_let(body, &mut |variable| {
                    lets.insert(variable.id);
                });
                mark(body, scope, Some(&lets), loops, assigned, expansion_outer);
            }
            Statement::Block(body)
            | Statement::Defer(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::While { body, .. }
            | Statement::DoWhile { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => mark(
                body,
                scope,
                expansion_lets,
                loops,
                assigned,
                expansion_outer,
            ),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                mark(
                    then_body,
                    scope,
                    expansion_lets,
                    loops,
                    assigned,
                    expansion_outer,
                );
                if let Some(body) = else_body {
                    mark(
                        body,
                        scope,
                        expansion_lets,
                        loops,
                        assigned,
                        expansion_outer,
                    );
                }
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                mark(
                    init,
                    scope,
                    expansion_lets,
                    loops,
                    assigned,
                    expansion_outer,
                );
                mark(
                    body,
                    scope,
                    expansion_lets,
                    loops,
                    assigned,
                    expansion_outer,
                );
                let head = init.last().and_then(|last| head(&last.value, scope));
                if let Some(head) = head
                    && let Some(mut counted) =
                        recognize(*id, head, condition.as_ref(), increment.as_ref(), scope)
                {
                    counted.elements = scope.def_use.body(*id).and_then(|range| {
                        loop_elements::elements(
                            &loop_elements::Inputs {
                                function_body: scope.function_body,
                                locals: &scope.locals,
                                def_use: &scope.def_use,
                                macro_values: scope.macro_values,
                            },
                            &counted,
                            body,
                            &range,
                        )
                    });
                    if matches!(head.kind, HeadKind::Write) {
                        assigned.entry(counted.index).or_default().push(*id);
                        if expansion_lets.is_some_and(|lets| !lets.contains(&counted.index)) {
                            expansion_outer.insert(counted.index);
                        }
                    }
                    loops.insert(*id, counted);
                }
            }
            _ => {}
        });
    }
}

#[derive(Clone, Copy)]
enum HeadKind {
    Let,
    Write,
}

#[derive(Clone, Copy)]
struct Head<'a> {
    kind: HeadKind,
    index: &'a Variable,
    start: &'a Value,
}

fn head<'a>(statement: &'a Statement, scope: &Scope<'a>) -> Option<Head<'a>> {
    match statement {
        Statement::Let(index) => Some(Head {
            kind: HeadKind::Let,
            index,
            start: index.initializer.as_ref()?,
        }),
        Statement::Write {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    access,
                    ..
                },
            value,
            ordering: None,
            ..
        } if plain_access(access) => {
            let index = *scope.locals.get(id)?;
            let mut reads = HashSet::new();
            (index.alignment.is_none()
                && !index.byref
                && invariant(value, &mut reads)
                && !reads.contains(id))
            .then_some(Head {
                kind: HeadKind::Write,
                index,
                start: value,
            })
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "a counted loop's index is declared or assigned by the last init statement; nothing else names it"
        )]
        _ => None,
    }
}

fn recognize(
    id: BindingId,
    head: Head,
    condition: Option<&Evaluation>,
    increment: Option<&Evaluation>,
    scope: &Scope,
) -> Option<CountedLoop> {
    let index = head.index;
    let Type::Numeric(NumericType::Integer { .. }) = index.ty else {
        return None;
    };
    if !scope.plain.contains(&index.id) {
        return None;
    }
    let start = head.start.clone();
    let condition = condition?;
    if !condition.statements.is_empty() {
        return None;
    }
    let ValueKind::Compare {
        op, left, right, ..
    } = &condition.value.node.value
    else {
        return None;
    };
    let (end, inclusive) = match op {
        CompareOp::Lt if reads(left, index.id) => (right, false),
        CompareOp::Gt if reads(right, index.id) => (left, false),
        CompareOp::Le if reads(left, index.id) => (right, true),
        CompareOp::Ge if reads(right, index.id) => (left, true),
        _ => return None,
    };
    if end.ty != index.ty {
        return None;
    }
    if inclusive && !below_max(end, &index.ty) {
        return None;
    }
    let mut end_reads = HashSet::new();
    if !invariant(end, &mut end_reads)
        || end_reads.contains(&index.id)
        || !end_reads.iter().all(|id| scope.plain.contains(id))
    {
        return None;
    }
    if !unit_increment(increment?, index.id) {
        return None;
    }
    let body = scope.def_use.body(id)?;
    if !scope.def_use.structured(&body)
        || scope.def_use.touched_in(index.id, &body)
        || end_reads
            .iter()
            .any(|id| scope.def_use.touched_in(*id, &body))
    {
        return None;
    }
    Some(CountedLoop {
        index: index.id,
        start,
        end: (**end).clone(),
        inclusive,
        elements: None,
    })
}

fn reads(value: &Value, id: BindingId) -> bool {
    matches!(
        &value.node.value,
        ValueKind::Read { place, ordering: None }
            if matches!(place.kind, PlaceKind::Binding(read) if read == id)
    )
}

fn invariant(value: &Value, reads: &mut HashSet<BindingId>) -> bool {
    match &value.node.value {
        ValueKind::Constant(_) | ValueKind::LayoutQuery { .. } => true,
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. } => invariant(operand, reads),
        ValueKind::Arith { left, right, .. } => invariant(left, reads) && invariant(right, reads),
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    access,
                    ..
                },
            ordering: None,
        } if plain_access(access) => {
            reads.insert(*id);
            true
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "invariant only accepts pure arithmetic over constants and plain local reads; any other kind may change across iterations"
        )]
        _ => false,
    }
}

fn unit_increment(increment: &Evaluation, index: BindingId) -> bool {
    if !matches!(increment.value.node.value, ValueKind::Void) {
        return false;
    }
    let mut temporaries: HashMap<BindingId, &Value> = HashMap::new();
    let mut written = None;
    for statement in &increment.statements {
        match &statement.value {
            Statement::Temporary {
                id,
                initializer: Some(value),
                ..
            } => {
                temporaries.insert(*id, resolve(value, &temporaries));
            }
            Statement::Write {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                value,
                ordering: None,
                ..
            } if *id == index && written.is_none() => {
                written = Some(resolve(value, &temporaries));
            }
            Statement::Expression(Value {
                node:
                    Span {
                        value:
                            ValueKind::Update {
                                place:
                                    Place {
                                        kind: PlaceKind::Binding(id),
                                        ..
                                    },
                                computation,
                                ordering: None,
                                ..
                            },
                        ..
                    },
                ..
            }) if *id == index && written.is_none() => {
                written = Some(computation);
            }
            _ => return false,
        }
    }
    let Some(ValueKind::Arith {
        op: ArithOp::Add,
        left,
        right,
        ..
    }) = written.map(|value| &value.node.value)
    else {
        return false;
    };
    (matches!(left.node.value, ValueKind::OldValue) || reads(resolve(left, &temporaries), index))
        && integer_constant(right).is_some_and(|one| one == BigInt::from(1))
}

fn resolve<'a>(value: &'a Value, temporaries: &HashMap<BindingId, &'a Value>) -> &'a Value {
    match &value.node.value {
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ..
        } => temporaries.get(id).copied().unwrap_or(value),
        _ => value,
    }
}

fn integer_range(ty: &Type) -> Option<(BigInt, BigInt)> {
    let Type::Numeric(NumericType::Integer { width, signed, .. }) = ty else {
        return None;
    };
    Some(if *signed {
        let half = BigInt::from(1) << (width - 1);
        (-half.clone(), half - 1)
    } else {
        (BigInt::from(0), (BigInt::from(1) << width) - 1)
    })
}

pub fn integer_constant(value: &Value) -> Option<BigInt> {
    let constant = match &value.node.value {
        ValueKind::Constant(Number::Integer(value)) => BigInt::from(value.clone()),
        ValueKind::Constant(Number::SignedInteger(value)) => value.clone(),
        ValueKind::LayoutQuery { amount, .. } => BigInt::from(*amount),
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
            integer_constant(operand)?
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "integer constants and their conversions are listed; anything else is not a literal bound"
        )]
        _ => return None,
    };
    let (min, max) = integer_range(&value.ty)?;
    (min <= constant && constant <= max).then_some(constant)
}

fn below_max(end: &Value, ty: &Type) -> bool {
    match (slate_parser::sema::fold_integer(end), integer_range(ty)) {
        (Some(end), Some((_, max))) => end < max,
        _ => false,
    }
}
