use crate::interp::Scalar;
use crate::lift;
use num_bigint::{BigInt, BigUint};
use slate_ir::ast::{Loc, Span};
use slate_ir::{Evaluation, Module, Number, NumericType, Statement, Type, Value, ValueKind};

pub const DEFAULT_BUDGET: usize = 200;

struct Shrinker<F> {
    keeps: F,
    remaining: usize,
    evals: usize,
    changed: bool,
}

impl<F: FnMut(&Module) -> bool> Shrinker<F> {
    fn test(&mut self, module: &Module) -> bool {
        if self.remaining == 0 {
            return false;
        }
        if slate_fuzz::validate(module).is_err() {
            return false;
        }
        self.remaining -= 1;
        self.evals += 1;
        (self.keeps)(module)
    }

    fn accept(&mut self, module: &Module) -> bool {
        if self.test(module) {
            self.changed = true;
            true
        } else {
            false
        }
    }
}

/// Classic Zeller DDMin over an ordered list.
/// `keeps` returns `Some(true)` to accept the smaller slice, `Some(false)` to
/// reject it, or `None` to stop immediately (e.g., budget exhausted).
fn ddmin_vec<T: Clone>(mut items: Vec<T>, mut keeps: impl FnMut(&[T]) -> Option<bool>) -> Vec<T> {
    if items.len() < 2 {
        return items;
    }
    let mut n = 2usize;
    while items.len() >= 2 {
        let len = items.len();
        let chunk = len.div_ceil(n);
        let mut shrank = false;

        // When there are enough elements, try keeping a single chunk first so
        // an isolated bug drops the rest in a couple of steps.
        if len >= 4 {
            for i in 0..n {
                let start = i * chunk;
                let end = (start + chunk).min(len);
                if start >= end || end - start == len {
                    continue;
                }
                let candidate = items[start..end].to_vec();
                match keeps(&candidate) {
                    None => return items,
                    Some(true) => {
                        items = candidate;
                        shrank = true;
                        break;
                    }
                    Some(false) => {}
                }
            }
        }
        if shrank {
            n = 2;
            continue;
        }

        for i in (0..n).rev() {
            let start = i * chunk;
            let end = (start + chunk).min(len);
            if start >= end {
                continue;
            }
            let mut candidate = Vec::with_capacity(len - (end - start));
            candidate.extend_from_slice(&items[..start]);
            candidate.extend_from_slice(&items[end..]);
            match keeps(&candidate) {
                None => return items,
                Some(true) => {
                    items = candidate;
                    shrank = true;
                    break;
                }
                Some(false) => {}
            }
        }
        if shrank {
            n = (n - 1).max(2);
            continue;
        }
        if n >= len {
            break;
        }
        n = (n * 2).min(len);
    }
    items
}

fn ddmin<T: Clone, F: FnMut(&Module) -> bool>(
    shrinker: &mut Shrinker<F>,
    module: &mut Module,
    get: impl Fn(&Module) -> &[T],
    set: impl Fn(&mut Module, Vec<T>),
) {
    let items = get(module).to_vec();
    let reduced = ddmin_vec(items, |candidate| {
        if shrinker.remaining == 0 {
            return None;
        }
        set(module, candidate.to_vec());
        Some(shrinker.accept(module))
    });
    set(module, reduced);
}

fn fresh_span<T>(value: T) -> Span<T> {
    let loc = Loc::new(Default::default(), 0, 0);
    Span::new(value, loc, loc)
}

fn zero_const(ty: &Type) -> Option<Number> {
    match ty {
        Type::Bool => Some(Number::Bool(false)),
        Type::Numeric(NumericType::Integer { signed: true, .. }) => {
            Some(Number::SignedInteger(BigInt::from(0)))
        }
        Type::Numeric(NumericType::Integer { signed: false, .. }) => {
            Some(Number::Integer(BigUint::from(0u32)))
        }
        Type::Numeric(NumericType::Float(_)) => Some(Number::FloatBits(0)),
        _ => None,
    }
}

fn one_const(ty: &Type) -> Option<Number> {
    match ty {
        Type::Numeric(NumericType::Integer { signed: true, .. }) => {
            Some(Number::SignedInteger(BigInt::from(1)))
        }
        Type::Numeric(NumericType::Integer { signed: false, .. }) => {
            Some(Number::Integer(BigUint::from(1u32)))
        }
        _ => None,
    }
}

fn const_replacements(ty: &Type, current: &Number) -> Vec<Number> {
    let mut out = Vec::new();
    let is_zero = match current {
        Number::Bool(b) => !*b,
        Number::Integer(u) => *u == BigUint::from(0u32),
        Number::SignedInteger(i) => *i == BigInt::from(0),
        Number::FloatBits(bits) => *bits == 0,
        Number::DecimalFloat(_) => return out,
    };
    let is_one = match current {
        Number::Integer(u) => *u == BigUint::from(1u32),
        Number::SignedInteger(i) => *i == BigInt::from(1),
        _ => false,
    };
    if !is_zero && let Some(z) = zero_const(ty) {
        out.push(z);
    }
    if !is_zero
        && !is_one
        && let Some(o) = one_const(ty)
    {
        out.push(o);
    }
    out
}

