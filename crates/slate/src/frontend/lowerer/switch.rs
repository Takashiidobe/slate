use super::*;

pub(super) struct SwitchArm<'a> {
    values: Vec<CaseValue<'a>>,
    default: bool,
    body: Vec<&'a slate_parser::ast::Span<ir::Statement>>,
}

#[derive(Clone, Copy)]
struct CaseValue<'a> {
    start: &'a ir::Value,
    end: Option<&'a ir::Value>,
}

pub(super) fn switch_label<'a>(
    statement: &'a ir::Statement,
    switch: BindingId,
) -> Result<Option<SwitchArm<'a>>> {
    let (value, body) = match statement {
        ir::Statement::Case {
            switch: owner,
            start,
            end,
            body,
        } if *owner == switch => (
            Some(CaseValue {
                start,
                end: end.as_ref(),
            }),
            body,
        ),
        ir::Statement::Default {
            switch: owner,
            body,
        } if *owner == switch => (None, body),
        _ => return Ok(None),
    };
    let leading = body
        .iter()
        .take_while(|statement| matches!(statement.value, ir::Statement::Comment(_)))
        .count();
    let mut arm = match body.get(leading) {
        Some(first) => match switch_label(first, switch)? {
            Some(mut nested) => {
                nested.body.splice(0..0, body[..leading].iter());
                nested.body.extend(&body[leading + 1..]);
                nested
            }
            None => SwitchArm {
                values: Vec::new(),
                default: false,
                body: body.iter().collect(),
            },
        },
        None => SwitchArm {
            values: Vec::new(),
            default: false,
            body: Vec::new(),
        },
    };
    match value {
        Some(value) => arm.values.insert(0, value),
        None => arm.default = true,
    }
    Ok(Some(arm))
}

pub(super) fn contains_switch_label(statements: &[&ir::Statement], switch: BindingId) -> bool {
    statements.iter().any(|statement| match statement {
        ir::Statement::Case { switch: owner, .. }
        | ir::Statement::Default { switch: owner, .. }
            if *owner == switch =>
        {
            true
        }
        ir::Statement::Block(body)
        | ir::Statement::LabeledBlock { body, .. }
        | ir::Statement::While { body, .. }
        | ir::Statement::DoWhile { body, .. }
        | ir::Statement::Switch { body, .. }
        | ir::Statement::Label { body, .. }
        | ir::Statement::Case { body, .. }
        | ir::Statement::Default { body, .. } => contains_switch_label(
            &body
                .iter()
                .map(|statement| &**statement)
                .collect::<Vec<_>>(),
            switch,
        ),
        ir::Statement::For { init, body, .. } => contains_switch_label(
            &init
                .iter()
                .chain(body)
                .map(|statement| &**statement)
                .collect::<Vec<_>>(),
            switch,
        ),
        ir::Statement::If {
            then_body,
            else_body,
            ..
        } => contains_switch_label(
            &then_body
                .iter()
                .chain(else_body.iter().flatten())
                .map(|statement| &**statement)
                .collect::<Vec<_>>(),
            switch,
        ),
        _ => false,
    })
}

fn switch_arms(
    id: BindingId,
    body: &[slate_parser::ast::Span<ir::Statement>],
) -> Result<Vec<SwitchArm<'_>>> {
    let statements = match body {
        [single] => match &**single {
            ir::Statement::Block(inner) => inner.as_slice(),
            _ => body,
        },
        _ => body,
    };
    let mut arms: Vec<SwitchArm> = Vec::new();
    let mut leading_comments = Vec::new();
    for statement in statements {
        match switch_label(statement, id)? {
            Some(mut arm) => {
                arm.body.splice(0..0, leading_comments.drain(..));
                arms.push(arm);
            }
            None => match arms.last_mut() {
                Some(arm) => arm.body.push(statement),
                None if matches!(statement.value, ir::Statement::Comment(_)) => {
                    leading_comments.push(statement);
                }
                None => {
                    return Err(unsupported_switch("statement before first case"));
                }
            },
        }
    }
    Ok(arms)
}

