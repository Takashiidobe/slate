use super::switch::has_nested_switch_label;
use super::*;

type Statement = Span<ir::Statement>;

#[derive(Clone, Copy, PartialEq, Eq, Hash)]
enum CleanupId {
    Variable(BindingId),
    Defer(slate_parser::ast::NodeId),
}

impl CleanupId {
    fn sort_key(self) -> (u8, u32) {
        match self {
            Self::Variable(id) => (0, id.0),
            Self::Defer(id) => (1, id.0),
        }
    }
}

#[derive(Clone, Copy)]
enum CleanupTarget<'a> {
    Variable(&'a ir::Variable),
    Defer(slate_parser::ast::NodeId, &'a [Statement]),
}

impl CleanupTarget<'_> {
    fn id(self) -> CleanupId {
        match self {
            Self::Variable(variable) => CleanupId::Variable(variable.id),
            Self::Defer(id, _) => CleanupId::Defer(id),
        }
    }
}

enum Node<'a> {
    End,
    Jump(usize),
    Statement(&'a Statement, Option<usize>),
    Value(&'a ir::Value, usize),
    Cleanup(CleanupTarget<'a>, usize),
    Branch(&'a ir::Value, usize, usize),
    Switch(&'a ir::Value, Vec<Case<'a>>, usize),
    Indirect(&'a ir::Value, Vec<(BindingId, usize)>),
    AsmGoto(
        &'a Statement,
        &'a ir::InlineAsm,
        usize,
        Vec<usize>,
        Option<BindingId>,
    ),
}

impl Node<'_> {
    fn successors(&self) -> Vec<usize> {
        match self {
            Self::End | Self::Statement(_, None) => Vec::new(),
            Self::Jump(next)
            | Self::Statement(_, Some(next))
            | Self::Value(_, next)
            | Self::Cleanup(_, next) => {
                vec![*next]
            }
            Self::AsmGoto(_, _, next, labels, _) => std::iter::once(*next)
                .chain(labels.iter().copied())
                .collect(),
            Self::Branch(_, yes, no) => vec![*yes, *no],
            Self::Switch(_, cases, default) => cases
                .iter()
                .map(|case| case.entry)
                .chain([*default])
                .collect(),
            Self::Indirect(_, targets) => targets.iter().map(|(_, entry)| *entry).collect(),
        }
    }

    fn retarget(&mut self, targets: &[usize]) {
        match self {
            Self::End | Self::Statement(_, None) => {}
            Self::Jump(next)
            | Self::Statement(_, Some(next))
            | Self::Value(_, next)
            | Self::Cleanup(_, next) => {
                *next = targets[*next];
            }
            Self::Branch(_, yes, no) => {
                *yes = targets[*yes];
                *no = targets[*no];
            }
            Self::Switch(_, cases, default) => {
                for case in cases {
                    case.entry = targets[case.entry];
                }
                *default = targets[*default];
            }
            Self::Indirect(_, entries) => {
                for (_, entry) in entries {
                    *entry = targets[*entry];
                }
            }
            Self::AsmGoto(_, _, next, labels, _) => {
                *next = targets[*next];
                for label in labels {
                    *label = targets[*label];
                }
            }
        }
    }
}

struct Case<'a> {
    start: &'a ir::Value,
    end: Option<&'a ir::Value>,
    entry: usize,
}

#[derive(Default)]
struct Graph<'a> {
    nodes: Vec<Node<'a>>,
    labels: HashMap<BindingId, usize>,
    breaks: HashMap<BindingId, (usize, usize)>,
    continues: HashMap<BindingId, (usize, usize)>,
    cases: HashMap<BindingId, Vec<Case<'a>>>,
    defaults: HashMap<BindingId, usize>,
    locals: Vec<(BindingId, &'a ir::Type, Option<u64>)>,
    byref: HashSet<BindingId>,
    targets: Vec<BindingId>,
    addressed: Vec<BindingId>,
    active: Vec<CleanupTarget<'a>>,
    label_scopes: HashMap<BindingId, Vec<CleanupId>>,
    cleanups: Vec<CleanupTarget<'a>>,
    unscoped_cleanup: Option<&'a Statement>,
}

fn entry_labels(asm: &ir::InlineAsm) -> impl Iterator<Item = BindingId> + '_ {
    asm.pieces.iter().filter_map(|piece| match piece {
        ir::AsmPiece::EntryLabel { binding, .. } => Some(*binding),
        _ => None,
    })
}

fn unshadowing_name(name: String, params: &[rust::FnParam], outer: &HashSet<&str>) -> String {
    let taken = |candidate: &str| {
        outer.contains(candidate) || params.iter().any(|param| param.name.as_str() == candidate)
    };
    if !taken(&name) {
        return name;
    }
    (1..)
        .map(|n| format!("{name}__{n}"))
        .find(|candidate| !taken(candidate))
        .expect("unbounded range")
}

pub(super) fn label_code(id: BindingId) -> usize {
    id.0 as usize + 1
}

fn collect_labels(statements: &[Statement], labels: &mut Vec<BindingId>) {
    for statement in statements {
        if let ir::Statement::Label { id, .. } = statement.value {
            labels.push(id);
        }
        if let ir::Statement::Asm(asm) = &statement.value {
            labels.extend(entry_labels(asm));
        }
        for body in children(&statement.value) {
            collect_labels(body, labels);
        }
    }
}

fn self_contained(body: &[Statement]) -> bool {
    fn jumps_within(statements: &[Statement], labels: &[BindingId]) -> bool {
        statements.iter().all(|statement| {
            let local = match &statement.value {
                ir::Statement::Goto(id) => labels.contains(id),
                ir::Statement::ComputedGoto(_) => false,
                ir::Statement::Asm(asm) => asm.labels.iter().all(|id| labels.contains(id)),
                _ => true,
            };
            local
                && children(&statement.value)
                    .into_iter()
                    .all(|body| jumps_within(body, labels))
        })
    }
    let mut labels = Vec::new();
    collect_labels(body, &mut labels);
    jumps_within(body, &labels)
}

fn cleanup_entry(statement: &Statement) -> Option<CleanupTarget<'_>> {
    match &statement.value {
        ir::Statement::Let(variable) if variable.cleanup.is_some() => {
            Some(CleanupTarget::Variable(variable))
        }
        ir::Statement::Defer(body) => Some(CleanupTarget::Defer(statement.id, body)),
        _ => None,
    }
}

fn scope_labels(
    statements: &[Statement],
    active: &mut Vec<CleanupId>,
    scopes: &mut HashMap<BindingId, Vec<CleanupId>>,
) {
    let depth = active.len();
    enter_scope(statements, active, scopes);
    active.truncate(depth);
}