fn unwrap_candidates(stmt: &Statement) -> Vec<Vec<Span<Statement>>> {
    match stmt {
        Statement::Block(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::MacroExpansion { body, .. }
        | Statement::Label { body, .. }
        | Statement::Case { body, .. }
        | Statement::Default { body, .. }
        | Statement::While { body, .. }
        | Statement::DoWhile { body, .. }
        | Statement::For { body, .. }
        | Statement::Switch { body, .. } => vec![body.clone()],
        Statement::If {
            then_body,
            else_body,
            ..
        } => {
            let mut out = vec![then_body.clone()];
            if let Some(eb) = else_body {
                out.push(eb.clone());
            }
            out
        }
        _ => Vec::new(),
    }
}

/// Access a `Vec<Span<Statement>>` inside a function body by index path of nested statement lists.
/// Each step selects statement `idx` and which child list slot within it.
#[derive(Clone, Copy)]
enum ListSlot {
    Body,
    Init,
    Then,
    Else,
    Eval,
}

fn list_mut<'a>(
    stmts: &'a mut Vec<Span<Statement>>,
    path: &[(usize, ListSlot)],
) -> Option<&'a mut Vec<Span<Statement>>> {
    let mut cur = stmts;
    for &(idx, slot) in path {
        let stmt = &mut cur.get_mut(idx)?.value;
        cur = match (stmt, slot) {
            (
                Statement::Block(b)
                | Statement::LabeledBlock { body: b, .. }
                | Statement::MacroExpansion { body: b, .. }
                | Statement::Label { body: b, .. }
                | Statement::Case { body: b, .. }
                | Statement::Default { body: b, .. }
                | Statement::While { body: b, .. }
                | Statement::DoWhile { body: b, .. }
                | Statement::For { body: b, .. }
                | Statement::Switch { body: b, .. },
                ListSlot::Body,
            ) => b,
            (
                Statement::If { init, .. }
                | Statement::For { init, .. }
                | Statement::Switch { init, .. },
                ListSlot::Init,
            ) => init,
            (Statement::If { then_body, .. }, ListSlot::Then) => then_body,
            (
                Statement::If {
                    else_body: Some(eb),
                    ..
                },
                ListSlot::Else,
            ) => eb,
            (
                Statement::While {
                    condition: Evaluation { statements, .. },
                    ..
                }
                | Statement::DoWhile {
                    condition: Evaluation { statements, .. },
                    ..
                }
                | Statement::For {
                    condition: Some(Evaluation { statements, .. }),
                    ..
                },
                ListSlot::Eval,
            ) => statements,
            _ => return None,
        };
    }
    Some(cur)
}

fn child_list(stmt: &Statement, slot: ListSlot) -> Option<&[Span<Statement>]> {
    match (stmt, slot) {
        (
            Statement::Block(b)
            | Statement::LabeledBlock { body: b, .. }
            | Statement::MacroExpansion { body: b, .. }
            | Statement::Label { body: b, .. }
            | Statement::Case { body: b, .. }
            | Statement::Default { body: b, .. }
            | Statement::While { body: b, .. }
            | Statement::DoWhile { body: b, .. }
            | Statement::For { body: b, .. }
            | Statement::Switch { body: b, .. },
            ListSlot::Body,
        ) => Some(b),
        (
            Statement::If { init, .. }
            | Statement::For { init, .. }
            | Statement::Switch { init, .. },
            ListSlot::Init,
        ) => Some(init),
        (Statement::If { then_body, .. }, ListSlot::Then) => Some(then_body),
        (
            Statement::If {
                else_body: Some(eb),
                ..
            },
            ListSlot::Else,
        ) => Some(eb),
        (
            Statement::While {
                condition: Evaluation { statements, .. },
                ..
            }
            | Statement::DoWhile {
                condition: Evaluation { statements, .. },
                ..
            }
            | Statement::For {
                condition: Some(Evaluation { statements, .. }),
                ..
            },
            ListSlot::Eval,
        ) => Some(statements),
        _ => None,
    }
}

fn collect_list_paths(
    stmts: &[Span<Statement>],
    prefix: &mut Vec<(usize, ListSlot)>,
    out: &mut Vec<Vec<(usize, ListSlot)>>,
) {
    for (idx, stmt) in stmts.iter().enumerate() {
        let slots: &[ListSlot] = match &stmt.value {
            Statement::Block(_)
            | Statement::LabeledBlock { .. }
            | Statement::MacroExpansion { .. }
            | Statement::Label { .. }
            | Statement::Case { .. }
            | Statement::Default { .. } => &[ListSlot::Body],
            Statement::While { .. } | Statement::DoWhile { .. } => {
                &[ListSlot::Body, ListSlot::Eval]
            }
            Statement::For { .. } => &[ListSlot::Body, ListSlot::Init, ListSlot::Eval],
            Statement::Switch { .. } => &[ListSlot::Body, ListSlot::Init],
            Statement::If { else_body, .. } => {
                if else_body.is_some() {
                    &[ListSlot::Then, ListSlot::Else, ListSlot::Init]
                } else {
                    &[ListSlot::Then, ListSlot::Init]
                }
            }
            _ => &[],
        };
        for &slot in slots {
            if let Some(child) = child_list(&stmt.value, slot) {
                prefix.push((idx, slot));
                collect_list_paths(child, prefix, out);
                out.push(prefix.clone());
                prefix.pop();
            }
        }
    }
}