fn nests_switch_label(arm: &SwitchArm, id: BindingId) -> bool {
    contains_switch_label(
        &arm.body
            .iter()
            .map(|statement| &statement.value)
            .collect::<Vec<_>>(),
        id,
    )
}

pub(super) fn has_nested_switch_label(
    id: BindingId,
    body: &[slate_parser::ast::Span<ir::Statement>],
) -> bool {
    switch_arms(id, body).is_ok_and(|arms| arms.iter().any(|arm| nests_switch_label(arm, id)))
}

pub(super) fn ends_in_jump(statement: &ir::Statement) -> bool {
    match statement {
        ir::Statement::Break(_)
        | ir::Statement::Continue(_)
        | ir::Statement::Return(_)
        | ir::Statement::Assert {
            condition: None,
            debug_only: false,
            ..
        } => true,
        ir::Statement::Block(body) | ir::Statement::MacroExpansion { body, .. } => body
            .iter()
            .rev()
            .find(|statement| !matches!(statement.value, ir::Statement::Comment(_)))
            .is_some_and(|last| ends_in_jump(last)),
        _ => false,
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_switch(
        &mut self,
        id: BindingId,
        discriminant: &ir::Value,
        folded: Option<&ir::Number>,
        body: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Stmt> {
        let arms = switch_arms(id, body)?;
        if let Some(arm) = arms.iter().find(|arm| nests_switch_label(arm, id)) {
            return Err(at_arm(
                unsupported_switch("nested case label"),
                arm.body.first(),
            ));
        }
        let arms = merge_empty_arms(arms);
        let mut prelude = Vec::new();
        for statement in self.shared_case_lets(&arms) {
            let ir::Statement::Let(variable) = &statement.value else {
                continue;
            };
            let declaration = slate_parser::ast::Span {
                value: ir::Statement::Let(ir::Variable {
                    initializer: None,
                    ..variable.clone()
                }),
                ..statement.clone()
            };
            prelude.extend(self.lower_statement(&declaration)?);
            self.switch_lets.insert(variable.id);
        }
        let lowered = self.lower_switch_arms(id, discriminant, folded, &arms)?;
        if prelude.is_empty() {
            return Ok(lowered);
        }
        prelude.push(lowered);
        Ok(Stmt::Scope { body: prelude })
    }

    fn shared_case_lets<'a>(
        &self,
        arms: &[SwitchArm<'a>],
    ) -> Vec<&'a slate_parser::ast::Span<ir::Statement>> {
        let declares = |arm: &SwitchArm| {
            arm.body
                .iter()
                .any(|statement| matches!(statement.value, ir::Statement::Let(_)))
        };
        if !arms.iter().any(declares) {
            return Vec::new();
        }
        let mentions: Vec<HashSet<BindingId>> = arms.iter().map(arm_mentions).collect();
        let mut shared = Vec::new();
        for (index, arm) in arms.iter().enumerate() {
            for statement in &arm.body {
                let ir::Statement::Let(variable) = &statement.value else {
                    continue;
                };
                if variable.byref
                    || variable.auto_init.is_some()
                    || self.tables.variably_modified(&variable.ty)
                {
                    continue;
                }
                if mentions
                    .iter()
                    .enumerate()
                    .any(|(other, names)| other != index && names.contains(&variable.id))
                {
                    shared.push(*statement);
                }
            }
        }
        shared
    }

    fn lower_switch_arms(
        &mut self,
        id: BindingId,
        discriminant: &ir::Value,
        folded: Option<&ir::Number>,
        arms: &[SwitchArm],
    ) -> Result<Stmt> {
        if self
            .tables
            .wide_int(&discriminant.ty)
            .is_some_and(|wide| wide.exceeds_i128())
        {
            return self.lower_indexed_switch(id, discriminant, arms);
        }
        if arms[..arms.len().saturating_sub(1)]
            .iter()
            .any(falls_through)
        {
            return self.lower_fallthrough_switch(id, discriminant, folded, arms);
        }
        let mut match_arms = Vec::new();
        for arm in arms.iter().filter(|arm| !arm.default) {
            let Some(pattern) = switch_arm_pattern(arm)? else {
                continue;
            };
            match_arms.push(rust::MatchArm {
                pattern: super::case_ranges::fold_case_runs(pattern),
                body: self.lower_switch_arm(arm)?,
            });
        }
        match_arms.push(rust::MatchArm {
            pattern: rust::Pattern::Wildcard,
            body: match arms.iter().find(|arm| arm.default) {
                Some(arm) => self.lower_switch_arm(arm)?,
                None => Vec::new(),
            },
        });
        let label = self.break_label(id);
        let mut body = vec![Stmt::Match {
            expr: self.lower_folded(discriminant, folded.is_some(), Self::lower_match_scrutinee)?,
            arms: match_arms,
        }];
        structure::drop_tail_break(&mut body, &label);
        Ok(if structure::uses_label_or_exprs(&body, &label) {
            Stmt::LabeledBlock { label, body }
        } else {
            Stmt::Scope { body }
        })
    }

    fn lower_fallthrough_switch(
        &mut self,
        id: BindingId,
        discriminant: &ir::Value,
        folded: Option<&ir::Number>,
        arms: &[SwitchArm],
    ) -> Result<Stmt> {
        let case = self.next_temp();
        if let Some(live) = folded.and_then(|folded| live_arm(arms, folded)) {
            let reachable = match live {
                Some(start) => {
                    let end = arms[start..]
                        .iter()
                        .position(|arm| !falls_through(arm))
                        .map_or(arms.len(), |offset| start + offset + 1);
                    start..end
                }
                None => 0..0,
            };
            let init = Expr::Value(rust::RustValue::I64(live.map_or(-1, |index| index as i64)));
            return self.lower_case_loop(id, case, init, arms, reachable, Vec::new());
        }
        let case_index = |index: usize| Expr::Value(rust::RustValue::I64(index as i64));
        let mut dispatch = Vec::new();
        for (index, arm) in arms.iter().enumerate().filter(|(_, arm)| !arm.default) {
            if let Some(pattern) = switch_arm_pattern(arm)? {
                dispatch.push(rust::ExprMatchArm {
                    pattern: super::case_ranges::fold_case_runs(pattern),
                    value: case_index(index),
                });
            }
        }
        dispatch.push(rust::ExprMatchArm {
            pattern: rust::Pattern::Wildcard,
            value: match arms.iter().position(|arm| arm.default) {
                Some(index) => case_index(index),
                None => Expr::Value(rust::RustValue::I64(-1)),
            },
        });
        let selector =
            self.lower_folded(discriminant, folded.is_some(), Self::lower_match_scrutinee)?;
        let mut bodies = Vec::new();
        for arm in arms {
            bodies.push(Some(self.lower_switch_arm(arm)?));
        }
        let label = self.break_label(id);
        if let Some(duplicated) = self.duplicated_switch(&label, &selector, arms, &bodies)? {
            return Ok(duplicated);
        }
        let init = Expr::Match {
            expr: Box::new(selector),
            arms: dispatch,
        };
        Ok(case_loop(label, case, init, arms, bodies, Vec::new()))
    }

    fn duplicated_switch(
        &mut self,
        label: &rust::Label,
        selector: &Expr,
        arms: &[SwitchArm],
        bodies: &[Option<Vec<Stmt>>],
    ) -> Result<Option<Stmt>> {
        let mut patterns = Vec::new();
        let mut kept = Vec::new();
        let mut through = Vec::new();
        let mut needs_label = false;
        for (index, (arm, body)) in arms.iter().zip(bodies).enumerate() {
            let Some(body) = body else {
                return Ok(None);
            };
            let mut body = body.clone();
            let falls = falls_through(arm) && index + 1 < arms.len();
            if !falls && matches!(body.last(), Some(Stmt::Break(Some(last))) if last == label) {
                body.pop();
            }
            needs_label |= breaks_to(&mut body, label);
            patterns.push(switch_arm_pattern(arm)?);
            kept.push(body);
            through.push(falls);
        }
        for index in 0..arms.len() {
            if kept[index].is_empty() && through[index] && !arms[index].default {
                let merged = patterns[index].take();
                patterns[index + 1] = match (merged, patterns[index + 1].take()) {
                    (Some(rust::Pattern::Or(mut left)), Some(right)) => {
                        left.push(right);
                        Some(rust::Pattern::Or(left))
                    }
                    (Some(left), Some(right)) => Some(rust::Pattern::Or(vec![left, right])),
                    (left, right) => left.or(right),
                };
            }
        }
        let mut duplicated = 0;
        let mut match_arms = Vec::new();
        let mut wildcard = None;
        for index in 0..arms.len() {
            let pattern = if arms[index].default {
                rust::Pattern::Wildcard
            } else {
                match patterns[index].clone() {
                    Some(pattern) => super::case_ranges::fold_case_runs(pattern),
                    None => continue,
                }
            };
            let mut body = kept[index].clone();
            let mut cursor = index;
            while through[cursor] {
                cursor += 1;
                duplicated += kept[cursor]
                    .iter()
                    .filter(|stmt| !matches!(stmt, Stmt::Let { name, .. } if is_temp(name)))
                    .count();
                let mut copy = kept[cursor].clone();
                self.freshen(&mut copy);
                body.extend(copy);
            }
            let arm = rust::MatchArm { pattern, body };
            match arm.pattern {
                rust::Pattern::Wildcard => wildcard = Some(arm),
                _ => match_arms.push(arm),
            }
        }
        if duplicated > MAX_DUPLICATED_STMTS {
            return Ok(None);
        }
        match_arms.push(wildcard.unwrap_or(rust::MatchArm {
            pattern: rust::Pattern::Wildcard,
            body: Vec::new(),
        }));
        let dispatch = Stmt::Match {
            expr: selector.clone(),
            arms: match_arms,
        };
        let statement = if needs_label {
            Stmt::LabeledBlock {
                label: label.clone(),
                body: vec![dispatch],
            }
        } else {
            dispatch
        };
        Ok(Some(Stmt::Scope {
            body: vec![statement],
        }))
    }

    fn freshen(&mut self, body: &mut [Stmt]) {
        let mut renames = Vec::new();
        self.rename_temps(body, &mut renames);
        for (old, new) in renames {
            let replacement = Expr::var(new.as_str().into());
            for stmt in body.iter_mut() {
                stmt.substitute_var(&old, &replacement);
            }
        }
    }

    fn rename_temps(&mut self, body: &mut [Stmt], renames: &mut Vec<(String, String)>) {
        for stmt in body.iter_mut() {
            if let Some(name) = stmt.declared_name_mut()
                && is_temp(name)
            {
                let fresh = self.next_temp();
                renames.push((std::mem::replace(name, fresh.clone()), fresh));
            }
            for nested in stmt.child_bodies_mut() {
                self.rename_temps(nested, renames);
            }
        }
    }

    fn lower_indexed_switch(
        &mut self,
        id: BindingId,
        discriminant: &ir::Value,
        arms: &[SwitchArm],
    ) -> Result<Stmt> {
        let selector_type = self.lower_type(&discriminant.ty)?;
        let selector_init = self.lower_value(discriminant)?;
        let mut prelude = Vec::new();
        let selector = if is_local(&selector_init) {
            selector_init
        } else {
            let name = self.next_temp();
            prelude.push(Stmt::Let {
                origin: rust::LocalOrigin::Synthetic,
                name: name.clone(),
                mutable: false,
                ty: Some(selector_type),
                init: Some(selector_init),
            });
            Expr::var(name.into())
        };
        let case = self.next_temp();
        let case_index = |index: usize| Expr::Value(rust::RustValue::I64(index as i64));
        let mut init = match arms.iter().position(|arm| arm.default) {
            Some(index) => case_index(index),
            None => Expr::Value(rust::RustValue::I64(-1)),
        };
        for (index, arm) in arms
            .iter()
            .enumerate()
            .rev()
            .filter(|(_, arm)| !arm.default)
        {
            let mut condition = None;
            for value in &arm.values {
                let matches = self.lower_case_condition(&selector, *value)?;
                condition = Some(match condition {
                    None => matches,
                    Some(previous) => Expr::Binary {
                        op: BinOp::Or,
                        lhs: Box::new(previous),
                        rhs: Box::new(matches),
                    },
                });
            }
            if let Some(cond) = condition {
                init = Expr::If {
                    cond: Box::new(cond),
                    then_expr: Box::new(case_index(index)),
                    else_expr: Box::new(init),
                };
            }
        }
        self.lower_case_loop(id, case, init, arms, 0..arms.len(), prelude)
    }

    fn lower_case_condition(&mut self, selector: &Expr, value: CaseValue) -> Result<Expr> {
        let compare = |this: &mut Self, bound: &ir::Value, op: BinOp| -> Result<Expr> {
            Ok(Expr::Binary {
                op,
                lhs: Box::new(Expr::MethodCall {
                    recv: Box::new(selector.clone()),
                    method: "compare".into(),
                    args: vec![this.lower_value(bound)?],
                    unsafe_: rust::Unsafe(false),
                }),
                rhs: Box::new(Expr::Value(rust::RustValue::I64(0))),
            })
        };
        match value.end {
            None => compare(self, value.start, BinOp::Eq),
            Some(end) => Ok(Expr::Binary {
                op: BinOp::And,
                lhs: Box::new(compare(self, value.start, BinOp::Ge)?),
                rhs: Box::new(compare(self, end, BinOp::Le)?),
            }),
        }
    }

    fn lower_case_loop(
        &mut self,
        id: BindingId,
        case: String,
        init: Expr,
        arms: &[SwitchArm],
        reachable: std::ops::Range<usize>,
        body_prefix: Vec<Stmt>,
    ) -> Result<Stmt> {
        let label = self.break_label(id);
        let mut bodies = Vec::new();
        for (index, arm) in arms.iter().enumerate() {
            bodies.push(if reachable.contains(&index) {
                Some(self.lower_switch_arm(arm)?)
            } else {
                None
            });
        }
        Ok(case_loop(label, case, init, arms, bodies, body_prefix))
    }

    pub(super) fn lower_switch_operand(&mut self, value: &ir::Value) -> Result<(Expr, rust::Type)> {
        let lowered = self.lower_value(value)?;
        match self.tables.wide_int(&value.ty) {
            None => Ok((lowered, self.lower_type(&value.ty)?)),
            Some(wide) => Ok(wide.switch_operand(lowered)),
        }
    }

    fn lower_match_scrutinee(&mut self, discriminant: &ir::Value) -> Result<Expr> {
        Ok(self.lower_switch_operand(discriminant)?.0)
    }

    pub(super) fn lower_folded(
        &mut self,
        value: &ir::Value,
        folded: bool,
        lower: fn(&mut Self, &ir::Value) -> Result<Expr>,
    ) -> Result<Expr> {
        let outer = std::mem::replace(&mut self.const_layout, folded);
        let lowered = lower(self, value);
        self.const_layout = outer;
        lowered
    }

    fn lower_switch_arm(&mut self, arm: &SwitchArm) -> Result<Vec<Stmt>> {
        let mut lowered = Vec::new();
        for statement in &arm.body {
            lowered.extend(self.lower_statement(statement)?);
        }
        Ok(lowered)
    }
}

const MAX_DUPLICATED_STMTS: usize = 24;

fn case_loop(
    label: rust::Label,
    case: String,
    init: Expr,
    arms: &[SwitchArm],
    bodies: Vec<Option<Vec<Stmt>>>,
    mut body_prefix: Vec<Stmt>,
) -> Stmt {
    let case_index = |index: usize| Expr::Value(rust::RustValue::I64(index as i64));
    let mut match_arms = Vec::new();
    for (index, (arm, body)) in arms.iter().zip(bodies).enumerate() {
        let Some(mut body) = body else {
            continue;
        };
        if falls_through(arm) {
            if index + 1 < arms.len() {
                body.push(Stmt::Assign {
                    target: Expr::var(case.clone().into()),
                    value: case_index(index + 1),
                });
                body.push(Stmt::Continue(Some(label.clone())));
            } else {
                body.push(Stmt::Break(Some(label.clone())));
            }
        }
        match_arms.push(rust::MatchArm {
            pattern: rust::Pattern::I64(index as i64),
            body,
        });
    }
    match_arms.push(rust::MatchArm {
        pattern: rust::Pattern::Wildcard,
        body: vec![Stmt::Break(Some(label.clone()))],
    });
    body_prefix.push(Stmt::Let {
        origin: rust::LocalOrigin::Synthetic,
        name: case.clone(),
        mutable: true,
        ty: Some(rust::Type::Prim(Prim::I64)),
        init: Some(init),
    });
    let mut body = vec![Stmt::Match {
        expr: Expr::var(case.into()),
        arms: match_arms,
    }];
    body_prefix.push(Stmt::Loop {
        label: structure::label_needed(&mut body, &label).then_some(label),
        body,
    });
    Stmt::Scope { body: body_prefix }
}

fn is_temp(name: &str) -> bool {
    rust::is_temp_name(name)
        || name
            .strip_prefix("__t")
            .is_some_and(|index| index.parse::<u32>().is_ok())
}

fn breaks_to(body: &mut [Stmt], label: &rust::Label) -> bool {
    body.iter_mut().any(|stmt| {
        matches!(stmt, Stmt::Break(Some(target)) if target == label)
            || stmt
                .child_bodies_mut()
                .into_iter()
                .any(|nested| breaks_to(nested, label))
    })
}

fn live_arm(arms: &[SwitchArm], folded: &ir::Number) -> Option<Option<usize>> {
    let mut live = None;
    for (index, arm) in arms.iter().enumerate() {
        for value in &arm.values {
            if folded_case(value.start, value.end, folded)? && live.is_none() {
                live = Some(index);
            }
        }
    }
    Some(live.or_else(|| arms.iter().position(|arm| arm.default)))
}

pub(super) fn folded_case(
    start: &ir::Value,
    end: Option<&ir::Value>,
    folded: &ir::Number,
) -> Option<bool> {
    let value = match folded {
        ir::Number::Integer(number) => CaseNumber::Unsigned(number.to_string().parse().ok()?),
        ir::Number::SignedInteger(number) => CaseNumber::Signed(number.to_string().parse().ok()?),
        _ => return None,
    };
    let start = case_number(start).ok()?;
    let end = match end {
        Some(end) => case_number(end).ok()?,
        None => start,
    };
    Some(start.at_most(value) && value.at_most(end))
}

#[derive(Default)]
struct Mentions(HashSet<BindingId>);

impl ir::Visitor for Mentions {
    fn binding(&mut self, binding: BindingId) {
        self.0.insert(binding);
    }
}

pub(super) fn mentions(mut body: Vec<Span<ir::Statement>>) -> HashSet<BindingId> {
    let mut mentions = Mentions::default();
    ir::walk_body(&mut body, &mut mentions);
    mentions.0
}

fn arm_mentions(arm: &SwitchArm) -> HashSet<BindingId> {
    mentions(
        arm.body
            .iter()
            .map(|statement| (*statement).clone())
            .collect(),
    )
}

fn merge_empty_arms(arms: Vec<SwitchArm>) -> Vec<SwitchArm> {
    let count = arms.len();
    let mut merged: Vec<SwitchArm> = Vec::new();
    let mut pending = SwitchArm {
        values: Vec::new(),
        default: false,
        body: Vec::new(),
    };
    for (index, mut arm) in arms.into_iter().enumerate() {
        pending.values.append(&mut arm.values);
        pending.default |= arm.default;
        if index + 1 < count && arm.body.iter().all(|statement| is_empty(statement)) {
            pending.body.extend(arm.body);
            continue;
        }
        arm.body.splice(0..0, pending.body.drain(..));
        arm.values = std::mem::take(&mut pending.values);
        arm.default = std::mem::take(&mut pending.default);
        merged.push(arm);
    }
    merged
}

fn is_empty(statement: &ir::Statement) -> bool {
    match statement {
        ir::Statement::Null | ir::Statement::Comment(_) => true,
        ir::Statement::Block(body) => body.iter().all(|statement| is_empty(statement)),
        _ => false,
    }
}

fn switch_arm_pattern(arm: &SwitchArm) -> Result<Option<rust::Pattern>> {
    let mut patterns = Vec::new();
    for value in &arm.values {
        let pattern =
            case_pattern(*value).map_err(|error| error.at(Site::of(&value.start.node)))?;
        patterns.extend(pattern);
    }
    Ok(match patterns.len() {
        0 => None,
        1 => patterns.pop(),
        _ => Some(rust::Pattern::Or(patterns)),
    })
}

#[derive(Clone, Copy)]
enum CaseNumber {
    Signed(i128),
    Unsigned(u128),
}

impl CaseNumber {
    fn signed(self) -> Option<i128> {
        match self {
            CaseNumber::Signed(number) => Some(number),
            CaseNumber::Unsigned(number) => i128::try_from(number).ok(),
        }
    }

    fn unsigned(self) -> Option<u128> {
        match self {
            CaseNumber::Signed(number) => u128::try_from(number).ok(),
            CaseNumber::Unsigned(number) => Some(number),
        }
    }

    fn at_most(self, other: Self) -> bool {
        match (self.signed(), other.signed()) {
            (Some(left), Some(right)) => left <= right,
            (Some(_), None) => true,
            (None, Some(_)) => false,
            (None, None) => self.unsigned() <= other.unsigned(),
        }
    }
}

fn case_number(value: &ir::Value) -> Result<CaseNumber> {
    match &value.node.value {
        ValueKind::Constant(Number::Integer(number)) => number
            .to_string()
            .parse()
            .map(CaseNumber::Unsigned)
            .map_err(|_| unsupported_switch("case value")),
        ValueKind::Constant(Number::SignedInteger(number)) => number
            .to_string()
            .parse()
            .map(CaseNumber::Signed)
            .map_err(|_| unsupported_switch("case value")),
        ValueKind::Constant(_) => Err(unsupported_switch("case value")),
        _ => Err(Invariant::NonConstantCase.into()),
    }
}

fn case_pattern(value: CaseValue) -> Result<Option<rust::Pattern>> {
    let start = case_number(value.start)?;
    let Some(end) = value.end else {
        return Ok(Some(match start {
            CaseNumber::Signed(number) => {
                i64::try_from(number).map_or(rust::Pattern::I128(number), rust::Pattern::I64)
            }
            CaseNumber::Unsigned(number) => {
                i64::try_from(number).map_or(rust::Pattern::U128(number), rust::Pattern::I64)
            }
        }));
    };
    let end = case_number(end)?;
    if let (Some(start), Some(end)) = (start.signed(), end.signed()) {
        return Ok((start <= end).then_some(rust::Pattern::InclusiveRange { start, end }));
    }
    match (start.unsigned(), end.unsigned()) {
        (Some(start), Some(end)) => {
            Ok((start <= end).then_some(rust::Pattern::InclusiveRangeU128 { start, end }))
        }
        _ => Err(unsupported_switch("case range")),
    }
}

fn falls_through(arm: &SwitchArm) -> bool {
    !arm.body
        .iter()
        .rev()
        .find(|statement| !matches!(statement.value, ir::Statement::Comment(_)))
        .is_some_and(|last| ends_in_jump(last))
}

fn unsupported_switch(detail: &str) -> Failure {
    Construct::Switch {
        detail: detail.into(),
    }
    .into()
}

fn at_arm(
    failure: Failure,
    statement: Option<&&slate_parser::ast::Span<ir::Statement>>,
) -> Failure {
    match statement {
        Some(statement) => failure.at(Site::of(*statement)),
        None => failure,
    }
}