fn enter_scope(
    statements: &[Statement],
    active: &mut Vec<CleanupId>,
    scopes: &mut HashMap<BindingId, Vec<CleanupId>>,
) {
    for statement in statements {
        if let Some(entry) = cleanup_entry(statement) {
            active.push(entry.id());
        }
        if let ir::Statement::Label { id, .. } = statement.value {
            scopes.insert(id, active.clone());
        }
        if let ir::Statement::For { init, .. } = &statement.value {
            let depth = active.len();
            enter_scope(init, active, scopes);
            for body in children(&statement.value).into_iter().skip(1) {
                scope_labels(body, active, scopes);
            }
            active.truncate(depth);
        } else {
            for body in children(&statement.value) {
                scope_labels(body, active, scopes);
            }
        }
    }
}

pub(super) fn children(statement: &ir::Statement) -> Vec<&[Statement]> {
    match statement {
        ir::Statement::Block(body)
        | ir::Statement::Defer(body)
        | ir::Statement::LabeledBlock { body, .. }
        | ir::Statement::MacroExpansion { body, .. }
        | ir::Statement::Switch { body, .. }
        | ir::Statement::Case { body, .. }
        | ir::Statement::Default { body, .. }
        | ir::Statement::Label { body, .. } => vec![body],
        ir::Statement::If {
            then_body,
            else_body,
            ..
        } => {
            vec![then_body, else_body.as_deref().unwrap_or_default()]
        }
        ir::Statement::While {
            condition, body, ..
        }
        | ir::Statement::DoWhile {
            condition, body, ..
        } => vec![&condition.statements, body],
        ir::Statement::For {
            init,
            condition,
            increment,
            body,
            ..
        } => vec![
            init,
            condition
                .as_ref()
                .map(|e| e.statements.as_slice())
                .unwrap_or_default(),
            increment
                .as_ref()
                .map(|e| e.statements.as_slice())
                .unwrap_or_default(),
            body,
        ],
        _ => Vec::new(),
    }
}

pub(super) fn endless(statement: &ir::Statement) -> bool {
    fn breaks(statements: &[Statement], id: BindingId) -> bool {
        statements.iter().any(|statement| {
            matches!(statement.value, ir::Statement::Break(target) if target == id)
                || children(&statement.value)
                    .into_iter()
                    .any(|body| breaks(body, id))
        })
    }
    matches!(statement, ir::Statement::For { id, condition: None, body, .. } if !breaks(body, *id))
}

pub(super) fn residual(statements: &[Statement]) -> Option<std::ops::Range<usize>> {
    let mut marked = statements
        .iter()
        .enumerate()
        .filter(|(_, statement)| needs_dispatch(std::slice::from_ref(*statement)))
        .map(|(index, _)| index);
    let first = marked.next()?;
    let last = marked.next_back().unwrap_or(first);
    if first == last
        && transparent(&statements[first].value)
        && children(&statements[first].value)
            .into_iter()
            .all(self_contained)
    {
        return None;
    }
    let end = match statements[first..=last]
        .iter()
        .any(|statement| cleanup_entry(statement).is_some())
    {
        true => statements.len(),
        false => last + 1,
    };
    Some(first..end)
}

fn transparent(statement: &ir::Statement) -> bool {
    match statement {
        ir::Statement::Block(_) | ir::Statement::LabeledBlock { .. } | ir::Statement::If { .. } => {
            true
        }
        ir::Statement::While { condition, .. } | ir::Statement::DoWhile { condition, .. } => {
            !needs_dispatch(&condition.statements)
        }
        ir::Statement::For {
            init,
            condition,
            increment,
            ..
        } => {
            !needs_dispatch(init)
                && condition
                    .iter()
                    .chain(increment)
                    .all(|evaluation| !needs_dispatch(&evaluation.statements))
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only statements whose bodies lower through lower_statement_list can hold a residual region"
        )]
        _ => false,
    }
}

pub(super) fn needs_dispatch(statements: &[Statement]) -> bool {
    statements.iter().any(|statement| {
        matches!(
            statement.value,
            ir::Statement::Goto(_) | ir::Statement::ComputedGoto(_) | ir::Statement::Label { .. }
        ) || matches!(&statement.value, ir::Statement::Asm(asm) if !asm.labels.is_empty() || entry_labels(asm).next().is_some())
            || children(statement).into_iter().any(needs_dispatch)
            || match &statement.value {
                ir::Statement::Switch { id, body, .. } if has_nested_switch_label(*id, body) => {
                    true
                }
                ir::Statement::Switch { body, .. } => {
                    let body = match body.as_slice() {
                        [single] => match &single.value {
                            ir::Statement::Block(inner) => inner.as_slice(),
                            _ => body,
                        },
                        _ => body,
                    };
                    body.iter()
                        .find(|statement| !matches!(statement.value, ir::Statement::Comment(_)))
                        .is_some_and(|first| {
                            !matches!(
                                first.value,
                                ir::Statement::Case { .. } | ir::Statement::Default { .. }
                            )
                        })
                }
                _ => false,
            }
    })
}

impl<'a> Graph<'a> {
    fn blocks(&mut self, entry: usize) -> (usize, Vec<Vec<Node<'a>>>) {
        let count = self.nodes.len();
        let mut targets = vec![usize::MAX; count];
        let mut visiting = vec![false; count];
        for start in 0..count {
            if targets[start] != usize::MAX {
                continue;
            }
            let mut path = Vec::new();
            let mut current = start;
            while targets[current] == usize::MAX && !visiting[current] {
                let Node::Jump(next) = self.nodes[current] else {
                    targets[current] = current;
                    break;
                };
                visiting[current] = true;
                path.push(current);
                current = next;
            }
            let target = if targets[current] == usize::MAX {
                current
            } else {
                targets[current]
            };
            for index in path {
                targets[index] = target;
                visiting[index] = false;
            }
        }
        let entry = targets[entry];
        for node in &mut self.nodes {
            node.retarget(&targets);
        }
        let mut reachable = vec![false; count];
        let mut predecessors = vec![0; count];
        let mut leaders = vec![false; count];
        leaders[entry] = true;
        let mut stack = vec![entry];
        while let Some(index) = stack.pop() {
            if reachable[index] {
                continue;
            }
            reachable[index] = true;
            let node = &self.nodes[index];
            let mut successors = node.successors();
            successors.sort_unstable();
            successors.dedup();
            for next in successors {
                predecessors[next] += 1;
                if matches!(
                    node,
                    Node::Branch(..) | Node::Switch(..) | Node::Indirect(..) | Node::AsmGoto(..)
                ) {
                    leaders[next] = true;
                }
                stack.push(next);
            }
        }
        for (index, predecessors) in predecessors.into_iter().enumerate() {
            leaders[index] |= predecessors != 1;
        }
        let mut blocks = Vec::new();
        let mut states = vec![usize::MAX; count];
        for start in 0..count {
            if !reachable[start] || !leaders[start] {
                continue;
            }
            let mut block = Vec::new();
            let mut current = start;
            loop {
                states[current] = blocks.len();
                block.push(current);
                let next = match self.nodes[current] {
                    Node::Jump(next)
                    | Node::Statement(_, Some(next))
                    | Node::Value(_, next)
                    | Node::Cleanup(_, next) => next,
                    _ => break,
                };
                if leaders[next] {
                    break;
                }
                current = next;
            }
            blocks.push(block);
        }
        let mut nodes: Vec<_> = std::mem::take(&mut self.nodes)
            .into_iter()
            .map(Some)
            .collect();
        let blocks = blocks
            .into_iter()
            .map(|block| {
                block
                    .into_iter()
                    .map(|index| {
                        let mut node = nodes[index].take().unwrap();
                        node.retarget(&states);
                        node
                    })
                    .collect()
            })
            .collect();
        (states[entry], blocks)
    }