fn shrink_statement_list<F: FnMut(&Module) -> bool>(
    shrinker: &mut Shrinker<F>,
    module: &mut Module,
    fn_idx: usize,
    path: &[(usize, ListSlot)],
) {
    let exists = module
        .functions
        .get_mut(fn_idx)
        .and_then(|f| f.value.body.as_mut())
        .and_then(|b| list_mut(b, path))
        .is_some();
    if !exists || shrinker.remaining == 0 {
        return;
    }

    let items = module.functions[fn_idx]
        .value
        .body
        .as_mut()
        .and_then(|b| list_mut(b, path))
        .map(|l| l.clone())
        .unwrap_or_default();
    let reduced = ddmin_vec(items, |candidate| {
        if shrinker.remaining == 0 {
            return None;
        }
        if let Some(slot) = module.functions[fn_idx]
            .value
            .body
            .as_mut()
            .and_then(|b| list_mut(b, path))
        {
            *slot = candidate.to_vec();
        }
        Some(shrinker.accept(module))
    });
    if let Some(slot) = module.functions[fn_idx]
        .value
        .body
        .as_mut()
        .and_then(|b| list_mut(b, path))
    {
        *slot = reduced;
    }

    // Try unwrapping/splicing compound statements and dropping simple metadata.
    let mut i = 0;
    while shrinker.remaining > 0 {
        let len = module.functions[fn_idx]
            .value
            .body
            .as_mut()
            .and_then(|b| list_mut(b, path))
            .map(|l| l.len())
            .unwrap_or(0);
        if i >= len {
            break;
        }
        let unwraps = module.functions[fn_idx]
            .value
            .body
            .as_mut()
            .and_then(|b| list_mut(b, path))
            .map(|l| unwrap_candidates(&l[i].value))
            .unwrap_or_default();
        let mut replaced = false;
        if !unwraps.is_empty() {
            let orig = module.functions[fn_idx]
                .value
                .body
                .as_mut()
                .and_then(|b| list_mut(b, path))
                .map(|l| l.clone())
                .unwrap_or_default();
            for inner in unwraps {
                if shrinker.remaining == 0 {
                    break;
                }
                let mut candidate = Vec::with_capacity(orig.len() + inner.len());
                candidate.extend_from_slice(&orig[..i]);
                candidate.extend(inner);
                candidate.extend_from_slice(&orig[i + 1..]);
                if let Some(slot) = module.functions[fn_idx]
                    .value
                    .body
                    .as_mut()
                    .and_then(|b| list_mut(b, path))
                {
                    *slot = candidate;
                }
                if shrinker.accept(module) {
                    replaced = true;
                    break;
                }
            }
            if !replaced
                && let Some(slot) = module.functions[fn_idx]
                    .value
                    .body
                    .as_mut()
                    .and_then(|b| list_mut(b, path))
            {
                *slot = orig;
            }
        }
        if replaced {
            continue;
        }

        // Drop atomic ordering on Write or drop initializer on Let/Temporary.
        let orig_stmt = module.functions[fn_idx]
            .value
            .body
            .as_mut()
            .and_then(|b| list_mut(b, path))
            .map(|l| l[i].value.clone());
        if let Some(orig) = orig_stmt {
            let simplified = match &orig {
                Statement::Write {
                    place,
                    value,
                    ordering: Some(_),
                    unsequenced,
                } => {
                    let mut p = place.clone();
                    p.access.atomic = false;
                    Some(Statement::Write {
                        place: p,
                        value: value.clone(),
                        ordering: None,
                        unsequenced: *unsequenced,
                    })
                }
                Statement::Let(var) if var.initializer.is_some() => {
                    let mut v = var.clone();
                    v.initializer = None;
                    Some(Statement::Let(v))
                }
                Statement::Temporary {
                    id,
                    ty,
                    initializer: Some(_),
                    unsequenced,
                } => Some(Statement::Temporary {
                    id: *id,
                    ty: ty.clone(),
                    initializer: None,
                    unsequenced: *unsequenced,
                }),
                _ => None,
            };
            if let Some(next) = simplified {
                if let Some(slot) = module.functions[fn_idx]
                    .value
                    .body
                    .as_mut()
                    .and_then(|b| list_mut(b, path))
                {
                    slot[i].value = next;
                }
                if !shrinker.accept(module)
                    && let Some(slot) = module.functions[fn_idx]
                        .value
                        .body
                        .as_mut()
                        .and_then(|b| list_mut(b, path))
                {
                    slot[i].value = orig;
                }
            }
        }
        i += 1;
    }
}

