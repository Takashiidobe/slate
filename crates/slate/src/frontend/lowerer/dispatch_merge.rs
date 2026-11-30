use std::collections::BTreeMap;

use super::{HashMap, HashMapExt, HashSet, HashSetExt};

use super::structure::{bodies, settle_labels};
use crate::backend::rust_ast::{Expr, Label, MatchArm, Pattern, RustValue, Stmt};

const SMALL: usize = 12;
const DUPLICATES: usize = 16;

pub(super) fn merge_states(arms: &mut Vec<MatchArm>, pinned: &HashSet<i64>) {
    let dispatch = Label::new("__slate_dispatch");
    let mut bodies = BTreeMap::new();
    let mut order = Vec::new();
    let mut rest = Vec::new();
    for arm in std::mem::take(arms) {
        match arm.pattern {
            Pattern::I64(key) if !pinned.contains(&key) => {
                order.push(Some(key));
                bodies.insert(key, arm.body);
            }
            _ => {
                order.push(None);
                rest.push(arm);
            }
        }
    }
    let mut fixed: Vec<Vec<Stmt>> = rest
        .iter_mut()
        .map(|arm| std::mem::take(&mut arm.body))
        .collect();
    loop {
        for body in bodies.values_mut().chain(fixed.iter_mut()) {
            hoist_joins(body, &dispatch);
        }
        let mut referrers = HashMap::<i64, HashSet<Owner>>::new();
        let mut counts = HashMap::<i64, usize>::new();
        let mut blocked = HashSet::new();
        for (key, body) in &bodies {
            scan(
                body,
                Owner::State(*key),
                &dispatch,
                &mut referrers,
                &mut counts,
                &mut blocked,
            );
        }
        for (index, body) in fixed.iter().enumerate() {
            scan(
                body,
                Owner::Fixed(index),
                &dispatch,
                &mut referrers,
                &mut counts,
                &mut blocked,
            );
        }
        let mut dirty = HashSet::new();
        let mut changed = false;
        let candidates: Vec<i64> = bodies.keys().copied().collect();
        for key in candidates {
            if dirty.contains(&key) || blocked.contains(&key) {
                continue;
            }
            let Some(count) = counts.get(&key).copied() else {
                continue;
            };
            let Some(body) = bodies.get_mut(&key) else {
                continue;
            };
            let Some(owners) = referrers.get(&key) else {
                continue;
            };
            if escapes(body) {
                continue;
            }
            if owners.contains(&Owner::State(key)) {
                let label = Label::new(format!("__slate_loop_{key}"));
                let mut looped = std::mem::take(body);
                splice(
                    &mut looped,
                    key,
                    &[Stmt::Continue(Some(label.clone()))],
                    &dispatch,
                );
                *body = vec![Stmt::Loop {
                    label: Some(label),
                    body: looped,
                }];
                dirty.insert(key);
                changed = true;
                continue;
            }
            let inline = count == 1 || (count <= DUPLICATES && size(body) <= SMALL);
            if !inline && owners.len() != 1 {
                continue;
            }
            let body = bodies.remove(&key).unwrap_or_default();
            let mut successors = HashSet::new();
            targets(&body, &mut successors);
            if inline && count > 1 {
                dirty.extend(successors.iter().copied());
            }
            let owners: Vec<Owner> = referrers.remove(&key).into_iter().flatten().collect();
            for owner in &owners {
                let target = match owner {
                    Owner::State(state) => bodies.get_mut(state),
                    Owner::Fixed(index) => fixed.get_mut(*index),
                };
                let Some(target) = target else {
                    continue;
                };
                if inline {
                    splice(target, key, &body, &dispatch);
                } else {
                    let label = Label::new(format!("__slate_join_{key}"));
                    let mut joined = std::mem::take(target);
                    splice(
                        &mut joined,
                        key,
                        &[Stmt::Break(Some(label.clone()))],
                        &dispatch,
                    );
                    target.push(Stmt::LabeledBlock {
                        label,
                        body: joined,
                    });
                    target.extend(body.iter().cloned());
                }
            }
            for successor in successors {
                let entry = referrers.entry(successor).or_default();
                entry.remove(&Owner::State(key));
                entry.extend(owners.iter().copied());
            }
            changed = true;
        }
        if !changed {
            break;
        }
    }
    for body in bodies.values_mut().chain(fixed.iter_mut()) {
        settle_labels(body);
    }
    let mut fixed = fixed.into_iter();
    let mut rest = rest.into_iter();
    for slot in order {
        match slot {
            Some(key) => {
                if let Some(body) = bodies.remove(&key) {
                    arms.push(MatchArm {
                        pattern: Pattern::I64(key),
                        body,
                    });
                }
            }
            None => {
                if let (Some(mut arm), Some(body)) = (rest.next(), fixed.next()) {
                    arm.body = body;
                    arms.push(arm);
                }
            }
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq, Hash)]
enum Owner {
    State(i64),
    Fixed(usize),
}

fn assigned(stmt: &Stmt) -> Option<i64> {
    match stmt {
        Stmt::Assign {
            target: Expr::Var { name, .. },
            value: Expr::Value(RustValue::Usize(state)),
        } if name.as_str() == "__slate_state" => i64::try_from(*state).ok(),
        _ => None,
    }
}

fn jump_at(body: &[Stmt], index: usize, dispatch: &Label) -> Option<i64> {
    let state = assigned(body.get(index)?)?;
    matches!(body.get(index + 1), Some(Stmt::Continue(Some(label))) if label == dispatch)
        .then_some(state)
}

fn is_loop(stmt: &Stmt) -> bool {
    matches!(
        stmt,
        Stmt::Loop { .. } | Stmt::While { .. } | Stmt::For { .. }
    )
}

fn scan(
    body: &[Stmt],
    owner: Owner,
    dispatch: &Label,
    referrers: &mut HashMap<i64, HashSet<Owner>>,
    counts: &mut HashMap<i64, usize>,
    blocked: &mut HashSet<i64>,
) {
    for (index, stmt) in body.iter().enumerate() {
        if let Some(state) = assigned(stmt) {
            *counts.entry(state).or_default() += 1;
            referrers.entry(state).or_default().insert(owner);
            if jump_at(body, index, dispatch).is_none() {
                blocked.insert(state);
            }
        }
        for child in bodies(stmt) {
            scan(child, owner, dispatch, referrers, counts, blocked);
        }
    }
}

fn targets(body: &[Stmt], out: &mut HashSet<i64>) {
    for stmt in body {
        if let Some(state) = assigned(stmt) {
            out.insert(state);
        }
        for child in bodies(stmt) {
            targets(child, out);
        }
    }
}

fn escapes(body: &[Stmt]) -> bool {
    body.iter().any(|stmt| match stmt {
        Stmt::Break(None) | Stmt::Continue(None) => true,
        stmt if is_loop(stmt) => false,
        stmt => bodies(stmt).into_iter().any(|child| escapes(child)),
    })
}

fn size(body: &[Stmt]) -> usize {
    body.iter()
        .map(|stmt| {
            1 + bodies(stmt)
                .into_iter()
                .map(|child| size(child))
                .sum::<usize>()
        })
        .sum()
}

fn splice(body: &mut Vec<Stmt>, key: i64, replacement: &[Stmt], dispatch: &Label) {
    let mut index = 0;
    while index < body.len() {
        if jump_at(body, index, dispatch) == Some(key) {
            body.splice(index..index + 2, replacement.iter().cloned());
            index += replacement.len();
            continue;
        }
        for child in body[index].child_bodies_mut() {
            splice(child, key, replacement, dispatch);
        }
        index += 1;
    }
}

fn tail_jump(body: &[Stmt], dispatch: &Label) -> Option<i64> {
    body.len()
        .checked_sub(2)
        .and_then(|index| jump_at(body, index, dispatch))
}

fn diverges(body: &[Stmt]) -> bool {
    match body.last() {
        Some(Stmt::Return(_)) => true,
        Some(Stmt::Expr(Expr::Macro { name, .. })) => name == "unreachable" || name == "panic",
        Some(Stmt::Expr(expr)) => super::structure::is_exit_path(expr),
        _ => false,
    }
}

fn branches(stmt: &mut Stmt) -> Vec<&mut Vec<Stmt>> {
    match stmt {
        Stmt::If {
            then_body,
            else_body,
            ..
        } => vec![then_body, else_body],
        Stmt::Match { arms, .. } => arms.iter_mut().map(|arm| &mut arm.body).collect(),
        _ => Vec::new(),
    }
}

fn hoist_joins(body: &mut Vec<Stmt>, dispatch: &Label) {
    for stmt in body.iter_mut() {
        for child in stmt.child_bodies_mut() {
            hoist_joins(child, dispatch);
        }
    }
    let Some(last) = body.last_mut() else {
        return;
    };
    let mut join = None;
    for branch in branches(last) {
        match tail_jump(branch, dispatch) {
            Some(state) if join.is_none_or(|join| join == state) => join = Some(state),
            None if diverges(branch) => {}
            _ => return,
        }
    }
    let Some(state) = join else {
        return;
    };
    for branch in branches(last) {
        if tail_jump(branch, dispatch).is_some() {
            branch.truncate(branch.len() - 2);
        }
    }
    body.extend([
        Stmt::Assign {
            target: Expr::var("__slate_state".into()),
            value: Expr::Value(RustValue::Usize(state as usize)),
        },
        Stmt::Continue(Some(dispatch.clone())),
    ]);
}

pub(super) fn single_pass(arms: &mut [MatchArm]) -> Option<Vec<Stmt>> {
    let [only, rest @ ..] = &arms[..] else {
        return None;
    };
    if !matches!(only.pattern, Pattern::I64(_))
        || !rest
            .iter()
            .all(|arm| matches!(arm.pattern, Pattern::Wildcard))
        || steers(&only.body, &Label::new("__slate_dispatch"))
    {
        return None;
    }
    Some(std::mem::take(&mut arms[0].body))
}

fn steers(body: &[Stmt], dispatch: &Label) -> bool {
    body.iter().any(|stmt| {
        matches!(stmt, Stmt::Continue(Some(label)) if label == dispatch)
            || matches!(stmt, Stmt::Assign { target: Expr::Var { name, .. }, .. } if name.as_str() == "__slate_state")
            || bodies(stmt).into_iter().any(|child| steers(child, dispatch))
    })
}