    fn push(&mut self, node: Node<'a>) -> usize {
        let index = self.nodes.len();
        self.nodes.push(node);
        index
    }

    fn label(&mut self, id: BindingId) -> usize {
        if let Some(index) = self.labels.get(&id) {
            return *index;
        }
        let index = self.push(Node::End);
        self.labels.insert(id, index);
        index
    }

    fn list(&mut self, statements: &'a [Statement], next: usize) -> usize {
        self.scoped(statements, next, |_, next| next)
    }

    fn scoped(
        &mut self,
        mut statements: &'a [Statement],
        next: usize,
        tail: impl FnOnce(&mut Self, usize) -> usize,
    ) -> usize {
        let declaration = statements
            .iter()
            .enumerate()
            .find_map(|(index, statement)| Some((index, cleanup_entry(statement)?)));
        let mut entry = match declaration {
            Some((index, target)) => {
                let exit = self.push(Node::Cleanup(target, next));
                self.active.push(target);
                let rest = self.scoped(&statements[index + 1..], exit, tail);
                self.active.pop();
                statements = &statements[..=index];
                rest
            }
            None => tail(self, next),
        };
        for statement in statements.iter().rev() {
            entry = self.statement(statement, entry);
        }
        entry
    }

    fn unwind(&mut self, depth: usize, mut target: usize) -> usize {
        for index in depth..self.active.len() {
            target = self.push(Node::Cleanup(self.active[index], target));
        }
        target
    }

    fn goto(&mut self, id: BindingId) -> usize {
        let label = self.label(id);
        let depth = self.label_scopes.get(&id).map_or(0, |scope| {
            scope
                .iter()
                .zip(&self.active)
                .take_while(|(label, active)| **label == active.id())
                .count()
        });
        self.unwind(depth, label)
    }

    fn condition(&mut self, condition: &'a ir::Evaluation, next: usize) -> usize {
        if let Some(statement) = condition
            .statements
            .iter()
            .find(|statement| cleanup_entry(statement).is_some())
        {
            self.unscoped_cleanup.get_or_insert(statement);
        }
        self.list(&condition.statements, next)
    }

    fn evaluation(&mut self, evaluation: &'a ir::Evaluation, next: usize) -> usize {
        self.scoped(&evaluation.statements, next, |graph, next| {
            graph.push(Node::Value(&evaluation.value, next))
        })
    }

    fn statement(&mut self, statement: &'a Statement, next: usize) -> usize {
        match &statement.value {
            ir::Statement::Block(body) => self.list(body, next),
            ir::Statement::LabeledBlock { id, body } => {
                self.breaks.insert(*id, (next, self.active.len()));
                self.list(body, next)
            }
            ir::Statement::Label { id, body, .. } => {
                let entry = self.list(body, next);
                let label = self.label(*id);
                self.nodes[label] = Node::Jump(entry);
                label
            }
            ir::Statement::Goto(id) => self.goto(*id),
            ir::Statement::ComputedGoto(target) => {
                let targets = self
                    .addressed
                    .clone()
                    .into_iter()
                    .map(|id| (id, self.goto(id)))
                    .collect();
                self.push(Node::Indirect(target, targets))
            }
            ir::Statement::Break(id) | ir::Statement::Continue(id) => {
                let jumps = match statement.value {
                    ir::Statement::Break(_) => &self.breaks,
                    _ => &self.continues,
                };
                match jumps.get(id).copied() {
                    Some((target, depth)) => self.unwind(depth, target),
                    None => {
                        let exit = self.push(Node::Statement(statement, None));
                        self.unwind(0, exit)
                    }
                }
            }
            ir::Statement::If {
                init,
                condition,
                then_body,
                else_body,
                folded,
            } => self.scoped(init, next, |graph, exit| {
                let yes = graph.list(then_body, exit);
                let no = graph.list(else_body.as_deref().unwrap_or_default(), exit);
                match folded {
                    Some(true) => graph.push(Node::Jump(yes)),
                    Some(false) => graph.push(Node::Jump(no)),
                    None => graph.push(Node::Branch(condition, yes, no)),
                }
            }),
            ir::Statement::While {
                id,
                condition,
                body,
            }
            | ir::Statement::DoWhile {
                id,
                condition,
                body,
            } => {
                let branch = self.push(Node::End);
                let test = self.condition(condition, branch);
                let depth = self.active.len();
                self.breaks.insert(*id, (next, depth));
                self.continues.insert(*id, (test, depth));
                let entry = self.list(body, test);
                self.nodes[branch] = Node::Branch(&condition.value, entry, next);
                if matches!(statement.value, ir::Statement::DoWhile { .. }) {
                    entry
                } else {
                    test
                }
            }
            ir::Statement::For {
                id,
                init,
                condition,
                increment,
                body,
                ..
            } => self.scoped(init, next, |graph, exit| {
                let branch = graph.push(Node::End);
                let depth = graph.active.len();
                graph.breaks.insert(*id, (exit, depth));
                let test = match condition {
                    Some(condition) => graph.condition(condition, branch),
                    None => branch,
                };
                let step = match increment {
                    Some(increment) => graph.evaluation(increment, test),
                    None => test,
                };
                graph.continues.insert(*id, (step, depth));
                let entry = graph.list(body, step);
                graph.nodes[branch] = match condition {
                    Some(condition) => Node::Branch(&condition.value, entry, exit),
                    None => Node::Jump(entry),
                };
                test
            }),
            ir::Statement::Switch {
                id,
                init,
                discriminant,
                body,
                folded,
            } => self.scoped(init, next, |graph, exit| {
                graph.breaks.insert(*id, (exit, graph.active.len()));
                graph.list(body, exit);
                let cases = graph.cases.remove(id).unwrap_or_default();
                let default = graph.defaults.remove(id).unwrap_or(exit);
                let live = folded.as_ref().and_then(|folded| {
                    cases.iter().try_fold(None, |found, case| {
                        match super::switch::folded_case(case.start, case.end, folded)? {
                            true => Some(found.or(Some(case.entry))),
                            false => Some(found),
                        }
                    })
                });
                match live {
                    Some(entry) => graph.push(Node::Jump(entry.unwrap_or(default))),
                    None => graph.push(Node::Switch(discriminant, cases, default)),
                }
            }),
            ir::Statement::Case {
                switch,
                start,
                end,
                body,
            } => {
                let entry = self.list(body, next);
                self.cases.entry(*switch).or_default().push(Case {
                    start,
                    end: end.as_ref(),
                    entry,
                });
                entry
            }
            ir::Statement::Default { switch, body } => {
                let entry = self.list(body, next);
                self.defaults.insert(*switch, entry);
                entry
            }
            ir::Statement::Temporary { id, ty, .. } => {
                self.locals.push((*id, ty, None));
                self.push(Node::Statement(statement, Some(next)))
            }
            ir::Statement::Let(variable) => {
                if variable.byref {
                    self.byref.insert(variable.id);
                }
                if variable.cleanup.is_some() {
                    self.cleanups.push(CleanupTarget::Variable(variable));
                }
                self.locals
                    .push((variable.id, &variable.ty, variable.alignment));
                self.push(Node::Statement(statement, Some(next)))
            }
            ir::Statement::Defer(body) => {
                self.cleanups.push(CleanupTarget::Defer(statement.id, body));
                self.push(Node::Statement(statement, Some(next)))
            }
            ir::Statement::Asm(asm)
                if !asm.labels.is_empty() || entry_labels(asm).next().is_some() =>
            {
                let labels: Vec<_> = asm.labels.iter().map(|id| self.goto(*id)).collect();
                let main = self.push(Node::AsmGoto(statement, asm, next, labels.clone(), None));
                for binding in entry_labels(asm) {
                    let entry = self.push(Node::AsmGoto(
                        statement,
                        asm,
                        next,
                        labels.clone(),
                        Some(binding),
                    ));
                    let label = self.label(binding);
                    self.nodes[label] = Node::Jump(entry);
                }
                main
            }
            ir::Statement::Return(_)
            | ir::Statement::Assert {
                condition: None,
                debug_only: false,
                ..
            } => self.push(Node::Statement(statement, None)),
            _ => self.push(Node::Statement(statement, Some(next))),
        }
    }
}