fn value_replacements(value: &Value) -> Vec<Value> {
    let mut out = Vec::new();
    let ty = &value.ty;
    let push_if_same = |out: &mut Vec<Value>, v: &Value| {
        if v.ty == *ty {
            out.push(v.clone());
        }
    };
    match &value.node.value {
        ValueKind::Constant(num) => {
            for replacement in const_replacements(ty, num) {
                out.push(Value {
                    ty: ty.clone(),
                    node: fresh_span(ValueKind::Constant(replacement)),
                });
            }
        }
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::Capture { value: operand, .. } => push_if_same(&mut out, operand),
        ValueKind::Arith { left, right, .. }
        | ValueKind::Logical { left, right, .. }
        | ValueKind::Sequence { left, right } => {
            push_if_same(&mut out, left);
            push_if_same(&mut out, right);
        }
        ValueKind::PointerOffset {
            pointer, amount, ..
        } => {
            push_if_same(&mut out, pointer);
            push_if_same(&mut out, amount);
        }
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            push_if_same(&mut out, then_value);
            push_if_same(&mut out, else_value);
            push_if_same(&mut out, condition);
        }
        ValueKind::StatementExpression(eval) => push_if_same(&mut out, &eval.value),
        ValueKind::Store {
            place,
            value: inner,
            ordering,
        } => {
            if ordering.is_some() {
                out.push(Value {
                    ty: ty.clone(),
                    node: fresh_span(ValueKind::Store {
                        place: place.clone(),
                        value: inner.clone(),
                        ordering: None,
                    }),
                });
            }
            push_if_same(&mut out, inner);
        }
        ValueKind::Read {
            place,
            ordering: Some(_),
        } => {
            out.push(Value {
                ty: ty.clone(),
                node: fresh_span(ValueKind::Read {
                    place: place.clone(),
                    ordering: None,
                }),
            });
        }
        ValueKind::Update {
            place,
            computation,
            postfix,
            ordering,
        } => {
            if ordering.is_some() {
                out.push(Value {
                    ty: ty.clone(),
                    node: fresh_span(ValueKind::Update {
                        place: place.clone(),
                        computation: computation.clone(),
                        postfix: *postfix,
                        ordering: None,
                    }),
                });
            }
            if place.ty == *ty {
                out.push(Value {
                    ty: ty.clone(),
                    node: fresh_span(ValueKind::Read {
                        place: place.clone(),
                        ordering: None,
                    }),
                });
            }
            push_if_same(&mut out, computation);
        }
        ValueKind::CompareExchange {
            place,
            expected,
            desired,
            ..
        } => {
            if place.ty == *ty {
                out.push(Value {
                    ty: ty.clone(),
                    node: fresh_span(ValueKind::Read {
                        place: place.clone(),
                        ordering: None,
                    }),
                });
            }
            push_if_same(&mut out, expected);
            push_if_same(&mut out, desired);
        }
        _ => {}
    }
    if !matches!(&value.node.value, ValueKind::Constant(_))
        && let Some(z) = zero_const(ty)
    {
        out.push(Value {
            ty: ty.clone(),
            node: fresh_span(ValueKind::Constant(z)),
        });
    }
    out
}

/// Apply one mutation to the `target`-th value node (pre-order) in `module`,
/// trying `value_replacements`. Returns the number of value nodes visited.
fn try_shrink_value_at<F: FnMut(&Module) -> bool>(
    shrinker: &mut Shrinker<F>,
    module: &mut Module,
    fn_idx: usize,
    value_path: &[usize],
) -> bool {
    let orig = {
        let Some(body) = module.functions[fn_idx].value.body.as_mut() else {
            return false;
        };
        let Some(slot) = value_at_mut(body, value_path) else {
            return false;
        };
        slot.clone()
    };
    let candidates = value_replacements(&orig);
    for cand in candidates {
        if shrinker.remaining == 0 {
            break;
        }
        if let Some(body) = module.functions[fn_idx].value.body.as_mut()
            && let Some(slot) = value_at_mut(body, value_path)
        {
            *slot = cand;
        }
        if shrinker.accept(module) {
            return true;
        }
    }
    if let Some(body) = module.functions[fn_idx].value.body.as_mut()
        && let Some(slot) = value_at_mut(body, value_path)
    {
        *slot = orig;
    }
    false
}

/// Walk values inside `stmts` using a simple pre-order index encoded as a 1-element slice.
/// Using a cursor avoids duplicating match logic for both counting and mutating.
fn value_at_mut<'a>(stmts: &'a mut [Span<Statement>], path: &[usize]) -> Option<&'a mut Value> {
    let &target = path.first()?;
    let mut cur = 0usize;
    visit_stmts_value_mut(stmts, target, &mut cur)
}

fn count_values_in_stmts(stmts: &[Span<Statement>]) -> usize {
    let mut count = 0usize;
    for stmt in stmts {
        count += count_values_in_stmt(&stmt.value);
    }
    count
}

fn count_values_in_stmt(stmt: &Statement) -> usize {
    match stmt {
        Statement::Temporary {
            initializer: Some(v),
            ..
        }
        | Statement::Expression(v)
        | Statement::Return(Some(v))
        | Statement::Assert {
            condition: Some(v), ..
        }
        | Statement::Write { value: v, .. }
        | Statement::ComputedGoto(v) => count_values_in_val(v),
        Statement::Let(var) => var.initializer.as_ref().map_or(0, count_values_in_val),
        Statement::Block(b)
        | Statement::LabeledBlock { body: b, .. }
        | Statement::MacroExpansion { body: b, .. }
        | Statement::Label { body: b, .. }
        | Statement::Default { body: b, .. } => count_values_in_stmts(b),
        Statement::Case {
            start, end, body, ..
        } => {
            count_values_in_val(start)
                + end.as_ref().map_or(0, count_values_in_val)
                + count_values_in_stmts(body)
        }
        Statement::If {
            init,
            condition,
            then_body,
            else_body,
            ..
        } => {
            count_values_in_stmts(init)
                + count_values_in_val(condition)
                + count_values_in_stmts(then_body)
                + else_body.as_deref().map_or(0, count_values_in_stmts)
        }
        Statement::While {
            condition, body, ..
        }
        | Statement::DoWhile {
            condition, body, ..
        } => {
            count_values_in_stmts(&condition.statements)
                + count_values_in_val(&condition.value)
                + count_values_in_stmts(body)
        }
        Statement::For {
            init,
            condition,
            increment,
            body,
            ..
        } => {
            count_values_in_stmts(init)
                + condition.as_ref().map_or(0, |e| {
                    count_values_in_stmts(&e.statements) + count_values_in_val(&e.value)
                })
                + increment.as_ref().map_or(0, |e| {
                    count_values_in_stmts(&e.statements) + count_values_in_val(&e.value)
                })
                + count_values_in_stmts(body)
        }
        Statement::Switch {
            init,
            discriminant,
            body,
            ..
        } => {
            count_values_in_stmts(init)
                + count_values_in_val(discriminant)
                + count_values_in_stmts(body)
        }
        _ => 0,
    }
}

fn count_values_in_val(v: &Value) -> usize {
    1 + match &v.node.value {
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::Store { value: operand, .. }
        | ValueKind::Update {
            computation: operand,
            ..
        }
        | ValueKind::FloatClass { operand, .. }
        | ValueKind::Assert {
            condition: Some(operand),
            ..
        } => count_values_in_val(operand),
        ValueKind::Capture { extent, value, .. } => {
            count_values_in_val(extent) + count_values_in_val(value)
        }
        ValueKind::Arith { left, right, .. }
        | ValueKind::Logical { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Sequence { left, right }
        | ValueKind::PointerDifference { left, right, .. }
        | ValueKind::Overflow { left, right, .. } => {
            count_values_in_val(left) + count_values_in_val(right)
        }
        ValueKind::PointerOffset {
            pointer, amount, ..
        } => count_values_in_val(pointer) + count_values_in_val(amount),
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => {
            count_values_in_val(condition)
                + count_values_in_val(then_value)
                + count_values_in_val(else_value)
        }
        ValueKind::CompareExchange {
            expected, desired, ..
        } => count_values_in_val(expected) + count_values_in_val(desired),
        ValueKind::Call {
            callee, arguments, ..
        } => {
            let c = match callee {
                slate_ir::Callee::Indirect(v) => count_values_in_val(v),
                slate_ir::Callee::Direct(_) => 0,
            };
            c + arguments.iter().map(count_values_in_val).sum::<usize>()
        }
        ValueKind::Intrinsic { arguments, .. } => arguments.iter().map(count_values_in_val).sum(),
        ValueKind::StatementExpression(eval) => {
            count_values_in_stmts(&eval.statements) + count_values_in_val(&eval.value)
        }
        _ => 0,
    }
}

fn visit_stmts_value_mut<'a>(
    stmts: &'a mut [Span<Statement>],
    target: usize,
    cur: &mut usize,
) -> Option<&'a mut Value> {
    for stmt in stmts {
        if let Some(found) = visit_stmt_value_mut(&mut stmt.value, target, cur) {
            return Some(found);
        }
    }
    None
}

fn visit_stmt_value_mut<'a>(
    stmt: &'a mut Statement,
    target: usize,
    cur: &mut usize,
) -> Option<&'a mut Value> {
    match stmt {
        Statement::Temporary {
            initializer: Some(v),
            ..
        }
        | Statement::Expression(v)
        | Statement::Return(Some(v))
        | Statement::Assert {
            condition: Some(v), ..
        }
        | Statement::Write { value: v, .. }
        | Statement::ComputedGoto(v) => visit_val_mut(v, target, cur),
        Statement::Let(var) => {
            let v = var.initializer.as_mut()?;
            visit_val_mut(v, target, cur)
        }
        Statement::Block(b)
        | Statement::LabeledBlock { body: b, .. }
        | Statement::MacroExpansion { body: b, .. }
        | Statement::Label { body: b, .. }
        | Statement::Default { body: b, .. } => visit_stmts_value_mut(b, target, cur),
        Statement::Case {
            start, end, body, ..
        } => {
            if let Some(f) = visit_val_mut(start, target, cur) {
                return Some(f);
            }
            if let Some(e) = end.as_mut()
                && let Some(f) = visit_val_mut(e, target, cur)
            {
                return Some(f);
            }
            visit_stmts_value_mut(body, target, cur)
        }
        Statement::If {
            init,
            condition,
            then_body,
            else_body,
            ..
        } => {
            if let Some(f) = visit_stmts_value_mut(init, target, cur) {
                return Some(f);
            }
            if let Some(f) = visit_val_mut(condition, target, cur) {
                return Some(f);
            }
            if let Some(f) = visit_stmts_value_mut(then_body, target, cur) {
                return Some(f);
            }
            visit_stmts_value_mut(else_body.as_deref_mut()?, target, cur)
        }
        Statement::While {
            condition, body, ..
        }
        | Statement::DoWhile {
            condition, body, ..
        } => {
            if let Some(f) = visit_stmts_value_mut(&mut condition.statements, target, cur) {
                return Some(f);
            }
            if let Some(f) = visit_val_mut(&mut condition.value, target, cur) {
                return Some(f);
            }
            visit_stmts_value_mut(body, target, cur)
        }
        Statement::For {
            init,
            condition,
            increment,
            body,
            ..
        } => {
            if let Some(f) = visit_stmts_value_mut(init, target, cur) {
                return Some(f);
            }
            if let Some(e) = condition.as_mut() {
                if let Some(f) = visit_stmts_value_mut(&mut e.statements, target, cur) {
                    return Some(f);
                }
                if let Some(f) = visit_val_mut(&mut e.value, target, cur) {
                    return Some(f);
                }
            }
            if let Some(e) = increment.as_mut() {
                if let Some(f) = visit_stmts_value_mut(&mut e.statements, target, cur) {
                    return Some(f);
                }
                if let Some(f) = visit_val_mut(&mut e.value, target, cur) {
                    return Some(f);
                }
            }
            visit_stmts_value_mut(body, target, cur)
        }
        Statement::Switch {
            init,
            discriminant,
            body,
            ..
        } => {
            if let Some(f) = visit_stmts_value_mut(init, target, cur) {
                return Some(f);
            }
            if let Some(f) = visit_val_mut(discriminant, target, cur) {
                return Some(f);
            }
            visit_stmts_value_mut(body, target, cur)
        }
        _ => None,
    }
}