pub(super) const ASM_TARGET: &str = "__slate_asm_target";

pub(super) fn asm_target_value(labels: usize, index: usize) -> Expr {
    Expr::Value(if labels == 1 {
        rust::RustValue::Bool(true)
    } else {
        rust::RustValue::Usize(index + 1)
    })
}

pub(super) fn state(index: usize) -> Expr {
    Expr::Value(rust::RustValue::Usize(index))
}

fn jump(index: usize) -> Vec<Stmt> {
    vec![
        Stmt::Assign {
            target: Expr::var("__slate_state".into()),
            value: state(index),
        },
        Stmt::Continue(Some(rust::Label::new("__slate_dispatch"))),
    ]
}

struct Keyed {
    entry: usize,
    pinned: HashSet<i64>,
    sites: HashSet<i64>,
    targets: Targets,
}

fn arm_key(pattern: &rust::Pattern) -> Option<i64> {
    match pattern {
        rust::Pattern::I64(key) => Some(*key),
        rust::Pattern::Or(patterns) => patterns.first().and_then(arm_key),
        #[expect(
            slate::sensitive_wildcard,
            reason = "dispatch arms are keyed by an integer or an or of integers; the wildcard has no key"
        )]
        _ => None,
    }
}

fn collapse_computed_gotos(arms: &mut [rust::MatchArm], keyed: &Keyed) {
    for arm in arms {
        if arm_key(&arm.pattern).is_some_and(|key| keyed.sites.contains(&key)) {
            rekey_states(&mut arm.body, &HashMap::new(), Some(&keyed.targets));
        }
    }
}

fn key_indirect_targets(
    arms: &mut [rust::MatchArm],
    entry: usize,
    entries: &HashMap<BindingId, HashSet<usize>>,
    sites: &HashSet<usize>,
    unreachable: &HashSet<usize>,
) -> Keyed {
    let mut owners = HashMap::<usize, Vec<BindingId>>::new();
    let mut dead = HashSet::new();
    for (id, blocks) in entries {
        if let [block] = blocks.iter().copied().collect::<Vec<_>>()[..] {
            match unreachable.contains(&block) {
                true => {
                    dead.insert(label_code(*id) as i64);
                }
                false => owners.entry(block).or_default().push(*id),
            }
        }
    }
    let codes: HashMap<usize, Vec<usize>> = owners
        .into_iter()
        .map(|(block, ids)| {
            let mut codes: Vec<usize> = ids.into_iter().map(label_code).collect();
            codes.sort_unstable();
            (block, codes)
        })
        .collect();
    if codes.is_empty() {
        return Keyed {
            entry,
            pinned: [entry as i64].into_iter().collect(),
            sites: HashSet::new(),
            targets: Targets {
                direct: HashMap::new(),
                dead,
            },
        };
    }
    let reserved: HashSet<usize> = codes
        .values()
        .flatten()
        .copied()
        .chain(dead.iter().map(|code| *code as usize))
        .collect();
    let mut next = 0;
    let mut keys = HashMap::new();
    for arm in arms.iter() {
        let rust::Pattern::I64(index) = arm.pattern else {
            continue;
        };
        let index = index as usize;
        let key = match codes.get(&index) {
            Some(codes) => codes[0],
            None => {
                while reserved.contains(&next) {
                    next += 1;
                }
                next += 1;
                next - 1
            }
        };
        keys.insert(index, key);
    }
    let targets = Targets {
        direct: codes
            .iter()
            .flat_map(|(block, codes)| codes.iter().map(|code| (*code as i64, keys[block])))
            .collect(),
        dead,
    };
    for arm in arms.iter_mut() {
        let rust::Pattern::I64(index) = arm.pattern else {
            continue;
        };
        let index = index as usize;
        arm.pattern = match codes.get(&index) {
            Some(codes) if codes.len() > 1 => rust::Pattern::Or(
                codes
                    .iter()
                    .map(|code| rust::Pattern::I64(*code as i64))
                    .collect(),
            ),
            _ => rust::Pattern::I64(keys[&index] as i64),
        };
        rekey_states(&mut arm.body, &keys, None);
    }
    let mut pinned: HashSet<i64> = reserved.into_iter().map(|code| code as i64).collect();
    pinned.insert(keys[&entry] as i64);
    Keyed {
        entry: keys[&entry],
        pinned,
        sites: sites.iter().map(|site| keys[site] as i64).collect(),
        targets,
    }
}

struct Targets {
    direct: HashMap<i64, usize>,
    dead: HashSet<i64>,
}