fn visit_val_mut<'a>(v: &'a mut Value, target: usize, cur: &mut usize) -> Option<&'a mut Value> {
    if *cur == target {
        return Some(v);
    }
    *cur += 1;
    match &mut v.node.value {
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert { operand, .. }
        | ValueKind::Unary { operand, .. }
        | ValueKind::Store { value: operand, .. }
        | ValueKind::Update {
            computation: operand,
            ..
        }
        | ValueKind::FloatClass { operand, .. }
        | ValueKind::Assert {
            condition: Some(operand),
            ..
        } => visit_val_mut(operand, target, cur),
        ValueKind::Capture { extent, value, .. } => {
            visit_val_mut(extent, target, cur).or_else(|| visit_val_mut(value, target, cur))
        }
        ValueKind::Arith { left, right, .. }
        | ValueKind::Logical { left, right, .. }
        | ValueKind::Compare { left, right, .. }
        | ValueKind::Sequence { left, right }
        | ValueKind::PointerDifference { left, right, .. }
        | ValueKind::Overflow { left, right, .. } => {
            visit_val_mut(left, target, cur).or_else(|| visit_val_mut(right, target, cur))
        }
        ValueKind::PointerOffset {
            pointer, amount, ..
        } => visit_val_mut(pointer, target, cur).or_else(|| visit_val_mut(amount, target, cur)),
        ValueKind::Conditional {
            condition,
            then_value,
            else_value,
        } => visit_val_mut(condition, target, cur)
            .or_else(|| visit_val_mut(then_value, target, cur))
            .or_else(|| visit_val_mut(else_value, target, cur)),
        ValueKind::CompareExchange {
            expected, desired, ..
        } => visit_val_mut(expected, target, cur).or_else(|| visit_val_mut(desired, target, cur)),
        ValueKind::Call {
            callee, arguments, ..
        } => {
            if let slate_ir::Callee::Indirect(callee_val) = callee
                && let Some(f) = visit_val_mut(callee_val, target, cur)
            {
                return Some(f);
            }
            for arg in arguments {
                if let Some(f) = visit_val_mut(arg, target, cur) {
                    return Some(f);
                }
            }
            None
        }
        ValueKind::Intrinsic { arguments, .. } => {
            for arg in arguments {
                if let Some(f) = visit_val_mut(arg, target, cur) {
                    return Some(f);
                }
            }
            None
        }
        ValueKind::StatementExpression(eval) => {
            if let Some(f) = visit_stmts_value_mut(&mut eval.statements, target, cur) {
                return Some(f);
            }
            visit_val_mut(&mut eval.value, target, cur)
        }
        _ => None,
    }
}

/// Shrink `module` while `keeps_bug` returns `true` and `budget` allows.
/// Every candidate is checked with `slate_fuzz::validate` first.
/// Returns `(shrunk_module, oracle_evals_used)`.
pub fn shrink(
    module: &Module,
    budget: usize,
    keeps_bug: impl FnMut(&Module) -> bool,
) -> (Module, usize) {
    let mut current = module.clone();
    if budget == 0 {
        return (current, 0);
    }
    let mut shrinker = Shrinker {
        keeps: keeps_bug,
        remaining: budget,
        evals: 0,
        changed: false,
    };
    if !shrinker.test(&current) {
        return (current, shrinker.evals);
    }

    // Coarse-to-fine fixed-point passes bounded by `budget`.
    loop {
        if shrinker.remaining == 0 {
            break;
        }
        shrinker.changed = false;

        // 1. Module-level DDMin: drop unrelated functions and globals.
        ddmin(
            &mut shrinker,
            &mut current,
            |m| &m.functions,
            |m, v| m.functions = v,
        );
        ddmin(
            &mut shrinker,
            &mut current,
            |m| &m.globals,
            |m, v| m.globals = v,
        );

        // 2. Statement-list DDMin and unwrap inside every defined function.
        for fn_idx in 0..current.functions.len() {
            if shrinker.remaining == 0 {
                break;
            }
            if current.functions[fn_idx].value.body.is_none() {
                continue;
            }
            let mut paths = Vec::new();
            if let Some(body) = &current.functions[fn_idx].value.body {
                let mut prefix = Vec::new();
                collect_list_paths(body, &mut prefix, &mut paths);
            }
            // Shrink nested lists first, then the top-level body.
            for path in paths {
                if shrinker.remaining == 0 {
                    break;
                }
                shrink_statement_list(&mut shrinker, &mut current, fn_idx, &path);
            }
            shrink_statement_list(&mut shrinker, &mut current, fn_idx, &[]);
        }

        // 3. Expression / constant simplification.
        for fn_idx in 0..current.functions.len() {
            if shrinker.remaining == 0 {
                break;
            }
            let mut idx = 0usize;
            let mut total = current.functions[fn_idx]
                .value
                .body
                .as_deref()
                .map_or(0, count_values_in_stmts);
            while shrinker.remaining > 0 && idx < total {
                if try_shrink_value_at(&mut shrinker, &mut current, fn_idx, &[idx]) {
                    total = current.functions[fn_idx]
                        .value
                        .body
                        .as_deref()
                        .map_or(0, count_values_in_stmts);
                    continue;
                }
                idx += 1;
            }
        }

        if !shrinker.changed {
            break;
        }
    }

    (current, shrinker.evals)
}