fn rekey_states(body: &mut Vec<Stmt>, keys: &HashMap<usize, usize>, targets: Option<&Targets>) {
    let dispatch = rust::Label::new("__slate_dispatch");
    let mut rewritten = Vec::with_capacity(body.len());
    for mut stmt in std::mem::take(body) {
        match &mut stmt {
            Stmt::Assign {
                target: Expr::Var { name, .. },
                value: Expr::Value(rust::RustValue::Usize(index)),
            } if name.as_str() == "__slate_state" => {
                if let Some(key) = keys.get(index) {
                    *index = *key;
                }
            }
            Stmt::Loop {
                label: Some(label), ..
            }
            | Stmt::LabeledBlock { label, .. }
                if *label == dispatch => {}
            Stmt::Match { expr, arms }
                if let Some(targets) = targets
                    && computed_goto(arms, targets) =>
            {
                rewritten.push(Stmt::Assign {
                    target: Expr::var("__slate_state".into()),
                    value: expr.clone(),
                });
                rewritten.push(Stmt::Continue(Some(dispatch.clone())));
                continue;
            }
            stmt => {
                for child in stmt.child_bodies_mut() {
                    rekey_states(child, keys, targets);
                }
            }
        }
        rewritten.push(stmt);
    }
    *body = rewritten;
}

fn computed_goto(arms: &[rust::MatchArm], targets: &Targets) -> bool {
    let Some((last, labels)) = arms.split_last() else {
        return false;
    };
    matches!(last.pattern, rust::Pattern::Wildcard)
        && !labels.is_empty()
        && labels.iter().all(|arm| match arm.pattern {
            rust::Pattern::I64(code) => {
                targets.dead.contains(&code)
                    || targets
                        .direct
                        .get(&code)
                        .is_some_and(|block| arm.body == jump(*block))
            }
            _ => false,
        })
}

impl FunctionLowerer<'_, '_> {
    fn starts_unreachable(&self, block: &[Node]) -> bool {
        block
            .iter()
            .find(|node| {
                !matches!(node, Node::Statement(statement, _)
                    if matches!(statement.value, ir::Statement::Comment(_)))
            })
            .is_some_and(|node| {
                matches!(node, Node::Statement(statement, _)
                    if matches!(&statement.value, ir::Statement::Expression(ir::Value {
                        node: Span {
                            value: ValueKind::Call {
                                callee: ir::Callee::Direct(id),
                                ..
                            },
                            ..
                        },
                        ..
                    }) if self.tables.builtin_name(*id) == Some("__builtin_unreachable")))
            })
    }

    fn dispatch_unreachable(&self) -> Stmt {
        Stmt::Expr(if self.tables.runtime.has_std() {
            Expr::Macro {
                name: "unreachable".into(),
                args: Vec::new(),
            }
        } else {
            Expr::Call {
                func: Box::new(Expr::Path(rust::Path::new(
                    ["core", "hint", "unreachable_unchecked"].map(rust::Ident::from),
                ))),
                args: Vec::new(),
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(true),
            }
        })
    }

    fn slot_name(&self, id: BindingId) -> String {
        format!("__slate_slot_{}", self.local_index(id))
    }

    pub(super) fn slot_pointer(&self, id: BindingId) -> Expr {
        match self.dispatch_plain.get(&id) {
            Some((storage, ty)) => Expr::cast(
                Expr::AddrOf {
                    mutable: true,
                    expr: Box::new(Expr::var(storage.as_str().into())),
                },
                rust::Type::Ptr {
                    mutable: true,
                    inner: Box::new(ty.clone()),
                },
            ),
            None => Expr::var(self.slot_name(id).into()),
        }
    }

    fn vla_name(&self, id: BindingId) -> String {
        format!("__slate_vla_{}", self.local_index(id))
    }

    pub(super) fn vla_storage(&self, id: BindingId) -> Expr {
        Expr::var(self.vla_name(id).into())
    }

    fn cleanup_armed_name(&self, id: CleanupId) -> String {
        match id {
            CleanupId::Variable(id) => format!("__slate_cleanup_armed_{}", self.local_index(id)),
            CleanupId::Defer(id) => format!("__slate_defer_armed_{}", id.0),
        }
    }

    fn cleanup_armed(&self, id: CleanupId) -> Expr {
        Expr::var(self.cleanup_armed_name(id).into())
    }

    fn set_cleanup_armed(&self, id: CleanupId, armed: bool) -> Stmt {
        Stmt::Expr(Expr::MethodCall {
            recv: Box::new(self.cleanup_armed(id)),
            method: "set".into(),
            args: vec![Expr::Value(rust::RustValue::Bool(armed))],
            unsafe_: rust::Unsafe(false),
        })
    }

    fn armed_guard(&self, id: CleanupId, guard_name: String, body: Vec<Stmt>) -> [Stmt; 2] {
        [
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                self.cleanup_armed_name(id),
                false,
                None,
                Some(Expr::Call {
                    func: Box::new(Expr::var("core::cell::Cell::new".into())),
                    args: vec![Expr::Value(rust::RustValue::Bool(false))],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ),
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                guard_name,
                false,
                None,
                Some(Expr::Call {
                    func: Box::new(Expr::var("::slate_support::Guard".into())),
                    args: vec![Expr::Ref {
                        mutable: true,
                        expr: Box::new(Expr::Closure {
                            params: Vec::new(),
                            body: Box::new(Expr::Block(Box::new(rust::Block {
                                stmts: vec![Stmt::If {
                                    cond: Expr::MethodCall {
                                        recv: Box::new(self.cleanup_armed(id)),
                                        method: "get".into(),
                                        args: Vec::new(),
                                        unsafe_: rust::Unsafe(false),
                                    },
                                    then_body: body,
                                    else_body: Vec::new(),
                                }],
                                tail: None,
                            }))),
                        }),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ),
        ]
    }

    fn dispatch_cleanup_guard(&mut self, target: CleanupTarget<'_>) -> Result<Vec<Stmt>> {
        match target {
            CleanupTarget::Variable(variable) => {
                let cleanup = variable
                    .cleanup
                    .ok_or(Invariant::UnknownCallee(variable.id))?;
                let index = self.local_index(variable.id);
                let pointer = format!("__slate_cleanup_ptr_{index}");
                let call = self.cleanup_call(cleanup, Expr::var(pointer.as_str().into()))?;
                let call = unsafe_op(call);
                let mut stmts = vec![Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    pointer,
                    false,
                    None,
                    Some(self.slot_pointer(variable.id)),
                )];
                stmts.extend(self.armed_guard(
                    CleanupId::Variable(variable.id),
                    format!("__slate_cleanup_{index}"),
                    vec![Stmt::Expr(call)],
                ));
                Ok(stmts)
            }
            CleanupTarget::Defer(id, body) => {
                let body = self.lower_statement_list(body)?;
                Ok(self
                    .armed_guard(
                        CleanupId::Defer(id),
                        format!("__slate_defer_{}", id.0),
                        body,
                    )
                    .into())
            }
        }
    }

    pub(super) fn lower_dispatch(
        &mut self,
        statements: &[Statement],
        after: &[Statement],
    ) -> Result<Vec<Stmt>> {
        let outer = std::mem::replace(&mut self.dispatching, true);
        let lowered = self.lower_dispatch_region(statements, after);
        self.dispatching = outer;
        lowered
    }

    fn lower_dispatch_region(
        &mut self,
        statements: &[Statement],
        after: &[Statement],
    ) -> Result<Vec<Stmt>> {
        let mut graph = Graph::default();
        collect_labels(statements, &mut graph.targets);
        graph.addressed = graph
            .targets
            .iter()
            .copied()
            .filter(|id| self.tables.label_addresses.contains(id))
            .collect();
        scope_labels(statements, &mut Vec::new(), &mut graph.label_scopes);
        let end = graph.push(Node::End);
        let entry = graph.list(statements, end);
        if let Some(id) = graph.labels.keys().find(|id| !graph.targets.contains(id)) {
            return Err(Invariant::GotoOutsideDispatch(*id).into());
        }
        if let Some(statement) = graph.unscoped_cleanup {
            return Err(Construct::Statement {
                kind: "CleanupInCondition".into(),
                ir: statement.display().to_string(),
            }
            .into());
        }
        let mut cleanups = std::mem::take(&mut graph.cleanups);
        if let Some(variable) = cleanups.iter().find_map(|target| match target {
            CleanupTarget::Variable(variable)
                if variable.byref || self.tables.variably_modified(&variable.ty) =>
            {
                Some(*variable)
            }
            _ => None,
        }) {
            return Err(Construct::Statement {
                kind: "CleanupSlot".into(),
                ir: format!("cleanup on {}", self.binding_name(variable.id)),
            }
            .into());
        }
        cleanups.sort_by_key(|target| target.id().sort_key());
        cleanups.dedup_by_key(|target| target.id());
        let cleanup_ids: HashSet<BindingId> = cleanups
            .iter()
            .filter_map(|target| match target {
                CleanupTarget::Variable(variable) => Some(variable.id),
                CleanupTarget::Defer(..) => None,
            })
            .collect();
        let (entry, blocks) = graph.blocks(entry);
        let mut plain = HashMap::new();
        for (id, ty, alignment) in &graph.locals {
            if graph.byref.contains(id) {
                continue;
            }
            if self.tables.variably_modified(ty) {
                self.dispatch_vlas.insert(*id);
                continue;
            }
            let lowered = self.lower_type(ty)?;
            if zeroable(&lowered)
                && self.tables.over_alignment(ty, *alignment).is_none()
                && !cleanup_ids.contains(id)
            {
                plain.insert(*id, lowered);
            } else {
                self.dispatch_bindings.insert(*id);
            }
        }
        let region_locals: HashSet<BindingId> = graph.locals.iter().map(|(id, ..)| *id).collect();
        let outer_mentions = super::switch::mentions(statements.to_vec());
        let outer_names: HashSet<&str> = outer_mentions
            .iter()
            .filter(|id| !region_locals.contains(id))
            .filter_map(|id| self.tables.bindings.get(id).map(String::as_str))
            .collect();
        let mut lowered = Vec::new();
        let mut sinkable = Vec::new();
        let mut read_after = super::switch::mentions(after.to_vec());
        read_after.extend(self.tail_mentions.iter().copied());
        let mut storage_positions = HashMap::new();
        for (id, ir_ty, alignment) in graph.locals {
            if graph.byref.contains(&id) {
                storage_positions.insert(id, lowered.len());
                lowered.push(self.declare_byref_slot(id, ir_ty)?);
                continue;
            }
            if self.tables.variably_modified(ir_ty) {
                storage_positions.insert(id, lowered.len());
                lowered.push(Stmt::local(
                    if self.tables.bindings.contains_key(&id) {
                        rust::LocalOrigin::Source
                    } else {
                        rust::LocalOrigin::Synthetic
                    },
                    self.vla_name(id),
                    true,
                    Some(self.vla_vec_type(ir_ty)?),
                    Some(Expr::Call {
                        func: Box::new(Expr::var("Vec::new".into())),
                        args: Vec::new(),
                        binding: CallBinding::Generated,
                        unsafe_: rust::Unsafe(false),
                    }),
                ));
                continue;
            }
            if let Some(ty) = plain.remove(&id) {
                let storage =
                    unshadowing_name(self.binding_name(id), &self.dispatch_params, &outer_names);
                storage_positions.insert(id, lowered.len());
                lowered.push(Stmt::local(
                    if self.tables.bindings.contains_key(&id) {
                        rust::LocalOrigin::Source
                    } else {
                        rust::LocalOrigin::Synthetic
                    },
                    storage.clone(),
                    true,
                    Some(ty.clone()),
                    Some(self.zero_value(ir_ty)?),
                ));
                if let Some(facts) = self.tables.facts.binding(id)
                    && let Some(mutability) = &facts.mutability
                    && !mutability.exposed
                    && !read_after.contains(&id)
                {
                    sinkable.push((storage.clone(), !facts.assigned_once));
                }
                self.dispatch_plain.insert(id, (storage, ty));
                continue;
            }
            let ty = self.lower_type(ir_ty)?;
            let stored = match self.tables.over_alignment(ir_ty, alignment) {
                Some(wrapper) => {
                    let name = self.binding_name(id);
                    self.align_wrapped(&name, wrapper, ty.clone())?
                }
                None => ty.clone(),
            };
            let storage =
                unshadowing_name(self.binding_name(id), &self.dispatch_params, &outer_names);
            storage_positions.insert(id, lowered.len());
            lowered.push(Stmt::local(
                if self.tables.bindings.contains_key(&id) {
                    rust::LocalOrigin::Source
                } else {
                    rust::LocalOrigin::Synthetic
                },
                storage.clone(),
                true,
                Some(rust::Type::Generic {
                    name: "core::mem::MaybeUninit".into(),
                    args: vec![stored],
                }),
                Some(Expr::Call {
                    func: Box::new(Expr::var("core::mem::MaybeUninit::uninit".into())),
                    args: Vec::new(),
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ));
            let pointer = rust::Type::Ptr {
                mutable: true,
                inner: Box::new(ty),
            };
            lowered.push(Stmt::local(
                rust::LocalOrigin::Synthetic,
                self.slot_name(id),
                false,
                Some(pointer.clone()),
                Some(Expr::cast(
                    Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(Expr::var(storage.into())),
                    },
                    pointer,
                )),
            ));
        }
        let mut pending: Vec<BindingId> = outer_mentions
            .iter()
            .copied()
            .filter(|id| self.sunk_lets.contains_key(id) || self.range_lets.contains_key(id))
            .collect();
        pending.sort_by_key(|id| id.0);
        for id in pending {
            let Some((name, ty, ir_ty)) = self
                .sunk_lets
                .remove(&id)
                .or_else(|| self.range_lets.remove(&id))
            else {
                continue;
            };
            let zero = self.zero_value(&ir_ty)?;
            lowered.push(Stmt::local(
                rust::LocalOrigin::Source,
                name.clone(),
                true,
                Some(ty),
                Some(zero),
            ));
            if !read_after.contains(&id) {
                sinkable.push((name, false));
            }
        }
        for target in &cleanups {
            lowered.extend(self.dispatch_cleanup_guard(*target)?);
        }
        let unreachable_blocks: HashSet<usize> = blocks
            .iter()
            .enumerate()
            .filter(|(_, block)| self.starts_unreachable(block))
            .map(|(index, _)| index)
            .collect();
        let jump = |index: usize| match unreachable_blocks.contains(&index) {
            true => vec![Stmt::Expr(Expr::Call {
                func: Box::new(Expr::Path(rust::Path::new(
                    ["core", "hint", "unreachable_unchecked"].map(rust::Ident::from),
                ))),
                args: Vec::new(),
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(true),
            })],
            false => jump(index),
        };
        let mut arms = Vec::new();
        let mut indirect_entries = HashMap::<BindingId, HashSet<usize>>::new();
        let mut indirect_sites = HashSet::new();
        let mut slot_comments = HashMap::<BindingId, Vec<rust::Comment>>::new();
        for (index, block) in blocks.into_iter().enumerate() {
            let last = block.len() - 1;
            let mut body = Vec::new();
            let mut last_local = None;
            for (position, node) in block.into_iter().enumerate() {
                let terminal = position == last;
                let mut diverted = false;
                if let Node::Statement(statement, _) = &node {
                    if let ir::Statement::Comment(comment) = &statement.value
                        && comment.attach == slate_parser::ast::CommentAttach::Trailing
                        && let Some(id) = last_local
                    {
                        self.dependencies.emitted_comments.insert(statement.id);
                        slot_comments
                            .entry(id)
                            .or_default()
                            .push(comments::comment(comment));
                        diverted = true;
                    }
                    if !diverted {
                        last_local = declared_local(&statement.value).map(|(id, _)| id);
                    }
                    if let Some(id) = last_local.filter(|_| !diverted) {
                        let start = body
                            .iter()
                            .rposition(|statement| {
                                !matches!(
                                    statement,
                                    Stmt::Comment(comment)
                                        if comment.attach == rust::CommentAttach::Leading
                                )
                            })
                            .map_or(0, |index| index + 1);
                        slot_comments.entry(id).or_default().extend(
                            body.drain(start..).filter_map(|statement| match statement {
                                Stmt::Comment(comment) => Some(comment),
                                _ => None,
                            }),
                        );
                    }
                } else {
                    last_local = None;
                }
                body.extend(match node {
                    Node::End => vec![Stmt::Break(Some(rust::Label::new("__slate_dispatch")))],
                    Node::Jump(next) => jump(next),
                    Node::Statement(statement, next) => {
                        let mut body = match declared_local(&statement.value) {
                            Some(_)
                                if let ir::Statement::Let(variable) = &statement.value
                                    && variable.byref =>
                            {
                                vec![self.init_byref_slot(variable)?]
                            }
                            Some(_)
                                if let ir::Statement::Let(variable) = &statement.value
                                    && self.tables.variably_modified(&variable.ty) =>
                            {
                                vec![Stmt::Assign {
                                    target: self.vla_storage(variable.id),
                                    value: self.vla_buffer(variable)?.1,
                                }]
                            }
                            Some((id, Some(initializer)))
                                if let Some((storage, _)) = self.dispatch_plain.get(&id) =>
                            {
                                let target = Expr::var(storage.as_str().into());
                                vec![Stmt::Assign {
                                    target,
                                    value: self.lower_value(initializer)?,
                                }]
                            }
                            Some((id, Some(initializer))) => vec![Stmt::Expr(Expr::Call {
                                func: Box::new(Expr::var("core::ptr::write".into())),
                                args: vec![self.slot_pointer(id), self.lower_value(initializer)?],
                                binding: CallBinding::Generated,
                                unsafe_: rust::Unsafe(true),
                            })],
                            Some((_, None))
                                if let ir::Statement::Let(variable) = &statement.value
                                    && let Some(auto) = variable.auto_init =>
                            {
                                if let Some(value) = self.auto_init_value(&variable.ty, auto)? {
                                    vec![Stmt::Expr(Expr::Call {
                                        func: Box::new(Expr::var("core::ptr::write".into())),
                                        args: vec![self.slot_pointer(variable.id), value],
                                        binding: CallBinding::Generated,
                                        unsafe_: rust::Unsafe(true),
                                    })]
                                } else {
                                    let target = Expr::cast(
                                        self.slot_pointer(variable.id),
                                        rust::Type::Ptr {
                                            mutable: true,
                                            inner: Box::new(rust::Type::Prim(Prim::U8)),
                                        },
                                    );
                                    self.auto_init_writes(&variable.ty, auto, target, false)?
                                }
                            }
                            Some((_, None)) => Vec::new(),
                            None if diverted => Vec::new(),
                            None => self.lower_statement(statement)?,
                        };
                        let mut body = if matches!(statement.value, ir::Statement::Defer(_)) {
                            vec![self.set_cleanup_armed(CleanupId::Defer(statement.id), true)]
                        } else {
                            if let Some(entry) = cleanup_entry(statement) {
                                body.push(self.set_cleanup_armed(entry.id(), true));
                            }
                            body
                        };
                        if let Some(next) = next.filter(|_| terminal) {
                            body.extend(jump(next));
                        }
                        body
                    }
                    Node::Value(value, next) => {
                        let mut body = if matches!(value.node.value, ValueKind::Void) {
                            Vec::new()
                        } else {
                            vec![Stmt::Expr(self.lower_value(value)?)]
                        };
                        if terminal {
                            body.extend(jump(next));
                        }
                        body
                    }
                    Node::Cleanup(target, next) => {
                        let mut body = vec![self.set_cleanup_armed(target.id(), false)];
                        match target {
                            CleanupTarget::Variable(variable) => {
                                let cleanup = variable
                                    .cleanup
                                    .ok_or(Invariant::UnknownCallee(variable.id))?;
                                body.push(Stmt::Expr(
                                    self.cleanup_call(cleanup, self.slot_pointer(variable.id))?,
                                ));
                            }
                            CleanupTarget::Defer(_, stmts) => {
                                body.extend(self.lower_statement_list(stmts)?);
                            }
                        }
                        if terminal {
                            body.extend(jump(next));
                        }
                        body
                    }
                    Node::Branch(condition, yes, no) => vec![Stmt::If {
                        cond: self.lower_condition(condition)?,
                        then_body: jump(yes),
                        else_body: jump(no),
                    }],
                    Node::Switch(value, cases, default) => {
                        let (init, ty) = self.lower_switch_operand(value)?;
                        let temp = (!is_local(&init)).then(|| self.next_temp());
                        let selector = match &temp {
                            Some(name) => Expr::var(name.as_str().into()),
                            None => init.clone(),
                        };
                        let mut dispatch = jump(default);
                        for case in cases {
                            let discriminant = selector.clone();
                            let start = self.lower_switch_operand(case.start)?.0;
                            let cond = match case.end {
                                Some(end) => Expr::Binary {
                                    op: BinOp::And,
                                    lhs: Box::new(Expr::Binary {
                                        op: BinOp::Ge,
                                        lhs: Box::new(discriminant.clone()),
                                        rhs: Box::new(start),
                                    }),
                                    rhs: Box::new(Expr::Binary {
                                        op: BinOp::Le,
                                        lhs: Box::new(discriminant),
                                        rhs: Box::new(self.lower_switch_operand(end)?.0),
                                    }),
                                },
                                None => Expr::Binary {
                                    op: BinOp::Eq,
                                    lhs: Box::new(discriminant),
                                    rhs: Box::new(start),
                                },
                            };
                            dispatch = vec![Stmt::If {
                                cond,
                                then_body: jump(case.entry),
                                else_body: dispatch,
                            }];
                        }
                        if let Some(name) = temp {
                            dispatch.insert(
                                0,
                                Stmt::local(
                                    rust::LocalOrigin::Synthetic,
                                    name,
                                    false,
                                    Some(ty),
                                    Some(init),
                                ),
                            );
                        }
                        dispatch
                    }
                    Node::Indirect(target, entries) => {
                        indirect_sites.insert(index);
                        for (id, entry) in &entries {
                            indirect_entries.entry(*id).or_default().insert(*entry);
                        }
                        let mut arms: Vec<_> = entries
                            .into_iter()
                            .map(|(id, entry)| rust::MatchArm {
                                pattern: rust::Pattern::I64(label_code(id) as i64),
                                body: jump(entry),
                            })
                            .collect();
                        arms.push(rust::MatchArm {
                            pattern: rust::Pattern::Wildcard,
                            body: vec![self.dispatch_unreachable()],
                        });
                        vec![Stmt::Match {
                            expr: Expr::cast(
                                self.lower_value(target)?,
                                rust::Type::Prim(Prim::Usize),
                            ),
                            arms,
                        }]
                    }
                    Node::AsmGoto(statement, asm, next, labels, entry) => {
                        let single = labels.len() == 1;
                        let mut body = Vec::new();
                        if !labels.is_empty() {
                            body.push(Stmt::local(
                                rust::LocalOrigin::Synthetic,
                                ASM_TARGET,
                                true,
                                Some(rust::Type::Prim(if single {
                                    Prim::Bool
                                } else {
                                    Prim::Usize
                                })),
                                Some(Expr::Value(if single {
                                    rust::RustValue::Bool(false)
                                } else {
                                    rust::RustValue::Usize(0)
                                })),
                            ));
                        }
                        body.push(self.lower_asm(statement, asm, labels.len(), entry)?);
                        let mut dispatch = jump(next);
                        for (index, label) in labels.iter().enumerate().rev() {
                            let target = Expr::var(ASM_TARGET.into());
                            dispatch = vec![Stmt::If {
                                cond: if single {
                                    target
                                } else {
                                    Expr::Binary {
                                        op: BinOp::Eq,
                                        lhs: Box::new(target),
                                        rhs: Box::new(asm_target_value(labels.len(), index)),
                                    }
                                },
                                then_body: jump(*label),
                                else_body: dispatch,
                            }];
                        }
                        body.extend(dispatch);
                        body
                    }
                });
            }
            arms.push(rust::MatchArm {
                pattern: rust::Pattern::I64(index as i64),
                body,
            });
        }
        arms.push(rust::MatchArm {
            pattern: rust::Pattern::Wildcard,
            body: vec![self.dispatch_unreachable()],
        });
        let mut positioned: Vec<_> = slot_comments
            .into_iter()
            .filter_map(|(id, comments)| Some((*storage_positions.get(&id)?, comments)))
            .collect();
        positioned.sort_by_key(|(position, _)| std::cmp::Reverse(*position));
        for (position, comments) in positioned {
            lowered.splice(position..position, comments.into_iter().map(Stmt::Comment));
        }
        let keyed = key_indirect_targets(
            &mut arms,
            entry,
            &indirect_entries,
            &indirect_sites,
            &unreachable_blocks,
        );
        let entry = keyed.entry;
        let label = rust::Label::new("__slate_dispatch");
        let numbered: Vec<(i64, Vec<Stmt>)> = arms
            .iter()
            .filter_map(|arm| Some((arm_key(&arm.pattern)?, arm.body.clone())))
            .collect();
        if let Some(structured) =
            super::structure::structure(&numbered, entry as i64, &label, "__slate_state".into())
        {
            if structured.keeps_state {
                lowered.push(Stmt::local(
                    rust::LocalOrigin::Synthetic,
                    "__slate_state",
                    true,
                    Some(rust::Type::Prim(Prim::Usize)),
                    Some(state(entry)),
                ));
            }
            super::structure::push_labeled(&mut lowered, label, structured.body);
            super::structure::sink_declarations(&mut lowered, &sinkable);
            return Ok(lowered);
        }
        collapse_computed_gotos(&mut arms, &keyed);
        super::dispatch_merge::merge_states(&mut arms, &keyed.pinned);
        if let Some(body) = super::dispatch_merge::single_pass(&mut arms) {
            super::structure::push_labeled(&mut lowered, label, body);
            super::structure::sink_declarations(&mut lowered, &sinkable);
            return Ok(lowered);
        }
        lowered.push(Stmt::local(
            rust::LocalOrigin::Synthetic,
            "__slate_state",
            true,
            Some(rust::Type::Prim(Prim::Usize)),
            Some(state(entry)),
        ));
        lowered.push(Stmt::Loop {
            label: Some(rust::Label::new("__slate_dispatch")),
            body: vec![Stmt::Match {
                expr: Expr::var("__slate_state".into()),
                arms,
            }],
        });
        super::structure::sink_declarations(&mut lowered, &sinkable);
        Ok(lowered)
    }
}

fn declared_local(statement: &ir::Statement) -> Option<(BindingId, Option<&ir::Value>)> {
    match statement {
        ir::Statement::Temporary {
            id, initializer, ..
        } => Some((*id, initializer.as_ref())),
        ir::Statement::Let(variable) => Some((variable.id, variable.initializer.as_ref())),
        _ => None,
    }
}

fn zeroable(ty: &rust::Type) -> bool {
    match ty {
        rust::Type::Prim(_) | rust::Type::Ptr { .. } => true,
        rust::Type::Array { elem, .. } => zeroable(elem),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only scalars, pointers and arrays of them are valid all-zero without a MaybeUninit slot"
        )]
        _ => false,
    }
}