/// Lift `function` with pinned `input` to standalone C if `lift::lift` handles it cleanly.
pub fn try_lift(module: &Module, function: &str, input: &[Scalar]) -> Option<String> {
    let entry = lift::Entry {
        function: function.to_owned(),
        arguments: input.to_vec(),
    };
    let text = lift::lift(module, Some(&[entry]));
    let skip_marker = format!("// @{function}: not lifted:");
    if text.contains(&skip_marker) || !text.contains(&format!("{function}(")) {
        None
    } else {
        Some(text)
    }
}

pub fn load_lifted(
    module: &Module,
    function: &str,
    input: &[Scalar],
) -> Result<(String, crate::program::Program), String> {
    let text = try_lift(module, function, input)
        .ok_or_else(|| "entry was skipped by the lifter".to_owned())?;
    let program = parse_lifted(module, function, input, &text)?;
    Ok((text, program))
}

fn parse_lifted(
    module: &Module,
    function: &str,
    input: &[Scalar],
    text: &str,
) -> Result<crate::program::Program, String> {
    let scratch = tempfile::tempdir().map_err(|e| e.to_string())?;
    let path = scratch.path().join("reproducer.c");
    std::fs::write(&path, text).map_err(|e| e.to_string())?;
    let args = vec![
        "-std=gnu23".to_owned(),
        format!("-target={}", module.target.triple),
    ];
    let mut program = crate::program::Program::load(&path, &args)
        .map_err(|e| format!("lifted C could not be parsed: {e}"))?;
    let names: std::collections::HashMap<String, &str> = module
        .globals
        .iter()
        .map(|global| {
            (
                lift::global_name(&global.value),
                global.value.variable.name.as_str(),
            )
        })
        .collect();
    for global in &mut program.module.globals {
        if let Some(name) = names.get(&global.value.variable.name) {
            global.value.variable.name = (*name).to_owned();
        }
    }
    compare_behavior(module, &program.module, function, input)?;
    Ok(program)
}

pub fn compare_behavior(
    left: &Module,
    right: &Module,
    function: &str,
    input: &[Scalar],
) -> Result<(), String> {
    use crate::interp::{Interpreter, Stop};
    let run = |module: &Module| {
        let function = module
            .functions
            .iter()
            .find(|f| f.name == function && f.body.is_some())
            .ok_or_else(|| "entry is missing".to_owned())?;
        Ok::<_, String>(Interpreter::new(module).run_refine(function, input.to_vec()))
    };
    let mut before = run(left)?;
    let mut after = run(right)?;
    after
        .globals
        .retain(|(name, _)| before.globals.iter().any(|(expected, _)| expected == name));
    before
        .globals
        .retain(|(name, _)| after.globals.iter().any(|(present, _)| present == name));
    let equal = match (&before.outcome, &after.outcome) {
        (Ok(a), Ok(b)) => a == b,
        (Err(Stop::Trap { at: a }), Err(Stop::Trap { at: b })) => a.op == b.op,
        (Err(Stop::Exit(a)), Err(Stop::Exit(b))) => a == b,
        (Err(Stop::Ub { kind: a, at: x }), Err(Stop::Ub { kind: b, at: y })) => {
            a == b && x.op == y.op
        }
        _ => false,
    };
    if !equal {
        return Err(format!("behavior changed: {before:?} vs {after:?}"));
    }
    if let Some(mismatch) = crate::interp::refine_state_mismatch(&before, &after)
        .or_else(|| crate::interp::refine_state_mismatch(&after, &before))
    {
        return Err(format!("observable state changed: {mismatch}"));
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::interp::{Int, IntType};
    use slate_ir::target_info::TargetInfo;
    use slate_ir::{
        Access, ArithOp, ArithSema, Function, FunctionSemantics, Linkage, Overflow, Parameter,
        Parameters, Place, PlaceKind, StorageDuration, SymbolAttributes, Variable,
    };

    fn i32_ty() -> Type {
        Type::integer(32, true)
    }

    fn int_val(n: i64) -> Value {
        Value {
            ty: i32_ty(),
            node: fresh_span(ValueKind::Constant(Number::SignedInteger(BigInt::from(n)))),
        }
    }

    fn make_module() -> Module {
        Module::new(TargetInfo::for_triple("x86_64-unknown-linux-gnu").unwrap())
    }

    fn make_fn(module: &mut Module, name: &str, body: Vec<Span<Statement>>) -> Function {
        Function {
            id: module.fresh_binding(),
            name: name.into(),
            parameters: Parameters::Prototype {
                fixed: Vec::new(),
                variadic: false,
            },
            return_type: Some(i32_ty()),
            abi: None,
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(body),
            fallthrough: None,
        }
    }

    #[test]
    fn invalid_lifted_c_is_rejected() {
        let path = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("tests/fixtures/lift_verify/changed.c");
        let source = crate::program::Program::load(&path, &[]).unwrap().module;
        let error = parse_lifted(&source, "f", &[], "int f( {").err().unwrap();
        assert!(error.contains("lifted C could not be parsed"));
    }

    #[test]
    fn ddmin_vec_minimizes_and_respects_budget() {
        let items: Vec<i32> = (0..16).collect();
        let mut budget = 100usize;
        let out = ddmin_vec(items, |slice| {
            budget = budget.checked_sub(1)?;
            Some(slice.contains(&3) && slice.contains(&11))
        });
        assert_eq!(out, vec![3, 11]);

        let items: Vec<i32> = (0..16).collect();
        let mut budget = 100usize;
        let single = ddmin_vec(items, |slice| {
            budget = budget.checked_sub(1)?;
            Some(slice.contains(&14))
        });
        assert_eq!(single, vec![14]);

        let items: Vec<i32> = (0..16).collect();
        assert_eq!(ddmin_vec(items.clone(), |_| None), items);
    }

    #[test]
    fn shrink_drops_functions_statements_blocks_and_simplifies_exprs() {
        let mut module = make_module();
        let f1 = make_fn(
            &mut module,
            "unused1",
            vec![fresh_span(Statement::Return(Some(int_val(0))))],
        );
        let f2 = make_fn(
            &mut module,
            "unused2",
            vec![fresh_span(Statement::Return(Some(int_val(0))))],
        );

        let p_id = module.fresh_binding();
        let dead_id = module.fresh_binding();
        let target_fn = Function {
            id: module.fresh_binding(),
            name: "target".into(),
            parameters: Parameters::Prototype {
                fixed: vec![fresh_span(Parameter {
                    id: p_id,
                    name: Some("x".into()),
                    ty: i32_ty(),
                    restrict: false,
                    is_const: false,
                    access: Access::default(),
                    array: None,
                })],
                variadic: false,
            },
            return_type: Some(i32_ty()),
            abi: None,
            linkage: Linkage::External,
            symbol: SymbolAttributes::default(),
            semantics: FunctionSemantics::default(),
            body: Some(vec![
                fresh_span(Statement::Let(Variable {
                    id: dead_id,
                    name: "dead".into(),
                    ty: i32_ty(),
                    storage: StorageDuration::Automatic,
                    restrict: false,
                    is_const: false,
                    access: Access::default(),
                    constexpr: false,
                    alignment: None,
                    cleanup: None,
                    register: None,
                    initializer: Some(int_val(99)),
                    auto_init: None,
                    byref: false,
                })),
                fresh_span(Statement::Block(vec![fresh_span(Statement::Return(Some(
                    Value {
                        ty: i32_ty(),
                        node: fresh_span(ValueKind::Arith {
                            op: ArithOp::Add,
                            left: Box::new(Value {
                                ty: i32_ty(),
                                node: fresh_span(ValueKind::Read {
                                    place: Place::new(
                                        i32_ty(),
                                        PlaceKind::Binding(p_id),
                                        Access::default(),
                                    ),
                                    ordering: None,
                                }),
                            }),
                            right: Box::new(int_val(42)),
                            semantics: ArithSema::Integer {
                                overflow: Overflow::Wrap,
                            },
                        }),
                    },
                )))])),
            ]),
            fallthrough: None,
        };
        module.functions.push(fresh_span(f1));
        module.functions.push(fresh_span(target_fn));
        module.functions.push(fresh_span(f2));
        slate_fuzz::validate(&module).unwrap();

        let (shrunk, evals) = shrink(&module, DEFAULT_BUDGET, |m| {
            m.functions
                .iter()
                .find(|f| f.value.name == "target")
                .is_some_and(|f| f.value.body.as_ref().is_some_and(|b| !b.is_empty()))
                && m.display(false).to_string().contains("return")
        });
        assert!(evals > 0 && evals <= DEFAULT_BUDGET);
        assert_eq!(shrunk.functions.len(), 1);
        assert_eq!(shrunk.functions[0].value.name, "target");
        let body = shrunk.functions[0].value.body.as_ref().unwrap();
        assert_eq!(body.len(), 1);
        assert!(matches!(body[0].value, Statement::Return(Some(_))));
        let text = shrunk.display(false).to_string();
        assert!(!text.contains("dead"));
        assert!(!text.contains("42"));

        // Verify try_lift succeeds on the shrunk integer function.
        let input = vec![Scalar::Int(Int::new(
            BigInt::from(5),
            IntType {
                width: 32,
                signed: true,
                boolean: false,
                bit_precise: false,
            },
        ))];
        let lifted = try_lift(&shrunk, "target", &input).unwrap();
        assert!(lifted.contains("target("));
    }
}
